// =====================================================================
//  screen_home.cpp - home screen (5 tiles with simple drawn icons)
// =====================================================================
#include "app.h"
#include <math.h>

static const Btn H_MUSIC = {15, 44, 140, 128}, H_GAMES = {170, 44, 140, 128}, H_REC = {325, 44, 140, 128};
static const Btn H_SET   = {92, 182, 140, 110}, H_UP   = {247, 182, 140, 110};

static void iconMusic(int cx, int cy, uint16_t bg) {
  lcd.fillCircle(cx - 8, cy + 12, 8, C_TXT);
  lcd.fillRect(cx - 1, cy - 16, 4, 28, C_TXT);
  lcd.fillTriangle(cx + 3, cy - 16, cx + 3, cy - 6, cx + 15, cy - 3, C_TXT);
}

static void iconGames(int cx, int cy, uint16_t bg) {
  lcd.fillRoundRect(cx - 24, cy - 13, 48, 26, 11, C_TXT);
  lcd.fillRect(cx - 16, cy - 2, 12, 4, bg);           // d-pad
  lcd.fillRect(cx - 12, cy - 6, 4, 12, bg);
  lcd.fillCircle(cx + 10, cy - 3, 3, bg);             // buttons
  lcd.fillCircle(cx + 16, cy + 3, 3, bg);
}

static void iconMic(int cx, int cy, uint16_t bg) {
  lcd.fillRoundRect(cx - 7, cy - 19, 14, 24, 7, C_TXT);
  lcd.fillArc(cx, cy - 4, 11, 13, 0, 180, C_TXT);     // holder
  lcd.fillRect(cx - 1, cy + 9, 3, 8, C_TXT);
  lcd.fillRect(cx - 9, cy + 16, 19, 3, C_TXT);
}

static void iconGear(int cx, int cy, uint16_t bg) {
  for (int k = 0; k < 8; k++) {
    float a = k * 0.7854f;
    lcd.fillCircle(cx + (int)(15 * cosf(a)), cy + (int)(15 * sinf(a)), 4, C_TXT);
  }
  lcd.fillCircle(cx, cy, 13, C_TXT);
  lcd.fillCircle(cx, cy, 5, bg);
}

static void iconUpload(int cx, int cy, uint16_t bg) {
  lcd.fillTriangle(cx, cy - 18, cx - 13, cy - 4, cx + 13, cy - 4, C_TXT);
  lcd.fillRect(cx - 3, cy - 5, 7, 16, C_TXT);
  lcd.fillRect(cx - 15, cy + 14, 31, 4, C_TXT);
}

static void tile(const Btn &b, const char *label, uint16_t col, void (*icon)(int, int, uint16_t)) {
  lcd.fillRoundRect(b.x, b.y, b.w, b.h, 10, col);
  icon(b.x + b.w / 2, b.y + b.h / 2 - 14, col);
  lcd.setFont(F_BIG);
  lcd.setTextColor(C_TXT, col);
  lcd.setTextDatum(D_MC);
  lcd.drawString(label, b.x + b.w / 2, b.y + b.h - 22);
}

void homeEnter() {
  drawTop("ESP32 Player");
  tile(H_MUSIC, "Music", C_BLUE, iconMusic);
  tile(H_GAMES, "Games", C_GREEN, iconGames);
  tile(H_REC, "Recorder", C_RED, iconMic);
  tile(H_SET, "Settings", C_ORANGE, iconGear);
  tile(H_UP, "Upload", C_PURPLE, iconUpload);
  lcd.setFont(F_SMALL);
  lcd.setTextColor(C_DIM, C_BG);
  lcd.setTextDatum(D_MC);
  lcd.drawString("BOOT: tap = play/pause   hold 2 s = sleep", 240, 308);
}

void homeLoop() {
  if (hit(H_MUSIC)) go(SCR_MUSIC);
  else if (hit(H_GAMES)) go(SCR_GAMES);
  else if (hit(H_REC)) go(SCR_RECORDER);
  else if (hit(H_SET)) go(SCR_SETTINGS);
  else if (hit(H_UP)) go(SCR_UPLOAD);
}
