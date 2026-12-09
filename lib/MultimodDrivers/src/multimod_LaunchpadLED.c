// multimod_OPT3001.c
// Date Created: 2023-07-25
// Date Updated: 2023-07-27
// Defines for OPT3001 functions

/************************************Includes***************************************/

#include "../multimod_LaunchpadLED.h"

#include <stdint.h>
#include <stdbool.h>

#include <inc/tm4c123gh6pm.h>
#include <inc/hw_types.h>
#include <inc/hw_memmap.h>
#include <inc/hw_gpio.h>

#include <driverlib/pin_map.h>
#include <driverlib/pwm.h>
#include <driverlib/gpio.h>
#include <driverlib/sysctl.h>

/************************************Includes***************************************/

/********************************Public Functions***********************************/



//RED LED PF1        M1PWM5
//BLUE LED PF2       M1PWM6
//GREEN LED PF3      M1PWM7

// LaunchpadButtons_Init
// Initializes the GPIO port & pins necessary for the button switches on the
// launchpad. Also configures it so that the LEDs are controlled via PWM signal.
// Initial default period of 400.
// Return: void
void LaunchpadLED_Init() {
    // Enable clock to port F
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOF);
    while(!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOF)){} // await finished

    // Enable PWM module
    SysCtlPeripheralEnable(SYSCTL_PERIPH_PWM1);
    while(!SysCtlPeripheralReady(SYSCTL_PERIPH_PWM1))
    {}

    // Configure necessary pins as PWM
    GPIOPinConfigure(GPIO_PF1_M1PWM5);
    GPIOPinConfigure(GPIO_PF2_M1PWM6);
    GPIOPinConfigure(GPIO_PF3_M1PWM7);

    GPIOPinTypePWM(GPIO_PORTF_BASE, GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_3);


    // Configure necessary PWM generators in count down mode, no sync
    PWMGenConfigure(PWM1_BASE, PWM_GEN_2, PWM_GEN_MODE_DOWN | PWM_GEN_MODE_NO_SYNC);
    PWMGenConfigure(PWM1_BASE, PWM_GEN_3, PWM_GEN_MODE_DOWN | PWM_GEN_MODE_NO_SYNC);


    // Set generator periods
    PWMGenPeriodSet(PWM1_BASE, PWM_GEN_2, 400);
    PWMGenPeriodSet(PWM1_BASE, PWM_GEN_3, 400);



    // Set the default pulse width (duty cycles).
    PWMPulseWidthSet(PWM1_BASE, PWM_OUT_5, 100);
    PWMPulseWidthSet(PWM1_BASE, PWM_OUT_6, 100);
    PWMPulseWidthSet(PWM1_BASE, PWM_OUT_7, 100);


    // Enable the PWM generators
    PWMGenEnable(PWM1_BASE, PWM_GEN_2);
    PWMGenEnable(PWM1_BASE, PWM_GEN_3);

    // Enable PWM output
    PWMOutputState(PWM1_BASE, (PWM_OUT_5_BIT | PWM_OUT_6_BIT | PWM_OUT_7_BIT), true);

}

// LaunchpadLED_PWMSetDuty
// Sets the duty cycle of the PWM generator associated with the LED.
// Return: void
uint32_t pulse_width;

void LaunchpadLED_PWMSetDuty(LED_Color_t LED, float duty) {
    pulse_width = (duty * PWM_Per);

    // If pulse width < 1, set as 1
    if (pulse_width < 1){
        pulse_width = 1;
    }

    // If pulse width > set period, cap it
    if (pulse_width > 400){
        pulse_width = 400;
    }

    // Depending on chosen LED(s), adjust corresponding duty cycle of the PWM output

    if (LED == RED){
        PWMPulseWidthSet(PWM1_BASE, PWM_OUT_5, pulse_width);
    }
    if (LED == BLUE){
        PWMPulseWidthSet(PWM1_BASE, PWM_OUT_6, pulse_width);
    }
    if (LED == GREEN){
        PWMPulseWidthSet(PWM1_BASE, PWM_OUT_7, pulse_width);
    }

    return;
}

void LaunchpadLED_PWM_OFF(void){
    LaunchpadLED_PWMSetDuty(RED, 0);
    LaunchpadLED_PWMSetDuty(BLUE, 0);
    LaunchpadLED_PWMSetDuty(GREEN, 0);
}

/********************************Public Functions***********************************/
