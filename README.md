# ESP32 Smartwatch

A DIY smartwatch built on the [**Waveshare ESP32-S3-Touch-LCD-1.69**](https://www.berrybase.de/en/waveshare-esp32-s3-touch-lcd-169-1.69-display-240-280-wi-fi-bluetooth-5-512kb-sram), connected to an Android phone through the **Chronos** app.

## Roadmap

| #   | Step                | What you see / test afterwards                         | Status                              |
| --- | ------------------- | ------------------------------------------------------ | ----------------------------------- |
| 1   | Display             | Test screen: frame, color bars, counter                | ✅ done                             |
| 2   | Touch               | A dot follows your finger, a button reacts             | ✅ done                             |
| 3   | Battery and buttons | Battery level in %, PWR button powers off              | 🟡 buttons ok, battery test pending |
| 4   | Time                | Watch face, time survives a restart (real-time clock)  | ✅ done                             |
| 5   | Phone link          | Pair Chronos, time comes from the phone                | ✅ done                             |
| 6   | Notifications       | WhatsApp & co. on the watch                            | ✅ done                             |
| 6b  | Notification list   | Last 20 in flash, open, delete one or all              | ✅ done                             |
| 7   | Weather             | Temperature and forecast                               | ✅ done                             |
| 7b  | No stale data       | After a power loss, show "--:--" until the phone syncs | ✅ done                             |
| 8   | Music remote        | Play/pause/next/previous/volume                        | ✅ done                             |
| 8b  | Accessibility       | WCAG 2.2 contrast, tap feedback, confirm and undo      | ✅ done                             |
| 9a  | Screen timeout      | Off after 8 s, PWR / tap / notification = on           | ✅ done                             |
| 9b  | Raise to wake       | Raise wrist = on                                       | ⏸ after battery arrives             |
| 10  | Step counter        | Steps today, stats for 7/30 days                       |                                     |
| 11  | Date and events     | Calendar week, event reminders                         |                                     |
| 12  | Mini games          | Tilt ball, tic-tac-toe, flashlight                     |                                     |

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
3. The **Bluetooth symbol** at the top left of the watch turns blue, the red **✕** next to it disappears and the time is synced.

If the app does not reconnect after a restart, allow Chronos to run in the background (Android battery settings).

## Fonts for phone text

The built-in LVGL fonts are ASCII only. Text from the phone uses two extra fonts with umlauts, ß and other European letters. Create them once with the [LVGL Font Converter](https://lvgl.io/tools/fontconverter):

| Field         | Value                                                                   |
| ------------- | ----------------------------------------------------------------------- |
| Name          | `font_latin_16` (second run: `font_latin_18`)                           |
| Size          | `16` (second run: `18`)                                                 |
| Bpp           | `4 bit-per-pixel`                                                       |
| TTF/WOFF font | `.pio/libdeps/watch/lvgl/scripts/built_in_font/Montserrat-Medium.ttf`   |
| Range         | `0x20-0x7E,0xA0-0x17F,0x2013-0x2014,0x2018-0x201E,0x2022,0x2026,0x20AC` |

Leave everything else as it is, click **Convert** and save the files as `src/fonts/font_latin_16.c` and `src/fonts/font_latin_18.c`.

The converter targets LVGL 9.3+. With our LVGL 9.2, delete the line `.static_bitmap = 0,` near the end of each file.

### Weather icons

The weather icons come from FontAwesome, which ships with LVGL. Same converter, two more runs:

| Field         | Value                                                                                  |
| ------------- | -------------------------------------------------------------------------------------- |
| Name          | `font_weather_20` (second run: `font_weather_48`)                                      |
| Size          | `20` (second run: `48`)                                                                |
| Bpp           | `4 bit-per-pixel`                                                                      |
| TTF/WOFF font | `.pio/libdeps/watch/lvgl/scripts/built_in_font/FontAwesome5-Solid+Brands+Regular.woff` |
| Range         | `0xF185,0xF6C4,0xF0C2,0xF73D,0xF2DC,0xF72E,0xF75F,0xF0E7`                              |

Save them as `src/fonts/font_weather_20.c` and `src/fonts/font_weather_48.c` and delete the `.static_bitmap = 0,` line here too.

### Emojis

Emojis are not in the font. Common ones become text (😂 → `xD`, 👍 → `(y)`, ❤️ → `<3`), the rest is left out. The list is in [src/text_util.h](src/text_util.h).

## Notifications

On the phone, give Chronos **notification access** (Settings > Apps > Special app access > Notification access) and pick in Chronos which apps are forwarded.

A new notification shows as a popup and the watch beeps twice. Long messages scroll. Tap the popup to close it, otherwise it closes 10 s after the last touch. The envelope at the top of the watch face shows how many are stored. The last 20 are kept in flash and survive a restart.

Tap the **envelope** to open the list (newest first). Tap an entry to read it, **✕** deletes one (**Undo** for 4 s), **Clear all** asks first and then deletes all, **Back** returns to the watch face.

## Weather

In Chronos, turn on weather, switch on **weather updates** and allow location access. Chronos only sends weather when it fetches new weather itself (update interval or manual refresh in the app), not when the watch connects. Until then the watch face shows a grey cloud with `--°`. Tap the weather line for the weather page.

## Screen on and off

The screen turns off 8 s after the last touch (`SCREEN_TIMEOUT_MS` in [src/config.h](src/config.h)). Bluetooth and the clock keep running.

- **Tap** the screen to wake it. This tap only wakes, it does not press anything.
- **Short press on PWR** switches the screen on or off.
- A **new notification** wakes the screen, it stays on until the popup closes.

## Time after a power loss

If the clock chip loses power (without a battery: every time USB is unplugged), the watch shows `--:--` and **"Connect phone"** until the app sends the time. Notifications that arrive in that time are stored without date/time.

## Step 8: test the music remote

Works with YouTube Music, Spotify and any other player: Chronos uses the media controls Android also shows on the lock screen. If nothing arrives, look for a music setting in Chronos.

- The **♪** at the bottom right of the watch face opens the music page. While music plays it turns blue and shows **♪ ▶**, otherwise a grey **♪**.
- Start a song on the phone: title (up to two lines, then "...") and artist appear, the serial monitor shows `Music: ...`.
- **⏮ ⏯ ⏭** control the player, the middle button shows play or pause matching the phone.
- **Vol - / Vol +** change the phone volume, a short "Volume +/-" confirms the tap.
- With the phone disconnected the page says "Phone not connected" and the buttons are greyed out.

## Accessibility (WCAG 2.2)

Checked against WCAG 2.2 AA where it applies to a watch without screen reader:

- **Contrast:** text at least 4.5:1, icons and button edges at least 3:1 (buttons use a darker blue for that).
- **Not color only:** Bluetooth off shows a red ✕, music playing shows ▶.
- **Targets:** every tap area is at least about 7.5 mm (WCAG asks for 6.4 mm).
- **Feedback:** buttons, envelope, weather line, ♪ and list entries turn grey while pressed.
- **No accidental loss:** deleting one notification can be undone, deleting all asks first.
- **Nothing moves by itself:** long text is cut with "..." instead of scrolling.
- **Smallest text** is 16 px.

Next: step 10 (step counter).

### Still open from step 3 (needs a battery)

- Voltage between about 3.4 and 4.2 V, the percentage fits.
- Holding **PWR for 2 s** without USB powers the watch off, a short press switches it back on.

### Waiting for the battery: step 9b (raise to wake)

Already written and kept in a git stash: `git stash apply` brings it back (motion sensor driver, raise detection, thresholds in `config.h`).

## Known limitations (later steps)

- **Emojis:** Only common emojis are shown, as text. Real (monochrome) emojis would need an extra emoji font.
- **Events:** Chronos does not sync a calendar. The date page shows the reminders your calendar app sends as notifications.
- **Battery life:** Bluetooth stays on so notifications arrive. With a 400 mAh battery, expect roughly one day. The ESP32's light sleep mode could stretch that later.
