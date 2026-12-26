#include <core/common_defines.h>
#include <furi_hal_resources.h>
#include <furi_hal_light.h>
#include <furi_hal_pcf8574.h>
#include <furi_hal_i2c.h>
#include <furi_hal_i2c_config.h>
#include <stdint.h>
#include <momentum/momentum.h>
#include <rgb_backlight.h>
#include <u8g2_glue.h>
#include <gui/gui.h>
#include <gui/gui_i.h>

#include <furi_hal_power.h>

#define LED_CURRENT_RED   (50u)
#define LED_CURRENT_GREEN (50u)
#define LED_CURRENT_BLUE  (50u)
#define LED_CURRENT_WHITE (150u)

void furi_hal_light_init(void) {
    // Initialize RGB LED on PCF8574
    furi_hal_pcf8574_led_init();
}

void furi_hal_light_set(Light light, uint8_t value) {
    if(furi_hal_power_is_shutdown() || FURI_IS_ISR()) {
        return;
    }
    // PCF8574 only supports on/off, not PWM brightness
    bool on = value > 0;

    if(light & LightRed) {
        furi_hal_pcf8574_led_set_red(on);
    }
    if(light & LightGreen) {
        furi_hal_pcf8574_led_set_green(on);
    }
    if(light & LightBlue) {
        furi_hal_pcf8574_led_set_blue(on);
    }
    if(light & LightBacklight) {
        bool was_sleeping = display_is_sleeping;
        display_is_sleeping = !on;
        if(furi_record_exists(RECORD_GUI)) {
            Gui* gui = furi_record_open(RECORD_GUI);
            gui_lock(gui);
            if(on) {
                u8g2_SetPowerSave(&gui->canvas->fb, 0);
                uint8_t ev = (value >= 128) ?
                                 0xCF :
                                 (uint8_t)(0x15 + ((uint32_t)value * (0xCF - 0x15)) / 128);
                u8g2_SetContrast(&gui->canvas->fb, ev);
            } else {
                u8g2_SetPowerSave(&gui->canvas->fb, 1);
            }
            gui_unlock(gui);
            furi_record_close(RECORD_GUI);
        }
        if(was_sleeping && on) {
            display_needs_reinit = true;
        }
        if(momentum_settings.rgb_backlight) {
            rgb_backlight_update(value, false);
        }
    }
}

void furi_hal_light_blink_start(Light light, uint8_t brightness, uint16_t on_time, uint16_t period) {
    // PCF8574 doesn't support hardware blinking, so just turn LED on at max brightness
    UNUSED(brightness);
    UNUSED(on_time);
    UNUSED(period);
    furi_hal_light_set(light, 0xFF);
}

void furi_hal_light_blink_stop(void) {
    // Stop blinking by turning LED off
    furi_hal_pcf8574_led_off();
}

void furi_hal_light_blink_set_color(Light light) {
    // For PCF8574, just set the LED color (on/off)
    bool red = (light & LightRed) != 0;
    bool green = (light & LightGreen) != 0;
    bool blue = (light & LightBlue) != 0;
    furi_hal_pcf8574_led_set_color(red, green, blue);
}

void furi_hal_light_sequence(const char* sequence) {
    if(!sequence) return;
    do {
        switch(*sequence) {
        case 'R':
            furi_hal_light_set(LightRed, 0xFF);
            break;
        case 'r':
            furi_hal_light_set(LightRed, 0x00);
            break;
        case 'G':
            furi_hal_light_set(LightGreen, 0xFF);
            break;
        case 'g':
            furi_hal_light_set(LightGreen, 0x00);
            break;
        case 'B':
            furi_hal_light_set(LightBlue, 0xFF);
            break;
        case 'b':
            furi_hal_light_set(LightBlue, 0x00);
            break;
        case 'W':
            furi_hal_light_set(LightBacklight, 0xFF);
            break;
        case 'w':
            furi_hal_light_set(LightBacklight, 0x00);
            break;
        case '.':
            furi_delay_ms(250);
            break;
        case '-':
            furi_delay_ms(500);
            break;
        default:
            break;
        }
        sequence++;
    } while(*sequence != 0);
}

void furi_hal_light_oled_set_invert(bool invert) {
    if(FURI_IS_ISR()) {
        return;
    }
    if(furi_record_exists(RECORD_GUI)) {
        Gui* gui = furi_record_open(RECORD_GUI);
        gui_lock(gui);
        u8x8_d_ssd1306_set_invert(&gui->canvas->fb.u8x8, invert);
        gui_unlock(gui);
        furi_record_close(RECORD_GUI);
    }
}
