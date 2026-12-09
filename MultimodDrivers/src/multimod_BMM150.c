

/************************************Includes***************************************/

#include "../multimod_BMM150.h"

#include <stdint.h>
#include "../multimod_i2c.h"

/************************************Includes***************************************/


/********************************Public Functions***********************************/

void BMM150_Init() {
    I2C_Init(I2C_A_BASE);

    BMM150_WriteRegister(BMM150_PWR_CTRL, BMM150_POWER_CONTROL_BIT);
    SysCtlDelay(SysCtlClockGet() / 300);

    //Perform a soft reset
    BMM150_WriteRegister(BMM150_PWR_CTRL, BMM150_SOFT_RESET_BITS);
    SysCtlDelay(SysCtlClockGet() / 300);


    BMM150_WriteRegister(BMM150_PWR_CTRL, BMM150_POWER_CONTROL_BIT);
    SysCtlDelay(SysCtlClockGet() / 300);

    uint8_t opmode_val = (BMM150_DATA_RATE_10HZ | BMM150_NORMAL_MODE);
    BMM150_WriteRegister(BMM150_OPMODE, opmode_val);

    BMM150_WriteRegister(0x4E, 0x83);

    return;
}


void BMM150_WriteRegister(uint8_t addr, uint8_t data) {


    uint8_t temp[2]= {addr,data};

    I2C_WriteMultiple(I2C_A_BASE, BMM150_ADDR, temp, 2);
}



uint8_t BMM150_ReadRegister(uint8_t addr) {
    // read from which addr?

    I2C_WriteSingle(I2C_A_BASE,BMM150_ADDR, addr);


    uint8_t temp = I2C_ReadSingle(I2C_A_BASE,BMM150_ADDR);


    return temp;
}


void BMM150_MultiReadRegister(uint8_t addr, uint8_t* data, uint8_t num_bytes) {


    I2C_WriteSingle(I2C_A_BASE,BMM150_ADDR, addr);

    I2C_ReadMultiple(I2C_A_BASE,BMM150_ADDR,data,num_bytes);


    return;
}


int16_t BMM150_DATAXGetResult() {

    while(!(BMM150_ReadRegister(BMM150_DATA_READY_REG)&(BMM150_DATA_READY_BIT)));


    uint8_t x_l = BMM150_ReadRegister(DATAX_LSB);
    uint8_t x_h = BMM150_ReadRegister(DATAX_MSB);
    int16_t DATA_X_T = (int16_t)(((x_h<<8)|x_l)>>3);


    return (DATA_X_T);
}

uint8_t BMM150_GetChipID(void) {

    return BMM150_ReadRegister(BMM150_CHIP_ID_REG);
}


/********************************Public Functions***********************************/
