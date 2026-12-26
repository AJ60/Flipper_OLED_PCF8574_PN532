# 🐬 Modified qFlipper for DIY Flipper Zero

> Modified version of the official **qFlipper** desktop application that allows flashing and recovering raw STM32WB55 development boards without requiring factory OTP pre-configuration.

**Maintainer**: [**AJ60**](https://github.com/AJ60)  
**Repository**: [https://github.com/AJ60/Flipper_OLED_PCF8574_PN532](https://github.com/AJ60/Flipper_OLED_PCF8574_PN532)

---

## 📦 What Is In This Directory?

* **`qFlipperMod.7z`**: Pre-built portable Windows build of modified qFlipper with patched bootloader verification logic.

---

## 🚀 How to Use

> [!CAUTION]
> **DO NOT click "REPAIR" in qFlipper on DIY `Flipper_OLED_PCF8574_PN532` hardware.**
> Because `PB4` is shared (I2C3 SDA / SPI NFC MISO / LPUART1 TX), flashing the stock Flipper bootloader via **"REPAIR"** causes a DFU bootloop. Use the custom firmware update package (`.tgz`) or DFU full image (`.dfu`/`.bin`) from `dist/f7-C/` instead.

1. Extract **`qFlipperMod.7z`** to a folder on your computer using 7-Zip or WinRAR.
2. Put your WeAct STM32WB55 board into **DFU mode** (hold **BOOT0**, connect USB, release **BOOT0**).
3. Run **`qFlipper.exe`** from the extracted directory.
4. Select **"Install from file"** to flash the custom **`.tgz`** / **`.dfu`** firmware package from [Releases](https://github.com/AJ60/Flipper_OLED_PCF8574_PN532/releases). **Never** click **"REPAIR"**.

---

## 📄 License & Attribution

Based on the open-source [qFlipper](https://github.com/flipperdevices/qFlipper) application under the GNU General Public License v3.0.