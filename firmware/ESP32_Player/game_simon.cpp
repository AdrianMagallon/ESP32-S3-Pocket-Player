// =====================================================================
//  game_simon.cpp - Simon (watch the pattern, repeat it, it grows by one)
//  Tones play through the speaker when no music is playing. They are small
//  WAV files the game makes itself on first run, in /.sys on the SD card.
// =====================================================================
#include "app.h"
#include <math.h>

static const int SI_SQ = 130, SI_GAP = 10, SI_X = 240 - (2 * SI_SQ + SI_GAP) / 2, SI_Y = 46;
static const int SI_CX = 240, SI_CY = SI_Y + SI_SQ + SI_GAP / 2;          // centre of the board
static const uint16_t S_DIM[4] = {RGB(0, 90, 40), RGB(110, 20, 20), RGB(120, 110, 0), RGB(20, 40, 120)};
static const uint16_t S_LIT[4] = {RGB(60, 230, 110), RGB(255, 70, 70), RGB(255, 230, 60), RGB(80, 140, 255)};
static const int S_HZ[4] = {392, 330, 262, 196};

enum SState { S_IDLE, S_SHOW, S_INPUT, S_FAIL };
static SState st;
static uint8_t seq[100];
static int sLen, sPos, sBest, sPad = -1;
static uint32_t sT, sPadT, sGap;
static bool sLit, tonesOK;

static Btn pad(int i) { return {SI_X + (i % 2) * (SI_SQ + SI_GAP), SI_Y + (i / 2) * (SI_SQ + SI_GAP), SI_SQ, SI_SQ}; }

static void drawCenter(const char *t) {
  lcd.fillCircle(SI_CX, SI_CY, 44, C_BG);
  lcd.fillCircle(SI_CX, SI_CY, 40, C_BAR);
  lcd.setFont(F_SMALL);
  lcd.setTextColor(C_TXT, C_BAR);
  lcd.setTextDatum(D_MC);
  lcd.drawString(t, SI_CX, SI_CY);
}

static const char *centerText() {
  switch (st) {
    case S_IDLE:  return "Start";
    case S_SHOW:  return "Watch";
    case S_INPUT: return "Your turn";
    default:      return "Again?";
  }
}

static void drawPad(int i, bool lit) {
  Btn b = pad(i);
  lcd.fillRoundRect(b.x, b.y, b.w, b.h, 14, lit ? S_LIT[i] : S_DIM[i]);
  drawCenter(centerText());                                 // the pad corner covers the centre circle
}

static void sShow() {
  int level = sLen > 0 ? sLen - 1 : 0;
  drawScore("Level " + String(level) + "   Best " + String(sBest));
}

// ---------------- tones ----------------
static void makeTones() {
  tonesOK = false;
  if (!sdOK) return;
  if (!SD_MMC.exists("/.sys")) SD_MMC.mkdir("/.sys");
  const int RATE = 16000, N = 4000;                         // 0.25 s per tone
  for (int i = 0; i < 4; i++) {
    String path = "/.sys/simon" + String(i) + ".wav";
    if (SD_MMC.exists(path)) continue;
    File f = SD_MMC.open(path, FILE_WRITE);
    if (!f) return;
    uint8_t h[44];
    auto w16 = [&](int o, uint16_t v) { h[o] = v & 0xFF; h[o + 1] = v >> 8; };
    auto w32 = [&](int o, uint32_t v) { w16(o, v & 0xFFFF); w16(o + 2, v >> 16); };
    memcpy(h, "RIFF", 4); w32(4, 36 + N * 2); memcpy(h + 8, "WAVEfmt ", 8);
    w32(16, 16); w16(20, 1); w16(22, 1); w32(24, RATE); w32(28, RATE * 2); w16(32, 2); w16(34, 16);
    memcpy(h + 36, "data", 4); w32(40, N * 2);
    f.write(h, 44);
    int16_t buf[256];
    for (int n = 0; n < N; n += 256) {
      for (int j = 0; j < 256; j++) {
        int k = n + j;
        float env = min(1.0f, min(k, N - k) / 300.0f);      // short fade in and out, no clicks
        buf[j] = (int16_t)(9000.0f * env * sinf(6.2832f * S_HZ[i] * k / RATE));
      }
      f.write((uint8_t *)buf, sizeof(buf));
    }
    f.close();
  }
  tonesOK = true;
}

static void tone(int i) {
  if (!tonesOK || playing) return;                          // stay quiet if music is on
  String path = "/.sys/simon" + String(i) + ".wav";
  AUDIO_LOCK();
  audio.connecttoFS(SD_MMC, path.c_str());
  AUDIO_UNLOCK();
}

// ---------------- game ----------------
static void sNewRound() {
  seq[sLen++] = random(4);
  st = S_SHOW; sPos = 0; sLit = false;
  sT = millis(); sGap = 700;                                // short pause before the pattern
  drawCenter(centerText());
  sShow();
}

void simonEnter() {
  drawTop("Simon");
  lcd.fillRect(0, 36, 480, 284, C_BG);
  makeTones();
  sBest = getHigh("hs_simon");
  sLen = 0; sPad = -1; st = S_IDLE;
  for (int i = 0; i < 4; i++) drawPad(i, false);
  sShow();
  lcd.setFont(F_SMALL);
  lcd.setTextColor(C_DIM, C_BG);
  lcd.setTextDatum(D_MC);
  lcd.drawString(playing ? "Pause music" : "", 52, 170);
  lcd.drawString(playing ? "for sound" : "", 52, 190);
}

void simonLoop() {
  uint32_t now = millis();
  if (sPad >= 0 && now - sPadT > 200) { drawPad(sPad, false); sPad = -1; }   // un-light a tapped pad

  if (st == S_IDLE || st == S_FAIL) {
    if (tPressed && ty > 40) { sLen = 0; sNewRound(); }
    return;
  }

  if (st == S_SHOW) {
    uint32_t onT = max(180, 480 - sLen * 18);               // gets faster each level
    if (!sLit && now - sT >= sGap) {
      drawPad(seq[sPos], true);
      tone(seq[sPos]);
      sLit = true; sT = now;
    } else if (sLit && now - sT >= onT) {
      drawPad(seq[sPos], false);
      sLit = false; sT = now; sGap = 120;
      if (++sPos >= sLen) { st = S_INPUT; sPos = 0; drawCenter(centerText()); }
    }
    return;
  }

  // S_INPUT
  if (!tPressed) return;
  int dx = tx - SI_CX, dy = ty - SI_CY;
  if (dx * dx + dy * dy < 44 * 44) return;                  // the centre circle is not a pad
  for (int i = 0; i < 4; i++) {
    if (!inBtn(pad(i))) continue;
    if (sPad >= 0) drawPad(sPad, false);
    drawPad(i, true); tone(i);
    sPad = i; sPadT = now;
    if (i != seq[sPos]) {                                   // wrong pad
      st = S_FAIL;
      if (saveHigh("hs_simon", sLen - 1)) sBest = sLen - 1;
      drawCenter(centerText());
      centerMsg("Oops!", ("Level " + String(sLen - 1) + "  -  tap to try again").c_str());
      return;
    }
    if (++sPos >= sLen) {                                   // whole pattern right
      if (saveHigh("hs_simon", sLen)) sBest = sLen;
      if (sLen >= 100) { st = S_FAIL; centerMsg("You beat Simon!", "Tap to play again"); return; }
      sNewRound();
    }
    return;
  }
}
