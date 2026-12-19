#pragma once

#include "driver/gpio.h"

/* Final pins from the hardware definition. */
#define LCD_SPI_CS_GPIO GPIO_NUM_15
#define LCD_SPI_SCL_GPIO GPIO_NUM_16
#define LCD_SPI_SDA_GPIO GPIO_NUM_17
#define LCD_RST_GPIO GPIO_NUM_18
#define LCD_BL_GPIO GPIO_NUM_7

#define LCD_PCLK_GPIO GPIO_NUM_9
#define LCD_VSYNC_GPIO GPIO_NUM_5
#define LCD_HSYNC_GPIO GPIO_NUM_8
#define LCD_DE_GPIO GPIO_NUM_4

#define LCD_H_RES 376
#define LCD_V_RES 960

#define LCD_SYNC_MODE_DE 1
#define LCD_SYNC_MODE_HV 0
#define LCD_PCLK_HZ 16000000U
#define LCD_HSYNC_PULSE_WIDTH 2
#define LCD_HSYNC_BACK_PORCH 27
#define LCD_HSYNC_FRONT_PORCH 8
#define LCD_VSYNC_PULSE_WIDTH 2
#define LCD_VSYNC_BACK_PORCH 9
#define LCD_VSYNC_FRONT_PORCH 9

#define LCD_HSYNC_IDLE_LOW false
#define LCD_VSYNC_IDLE_LOW false
#define LCD_DE_IDLE_HIGH false
#define LCD_PCLK_ACTIVE_NEG true
#define LCD_PCLK_IDLE_HIGH 0
