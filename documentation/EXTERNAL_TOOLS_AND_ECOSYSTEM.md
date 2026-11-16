# 🛠️ External Tools, Instrumentation & Development Ecosystem

**Author & System Architect**: [**AJ60**](https://github.com/AJ60)  
**Repository**: [https://github.com/AJ60/Flipper_OLED_PCF8574_PN532](https://github.com/AJ60/Flipper_OLED_PCF8574_PN532)  
**Target Hardware**: STM32WB55CGU6 (ARM Cortex-M4 @ 64 MHz + ARM Cortex-M0+ @ 32 MHz)

---

## 1. Overview & Tooling Topology

Developing, debugging, and maintaining an enterprise-grade embedded security platform on custom STM32WB55 silicon requires an integrated ecosystem of cross-compilers, build automation tools, hardware flashers, memory provisioners, and radio frequency (RF) instrumentation.

```mermaid
graph TD
    subgraph Host_Environment ["Host Workstation (Windows / Linux / macOS)"]
        GCC["ARM GNU Toolchain<br>arm-none-eabi-gcc 12.3"]
        PYTHON["Vendored Python 3.11<br>(oslex, colorlog, protobuf)"]
        FBT["Flipper Build Tool (fbt)<br>SCons Construction Framework"]
        OTP_TOOL["OTP Generator GUI<br>mics/FlipperOTP/"]
    end

    subgraph Flashing_Ecosystem ["Hardware Programming & Telemetry"]
        DFU_UTIL["dfu-util (USB DFU 0483:df11)"]
        CUBE_PROG["STM32CubeProgrammer"]
        STLINK["ST-Link V2 / OpenOCD (SWD)"]
        CLI_SERIAL["UART Serial Console (USART1 @ 230400)"]
    end

    subgraph Companion_Ecosystem ["Companion Software & Interfaces"]
        QFLIPPER["qFlipper Desktop (USB VCP 0483:5740)"]
        MOBILE_APP["Flipper Mobile App (BLE IPCC Mailbox)"]
        WEB_LAB["WebUSB / WebSerial Diagnostics"]
    end

    subgraph RF_Hardware_Lab ["RF & Electrical Test Instrumentation"]
        SDR["Software Defined Radio (HackRF / RTL-SDR)"]
        LOGIC_ANALYZER["Saleae Logic / PulseView (I2C / SPI)"]
        URH["Universal Radio Hacker (URH)"]
        VNA["NanoVNA (125 kHz / 433 MHz Antenna Tuning)"]
    end

    Host_Environment --> Flashing_Ecosystem
    Flashing_Ecosystem --> Companion_Ecosystem
    Host_Environment -.-> RF_Hardware_Lab
```

---

## 2. Embedded Cross-Compilation Toolchain

### 2.1 ARM GNU Embedded Toolchain (`arm-none-eabi-*`)
The firmware is cross-compiled using the **ARM GNU Toolchain** targeting the ARM Cortex-M4 32-bit RISC core with hardware Floating Point Unit (FPU - ARMv7E-M / FPv4-SP-D16):
* **`arm-none-eabi-gcc`**: Compiler driving both C11 (`-std=gnu11`) and C++17 (`-std=gnu++17`) compilation units.
* **`arm-none-eabi-gdb`**: Interactive source-level debugger for hardware breakpoints and register inspection over SWD.
* **`arm-none-eabi-objcopy`**: Extracts raw memory binaries (`.bin`), Intel HEX images (`.hex`), and prepares DFU descriptors.
* **`arm-none-eabi-nm` & `arm-none-eabi-size`**: Inspects symbol tables, verifies zero watchdog resets (`IWDG initialized == 0`), and monitors flash/RAM sector budgets.

### 2.2 Vendored Python Build Environment
On Windows workstations, system-installed Python distributions frequently suffer from missing native dependencies, broken path separators, or DLL version mismatches. To guarantee deterministic 100% reproducible builds, this repository bundles a self-contained **Python 3.11.9 runtime** under `toolchain/x86_64-windows/`:
* Includes pre-compiled wheels for `SCons`, `oslex`, `colorlog`, `protobuf`, `heatshrink2`, `pillow`, and `pylibftdi`.
* Eliminates the need for global administrative Python package installations.

---

## 3. Build Automation: SCons & FBT (Flipper Build Tool)

The compilation pipeline is powered by **SCons** (Software Construction Tool), wrapped by the project's **FBT (Flipper Build Tool)** architecture:

### 3.1 Key Build Configuration Files
* **`SConstruct`**: Top-level entry point defining the construction environment, compiler toolchain paths, and high-level targets (`basic_dist`, `updater_package`, `fap_dist`, `lint_all`, `format_all`).
* **`fbt_options.py`**: Canonical hardware flags:
  ```python
  TARGET_HW = 7            # STM32WB55 Architecture
  COMPACT = 1              # Enable size-optimized builds (-Os)
  DEBUG = 0                # Release build without debug symbols in binary
  FIRMWARE_ORIGIN = "Momentum"
  ```
* **`firmware.scons`**: Configures link-time optimization (LTO), garbage collection of unused sections (`-ffunction-sections`, `-fdata-sections`, `-Wl,--gc-sections`), and memory map placement.

### 3.2 Standard Build Commands
```powershell
# Set vendored toolchain environment (Windows PowerShell)
$env:PATH = "$PWD/toolchain/x86_64-windows/python;$PWD/toolchain/x86_64-windows/bin;" + $env:PATH
$env:FBT_NO_SYNC = "1"

# 1. Compile Core Firmware (Outputs to build/f7-firmware-C/):
python -m SCons TARGET_HW=7

# 2. Compile Complete Distribution (Firmware + Updater + Assets + 200+ FAPs):
python -m SCons TARGET_HW=7 --with-updater updater_package fap_dist
```

---

## 4. Flashing, Provisioning & Hardware Debugging Tools

### 4.1 `dfu-util` (Device Firmware Upgrade)
The primary open-source CLI utility for flashing raw firmware binaries over USB DFU mode (`0483:df11`):
```bash
./toolchain/x86_64-windows/bin/dfu-util.exe -a 0 -s 0x08000000:leave -D dist/f7-C/flipper-z-f7-full-*.bin
```
* **`-a 0`**: Selects internal flash memory bank (Interface 0).
* **`-s 0x08000000:leave`**: Targets the base of STM32WB55 flash (`0x08000000`) and issues a USB DFU detachment reset after programming so the device boots immediately.
* **`-D`**: Specifies the target binary image.

### 4.2 STM32CubeProgrammer (STMicroelectronics)
ST's official graphical and command-line utility used for:
* Visual sector-by-sector flash inspection and verification.
* Programming User Option Bytes (`nBOOT0`, `nSWBOOT0`, `SRAM2_PE`).
* Flash readout protection (RDP Level 0 / 1) audits.

### 4.3 ST-Link V2 & OpenOCD (Serial Wire Debug)
For deep kernel debugging and FreeRTOS task inspection:
* **Connections**: MCU pin `PA13` (`SWDIO` / Pin 12) and `PA14` (`SWCLK` / Pin 10) connected to an ST-Link V2 debugger.
* **OpenOCD Target Script**: Targets dual-core `stm32wbx.cfg`, exposing GDB server on `localhost:3333` and telnet console on `localhost:4444`.
* **Hardware ITM / SWO Tracing**: Captures real-time interrupt latency and task context switches with zero CPU overhead.

### 4.4 Hardware UART CLI Console (`USART1`)
A dedicated high-speed serial CLI is exposed on the expansion header:
* **TX Pin**: `PB6` (Expansion Pin 13)
* **RX Pin**: `PB7` (Expansion Pin 14)
* **Baud Rate**: `230400 8N1` (or `115200` in legacy modes)
* Allows continuous real-time streaming of kernel logs, memory allocator statistics, and interactive Furi shell execution even when USB is disconnected.

---

## 5. Hardware Memory Provisioning: OTP Generator

The STM32WB55 features One-Time Programmable (OTP) flash sectors at `0x1FFF7000`. The bootloader checks this region during Phase 1 boot to identify board revision and display parameters.

### 5.1 `generate_otp_gui.exe` (mics/FlipperOTP/)
Authored to streamline OTP configuration:
* **Board Revision**: Set to **`12`** (WeAct STM32WB55 target).
* **Display Type**: Set to **`MGG`** (mandatory to instruct the HAL to initialize the SSD1306/SH1106 I2C OLED driver instead of the stock ST7567 SPI LCD).
* **Flasher Engine**: Connects directly to the ST DFU interface and burns the 64-byte profile table with validation checksums.

```text
  OTP Memory Address (0x1FFF7000)
  ┌────────────┬─────────────┬─────────────┬──────────────┬──────────────┐
  │ Magic Word │ Board Rev   │ Display ID  │ Color Code   │ Device Name  │
  │  0xBABE    │  0x000C     │    0x02     │    0x01      │   "Flipper"  │
  │  (2 Bytes) │ (Rev 12)    │   (MGG)     │   (Black)    │  (16 Bytes)  │
  └────────────┴─────────────┴─────────────┴──────────────┴──────────────┘
```

---

## 6. Companion Software & Desktop Ecosystem

### 6.1 `qFlipper` Desktop Application
* **Features**: Live screen streaming (mirroring the 128×64 OLED at 30 FPS over USB CDC), file manager (`/int` internal flash and `/ext` microSD card), screenshot capture, and log viewer.
* **The PB4 Conflict Resolution**: Official qFlipper incorporates a "Repair" button that attempts to download stock Flipper Zero bootloaders. As documented, stock bootloaders treat `PB4` as `Button Left`, causing a permanent DFU bootloop on DIY hardware (where `PB4` is PN532 `I2C3 SDA`). Our project documents this constraint and provides standalone DFU flashing to maintain flawless qFlipper compatibility without bootloops.

### 6.2 Flipper Mobile App (iOS / Android)
* Interacts over **Bluetooth Low Energy (BLE)** via the STM32WB55's Cortex-M0+ wireless coprocessor running the ST BLE light stack (v1.20.0).
* Provides remote control, on-the-fly `.sub` file sharing, and firmware updates via protobuf RPC over BLE.

---

## 7. Electronic Design Automation (EDA) & Schematics

### 7.1 Cirkit Designer
* Used to produce the authoritative, high-clarity **visual breadboard wiring diagram** ([`misc/cirkit_wiring_diagram.png`](../misc/cirkit_wiring_diagram.png)).
* Accurately details module layouts, color-coded jumper paths, resistor pull-ups, and power distribution rails.

### 7.2 KiCad & EasyEDA
* Used for schematic capture, netlist verification, and discrete analog design for the 125 kHz LF-RFID front-end ([`misc/rfid_lf.pdf`](../misc/rfid_lf.pdf)).

---

## 8. RF & Signal Analysis Instrumentation

Rigorous verification of radio and near-field subsystems requires specialized lab test equipment:

```text
  ┌────────────────────────────────────────────────────────────────────────┐
  │                   RF & Physical Layer Lab Test Suite                   │
  ├────────────────────────────┬───────────────────────────────────────────┤
  │ Instrument                 │ Verification Role & Frequency Bands       │
  ├────────────────────────────┼───────────────────────────────────────────┤
  │ HackRF One (SDR)           │ 1 MHz – 6 GHz RX/TX signal verification;  │
  │                            │ spectrum analysis for CC1101 harmonics;   │
  │                            │ power output (+20 dBm E07 PA) logging.    │
  ├────────────────────────────┼───────────────────────────────────────────┤
  │ RTL-SDR v4                 │ Sub-GHz ISM band monitoring (433/868/915) │
  │                            │ with GQRX and SDR# waterfall display.     │
  ├────────────────────────────┼───────────────────────────────────────────┤
  │ Universal Radio Hacker     │ Demodulation of ASK/OOK/FSK pulse trains; │
  │ (URH)                      │ KeeLoq, Nice Flor, and TPMS decoding.     │
  ├────────────────────────────┼───────────────────────────────────────────┤
  │ Saleae Logic Pro 16        │ Protocol decoding for I2C1 (400 kHz),     │
  │ (PulseView / Sigrok)       │ I2C3 (PN532), and SPI1 (32 MHz bus).      │
  ├────────────────────────────┼───────────────────────────────────────────┤
  │ NanoVNA Vector Network     │ Return loss (S11) measurement and antenna │
  │ Analyzer                   │ tuning; 125 kHz resonant coil balance.    │
  ├────────────────────────────┼───────────────────────────────────────────┤
  │ Proxmark3 RDV4             │ Benchmark reference for MIFARE Classic    │
  │                            │ Crypto1 recovery and EMV APDU traces.     │
  └────────────────────────────┴───────────────────────────────────────────┘
```

By combining this comprehensive suite of software, hardware, and RF test instrumentation, the DIY Flipper Zero platform delivers research-grade fidelity, hardware longevity, and rock-solid operational stability.
