#pragma once

#include <furi_hal_gpio.h>
#include <furi_hal_resources.h>

/**
 * @file board_config.h
 * @brief Hardware Abstraction and Pinout Configuration for DIY Flipper Zero
 * @author AJ60 (https://github.com/AJ60)
 * 
 * Target Architecture: STM32WB55CGU6 (UFQFPN48 / WeAct Studio Core Board)
 * Platform: Flipper_OLED_PCF8574_PN532
 */

#ifdef __cplusplus
extern "C" {
#endif

/* ========================================================================== */
/* DISPLAY SUBSYSTEM CONFIGURATION                                            */
/* ========================================================================== */
#define BOARD_DISPLAY_SSD1306 1
#define BOARD_DISPLAY_SH1106  2
#define BOARD_DISPLAY_ST7565R 3

#ifndef BOARD_DISPLAY_TYPE
#define BOARD_DISPLAY_TYPE BOARD_DISPLAY_SH1106
#endif

/* SH1106 has 132x64 RAM with a 2-pixel horizontal column offset */
#if(BOARD_DISPLAY_TYPE == BOARD_DISPLAY_SH1106)
#define BOARD_OLED_COL_OFFSET 2U
#else
#define BOARD_OLED_COL_OFFSET 0U
#endif

#define BOARD_OLED_I2C_ADDR_7BIT  0x3CU
#define BOARD_OLED_I2C_ADDR_8BIT  (BOARD_OLED_I2C_ADDR_7BIT << 1)
#define BOARD_OLED_I2C_TIMEOUT_MS 15U
#define BOARD_OLED_CHUNK_SIZE     129U /* 1 Control Byte (0x00/0x40) + 128 Data Bytes */

/* ========================================================================== */
/* PCF8574 / PCF8574A KEYPAD EXPANDER CONFIGURATION                           */
/* ========================================================================== */
/* Standard PCF8574 = 0x20, PCF8574A = 0x38 */
#ifndef BOARD_PCF8574_ADDR_7BIT
#define BOARD_PCF8574_ADDR_7BIT 0x20U
#endif
#define BOARD_PCF8574_ADDR_8BIT      (BOARD_PCF8574_ADDR_7BIT << 1)
#define BOARD_PCF8574_I2C_TIMEOUT_MS 10U

/* Keypad button bitmasks (P0-P5 active low inputs, P6-P7 outputs) */
#define PCF8574_PIN_UP          (1U << 0) /* P0 */
#define PCF8574_PIN_DOWN        (1U << 1) /* P1 */
#define PCF8574_PIN_LEFT        (1U << 2) /* P2 */
#define PCF8574_PIN_RIGHT       (1U << 3) /* P3 */
#define PCF8574_PIN_OK          (1U << 4) /* P4 */
#define PCF8574_PIN_BACK        (1U << 5) /* P5 */
#define PCF8574_PIN_AUX_OUT     (1U << 6) /* P6 (Optional Output) */
#define PCF8574_PIN_INPUT_MASK  0x3FU /* P0-P5 active low inputs */
#define PCF8574_PORT_RESET_BYTE 0xFFU /* Re-arm quasi-bidirectional pullups */

/* ========================================================================== */
/* PN532 NFC CONTROLLER CONFIGURATION                                         */
/* ========================================================================== */
#define BOARD_PN532_I2C_ADDR_7BIT  0x24U
#define BOARD_PN532_I2C_ADDR_8BIT  (BOARD_PN532_I2C_ADDR_7BIT << 1)
#define BOARD_PN532_I2C_TIMEOUT_MS 25U

/* ========================================================================== */
/* INA219 / INA226 POWER MONITOR CONFIGURATION                                */
/* ========================================================================== */
#define BOARD_INA_I2C_ADDR_7BIT 0x40U
#define BOARD_INA_I2C_ADDR_8BIT (BOARD_INA_I2C_ADDR_7BIT << 1)

/* ========================================================================== */
/* STM32WB55 HARDWARE PIN & BUS MAPPINGS                                      */
/* ========================================================================== */
#define BOARD_I2C_POWER_BUS    (&furi_hal_i2c_handle_power) /* I2C1: OLED, PCF8574, INA219 */
#define BOARD_I2C_EXTERNAL_BUS (&furi_hal_i2c_handle_external) /* I2C3: PN532 NFC */

/* Hardware interrupt lines */
#define BOARD_PCF8574_INT_PIN (&gpio_pcf_int) /* PB0 (EXTI0, active-low) */
#define BOARD_PN532_IRQ_PIN   (&gpio_nfc_irq_rfid_pull) /* PA2 (EXTI2, active-low) */
#define BOARD_CC1101_GDO0_PIN (&gpio_cc1101_g0) /* PA1 (EXTI1, RF demod) */
#define BOARD_CC1101_CS_PIN   (&gpio_subghz_cs) /* CC1101 Chip Select */

#ifdef __cplusplus
}
#endif
