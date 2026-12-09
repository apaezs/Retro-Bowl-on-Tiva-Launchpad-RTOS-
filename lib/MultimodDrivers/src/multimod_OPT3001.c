// multimod_OPT3001.c
// Date Created: 2023-07-25
// Date Updated: 2023-07-27
// Defines for OPT3001 functions

/************************************Includes***************************************/

#include "../multimod_OPT3001.h"

#include <stdint.h>
#include "../multimod_i2c.h"

/************************************Includes***************************************/

/********************************Public Functions***********************************/

// OPT3001_Init
// Initializes OPT3001, configures it to continuous conversion mode.
// Return: void
void OPT3001_Init(void) {
    I2C_Init(I2C1_BASE);

    // normally would add a software reset here, however,
    // opt3001 does not support software resets.
    OPT3001_WriteRegister(OPT3001_CONFIG_ADDR,OPT3001_CONFIG_M);


    return;
}

// OPT3001_WriteRegister
// Writes to a register in the OPT3001.
// Param uint8_t "addr": Register address of the OPT3001.
// Param uint16_t "data": 16-bit data to write to the register.
// Return: void
void OPT3001_WriteRegister(uint8_t addr, uint16_t data) {
    // to where and with what?

    uint8_t temp[3]= {addr,(data>>8),(data & 0xFF)};

    I2C_WriteMultiple(I2C_A_BASE, OPT3001_ADDR, temp, 3);

    return;
}

// OPT3001_ReadRegister
// Reads from a register in the OPT3001.
// Param uint8_t "addr": Register address of the OPT3001.
// Return: uint16_t
uint16_t OPT3001_ReadRegister(uint8_t addr) {
    // read from which addr?

    I2C_WriteSingle(I2C_A_BASE,OPT3001_ADDR, addr);
    
    uint8_t holder[2];

    // your code here
    I2C_ReadMultiple(I2C_A_BASE,OPT3001_ADDR,holder,2);

    uint16_t temp = ((holder[0]<<8)|holder[1]);

    // return the data
    return temp; // your code here
}

// OPT3001_GetInterrupt
// Gets interrupt flag bits from the config register of the OPT3001.
// Return: uint16_t
uint16_t OPT3001_GetInterrupt(void) {
    // free
    uint16_t flags = OPT3001_ReadRegister(OPT3001_CONFIG_ADDR);

    flags &= (OPT3001_FLAG_OVF | OPT3001_FLAG_CRF | OPT3001_FLAG_FH | OPT3001_FLAG_FL);

    return flags;
}

// OPT3001_GetResult
// Gets conversion result, calculates byte result based on datasheet
// and configuration settings.
// Return: uint32_t
uint32_t OPT3001_GetResult(void) {
    // wait until ready
    //while(!(OPT3001_ReadRegister(OPT3001_CONFIG_ADDR)&0x80));


    uint16_t t_result = (OPT3001_ReadRegister(OPT3001_RESULT_ADDR));
    
    uint16_t r_bits = t_result & 0xFFF;
    uint16_t exp_bits = (t_result >> 12) & 0xF;
    
    //come back
    uint32_t result = (1<<(exp_bits)) * r_bits / 100;
    // free
    //result = LUX((result >> 12 & 0xF), (result & 0x0FFF));
    //come back

    return result;
}

// OPT3001_SetConfig
// Sets the configuration register.
// Param uint16_t "config": configuration bits
// Return: void
void OPT3001_SetConfig(uint16_t config) {
    // where are "configs" normally sent to / stored for a device?



    return;
}

// OPT3001_SetLowLimit
// Sets the low limit register.
// Param uint16_t "exp": Exponential bound
// Param uint16_t "result": Conversion bound
// Return: void
void OPT3001_SetLowLimit(uint16_t exp, uint16_t result) {
    // free
    OPT3001_WriteRegister(OPT3001_LOWLIMIT_ADDR, (exp << OPT3001_RESULT_E_S | (result & 0xFFF)));

    return;
}

// OPT3001_SetHighLimit
// Sets the high limit register.
// Param uint16_t "exp": Exponential bound
// Param uint16_t "result": Conversion bound
// Return: void
void OPT3001_SetHighLimit(uint16_t exp, uint16_t result) {
    // free
    OPT3001_WriteRegister(OPT3001_HIGHLIMIT_ADDR, (exp << OPT3001_RESULT_E_S | (result & 0xFFF)));

    return;
}

// OPT3001_GetChipID
// Gets the chip ID of the OPT3001.
// Return: uint16_t
uint16_t OPT3001_GetChipID(void) {
    // where is this data stored? 
    return (0/*your code here*/);
}

/********************************Public Functions***********************************/
