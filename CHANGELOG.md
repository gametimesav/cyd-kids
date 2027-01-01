# Changelog

## v1.2.37 (all 2.8-inch models) / v1.4.4 (4-inch ST7796)

- When the existing 48-hour severe-neglect threshold is reached, play a short, one-time descending notification sound using the existing speaker. Do not turn the screen on or interrupt the current page.
- Show a full-width **Your Pet Is Dead** button on Pixel’s memorial page, replacing the care controls. The first tap only acknowledges the loss; a second explicit **Start a New Pet?** tap adopts a new baby. Acknowledgement uses the existing saved pet state and survives normal restarts.
- Keep coins, purchased items, room themes, learning scores and settings. Preserve all existing care timings, 2.8-inch sleep fix and the restored 4-inch v1.4.1 SD behavior. Use v1.4.4 so any devices still on v1.4.2/3 can upgrade.

## v1.2.36 (all 2.8-inch models only)

- Require a real press/release of at least 70 ms to wake an asleep display; ignore the first 250 ms after entering sleep. Keep normal touchscreen sensitivity and short-tap behavior while awake.
- Preserve display sleep through automatic maintenance restarts using a one-shot preference. Checks and OTA still run on their existing schedules, but an already sleeping display is not deliberately lit for them; normal power-on still lights the screen. Preserve parent scheduled wake and physical Home input.
- Log sleep and confirmed wake causes. Keep the 4-inch ST7796 firmware at v1.4.1 and preserve existing settings. Hardware sleep/wake verification required.

## 4-inch rollback to v1.4.1

- Withdraw v1.4.2 and v1.4.3 SD recovery changes after the test device was confirmed to have no SD card inserted. Restore the exact v1.4.1 4-inch source and tests from commit 9f8404f. All 2.8-inch releases and website content remain unchanged.
- The current OTA updater only installs newer versions, so devices already running a newer version must use the USB installer to downgrade to v1.4.1. SD card content is not part of the firmware image.

## v1.4.3 (4-inch ST7796 only)

- Move Files open, manual SD retry and post-upload directory listing off the LVGL loop. Show checking/slow status and keep Back available while SD work runs. Serialize requests with the existing question reader and keep all LVGL operations on the UI task.
- After an SD mount failure, use built-in content for the remainder of the session until a parent manually checks the card in Files. Do not automatically repeat failed card initialization; retain the conservative transfer setting for a manual retry. No SD formatting or data changes.
- Retain existing 2.8-inch profiles. This protects against blocking mount/listing calls; other file operations and physical SD faults still require device testing.

## v1.4.2 (4-inch ST7796 only)

- Recover the dedicated SD SPI3 host after card-initialization communication errors. The background reader tries at most once more at a conservative 1 MHz maximum transfer clock; Files Retry performs one attempt per tap. Report timeout rather than no card and retain the existing retry cooldown.
- Log SD pin mapping, maximum transfer clock and mount errors. No formatting, deletion or modification of SD content during recovery. Preserve the existing verified USB upload, built-in fallback, LCD/touch SPI2, Wi-Fi and all 2.8-inch firmware versions. Hardware verification is required.

## v1.2.35 (2.8-inch ILI9341, ILI9341-battery and ILI9342 only)

- Increase LCD SPI to 20 MHz; default touch pressure to 150, polling/pointer/awake loop to 5 ms, arcade processing to 25 ms and calibration sampling to 20 ms. Preserve saved pressure settings, calibration, board wiring, and 3% buffer. Keep quiz hit areas separate, retain initial pressed target on launcher and game controls.
- Reduce repeated game, clock, battery and pet label redraws. Move offline game rules into a six-tile C++ module; add Number Trail, Sum Sprint, Patterns and solo Number Race, keep six square Star Catch targets and existing game reward rules.
- No Bluetooth or profiles; preserve battery behavior, Wi-Fi, OTA and device check-ins. ST7789 remains v1.2.34 and ST7796 4-inch remains v1.4.1. Physical display and touch testing required.

## v1.4.1 (4-inch ST7796 only)

- Remove the Bluetooth controller and multi-player profile UI/storage to restore available RAM for Wi-Fi; return to standard single-player saved state.
- Replace Nearby Race with offline Number Race (30-second solo challenge). Preserve the remaining games, touchscreen and display performance improvements, OTA and check-ins.
- If v1.4.0 cannot reach Wi-Fi, USB installation may be required. 2.8-inch versions remain v1.2.34.

## v1.4.0 (4-inch ST7796 only)

- Increase LCD bus to 40 MHz, 5 ms touch polling and awake loop, lighter 150 default with existing manual pressure settings and calibration retained; reduce redundant redraws.
- Add original Number Trail, Sum Sprint and Patterns game rules in modular C++ headers, keeping the square Star Catch controls and existing games.
- Add three local player slots, migrate existing progress to Player 1, and isolate pet, inventory, coin and learning data.
- Add experimental Nearby Race Bluetooth LE local multiplayer with opt-in rooms, memory guard and radio shutdown on exit; no names or learning history broadcast.
- Keep OTA/check-ins, no-SD operation and 2.8-inch firmware unchanged. Host tests exercise games, profile isolation and packet validation; physical hardware tests remain required.

## v1.3.2 (4-inch ST7796 only)

- Publish the independent 4-inch OTA/factory version through the normal main-branch pipeline; 2.8-inch profiles remain v1.2.34.
- Use 6 ms polling instead of XPT2046 IRQ-only sampling to capture presses and releases more consistently; match the LVGL pointer timer, retain saved pressure and calibration, and keep the validated 20 MHz LCD rate.
- Star Catch uses eight 72 × 72 pixel square targets in a centered 3-3-2 grid. Memory and Color Hunt keep their existing layouts; game rules, timers and rewards are unchanged.
- Process arcade commands every 25 ms (previously 100 ms) to reduce delay and the chance of dropping a quick follow-up tap. No SD card required; 2.8-inch builds remain unchanged. Hardware testing is required.

## v1.3.1 (4-inch ST7796 only)

- Increase the ST7796 display SPI rate from 10 MHz to 20 MHz to shorten display flushes and shared-bus contention with touch; verify colors, graphics and touch on hardware.
- Preserve the 6 ms awake application loop after waking from screen sleep, rather than reverting to the shared 8 ms default.
- Keep 8 ms touch polling, existing touch sensitivity/calibration, bounded display buffer, no-SD fallback and 2.8-inch firmware unchanged.

## v1.3.0 (4-inch ST7796 only)

- Native 320 × 480 launcher, settings, learning cards and wide answer rows with a larger Next button.
- Pixel room details, growth animation and simplified pet menu cards; vector artwork remains built in.
- Eight-tile arcade, four memory pairs, seven color rounds and progressively faster 30-second Star Catch.
- 8 ms touch polling, press retention, GPIO32 Home and preserved touch calibration.
- Reduce decorative LVGL objects; maintain bounded display buffer and SD worker, no full-screen bitmap.
- 2.8-inch firmware version and behavior unchanged; physical hardware testing remains required.

## v1.2.34

- Enable the physical Home button on the 4-inch ST7796 E32R40T using GPIO32 (SDA) to GND. Reuse the existing interrupt-based short-pulse capture, debounce, wake and safe launcher navigation. GPIO27 remains the backlight on the 4-inch board and the Home input on supported 2.8-inch ILI934x profiles. ST7789 remains unchanged.

## 4-inch port (1.2.33 baseline)

- Add a separate ST7796 E32R40T factory/OTA build profile, explicit manual installer selection, shared SD provisioning and a native 320 × 480 UI with scaled touch targets, calibration, artwork and landscape Wi-Fi keyboard. Existing 2.8-inch configurations retain their version and behavior.
- GPIO27 is the 4-inch backlight, not the optional Home button. The board-specific build uses LCD/touch shared SPI and built-in battery sensing.
- Initial hardware verification remains required.

## v1.2.33

- Widen quiz answer rows and arcade tiles, including the lowest answer and leftmost tile. Keep the initial target through resistive touch drift and preserve the 200 default pressure, calibration and answer validation. Next and Restart are unchanged.
- Replace the basic tap counter with an upper/lower answer-position touch-zone test in Parents → Settings → Touch, showing mapped coordinates, pressure and accepted click count/side. Physical verification is required to distinguish calibration or digitizer problems from a missed UI hit.

## v1.2.32

- New monitoring installations request enrollment by default once Wi-Fi is connected and the device is idle. Approval is still required before regular reports; existing pause and revocation records are preserved.
- Dashboard administrators can assign or clear a 40-character neutral device name without changing the registration code. D1 adds the label column in place; redeploy the Worker separately.
- Keep daily reporting, four-hour failed/pending retry, and the independent six-hour OTA schedule.

## v1.2.31

- Fix ESP-IDF toolchain compile failure in registration-code hashing: use a bounded fixed-length SHA-256 fingerprint with no unavailable Mbed TLS header. Device code format and server authentication remain unchanged.

- Add optional parent-enabled private Cloudflare check-in at cyd-monitor.gametimesav.workers.dev. Show neutral device code, local status and last report; enable/pause, Check now and hold-to-reset controls. Device hashes match the dashboard enrollment scheme. No child data or network identifiers transmitted.
- Report once every 24 hours after success; retry pending/failed reports after 4 hours only when Wi-Fi is connected. Use the existing low-memory maintenance restart rather than concurrent TLS with LVGL. OTA remains on its separate six-hour schedule, takes precedence, and stays independent of monitoring.
- Update Cloudflare Worker to mark a device overdue after 25 hours (redeploy Worker separately).

## v1.2.30

- Bring over Pixel Pet care reactions, blinking, food facts, accessories and room themes. Add time-based Baby/Kid/Teen/Adult growth, saved age/experience, garden growth, gradual needs decay, 48 hours of critical neglect before death, and an Adopt button that retains existing purchases and coins. Keep original built-in shape artwork and existing coin balance.
- Add 50 messages and facts in root-level PET.TXT; the shared bounded SD worker reads one at a time and falls back to built-in reactions. USB installer supports full setup or pet messages only, with verification and overwrite.

## v1.2.29

- Improve short touchscreen taps across all display profiles: 10 ms polling, faster awake loop and LVGL pointer reads on detected press/release edges; keep Medium (200) pressure, saved overrides, calibration, display SPI rate and sleep/OTA behavior. Faster 40 ms lock-screen release transition and a counted tap test. Physical panel testing is required.

## v1.2.28

- Improve the GPIO27 Home button on ILI profiles with interrupt-based pulse capture (12 ms minimum pulse, 150 ms duplicate suppression), replacing loop-dependent delayed-on filtering. Retain quick taps while rendering, wait briefly for touchscreen release, and keep boot, calibration, OTA and file-transfer guards. Log captured presses and launcher navigation for diagnosis. ST7789 has no Home input.

## v1.2.27

- Replace the Jokes placeholder with a reveal-and-next activity, SD source and joke position, 50 family-friendly jokes in the official SD pack, and five built-in fallback jokes.
- Read only the selected joke using the existing background SD reader; do not load the whole joke collection into RAM or use the network.
- Include root-level JOKES.TXT in SD pack v3 and USB provisioning with verified replacement and an optional jokes-only transfer. Preserve all existing learning banks.

## v1.2.26

- Automatically scan for nearby Wi-Fi networks when opening the PIN-protected picker, with a Scan again control.
- Use a full-screen 320 × 240 landscape keyboard for secured network passwords on all display profiles. Larger text and keys, dedicated Cancel / Connect and Show / Hide controls, and keyboard OK/Cancel support. Restore portrait and clear the unsaved password on exit, including Home and idle lock/sleep. The original network is retained on failed/cancelled attempts.

## v1.2.25

- ILI9341, ILI9341-battery and ILI9342 factory/OTA profiles gain a physical Home button on GPIO27, using an active-low input with pull-up and debounce. One press wakes the display and returns to the child launcher; parent PIN authorization is not retained. Calibration, firmware updates and active uploads are protected. ST7789 does not configure the button.

## v1.2.24

- Add a PIN-protected on-device Wi-Fi scanner, signal strength, paginated network list, masked password keyboard and connection feedback under Parents → Settings → Wi-Fi.
- Save only a successful connection; restore prior credentials on failure, cancellation or leaving the screen. Keep USB provisioning, the three-hour reminder and maintenance OTA.

## v1.2.23

- Add a Wi-Fi reminder one minute after boot and every three hours thereafter. If disconnected, show a dismissible popup on the awake launcher without interrupting games, sleep, calibration or updates.
- The Parents shortcut preserves PIN protection; reconnecting dismisses the alert automatically. Allocate reminder widgets only while displayed.

## v1.2.22

- Move Settings off the child launcher and into the PIN-protected Parents page. Settings returns to Parents; all existing controls remain available.
- Update web installer instructions for Parents → Settings → Files → USB SD.

## v1.2.21

- Always render Pixel using the built-in artwork; remove the SD sprite reader and bitmap renderer to avoid display artifacts and reclaim RAM.
- Stop transferring Pixel sprite files from the web installer. Existing files are left untouched; SD learning content and file management remain available.

## v1.2.20

- Replace the 12×12 SD sprite with an original 48×48 RGB565 mascot, rendered at 96×96 with its habitat intact.
- Allocate artwork only while viewing Pixel; release for sleep, page exit or OTA. Fall back to the built-in pet when the SD art is unavailable.
- Add an artwork-only USB refresh and a v2 SD archive; keep all question banks and the legacy archive unchanged.

## v1.2.19

- USB SD provisioning in the web installer, including after factory flash and as a standalone operation. Physical USB SD consent in Settings → Files preserves normal Improv ownership.
- Transfer official content from the GitHub SD-Card package using small bounded chunks, CRC and SD readback verification. Replace matching official files by default; optional skip-existing mode. Unrelated files are untouched.

## v1.2.18

- Add New folder in Settings → Files with the existing on-screen keyboard. Automatically enter the newly created directory, reject invalid or duplicate names, and retain Retry SD when unavailable.

## v1.2.17

- Remove unreachable Clock and Calculator pages. Render decorative shapes directly from flash, retaining functional widgets.
- Optional bounded 12×12 Pixel sprite from the SD card, sharing the existing SD worker; built-in fallback and source label.
- Live free, minimum and largest contiguous internal heap in Parents device monitor.

## v1.2.16

- Fix arcade-related low-RAM fallback by removing both permanently allocated arcade layouts. Build only the active menu or game board, then free its widgets before quiz I/O or leaving Games.
- Keep all three arcade games, SD quiz, coin rewards and sound effects. Keep the SD reader's conservative heap and stack guards unchanged.
- Log reclaimed heap and largest free block on closing arcade widgets.

## v1.2.15

- Replace single Games quiz launcher with four colorful game choices.
- Add Memory Match, Color Hunt and timed Star Catch with large tiles, feedback sounds and once-per-round Pixel coins. Retain SD-powered Quiz.
- Reuse one compact game board and fixed-size game state; no network or SD assets needed for arcade rounds.
- Preserve touch settings, grade/difficulty, saved progress and automatic OTA.

## v1.2.14

- Default touch pressure to Medium (200) across all four firmware profiles; preserve existing poll intervals and calibration.
- Default learning grade to K and difficulty to Auto, including invalid-setting fallbacks and initial labels.
- One-time OTA migration of saved light thresholds (100/150), Grade 2 and Medium difficulty to new defaults; preserve other custom choices and all progress. Settings chosen after migration persist normally.

## v1.2.13

- Remove manual update controls and Settings Update tile; keep automatic update status in Parents → Wi-Fi / Device.
- Check on cold power-on after Wi-Fi/time sync, then every six hours from the last check attempt. No checks triggered by screen wake or maintenance reboot.
- Preserve idle/SD guards, secure maintenance updater and automatic installation.

## v1.2.12

- Fix SD question reads being blocked by the 32 KiB heap gate on real CYD hardware. Lower the gate and keep the bounded worker, 4 MHz card SPI and a five-second wait limit.
- Show the reason for built-in fallback and log the exact SD bank and record.
- Play a rising two-note chime once per correct answer; retain the wrong-answer beep.

## v1.2.11

- All GitHub checks and downloads now run only in the proven low-memory maintenance boot; remove repeated normal-mode HTTPS manifest attempts.
- Persist successful check status, six-hour periodic checks, 15-minute wake-check interval, and five-minute retry cooldown.
- Single manual check/install button; no unnecessary restart when opening update settings.

## v1.2.10

- Reduce TLS/LVGL/Wi-Fi allocation pressure; log internal heap and largest free block.
- Install via one-shot low-memory maintenance boot with HTTPS certificate, variant, version and MD5 checks; recover from failed manifest fetches without blocking on display sleep.
- Add hold-to-restart to Parents → Wi-Fi / Updates.

## v1.2.9

- Check GitHub immediately after display wake rather than waiting for the periodic cooldown.
- Keep wake checks queued through Wi-Fi/time/SD delays and retry failed checks after 60 seconds.
- Auto-install validated newer firmware after a short idle period on the awake lock screen or launcher; retain idle-lock updates in other apps.
- Keep the screen awake during checks and installations, and show progress on the lock screen.

## v1.2.8

- Report OTA check progress, failures and automatic retries; serialize SD reads and update checks.
- Move Touch up one Settings row and label quiz source SD card (grade) or Built-in memory.
- Expand PIN-protected Parents with adaptive difficulty, first-try learning report, brightness, power saver and optional bedtime/wake schedule, local diagnostics, Wi-Fi/Updates and confirmed progress reset.

## v1.2.7

- Replace gradients with flat color fills; set a conservative 10 MHz display SPI rate for cleaner rendering.
- Read the existing Pixel Pet binary question pack directly from the SD card with bounded asynchronous loading and built-in fallback.
- Add Reading questions and parent grade/difficulty controls; show the source on quiz screens.
- Preserve answer feedback, coins, touch calibration, automatic sleep and OTA updates.

## v1.2.6

- Enlarge the quiz Next button to 216 × 47 pixels, with larger text and the existing correct-answer gate.
- Replace the Story placeholder with a locked Parents app in the bottom-left launcher slot. Games moves to the former Story slot.
- Add masked PIN entry, clear/erase keys, and a 30-second cooldown after three incorrect attempts.
- Remove Sleep from Settings; move its existing controls to Parents while preserving automatic sleep and OTA behavior.

## v1.2.5

- Remove the Battery settings icon and source selector. Built-in battery profile enables GPIO34 automatically; other profiles preserve previously configured sources.
- Keep automatic sleep controls under Settings → Sleep.
- Highlight selected quiz answers red or green, lock Next until correct, award a coin only once, and beep briefly on a wrong answer through the speaker connector.

## v1.2.4

- Dedicated E32R28T ILI9341 built-in battery factory and OTA profile, GPIO34 enabled by default.
- Add selectable battery sources on all builds (Off, built-in GPIO34, external GPIO35) with legacy migration and two valid readings before display.
- Installer reports GPIO34 diagnostics and guides a light-sensor test; verified BAT connector confirmation required for battery profile. Voltage alone does not prove a battery is present.

## v1.2.3

- Add Settings → Touch: persistent four-level sensitivity, board-default reset, and tap test; keep separate five-point calibration.
- Battery diagnostics: average 32 ADC samples, show GPIO35 and calculated battery voltage, refresh on opening Battery settings, and add Read now. Keep the opt-in sensor and existing warning colors.

## v1.2.2

- ILI9341 and ILI9342: lower XPT2046 pressure threshold from 250 to 150 and shorten touch polling from 20 ms to 15 ms for lighter, quicker taps.
- ST7789 touch settings and saved five-point calibration remain unchanged.

## v1.2.1

- Richer gradient launcher and settings icons, revised Pixel and Shop illustrations, detailed Pixel habitat and live care meters.
- Retain RGB565 rendering and existing 12% LVGL buffer; no changes to touch, networking, SD or OTA behavior.


## v1.2.0

- Large Pixel and Shop icons under Pet.
- Virtual pet care, persistent wallet and inventory, and a starter reward loop across Math, Spelling, Science and Games.
- Native ESP-IDF SD backend replaces unsupported storage component from the failed v1.1.9 build.



## v1.1.9

- Add optional microSD Files manager in Settings, with on-device browsing, rename, move and confirmed delete.
- Temporary code-protected local Wi-Fi uploads to the selected folder; no overwrites.
- No-card fallback keeps built-in apps and OTA operational; retry without auto-formatting.
- Defer sleep and automatic updates only during the bounded upload session.

## v1.1.8
- Left-align the launcher clock and add a color-coded battery icon with estimated percentage.
- Optional GPIO35 LiPo voltage measurement for a 100k/100k divider; opt-in persistent setting under Battery. Disabled or invalid readings stay gray.
- OTA and touch calibration unchanged.

## v1.1.7
- Pet first, Jokes replaces Store.
- Matching nine-slot app submenus; only actual functions are shown and unused slots remain empty.
- Settings now has Brightness, Wi-Fi, Update, Battery, Sleep, Calibrate and Home icons. Existing functional detail screens and OTA behavior remain intact.

## v1.1.6
- Nine app icons: Story, Science, Pet, Math, Read, Spelling, Games, Store and Settings.
- Story and Science replace Clock and Calculator shortcuts; Math replaces Learn; Read and Spelling added. New educational apps open starter pages.
- Preserve automatic OTA, sleep, calibration and existing app pages.

## v1.1.5
- Added Pet, Learn, Games and Store icons and offline starter pages.
- Removed manual Lock launcher icon; automatic lock and sleep remain enabled.
- Seven large app targets in a three-column grid; existing submenus and OTA unchanged.

## v1.1.4
- Redesigned the home launcher with four rounded original app icons, large touch targets and text labels.
- Submenus, display variants, calibration, battery saver and OTA behavior unchanged.

## v1.1.3
- Automatically install newer matching OTA releases while idle on the lock screen, with a 15-minute automatic retry delay after an attempt.
- Battery Saver: dim after 30 seconds, auto-lock after 45 seconds, screen/backlight sleep after 60 seconds by default; touch-to-wake at selected brightness. Persistent saver toggle and 30/60/120/300-second timeout.
- Settings Sleep now shortcut. Wi-Fi and OTA scheduling continue while the display is asleep; wake requests a rate-limited check.
- Pause sleep during OTA and show a dedicated keep-powered update screen. Preserve manual update controls and variant/version validation.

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

