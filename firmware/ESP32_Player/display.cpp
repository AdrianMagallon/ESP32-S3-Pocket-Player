// =====================================================================
//  display.cpp - the screen object and shared drawing helpers
// =====================================================================
#include "app.h"

LGFX lcd;

void drawBtn(const Btn &b, const char *label, uint16_t col, const lgfx::IFont *font) {
  lcd.fillRoundRect(b.x, b.y, b.w, b.h, 8, col);
  lcd.setFont(font);
  lcd.setTextColor(C_TXT, col);
  lcd.setTextDatum(D_MC);
  lcd.drawString(label, b.x + b.w / 2, b.y + b.h / 2);
}

void drawBattery() {                       // battery icon + percent, top-right corner
  lcd.fillRect(410, 0, 70, 36, C_BAR);
  if (batV < 1.0f) return;                 // no battery / no reading
  uint16_t col = batPct > 30 ? C_GREEN : (batPct > 15 ? C_ORANGE : C_RED);
  lcd.drawRect(414, 11, 26, 14, C_TXT);    // body
  lcd.fillRect(440, 15, 3, 6, C_TXT);      // tip
  int w = (22 * batPct + 50) / 100;        // fill width 0..22 px
  if (w > 0) lcd.fillRect(416, 13, w, 10, col);
  char buf[8];
  snprintf(buf, sizeof(buf), "%d%%", batPct);
  lcd.setFont(F_SMALL);
  lcd.setTextColor(C_TXT, C_BAR);
  lcd.setTextDatum(D_MR);
  lcd.drawString(buf, 478, 18);
}

void drawTop(const char *title) {
  lcd.fillRect(0, 0, 480, 36, C_BAR);
  lcd.setTextColor(C_TXT, C_BAR);
  lcd.setTextDatum(D_ML);
  lcd.setFont(F_BIG);
  if (screen != SCR_HOME) {
    lcd.drawString("<", 20, 18);
    lcd.drawString(title, 66, 18);
  } else {
    lcd.drawString(title, 14, 18);
  }
  drawBattery();
}

void drawScore(const String &s) {            // right part of the top bar
  lcd.fillRect(200, 0, 208, 36, C_BAR);
  lcd.setFont(F_SMALL);
  lcd.setTextColor(C_TXT, C_BAR);
  lcd.setTextDatum(D_MR);
  lcd.drawString(s.c_str(), 404, 18);
}

void centerMsg(const char *a, const char *b) {
  lcd.fillRoundRect(90, 120, 300, 90, 10, C_BAR);
  lcd.setTextColor(C_TXT, C_BAR);
  lcd.setTextDatum(D_MC);
  lcd.setFont(F_BIG);
  lcd.drawString(a, 240, 150);
  lcd.setFont(F_SMALL);
  lcd.drawString(b, 240, 186);
}
