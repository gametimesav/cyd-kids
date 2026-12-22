# CYD Kids — Parent Setup Guide

A quick guide for getting your child's CYD Kids device ready to play and learn. The on-screen Wi-Fi picker requires firmware **1.2.24 or newer**.

## 1. Get started

1. Connect the device to USB power using a compatible cable.
2. If touch calibration appears, tap the center of each target as instructed. Use a fingertip or a suitable resistive touchscreen stylus; do not press hard.
3. Tap and release the screen to wake it if the display is dark. Tap the lock screen to open the home screen.
4. Tap **Parents** in the bottom-left corner of the home screen and enter the four-digit parent PIN supplied with your device. After three incorrect attempts, wait 30 seconds before trying again.

Keep the PIN with the adult responsible for the device. It is a basic child-access deterrent, not an account or strong security lock.

> If your device is already running CYD Kids, you do not need to flash it again just to connect to Wi-Fi.

## 2. Connect to your home Wi-Fi

**Parents → Settings → Wi-Fi**

1. Tap **Settings** in the Parents menu, then **Wi-Fi**.
2. Tap **Scan**. Give the device a few seconds to find nearby networks.
3. Tap your home network's name. Use **More** or **Previous** if needed. The list shows signal strength and whether a network is locked or open.
4. For a secured network, type the Wi-Fi password on the on-screen keyboard. Password characters are masked; use the keyboard's case and symbol keys as needed. Passwords are case-sensitive.
5. Tap **Connect** and wait for confirmation. **Connected: [network name]** and **Connected and saved** indicate success. The page may also show the device's local IP address.
6. Tap **Back** to return to Settings.

CYD Kids uses **2.4 GHz Wi-Fi**. A standard personal home Wi-Fi network is recommended. A 5 GHz-only network, hidden network, enterprise login or hotel/public sign-in portal may not work with the picker. An open network can be selected without a password, but a trusted, password-protected network is preferable.

The device saves a new network only after a successful connection and reconnects to it automatically when available. If the new connection fails or is cancelled, it restores the previously saved network if one exists. You can change networks by repeating these steps. Keep the device awake on the Wi-Fi page until the attempt finishes.

### If a Wi-Fi reminder appears

The device checks its Wi-Fi connection about one minute after startup and every three hours thereafter. If disconnected, it shows **Wi-Fi not connected** on the awake home screen. Tap **Parents** to enter the parent menu and reconnect, or **Later** to dismiss the reminder until the next check. A successful reconnection clears the reminder.

Learning, games and Pixel Pet can still be used offline. Internet access is needed for automatic software updates and syncing the clock; wireless SD uploads require a local network connection.

## 3. Set learning preferences

Open **Parents** and adjust these settings for your child:

| Setting | What to choose |
| --- | --- |
| Grade | Kindergarten (K) through Grade 5. Default: K. |
| Difficulty | Auto, Easy, Medium or Hard. Default: Auto. Auto adapts to first-try accuracy. |
| Learning report | Review answer accuracy and suggestions. |
| Brightness | Adjust the display to a comfortable level. |
| Sleep / Saver | Choose automatic display dimming and sleep, and optionally set bedtime and wake times. |
| Device monitor | Review device status and SD diagnostics. |

The optional sleep schedule is not a strict time-limit lockout. **Reset learning** clears scores, coins and pet purchases after confirmation; it does not reset Wi-Fi or other settings.

For touchscreen sensitivity, open **Parents → Settings → Touch**. The default Medium threshold is 200. Higher thresholds can help with false taps; lower thresholds may help if touches are too difficult to register.

## 4. Use learning apps and Pixel Pet

- **Math, Read, Spelling and Science:** practice grade-appropriate questions.
- **Games:** play interactive games or quizzes and earn virtual coins.
- **Pet:** care for Pixel and spend earned coins in its Shop. No real-money purchases.

Correct answers unlock **Next**. Incorrect answers prompt another try. With a compatible speaker connected, the device plays feedback sounds.

An optional FAT32 microSD card with the official question pack adds learning content. If the card or question bank is unavailable, the device falls back to built-in questions. Questions display their source. The card is not needed for the built-in pet artwork or basic offline play.

## 5. Automatic software updates

Leave the device connected to trusted Wi-Fi and USB power when possible. It checks for updates after a cold power-on once Wi-Fi and network time are available, and then about every six hours after the previous attempt. Updates run when the device is idle, including when the display is sleeping.

During an update, the screen may temporarily go blank and the device may restart. **Do not disconnect power or press Reset.** You can check the running firmware version at the top of **Parents → Settings** and view update status under **Parents → Wi-Fi / Device**.

## 6. Troubleshooting

| Problem | What to do |
| --- | --- |
| Network is missing | Move closer to your router, confirm that 2.4 GHz is enabled, then scan again. |
| Connection failed | Check the network name and password, then try again. |
| Scan timed out | Wait a moment, tap Scan again and keep the screen awake. |
| Screen went dark | Tap and release to wake it. Go back to Parents and enter the PIN again if needed. |
| Low memory message | Go back, close the Wi-Fi page, and retry. If necessary, use the parent menu's Wi-Fi / Device → Hold to restart. |
| Wi-Fi picker does not appear | Check that firmware 1.2.24 or newer is installed. Earlier versions can be configured through USB Improv in the web installer. |
| Clock is incorrect or updates do not arrive | Confirm Wi-Fi and internet access; give the device time to synchronize and reach its next idle update check. |
| No SD card | Keep playing offline with built-in learning content, or ask an adult to install the official question pack. |

## For a new or unflashed board

Use the [CYD Kids web installer](https://gametimesav.github.io/cyd-kids/) on a computer with desktop Chrome or Edge and a USB data cable. Select only the correct board/display profile. Factory installation may erase existing settings. After flashing, follow the on-screen instructions and set up Wi-Fi using this guide or the installer’s USB Improv dialog.

For technical details, SD-card setup, or recovery help, see the [project README](README.md) and [installer guide](installer-guide.md).

---

[Back to CYD Kids](README.md)
