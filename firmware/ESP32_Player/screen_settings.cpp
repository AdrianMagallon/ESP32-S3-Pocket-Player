// =====================================================================
//  screen_settings.cpp - volume, brightness, auto sleep
// =====================================================================
#include "app.h"

const Btn S_VM = {250, 50, 60, 50}, S_VP = {410, 50, 60, 50};
const Btn S_BM = {250, 115, 60, 50}, S_BP = {410, 115, 60, 50};
const Btn S_SM = {250, 180, 60, 50}, S_SP = {410, 180, 60, 50};

void settingsValues() {
  lcd.setFont(F_BIG);
  lcd.setTextColor(C_TXT, C_BG);
  lcd.setTextDatum(D_MC);
  lcd.fillRect(312, 50, 96, 180, C_BG);
  lcd.drawString(String(volume).c_str(), 360, 75);
  lcd.drawString((String(bright * 100 / 255) + "%").c_str(), 360, 140);
  lcd.drawString(SLEEP_MIN[sleepIdx] ? (String(SLEEP_MIN[sleepIdx]) + " min").c_str() : "Off", 360, 205);
}

void settingsEnter() {
  drawTop("Settings");
  lcd.setFont(F_BIG);
  lcd.setTextColor(C_TXT, C_BG);
  lcd.setTextDatum(D_ML);
  lcd.drawString("Volume", 16, 75);
  lcd.drawString("Brightness", 16, 140);
  lcd.drawString("Auto sleep", 16, 205);
  drawBtn(S_VM, "-", C_BTN); drawBtn(S_VP, "+", C_BTN);
  drawBtn(S_BM, "-", C_BTN); drawBtn(S_BP, "+", C_BTN);
  drawBtn(S_SM, "-", C_BTN); drawBtn(S_SP, "+", C_BTN);
  settingsValues();
  lcd.setFont(F_SMALL);
  lcd.setTextColor(C_DIM, C_BG);
  lcd.setTextDatum(D_ML);
  String info = String("SD: ") + (sdOK ? "OK" : "not found") + "   Songs: " + String(tracks.size()) +
                "   Codec: " + (codecOK ? "OK" : "not found") + "   Battery: " + String(batV, 2) + " V (" + String(batPct) + "%)";
  lcd.drawString(info.c_str(), 16, 262);
  lcd.drawString("Auto sleep only counts while no music is playing.", 16, 290);
}

void settingsLoop() {
  bool ch = true;
  if (hit(S_VM)) volume = max(0, volume - 1);
  else if (hit(S_VP)) volume = min(21, volume + 1);
  else if (hit(S_BM)) bright = max(20, bright - 25);
  else if (hit(S_BP)) bright = min(255, bright + 25);
  else if (hit(S_SM)) sleepIdx = max(0, sleepIdx - 1);
  else if (hit(S_SP)) sleepIdx = min(3, sleepIdx + 1);
  else ch = false;
  if (!ch) return;
  AUDIO_LOCK();
  audio.setVolume(volume);
  AUDIO_UNLOCK();
  lcd.setBrightness(bright);
  prefs.putInt("vol", volume);
  prefs.putInt("bright", bright);
  prefs.putInt("sleep", sleepIdx);
  settingsValues();
}
