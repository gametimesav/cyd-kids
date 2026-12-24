# CYD Kids factory installer

The webpage is an adult-facing utility for blank CYD 2.8-inch boards and the E32R40T 4-inch resistive board. It does not run on the child device. It uses ESP Web Tools over Web Serial.

## 4-inch E32R40T (320 × 480)

Skip the 2.8-inch display detection step. Manually select ST7796 — 4-inch CYD / E32R40T, confirm the board, and flash only after its manifest is ready. This profile has its own OTA manifest and does not use the GPIO27 Home switch. From v1.2.34, connect a normally-open momentary Home switch from GPIO32 (SDA) to GND on the I2C header; leave GPIO27 dedicated to backlight. Disconnect USB and battery before wiring. Run the five-point calibration at first boot. The first release needs physical testing of touch, colors, audio, battery and SD.

## Use a built bundle

1. Download the completed `cyd-kids-installer` artifact from the repository's Factory installer build workflow.
2. Unzip it into a folder. It contains `index.html`, six USB manifests, six merged factory binaries, five OTA manifests, five OTA application binaries, this guide and `start-installer.py`.
3. Run `python3 start-installer.py` (or `python start-installer.py` on Windows). Open the localhost address it prints in desktop Chrome or Edge. The site needs internet access to load ESP Web Tools. Keep the server running while flashing.
4. Connect a new board using a USB data cable. Confirm the factory-board warning.
5. If the display model is unknown, click **Start detection**, complete the temporary installation, and close the dialog. The installer reads automatically; if needed use **Read manually** on the same port. The detector reads display registers over the LCD SPI MISO pin and reports only known signatures. Some displays are unreadable or use unknown module IDs; manually choose a verified model in that case.
6. For ILI9341, run the optional GPIO34 light-sensor test. A changing reading suggests the standard CYD; a stable reading is inconclusive. Confirm the BAT connector before choosing E32R28T. Select/confirm ILI9341 standard, ILI9341 built-in battery, ST7789V or ILI9342, then click **Install firmware**. The install dialog writes the merged binary at offset zero. Use Chrome/Edge's serial device picker. Leave the board plugged in until the installer finishes.
7. Configure Wi-Fi through the install dialog using Improv Serial. The clock needs internet for its initial time synchronization. The calculator works offline.
8. Follow the touch targets on first boot. The factory firmware has the 180° LVGL screen orientation.

Factory images include **no real credentials and no inbound OTA listener**. They use a MAC-suffixed device name and serial-only Wi-Fi provisioning. Version 1.1.0 and newer download controller-specific updates directly from GitHub Pages over verified HTTPS. After joining Wi-Fi, open Settings → Software update to check and install a newer release. Checks also run automatically every six hours. Keep power connected until the board restarts. USB installation remains a recovery method; do not erase a configured board if you need its settings.

## Build locally

Python 3.12+, supported operating system with ESPHome build tooling. In the repo root:

```sh
python -m pip install esphome==2026.12.2
python build-factory.py
python installer-dist/start-installer.py
```

Use `python build-factory.py --validate-only` for schema validation without compiling. `--variant probe|ili9341|ili9341-battery|st7789|ili9342` builds just one image. The full installer requires all five manifests and binaries.
