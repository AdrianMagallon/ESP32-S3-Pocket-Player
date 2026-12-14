// =====================================================================
//  keyboard.cpp - simple on-screen keyboard (used by Rename)
//  kbOpen() draws it, kbLoop() returns 0 while typing, 1 = Done, -1 = Cancel
// =====================================================================
#include "app.h"

static String kbStr;
static int kbMax = 24;
static const char *KB_ROWS[4] = {"1234567890", "qwertyuiop", "asdfghjkl-", "zxcvbnm_"};
static const int KB_X0 = 10, KB_KW = 46, KB_KH = 46;
static const int KB_Y[4] = {94, 146, 198, 250};
static const Btn KB_DEL = {10 + 8 * 46, 250, 88, 42};
static const Btn KB_CANCEL = {300, 44, 86, 42}, KB_DONE = {390, 44, 86, 42};

static Btn keyBtn(int r, int k) { return {KB_X0 + k * KB_KW, KB_Y[r], KB_KW - 4, KB_KH - 4}; }

static void kbField() {
  lcd.fillRoundRect(10, 44, 284, 42, 6, C_BAR);
  lcd.setFont(F_BIG);
  lcd.setTextColor(C_TXT, C_BAR);
  lcd.setTextDatum(D_ML);
  String t = kbStr + "_";
  if (t.length() > 16) t = "~" + t.substring(t.length() - 15);   // show the end while typing
  lcd.drawString(t.c_str(), 18, 65);
}

void kbOpen(const char *title, const String &text, int maxLen) {
  kbStr = text;
  kbMax = maxLen;
  lcd.fillScreen(C_BG);
  drawTop(title);
  kbField();
  drawBtn(KB_CANCEL, "Cancel", C_BTN, F_SMALL);
  drawBtn(KB_DONE, "Done", C_GREEN, F_SMALL);
  for (int r = 0; r < 4; r++)
    for (int k = 0; KB_ROWS[r][k]; k++) {
      char s[2] = {KB_ROWS[r][k], 0};
      drawBtn(keyBtn(r, k), s, C_BTN);
    }
  drawBtn(KB_DEL, "Del", C_ORANGE, F_SMALL);
}

int kbLoop() {
  if (!tPressed) return 0;
  if (hit(KB_CANCEL)) return -1;
  if (hit(KB_DONE)) return 1;
  if (hit(KB_DEL)) {
    if (kbStr.length()) kbStr = kbStr.substring(0, kbStr.length() - 1);
    kbField();
    return 0;
  }
  for (int r = 0; r < 4; r++)
    for (int k = 0; KB_ROWS[r][k]; k++)
      if (hit(keyBtn(r, k))) {
        if ((int)kbStr.length() < kbMax) {
          char s[2] = {KB_ROWS[r][k], 0};
          kbStr += s;
          kbField();
        }
        return 0;
      }
  return 0;
}

String kbText() { return kbStr; }
