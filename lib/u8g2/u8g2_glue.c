#include "u8g2_glue.h"
#include <applications/services/notification/notification_app.h>
#include <toolbox/saved_struct.h>
#include <notification/notification_settings_filename.h>

#include <furi.h>
#include <storage/storage.h>
#include <furi_hal.h>

// SSD1306 "Electronic Volume" (contrast) is an 8-bit register (0x00-0xFF).
// The old 32/28 values were ST7565-era 6-bit EV numbers; on the SSD1306 they
// rendered at ~12.5% brightness. 0xCF matches the u8g2 library init used by
// the GUI (u8x8_d_ssd1306_128x64_noname sends 0x81 0xCF), so the custom init
// used by the display-test app now produces the same brightness. The MGG/ERC
// split is kept only for history; both map to the same value on this board.
#define CONTRAST_ERC 0xCF
#define CONTRAST_MGG 0xCF

// SSD1306 I2C address - scanner detected at 0x3C
#define SSD1306_I2C_ADDRESS 0x3C

volatile bool display_needs_reinit = false;
volatile bool display_is_sleeping = false;

extern FuriMutex* furi_hal_i2c_bus_power_mutex;

static volatile bool s_display_is_present = false;
static volatile bool s_display_checked = false;
static uint32_t s_last_display_check_tick = 0;

bool u8g2_display_is_connected(void) {
    if(s_display_is_present) {
        return true;
    }
    uint32_t now = furi_get_tick();
    // Only skip the scan when the panel is known present AND recently checked.
    // A scan that ran but found nothing must retry immediately instead of
    // waiting the full 3s cooldown — a panel warming up or sharing the I2C
    // power bus needs a prompt retry, not a 3s blind spot.
    if(s_display_checked && s_display_is_present && (now - s_last_display_check_tick < 3000)) {
        return true;
    }
    if(!furi_hal_i2c_bus_power_mutex || FURI_IS_ISR()) {
        return false;
    }
    s_last_display_check_tick = now;
    furi_hal_i2c_acquire(&furi_hal_i2c_handle_power);
    bool ready =
        furi_hal_i2c_is_device_ready(&furi_hal_i2c_handle_power, (SSD1306_I2C_ADDRESS << 1), 2);
    if(!ready) {
        ready = furi_hal_i2c_is_device_ready(&furi_hal_i2c_handle_power, (0x3D << 1), 2);
    }
    furi_hal_i2c_release(&furi_hal_i2c_handle_power);
    s_display_checked = true;
    if(ready) {
        s_display_is_present = true;
        display_needs_reinit = true;
        FURI_LOG_I("U8G2", "SSD1306 OLED display detected on I2C power bus");
    }
    return ready;
}

bool u8g2_display_ensure_connected(void) {
    // Force a detection pass even inside the 3s cooldown window. Resetting the
    // last-check tick makes the guard in u8g2_display_is_connected() treat this
    // as a cold scan, so the panel is powered up on the very first GUI init
    // instead of waiting for a later draw. Cheap once s_display_is_present is set
    // (that path returns true before touching the I2C bus).
    s_last_display_check_tick = 0;
    return u8g2_display_is_connected();
}

uint8_t u8g2_gpio_and_delay_stm32(u8x8_t* u8x8, uint8_t msg, uint8_t arg_int, void* arg_ptr) {
    UNUSED(u8x8);
    UNUSED(arg_ptr);
    switch(msg) {
    case U8X8_MSG_GPIO_AND_DELAY_INIT:
        /* HAL initialization contains all what we need so we can skip this part. */
        break;
    case U8X8_MSG_DELAY_MILLI:
        furi_delay_ms(arg_int);
        break;
    case U8X8_MSG_DELAY_10MICRO:
        furi_delay_us(10);
        break;
    case U8X8_MSG_DELAY_100NANO:
        // Faster timing for better responsiveness
        __NOP();
        break;
    case U8X8_MSG_GPIO_RESET:
        // SSD1306 typically doesn't require reset
        break;
    case U8X8_MSG_GPIO_I2C_CLOCK:
        // Software I2C - control SCL pin (PA9)
        if(arg_int) {
            furi_hal_gpio_init_simple(&gpio_i2c_1_scl, GpioModeInput);
        } else {
            furi_hal_gpio_init_simple(&gpio_i2c_1_scl, GpioModeOutputOpenDrain);
            furi_hal_gpio_write(&gpio_i2c_1_scl, false);
        }
        break;
    case U8X8_MSG_GPIO_I2C_DATA:
        // Software I2C - control SDA pin (PB9)
        if(arg_int) {
            furi_hal_gpio_init_simple(&gpio_i2c_1_sda, GpioModeInput);
        } else {
            furi_hal_gpio_init_simple(&gpio_i2c_1_sda, GpioModeOutputOpenDrain);
            furi_hal_gpio_write(&gpio_i2c_1_sda, false);
        }
        break;
    default:
        return 0;
    }

    return 1;
}

/**
 * Hardware I2C byte callback for u8g2 library with SSD1306 OLED
 * 
 * WHY THIS WORKS vs PREVIOUS ATTEMPTS:
 * 
 * SSD1306 I2C Protocol Requirements:
 * - Every I2C transaction must include: [Control Byte] + [Data Bytes]
 * - Control byte: 0x00 for commands, 0x40 for data
 * - All bytes must be sent in ONE continuous I2C transaction
 * 
 * Previous Implementation Problem:
 * - Called furi_hal_i2c_tx() on every U8X8_MSG_BYTE_SEND
 * - This created multiple separate I2C transactions
 * - SSD1306 requires control byte + data in SINGLE transaction
 * - Result: Display received malformed commands → black screen
 * 
 * Current Implementation Solution:
 * - Accumulates ALL bytes in buffer between START_TRANSFER and END_TRANSFER
 * - Sends complete buffer as ONE I2C transaction at END_TRANSFER
 * - The u8x8_cad_ssd13xx_fast_i2c CAD layer handles control byte injection
 * - Result: Display receives properly formatted I2C data → works perfectly
 * 
 * Flow Example:
 * 1. CAD: START_TRANSFER → acquire I2C bus, reset buffer
 * 2. CAD: SEND [0x00, 0xAE] → accumulate in buffer (command: display off)
 * 3. CAD: END_TRANSFER → send buffer via hw I2C, release bus
 * 
 * Performance: ~4x faster than software I2C bit-banging
 */
#define OLED_I2C_TIMEOUT_MS     15U
#define OLED_I2C_CHUNK_CAPACITY 129U /* 1 Control Byte (0x00/0x40) + 128 Page Bytes */

static bool u8g2_oled_flush_chunk(u8x8_t* u8x8, uint8_t* buf, uint16_t* len, uint8_t ctrl_byte) {
    if(*len <= 1) {
        *len = 0;
        return true;
    }
    bool ok = furi_hal_i2c_tx(
        &furi_hal_i2c_handle_power, u8x8_GetI2CAddress(u8x8), buf, *len, OLED_I2C_TIMEOUT_MS);
    if(!ok) {
        *len = 0;
        if(s_display_is_present) {
            s_display_is_present = false;
            display_needs_reinit = true;
        }
        return false;
    }
    buf[0] = ctrl_byte;
    *len = 1;
    return true;
}

/**
 * Hardware I2C byte callback for u8g2 library with SSD1306 OLED
 * 
 * Non-blocking chunked streaming prevents buffer truncation and eliminates
 * I2C bus lockup on disconnected or wedged displays.
 */
uint8_t u8x8_byte_hw_i2c_stm32(u8x8_t* u8x8, uint8_t msg, uint8_t arg_int, void* arg_ptr) {
    static uint8_t buffer[OLED_I2C_CHUNK_CAPACITY];
    static uint16_t buf_idx = 0;
    static uint8_t ctrl_byte = 0;
    static bool s_bus_acquired = false;

    switch(msg) {
    case U8X8_MSG_BYTE_SEND: {
        if(!s_bus_acquired) return 0;
        uint8_t* data = (uint8_t*)arg_ptr;
        size_t remaining = arg_int;

        while(remaining > 0) {
            if(buf_idx == 0) {
                ctrl_byte = *data;
            }
            size_t space = OLED_I2C_CHUNK_CAPACITY - buf_idx;
            size_t copy_len = (remaining < space) ? remaining : space;

            memcpy(&buffer[buf_idx], data, copy_len);
            buf_idx += copy_len;
            data += copy_len;
            remaining -= copy_len;

            if(buf_idx == OLED_I2C_CHUNK_CAPACITY) {
                if(!u8g2_oled_flush_chunk(u8x8, buffer, &buf_idx, ctrl_byte)) {
                    furi_hal_i2c_release(&furi_hal_i2c_handle_power);
                    s_bus_acquired = false;
                    return 0;
                }
            }
        }
        break;
    }
    case U8X8_MSG_BYTE_INIT:
        break;
    case U8X8_MSG_BYTE_SET_DC:
        // Not used for I2C
        break;
    case U8X8_MSG_BYTE_START_TRANSFER:
        if(!u8g2_display_is_connected()) {
            buf_idx = 0;
            return 1;
        }
        furi_hal_i2c_acquire(&furi_hal_i2c_handle_power);
        s_bus_acquired = true;
        buf_idx = 0;
        break;
    case U8X8_MSG_BYTE_END_TRANSFER:
        if(!s_bus_acquired) {
            buf_idx = 0;
            return 1;
        }
        s_bus_acquired = false;
        if(s_display_is_present && buf_idx > 0) {
            if(buf_idx > 1 || (buf_idx == 1 && ctrl_byte == 0x00)) {
                bool ok = furi_hal_i2c_tx(
                    &furi_hal_i2c_handle_power,
                    u8x8_GetI2CAddress(u8x8),
                    buffer,
                    buf_idx,
                    OLED_I2C_TIMEOUT_MS);
                if(!ok && s_display_is_present) {
                    s_display_is_present = false;
                    display_needs_reinit = true;
                }
            }
        }
        buf_idx = 0;
        furi_hal_i2c_release(&furi_hal_i2c_handle_power);
        break;
    default:
        return 0;
    }

    return 1;
}

#define ST756X_CMD_ON_OFF            0b10101110 /**< 0:0 Switch Display ON/OFF: last bit */
#define ST756X_CMD_SET_LINE          0b01000000 /**< 0:0 Set Start Line: last 6 bits  */
#define ST756X_CMD_SET_PAGE          0b10110000 /**< 0:0 Set Page address: last 4 bits */
#define ST756X_CMD_SET_COLUMN_MSB    0b00010000 /**< 0:0 Set Column MSB: last 4 bits */
#define ST756X_CMD_SET_COLUMN_LSB    0b00000000 /**< 0:0 Set Column LSB: last 4 bits */
#define ST756X_CMD_SEG_DIRECTION     0b10100000 /**< 0:0 Reverse scan direction of SEG: last bit */
#define ST756X_CMD_INVERSE_DISPLAY   0b10100110 /**< 0:0 Invert display: last bit */
#define ST756X_CMD_ALL_PIXEL_ON      0b10100100 /**< 0:0 Set all pixel on: last bit */
#define ST756X_CMD_BIAS_SELECT       0b10100010 /**< 0:0 Select 1/9(0) or 1/7(1) bias: last bit */
#define ST756X_CMD_R_M_W             0b11100000 /**< 0:0 Enter Read Modify Write mode: read+0, write+1 */
#define ST756X_CMD_END               0b11101110 /**< 0:0 Exit Read Modify Write mode */
#define ST756X_CMD_RESET             0b11100010 /**< 0:0 Software Reset */
#define SSD1306_CMD_ON_OFF           0b10101110 /**< 0:0 Switch Display ON/OFF: last bit */
#define SSD1306_CMD_SET_LINE         0b01000000 /**< 0:0 Set Start Line: last 6 bits  */
#define SSD1306_CMD_SET_PAGE         0b10110000 /**< 0:0 Set Page address: last 4 bits */
#define SSD1306_CMD_SET_COLUMN_MSB   0b00010000 /**< 0:0 Set Column MSB: last 4 bits */
#define SSD1306_CMD_SET_COLUMN_LSB   0b00000000 /**< 0:0 Set Column LSB: last 4 bits */
#define SSD1306_CMD_SEG_DIRECTION    0b10100000 /**< 0:0 Reverse scan direction of SEG: last bit */
#define SSD1306_CMD_INVERSE_DISPLAY  0b10100110 /**< 0:0 Invert display: last bit */
#define SSD1306_CMD_ALL_PIXEL_ON     0b10100100 /**< 0:0 Set all pixel on: last bit */
#define SSD1306_CMD_BIAS_SELECT      0b10100010 /**< 0:0 Select 1/9(0) or 1/7(1) bias: last bit */
#define SSD1306_CMD_R_M_W            0b11100000 /**< 0:0 Enter Read Modify Write mode: read+0, write+1 */
#define SSD1306_CMD_END              0b11101110 /**< 0:0 Exit Read Modify Write mode */
#define SSD1306_CMD_RESET            0b11100010 /**< 0:0 Software Reset */
#define SSD1306_CMD_COM_DIRECTION    0b11000000 /**< 0:0 Com direction reverse: +0b1000 */
#define SSD1306_CMD_POWER_CONTROL    0b00101000 /**< 0:0 Power control: last 3 bits VB:VR:VF */
#define SSD1306_CMD_REGULATION_RATIO 0b00100000 /**< 0:0 Regulation resistor ration: last 3bits */
#define SSD1306_CMD_SET_EV \
    0b10000001 /**< 0:0 Set electronic volume: 8 bits in next byte (SSD1306) */
#define SSD1306_CMD_SET_BOOSTER \
    0b11111000 /**< 0:0 Set Booster level, 4X(0) or 5X(1): last bit in next byte */
#define SSD1306_CMD_NOP 0b11100011 /**< 0:0 No operation */

static const uint8_t u8x8_d_ssd1306_powersave0_seq[] = {
    U8X8_START_TRANSFER(), /* enable chip */
    U8X8_C(0xA4), /* Entire Display ON: OFF (Normal Display) */
    U8X8_C(0xAF), /* Display ON */
    U8X8_END_TRANSFER(), /* disable chip */
    U8X8_END() /* end of sequence */
};

static const uint8_t u8x8_d_ssd1306_powersave1_seq[] = {
    U8X8_START_TRANSFER(), /* enable chip */
    U8X8_C(0xAE), /* Display OFF */
    U8X8_C(0xA4), /* Entire Display ON: OFF (Normal Display) */
    U8X8_END_TRANSFER(), /* disable chip */
    U8X8_END() /* end of sequence */
};

static const uint8_t u8x8_d_ssd1306_flip0_seq[] = {
    U8X8_START_TRANSFER(), /* enable chip, delay is part of the transfer start */
    U8X8_C(0x0a1), /* segment remap a0/a1*/
    U8X8_C(0x0c0), /* c0: scan dir normal, c8: reverse */
    U8X8_END_TRANSFER(), /* disable chip */
    U8X8_END() /* end of sequence */
};

static const uint8_t u8x8_d_ssd1306_flip1_seq[] = {
    U8X8_START_TRANSFER(), /* enable chip, delay is part of the transfer start */
    U8X8_C(0x0a0), /* segment remap a0/a1*/
    U8X8_C(0x0c8), /* c0: scan dir normal, c8: reverse */
    U8X8_END_TRANSFER(), /* disable chip */
    U8X8_END() /* end of sequence */
};

static const u8x8_display_info_t u8x8_ssd1306_128x64_display_info = {
    .chip_enable_level = 0,
    .chip_disable_level = 1,
    .post_chip_enable_wait_ns = 150, /* st7565 datasheet, table 26, tcsh */
    .pre_chip_disable_wait_ns = 50, /* st7565 datasheet, table 26, tcss */
    .reset_pulse_width_ms = 1,
    .post_reset_wait_ms = 1,
    .sda_setup_time_ns = 50, /* st7565 datasheet, table 26, tsds */
    .sck_pulse_width_ns =
        120, /* half of cycle time (100ns according to datasheet), AVR: below 70: 8 MHz, >= 70 --> 4MHz clock */
    .sck_clock_hz =
        4000000UL, /* since Arduino 1.6.0, the SPI bus speed in Hz. Should be  1000000000/sck_pulse_width_ns */
    .spi_mode = 0, /* active high, rising edge */
    .i2c_bus_clock_100kHz = 4,
    .data_setup_time_ns = 40, /* st7565 datasheet, table 24, tds8 */
    .write_pulse_width_ns = 80, /* st7565 datasheet, table 24, tcclw */
    .tile_width = 16, /* width of 16*8=128 pixel */
    .tile_height = 8,
    .default_x_offset = 0,
    .flipmode_x_offset = 4,
    .pixel_width = 128,
    .pixel_height = 64};

static uint8_t u8g2_get_oled_driver(void) {
    // Safe default for boot: SH1106
    uint8_t driver = NotificationOledDriverSH1106;

    if(!furi_record_exists(RECORD_STORAGE)) {
        return driver;
    }

    NotificationSettings settings = {0};
    settings.oled_driver = NotificationOledDriverSH1106;

    if(saved_struct_load(
           NOTIFICATION_SETTINGS_PATH,
           &settings,
           sizeof(NotificationSettings),
           NOTIFICATION_SETTINGS_MAGIC,
           NOTIFICATION_SETTINGS_VERSION)) {
        if(settings.oled_driver <= NotificationOledDriverST7567S) {
            driver = settings.oled_driver;
        }
    }

    // DIY board uses I2C SH1106/SSD1306 only; legacy ST7567S setting maps to SH1106.
    if(driver == NotificationOledDriverST7567S) {
        driver = NotificationOledDriverSH1106;
    }

    return driver;
}

uint8_t u8x8_d_ssd1306_common(u8x8_t* u8x8, uint8_t msg, uint8_t arg_int, void* arg_ptr) {
    uint8_t x, c;
    uint8_t* ptr;

    switch(msg) {
    case U8X8_MSG_DISPLAY_DRAW_TILE:
        u8x8_cad_StartTransfer(u8x8);

        x = ((u8x8_tile_t*)arg_ptr)->x_pos;
        x *= 8;
        x += u8x8->x_offset;
        u8x8_cad_SendCmd(u8x8, 0x010 | (x >> 4));
        u8x8_cad_SendCmd(u8x8, 0x000 | (x & 15));
        u8x8_cad_SendCmd(u8x8, 0x0b0 | (((u8x8_tile_t*)arg_ptr)->y_pos));

        c = ((u8x8_tile_t*)arg_ptr)->cnt;
        c *= 8;
        ptr = ((u8x8_tile_t*)arg_ptr)->tile_ptr;
        /* 
                The following if condition checks the hardware limits of the st7565 
                controller: It is not allowed to write beyond the display limits.
                This is in fact an issue within flip mode.
            */
        if(c + x > 132u) {
            c = 132u;
            c -= x;
        }

        do {
            u8x8_cad_SendData(
                u8x8, c, ptr); /* note: SendData can not handle more than 255 bytes */
            arg_int--;
        } while(arg_int > 0);

        u8x8_cad_EndTransfer(u8x8);
        break;
    case U8X8_MSG_DISPLAY_SET_POWER_SAVE:
        if(arg_int == 0)
            u8x8_cad_SendSequence(u8x8, u8x8_d_ssd1306_powersave0_seq);
        else
            u8x8_cad_SendSequence(u8x8, u8x8_d_ssd1306_powersave1_seq);
        break;
#ifdef U8X8_WITH_SET_CONTRAST
    case U8X8_MSG_DISPLAY_SET_CONTRAST:
        u8x8_cad_StartTransfer(u8x8);
        u8x8_cad_SendCmd(u8x8, SSD1306_CMD_SET_EV);
        u8x8_cad_SendArg(u8x8, arg_int); /* SSD1306 EV is 8-bit (0-255), no ST7565 >> 2 */
        u8x8_cad_EndTransfer(u8x8);
        break;
#endif
    default:
        return 0;
    }
    return 1;
}

void u8x8_d_ssd1306_init(u8x8_t* u8x8, uint8_t contrast, uint8_t regulation_ratio, bool bias) {
    UNUSED(regulation_ratio);
    UNUSED(bias);

    u8x8_cad_StartTransfer(u8x8);
    // Set Contrast (EV) cleanly on SSD1306 without sending illegal ST7565 commands
    u8x8_cad_SendCmd(u8x8, SSD1306_CMD_SET_EV);
    u8x8_cad_SendArg(u8x8, contrast);
    u8x8_cad_EndTransfer(u8x8);
}

void u8x8_d_ssd1306_set_contrast(u8x8_t* u8x8, int32_t contrast_val) {
    uint8_t contrast;
    if(contrast_val > 0 && contrast_val <= 255) {
        contrast = (uint8_t)contrast_val;
    } else {
        uint8_t base_contrast = (furi_hal_version_get_hw_display() == FuriHalVersionDisplayMgg) ?
                                    CONTRAST_MGG :
                                    CONTRAST_ERC;
        int32_t c = (int32_t)base_contrast + contrast_val;
        if(c < 1) c = 1;
        if(c > 255) c = 255;
        contrast = (uint8_t)c;
    }

    u8x8_cad_StartTransfer(u8x8);
    u8x8_cad_SendCmd(u8x8, SSD1306_CMD_SET_EV);
    u8x8_cad_SendArg(u8x8, contrast);
    u8x8_cad_EndTransfer(u8x8);
}

void u8x8_d_ssd1306_set_invert(u8x8_t* u8x8, bool invert) {
    u8x8_cad_StartTransfer(u8x8);
    u8x8_cad_SendCmd(u8x8, invert ? 0xA7 : 0xA6);
    u8x8_cad_EndTransfer(u8x8);
}

uint8_t u8x8_d_ssd1306_flipper(u8x8_t* u8x8, uint8_t msg, uint8_t arg_int, void* arg_ptr) {
    /* call common procedure first and handle messages there */
    if(u8x8_d_ssd1306_common(u8x8, msg, arg_int, arg_ptr) == 0) {
        /* msg not handled, then try here */
        switch(msg) {
        case U8X8_MSG_DISPLAY_SETUP_MEMORY:
            u8x8_d_helper_display_setup_memory(u8x8, &u8x8_ssd1306_128x64_display_info);
            break;
        case U8X8_MSG_DISPLAY_INIT:
            u8x8_d_helper_display_init(u8x8);
            FuriHalVersionDisplay display = furi_hal_version_get_hw_display();
            if(display == FuriHalVersionDisplayMgg) {
                /* Legacy MGG branch — this board runs SSD1306/SH1106 only.
                 * Contrast is the 8-bit SSD1306 EV (CONTRAST_MGG = 0xCF);
                 * bias/regulation_ratio are no-ops retained for display-test. */
                u8x8_d_ssd1306_init(u8x8, CONTRAST_MGG, 0b110, false);
            } else {
                /* Default branch: SSD1306/SH1106 on this board. 8-bit EV
                 * contrast CONTRAST_ERC = 0xCF. */
                u8x8_d_ssd1306_init(u8x8, CONTRAST_ERC, 0b101, false);
            }
            break;
        case U8X8_MSG_DISPLAY_SET_FLIP_MODE:
            if(arg_int == 0) {
                u8x8_cad_SendSequence(u8x8, u8x8_d_ssd1306_flip1_seq);
                u8x8->x_offset = u8x8->display_info->default_x_offset;
            } else {
                u8x8_cad_SendSequence(u8x8, u8x8_d_ssd1306_flip0_seq);
                u8x8->x_offset = u8x8->display_info->flipmode_x_offset;
            }
            break;
        default:
            /* msg unknown */
            return 0;
        }
    }
    return 1;
}

void u8g2_Setup_ssd1306_flipper(
    u8g2_t* u8g2,
    const u8g2_cb_t* rotation,
    u8x8_msg_cb byte_cb,
    u8x8_msg_cb gpio_and_delay_cb) {
    uint8_t tile_buf_height;
    uint8_t* buf;
    UNUSED(byte_cb);

    const uint8_t oled_driver = u8g2_get_oled_driver();
    const u8x8_msg_cb display_cb = (oled_driver == NotificationOledDriverSSD1306) ?
                                       u8x8_d_ssd1306_128x64_noname :
                                       u8x8_d_sh1106_128x64_noname;

    u8g2_SetupDisplay(
        u8g2, display_cb, u8x8_cad_ssd13xx_fast_i2c, u8x8_byte_hw_i2c_stm32, gpio_and_delay_cb);
    u8x8_SetI2CAddress(&u8g2->u8x8, SSD1306_I2C_ADDRESS << 1);

    buf = u8g2_m_16_8_f(&tile_buf_height);
    u8g2_SetupBuffer(u8g2, buf, tile_buf_height, u8g2_ll_hvline_vertical_top_lsb, rotation);
}
