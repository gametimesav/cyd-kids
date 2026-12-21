# CYD Kids

[Web installer](https://gametimesav.github.io/cyd-kids/)

Standalone ESP32 CYD 2.8-inch touchscreen firmware. No Home Assistant, MQTT, native OTA listener, browser, messaging or cellular service.

## Current version: 1.2.12

ILI9341 and ILI9342 factory/OTA firmware use a lighter touch threshold (150) and 15 ms polling. ST7789 retains threshold 250 and 20 ms polling. Existing touch calibration is preserved. Settings → Touch offers four pressure thresholds (100, 150, 200, 250), a board-default reset, and a tap test. Choices persist across restarts. Lower numbers detect lighter touches; if phantom taps occur, choose a higher threshold.

Colorful nine-icon launcher for Pet, Games, Science, Math, Read, Spelling, Parents, Jokes and Settings. Matching 3-by-3 app menus leave unused slots empty; existing settings functions use icons, 180° portrait display and five-point touch calibration. Compatible controller variants: ILI9341, ST7789V and ILI9342. The E32R28T ILI9341 battery profile uses onboard GPIO34 sensing.

## Maintenance-only OTA

All GitHub checks and downloads take place in a short recovery boot without the graphics interface. Normal operation never opens an HTTPS connection for updates. A successful check is remembered across restarts. Automatic checks occur at idle every six hours or after waking if the last check was at least 15 minutes ago; a manual check can run immediately unless a failed attempt is cooling down for five minutes. The single Check for updates button also installs a newer matching version automatically. The display may be blank during maintenance: keep USB power connected. Parents → Wi-Fi / Updates → Hold to restart restarts without disconnecting the battery.

## Install or migrate

1. Open the web installer using desktop Chrome or Edge. Select your verified display controller (or run detection on blank boards).
2. Install the matching firmware via USB **once** to bootstrap OTA. Factory flashing can erase settings; provision Wi-Fi again through the installation dialog using Improv Serial if needed.
3. Follow the calibration targets if prompted. No ESPHome dashboard or Home Assistant is required.
4. On the board, open **Settings → Update**. It checks in maintenance mode after network time sync and when idle, every six hours, and after waking (15-minute rate limit). Newer matching firmware installs automatically. The Check for updates button performs both steps. The Settings header displays the running firmware version. USB manifests and binaries have versioned filenames to prevent older cached downloads. Keep power connected until it restarts.

The device validates HTTPS certificates, uses controller-specific manifests, and checks each OTA application image's MD5. No Wi-Fi credentials or OTA passwords are committed or embedded. Wi-Fi is for time, updates and temporary local uploads; the calculator works offline.

## Publish an update

Change `firmware_version` in `cyd-kids.yaml` (MAJOR.MINOR.PATCH) and update CHANGELOG.md. The Factory installer build workflow builds USB and OTA binaries for all three display variants. After success, the deployment workflow validates matching versions and hashes and publishes to GitHub Pages. Only bump the version when releasing firmware. Each device checks the endpoint for its specific controller. A failed build is not published.

- [ST7789 OTA manifest](https://gametimesav.github.io/cyd-kids/st7789.ota.json)
- [E32R28T built-in battery OTA manifest](https://gametimesav.github.io/cyd-kids/ili9341-battery.ota.json)
- [ILI9341 OTA manifest](https://gametimesav.github.io/cyd-kids/ili9341.ota.json)
- [ILI9342 OTA manifest](https://gametimesav.github.io/cyd-kids/ili9342.ota.json)

For USB recovery, use the web installer. Automatic OTA is enabled in v1.1.3 and newer. OTA temporarily wakes the display and inhibits sleep until installation finishes or fails. Failed maintenance checks retry after five minutes.

## Optional battery charge indicator

Home shows time and estimated battery percentage. The E32R28T built-in battery installer profile automatically uses GPIO34 (onboard 100k/100k divider). Other firmware preserves a previously configured battery source (including GPIO35 external divider); unconfigured standard boards leave the gauge gray. There is no battery selection in Settings. For an existing device using the standard profile without a saved battery source, the verified built-in battery profile must be installed via USB to enable GPIO34. Never connect raw LiPo voltage to an ADC. A powered charger may present voltage when no cell is connected: the gauge estimates voltage, not confirmed physical presence or charging state. Green is above 25%, yellow 10–25%, red 0–9%. Samples are averaged and read every 10 seconds, excluding OTA and file sessions.
 
On wake, an eligible check runs after three seconds of inactivity on the lock screen or launcher, if Wi-Fi, clock and SD access are ready. A failed maintenance check retries after five minutes; a successful check is remembered across reboots. No sleep interrupts installation.

## Parents

The PIN-protected menu includes a first-try accuracy learning report, reset with confirmation (scores, coins and pet items only), saved brightness, a sleep/saver submenu, Wi-Fi/Updates links and a local device monitor. The optional bedtime/wake schedule starts disabled and does not enforce a screen-time lockout. New learning statistics start at zero; no remote monitoring registration is added.

The bottom-left launcher icon opens a masked four-digit PIN keypad. Three unsuccessful attempts pause entry for 30 seconds. The parent-only page contains the existing automatic sleep controls. Leaving the page or locking/sleeping the device requires entering the PIN again. This fixed firmware PIN is a basic child-access deterrent, not a security boundary; its verifier is public and can be recovered by inspecting the firmware.

## Pixel Pet SD question packs

v1.2.12 lowers the SD worker's heap gate from 32 KiB to 20,000 bytes (8 KiB contiguous), leaving the worker's 6 KiB stack unchanged; card SPI runs at 4 MHz. Question labels report the fallback reason (low RAM, no card, no bank, bad bank, read error, busy, timeout, too long), and serial logs report the exact selected file and record. Parents → Device monitor reports the last SD status. Card files are not reformatted or modified.

Use the same FAT32 microSD card containing the original Pixel Pet `PIXEL/Pmmgd.BIN` question banks (256-byte fixed records). No reformatting or copying is required. Math, Spelling, Science, Games and Read draw from their corresponding banks. Parents lets you select Kindergarten through Grade 5 and Auto, Easy, Medium or Hard. Default: Grade 2, Medium (previous Normal). Auto adapts to first-try accuracy in each app. The quiz screen explicitly displays SD card: Grade K–5 or Built-in memory; missing/unreadable/oversized questions or unavailable memory fall back to built-in questions. The card is read on a background task using the same mount as Files, with a 5-second UI wait limit and no writes to the question pack. Power off before removing the card. File browsing and OTA temporarily defer during actual SD reads.

## Graphics

Flat color fills reduce visible RGB565 gradient banding, and a conservative 10 MHz LCD SPI clock targets possible signal artifacts while keeping 16-bit colors and the established display rotation/touch calibration. Physical-panel testing is needed to verify line removal.

## Learning quizzes

Math, Science, Spelling and Games challenges share the same answer panel. The selected answer is red when incorrect and green when correct. The full-width Next button stays disabled until the correct answer is selected, and a correct question earns one coin only. Correct answers play a short rising two-note chime; incorrect answers play a short 850 Hz beep via the GPIO26 speaker amplifier (GPIO4 active-low enable on E32R28T; standard boards may also flash their red LED). A compatible speaker must be connected to the board's speaker connector to hear it.


## Power saving

Battery Saver is on by default. After 30 seconds of inactivity the backlight dims (20% maximum), after 45 seconds the device locks, and after 60 seconds the backlight switches off and LVGL rendering pauses. In the PIN-protected Parents app, toggle automatic dimming/screen sleep or choose 30, 60, 120 or 300 seconds; dimming starts halfway through that timeout. Choices persist across restarts. Tap and release to wake at the selected brightness; the first tap only wakes the display. Parents → Sleep now works even with automatic sleep off. Wi-Fi remains in LIGHT power-save mode and OTA checks run even during display sleep. Automatic lock and OTA remain active regardless of the Battery Saver setting. MCU light/deep sleep is not enabled: reliable touchscreen wake-up needs hardware testing first. Actual battery savings depend on the board and battery.

## Local build

Python 3.12+ with ESPHome 2026.12.2: `python build-factory.py`. Use `--variant st7789|ili9341|ili9342|ili9341-battery|probe` to build one controller. See [installer-guide.md](installer-guide.md) for more.

The lock screen is decorative, not an authentication or parental-control mechanism. Physical OTA testing is required after the initial migration.

## SD card file manager (v1.2.0)

Settings → Files opens the microSD root. Use a FAT32 card. Browse folders and select an item to open, rename, move or delete it. Delete requires confirmation and folders must be empty. Move opens a folder picker; choose the destination and tap Move here. Existing names are not overwritten.

To upload, open the desired folder and tap Upload. On the same trusted Wi-Fi network, open the HTTP address displayed on the CYD and enter its temporary eight-digit code. Select files (maximum 16 MB each). Close the session on the CYD when done; it expires after five minutes. Uploads are local, unencrypted HTTP; never expose port 8080 to the internet. Firmware checks/install and screen sleep resume after the session closes.

Without a readable card, all built-in apps continue to work. Files shows an error and Retry SD; insert a readable card and retry. No card is automatically formatted and user files are not stored in OTA flash partitions. Do not remove the card during a write.

## Pixel and Shop

Pet has large Pixel and Shop icons. Pixel can be fed snacks, played with using toys, or rested for free. Start with 2 snacks and 1 toy. Math, Spelling, Science and Games offer starter challenges; correct answers earn one coin once per round. Spend coins on snacks (5), toys (8), or a permanent golden hat (15). Coins, inventory, hat and pet stats are saved in ESPHome preferences, independent of microSD. No real money or online payments. No offline neglect penalties. Jokes is still a placeholder.

The SD card backend uses native ESP-IDF SPI/FAT storage rather than the unavailable ESPHome storage platform. Mount from Settings → Files (or Retry SD); avoid removing the card when writing.

### Graphics refresh (v1.2.1)

Native RGB565 rendering stays compatible with all three displays. Gradient launcher artwork, shaded icons, a detailed Pixel habitat and live pet-status bars use LVGL primitives rather than large image buffers.
