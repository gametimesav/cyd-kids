# Web Installer
[
](https://gametimesav.github.io/cyd-kids/?utm_source=chatgpt.com)


# CYD Kids

Standalone touchscreen firmware for the ESP32 CYD 2.8-inch board. The interface is designed for a small, simple device with no browser, messaging, social apps, or cellular service.

## Current version: 1.0.2

- ESP32-2432S028 dual-USB ST7789V variant (240 × 320 portrait).
- Display and touch rotated 180° with LVGL hardware rotation.
- Tap-to-unlock screen, clock, calculator and settings.
- Large touch targets and adjustable backlight.
- Five-point on-device touchscreen calibration, with saved calibration.
- Wi-Fi for time synchronization and password-protected local OTA updates.
- No weather, calendar, stopwatch or external weather API calls.

The lock screen is decorative, not an authentication mechanism or parental-control system. Use a trusted local network. The project does not implement an internet browser.

## Installation

1. Use ESPHome Device Builder 2026.12 or newer.
2. Create a device or replace the existing device YAML with [cyd-kids.yaml](cyd-kids.yaml). The internal device name is `pocket-cyd` for compatibility with previous OTA installations.
3. Copy the missing keys from [secrets.example.yaml](secrets.example.yaml) into your local ESPHome `secrets.yaml`. Replace placeholders with your own credentials. Never commit your actual secrets.
4. Validate and install via USB, or use local OTA if the previous firmware is already on the board.
5. If needed, follow the five on-screen calibration targets: hold each target briefly and release. Wait 10 seconds after success before disconnecting power.

### Touch troubleshooting

- Open Settings → Calibrate touch if coordinates are offset or reversed.
- If tapping is unreliable, the default touch polling interval is 20 ms and threshold is 250. Raise `touch_pressure` slightly if phantom touches appear, or lower it cautiously if normal touches are missed.
- If you cannot open Settings, set `force_touch_calibration: "true"` in the substitutions and reinstall. Once calibrated, set it back to `"false"` and reinstall to keep the saved calibration.
- Do not add a second rotation to the display component: LVGL handles both display rotation and touch rotation.

### Validation

Version 1.0.2 passed ESPHome 2026.12.2 configuration validation, C++ generation and host tests of the calibration math across all eight axis/mirroring combinations. Full target compilation and physical testing of this particular version were not yet verified.

See [CHANGELOG.md](CHANGELOG.md) for project history.
