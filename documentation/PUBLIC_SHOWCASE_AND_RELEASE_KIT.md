# 📢 Public Forum Showcase & Multi-Platform Release Kit

**Author & System Architect**: [**AJ60**](https://github.com/AJ60)  
**Project**: **DIY Flipper Zero (OLED Edition) — Cybersecurity Research Platform**  
**Repository**: [https://github.com/AJ60/Flipper_OLED_PCF8574_PN532](https://github.com/AJ60/Flipper_OLED_PCF8574_PN532)

---

## 📌 How to Use This Kit

This document provides **ready-to-copy, publication-grade text, scripts, and visual frameworks** designed to showcase this project across professional and social media platforms:
* 💼 **LinkedIn**: Technical post & long-form article for embedded systems and cybersecurity networks.
* 📄 **CV / Resume / Portfolio Entry**: High-impact, quantified bullet points for senior engineering roles.
* 🎥 **YouTube**: Complete video script, production roadmap, SEO metadata, and demonstration timestamps.
* 📸 **Instagram & Threads**: 10-slide visual carousel breakdown and aesthetic captions.
* 🌐 **Reddit, Facebook & Community Forums**: Open-source release announcement for r/embedded, r/flipperzero, and Hacker News.

---

## 1. 💼 LinkedIn Showcase Kit

### Option A: High-Impact Technical Post (Feed Update)

```text
🚀 Excited to unveil an extensive embedded systems and hardware security engineering project: the DIY Flipper Zero (OLED Edition) — a modular, open-source cybersecurity research platform built entirely on the STMicroelectronics STM32WB55 dual-core wireless MCU.

When supply chain shortages, high costs, and import restrictions made commercial multi-tools inaccessible to many researchers, I set out to reverse-engineer and adapt the Furi OS / FreeRTOS firmware to run on standard, commercial-off-the-shelf (COTS) breakout modules.

Here are a few technical highlights from this deep-dive hardware and firmware journey:

⚡ Dual-Core Silicon Architecture:
Powered by the STM32WB55CGU6, utilizing an ARM Cortex-M4 (64 MHz) for real-time application processing and FreeRTOS task scheduling, coupled with an ARM Cortex-M0+ (32 MHz) coprocessor managing the Bluetooth Low Energy (BLE) stack via IPCC mailboxes.

👀 Display & Input Concurrency Engineering:
Replaced the proprietary SPI LCD with an I2C SSD1306/SH1106 OLED (128×64) and PCF8574 keypad expander sharing I2C1 (400 kHz). Solved bus contention by elevating input service tasks to FuriThreadPriorityHighest with priority-inheritance mutexes, guaranteeing sub-millisecond keypad response even during full-screen 30 FPS animations.

💳 NFC Re-Architecture (NXP PN532 over Dedicated I2C3):
Bypassed the rare ST25R3916 chip by integrating an NXP PN532 over a dedicated I2C3 bus. Implemented hardware Crypto1 coprocessor acceleration for MIFARE Classic 1K/4K nested sector attacks and ISO 14443-4 APDU frame tunneling for contactless EMV payment card audits.

📻 Dual Sub-GHz Transceivers & RF Switching:
Integrated both onboard CC1101 silicon and dynamic external high-power transceivers (Ebyte E07-433M20S / E07-900M20S with +20 dBm PA/LNA). Designed automated RF switch synchronization between IOCFG2 (RXEN) and MCU PA5 (TXEN), with zero cross-talk.

🏷️ Discrete Analog 125 kHz LF-RFID:
Constructed a discrete resonant LC tank driven by complementary push-pull bipolar transistors, diode envelope demodulation, and operational amplifier filtering without proprietary RFID frontends.

🔋 Real-Time Battery Telemetry & Diagnostics:
Positioned an INA219 current/power monitor on the raw battery side (3.0V–4.2V, prior to 5V boost conversion) to enable authentic electrochemical discharge curves and USB charging lightning animations.

🛡️ Standalone Flashing & Bootloader Reverse-Engineering:
Diagnosed and resolved the MCU pin PB4 conflict (stock Button Left vs DIY PN532 SDA) that caused infinite DFU bootloops in official tooling, engineering a single-stage standalone firmware image flashed directly to 0x08000000.

Check out the complete open-source codebase, wiring schematics, and engineering whitepaper on GitHub:
👉 https://github.com/AJ60/Flipper_OLED_PCF8574_PN532

#EmbeddedSystems #STM32 #Cybersecurity #HardwareHacking #FreeRTOS #ReverseEngineering #Firmware #InternetOfThings #IoT #OpenSource
```

---

### Option B: LinkedIn Long-Form Article Title & Outline

* **Title**: *Engineering a Modular Cybersecurity Multi-Tool: Concurrency, RF Switching, and Hardware Cryptography on STM32WB55 Dual-Core Silicon*
* **Author**: AJ60
* **Structure**:
  1. **The Problem**: Proprietary hardware vs. accessible open-source security research.
  2. **The Architecture**: Dual-core partitioning (Cortex-M4 application core + Cortex-M0+ wireless coprocessor).
  3. **Concurrency Bottlenecks**: Solving I2C bus starvation with FreeRTOS priority-inheritance mutexes and 9-pulse bus self-healing.
  4. **The RF & Crypto Subsystems**: PN532 hardware Crypto1, EMV APDU tunneling, and Ebyte E07 +20 dBm PA/LNA RF switch timing.
  5. **The Bootloader Pitfall**: How reverse-engineering pin PB4 saved DIY hardware from the DFU bootloop trap.
  6. **Conclusion & Open-Source Links**.

---

## 2. 📄 CV / Resume Portfolio Entry

Add this entry under your **Projects** or **Technical Experience** section:

### **Lead Embedded Systems Architect & Hardware Engineer — DIY Flipper Zero (OLED Edition)**
*Repository: [github.com/AJ60/Flipper_OLED_PCF8574_PN532](https://github.com/AJ60/Flipper_OLED_PCF8574_PN532)* | *2024 – Present*

* **Heterogeneous Dual-Core Architecture**: Ported and optimized the Furi OS / FreeRTOS embedded firmware stack for the STMicroelectronics STM32WB55CGU6 MCU (ARM Cortex-M4 @ 64 MHz + Cortex-M0+ @ 32 MHz with IPCC mailbox BLE coprocessor).
* **Real-Time Concurrency & Mutex Engineering**: Engineered multi-threaded I2C/SPI bus arbitration, eliminating display frame stutter and input lag by elevating input service tasks to `FuriThreadPriorityHighest` with FreeRTOS priority-inheritance mutexes; achieved $< 2.5\text{ ms}$ input response latency at 30 FPS OLED refresh.
* **Cryptographic & NFC Protocol Engineering**: Integrated an NXP PN532 controller over dedicated hardware `I2C3`, implementing hardware Crypto1 cipher acceleration for MIFARE Classic 1K/4K nested sector decryption and ISO 14443-4 APDU frame tunneling for contactless EMV payment card security auditing.
* **Multi-Band RF Frontend & PA/LNA Switching**: Architected dual Sub-GHz transceiver subsystems supporting onboard CC1101 and external high-power Ebyte E07 modules (+20 dBm / 100 mW), engineering microsecond-precision GaAs RF switch timing between hardware `IOCFG2` (RXEN) and GPIO `PA5` (TXEN).
* **Discrete Analog Signal Processing**: Designed a discrete 125 kHz LF-RFID analog frontend utilizing push-pull bipolar carrier drivers, a tuned LC resonant tank ($Q \approx 30$), envelope detector diode demodulation, and op-amp signal conditioning.
* **Power Telemetry & Electrochemical Modeling**: Integrated an INA219 current/power monitor on the raw battery side to compute real-time electrochemical discharge curves and USB charging state machines.
* **Reverse Engineering & Bootloader Hardening**: Diagnosed an unrecoverable DFU bootloop vulnerability caused by an MCU pin `PB4` collision in legacy desktop tooling, authoring a single-stage standalone 0x08000000 firmware image flashable via standard `dfu-util`.
* **Testing & Quality Assurance**: Built an automated host-executable unit-test harness (`test_host.sh`) with 100% pass rate across 41 automated test cases, adhering to MISRA C principles and clang-format style gates.

**Core Competencies**: *C11, ARM Cortex-M4/M0+, FreeRTOS, STM32CubeWB, I2C/SPI/UART, Hardware Cryptography (Crypto1, ISO 14443-4), Sub-1 GHz RF (CC1101, E07 PA/LNA), PCB & Breadboard EDA (Cirkit Designer, KiCad), SCons, Python 3.11, dfu-util, OpenOCD.*

---

## 3. 🎥 YouTube Video Production Kit & Demonstration Script

### Video Metadata
* **Video Title Ideas**:
  1. *I Built a DIY Flipper Zero on STM32WB55 — Complete Engineering Breakdown & Live Demos* (Recommended)
  2. *How to Build Your Own Flipper Zero from Scratch: OLED, PN532 NFC & +20dBm Sub-GHz!*
  3. *DIY Flipper Zero Deep Dive: Hardware Architecture, Reverse Engineering & Demo*
* **Tags**: `flipper zero, diy flipper zero, stm32wb55, hardware hacking, cybersecurity, pn532 nfc, cc1101 sub-ghz, freertos, embedded systems, aj60, oled flipper`
* **Video Description**:
  ```text
  In this video, I break down the engineering behind the DIY Flipper Zero (OLED Edition) — a fully functional, modular cybersecurity research platform built on the STM32WB55 dual-core microcontroller.

  We cover:
  - Why this project was built and how it overcomes commercial hardware lock-in
  - Complete wiring breakdown (OLED, PCF8574, PN532 NFC, CC1101 Sub-GHz, 125kHz RFID, INA219 power gauge)
  - Live Demos: Sub-GHz replay, PN532 NFC card cracking, contactless EMV bank card APDU reading, and the hidden Konami Code Stealth Mode
  - How to flash the firmware safely and avoid the infamous PB4 DFU bootloop trap!

  🔗 GitHub Repository (Code, Schematics & Whitepaper):
  https://github.com/AJ60/Flipper_OLED_PCF8574_PN532

  ⏱️ TIMESTAMPS:
  00:00 - Introduction & Project Vision
  01:15 - Modular Hardware Breakdown (The 8 Breakout Modules)
  03:00 - Core Electronics & Cirkit Designer Schematic
  04:30 - Live Demo 1: OLED & Input Concurrency (Zero Lag)
  05:45 - Live Demo 2: PN532 NFC Cracking & EMV Bank Card Reading
  07:15 - Live Demo 3: Sub-GHz Transmission & Ebyte E07 +20dBm Module
  08:45 - Live Demo 4: Covert Stealth Mode (The Konami Code)
  10:00 - The PB4 Bootloop Trap Explained & Safe 3-Step Flashing
  11:45 - Conclusion, Open-Source Credits & Community Roadmap

  ⚖️ DISCLAIMER: This video and hardware platform are presented strictly for authorized educational and academic security research purposes.
  ```

---

### Step-by-Step Video Script & Visual Cue Board

| Time | Section | Visual / Camera Cue | Spoken Script / Dialogue Summary |
|---|---|---|---|
| **00:00** | **Hook & Intro** | Close-up of DIY Flipper booting up, showing the OLED desktop pet, then panning out to the breadboard/handheld assembly. | *"The Flipper Zero revolutionized portable security auditing. But what if you can't get one due to high costs or import restrictions? Today, I'm showing you how I built the DIY Flipper Zero OLED Edition—a fully modular, open-source security multi-tool running on a dual-core STM32WB55 chip with an OLED display, dedicated PN532 NFC, and high-power Sub-GHz radio."* |
| **01:15** | **Hardware Breakdown** | Graphic overlay of the 8 modular components (WeAct MCU, OLED, PCF8574, PN532, CC1101, RFID tank, MicroSD, INA219). | *"Instead of proprietary multi-layer flex PCBs, this entire system is constructed from commercial breakout boards. The brain is the WeAct STM32WB55 running dual ARM Cortex cores. The eyes are an I2C OLED display, the hands are a PCF8574 keypad expander, and our wireless tools include a CC1101 radio, discrete 125kHz RFID tank, and an NXP PN532 NFC reader."* |
| **03:00** | **Wiring & Schematics** | Split-screen showing the Cirkit Designer schematic (`misc/cirkit_wiring_diagram.png`) with wire callouts. | *"Here is the authoritative wiring schematic. Notice how we segregated the buses: I2C1 powers the display, keypad, and INA219 battery gauge, while the PN532 NFC reader is isolated on hardware I2C3 to prevent bus contention. SPI1 is shared at high speed between the MicroSD card and the CC1101 radio."* |
| **04:30** | **Live Demo 1: UI & Concurrency** | Over-the-shoulder shot of the OLED pet menu. Navigating through apps rapidly with the 5-way joystick. | *"Under the hood, FreeRTOS manages real-time concurrency. Even when streaming full-screen 128x64 graphics at 30 frames per second, keypad reads are elevated to highest priority with priority-inheritance mutexes—giving us instantaneous sub-3 millisecond response times with zero stutter."* |
| **05:45** | **Live Demo 2: NFC & EMV** | Tapping a MIFARE Classic card, then a contactless payment card against the PN532 antenna. | *"Let's test NFC. The PN532 features dedicated hardware Crypto1 acceleration. In seconds, it cracks MIFARE Classic sectors using our embedded dictionary engine. Furthermore, with ISO 14443-4 APDU frame tunneling, it can inspect contactless EMV bank cards, safely retrieving card expiration and account info for authorized security auditing."* |
| **07:15** | **Live Demo 3: Sub-GHz Radio** | Triggering a Sub-GHz capture, then showing an external Ebyte E07 module connected to the 18-pin expansion header. | *"For Sub-GHz, the firmware includes over 195 protocols. We can use the internal CC1101 or switch directly in Settings to an external Ebyte E07 module equipped with a +20 dBm power amplifier and LNA. The firmware automatically sequences the RXEN and TXEN RF switches to protect the amplifier from burnout."* |
| **08:45** | **Live Demo 4: Stealth Mode** | Entering the Konami Code (`Up, Up, Down, Down, Left, Right, Left, Right`) on desktop. | *"Security researchers sometimes need to travel without drawing attention. Entering the Konami Code triggers our Covert Stealth Mode: the haptic motor vibrates silently, and instantly all hacking modules vanish from the menu, leaving behind a completely benign retro gaming handheld. Repeat the code to restore all tools."* |
| **10:00** | **The PB4 Trap & Flashing** | Screen recording of `dfu-util` flashing the standalone `.bin` to `0x08000000`. | *"Crucial warning: NEVER click 'Repair' in official qFlipper! On official hardware, pin PB4 is Button Left; on our DIY board, PB4 is PN532 I2C3 SDA. Stock bootloaders think Button Left is held down, trapping your device in a bootloop. Instead, use our standalone single-stage firmware image and flash directly to 0x08000000 via dfu-util or STM32CubeProgrammer."* |
| **11:45** | **Conclusion & Links** | Displaying the GitHub repository page and CREDITS.md. | *"All code, schematics, and our comprehensive academic whitepaper are completely open source on GitHub under GPL-3.0. Massive credit to the Momentum and Flipper Zero open-source communities. Check the links below to build your own!"* |

---

## 4. 📸 Instagram & Threads Visual Carousel Guide

Create a **10-slide visual carousel** with high-contrast hardware photography and bold graphical text overlays:

* **Slide 1 (Cover)**: High-resolution beauty shot of the DIY Flipper Zero with OLED active.  
  *Text Overlay*: **"I Built a DIY Flipper Zero on STM32WB55. Here's How."**
* **Slide 2**: Component knolling photo (WeAct board, OLED, PCF8574, PN532, CC1101, MicroSD).  
  *Text Overlay*: **"The 8 Modular Building Blocks — 100% COTS Hardware."**
* **Slide 3**: Cirkit Designer schematic overlay.  
  *Text Overlay*: **"Dual-Bus Architecture: Isolating I2C1 Display & I2C3 NFC."**
* **Slide 4**: Macro shot of the 0.96" / 1.3" OLED showing the desktop pet.  
  *Text Overlay*: **"Monochrome OLED Subsystem: 128×64 Pagination & 30s Burn-In Sleep."**
* **Slide 5**: Close-up of the PCF8574 keypad and haptic motor.  
  *Text Overlay*: **"Zero Input Latency: Priority-Inheritance FreeRTOS Mutex Guards."**
* **Slide 6**: PN532 module reading a card with status LED lit.  
  *Text Overlay*: **"Hardware Crypto1 Acceleration: MIFARE Classic & EMV APDU Tunneling."**
* **Slide 7**: Ebyte E07 +20 dBm external antenna attached to expansion header.  
  *Text Overlay*: **"High-Power Sub-GHz: +20 dBm (100 mW) PA/LNA RF Switch Synchronization."**
* **Slide 8**: Split photo: Standard Menu vs "Games Only" Stealth Mode.  
  *Text Overlay*: **"Covert Stealth Mode: Konami Code (▲▲▼▼◄►◄►) Masks All Tools."**
* **Slide 9**: Graphic warning showing the PB4 pin diagram.  
  *Text Overlay*: **"The Bootloader Trap: Single-Stage Direct Flashing to 0x08000000."**
* **Slide 10 (Call to Action)**: Screenshot of the GitHub repository header.  
  *Text Overlay*: **"100% Open Source. Full Schematics & Firmware on GitHub."**

### Instagram Caption
```text
Building a complete cybersecurity multi-tool from scratch on breadboard! 🐬🛠️

I re-engineered the Flipper OS / FreeRTOS firmware to run on a dual-core STM32WB55 microcontroller with standard breakout modules:
👀 1.3" I2C OLED (SSD1306/SH1106)
🎮 PCF8574 keypad expander with sub-3ms latency
💳 NXP PN532 NFC reader with hardware Crypto1 & EMV bank card APDU reading
📻 Dual Sub-GHz transceivers (+20 dBm high-power external E07 PA/LNA)
🏷️ Discrete 125 kHz analog LF-RFID tank
🔋 INA219 battery fuel gauge with authentic charging animations
🎮 Covert Stealth Mode: Konami Code hides all pentest tools behind a retro-gaming menu!

Full schematics, engineering whitepaper, and firmware available on GitHub:
🔗 Link in bio: github.com/AJ60/Flipper_OLED_PCF8574_PN532

#hardwarehacking #flipperzero #embedded #stm32 #cybersecurity #iot #makersgonnamake #reverseengineering #electronics #opensource
```

---

## 5. 🌐 Facebook, Reddit & Community Forum Announcement

**Target Communities**: *Reddit r/embedded, r/flipperzero, r/netsec, r/hardwarehacking, Hacker News, Discord & Telegram groups.*

### Post Title:
`[Release] DIY Flipper Zero (OLED Edition) — Open-source STM32WB55 cybersecurity platform with PN532 NFC, dual CC1101, and FreeRTOS concurrency`

### Post Body:
```text
Hey everyone,

I'm excited to share the release of the DIY Flipper Zero (OLED Edition) — a complete, ground-up adaptation of the Momentum / Flipper firmware engineered for custom STM32WB55 hardware using standard off-the-shelf breakout modules.

GitHub Repository: https://github.com/AJ60/Flipper_OLED_PCF8574_PN532

Why build this?
Commercial multi-tools are fantastic, but high retail prices, supply shortages, and customs import issues have made them difficult to obtain for many students, makers, and researchers worldwide. Furthermore, proprietary flex PCBs make repairs and custom hardware experimentation difficult.

Key Architectural Solutions:
1. Display & Keypad Concurrency (I2C1): Monochrome SSD1306/SH1106 OLED (128×64) and PCF8574 keypad sharing I2C1 @ 400 kHz. Input service tasks run at FuriThreadPriorityHighest with FreeRTOS priority-inheritance mutexes, guaranteeing sub-millisecond keypad latency with zero dropped presses during full-screen 30 FPS animations. Includes 30s automatic display burn-in protection.
2. NFC Re-Architecture (NXP PN532 on Dedicated I2C3): Replaced the proprietary ST25R3916 with an NXP PN532 on a dedicated I2C3 bus (PA7 SCL / PB4 SDA). Implements hardware Crypto1 acceleration for MIFARE Classic 1K/4K nested sector decryption and ISO 14443-4 APDU frame tunneling for contactless EMV payment cards.
3. Dual Sub-GHz Transceivers: Onboard CC1101 radio + dynamic runtime switching to external high-power transceivers (Ebyte E07-433M20S / E07-900M20S with +20 dBm PA/LNA). Features automated RF switch synchronization between CC1101 IOCFG2 (RXEN) and MCU pin PA5 (TXEN).
4. Discrete 125 kHz LF-RFID: Discrete resonant LC tank driven by push-pull bipolar transistors, envelope detector diode demodulation, and op-amp signal conditioning.
5. Accurate Fuel Gauge Telemetry (INA219): Shunt resistor positioned on the raw battery side (3.0V–4.2V, prior to 5V boost conversion) to enable authentic electrochemical discharge curves and USB charging animations.
6. Resolving the Official qFlipper PB4 Trap: On official hardware, MCU pin PB4 is Button Left; on our DIY board, PB4 is PN532 I2C3 SDA. Stock bootloaders treat PB4 as permanently pressed, causing an unrecoverable DFU bootloop! We solved this by architecting a single-stage standalone firmware image flashed directly to 0x08000000 via dfu-util or STM32CubeProgrammer.
7. Covert Stealth Mode: Entering the Konami Code (▲▲▼▼◄►◄►) on desktop instantly conceals all pentest tools behind a benign retro gaming handheld interface.

Comprehensive Documentation:
- Complete visual breadboard wiring diagram (Cirkit Designer)
- Full system architecture & waterfall boot lifecycle guides
- Research-grade academic whitepaper detailing concurrency models and RF benchmarks
- Troubleshooting FAQ & external tools guide

Huge credits to the Momentum firmware team, Flipper Devices Inc., Unleashed, RogueMaster, and the open-source hardware community!

Feedback, pull requests, and bench test reports are warmly welcome!
Repository: https://github.com/AJ60/Flipper_OLED_PCF8574_PN532
```
