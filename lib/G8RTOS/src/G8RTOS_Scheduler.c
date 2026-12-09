// G8RTOS_Scheduler.c
// Date Created: 2023-07-25
// Date Updated: 2023-07-27
// Defines for scheduler functions

#include "../G8RTOS_Scheduler.h"

/************************************Includes***************************************/

#include <stdint.h>
#include <stdbool.h>
#include <string.h>

#include "../G8RTOS_CriticalSection.h"

#include <inc/hw_memmap.h>
#include "inc/hw_types.h"
#include "inc/hw_ints.h"
#include "inc/hw_nvic.h"
#include "driverlib/systick.h"
#include "driverlib/sysctl.h"
#include "driverlib/interrupt.h"

/************************************Includes***************************************/

/********************************Private Variables**********************************/

// Thread Control Blocks - array to hold information for each thread
static tcb_t tcbs[MAX_THREADS];

// Thread Stacks - array of arrays for individual stacks of each thread
static uint32_t Stacks[MAX_THREADS][STACKSIZE];

// Periodic Event Threads - array to hold pertinent information for each thread
static ptcb_t ptcbs[MAX_PTHREADS];

// Current Number of Threads currently in the scheduler
static uint32_t NumberOfThreads;

// Current Number of Periodic Threads currently in the scheduler
static uint32_t NumberOfPThreads;

static uint32_t threadCounter = 0;

volatile tcb_t *RunPt;

volatile tcb_t* currThread;
volatile tcb_t* todelete;

volatile tcb_t *pt;
volatile tcb_t *best;
volatile uint32_t count=0;
/********************************Private Variables**********************************/

/*******************************Private Functions***********************************/

// Occurs every 1 ms.
static void InitSysTick(void)
{
    SysTickPeriodSet(SysCtlClockGet() / 1000);
    SysTickIntRegister(SysTick_Handler);
    IntRegister(FAULT_PENDSV, PendSV_Handler);
    SysTickIntEnable();
    SysTickEnable();
}

/*******************************Private Functions***********************************/


/********************************Public Variables***********************************/

uint32_t SystemTime;

//tcb_t* CurrentlyRunningThread;

/********************************Public Variables***********************************/



/********************************Public Functions***********************************/

// SysTick_Handler
// Increments system time, sets PendSV flag to start scheduler.
// Return: void
void SysTick_Handler() {
    SystemTime++;

    ptcb_t *Pcurr = &ptcbs[0];
    for (int i=0; i <NumberOfPThreads; i++){
        if (SystemTime >= Pcurr->executeTime){

            Pcurr->handler();
            Pcurr->executeTime = SystemTime + Pcurr->period;
        }
        Pcurr=Pcurr->nextPTCB;
    }

    currThread = RunPt;

    for (int i = 0; i < NumberOfThreads; i++){


        if (currThread->asleep){

            if (currThread->sleepCount <= SystemTime){

                currThread->sleepCount = 0;
                currThread->asleep = 0;

            }
        }

        currThread = currThread->nextTCB;
    }
    HWREG(NVIC_INT_CTRL) |= NVIC_INT_CTRL_PEND_SV;
}

// G8RTOS_Init
// Initializes the RTOS by initializing system time.
// Return: void
void G8RTOS_Init() {
    uint32_t newVTORTable = 0x20000000;
    uint32_t* newTable = (uint32_t*) newVTORTable;
    uint32_t* oldTable = (uint32_t*) 0;

    for (int i = 0; i < 155; i++) {
        newTable[i] = oldTable[i];
    }

    HWREG(NVIC_VTABLE) = newVTORTable;

    SystemTime = 0;
    NumberOfThreads = 0;
    NumberOfPThreads = 0;
}

// G8RTOS_Launch
// Launches the RTOS.
// Return: error codes, 0 if none
int32_t G8RTOS_Launch() {
    InitSysTick();

    RunPt = &tcbs[0];
    IntPrioritySet(FAULT_SYSTICK, 0xE0);
    IntPrioritySet(FAULT_PENDSV, 0xE0);
    G8RTOS_Start(); // call the assembly function
    return 0;
}

// G8RTOS_Scheduler
// Chooses next thread in the TCB. This time uses priority scheduling.
// Return: void
void G8RTOS_Scheduler() {

    pt = RunPt;
    for (int i = 0; i < NumberOfThreads; i++) {
        tcb_t *next = pt->nextTCB;
        if (pt->isAlive == false) {
            pt->previousTCB->nextTCB = pt->nextTCB;
            pt->nextTCB->previousTCB = pt->previousTCB;

        }
        pt = next;
    }

    pt = RunPt->nextTCB;
    best = 0;
    uint8_t best_pri = 254;

    for (int i = 0; i < NumberOfThreads; i++){ //gonna have to change for dynamic threads
        if ((pt->blocked == 0) && (pt->asleep == false) ){
            if (pt->priority < best_pri){
                best_pri = pt->priority;
                best = pt;
            }
        }
        pt = pt->nextTCB;
    }
    RunPt = best;

}

// G8RTOS_AddThread
// Adds a thread. This is now in a critical section to support dynamic threads.
// It also now should initalize priority and account for live or dead threads.
// Param void* "threadToAdd": pointer to thread function address
// Param uint8_t "priority": priority from [0, 255].
// Param char* "name": character array containing the thread name.
// Return: sched_ErrCode_t
sched_ErrCode_t G8RTOS_AddThread(void (*threadToAdd)(void), uint8_t priority, char *name) {
    IBit_State = StartCriticalSection();
    int found=0;

    //Current thread count
    uint32_t i = NumberOfThreads;
    tcb_t *new_tcb;

    if (NumberOfThreads >= MAX_THREADS ){
        EndCriticalSection(IBit_State);
        return THREAD_LIMIT_REACHED;
    }
    if (NumberOfThreads == 0){
        //if no other threads make thread point to itself both ways
        tcbs[0].nextTCB = &tcbs[0];
        tcbs[0].previousTCB = &tcbs[0];

        new_tcb = &tcbs[NumberOfThreads];
        new_tcb->blocked=0;
        new_tcb->asleep=false;
        new_tcb->isAlive=true;
        new_tcb->ThreadID=count;
        count++;
        new_tcb->priority = priority;
        strncpy(new_tcb->threadName, name, MAX_NAME_LENGTH - 1);
        new_tcb->threadName[MAX_NAME_LENGTH - 1] = '\0';
        RunPt= new_tcb;
        NumberOfThreads++;
    }
    else{
        for (int j = 0; j < NumberOfThreads; j++) {
            if (!tcbs[j].isAlive) {
                new_tcb = &tcbs[j];
                found = 1;
                break;
            }
        }

        if (found ==0){
            new_tcb = &tcbs[NumberOfThreads];

        }

        // declares new variable to hold memory address of new thread

        tcb_t *first_tcb = RunPt;
        tcb_t *last_tcb = first_tcb;
        while (last_tcb->nextTCB != first_tcb) {
            last_tcb = last_tcb->nextTCB;
        }
        //same but for first and last thread

        //link new TCB between last and first
        new_tcb->nextTCB = first_tcb;
        new_tcb->previousTCB = last_tcb;


        new_tcb->blocked=0;
        new_tcb->asleep=false;
        new_tcb->isAlive=true;
        new_tcb->ThreadID= count;
        count++;

        new_tcb->priority = priority;
        strncpy(new_tcb->threadName, name, MAX_NAME_LENGTH - 1);
        new_tcb->threadName[MAX_NAME_LENGTH - 1] = '\0';


        //fix old and last TCB pointers
        last_tcb->nextTCB = new_tcb;
        first_tcb->previousTCB = new_tcb;
    }
    uint32_t idx = new_tcb - tcbs;
    tcbs[idx].stackPointer = &Stacks[idx][STACKSIZE-16];
    //set stack pointer to 16 from the top

    Stacks[idx][STACKSIZE-1]=THUMBBIT;


    Stacks[idx][STACKSIZE-2]=(uint32_t)threadToAdd;
    //Set PC to address of thread function pointer

    Stacks[idx][STACKSIZE-3]=0;
    Stacks[idx][STACKSIZE-4]=0;
    Stacks[idx][STACKSIZE-5]=0;
    Stacks[idx][STACKSIZE-6]=0;
    Stacks[idx][STACKSIZE-7]=0;
    Stacks[idx][STACKSIZE-8]=0;
    Stacks[idx][STACKSIZE-9]=0;
    Stacks[idx][STACKSIZE-10]=0;
    Stacks[idx][STACKSIZE-11]=0;
    Stacks[idx][STACKSIZE-12]=0;
    Stacks[idx][STACKSIZE-13]=0;
    Stacks[idx][STACKSIZE-14]=0;
    Stacks[idx][STACKSIZE-15]=0;
    Stacks[idx][STACKSIZE-16]=0;


//if (!found){
    NumberOfThreads++;
//}
    EndCriticalSection(IBit_State);
    return NO_ERROR;
}

// G8RTOS_Add_APeriodicEvent
// Param void* "AthreadToAdd": pointer to thread function address
// Param uint8_t "priority": Priorit of aperiodic event, [1..6]
// Param int32_t "IRQn": Interrupt request number that references the vector table. [0..155].
// Return: sched_ErrCode_t
sched_ErrCode_t G8RTOS_Add_APeriodicEvent(void (*AthreadToAdd)(void), uint8_t priority, int32_t IRQn) {

    if (priority > 6) {
        return HWI_PRIORITY_INVALID;
    }

    if (IRQn > 155){
        return IRQn_INVALID;
    }

    if (IRQn <= 0){
        return IRQn_INVALID;
    }

    IBit_State = StartCriticalSection();

    IntRegister(IRQn, AthreadToAdd);

    IntPrioritySet(IRQn, (priority<<5));

    IntEnable(IRQn);

    EndCriticalSection(IBit_State);

    return NO_ERROR;

}

// G8RTOS_Add_PeriodicEvent
// Adds periodic threads to G8RTOS Scheduler
// Function will initialize a periodic event struct to represent event.
// The struct will be added to a linked list of periodic events
// Param void* "PThreadToAdd": void-void function for P thread handler
// Param uint32_t "period": period of P thread to add
// Param uint32_t "execution": When to execute the periodic thread
// Return: sched_ErrCode_t
sched_ErrCode_t G8RTOS_Add_PeriodicEvent(void (*PThreadToAdd)(void), uint32_t period, uint32_t execution) {
    IBit_State = StartCriticalSection();

    //Current thread count
    uint32_t j = NumberOfPThreads;

    if (NumberOfPThreads >= MAX_PTHREADS ){
        EndCriticalSection(IBit_State);
        return THREAD_LIMIT_REACHED;

    }
    if (NumberOfPThreads == 0){
        //if no other threads make thread point to itself both ways
        ptcbs[0].nextPTCB = &ptcbs[0];
        ptcbs[0].previousPTCB = &ptcbs[0];

    }
    else{

        ptcb_t *new_tcb = &ptcbs[NumberOfPThreads];
        // declares new variable to hold memory address of new thread

        ptcb_t *last_tcb = &ptcbs[NumberOfPThreads-1];

        ptcb_t *first_tcb = &ptcbs[0];
        //same but for first and last thread

        //link new TCB between last and first
        new_tcb->nextPTCB = first_tcb;
        new_tcb->previousPTCB = last_tcb;

        //fix old and last TCB pointers
        last_tcb->nextPTCB = new_tcb;
        first_tcb->previousPTCB = new_tcb;
    }

    ptcbs[j].handler = PThreadToAdd;
    ptcbs[j].period = period;
    ptcbs[j].executeTime = execution;
    NumberOfPThreads++;

    EndCriticalSection(IBit_State);
    return NO_ERROR;

}

// G8RTOS_KillThread
// Param uint32_t "threadID": ID of thread to kill
// Return: sched_ErrCode_t
sched_ErrCode_t G8RTOS_KillThread(threadID_t threadID) {
    IBit_State = StartCriticalSection();
    // Loop through tcb. If not found, return thread does not exist error. If there is only one thread running, don't kill it.

   if (NumberOfThreads<=1){
       EndCriticalSection(IBit_State);
       return CANNOT_KILL_LAST_THREAD;
   }

   todelete = RunPt;
   pt = RunPt;
   int8_t found = 0;
   int8_t self =0;

   for (int i = 0; i < NumberOfThreads; i++){
       if ((pt->ThreadID==threadID)){
           if (RunPt==pt){
               self = 1;
               pt->isAlive = false;
               NumberOfThreads--;
           } else {
               pt->isAlive = false;
               pt->previousTCB->nextTCB = pt->nextTCB;
               pt->nextTCB->previousTCB = pt->previousTCB;
               NumberOfThreads--;
           }
           found = 1;
           break;
       }
       pt = pt->nextTCB;

   }

   if (found==0) {
       EndCriticalSection(IBit_State);
       return  THREAD_DOES_NOT_EXIST;
   }
   EndCriticalSection(IBit_State);
   if (self==1){
       HWREG(NVIC_INT_CTRL) |= NVIC_INT_CTRL_PEND_SV;
   }



   return NO_ERROR;

}

// G8RTOS_KillSelf
// Kills currently running thread.
// Return: sched_ErrCode_t
sched_ErrCode_t G8RTOS_KillSelf() {

    sched_ErrCode_t temp = G8RTOS_KillThread(RunPt->ThreadID);
    return temp;

}

// sleep
// Puts current thread to sleep
// Param uint32_t "durationMS": how many systicks to sleep for
void sleep(uint32_t durationMS) {

    RunPt->sleepCount = durationMS + SystemTime;
    RunPt->asleep = 1;
    HWREG(NVIC_INT_CTRL) |= NVIC_INT_CTRL_PEND_SV;
}

// G8RTOS_GetThreadID
// Gets current thread ID.
// Return: threadID_t
threadID_t G8RTOS_GetThreadID(void) {
    return RunPt->ThreadID;        //Returns the thread ID
}

// G8RTOS_GetNumberOfThreads
// Gets number of threads.
// Return: uint32_t
uint32_t G8RTOS_GetNumberOfThreads(void) {
    return NumberOfThreads;         //Returns the number of threads
}
/********************************Public Functions***********************************/
