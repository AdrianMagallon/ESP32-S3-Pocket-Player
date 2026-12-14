# ESP32-S3-Pocket-Player
Battery-powered music player, voice recorder and mini game console on a 4.0" ESP32-S3 touchscreen, with a screwless 3D-printed case.

---

## Features

**Music player**
- Plays MP3, WAV (and AAC / M4A / FLAC, depending on the audio library version) from a microSD card
- Playlists: every folder inside `/music` becomes a playlist
- Shuffle, repeat-one, previous / next, volume controls on the music screen
- Keeps playing while you browse menus or play games
- Remembers the last playlist and song after a restart

**Voice recorder**
- Records from the built-in mic to 16 kHz, 16-bit mono WAV (about 1.9 MB per minute)
- Live level meter, adjustable mic gain (12 to 54 dB), pause / resume
- Play, rename (on-screen keyboard), skip ±10 s and delete recordings
- Recordings also show up as a "Recordings" playlist in the music player

**Games** (all touch-controlled, best scores saved)
- Snake, Pong, Tetris, Bricks (Breakout), Flap, 2048, Minesweeper, Simon

**System**
- Battery fuel gauge (icon and percentage on every screen)
- BOOT button: tap = play / pause, hold 2 s = deep sleep, press = wake
- Screen turns off after 60 s without a touch (music keeps playing)
- Optional auto-sleep timer
- WiFi upload page: the device makes its own network so you can add songs from a phone or laptop browser. WiFi is only on while the Upload screen is open.

---

## Hardware

| Part | Notes |
|---|---|
| Hosyond ESP32-S3 4.0" touchscreen module | 480×320 IPS (ST7796), capacitive touch (FT6336), ES8311 audio codec + speaker amp, mic, microSD, Li-Po charger. Same board as LCDwiki **ES3C40P** (N16R8: 16 MB flash, 8 MB PSRAM) |
| Speaker | Included with the module (1.25 mm 2-pin plug) |
| 3.7 V Li-Po battery | LP103665, 3000 mAh, 1.25 mm 2-pin plug, with protection circuit |
| microSD card | 32 GB or smaller, FAT32 |
| 3D-printed case | Body + snap-on bezel (see [Enclosure](#enclosure)) |

> ⚠️ **Check battery polarity before plugging in.** Wire order on 1.25 mm battery plugs is not standardized. Red must go to the **+** pad on the board.

### Pins

All from the LCDwiki ES3C40P pin table, **except the audio data lines, which are swapped** on the real board:

| Function | GPIO |
|---|---|
| LCD CS / DC / SCK / MOSI / MISO | 10 / 46 / 12 / 11 / 13 |
| Backlight | 45 (HIGH = on) |
| I2C SDA / SCL (touch + codec) | 16 / 15 |
| Touch reset | 18 |
| SD (SDMMC) CLK / CMD / D0–D3 | 38 / 40 / 39, 41, 48, 47 |
| I2S MCLK / BCLK / LRCK | 4 / 5 / 7 |
| **I2S data out → speaker** | **8** (LCDwiki says 6) |
| **I2S data in ← mic** | **6** (LCDwiki says 8) |
| Speaker amp enable | 1 (LOW = on) |
| Battery ADC | 9 |
| BOOT button | 0 |

---

## Getting started

### 1. Arduino IDE setup

- Install **esp32 by Espressif Systems** (version 3.x) in Boards Manager
- Install these libraries from Library Manager:
  - **LovyanGFX**
  - **ESP32-audioI2S** by schreibfaul1 (listed as "ESP32-audioI2S-master")

### 2. Board settings (Tools menu)

| Setting | Value |
|---|---|
| Board | ESP32S3 Dev Module |
| Flash Size | 16MB (128Mb) |
| PSRAM | OPI PSRAM |
| Partition Scheme | Huge APP (3MB No OTA/1MB SPIFFS) |
| USB CDC On Boot | Enabled |

The IDE may label the board "unconfirmed". That's normal for ESP32-S3 boards and doesn't affect uploading.

If the upload can't connect: hold **BOOT**, tap **RESET**, release **BOOT**, then upload again.

### 3. Upload

Open `firmware/ESP32_Player/ESP32_Player.ino` and upload.

---

## SD card layout

```
SD card
└── music
    ├── song1.mp3          ← "Main" playlist
    ├── song2.wav
    ├── Gym                ← playlist called "Gym"
    │   └── track1.mp3
    └── Recordings         ← created by the voice recorder
        └── rec_0001.wav
```

- Format the card as **FAT32**
- Up to 300 songs per playlist and 50 playlists; one level of folders only
- Songs are sorted by file name, so prefix numbers (`01 Song.mp3`) to set the order
- `.mp4` files are skipped. Convert them first:

```bash
# best quality (about 10.6 MB per minute)
ffmpeg -i song.mp4 -vn song.wav

# smaller (about 2.4 MB per minute)
ffmpeg -i song.mp4 -vn -b:a 320k song.mp3
```

### Adding songs over WiFi

1. Home → **Upload**
2. Join WiFi `ESP32-Player`, password `12345678` (change both in `config.h`)
3. Open `http://192.168.4.1`, type an optional playlist name, choose files, press Upload

---

## Controls

| Input | Action |
|---|---|
| Tap BOOT | Play / pause (from any screen, even with the screen off) |
| Hold BOOT 2 s | Deep sleep (saves any recording first) |
| Press BOOT while asleep | Wake up |
| Tap screen while dark | Wake the screen (the tap does nothing else) |
| `<` top-left | Back |

---

## Battery life

3000 mAh battery, charged through the module's USB-C port at about 290 mA.

| Use | Estimate |
|---|---|
| Full charge from empty | 3000 / 290 × 1.2 ≈ 12.4 h |
| Screen on (about 240–300 mA) | about 10–12 h |
| Music with screen off (about 120 mA) | about 25 h |
| Deep sleep | depends on the board's sleep current (measure it); about 3 months at 1 mA |

Battery percentage comes from voltage, so it reads a little low under load and high while charging. Calibrate `BAT_DIVIDER` in `config.h` with a multimeter:

```
BAT_DIVIDER = 2.0 × V_multimeter / V_shown_in_Settings
```

---

## Project structure

```
firmware/ESP32_Player/
├── ESP32_Player.ino      setup() and loop()
├── config.h              pins and tweakable settings
├── app.h / app.cpp       shared state, screen switching, high scores
├── display.h / .cpp      LovyanGFX setup, colors, drawing helpers
├── touch.cpp             FT6336 touch driver
├── codec.cpp             ES8311 setup, mic gain
├── player.cpp            songs, playlists, shuffle/repeat
├── battery.cpp           fuel gauge
├── power.cpp             BOOT button, deep sleep, screen timeout
├── keyboard.cpp          on-screen keyboard
├── screen_*.cpp          home, music, games menu, recorder, settings, upload
└── game_*.cpp            snake, pong, tetris, breakout, flap, 2048, mines, simon
```

Core split: audio decoding runs in its own task on **core 0**; UI, touch, and games run in `loop()` on **core 1**.

To add a game: create `game_xxx.cpp` with `xxxEnter()` and `xxxLoop()`, declare both in `app.h`, add a `Screen` entry, and add a tile in `screen_games.cpp`.

---

## Enclosure

Two printed parts, no screws or glue:

| File | Part |
|---|---|
| `enclosure/ESP32_Player_Case_Body_v9.step` | Body: battery bay, speaker bay with grille, USB-C opening, BOOT press-tab, RESET pin hole |
| `enclosure/ESP32_Player_Case_Bezel_v13.step` | Front bezel: screen window, mic hole, speaker vents |

**Assembly**
1. Put the battery and speaker in their bays
2. Drop the board in, screen up (it rests on four corner pads)
3. Press the bezel on along both long sides; it clicks into grooves and its pads hold the board down

**Printing** (tested on Bambu Lab, 0.20 mm Standard profile)
- PETG recommended (PLA works but is more brittle)
- Body: floor on the bed. Bezel: face down on the bed. No supports, no brim.
- 3 wall loops, 15% infill, elephant-foot compensation on (keeps the BOOT tab slots open)

---

## Troubleshooting

| Problem | Fix |
|---|---|
| `Audio.h: No such file` | Install ESP32-audioI2S (by schreibfaul1), not the Arduino "Audio" library |
| No sound from the speaker | Check `PIN_I2S_DOUT` is **8** and the speaker is in the SPEAKER socket |
| Recording is silent | Check `PIN_I2S_DIN` is **6** |
| Recording sounds slow / robotic | Make sure you're on the stereo-read version of `screen_recorder.cpp` |
| Colors look inverted | Set `LCD_INVERT` to `false` in `config.h` |
| Touches land mirrored | Flip `TOUCH_FLIP_X` / `TOUCH_FLIP_Y` in `config.h` |
| SD card not found | Use a FAT32 card, 32 GB or smaller |
| `expected unqualified-id before numeric constant` | A constant name clashes with an ESP32 system macro (`MR`, etc.). Rename it with a prefix |

Startup messages are printed to the Serial Monitor at 115200 baud.

## Known limitations

- No Bluetooth audio: the ESP32-S3 has BLE only, and headphones like AirPods need Classic Bluetooth
- Can't record and play music at the same time (the mic and speaker share clock lines)
- No playback speed control (not supported by the audio library)

---

- Libraries: [LovyanGFX](https://github.com/lovyan03/LovyanGFX), [ESP32-audioI2S](https://github.com/schreibfaul1/ESP32-audioI2S)
