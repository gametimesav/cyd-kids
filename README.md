# CYD Kids

[Web installer](https://gametimesav.github.io/cyd-kids/)

Standalone ESP32 CYD 2.8-inch touchscreen firmware. No Home Assistant, MQTT, native OTA listener, browser, messaging or cellular service.

## Current version: 1.1.2

Clock, calculator, settings, 180° portrait display and five-point touch calibration. Compatible controller variants: ILI9341, ST7789V and ILI9342.

## Install or migrate

1. Open the web installer using desktop Chrome or Edge. Select your verified display controller (or run detection on blank boards).
2. Install the matching firmware via USB **once** to bootstrap OTA. Factory flashing can erase settings; provision Wi-Fi again through the installation dialog using Improv Serial if needed.
3. Follow the calibration targets if prompted. No ESPHome dashboard or Home Assistant is required.
4. On the board, open **Settings → Software update**. It checks after network time sync and every six hours; tap Check for updates to check now. Tap Install update to install a newer matching version. The Settings header displays the running firmware version. USB manifests and binaries have versioned filenames to prevent older cached downloads. Keep power connected until it restarts.

The device validates HTTPS certificates, uses controller-specific manifests, and checks each OTA application image's MD5. No Wi-Fi credentials or OTA passwords are committed or embedded. Wi-Fi is for time and updates; the calculator works offline.

## Publish an update

Change `firmware_version` in `cyd-kids.yaml` (MAJOR.MINOR.PATCH) and update CHANGELOG.md. The Factory installer build workflow builds USB and OTA binaries for all three display variants. After success, the deployment workflow validates matching versions and hashes and publishes to GitHub Pages. Only bump the version when releasing firmware. Each device checks the endpoint for its specific controller. A failed build is not published.

- [ST7789 OTA manifest](https://gametimesav.github.io/cyd-kids/st7789.ota.json)
- [ILI9341 OTA manifest](https://gametimesav.github.io/cyd-kids/ili9341.ota.json)
- [ILI9342 OTA manifest](https://gametimesav.github.io/cyd-kids/ili9342.ota.json)

For USB recovery, use the web installer. No automatic reboot/install without selecting Install update.

## Local build

Python 3.12+ with ESPHome 2026.12.2: `python build-factory.py`. Use `--variant st7789|ili9341|ili9342|probe` to build one controller. See [installer-guide.md](installer-guide.md) for more.

The lock screen is decorative, not an authentication or parental-control mechanism. Physical OTA testing is required after the initial migration.
