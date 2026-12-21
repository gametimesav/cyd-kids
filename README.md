# CYD Kids

[Web installer](https://gametimesav.github.io/cyd-kids/)

Standalone ESP32 CYD 2.8-inch touchscreen firmware. No Home Assistant, MQTT, native OTA listener, browser, messaging or cellular service.

## Current version: 1.2.3

ILI9341 and ILI9342 factory/OTA firmware use a lighter touch threshold (150) and 15 ms polling. ST7789 retains threshold 250 and 20 ms polling. Existing touch calibration is preserved. Settings → Touch offers four pressure thresholds (100, 150, 200, 250), a board-default reset, and a tap test. Choices persist across restarts. Lower numbers detect lighter touches; if phantom taps occur, choose a higher threshold.

Colorful nine-icon launcher for Pet, Story, Science, Math, Read, Spelling, Games, Jokes and Settings. Matching 3-by-3 app menus leave unused slots empty; existing settings functions use icons, 180° portrait display and five-point touch calibration. Compatible controller variants: ILI9341, ST7789V and ILI9342.

## Install or migrate

1. Open the web installer using desktop Chrome or Edge. Select your verified display controller (or run detection on blank boards).
2. Install the matching firmware via USB **once** to bootstrap OTA. Factory flashing can erase settings; provision Wi-Fi again through the installation dialog using Improv Serial if needed.
3. Follow the calibration targets if prompted. No ESPHome dashboard or Home Assistant is required.
4. On the board, open **Settings → Update**. It checks after network time sync, every six hours, and after waking (rate-limited). Newer matching firmware installs automatically when the device is idle on the lock screen; manual Check for updates and Install update remain available. The Settings header displays the running firmware version. USB manifests and binaries have versioned filenames to prevent older cached downloads. Keep power connected until it restarts.

The device validates HTTPS certificates, uses controller-specific manifests, and checks each OTA application image's MD5. No Wi-Fi credentials or OTA passwords are committed or embedded. Wi-Fi is for time, updates and temporary local uploads; the calculator works offline.

## Publish an update

Change `firmware_version` in `cyd-kids.yaml` (MAJOR.MINOR.PATCH) and update CHANGELOG.md. The Factory installer build workflow builds USB and OTA binaries for all three display variants. After success, the deployment workflow validates matching versions and hashes and publishes to GitHub Pages. Only bump the version when releasing firmware. Each device checks the endpoint for its specific controller. A failed build is not published.

- [ST7789 OTA manifest](https://gametimesav.github.io/cyd-kids/st7789.ota.json)
- [ILI9341 OTA manifest](https://gametimesav.github.io/cyd-kids/ili9341.ota.json)
- [ILI9342 OTA manifest](https://gametimesav.github.io/cyd-kids/ili9342.ota.json)

For USB recovery, use the web installer. Automatic OTA is enabled in v1.1.3 and newer. OTA temporarily wakes the display and inhibits sleep until installation finishes or fails. Automatic retries are limited to once per 15 minutes after an attempted update.

## Optional battery charge indicator

Home shows the time at left and battery charge at right. To use the battery gauge with a single-cell LiPo, connect a 100 kΩ / 100 kΩ divider to GPIO35 (P3), with common ground. Do not connect raw LiPo voltage directly to the ADC. Enable **Settings → Battery → Battery sensor** only on boards with that divider. It is disabled by default; unknown or invalid readings show a gray battery and `--`. The displayed percentage is a voltage-based estimate, not a fuel-gauge measurement. Green is above 25%, yellow is 10–25%, red is 0–9%. ADC is averaged across 32 samples every 30 seconds when enabled, not during OTA. Settings → Battery shows both the measured GPIO35 voltage and the calculated battery voltage (2× ADC); Read now takes a fresh measurement. Compare battery voltage against a multimeter before relying on the estimate. With the equal resistor divider, a 4.20 V battery should read approximately 2.10 V at GPIO35.

## Power saving

Battery Saver is on by default. After 30 seconds of inactivity the backlight dims (20% maximum), after 45 seconds the device locks, and after 60 seconds the backlight switches off and LVGL rendering pauses. In Settings → Battery, toggle automatic dimming/screen sleep or choose 30, 60, 120 or 300 seconds; dimming starts halfway through that timeout. Choices persist across restarts. Tap and release to wake at the selected brightness; the first tap only wakes the display. Settings → Sleep works even with Battery Saver off. Wi-Fi remains in LIGHT power-save mode and OTA checks run even during display sleep. Automatic lock and OTA remain active regardless of the Battery Saver setting. MCU light/deep sleep is not enabled: reliable touchscreen wake-up needs hardware testing first. Actual battery savings depend on the board and battery.

## Local build

Python 3.12+ with ESPHome 2026.12.2: `python build-factory.py`. Use `--variant st7789|ili9341|ili9342|probe` to build one controller. See [installer-guide.md](installer-guide.md) for more.

The lock screen is decorative, not an authentication or parental-control mechanism. Physical OTA testing is required after the initial migration.

## SD card file manager (v1.2.0)

Settings → Files opens the microSD root. Use a FAT32 card. Browse folders and select an item to open, rename, move or delete it. Delete requires confirmation and folders must be empty. Move opens a folder picker; choose the destination and tap Move here. Existing names are not overwritten.

To upload, open the desired folder and tap Upload. On the same trusted Wi-Fi network, open the HTTP address displayed on the CYD and enter its temporary eight-digit code. Select files (maximum 16 MB each). Close the session on the CYD when done; it expires after five minutes. Uploads are local, unencrypted HTTP; never expose port 8080 to the internet. Firmware checks/install and screen sleep resume after the session closes.

Without a readable card, all built-in apps continue to work. Files shows an error and Retry SD; insert a readable card and retry. No card is automatically formatted and user files are not stored in OTA flash partitions. Do not remove the card during a write.

## Pixel and Shop

Pet has large Pixel and Shop icons. Pixel can be fed snacks, played with using toys, or rested for free. Start with 2 snacks and 1 toy. Math, Spelling, Science and Games offer starter challenges; correct answers earn one coin once per round. Spend coins on snacks (5), toys (8), or a permanent golden hat (15). Coins, inventory, hat and pet stats are saved in ESPHome preferences, independent of microSD. No real money or online payments. No offline neglect penalties. Story, Read and Jokes are still placeholders.

The SD card backend uses native ESP-IDF SPI/FAT storage rather than the unavailable ESPHome storage platform. Mount from Settings → Files (or Retry SD); avoid removing the card when writing.

### Graphics refresh (v1.2.1)

Native RGB565 rendering stays compatible with all three displays. Gradient launcher artwork, shaded icons, a detailed Pixel habitat and live pet-status bars use LVGL primitives rather than large image buffers.
