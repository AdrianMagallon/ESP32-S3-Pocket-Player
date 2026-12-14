// =====================================================================
//  ESP32-S3 4.0" touchscreen player  (Hosyond / LCDwiki ES3C40P)
//  Home screen -> Music (SD card, playlists, shuffle, repeat) | Games (Snake, Pong, Tetris)
//                 Settings (volume, brightness, sleep timer) | WiFi upload
//  BOOT button: hold 2 s = deep sleep, press = wake up, short press = play / pause
//
//  Arduino IDE settings (ESP32 core 3.x):
//    Board: ESP32S3 Dev Module     Flash Size: 16MB
//    PSRAM: OPI PSRAM              Partition: Huge APP (3MB No OTA/1MB SPIFFS)
//    USB CDC On Boot: Enabled
//  Libraries: LovyanGFX, ESP32-audioI2S (schreibfaul1)
//
//  Files in this sketch folder:
//    config.h            pins, tweakable settings, colors
//    app.h / app.cpp     shared state, screen switching
//    display.h / .cpp    screen driver + drawing helpers
//    touch.cpp           touch panel          codec.cpp     audio chip
//    player.cpp          songs / playlists    battery.cpp   fuel gauge
//    power.cpp           BOOT button + deep sleep
//    screen_home.cpp  screen_music.cpp  screen_games.cpp
//    screen_settings.cpp  screen_upload.cpp  screen_recorder.cpp
//    game_snake.cpp  game_pong.cpp  game_tetris.cpp
//    game_breakout.cpp  game_flap.cpp  game_2048.cpp  game_mines.cpp  game_simon.cpp
//    keyboard.cpp        on-screen keyboard
// =====================================================================
#include "app.h"
#include "driver/rtc_io.h"
#include "driver/gpio.h"

void setup() {
  gpio_deep_sleep_hold_dis();                       // release pins held during sleep
  gpio_hold_dis((gpio_num_t)PIN_LCD_BL);
  gpio_hold_dis((gpio_num_t)PIN_AMP_EN);
  rtc_gpio_deinit((gpio_num_t)PIN_BOOT);

  pinMode(PIN_BOOT, INPUT_PULLUP);
  pinMode(PIN_AMP_EN, OUTPUT);
  digitalWrite(PIN_AMP_EN, HIGH);                   // amp muted while starting up
  Serial.begin(115200);

  prefs.begin("player", false);
  volume   = constrain(prefs.getInt("vol", 12), 0, 21);
  bright   = constrain(prefs.getInt("bright", 200), 20, 255);
  sleepIdx = constrain(prefs.getInt("sleep", 0), 0, 3);
  shuffleOn = prefs.getBool("shuf", false);
  repeatOne = prefs.getBool("rep1", false);

  touchReset();
  lcd.init();
  lcd.setRotation(1);                               // landscape 480 x 320
  lcd.fillScreen(C_BG);
  lcd.setBrightness(bright);
  lcd.setFont(F_BIG);
  lcd.setTextColor(C_TXT, C_BG);
  lcd.setTextDatum(D_MC);
  lcd.drawString("Starting...", 240, 160);

  Wire.begin(PIN_TP_SDA, PIN_TP_SCL, 400000);
  delay(250);                                       // touch chip needs time after reset

  SD_MMC.setPins(PIN_SD_CLK, PIN_SD_CMD, PIN_SD_D0, PIN_SD_D1, PIN_SD_D2, PIN_SD_D3);
  sdOK = SD_MMC.begin("/sdcard", false);
  Serial.printf("SD: %s\n", sdOK ? "ok" : "FAIL");

  audio.setPinout(PIN_I2S_BCK, PIN_I2S_LRC, PIN_I2S_DOUT, PIN_I2S_MCK);
  codecInit();                                      // after setPinout, so MCLK is already running
  Serial.printf("Audio codec: %s\n", codecOK ? "ok" : "NOT FOUND on I2C 0x18");
  audio.setVolume(volume);
  audioMux = xSemaphoreCreateMutex();
  xTaskCreatePinnedToCore(audioTask, "audio", 16384, NULL, 2, NULL, 0);
  digitalWrite(PIN_AMP_EN, LOW);                    // amp on

  randomSeed(esp_random());
  scanPlaylists();
  restoreLast();
  readBattery();
  lastActivity = millis();
  go(SCR_HOME);
}

void loop() {
  pollBoot();
  pollTouch();
  screenService();
  if (tDown) lastActivity = millis();
  bool trackChanged = playerService();

  // auto sleep after no touches (not while music plays or while uploading)
  bool musicOn = playing && !paused;
  if (SLEEP_MIN[sleepIdx] && !musicOn && !recorderBusy() && screen != SCR_UPLOAD &&
      millis() - lastActivity > (uint32_t)SLEEP_MIN[sleepIdx] * 60000UL) goSleep();

  if (millis() - lastBat > 10000) { lastBat = millis(); readBattery(); drawBattery(); }

  if (screen != SCR_HOME && hit(B_BACK)) {
    bool inGame = (screen == SCR_SNAKE || screen == SCR_PONG || screen == SCR_TETRIS ||
                   screen == SCR_BREAKOUT || screen == SCR_FLAP ||
                   screen == SCR_2048 || screen == SCR_MINES || screen == SCR_SIMON);
    go(inGame ? SCR_GAMES : SCR_HOME);
    return;
  }

  switch (screen) {
    case SCR_HOME:     homeLoop(); break;
    case SCR_MUSIC:    musicLoop(trackChanged); break;
    case SCR_GAMES:    gamesLoop(); break;
    case SCR_SNAKE:    snakeLoop(); break;
    case SCR_PONG:     pongLoop(); break;
    case SCR_TETRIS:   tetrisLoop(); break;
    case SCR_BREAKOUT: breakoutLoop(); break;
    case SCR_FLAP:     flapLoop(); break;
    case SCR_2048:     g2048Loop(); break;
    case SCR_MINES:    minesLoop(); break;
    case SCR_SIMON:    simonLoop(); break;
    case SCR_RECORDER: recorderLoop(); break;
    case SCR_SETTINGS: settingsLoop(); break;
    case SCR_UPLOAD:   uploadLoop(); break;
  }
  delay(1);
}
