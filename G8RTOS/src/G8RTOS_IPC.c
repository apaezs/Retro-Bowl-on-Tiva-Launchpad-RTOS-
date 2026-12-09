// G8RTOS_IPC.c
// Date Created: 2023-07-25
// Date Updated: 2023-07-27
// Defines for FIFO functions for interprocess communication

#include "../G8RTOS_IPC.h"

/************************************Includes***************************************/

#include "../G8RTOS_Semaphores.h"

/************************************Includes***************************************/

/******************************Data Type Definitions********************************/

#define FIFO_SIZE 16
#define MAX_NUMBER_OF_FIFOS 4

/******************************Data Type Definitions********************************/

/****************************Data Structure Definitions*****************************/

typedef struct G8RTOS_FIFO_t {
    int32_t buffer[16];     // buffer where data will be held
    int32_t *head;          // head pointer
    int32_t *tail;          // tail pointer
    uint32_t lostData;      // lost data count
    semaphore_t currentSize;    // current size semaphore
    semaphore_t mutex;          // mutex semaphore

} G8RTOS_FIFO_t;

static semaphore_t FIFO_SIZE_St = 16;

//volatile G8RTOS_FIFO_t *f;
volatile int32_t temp;


/****************************Data Structure Definitions*****************************/

/***********************************Externs*****************************************/
/***********************************Externs*****************************************/

/********************************Public Variables***********************************/

static G8RTOS_FIFO_t FIFOs[MAX_NUMBER_OF_FIFOS];

/********************************Public Variables***********************************/

/********************************Public Functions***********************************/

// G8RTOS_InitFIFO
// Initializes FIFO, points head & tail to relevant buffer
// memory addresses.
// Param "FIFO_index": Index of FIFO block
// Return: int32_t, -1 if error (i.e. FIFO full), 0 if okay
int32_t G8RTOS_InitFIFO(uint32_t FIFO_index) {

    if (FIFO_index >= MAX_NUMBER_OF_FIFOS){
        return -1; //Error if not existing FIFO
    }

    G8RTOS_FIFO_t *f = &FIFOs[FIFO_index]; // Make pointer to FIFO

    G8RTOS_InitSemaphore(&(f->currentSize), 0); // Set CurrentSize to 0
    G8RTOS_InitSemaphore(&(f->mutex), 1);       // Set Mutex to 1 ; unlocked

    f->head = f->tail = &(f->buffer[0]); //pointer to the next read (oldest data)
                                         //pointer to the next write
    f->lostData = 0;

    return 0;


}

// G8RTOS_ReadFIFO
// Reads data from head pointer of FIFO.
// Param "FIFO_index": Index of FIFO block
// Return: int32_t, data at head pointer
int32_t G8RTOS_ReadFIFO(uint32_t FIFO_index) {


    if (FIFO_index >= MAX_NUMBER_OF_FIFOS){

        return -1;  // return error if not one of existing FIFOS

    }

    G8RTOS_FIFO_t *f = &FIFOs[FIFO_index];  //pointer to FIFO

    G8RTOS_WaitSemaphore(&(f->mutex));       //lock FIFO
    G8RTOS_WaitSemaphore(&(f->currentSize)); //Size decrease by one


    temp = *(f->head);              // temporary data is dereferenced head pointer

    f->head++; // move head pointer (oldest data) to next

    if (f->head == &(f->buffer[FIFO_SIZE])){

        f->head = &(f->buffer[0]);
    }

    G8RTOS_SignalSemaphore(&(f->mutex));  //unlock the FIFO

    return temp;
}

// G8RTOS_WriteFIFO
// Writes data to tail of buffer.
// Param "FIFO_index": Index of FIFO block
// Return: int32_t, data at head pointer
int32_t G8RTOS_WriteFIFO(uint32_t FIFO_index, uint32_t data) {
    int boom_flag = 0;


    if (FIFO_index >= MAX_NUMBER_OF_FIFOS){
            return -1;  // return error if not one of existing FIFOS
    }
    G8RTOS_FIFO_t *f = &FIFOs[FIFO_index];


    int32_t *nextTail = f->tail + 1;  //find what the next tail is

    if (nextTail == &(f->buffer[FIFO_SIZE])){
        nextTail = &(f->buffer[0]);
    }


    if (nextTail == f->head) {  //check if the FIFO is full by comparing
        boom_flag = 1;
        f->lostData++;
        f->head++;
        if (f->head == &(f->buffer[FIFO_SIZE])){
            f->head = &(f->buffer[0]);
        }
    }

    *(f->tail) = data;
    f->tail = nextTail;

    G8RTOS_SignalSemaphore(&(f->currentSize));

    if (boom_flag){
        boom_flag=0;
        return -1;
    }

    return 0;



}

/********************************Public Functions***********************************/
