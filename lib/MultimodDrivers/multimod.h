#ifndef MULTIMOD_H_
#define MULTIMOD_H_

#include "multimod_BMI160.h"
#include "GFX_Library.h"
#include "multimod_i2c.h"
#include "multimod_joystick.h"
#include "multimod_OPT3001.h"
#include "multimod_PCA9956b.h"
#include "multimod_uart.h"
#include "multimod_ST7789.h"
#include "multimod_spi.h"
#include "multimod_buttons.h"
//#include "multimod_mic.h"
//#include "multimod_dac.h"
#include "multimod_PCA9555.h"

static void multimod_init() {
    UART_Init();
    SPI_Init(SSI0_BASE);
    I2C_Init(I2C1_BASE);

    BMI160_Init();
    OPT3001_Init();
    MultimodButtons_Init();
    LaunchpadButtons_Init();
    LaunchpadLED_Init();
    LaunchpadLED_PWM_OFF();
    JOYSTICK_Init();
    JOYSTICK_IntEnable();

    ST7789_Init();
    ST7789_BackLight_on();
    ST7789_Fill(ST7789_BLACK);



}

#endif /* MULTIMOD_H_ */
