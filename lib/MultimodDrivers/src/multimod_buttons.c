// multimod_buttons.c
// Date Created: 2023-07-25
// Date Updated: 2023-07-27
// Defines for button functions

/************************************Includes***************************************/

#include "../multimod_buttons.h"

#include "../multimod_i2c.h"

#include <driverlib/gpio.h>
#include <driverlib/sysctl.h>
#include <driverlib/pin_map.h>
#include <driverlib/i2c.h>
#include <driverlib/interrupt.h>

#include <inc/tm4c123gh6pm.h>
#include <inc/hw_i2c.h>

/************************************Includes***************************************/

/********************************Public Functions***********************************/

// Buttons_Init
// Initializes buttons on the multimod by configuring the I2C module and
// relevant interrupt pin.
// Return: void
void MultimodButtons_Init() {

    //] 7-BIT GPIO EXPANDER I2C ADDRESS (P.6 OF PCA9555PW DATASHEET REV 08) = 0x23
    uint8_t buffer[2];

    buffer[0] = PCA9555_CMD_CONFIG_0; //direction of IO pins
    buffer[1] = 0xFF;                 //Set pins as inputs
    I2C_WriteMultiple(I2C_A_BASE, BUTTONS_PCA9555_GPIO_ADDR, buffer, 2);

    buffer[0] = PCA9555_CMD_POLARITY_0;
    buffer[1] = 0xFF;
    I2C_WriteMultiple(I2C_A_BASE, BUTTONS_PCA9555_GPIO_ADDR , buffer, 2);

    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOE);
    while(!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOE));

    GPIOPinTypeGPIOInput(BUTTONS_INT_GPIO_BASE, BUTTONS_INT_PIN);


    GPIOIntTypeSet(BUTTONS_INT_GPIO_BASE, BUTTONS_INT_PIN, GPIO_FALLING_EDGE);
    GPIOIntEnable(BUTTONS_INT_GPIO_BASE, BUTTONS_INT_PIN);
    IntEnable(INT_GPIOE);



}

// MultimodButtons_Get
// Gets the input to GPIO bank 1, [0..7].
// Return: uint8_t 
uint8_t MultimodButtons_Get() {
    I2C_WriteSingle(I2C_A_BASE, BUTTONS_PCA9555_GPIO_ADDR,  PCA9555_CMD_INPUT_0);
    return I2C_ReadSingle(I2C_A_BASE, BUTTONS_PCA9555_GPIO_ADDR );
}

/********************************Public Functions***********************************/

