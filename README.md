# CYD Kids

[Project website](https://gametimesav.github.io/cyd-kids/) · [Web installer](https://gametimesav.github.io/cyd-kids/installer.html) · [Parent Setup Guide](PARENT-SETUP.md)

**Printable parent box insert:** [US Letter print sheet with cut lines (4 cards)](parent-setup-insert-print-sheet.pdf) · [4 × 4 inch PDF](parent-setup-insert.pdf) · [300 dpi PNG](parent-setup-insert.png). Print at actual size (100%) and cut along the dashed lines.

**Setting up a child’s device?** Scan this QR code with a phone camera to open the parent guide, including Wi-Fi setup.

[<img src="parent-setup-qr.png" alt="QR code linking to the Parent Setup Guide" width="180">](PARENT-SETUP.md)

Standalone ESP32 CYD touchscreen firmware (2.8-inch and 4-inch resistive-touch profiles). No Home Assistant, MQTT, native OTA listener, browser, messaging or cellular service.

## 4-inch CYD (E32R40T) — v1.4.4

The [4-inch development branch](https://github.com/gametimesav/cyd-kids/tree/cyd-4-inch) targets the LCDWIKI E32R40T resistive-touch board, ST7796 320 × 480. Select **ST7796 — 4-inch CYD / E32R40T** manually in the web installer; do not use the 2.8-inch detector on this board. The 4-inch firmware has an independent release version and its own factory and [OTA manifest](https://gametimesav.github.io/cyd-kids/st7796-4inch.ota.json). Automatic OTA cannot substitute a 2.8-inch image. The main build publishes the profile only after all variants succeed. Hardware testing is required before production use.

- LCD: GPIO14/13/12 SPI, CS15, DC2, BGR, 40 MHz. XPT2046 shares the LCD bus, CS33, and uses 5 ms polling rather than IRQ-only sampling.
- Physical Home button: GPIO32 to GND on the I2C header (v1.2.34+). Backlight GPIO27 (never wire Home here); audio GPIO26 with active-low GPIO4 amplifier enable; battery ADC GPIO34, 2:1 divider.
- SD: separate SPI3, clock 18, MISO 19, MOSI 23, CS5; external CS21 stays inactive. Same SD pack.
- Native portrait rotated 180°, five-point calibration, scaled icons, questions, games, pet artwork, and 480 × 320 password keyboard. Partial LVGL framebuffer preserves RAM; actual touch, RAM, sound, color and SD operation require on-device testing.
- The existing 4-inch check-in board identifier and six-hour OTA schedule are unchanged.

Build only this profile: `python build-factory.py --variant st7796-4inch`. Hardware mapping: [LCDWIKI E32R40T/E32N40T documentation](https://www.lcdwiki.com/res/E32R40T/E32R40T_E32N40T_Specification_V1.0.pdf).

## Current firmware versions: all 2.8-inch v1.2.37; 4-inch v1.4.4

The three 2.8-inch ILI934x profiles (ILI9341, ILI9341-battery and ILI9342) now use a 20 MHz LCD bus, lighter default touch pressure (150), 5 ms touchscreen and LVGL pointer polling, 5 ms awake loop (including after wake), 25 ms game command processing, and 20 ms calibration sampling. Saved manual pressure overrides, calibration, 3% LVGL buffer, board pinout, battery detection, Wi-Fi, OTA and device monitor are unchanged. ST7789 retains the 10 MHz LCD, Medium default (200), 10 ms touch polling and 8 ms awake loop; the 4-inch ST7796 retains the v1.4.1 hardware behavior and its existing 40 MHz/5 ms settings. Parents → Settings → Touch provides a reset to the board default, four pressure options (100, 150, 200, 250) and a touch-zone test. Increase pressure if phantom taps occur. All variants retain the 16 ms sleeping loop.

The ILI934x arcade retains the original games and adds Number Trail, Sum Sprint, Patterns, and a solo 30-second Number Race. Six 70 × 70-pixel square tiles maintain large touch targets. Existing reward rules for Memory, Color Hunt and Star Catch are retained. The ILI and 4-inch builds avoid redundant game and status redraws. No SD card, Bluetooth or player profiles are required. Hardware testing of LCD signal quality and touchscreen responsiveness remains required.

Colorful eight-icon launcher for Pet, Games, Science, Math, Read, Spelling, Parents and Jokes. Settings is accessed from the PIN-protected Parents page. Matching 3-by-3 app menus leave unused slots empty; existing settings functions use icons, 180° portrait display and five-point touch calibration. Compatible controller variants: ILI9341, ST7789V and ILI9342. The E32R28T ILI9341 battery profile uses onboard GPIO34 sensing.

### 4-inch v1.4.1 — Wi-Fi memory recovery

- Removed Bluetooth entirely from the 4-inch build and returned to one player, removing the player selector and profile storage logic. This releases controller-reserved RAM and reduces LVGL allocations so Wi-Fi has room to operate. The single-player firmware retains the ordinary saved state of the last active player; no preference erase is performed.
- Games retains Number Trail, Sum Sprint, Patterns, and a solo 30-second Number Race, along with the original games and square Star Catch targets. No SD card or Internet is needed for these games.
- The faster touchscreen and display settings, OTA and device check-ins are retained. If v1.4.0 cannot connect to Wi-Fi, use the web installer over USB, manually select the 4-inch ST7796 profile, skip the probe and avoid erasing saved data if offered. Physical Wi-Fi testing is required.

## Private device check-ins (v1.2.32)

Parents → Device monitor shows local diagnostics, a neutral registration code, status, and last report. New installations automatically request enrollment after connecting to Wi-Fi and becoming idle. Regular reports require administrator approval; existing paused/revoked choices are preserved. Approve the matching code at [CYD Kids device monitor](https://cyd-monitor.gametimesav.workers.dev/). Assign a neutral device name in the dashboard and click Save (clear it to restore the code). Check now requests a report; Pause stops reports. While paused, hold Reset to clear the local registration (revoke the old code on the dashboard separately). Parent controls stay behind the existing PIN.

Only the random installation credential, firmware version and board type are sent over verified HTTPS. The Worker stores the credential hash, timestamps and any neutral device label manually assigned by the administrator; the device does not transmit child names, learning statistics, locations or Wi-Fi information. Reports are due once every 24 hours after a success, retry after 4 hours on failure or pending approval, and can be requested manually. All reports require connected Wi-Fi; time offline does not consume a retry. Reports run in the existing low-memory maintenance boot when idle, including screen sleep; they can cause a brief restart. OTA keeps its separate six-hour schedule and takes priority. Redeploy the Cloudflare Worker for device naming and the 25-hour overdue threshold ([setup](cloudflare-monitor-setup.md)).

## Optional physical Home button (ILI934x and 4-inch E32R40T)

For ILI9341, ILI9341-battery and ILI9342 firmware profiles, use a normally-open momentary pushbutton between **GPIO27 and GND**. The firmware uses the ESP32's internal pull-up. From v1.2.28, interrupt-based pulse capture retains a short press even when the UI loop is busy. A 12 ms pulse filter and 150 ms duplicate suppression reject contact bounce. On the standard CYD, GPIO27 is on the CN1 extension connector. On the E32R28T battery board, GPIO27 is labeled SPI_CS on the SPI connector; get ground from the extended IO connector. Verify the markings and board schematic before wiring. Disconnect USB and battery during assembly, and never connect the button to 5 V or BAT+.

For the 4-inch E32R40T / ST7796 profile from v1.2.34, use a normally-open momentary button between **GPIO32 (SDA) and GND** on the I2C header. Do not connect 3V3, 5V, BAT+, or GPIO27 to the switch; GPIO27 drives the backlight on this board. Disconnect power before wiring, and leave the GPIO32 I2C signal unused by any other peripheral. The same internal pull-up, fast pulse capture and debounce apply.

A short press wakes the screen and returns to the launcher, including from a parent settings page; access to Parents still requires the PIN. A held button does not repeat. Presses during firmware updates, touch calibration, or an active SD upload are ignored. If a touchscreen tap is finishing, Home waits briefly (up to 500 ms) for release rather than dropping a quick press. If touch remains active, Home is ignored. The ST7789 profile does not configure this button. GPIO27 must not be shared with another external SPI peripheral using it as chip select. Physical testing on each board revision is required.

## Jokes (v1.2.27)

Open **Jokes** on the launcher, read the setup, tap **Reveal punchline**, then **Next joke**. The device reads the root-level `JOKES.TXT` on the SD card one record at a time; it displays the source and position in the rotation. There are 50 child-friendly jokes in the official pack, and five built-in jokes if the SD file cannot be read. No Wi-Fi connection is required to play.

Download [JOKES.TXT](SD-Card/JOKES.TXT) and copy it to the SD card root, or use the web installer with **Update jokes only** checked. The full [SD card pack v3](SD-Card/CYD-Kids-SD-Card-v3.zip) includes the same existing learning banks plus jokes. Custom jokes may use one ASCII question, a tab, and one punchline per line (question up to 95 characters, punchline up to 49; file up to 32 KiB).

## Connect to Wi-Fi on the device

Firmware **1.2.24** adds a PIN-protected Wi-Fi network picker; no computer or Home Assistant is needed for normal Wi-Fi setup once the device is running the firmware.

1. Open **Parents**, enter the parent PIN, then tap **Settings → Wi-Fi**.
2. Scanning starts automatically; wait for nearby 2.4 GHz networks to appear. Tap **Scan again** to refresh. The list shows signal strength and whether each network is locked or open; use More or Previous to page through results.
3. Select a network. For secured networks, hold the device sideways: from v1.2.26, the password keyboard fills the 320 × 240 landscape screen. Use the case and symbol keys, and optionally tap **Show** to check the password (tap **Hide** to mask it again). Tap **Connect** or **Cancel** to return to portrait. Open networks need no password.
4. Keep the screen awake until **Connected and saved** appears. The page displays connection status and may show the local IP address.

The device saves a new network only after connecting; failed or cancelled attempts restore the previously saved credentials. Repeat these steps to switch networks. If a scan times out, tap Scan again. The picker supports nearby visible 2.4 GHz personal Wi-Fi networks; 5 GHz-only networks, enterprise authentication and browser-based sign-in portals are not supported by this setup flow.

The three-hour offline reminder remains dismissible; its Parents button opens the existing PIN screen. Local learning and games work offline, and USB Improv setup remains available as a fallback. See the [Parent Setup Guide](PARENT-SETUP.md) for plain-language instructions, recommended settings and troubleshooting.

## Maintenance-only OTA

All GitHub checks and downloads take place in a short recovery boot without the graphics interface. Normal operation never opens an HTTPS connection for firmware updates. A real power-on schedules one check once Wi-Fi/time are ready and the device is idle; each subsequent check is six hours after the previous attempt, including failed network checks. A software restart from maintenance does not trigger an extra check. Waking or dimming the screen does not reset or trigger the schedule. A five-minute failed-job guard still prevents rapid reattempts after physical power cycling. USB connection while the device remains powered by its battery is not detectable on the currently verified hardware; cold power-on is the supported trigger. There is no manual update button. The display may be blank during maintenance: keep USB power connected. Parents → Wi-Fi / Device shows read-only status and retains Hold to restart.

## Install or migrate

1. Open the web installer using desktop Chrome or Edge. Select your verified display controller (or run detection on blank boards).
2. Install the matching firmware via USB **once** to bootstrap OTA. Factory flashing can erase settings; provision Wi-Fi again on the device via Parents → Settings → Wi-Fi (v1.2.24+) or through the installation dialog using Improv Serial if needed.
3. Follow the calibration targets if prompted. No ESPHome dashboard or Home Assistant is required.
4. Automatic maintenance checks run after power-on once Wi-Fi and network time are ready, then every six hours when idle. Newer matching firmware installs automatically. Parents → Wi-Fi / Device shows status. The Settings header displays the running firmware version. USB manifests and binaries have versioned filenames to prevent older cached downloads. Keep power connected until it restarts.

The device validates HTTPS certificates, uses controller-specific manifests, and checks each OTA application image's MD5. No Wi-Fi credentials or OTA passwords are committed or embedded. Wi-Fi is for time, updates and temporary local uploads; the calculator works offline.

## Publish an update

Change `firmware_version` in `cyd-kids.yaml` for the 2.8-inch profiles, or `VERSION` in `cyd_4inch.py` for the 4-inch profile (MAJOR.MINOR.PATCH), and update CHANGELOG.md. The Factory installer build workflow builds USB and OTA binaries for all supported hardware profiles. After success, the deployment workflow validates matching versions and hashes and publishes to GitHub Pages. Only bump the version when releasing firmware. Each device checks the endpoint for its specific controller. A failed build is not published.

- [ST7789 OTA manifest](https://gametimesav.github.io/cyd-kids/st7789.ota.json)
- [E32R28T built-in battery OTA manifest](https://gametimesav.github.io/cyd-kids/ili9341-battery.ota.json)
- [ILI9341 OTA manifest](https://gametimesav.github.io/cyd-kids/ili9341.ota.json)
- [ILI9342 OTA manifest](https://gametimesav.github.io/cyd-kids/ili9342.ota.json)
- [ST7796 4-inch OTA manifest](https://gametimesav.github.io/cyd-kids/st7796-4inch.ota.json)

For USB recovery, use the web installer. Automatic OTA is enabled in v1.1.3 and newer. OTA temporarily wakes the display and inhibits sleep until installation finishes or fails. Failed network checks wait for the next six-hour check.

## Optional battery charge indicator

Home shows time and estimated battery percentage. The E32R28T built-in battery installer profile automatically uses GPIO34 (onboard 100k/100k divider). Other firmware preserves a previously configured battery source (including GPIO35 external divider); unconfigured standard boards leave the gauge gray. There is no battery selection in Settings. For an existing device using the standard profile without a saved battery source, the verified built-in battery profile must be installed via USB to enable GPIO34. Never connect raw LiPo voltage to an ADC. A powered charger may present voltage when no cell is connected: the gauge estimates voltage, not confirmed physical presence or charging state. Green is above 25%, yellow 10–25%, red 0–9%. Samples are averaged and read every 10 seconds, excluding OTA and file sessions.
 
Display sleep never changes the update schedule. A due check proceeds when the device is idle, including during screen sleep, and no sleep interrupts installation.

## Parents

The PIN-protected menu includes a first-try accuracy learning report, reset with confirmation (scores, coins and pet progress/items only), saved brightness, a sleep/saver submenu, Wi-Fi and read-only update status and a local device monitor. The optional bedtime/wake schedule starts disabled and does not enforce a screen-time lockout. New learning statistics start at zero; monitoring uses a separate installation credential.

The bottom-left launcher icon opens a masked four-digit PIN keypad. Three unsuccessful attempts pause entry for 30 seconds. The parent-only page contains the existing automatic sleep controls. Leaving the page or locking/sleeping the device requires entering the PIN again. This fixed firmware PIN is a basic child-access deterrent, not a security boundary; its verifier is public and can be recovered by inspecting the firmware.

## Pixel Pet SD question packs

v1.2.12 lowers the SD worker's heap gate from 32 KiB to 20,000 bytes (8 KiB contiguous), leaving the worker's 6 KiB stack unchanged; card SPI runs at 4 MHz. Question labels report the fallback reason (low RAM, no card, no bank, bad bank, read error, busy, timeout, too long), and serial logs report the exact selected file and record. Parents → Device monitor reports the last SD status. Card files are not reformatted or modified.

Use the same FAT32 microSD card containing the original Pixel Pet `PIXEL/Pmmgd.BIN` question banks (256-byte fixed records). No reformatting or copying is required. Math, Spelling, Science, Games and Read draw from their corresponding banks. Parents lets you select Kindergarten through Grade 5 and Auto, Easy, Medium or Hard. Default: Grade K, Auto. On first v1.2.14 boot, saved Grade 2 and Medium migrate to the new defaults; other valid grade and difficulty settings are preserved. Auto adapts to first-try accuracy in each app. The quiz screen explicitly displays SD card: Grade K–5 or Built-in memory; missing/unreadable/oversized questions or unavailable memory fall back to built-in questions. The card is read on a background task using the same mount as Files, with a 5-second UI wait limit and no writes to the question pack. Power off before removing the card. File browsing and OTA temporarily defer during actual SD reads.

## Graphics

Flat color fills reduce visible RGB565 gradient banding, and a conservative LCD SPI clock (10 MHz on 2.8-inch, 20 MHz on 4-inch) targets possible signal artifacts while keeping 16-bit colors and the established display rotation/touch calibration. Physical-panel testing is needed to verify line removal.

## Games arcade

v1.2.16 allocates the game menu and board on demand in one reusable screen and deletes all dynamic widgets when leaving it, before starting a quiz, or when sleep/lock takes over. The SD reader retains its existing 20,000-byte/8 KiB safety gate. Serial logs show reclaimed memory; actual free heap depends on the board.

Four large game choices: Memory Match (three pairs, 3 coins), Color Hunt (five correct color matches, 2 coins), Star Catch (six stars in 25 seconds, 2 coins; three to five stars earn 1 coin), and Quiz (existing grade-aware SD questions, 1 coin per answer). Games use a shared six-tile board, work offline, and provide friendly feedback without deducting coins. Finished rounds pay once; Restart begins a new round, and leaving the game abandons the unfinished round. No additional SD assets are required. The timed game stops when the screen locks or sleeps.

## Learning quizzes

Math, Science, Spelling and Games challenges share the same answer panel. The selected answer is red when incorrect and green when correct. The full-width Next button stays disabled until the correct answer is selected, and a correct question earns one coin only. Correct answers play a short rising two-note chime; incorrect answers play a short 850 Hz beep via the GPIO26 speaker amplifier (GPIO4 active-low enable on E32R28T; standard boards may also flash their red LED). A compatible speaker must be connected to the board's speaker connector to hear it.


## Power saving

Battery Saver is on by default. After 30 seconds of inactivity the backlight dims (20% maximum), after 45 seconds the device locks, and after 60 seconds the backlight switches off and LVGL rendering pauses. In the PIN-protected Parents app, toggle automatic dimming/screen sleep or choose 30, 60, 120 or 300 seconds; dimming starts halfway through that timeout. Choices persist across restarts. Tap and release to wake at the selected brightness; the first tap only wakes the display. Parents → Sleep now works even with automatic sleep off. Wi-Fi remains in LIGHT power-save mode and OTA checks run even during display sleep. Automatic lock and OTA remain active regardless of the Battery Saver setting. MCU light/deep sleep is not enabled: reliable touchscreen wake-up needs hardware testing first. Actual battery savings depend on the board and battery.

## Local build

Python 3.12+ with ESPHome 2026.12.2: `python build-factory.py`. Use `--variant st7789|ili9341|ili9342|ili9341-battery|st7796-4inch|probe` to build one controller. See [installer-guide.md](installer-guide.md) for more.

The lock screen is decorative, not an authentication or parental-control mechanism. Physical OTA testing is required after the initial migration.

## SD card file manager (v1.2.0)

Parents → Settings → Files opens the microSD root. Use a FAT32 card. Browse folders and select an item to open, rename, move or delete it. Delete requires confirmation and folders must be empty. Move opens a folder picker; choose the destination and tap Move here. Existing names are not overwritten.

To create a folder, open the parent folder, tap New folder, enter a name and tap Create folder. The new folder opens automatically. Existing files and folders are never overwritten. Retry SD appears when the card is unavailable.

To upload, open the desired folder and tap Upload. On the same trusted Wi-Fi network, open the HTTP address displayed on the CYD and enter its temporary eight-digit code. Select files (maximum 16 MB each). Close the session on the CYD when done; it expires after five minutes. Uploads are local, unencrypted HTTP; never expose port 8080 to the internet. Firmware checks/install and screen sleep resume after the session closes.

Without a readable card, all built-in apps continue to work. Files shows an error and Retry SD; insert a readable card and retry. No card is automatically formatted and user files are not stored in OTA flash partitions. Do not remove the card during a write.

## Pixel and Shop

Pet has large Pixel and Shop icons. Baby Pixel grows into Kid (1 day), Teen (3 days) and Adult (7 days), with visible size changes, age and care level, animated eyes and a growing garden. Time progresses while other apps are open; offline powered time counts and network time can catch up up to 30 days after an outage. Food and fun decay slowly with time. If either stays critically low for 48 consecutive hours, Pixel can pass away. A one-time soft alert plays and the memorial scene appears on the Pixel care page. Tap **Your Pet Is Dead** to acknowledge, then **Start a New Pet?** to adopt a new baby, keeping coins and purchases. The first tap does not reset the pet, and acknowledgement remains saved across restarts. Feed, play, rest and tap Pixel to pet it; successful care earns experience. Spend learning/game coins on snacks, toys, a golden hat, bow, antenna and Garden, Space or Golden room themes. Tap an equipped item again to remove it or return to the original room. Coins, inventory, age, care and purchases are saved in device preferences, independent of the SD card. No real money or online payments.
 
Transfer [PET.TXT](SD-Card/PET.TXT) to the SD card root; the web installer includes it during full setup or via **Update pet messages only**. Tap Pixel for one child-friendly message/fact read by the shared background SD reader; built-in reactions work if the card is absent or unavailable. Keep the original flash-resident rounded artwork; no SD pet bitmap is loaded.

The SD card backend uses native ESP-IDF SPI/FAT storage rather than the unavailable ESPHome storage platform. Mount from Parents → Settings → Files (or Retry SD); avoid removing the card when writing.

### Graphics refresh (v1.2.1)

Native RGB565 rendering stays compatible with all three displays. Gradient launcher artwork, shaded icons, a detailed Pixel habitat and live pet-status bars use LVGL primitives rather than large image buffers.

### v1.2.17 compact artwork

Unused Clock and Calculator pages have been removed, and decorative artwork is drawn from compact flash-resident shape tables instead of persistent widgets. Pixel always uses the built-in pet from firmware 1.2.21 onward. Existing PIXEL.PIX files are ignored and can remain on the card. The SD card remains available for learning content and the file manager. Parents → Wi-Fi / Device shows live internal free heap, minimum free heap since boot, and largest contiguous block.

### USB SD provisioning (v1.2.19)

The web installer can transfer the official SD pack over USB after firmware installation (or independently). After Improv Wi-Fi setup, close the flash dialog, unlock the device, open Parents → Settings → Files and tap USB SD. This temporarily hands UART0 from Improv to the bounded SD protocol. The installer waits for that consent, then copies the current official pack from GitHub. Replace existing official files is selected by default; uncheck it to skip existing files. Other paths are not touched. Each transferred file is CRC-checked and read back from SD before replacement; a temporary backup protects the previous file during the swap and is recovered on the next attempt if interrupted. Cancel or timeout restores Improv, sleep and OTA. USB serial at 115200 is intentionally conservative and a full pack can take several minutes. No Wi-Fi connection on the device is required for USB provisioning.

### Built-in Pixel artwork (v1.2.21)

No artwork upload is needed. The installer skips the legacy sprite and transfers question banks and pack metadata only; unrelated files remain untouched.

### Wi-Fi reminders (v1.2.23)

The first check runs one minute after boot, then every three hours using uptime rather than network time. If Wi-Fi is disconnected, a dismissible reminder appears on the next awake launcher visit. Later dismisses it until the next scheduled check; Parents opens the existing PIN screen. Reconnection clears the reminder. Learning, games, sleep and automatic OTA remain unchanged.



