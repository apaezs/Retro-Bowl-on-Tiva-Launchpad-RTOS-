//Final Project

/************************************Includes***************************************/

#include "G8RTOS/G8RTOS.h"
#include "./MultimodDrivers/multimod.h"
#include "./threads.h"
#include "./MultimodDrivers/multimod_uart.h"
#include "./MultimodDrivers/multimod_LaunchpadLED.h"
#include "./MultimodDrivers/multimod_LaunchpadButtons.h"
#include "./MultimodDrivers/multimod_spi.h"
#include "./MultimodDrivers/multimod_ST7789.h"
#include "./MultimodDrivers/multimod_Buttons.h"
#include "./MultimodDrivers/multimod_joystick.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>


/************************************Includes***************************************/

/*************************************Defines***************************************/
/*************************************Defines***************************************/

/********************************Public Variables***********************************/

/********************************Public Variables***********************************/

/********************************Public Functions***********************************/

/********************************Public Functions***********************************/

/************************************MAIN*******************************************/


int main(void) {

    srand(time(NULL));

    SysCtlClockSet(SYSCTL_SYSDIV_1 | SYSCTL_USE_OSC | SYSCTL_OSC_MAIN | SYSCTL_XTAL_16MHZ);

    // Initializes the necessary peripherals.

    multimod_init();
    G8RTOS_Init();


    // IPC FIFOs

    G8RTOS_InitFIFO(BUTTON_FIFO);


    // Semaphores
    G8RTOS_InitSemaphore(ref_UART, 1);
    G8RTOS_InitSemaphore(ref_SPI, 1);
    G8RTOS_InitSemaphore(ref_PCA_buttons, 0);
    G8RTOS_InitSemaphore(ref_buttonFIFO, 0);
    G8RTOS_InitSemaphore(ref_Joystick, 0);

    //Periodic Threads
    G8RTOS_Add_PeriodicEvent(Draw_Screen, 100, 2000);

    //Main Threads
    G8RTOS_AddThread(Idle_Thread, 253, "Idle");
    G8RTOS_AddThread(Sound_Thread, 1, "UART");
    G8RTOS_AddThread(Read_Buttons, 10, "Buttons");
    G8RTOS_AddThread(Read_JoystickPress, 10, "Joystick_Press");
    G8RTOS_AddThread(Home_Screen_Thread, 10, "Game State");

    //Aperiodic Threads
    G8RTOS_Add_APeriodicEvent(GPIOE_Handler, 3, INT_GPIOE);
    G8RTOS_Add_APeriodicEvent(GPIOD_Handler, 3, INT_GPIOD);

    G8RTOS_Launch();

    while (1){  }

}

void Timer0A_Handler(void) {}
/************************************MAIN*******************************************/
