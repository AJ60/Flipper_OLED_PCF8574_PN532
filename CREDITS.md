# 🤝 Acknowledgments, Upstream Credits & Attribution

The **DIY Flipper Zero (OLED Edition)** project is an open-source cybersecurity research and embedded engineering platform developed and maintained by [**AJ60**](https://github.com/AJ60). 

This platform stands on the shoulders of giants. It builds upon years of collaborative research, open-source firmware development, and hardware engineering contributed by the international hacker, maker, and security communities. We gratefully acknowledge and credit the foundational projects, upstream repositories, and hardware manufacturers that made this work possible.

---

## 🏛️ Upstream Firmware Projects & Ecosystems

### 1. [Momentum Firmware (Next-Flip)](https://github.com/Next-Flip/Momentum-Firmware)
* **Role**: Primary foundational firmware base for this fork.
* **Credits**: The Momentum development team and community for developing the enhanced Flipper OS architecture, asset pack management, custom UI layouts, frequency hopping engines, extensive protocol decoders, and expanded settings framework.
* **License**: GPL-3.0

### 2. [Official Flipper Zero Firmware (Flipper Devices Inc.)](https://github.com/flipperdevices/flipperzero-firmware)
* **Role**: Original platform creator, operating system architecture, and hardware concept.
* **Credits**: Flipper Devices Inc. for architecting Furi OS, the FreeRTOS HAL abstraction layer, the FBT (Flipper Build Tool) build system, the desktop companion `qFlipper`, the mobile application protocols, and the original hardware design that inspired the global portable multi-tool ecosystem.
* **License**: GPL-3.0

### 3. [Unleashed Firmware (DarkFlippers)](https://github.com/DarkFlippers/unleashed-firmware)
* **Role**: Sub-GHz radio decoders, regional transmission bypass architectures, and external module drivers.
* **Credits**: The DarkFlippers team for extensive reverse-engineering of Sub-GHz rolling codes, KeeLoq decoders, external CC1101 interconnect drivers, and regional radio database implementations.
* **License**: GPL-3.0

### 4. [RogueMaster Firmware](https://github.com/RogueMaster/flipperzero-firmware-wPlugins)
* **Role**: Gamification mechanics, extended dolphin level limits, and community plugins.
* **Credits**: RogueMaster and contributors for popularizing expanded daily deed caps, un-gatekeeping pet animations, and compiling community standalone applications.
* **License**: GPL-3.0

---

## 🧠 Custom Engineering & Architecture Attribution: AJ60

All modifications, driver ports, custom hardware abstraction layers (HAL), bus arbitration mechanisms, circuit schematics, and standalone firmware architectures specific to this DIY platform were designed, developed, and authored by [**AJ60**](https://github.com/AJ60):

1. **Monochrome OLED Subsystem (`SSD1306` / `SH1106`)**:
   - Replaced the stock SPI ST7567 LCD with an I2C OLED display running over `I2C1` (`PA9` SCL / `PB9` SDA @ 400 kHz).
   - Integrated the `u8g2` rendering engine, managed 8-page 128×64 framebuffer streaming, implemented hardware contrast register scaling (`0x81`), and developed an automated 30-second burn-in sleep timer (`0xAE`).
2. **I2C Keypad Matrix & Haptics (`PCF8574`)**:
   - Engineered the `furi_hal_pcf8574` driver to interface a 5-way joystick, back button, and haptic vibration motor over `I2C1` (`0x20`).
   - Implemented falling-edge interrupt handling (`PB0` EXTI0), FreeRTOS `FuriThreadPriorityHighest` task elevation, and priority-inheritance mutex locking to guarantee zero input lag during intensive graphics rendering.
3. **NFC Re-Architecture (`NXP PN532` over Dedicated `I2C3`)**:
   - Eliminated the proprietary ST25R3916 chip in favor of the accessible NXP PN532 controller.
   - Routed the transceiver to a dedicated hardware bus (`I2C3`: `PA7` SCL / `PB4` SDA) to eliminate bus contention with the display.
   - Authored hardware Crypto1 authentication routines (`InAuth 0x40`) for MIFARE Classic 1K/4K and ISO 14443-4 APDU frame tunneling (`InDataExchange 0x42`) for reading contactless EMV bank cards.
4. **Dual-Radio Sub-GHz Architecture (`CC1101` & `Ebyte E07`)**:
   - Integrated the onboard CC1101 transceiver on `SPI1` (`PA15` CS / `PA1` GDO0) alongside dynamic runtime switching to external high-power transceivers (Ebyte E07-433M20S / E07-900M20S @ +20 dBm).
   - Designed automated RF front-end switch timing: hardware `IOCFG2` controlling `RXEN` and `PA5` controlling `TXEN` with zero cross-talk.
5. **Discrete Analog 125 kHz LF-RFID Subsystem**:
   - Designed a discrete resonant LC tank circuit driven by push-pull bipolar transistors (`TIM2_CH1` PA5 carrier drive), envelope detector diode demodulator (`TIM1_CH1` PA1), and operational amplifier filter stage.
6. **Battery Fuel Gauge Telemetry (`INA219` / `INA226`)**:
   - Positioned an I2C current shunt monitor on the raw battery side (3.0V – 4.2V, prior to the 5V boost converter) to feed real-time milliampere and millivolt telemetry into Furi OS, unlocking authentic battery discharge curves and charging lightning animations.
7. **Single-Stage Standalone Flashing & Bootloader Architecture**:
   - Reverse-engineered the MCU pin `PB4` collision with official qFlipper's "Repair" button (stock `Button Left` vs DIY `PN532 SDA`), resolving the infinite DFU bootloop trap.
   - Structured the firmware as a self-contained single-stage image flashed directly to `0x08000000` via standard `dfu-util` or STM32CubeProgrammer.
8. **Advanced Firmware Features**:
   - **Covert Stealth Mode**: Konami Code (`▲▲▼▼◄►◄►`) observer on desktop that instantly conceals penetration testing tools behind a benign retro-gaming interface.
   - **Ham Radio 70cm Suite**: Real-time S-meter, spectrum sweep view, and channel manager with SD card persistence (`/ext/ham_radio/band_plan.txt`).
   - **Sub-GHz Jammer Engine**: 11 modulation/hop modes, frequency hopping queue, software thermal throttling, and DMA async-TX safety interlocks.
   - **Asset Pack Split Packaging**: Segregated core themes into firmware while packaging 55 community asset packs for 3-second instant SD extraction.

---

## 👥 Community Contributors & Open-Source Heroes

We extend our sincere thanks to community developers whose tools, open-source pull requests, and research insights have assisted this journey:
* **Nucleus Dark**: Firmware optimizations and early hardware adaptation feedback.
* **Lamtran**: Hardware prototyping discussions and component suggestions.
* **artema0g**: Early experimentation with DIY STM32WB55 layouts and OLED drivers (`oled_flipper`).
* **Kuronons**: Graphic design, UI animations, and theme artwork for Momentum.
* **Justcallmekoko (WillStunForFood)**: Development of the ESP32 Marauder Wi-Fi/Bluetooth testing toolchain.
* **Ollie (UberGuidoZ)**: Curating and maintaining the community Flipper Zero Sub-GHz, NFC, and RFID repositories.
* **Richard (YO3GND)**: Original concept and prototype for the Morse Flipper CW engine.

---

## 🏭 Silicon Vendors & Component Manufacturers

We acknowledge the technical datasheets, application notes, and hardware engineering teams of:
* **STMicroelectronics**: For the STM32WB55CGU6 dual-core multiprotocol wireless microcontroller (ARM Cortex-M4 + Cortex-M0+), STM32CubeWB HAL, and Reference Manual RM0434.
* **NXP Semiconductors**: For the PN532 Near Field Communication transceiver, User Manual UM0701-02, and ISO/IEC 14443 communication specifications.
* **Texas Instruments**: For the CC1101 Sub-1 GHz RF transceiver, SWRS061I datasheet, SmartRF Studio, and the INA219/INA226 high-side bidirectional current/power monitors.
* **Nordic Semiconductor**: For the nRF24L01+ 2.4 GHz ultra-low power RF transceiver.
* **Chengdu Ebyte Electronic Technology Co., Ltd.**: For the E07-433M20S and E07-900M20S industrial-grade high-power CC1101 modules with onboard PA/LNA.
* **WeAct Studio**: For the compact, cost-effective STM32WB55CGU6 core development board.

---

## 📜 Licensing & Open-Source Compliance

* **Firmware License**: Licensed under the **GNU General Public License v3.0 (GPL-3.0)**. See the complete license text in [LICENSE](LICENSE).
* **Open Source Spirit**: In adherence with the GPL-3.0 license, all modifications, drivers, and architectural improvements authored in this repository are published openly to advance embedded security research and hardware education.
