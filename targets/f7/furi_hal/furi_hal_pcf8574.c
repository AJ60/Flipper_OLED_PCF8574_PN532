#include "furi_hal_pcf8574.h"
#include <board_config.h>
#include <furi.h>
#include <furi_hal_i2c.h>
#include <furi_hal_i2c_config.h>
#include <furi_hal_resources.h>
#include <furi_hal_interrupt.h>
#include <furi_hal_gpio.h>
#include <furi_hal_bus.h>
#include <stm32wbxx_ll_rcc.h>
#include <stm32wbxx_ll_cortex.h>

#define TAG "FuriHalPCF8574"

// PCF8574 typical 7-bit address
#define PCF8574_DEFAULT_ADDR 0x20

// Static driver state — not exposed globally
static const FuriHalI2cBusHandle* pcf8574_bus = NULL;
static uint8_t pcf8574_addr = PCF8574_DEFAULT_ADDR;
// Output shadow: the bits the driver last wrote to pins that are used as
// outputs (e.g. vibro P6). Bits of pins declared as inputs (see
// pcf8574_input_mask) are never stored here — adopting an input pin's live
// level (e.g. a pressed active-low button) into this shadow would make the
// next read-modify-write drive that pin low and latch the button.
static uint8_t pcf8574_current_state = 0xFF;
// Pins configured as inputs via furi_hal_pcf8574_configure_interrupts(). Such
// pins must always be written as 1 (quasi-bidirectional weak pull-up); writing
// a 0 turns them into strong outputs, which would hold a released button low.
static uint8_t pcf8574_input_mask = 0;
static GpioExtiCallback pcf8574_int_cb = NULL;
static void* pcf8574_int_ctx = NULL;
static bool pcf8574_is_initialized = false;

// Resolve the bus used for all transactions: the bus explicitly set via
// furi_hal_pcf8574_set_i2c_bus() if any, otherwise the power bus (I2C1),
// which also hosts the OLED and INA219 on this board.
static const FuriHalI2cBusHandle* pcf8574_get_bus(void) {
    return pcf8574_bus ? pcf8574_bus : &furi_hal_i2c_handle_power;
}

// Build the byte that is actually written to the chip: output bits come from
// the given shadow state, input bits are always forced high. This is what
// makes the read-modify-write in write_pin/write_port safe against
// concurrently changing button pins.
static uint8_t pcf8574_compose_byte(uint8_t state) {
    return (uint8_t)((state & (uint8_t)~pcf8574_input_mask) | pcf8574_input_mask);
}

// Functional detection probe for a candidate 7-bit address.
// Verifies that the candidate device ACKs on I2C write and returns a valid
// byte on I2C read. Candidate list is restricted to PCF8574 (0x20-0x27) and
// PCF8574A (0x38-0x3F, excluding 0x3C/0x3D display addresses).
static bool pcf8574_probe_candidate(uint8_t addr) {
    const FuriHalI2cBusHandle* bus = pcf8574_get_bus();
    uint8_t dummy = 0;
    bool ok = false;

    furi_hal_i2c_acquire(bus);
    if(furi_hal_i2c_is_device_ready(bus, (uint8_t)(addr << 1), 10)) {
        ok = furi_hal_i2c_rx(bus, (uint8_t)(addr << 1), &dummy, 1, 10);
    }
    furi_hal_i2c_release(bus);

    return ok;
}

void furi_hal_pcf8574_set_i2c_bus(const FuriHalI2cBusHandle* bus_handle) {
    furi_check(bus_handle);
    pcf8574_bus = bus_handle;
    FURI_LOG_I(TAG, "PCF8574 I2C bus set");
}

extern FuriMutex* furi_hal_i2c_bus_power_mutex;

bool furi_hal_pcf8574_init(void) {
    // Idempotent: init is called from several boot paths (vibro, input service).
    // Re-running a full probe/write cycle would reset the port to 0xFF and
    // clobber any output state configured by whoever initialized first.
    if(pcf8574_is_initialized) {
        FURI_LOG_I(TAG, "PCF8574 already initialized at 0x%02X", pcf8574_addr);
        return true;
    }

    if(!furi_hal_i2c_bus_power_mutex || FURI_IS_ISR()) {
        FURI_LOG_D(TAG, "Cannot init PCF8574: I2C power bus not ready or called from ISR");
        return false;
    }

    const FuriHalI2cBusHandle* bus = pcf8574_get_bus();

    // PCF8574 addresses: 0x20..0x27
    // PCF8574A addresses: 0x38..0x3F (excluding 0x3C and 0x3D reserved for OLED display)
    uint8_t candidates[16];
    size_t cidx = 0;
    candidates[cidx++] = BOARD_PCF8574_ADDR_7BIT;
    for(uint8_t a = 0x20; a <= 0x27; a++) {
        if(a != BOARD_PCF8574_ADDR_7BIT) {
            candidates[cidx++] = a;
        }
    }
    for(uint8_t a = 0x38; a <= 0x3F; a++) {
        if(a == 0x3C || a == 0x3D) continue;
        candidates[cidx++] = a;
    }

    bool detected = false;
    uint8_t detected_addr = BOARD_PCF8574_ADDR_7BIT;

    for(size_t i = 0; i < cidx && !detected; i++) {
        if(pcf8574_probe_candidate(candidates[i])) {
            detected = true;
            detected_addr = candidates[i];
        }
    }

    if(!detected) {
        FURI_LOG_E(TAG, "PCF8574 not detected on I2C bus");
        return false;
    }

    pcf8574_addr = detected_addr;

    // Initialize pins:
    // P0-P5 are keypad buttons -> configured as quasi-bidirectional inputs (1)
    // P6 is vibro motor -> initialized to 0 (OFF) to prevent buzzing at boot
    // P7 is unused / ESP32 EN -> initialized to 1
    pcf8574_input_mask = PCF8574_PIN_INPUT_MASK;
    pcf8574_current_state = (uint8_t) ~(1u << 6);
    uint8_t init_byte = pcf8574_compose_byte(pcf8574_current_state);

    furi_hal_i2c_acquire(bus);
    bool res = furi_hal_i2c_tx(bus, (uint8_t)(pcf8574_addr << 1), &init_byte, 1, 100);
    furi_hal_i2c_release(bus);

    if(!res) {
        FURI_LOG_E(TAG, "Failed to initialize PCF8574 at 0x%02X", pcf8574_addr);
        return false;
    }

    pcf8574_is_initialized = true;
    FURI_LOG_I(TAG, "PCF8574 initialized at 0x%02X", pcf8574_addr);
    return true;
}

bool furi_hal_pcf8574_init_ex(uint8_t i2c_addr) {
    // Idempotent, same as furi_hal_pcf8574_init(). Note that if a previous
    // init already succeeded, the explicit address below is ignored in favor of
    // the already-bound one.
    if(pcf8574_is_initialized) {
        if(pcf8574_addr != i2c_addr) {
            FURI_LOG_W(
                TAG,
                "PCF8574 already initialized at 0x%02X, ignoring explicit request for 0x%02X",
                pcf8574_addr,
                i2c_addr);
        } else {
            FURI_LOG_I(TAG, "PCF8574 already initialized at 0x%02X", pcf8574_addr);
        }
        return true;
    }

    if(!furi_hal_i2c_bus_power_mutex || FURI_IS_ISR()) {
        FURI_LOG_D(TAG, "Cannot init PCF8574: I2C power bus not ready or called from ISR");
        return false;
    }

    if(pcf8574_probe_candidate(i2c_addr)) {
        pcf8574_addr = i2c_addr;
        pcf8574_input_mask = PCF8574_PIN_INPUT_MASK;
        pcf8574_current_state = (uint8_t) ~(1u << 6);
        uint8_t init_byte = pcf8574_compose_byte(pcf8574_current_state);
        const FuriHalI2cBusHandle* bus = pcf8574_get_bus();
        furi_hal_i2c_acquire(bus);
        bool res = furi_hal_i2c_tx(bus, (uint8_t)(pcf8574_addr << 1), &init_byte, 1, 100);
        furi_hal_i2c_release(bus);
        if(res) {
            pcf8574_is_initialized = true;
            FURI_LOG_I(TAG, "PCF8574 initialized at 0x%02X (explicit)", pcf8574_addr);
            return true;
        }
    }

    // Explicit address not found — fall back to auto-scan
    FURI_LOG_W(TAG, "PCF8574 not found at 0x%02X, falling back to auto-scan", i2c_addr);
    return furi_hal_pcf8574_init();
}

bool furi_hal_pcf8574_read_port(uint8_t* port_state) {
    if(!port_state) {
        return false;
    }
    if(!pcf8574_is_initialized || !furi_hal_i2c_bus_power_mutex || FURI_IS_ISR()) {
        *port_state = pcf8574_current_state;
        return false;
    }
    const FuriHalI2cBusHandle* bus = pcf8574_get_bus();
    furi_hal_i2c_acquire(bus);
    bool res = furi_hal_i2c_rx(bus, (uint8_t)(pcf8574_addr << 1), port_state, 1, 100);

    if(res) {
        // Keep the shadow state in sync with what the chip actually holds, but
        // ONLY for pins that are not declared as inputs. A read on an input pin
        // reflects external logic (e.g. a pressed active-low button reads 0);
        // adopting that into the shadow would make the next read-modify-write
        // drive the button pin low and latch it as "pressed" after release.
        // Output pins read back their driven level, so syncing them is safe.
        // Done under bus mutex so it stays atomic with concurrent write_pin/write_port.
        pcf8574_current_state = (pcf8574_current_state & pcf8574_input_mask) |
                                (*port_state & (uint8_t)~pcf8574_input_mask);
    }
    furi_hal_i2c_release(bus);
    return res;
}

bool furi_hal_pcf8574_write_port(uint8_t port_state) {
    if(!pcf8574_is_initialized || !furi_hal_i2c_bus_power_mutex || FURI_IS_ISR()) {
        if(!pcf8574_is_initialized || FURI_IS_ISR()) {
            pcf8574_current_state = (pcf8574_current_state & pcf8574_input_mask) |
                                    (port_state & (uint8_t)~pcf8574_input_mask);
        }
        return false;
    }
    const FuriHalI2cBusHandle* bus = pcf8574_get_bus();
    furi_hal_i2c_acquire(bus);
    FURI_CRITICAL_ENTER();
    uint8_t new_state = (pcf8574_current_state & pcf8574_input_mask) |
                        (port_state & (uint8_t)~pcf8574_input_mask);
    uint8_t byte = pcf8574_compose_byte(new_state);
    FURI_CRITICAL_EXIT();
    bool res = furi_hal_i2c_tx(bus, (uint8_t)(pcf8574_addr << 1), &byte, 1, 100);
    if(res) {
        pcf8574_current_state = new_state;
    }
    furi_hal_i2c_release(bus);
    return res;
}

bool furi_hal_pcf8574_write(uint8_t value) {
    return furi_hal_pcf8574_write_port(value);
}

bool furi_hal_pcf8574_is_ok(void) {
    return pcf8574_is_initialized;
}

uint8_t furi_hal_pcf8574_read(void) {
    uint8_t state = 0xFF;
    // Prefer safe mutex-protected read with shadow synchronization.
    // If the bus mutex is not ready or if called from an ISR (or deep sleep / early boot),
    // fall back to raw read so shutdown, deep-sleep, and wakeup sequences are never blocked.
    if(furi_hal_i2c_bus_power_mutex && !FURI_IS_ISR()) {
        if(furi_hal_pcf8574_read_port(&state)) {
            return state;
        }
    } else {
        if(furi_hal_pcf8574_read_port_raw(&state)) {
            return state;
        }
    }
    return 0xFF;
}

bool furi_hal_pcf8574_write_pin(uint8_t pin, bool value) {
    if(pin > 7) {
        return false;
    }
    if(!pcf8574_is_initialized || !furi_hal_i2c_bus_power_mutex || FURI_IS_ISR()) {
        // Update shadow state even if uninitialized or in ISR so state is remembered.
        // Return false (like write_port) to keep the contract uniform: false means
        // the value was only updated in the shadow, not written to the wire, so
        // callers cannot read the return value as "the write succeeded".
        if(value) {
            pcf8574_current_state |= (uint8_t)(1u << pin);
        } else {
            pcf8574_current_state &= (uint8_t) ~(1u << pin);
        }
        return false;
    }
    const FuriHalI2cBusHandle* bus = pcf8574_get_bus();
    furi_hal_i2c_acquire(bus);
    // Update only the requested bit in the output shadow, under the bus mutex
    // so this stays atomic with the input service's periodic read_port shadow
    // sync. Input pins are never touched: compose forces their bits high on the
    // wire, so a write_pin can never latch an input (button) pin low even if it
    // was read as pressed moments ago. The shadow is committed only if the wire
    // write succeeds.
    uint8_t new_state = pcf8574_current_state;
    if(value) {
        new_state |= (uint8_t)(1u << pin);
    } else {
        new_state &= (uint8_t) ~(1u << pin);
    }
    uint8_t byte = pcf8574_compose_byte(new_state);
    bool res = furi_hal_i2c_tx(bus, (uint8_t)(pcf8574_addr << 1), &byte, 1, 100);
    if(res) {
        pcf8574_current_state = new_state;
    }
    furi_hal_i2c_release(bus);
    return res;
}

bool furi_hal_pcf8574_read_port_raw(uint8_t* port_state) {
    if(!port_state || !pcf8574_is_initialized) {
        return false;
    }
    bool bus_was_enabled = furi_hal_bus_is_enabled(FuriHalBusI2C1);
    if(!bus_was_enabled) {
        furi_hal_bus_enable(FuriHalBusI2C1);
    }
    LL_RCC_SetI2CClockSource(LL_RCC_I2C1_CLKSOURCE_PCLK1);
    bool res = furi_hal_i2c_raw_read(I2C1, pcf8574_addr, port_state, 1, 50);
    if(!bus_was_enabled) {
        furi_hal_bus_disable(FuriHalBusI2C1);
    }
    return res;
}

bool furi_hal_pcf8574_write_pin_raw(uint8_t pin, bool value) {
    if(pin > 7 || !pcf8574_is_initialized) {
        return false;
    }
    uint8_t new_state = pcf8574_current_state;
    if(value) {
        new_state |= (uint8_t)(1u << pin);
    } else {
        new_state &= (uint8_t) ~(1u << pin);
    }
    bool bus_was_enabled = furi_hal_bus_is_enabled(FuriHalBusI2C1);
    if(!bus_was_enabled) {
        furi_hal_bus_enable(FuriHalBusI2C1);
    }
    LL_RCC_SetI2CClockSource(LL_RCC_I2C1_CLKSOURCE_PCLK1);
    uint8_t byte = pcf8574_compose_byte(new_state);
    bool res = furi_hal_i2c_raw_write(I2C1, pcf8574_addr, &byte, 1, 50);
    if(!bus_was_enabled) {
        furi_hal_bus_disable(FuriHalBusI2C1);
    }
    if(res) {
        pcf8574_current_state = new_state;
    }
    return res;
}

void furi_hal_pcf8574_attach_int(GpioExtiCallback cb, void* ctx) {
    furi_check(cb);
    // Store callback and configure the PCF INT GPIO (active-LOW, falling edge)
    pcf8574_int_cb = cb;
    pcf8574_int_ctx = ctx;
    furi_hal_gpio_init(&gpio_pcf_int, GpioModeInterruptFall, GpioPullUp, GpioSpeedLow);
    furi_hal_gpio_add_int_callback(&gpio_pcf_int, cb, ctx);
    furi_hal_gpio_enable_int_callback(&gpio_pcf_int);

    // gpio_pcf_int is PB0 = EXTI line 0. furi_hal_gpio_* only sets the EXTI IT
    // bit; without NVIC enablement the EXTI0_IRQHandler never runs and the
    // interrupt-driven wakeup is silently dead (buttons would still work, but
    // only via the input service's 20 ms polling fallback). Note: the
    // resources init comment claiming EXTI15_10 covers PB0 is wrong — that
    // handler serves lines 10-15 only.
    NVIC_SetPriority(EXTI0_IRQn, NVIC_EncodePriority(NVIC_GetPriorityGrouping(), 5, 0));
    NVIC_EnableIRQ(EXTI0_IRQn);
}

bool furi_hal_pcf8574_configure_interrupts(uint8_t gpios_to_input_mask) {
    // For PCF8574, setting a pin's bit to 1 makes it act as an input (weak
    // pull-up) and participate in the INT behaviour. There is no hardware
    // interrupt-mask register; the mask is bookkeeping so the driver never
    // drives these pins low (see pcf8574_compose_byte).
    // Bug #11 fix: pcf8574_input_mask is shared with the EXTI0 ISR (pcf8574_int_cb
    // path) which runs asynchronously. Guard the mutation and snapshot with a
    // critical section to prevent a torn read in the ISR.
    FURI_CRITICAL_ENTER();
    pcf8574_input_mask |= gpios_to_input_mask;
    uint8_t byte = pcf8574_compose_byte(pcf8574_current_state);
    FURI_CRITICAL_EXIT();

    if(!pcf8574_is_initialized || !furi_hal_i2c_bus_power_mutex || FURI_IS_ISR()) {
        return false;
    }

    const FuriHalI2cBusHandle* bus = pcf8574_get_bus();
    furi_hal_i2c_acquire(bus);
    bool res = furi_hal_i2c_tx(bus, (uint8_t)(pcf8574_addr << 1), &byte, 1, 100);
    furi_hal_i2c_release(bus);
    return res;
}

bool furi_hal_pcf8574_check_and_restore(uint8_t expected_mask) {
    // PCF8574 has no config registers to read back. After a silent reset
    // the chip reverts to 0xFF (all quasi-bidirectional inputs). Restore
    // the full port state: re-assert the input mask AND re-write the
    // output shadow so output pins (vibro etc.) return to known state.
    //
    // Bug #11 fix: pcf8574_input_mask and pcf8574_current_state are shared
    // with the EXTI0 ISR. Guard the mask assignment and byte snapshot with a
    // critical section so the ISR cannot observe a partially updated state.
    FURI_CRITICAL_ENTER();
    pcf8574_input_mask = expected_mask; // force, not OR
    uint8_t byte = pcf8574_compose_byte(pcf8574_current_state);
    FURI_CRITICAL_EXIT();

    if(!pcf8574_is_initialized || !furi_hal_i2c_bus_power_mutex || FURI_IS_ISR()) {
        return false;
    }

    const FuriHalI2cBusHandle* bus = pcf8574_get_bus();
    furi_hal_i2c_acquire(bus);
    bool res = furi_hal_i2c_tx(bus, (uint8_t)(pcf8574_addr << 1), &byte, 1, 100);
    furi_hal_i2c_release(bus);
    return res;
}

// LED Stub functions - Since PCF8574 has only 8 pins, there's no room for RGB LED.
bool furi_hal_pcf8574_led_init(void) {
    return true;
}
bool furi_hal_pcf8574_led_set_red(bool on) {
    UNUSED(on);
    return true;
}
bool furi_hal_pcf8574_led_set_green(bool on) {
    UNUSED(on);
    return true;
}
bool furi_hal_pcf8574_led_set_blue(bool on) {
    UNUSED(on);
    return true;
}
bool furi_hal_pcf8574_led_set_color(bool red, bool green, bool blue) {
    UNUSED(red);
    UNUSED(green);
    UNUSED(blue);
    return true;
}
bool furi_hal_pcf8574_led_set(uint8_t red, uint8_t green, uint8_t blue) {
    UNUSED(red);
    UNUSED(green);
    UNUSED(blue);
    return true;
}
bool furi_hal_pcf8574_led_off(void) {
    return true;
}
