// G8RTOS_Semaphores.c
// Date Created: 2023-07-25
// Date Updated: 2023-07-27
// Defines for semaphore functions

#include <stdint.h>
#include <stdbool.h>
#include "inc/hw_types.h"
#include "driverlib/interrupt.h"
#include "driverlib/sysctl.h"
#include "../G8RTOS_Semaphores.h"
#include "inc/hw_ints.h"
#include "inc/hw_nvic.h"

/************************************Includes***************************************/

#include "../G8RTOS_CriticalSection.h"

/************************************Includes***************************************/

/******************************Data Type Definitions********************************/
/******************************Data Type Definitions********************************/

/****************************Data Structure Definitions*****************************/
/****************************Data Structure Definitions*****************************/

/***********************************Externs*****************************************/
/***********************************Externs*****************************************/

/********************************Public Variables***********************************/

int32_t IBit_State;

/********************************Public Variables***********************************/

/********************************Public Functions***********************************/

// G8RTOS_InitSemaphore
// Initializes semaphore to a value. This is a critical section!
// Param "s": Pointer to semaphore
// Param "value": Value to initialize semaphore to
// Return: void
void G8RTOS_InitSemaphore(semaphore_t* s, int32_t value) {

    IBit_State = StartCriticalSection();
    (*s) = value;
    EndCriticalSection(IBit_State);

}

// G8RTOS_WaitSemaphore
// Waits on the semaphore to become available, decrements value by 1. This is a
// critical section!

// simple terms: makes thread wait until a resource is available
// semaphore is basically int counter
// 0 means the resource is unavailable
// greater than 0 means free

// Currently spin-locks.
// Param "s": Pointer to semaphore
// Return: void
void G8RTOS_WaitSemaphore(semaphore_t* s) {

    IBit_State = StartCriticalSection();

    (*s)--;

    // check if semaphore is unavailable
    if(*s< 0){

        // save in thread why it is blocked
        RunPt->blocked = s;

        EndCriticalSection(IBit_State);              // keeps checking until the semaphore is not 0

        HWREG(NVIC_INT_CTRL) |= NVIC_INT_CTRL_PEND_SV; //context switch

        return;

    }
    EndCriticalSection(IBit_State); //enable interrupts

    return;
}

// G8RTOS_SignalSemaphore
// Signals that the semaphore has been released by incrementing the value by 1.
// This is a critical section!
// Param "s": Pointer to semaphore
// Return: void
void G8RTOS_SignalSemaphore(semaphore_t* s) {

    IBit_State = StartCriticalSection();

    (*s) = (*s)+1;

    // if there are threads waiting
    if ((*s)<=0) {

        tcb_t *pt = RunPt->nextTCB;

        //loop through threads until I get the one blocked by this semaphore
        while(pt->blocked != s){

            pt = pt->nextTCB;
        }
        //Thread found unblock it

        pt->blocked = 0;

        EndCriticalSection(IBit_State);

        HWREG(NVIC_INT_CTRL) |= NVIC_INT_CTRL_PEND_SV;
        return;


    }

    EndCriticalSection(IBit_State);


    return;
}

/********************************Public Functions***********************************/
