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
| 6   | Notifications       | WhatsApp & co. on the watch                           | ✅ done |
| 6b  | Notification list   | Last 20 in flash, open, delete one or all             | ✅ done |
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

## Pairing with the phone

1. Install **Chronos** from the Play Store, allow Bluetooth and location access.
2. In the app, add a watch and pick **"ESP32 Watch"**.
3. The **Bluetooth symbol** at the top left of the watch turns blue and the time is synced.

If the app does not reconnect after a restart, allow Chronos to run in the background (Android battery settings).

## Fonts for phone text

The built-in LVGL fonts are ASCII only. Text from the phone uses two extra fonts with umlauts, ß and other European letters. Create them once with the [LVGL Font Converter](https://lvgl.io/tools/fontconverter):

| Field               | Value                                                                          |
| ------------------- | ------------------------------------------------------------------------------ |
| Name                | `font_latin_14` (second run: `font_latin_16`)                                  |
| Size                | `14` (second run: `16`)                                                        |
| Bpp                 | `4 bit-per-pixel`                                                              |
| TTF/WOFF font       | `.pio/libdeps/watch/lvgl/scripts/built_in_font/Montserrat-Medium.ttf`          |
| Range               | `0x20-0x7E,0xA0-0x17F,0x2013-0x2014,0x2018-0x201E,0x2022,0x2026,0x20AC`        |

Leave everything else as it is, click **Convert** and save the files as `src/fonts/font_latin_14.c` and `src/fonts/font_latin_16.c`.

The converter targets LVGL 9.3+. With our LVGL 9.2, delete the line `.static_bitmap = 0,` near the end of each file.

Emojis are not in the font. Common ones become text (😂 → `xD`, 👍 → `(y)`, ❤️ → `<3`), the rest is left out. The list is in [src/text_util.h](src/text_util.h).

## Notifications

On the phone, give Chronos **notification access** (Settings > Apps > Special app access > Notification access) and pick in Chronos which apps are forwarded.

A new notification shows as a popup and the watch beeps twice. Tap the popup to close it, otherwise it closes after 10 s. The envelope at the top of the watch face shows how many are stored. The last 20 are kept in flash and survive a restart.

## Step 6b: test the notification list

- Tap the **envelope**: the list opens, newest first, with app, date/time, sender and the first line of text.
- Tap an entry: the full message opens as a popup.
- Tap **✕** on an entry: only this one disappears, the counter goes down.
- **Clear all** at the bottom: the list is empty, the envelope disappears from the watch face.
- **Back** returns to the watch face.
- Unplug USB and plug it back in: the stored notifications are still there.
- With more than 20, the oldest one is dropped.

| Problem                                 | Fix                                                                   |
| --------------------------------------- | --------------------------------------------------------------------- |
| Envelope does not react to taps         | Tap slightly below the envelope and report back                       |
| List is empty after a restart           | Report back with the serial output                                    |

Once everything looks right, we continue with step 7 (weather).

### Still open from step 3 (needs a battery)

- Voltage between about 3.4 and 4.2 V, the percentage fits.
- Holding **PWR for 2 s** without USB powers the watch off, a short press switches it back on.

## Known limitations (later steps)

- **Emojis:** Only common emojis are shown, as text. Real (monochrome) emojis would need an extra emoji font.
- **Events:** Chronos does not sync a calendar. The date page shows the reminders your calendar app sends as notifications.
- **Battery life:** Bluetooth stays on so notifications arrive. With a 400 mAh battery, expect roughly one day. The ESP32's light sleep mode could stretch that later.
