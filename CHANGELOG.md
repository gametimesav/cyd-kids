# Changelog

## v1.1.2
- Version-only release to verify the HTTPS OTA update from v1.1.1 on physical hardware. No application behavior changes.

## v1.1.1
- Versioned USB factory binaries and install manifests to prevent stale cached downloads.
- Display the running firmware version in Settings and enlarge the Software update button.
- Verify factory and OTA files match the published version before deploying.

## v1.1.0
- Standalone GitHub Pages HTTPS OTA updates, with controller-specific manifests and MD5 validation.
- Software update page with version, status, check and install controls; automatic checks every six hours.
- No Home Assistant API, native OTA listener or preset Wi-Fi credentials.
- GitHub Actions builds and verifies USB and OTA images before publication.

## v1.0.2 — 2026-12-20
- Simplified child-friendly launcher: clock, calculator, settings.
- Removed screen branding, weather, calendar and stopwatch.
- Rotated display 180° using LVGL and preserved native touch calibration.
- Removed weather API dependency.

## v1.0.1
- ST7789V version with five-point persistent touchscreen calibration.
- Lower pressure threshold, faster touch polling and enlarged tap targets.
- Tap-to-unlock alternative to gestures.

## v1.0
- Initial standalone CYD firmware with LVGL.
