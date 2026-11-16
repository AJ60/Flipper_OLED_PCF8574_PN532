# 🚀 Project Evolution & Engineering Journey: From Stock Firmware to Modular Research Platform

**Author & System Architect**: [**AJ60**](https://github.com/AJ60)  
**Repository**: [https://github.com/AJ60/Flipper_OLED_PCF8574_PN532](https://github.com/AJ60/Flipper_OLED_PCF8574_PN532)  
**Target Architecture**: STM32WB55CGU6 (Dual-Core ARM Cortex-M4 @ 64 MHz + Cortex-M0+ @ 32 MHz)

---

## 1. Executive Summary & Origin Motivation

The original **Flipper Zero** introduced a revolutionary paradigm: an accessible, multi-protocol portable tool for security auditing, hardware exploration, and RF reverse engineering. However, for many students, academic researchers, and hobbyists worldwide, acquiring official hardware became fraught with obstacles:
* **Cost & Supply Chain Bottlenecks**: Retail prices, international shipping fees, and scalper markups frequently pushed the device out of reach.
* **Import Restrictions & Regulatory Barriers**: Customs seizures and regional bans left hardware enthusiasts without access to multi-tool platforms.
* **Proprietary Hardware Layout**: The official Flipper Zero utilizes custom multi-layer flex PCBs, highly specialized integrated circuits (such as the STMicroelectronics ST25R3916 NFC frontend and Texas Instruments BQ25896 charger), and custom SPI LCDs that cannot be easily serviced, modified, or prototyped on a breadboard.

### The Vision
In response to these challenges, **AJ60** initiated this project to completely re-engineer the Flipper firmware ecosystem for an **open, modular, repairable, and inexpensive hardware platform**. By leveraging commercial off-the-shelf (COTS) breakout modules and the readily available **WeAct STM32WB55CGU6 core development board**, this project democratizes hardware security research while elevating firmware capabilities beyond stock specifications.

---

## 2. The 10 Engineering Milestones

```mermaid
graph TD
    M1["Milestone 1: Silicon Bring-Up<br>STM32WB55 Dual-Core Architecture"] --> M2["Milestone 2: Display Migration<br>ST7567 SPI LCD ➔ SSD1306/SH1106 I2C OLED"]
    M2 --> M3["Milestone 3: Input Subsystem<br>Direct GPIO ➔ PCF8574 I2C Expander"]
    M3 --> M4["Milestone 4: NFC Transceiver<br>ST25R3916 ➔ NXP PN532 on Dedicated I2C3"]
    M4 --> M5["Milestone 5: Sub-GHz Radio<br>Dual CC1101 + High-Power E07 (+20 dBm PA/LNA)"]
    M5 --> M6["Milestone 6: Discrete LF-RFID<br>125 kHz LC Resonant Tank & Analog Demod"]
    M6 --> M7["Milestone 7: Power Telemetry<br>INA219 High-Side Fuel Gauge Architecture"]
    M7 --> M8["Milestone 8: Bootloader & DFU Fix<br>Solving PB4 Conflict & Single-Stage Image"]
    M8 --> M9["Milestone 9: Advanced Tooling<br>Stealth Mode, Ham Radio, ProtoView, Jammer"]
    M9 --> M10["Milestone 10: Asset Distribution<br>55 Curated Themes & 15-Sec Fast Updates"]
```

---

### Milestone 1: Bare-Metal Dual-Core Silicon Bring-Up
* **Challenge**: The official Flipper Zero uses custom STM32WB55 hardware revisions with factory-programmed OTP memory and STFU bootloaders. Running open-source firmware on raw, unprovisioned WeAct STM32WB55CGU6 boards resulted in immediate hardware crashes.
* **Solution**:
  * Configured HSE 32 MHz crystal oscillator PLL clocks to deliver 64 MHz system clock to Core 1 (Cortex-M4) and 32 MHz to Core 2 (Cortex-M0+).
  * Authored the `mics/FlipperOTP/` toolchain (`generate_otp_gui.exe`) to burn valid hardware descriptors (Board Version 12, Display Type MGG) into OTP address `0x1FFF7000`.
  * Verified inter-processor communication (IPCC) mailboxes for BLE RF stack synchronization with the M0+ coprocessor.

---

### Milestone 2: Display Modernization (ST7567 SPI LCD ➔ I2C OLED)
* **Challenge**: The stock firmware relies on an SPI ST7567 LCD display with custom hardware backlight dimmers. Sourcing identical replacement LCDs is difficult, whereas 0.96" and 1.3" I2C monochrome OLED displays (SSD1306 and SH1106) are universally available.
* **Solution**:
  * Integrated the `u8g2` graphics library directly into Furi HAL (`lib/u8g2/u8g2_glue.c`).
  * Engineered a pagination pipeline that streams the 128×64 framebuffer (1,024 bytes) in 8 page bursts over `I2C1` (`PA9` SCL / `PB9` SDA @ 400 kHz).
  * Implemented contrast register scaling: mapping `furi_hal_light_set(LightBacklight, ...)` to SSD1306 register `0x81` (scaling `0x15` to `0xCF`).
  * Developed an automatic 30-second burn-in sleep timer that sends display sleep command `0xAE` to completely power down the display charge pump, dropping current to $<10\,\mu\text{A}$.

---

### Milestone 3: Keypad & Input Subsystem (Direct GPIO ➔ PCF8574 Expander)
* **Challenge**: Stock hardware routes five directional buttons and a back button directly to dedicated MCU GPIO pins. On the WeAct development board, pin budgets are constrained due to the dual-core RF pinout.
* **Solution**:
  * Offloaded the entire button matrix to a **PCF8574 I2C I/O expander** at address `0x20` on `I2C1`.
  * Connected the PCF8574 open-drain `INT` line to MCU pin `PB0` (`EXTI0`), ensuring instantaneous, zero-overhead interrupt dispatching.
  * Elevated the input service thread priority using `furi_thread_set_current_priority(FuriThreadPriorityHighest)` (Priority 18), guaranteeing priority-inheritance across the I2C bus mutex and eliminating input lag even when the GUI engine is rendering full-screen animations.
  * Routed haptic vibration motor control through PCF8574 pin `P6` via an external N-MOSFET with 1N4148 flyback protection.

---

### Milestone 4: The NFC Subsystem Revolution (NXP PN532 over Dedicated I2C3)
* **Challenge**: Official Flipper Zero uses the ST25R3916 transceiver. ST25R3916 breakout boards are rare, costly, and require complex SPI matching networks. Conversely, the **NXP PN532** is inexpensive, widely manufactured, and includes built-in hardware crypto coprocessors.
* **Solution**:
  * Routed the PN532 to a dedicated hardware bus: **`I2C3`** (`PA7` SCL / `PB4` SDA @ 400 kHz, with `PA2` active-low data ready IRQ). Isolating NFC from `I2C1` completely eradicated screen tearing and button freezes during card scanning.
  * Implemented hardware Crypto1 cipher authentication (`InAuth 0x40`) for **MIFARE Classic 1K and 4K** tags, supporting full nested sector authentication and dictionary recovery.
  * Enabled direct page reading and dumping for **NTAG213, NTAG215, NTAG216, and Ultralight** cards.
  * Implemented ISO 14443-4 APDU frame tunneling (`InDataExchange 0x42`) for reading contactless **EMV bank and ATM payment cards**, extracting cardholder PAN and expiration dates.
  * Resolved the PN532 target mode ROM bug: corrected byte alignment for 4-byte UIDs (`uid[1..3]` ➔ `target_params[2..4]`) to account for the PN532 ROM's fixed `0x08` prefix, enabling clean card emulation.

---

### Milestone 5: Multi-Transceiver Sub-GHz Architecture & High-Power E07
* **Challenge**: The internal CC1101 transceiver provides modest range (+10 dBm). Penetration testers and ham radio operators require long-range transmission, high sensitivity, and external directional antenna support.
* **Solution**:
  * Preserved the internal CC1101 radio on `SPI1` (`PA15` CS / `PA1` GDO0) while architecting dynamic runtime switching to external transceivers via **Settings ➔ Radio Settings** (`/int/radio.settings` v4 format).
  * Implemented first-class driver support for high-power **Ebyte E07-433M20S** and **E07-900M20S** modules (+20 dBm / 100 mW with onboard PA/LNA).
  * Automated RF switch control: hardware `IOCFG2` automatically sets `GDO2 (RXEN)` HIGH in RX mode, while MCU pin `PA5 (TXEN)` is asserted HIGH during active TX and safely parked LOW in idle, preventing amplifier burnout.
  * Integrated **~195 Sub-GHz protocols**, frequency analyzer, and regional TX bypass options.

---

### Milestone 6: Discrete Analog 125 kHz LF-RFID Subsystem
* **Challenge**: Stock hardware employs a custom analog frontend IC for 125 kHz RFID. No commercial breakout exists for this proprietary frontend.
* **Solution**:
  * Designed an all-discrete analog frontend:
    - **Transmitter Stage**: `TIM2_CH1` (`PA5`) generating 125 kHz carrier square waves driving a complementary NPN/PNP push-pull transistor pair (BC337/BC327).
    - **Resonant LC Tank**: Hand-wound 1.2 mH antenna coil (95 turns) tuned in parallel with a 1.35 nF high-voltage film capacitor for exact 125.000 kHz resonance.
    - **Demodulator Stage**: 1N4148 envelope detector diode followed by an RC low-pass filter (`1 nF` / `10 kΩ`), AC coupling (`22 nF` / `10 kΩ`), and LM358 operational amplifier gain stage feeding `TIM1_CH1` (`PA1`).
    - **Emulation Stage**: `TIM2_CH3` (`PA2`) modulating a 2N2222 pull-down switch across the resonant tank to emulate EM4100 / HID Prox cards.
  * Added the `lfrfid_debug` calibration tool providing a real-time delta frequency balance meter (`Tank: +/- X.X Hz`) to guide DIY coil tuning.

---

### Milestone 7: Power Architecture & Accurate Battery Telemetry
* **Challenge**: When powering the system via a standard TP4056 lithium charger and 5V boost converter into the WeAct board, the operating system lacks battery voltage telemetry, showing 0% battery or shutting down prematurely.
* **Solution**:
  * Integrated an **INA219 / INA226 high-side I2C current and voltage sensor** at address `0x40` on `I2C1`.
  * **Crucial Circuit Placement**: Positioned the INA219 shunt resistor on the **raw battery rail (3.0V – 4.2V)**, *before* the 5V boost converter.
  * This allows Furi OS to monitor actual electrochemical battery discharge curves, calculate real-time milliampere consumption, and trigger the authentic **charging lightning bolt animation** when USB-C power is applied.

---

### Milestone 8: Bootloader Reverse-Engineering & The Official qFlipper PB4 Trap
* **Challenge**: Users attempting to recover their devices using official qFlipper's "Repair" button suffered permanent bricking into an infinite DFU bootloop, crashing qFlipper's desktop RPC worker.
* **Root Cause Discovery**:
  * On official Flipper Zero hardware: MCU pin `PB4` is wired to physical button **`Left`** (active low).
  * On our DIY WeAct board: MCU pin `PB4` is dedicated to PN532 **`I2C3 SDA`**.
  * When official bootloader binaries run, the PN532 pull-ups hold `PB4` low relative to stock expectations, causing the bootloader to register `Button Left` as continuously held down. In stock bootloader logic, holding `Left` during boot unconditionally forces the device into DFU recovery mode.
* **Architectural Fix**:
  * Re-architected the firmware into a **single-stage standalone distribution image** (`flipper-z-f7-full-*.bin / .dfu`).
  * Flashed directly to flash memory base **`0x08000000`** via `dfu-util` or STM32CubeProgrammer, completely bypassing the stock bootloader trap while maintaining 100% desktop qFlipper USB CDC communication.

---

### Milestone 9: Advanced Security & Research Suites
* **Covert Stealth Mode ("Games Only" Profile)**:
  - Authored an input sequence observer in `desktop_view_main.c` listening for the **Konami Code** (`▲▲▼▼◄►◄►`).
  - Instantly toggles menu visibility, masking out all security modules (`Sub-GHz`, `RFID`, `NFC`, `Infrared`, `iButton`, `Bad USB`, `GPIO`) to present a benign retro gaming handheld console with silent haptic feedback.
* **Ham Radio 70cm Suite**:
  - Implemented a dedicated 70cm amateur radio receiver with real-time S0–S9+ dBm S-meter, spectrum sweep view, and channel manager persisting to `/ext/ham_radio/band_plan.txt`.
* **Sub-GHz Waveform Visualizer & Auto-Hopper**:
  - Integrated **ProtoView**: real-time oscilloscope pulse visualizer with microsecond zoom for live decoding of tire TPMS, weather stations, and rolling-code signals.
* **Sub-GHz Jammer Engine (`subghz_jammer`)**:
  - Designed an advanced signal generator and jammer with 11 operational modes (DwellCycle, NoiseFHSS, SweepFHSS, NoiseBrute, etc.).
  - Incorporated pure-integer frequency math, host-executable unit tests (`test_host.sh`), dynamic PA table power level scaling, and software thermal throttling.

---

### Milestone 10: Asset Distribution & 15-Second Lightning Firmware Updates
* **Challenge**: Bundling 55 graphical community asset packs into the core firmware bloated `.tgz` update packages to >30 MB, causing 5-minute flashing times and frequent SPI transfer timeouts.
* **Solution**:
  * Architected a **dual-distribution packaging system**:
    - **Core Theme Package**: Pre-packages the default **Momentum** and **WatchDogs** asset packs into `resources.tar.gz` for ultra-lean, 15-second OTA firmware updates.
    - **Standalone SD Resource Archive**: Compiles all **55 community asset packs** (*Pokemon*, *Cyberpunk 2077*, *Akira*, *PipBoy*, *Rick & Morty*, *Star Wars*, etc.) into a standalone `flipper-z-f7-resources-*.zip` archive for instant 3-second extraction directly to the microSD card root.

---

## 3. Key Technical Insights & Lessons Learned

1. **Hardware Mutexes are Non-Negotiable**:
   Sharing `I2C1` between high-throughput display page writes (SSD1306) and latency-critical keypad reads (PCF8574) requires strict priority-inheritance mutex guards. Without mutex encapsulation, I2C bus arbitration will deadlock under heavy graphics loads.
2. **Dedicated Buses Prevent Cascading Glitches**:
   Isolating the NXP PN532 onto hardware `I2C3` completely eliminated the bus contention, screen flicker, and lost keystrokes that plagued early single-bus prototypes.
3. **Power Rails Require Active High-Frequency Filtration**:
   Radio modules (CC1101, E07, NRF24L01+) generate steep transient current demands during transmission bursts. Soldering $10\,\mu\text{F}$ tantalum bulk capacitors in parallel with $100\,\text{nF}$ ceramic decoupling capacitors directly across radio VCC/GND terminals is mandatory to prevent MCU brownout resets.

---

## 4. Upstream Attribution & Open-Source Lineage

This platform is a synthesis of cutting-edge open-source embedded software:
* **Momentum Firmware**: Provided the core firmware framework, advanced settings apps, and asset management.
* **Flipper Devices Inc.**: Architected Furi OS, FreeRTOS HAL, and the foundational portable multi-tool concept.
* **Unleashed Firmware**: Provided extensive Sub-GHz protocol decoders and regional bypass architecture.
* **RogueMaster Firmware**: Inspired expanded gamification mechanics and pet animation progression.
* **AJ60**: Lead hardware architect, system integrator, driver developer, and maintainer of the `Flipper_OLED_PCF8574_PN532` platform.
