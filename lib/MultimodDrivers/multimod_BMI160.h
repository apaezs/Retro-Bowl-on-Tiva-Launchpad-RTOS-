// multimod_BMI160.c
// Date Created: 2023-07-25
// Date Updated: 2023-07-27
// Declarations for BMI160 functions

#ifndef MULTIMOD_BMI160_H_
#define MULTIMOD_BMI160_H_

/************************************Includes***************************************/

#include <stdint.h>
#include <stdbool.h>

#include <inc/tm4c123gh6pm.h>
#include <inc/hw_types.h>
#include <inc/hw_memmap.h>
#include <inc/hw_i2c.h>
#include <inc/hw_gpio.h>

#include <driverlib/gpio.h>
#include <driverlib/sysctl.h>
#include <driverlib/uart.h>

/************************************Includes***************************************/

/*************************************Defines***************************************/

// BMI160 Defines
#define BMI160_ADDR                 0x69
#define BMI160_DEVICEID             0xD1

// BMI160 Addresses
#define BMI160_CHIPID_ADDR          0x00
#define BMI160_ERRREG_ADDR          0x02
#define BMI160_PMUSTATUS_ADDR       0x03
#define BMI160_SENSORTIME_ADDR      0x18
#define BMI160_STATUS_ADDR          0x1B
#define BMI160_FIFODATA_ADDR        0x24
#define BMI160_ACCCONF_ADDR         0x40
#define BMI160_ACCRANGE_ADDR        0x41
#define BMI160_GYRCONFG_ADDR        0x42
#define BMI160_GYRRANGE_ADDR        0x43
#define BMI160_MAGCONF_ADDR         0x44
#define BMI160_FIFODOWNS_ADDR       0x45
#define BMI160_INTOUTCTRL_ADDR      0x53
#define BMI160_INTLATCH_ADDR        0x54
#define BMI160_FOC_CONF_ADDR        0x69
#define BMI160_CONF_ADDR            0x6A
#define BMI160_IFCONF_ADDR          0x6B
#define BMI160_PMUTRIGGER           0x6C
#define BMI160_SELFTEST             0x6D
#define BMI160_NVCONF               0x70
#define BMI160_CMD_ADDR             0x7E

// BMI160 Address Offsets
#define BMI160_DATA_O               0x04
#define BMI160_INTSTATUS_O          0x1C
#define BMI160_TEMP_O               0x20
#define BMI160_FIFOLENGTH_O         0x22
#define BMI160_FIFOCONFIG_O         0x46
#define BMI160_MAGIF_O              0x4B
#define BMI160_INTEN_O              0x50
#define BMI160_INTMAP_O             0x55
#define BMI160_INTDATA_O            0x58
#define BMI160_INTLOWHIGH_O         0x5A
#define BMI160_INTMOTION_O          0x5F
#define BMI160_INTTAP_O             0x63
#define BMI160_INTORIENT_O          0x65
#define BMI160_INTFLAT_O            0x67
#define BMI160_OFFSET_O             0x71
#define BMI160_STEPCNT_O            0x78
#define BMI160_SETPCONF_O           0x7A

// BMI160 Data Offsets
#define MAGX_O                      0
#define MAGY_O                      2
#define MAGZ_O                      4

#define GYROX_O                     8
#define GYROY_O                     10
#define GYROZ_O                     12

#define ACCELX_O                    14
#define ACCELY_O                    16
#define ACCELZ_O                    18

// BMI160 Status Bits
#define BMI160_STATUS_DRDY_ACC      0x80
#define BMI160_STATUS_DRDY_GYR      0x40
#define BMI160_STATUS_DRDY_MAG      0x20

//BMI160 CMD Register Commands
#define BMI160_START_FOC                0x03
#define BMI160_ACCEL_OFF_MODE           0x10
#define BMI160_ACCEL_NORMAL_MODE        0x11
#define BMI160_ACCEL_LOW_POWER_MODE     0x12
#define BMI160_GYRO_OFF_MODE            0x14
#define BMI160_GYRO_NORMAL_MODE         0x15
#define BMI160_GYRO_FAST_STARTUP_MODE   0x17
#define BMI160_MAG_OFF_MODE             0x18
#define BMI160_MAG_NORMAL_MODE          0x19
#define BMI160_MAG_LOW_POWER_MODE       0x1A

//BMI160 ACC_CONF Commands
#define BMI160_ACC_US_ON            0x80
#define BMI160_ACC_US_OFF           0x00
#define BMI160_ACC_BWP_NORMAL       (0b010 << 4)
#define BMI160_ACC_BWP_OSR2         (0b001 << 4)
#define BMI160_ACC_BWP_OSR4         (0b000 << 4)
#define BMI160_ACC_ODR_800HZ        0x0C

//BMI160 GYR_CONFG Commands
#define BMI160_GYR_BWP_NORMAL       (0b010 << 4)
#define BMI160_GYR_BWP_OSR2         (0b001 << 4)
#define BMI160_GYR_BWP_OSR4         (0b000 << 4)
#define BMI160_ACC_ODR_3200HZ        0x0C

//BMI160 ACC RANGE
#define BMI160_ACC_RANGE_2G         0x03
#define BMI160_ACC_RANGE_4G         0x05
#define BMI160_ACC_RANGE_8G         0x08
#define BMI160_ACC_RANGE_16G        0x0C

//BMI160 Gyro Range
#define BMI160_GYRO_RANGE_2000      0x00
#define BMI160_GYRO_RANGE_1000      0x01
#define BMI160_GYRO_RANGE_500       0x02
#define BMI160_GYRO_RANGE_250       0x03
#define BMI160_GYRO_RANGE_125       0x04

#define BMM150_ADDR 0x10
#define BMM150_CHIP_ID_REG 0x40
#define BMM150_SOFT_RESET_BITS 0x82
#define BMM150_POWER_CONTROL_BIT 0x01
#define BMM150_PWR_CTRL 0x4B
#define BMM150_OPMODE 0x4C
#define BMM150_DATA_RATE_10HZ (0x00 << 3)
#define BMM150_NORMAL_MODE 0x00
#define BMM150_DATA_READY_REG 0x48
#define BMM150_DATA_READY_BIT 0x01
#define DATAX_LSB 0x42
#define DATAX_MSB 0x43

/*************************************Defines***************************************/

/******************************Data Type Definitions********************************/
/******************************Data Type Definitions********************************/

/****************************Data Structure Definitions*****************************/
/****************************Data Structure Definitions*****************************/

/***********************************Externs*****************************************/
/***********************************Externs*****************************************/

/********************************Public Variables***********************************/
/********************************Public Variables***********************************/

/********************************Public Functions***********************************/

void BMI160_Init(void);
void BMI160_WriteRegister(uint8_t addr, uint8_t data);
uint8_t BMI160_ReadRegister(uint8_t addr);
void BMI160_MultiReadRegister(uint8_t addr, uint8_t* data, uint8_t num_bytes);
int16_t BMI160_AccelXGetResult();
int16_t BMI160_AccelYGetResult();
int16_t BMI160_AccelZGetResult();
int16_t BMI160_GyroXGetResult();
int16_t BMI160_GyroYGetResult();
int16_t BMI160_GyroZGetResult();
int16_t BMI160_MagXGetResult();
int16_t BMI160_MagYGetResult();
int16_t BMI160_MagZGetResult();
void BMI160_AccelXYZGetResult(uint16_t* data);
void BMI160_GyroXYZGetResult(uint16_t* data);
void BMI160_MagXYZGetResult(uint16_t* data);
uint8_t BMI160_GetDataStatus();

void BMI160_Enable_BMM150();
void BMI160_ConfigBMM150(void);
int16_t BMI160_ReadMagX(void);
void BMI160_AuxAutoReadConfig(void);

/********************************Public Functions***********************************/

/*******************************Private Variables***********************************/
/*******************************Private Variables***********************************/

/*******************************Private Functions***********************************/
/*******************************Private Functions***********************************/

#endif /* MULTIMOD_BMI160_H_ */



