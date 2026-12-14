// =====================================================================
//  screen_recorder.cpp - voice recorder
//  Mic -> ES8311 -> I2S (IO6) -> WAV file in /music/Recordings
//  16 kHz, 16-bit, mono = 32 kB per second (about 1.9 MB per minute)
//
//  The mic and speaker share the same clock wires, so while recording
//  the music is stopped and the recorder borrows the audio pins on its
//  own I2S port. When recording stops the pins go back to the player.
// =====================================================================
#include "app.h"
#include "driver/i2s_std.h"

#define REC_DIR   "/music/Recordings"
#define REC_RATE  16000

// ---------------- layout ----------------
static const Btn R_REC = {50, 62, 120, 120};                       // big record / stop button
static const Btn R_GM  = {14, 248, 56, 46}, R_GP = {150, 248, 56, 46};   // mic gain - / +  (when idle)
static const Btn R_PAUSE = {14, 248, 192, 46};                            // pause / resume (while recording)
static const int  R_X0 = 228, R_ROWS = 5, R_ROWH = 36, R_Y0 = 40;
static const Btn R_BK10 = {228, 224, 80, 40}, R_FW10 = {312, 224, 80, 40}, R_REN = {396, 224, 80, 40};
static const Btn R_UP  = {228, 270, 56, 46}, R_DN = {290, 270, 56, 46}, R_DEL = {352, 270, 124, 46};

// ---------------- state ----------------
struct Rec { String name; uint32_t secs; };
static std::vector<Rec> recs;            // newest first
static int  rSel = -1, rPage = 0, micGain = 4;
static bool delArm = false, kbActive = false;

static i2s_chan_handle_t rx = nullptr;
static File recFile;
static volatile bool recRun = false, recDone = true, recPaused = false;
static volatile uint32_t recBytes = 0;
static volatile int recPeak = 0;
static uint32_t lastUi = 0;

bool recorderBusy() { return recRun || !recDone; }

// ---------------- WAV file ----------------
static void wavHeader(File &f, uint32_t dataBytes) {
  uint8_t h[44];
  auto w16 = [&](int o, uint16_t v) { h[o] = v & 0xFF; h[o + 1] = v >> 8; };
  auto w32 = [&](int o, uint32_t v) { w16(o, v & 0xFFFF); w16(o + 2, v >> 16); };
  memcpy(h, "RIFF", 4);      w32(4, 36 + dataBytes);
  memcpy(h + 8, "WAVEfmt ", 8);
  w32(16, 16);               // fmt chunk size
  w16(20, 1);                // PCM
  w16(22, 1);                // mono
  w32(24, REC_RATE);         // sample rate
  w32(28, REC_RATE * 2);     // bytes per second
  w16(32, 2);                // bytes per sample
  w16(34, 16);               // bits per sample
  memcpy(h + 36, "data", 4); w32(40, dataBytes);
  f.seek(0);
  f.write(h, 44);
}

static String nextName() {
  for (int n = 1; n < 10000; n++) {
    char buf[40];
    snprintf(buf, sizeof(buf), REC_DIR "/rec_%04d.wav", n);
    if (!SD_MMC.exists(buf)) return String(buf);
  }
  return String(REC_DIR "/rec_9999.wav");
}

static void scanRecs() {
  recs.clear();
  if (!sdOK) return;
  File dir = SD_MMC.open(REC_DIR);
  if (!dir) return;
  for (File f = dir.openNextFile(); f; f = dir.openNextFile()) {
    String n = f.name();
    int s = n.lastIndexOf('/');
    if (s >= 0) n = n.substring(s + 1);
    if (!f.isDirectory() && !n.startsWith(".") && isAudio(n)) {
      uint32_t sz = f.size();
      recs.push_back({n, sz > 44 ? (sz - 44) / (REC_RATE * 2) : 0});
    }
    f.close();
  }
  dir.close();
  std::sort(recs.begin(), recs.end(), [](const Rec &a, const Rec &b) { return b.name < a.name; });
}

// ---------------- recording ----------------
static bool i2sStart() {
  i2s_chan_config_t cc = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_1, I2S_ROLE_MASTER);
  cc.dma_desc_num  = 8;                   // 8 x 512 samples = about 0.25 s of buffer
  cc.dma_frame_num = 512;
  if (i2s_new_channel(&cc, NULL, &rx) != ESP_OK) { rx = nullptr; return false; }
  i2s_std_config_t sc = {
    .clk_cfg  = I2S_STD_CLK_DEFAULT_CONFIG(REC_RATE),           // MCLK = 256 x fs, same ratio the codec expects
    .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO),
    .gpio_cfg = {
      .mclk = (gpio_num_t)PIN_I2S_MCK,
      .bclk = (gpio_num_t)PIN_I2S_BCK,
      .ws   = (gpio_num_t)PIN_I2S_LRC,
      .dout = I2S_GPIO_UNUSED,
      .din  = (gpio_num_t)PIN_I2S_DIN,
      .invert_flags = { .mclk_inv = false, .bclk_inv = false, .ws_inv = false },
    },
  };
  if (i2s_channel_init_std_mode(rx, &sc) != ESP_OK || i2s_channel_enable(rx) != ESP_OK) {
    i2s_del_channel(rx);
    rx = nullptr;
    return false;
  }
  return true;
}

static void recTask(void *) {
  static int16_t buf[1024];                          // left, right, left, right ...
  while (recRun) {
    size_t got = 0;
    if (i2s_channel_read(rx, buf, sizeof(buf), &got, 100) == ESP_OK && got) {
      if (recPaused) { recPeak = 0; continue; }      // keep draining the mic, but don't save
      size_t n = got / 4;                            // number of stereo frames
      int peak = 0;
      for (size_t i = 0; i < n; i++) {
        int16_t v = buf[2 * i];                      // keep only the left channel (the mic)
        buf[i] = v;
        int a = v < 0 ? -v : v;
        if (a > peak) peak = a;
      }
      recPeak = peak;
      recFile.write((uint8_t *)buf, n * 2);          // mono, 2 bytes per sample
      recBytes += n * 2;
    }
  }
  recDone = true;
  vTaskDelete(NULL);
}

static void giveAudioBack() {                       // hand the audio pins back to the music player
  if (rx) { i2s_channel_disable(rx); i2s_del_channel(rx); rx = nullptr; }
  AUDIO_LOCK();
  audio.setPinout(PIN_I2S_BCK, PIN_I2S_LRC, PIN_I2S_DOUT, PIN_I2S_MCK);
  AUDIO_UNLOCK();
  digitalWrite(PIN_AMP_EN, LOW);                    // speaker back on
}

static bool recStart() {
  if (!sdOK) return false;
  stopMusic();
  if (!SD_MMC.exists("/music")) SD_MMC.mkdir("/music");
  if (!SD_MMC.exists(REC_DIR)) SD_MMC.mkdir(REC_DIR);
  String path = nextName();
  recFile = SD_MMC.open(path, FILE_WRITE);
  if (!recFile) return false;
  wavHeader(recFile, 0);                            // real sizes are filled in when recording stops
  digitalWrite(PIN_AMP_EN, HIGH);                   // speaker off, so it can't feed back into the mic
  codecMicGain(micGain);
  if (!i2sStart()) { recFile.close(); SD_MMC.remove(path); giveAudioBack(); return false; }
  recBytes = 0; recPeak = 0; recPaused = false;
  recDone = false;
  recRun = true;
  xTaskCreatePinnedToCore(recTask, "rec", 4096, NULL, 3, NULL, 1);
  Serial.printf("Recording to %s\n", path.c_str());
  return true;
}

void recorderStop() {                               // safe to call any time
  if (!recorderBusy()) return;
  recRun = false;
  uint32_t t0 = millis();
  while (!recDone && millis() - t0 < 1000) delay(5);
  wavHeader(recFile, recBytes);
  recFile.close();
  Serial.printf("Recording saved, %lu bytes\n", (unsigned long)recBytes);
  giveAudioBack();
  scanPlaylists();                                  // so "Recordings" shows up in the Music screen
}

// ---------------- drawing ----------------
static void drawRecButton() {
  lcd.fillRect(R_REC.x - 6, R_REC.y - 6, R_REC.w + 12, R_REC.h + 12, C_BG);
  int cx = R_REC.x + R_REC.w / 2, cy = R_REC.y + R_REC.h / 2;
  if (recRun) {
    lcd.fillCircle(cx, cy, 58, C_RED);
    lcd.fillRoundRect(cx - 20, cy - 20, 40, 40, 6, C_TXT);        // stop square
  } else {
    lcd.fillCircle(cx, cy, 58, C_BAR);
    lcd.fillCircle(cx, cy, 42, C_RED);                             // record dot
  }
}

static void drawTimeAndLevel() {
  uint32_t s = recRun ? recBytes / (REC_RATE * 2) : 0;
  char buf[12];
  snprintf(buf, sizeof(buf), "%02lu:%02lu", (unsigned long)(s / 60), (unsigned long)(s % 60));
  lcd.fillRect(20, 190, 180, 50, C_BG);
  lcd.setFont(F_BIG);
  lcd.setTextColor(!recRun ? C_TXT : (recPaused ? C_ORANGE : C_RED), C_BG);
  lcd.setTextDatum(D_MC);
  lcd.drawString(buf, 110, 204);
  lcd.drawRect(20, 224, 180, 14, C_BTN);                          // level meter
  int w = recRun ? (int)((long)recPeak * 178 / 32767) : 0;
  w = constrain(w * 2, 0, 178);                                   // x2 so normal speech fills it
  uint16_t col = w > 160 ? C_RED : (w > 120 ? C_ORANGE : C_GREEN);
  if (w > 0) lcd.fillRect(21, 225, w, 12, col);
}

static void drawLeft() {                            // gain controls when idle, pause button while recording
  lcd.fillRect(10, 246, 200, 50, C_BG);
  if (recRun) {
    drawBtn(R_PAUSE, recPaused ? "Resume" : "Pause", C_ORANGE);
    return;
  }
  drawBtn(R_GM, "-", C_BTN);
  drawBtn(R_GP, "+", C_BTN);
  lcd.setFont(F_SMALL);
  lcd.setTextColor(C_DIM, C_BG);
  lcd.setTextDatum(D_MC);
  lcd.drawString("Mic gain", 110, 260);
  lcd.setTextColor(C_TXT, C_BG);
  lcd.drawString((String(12 + micGain * 6) + " dB").c_str(), 110, 282);
}

static void drawList() {
  lcd.fillRect(R_X0, R_Y0, 480 - R_X0, R_ROWS * R_ROWH, C_BG);
  lcd.setFont(F_SMALL);
  if (recs.empty()) {
    lcd.setTextColor(C_DIM, C_BG);
    lcd.setTextDatum(D_ML);
    lcd.drawString(sdOK ? "No recordings yet" : "No SD card found", R_X0 + 10, R_Y0 + 20);
    lcd.drawString("Tap the red button", R_X0 + 10, R_Y0 + 44);
  }
  for (int r = 0; r < R_ROWS; r++) {
    int i = rPage * R_ROWS + r;
    if (i >= (int)recs.size()) break;
    int y = R_Y0 + r * R_ROWH;
    uint16_t bg = (i == rSel) ? C_BLUE : C_BAR;
    lcd.fillRoundRect(R_X0, y + 2, 480 - R_X0 - 4, R_ROWH - 4, 6, bg);
    lcd.setTextColor(C_TXT, bg);
    lcd.setTextDatum(D_ML);
    String n = recs[i].name;
    if (n.endsWith(".wav") || n.endsWith(".WAV")) n = n.substring(0, n.length() - 4);
    if (n.length() > 18) n = n.substring(0, 17) + "~";
    lcd.drawString(n.c_str(), R_X0 + 10, y + R_ROWH / 2);
    char buf[12];
    snprintf(buf, sizeof(buf), "%lu:%02lu", (unsigned long)(recs[i].secs / 60), (unsigned long)(recs[i].secs % 60));
    lcd.setTextDatum(D_MR);
    lcd.drawString(buf, 470, y + R_ROWH / 2);
  }
}

static void drawListButtons() {
  uint16_t on = rSel >= 0 ? C_BTN : C_BAR;          // greyed out until a recording is selected
  drawBtn(R_BK10, "-10 s", on, F_SMALL);
  drawBtn(R_FW10, "+10 s", on, F_SMALL);
  drawBtn(R_REN, "Rename", on, F_SMALL);
  drawBtn(R_UP, "^", C_BTN);
  drawBtn(R_DN, "v", C_BTN);
  drawBtn(R_DEL, delArm ? "Tap again" : "Delete", delArm ? C_RED : on, F_SMALL);
}

static void drawFree() {
  if (!sdOK) return;
  uint64_t freeB = SD_MMC.totalBytes() - SD_MMC.usedBytes();
  uint32_t hours = (uint32_t)(freeB / (REC_RATE * 2) / 3600);
  drawScore("Space left: " + String(hours) + " h");
}

static void redrawAll() {
  lcd.fillScreen(C_BG);
  drawTop("Recorder");
  drawFree();
  drawRecButton();
  drawTimeAndLevel();
  drawLeft();
  lcd.drawFastVLine(R_X0 - 8, 44, 270, C_BAR);
  drawList();
  drawListButtons();
}

// ---------------- actions ----------------
static bool isPlayingRec(int i) {
  return playing && curTrack >= 0 && curTrack < (int)tracks.size() && i >= 0 && i < (int)recs.size() &&
         plDir == REC_DIR && tracks[curTrack] == recs[i].name;
}

static void playRec(int i) {
  scanPlaylists();
  for (int p = 0; p < (int)playlists.size(); p++) {
    if (playlists[p] != "Recordings") continue;
    loadPlaylist(p + 1);
    for (int t = 0; t < (int)tracks.size(); t++)
      if (tracks[t] == recs[i].name) { playTrack(t); return; }
  }
}

static void selectByName(const String &n) {
  rSel = -1;
  for (int i = 0; i < (int)recs.size(); i++) if (recs[i].name == n) rSel = i;
  rPage = rSel >= 0 ? rSel / R_ROWS : 0;
}

static void deleteSel() {
  if (rSel < 0 || rSel >= (int)recs.size()) return;
  if (isPlayingRec(rSel)) stopMusic();
  SD_MMC.remove(String(REC_DIR "/") + recs[rSel].name);
  rSel = -1;
  scanRecs();
  scanPlaylists();
  int pages = max(1, ((int)recs.size() + R_ROWS - 1) / R_ROWS);
  if (rPage >= pages) rPage = pages - 1;
}

// returns an error message, or "" if it worked
static String renameSel(String nn) {
  nn.trim();
  if (!nn.length() || rSel < 0 || rSel >= (int)recs.size()) return "";
  String newName = nn + ".wav";
  if (newName == recs[rSel].name) return "";
  String from = String(REC_DIR "/") + recs[rSel].name;
  String to   = String(REC_DIR "/") + newName;
  if (SD_MMC.exists(to)) return "That name is already used";
  if (isPlayingRec(rSel)) stopMusic();
  if (!SD_MMC.rename(from, to)) return "Rename failed";
  scanRecs();
  scanPlaylists();
  selectByName(newName);
  return "";
}

// ---------------- screen ----------------
void recorderEnter() {
  micGain = constrain(prefs.getInt("micg", 4), 0, 7);
  rSel = -1; rPage = 0; delArm = false; kbActive = false;
  scanRecs();
  redrawAll();
}

void recorderLoop() {
  if (kbActive) {                                    // on-screen keyboard for Rename
    int r = kbLoop();
    if (r == 0) return;
    kbActive = false;
    String err = (r == 1) ? renameSel(kbText()) : String("");
    redrawAll();
    if (err.length()) centerMsg(err.c_str(), "Tap to continue");
    return;
  }

  if (recRun) {                                      // while recording: stop and pause only
    if (hit(R_REC)) {
      recorderStop();
      scanRecs();
      rSel = recs.empty() ? -1 : 0;                  // newest recording selected
      rPage = 0;
      redrawAll();
      return;
    }
    if (hit(R_PAUSE)) {
      recPaused = !recPaused;
      drawLeft();
      drawTimeAndLevel();
    }
    if (millis() - lastUi > 100) { lastUi = millis(); drawTimeAndLevel(); }
    return;
  }

  if (!tPressed) return;
  bool wasArmed = delArm;
  delArm = false;

  if (hit(R_REC)) {
    if (recStart()) { drawRecButton(); drawLeft(); drawTimeAndLevel(); }
    else centerMsg("Can't record", sdOK ? "Check the Serial Monitor" : "No SD card");
  }
  else if (hit(R_GM) || hit(R_GP)) {
    micGain = constrain(micGain + (hit(R_GP) ? 1 : -1), 0, 7);
    prefs.putInt("micg", micGain);
    drawLeft();
  }
  else if (hit(R_BK10) || hit(R_FW10)) {
    if (rSel >= 0 && isPlayingRec(rSel)) {
      AUDIO_LOCK();
      audio.setTimeOffset(hit(R_FW10) ? 10 : -10);   // jump within the playing recording
      AUDIO_UNLOCK();
    }
  }
  else if (hit(R_REN) && rSel >= 0) {
    String n = recs[rSel].name;
    if (n.endsWith(".wav") || n.endsWith(".WAV")) n = n.substring(0, n.length() - 4);
    kbActive = true;
    kbOpen("Rename recording", n, 24);
    return;                                          // keyboard owns the screen now
  }
  else if (hit(R_UP) && rPage > 0) { rPage--; drawList(); }
  else if (hit(R_DN) && (rPage + 1) * R_ROWS < (int)recs.size()) { rPage++; drawList(); }
  else if (hit(R_DEL) && rSel >= 0) {
    if (wasArmed) { deleteSel(); drawList(); drawFree(); }
    else delArm = true;                              // first tap only arms it
  }
  else if (tx >= R_X0 && ty >= R_Y0 && ty < R_Y0 + R_ROWS * R_ROWH) {
    int i = rPage * R_ROWS + (ty - R_Y0) / R_ROWH;
    if (i < (int)recs.size()) {
      if (i == rSel && isPlayingRec(i)) togglePause();   // tap the playing one again = pause / resume
      else { rSel = i; playRec(i); }
      drawList();
    }
  }
  drawListButtons();
}
