#ifndef MULTIMOD_BMM150_H_
#define MULTIMOD_BMM150_H_

#include <stdint.h>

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

void BMM150_Init(void);
void BMM150_WriteRegister(uint8_t addr, uint8_t data);
uint8_t BMM150_ReadRegister(uint8_t addr);
void BMM150_MultiReadRegister(uint8_t addr, uint8_t* data, uint8_t num_bytes);
int16_t BMM150_DATAXGetResult(void);
uint8_t BMM150_GetChipID(void);

#endif /* MULTIMOD_BMM150_H_ */
