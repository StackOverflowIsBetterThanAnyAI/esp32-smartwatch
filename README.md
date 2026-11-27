# ESP32 Smartwatch

A DIY smartwatch built on the **Waveshare ESP32-S3-Touch-LCD-1.69**, connected to an Android phone through the **Chronos** app.

## Roadmap

| #   | Step                | What you see / test afterwards                        | Status |
| --- | ------------------- | ----------------------------------------------------- | ------ |
| 1   | Display             | Test screen: frame, color bars, counter               | ✅ done |
| 2   | Touch               | A dot follows your finger, a button reacts            | ✅ done |
| 3   | Battery and buttons | Battery level in %, PWR button powers off             | 🟡 buttons ok, battery test pending |
| 4   | Time                | Watch face, time survives a restart (real-time clock) | ✅ done |
| 5   | Phone link          | Pair Chronos, time comes from the phone               | ✅ done |
| 6   | Notifications       | WhatsApp & co. on the watch                           |        |
| 7   | Weather             | Temperature and forecast                              |        |
| 8   | Music remote        | Play/pause/next/previous/volume                       |        |
| 9   | Display automation  | Raise wrist = on, off after 8 s                       |        |
| 10  | Step counter        | Steps today, stats for 7/30 days                      |        |
| 11  | Date and events     | Calendar week, event reminders                        |        |
| 12  | Mini games          | Tilt ball, tic-tac-toe, flashlight                    |        |

The `later/` folder holds an already written draft for all steps. It is **not** compiled. We pull in whatever the current step needs, piece by piece.

## One-time setup

1. Open **VS Code** and install the **PlatformIO IDE** extension.
2. _File > Open Folder_ and choose this folder. The first time, PlatformIO downloads its tools (takes a few minutes).
3. Connect the watch via USB-C.
4. Click **→ (Upload)** in the blue bar at the bottom.
    - If uploading fails: unplug USB, hold the BOOT button while plugging it back in, release BOOT and upload again.

## Step 5: test the phone link

The first build downloads the ChronosESP32 and NimBLE libraries, so it takes a bit longer.

1. Install **Chronos** from the Play Store, allow Bluetooth and location access.
2. In the app, add a watch and pick **"ESP32 Watch"**.
3. The **Bluetooth symbol** at the top left of the watch turns blue. The serial monitor shows `Phone connected`.
4. Unplug USB and plug it back in: the watch is back at the build time. As soon as the app reconnects, it jumps to the correct time and the serial monitor shows `Time from phone: ...`.

| Problem                                    | Fix                                                                         |
| ------------------------------------------ | --------------------------------------------------------------------------- |
| "ESP32 Watch" does not show up in the app  | Turn phone Bluetooth off and on, check that the app has location access     |
| Connected, but the time stays wrong        | In the app, use "Sync time" (or reconnect) and report back the serial output |
| App does not reconnect after a restart     | Check that Chronos may run in the background (Android battery settings)     |

Once everything looks right, we continue with step 6 (notifications).

### Still open from step 3 (needs a battery)

- Voltage between about 3.4 and 4.2 V, the percentage fits.
- Holding **PWR for 2 s** without USB powers the watch off, a short press switches it back on.

## Known limitations (later steps)

- **Umlauts:** The built-in fonts are ASCII only. Text from the phone is transliterated ("ä" becomes "ae") and emojis are removed. A custom font made with the [LVGL Font Converter](https://lvgl.io/tools/fontconverter) would fix this.
- **Events:** Chronos does not sync a calendar. The date page shows the reminders your calendar app sends as notifications.
- **Battery life:** Bluetooth stays on so notifications arrive. With a 400 mAh battery, expect roughly one day. The ESP32's light sleep mode could stretch that later.
