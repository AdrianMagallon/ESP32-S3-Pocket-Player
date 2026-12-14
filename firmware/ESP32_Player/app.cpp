// =====================================================================
//  app.cpp - shared app state and screen switching
// =====================================================================
#include "app.h"

Screen screen = SCR_HOME;
Preferences prefs;
int  volume = 12;                         // 0..21
int  bright = 200;                        // 20..255
int  sleepIdx = 0;                        // index into SLEEP_MIN
bool sdOK = false;
uint32_t lastActivity = 0, lastBat = 0;

int getHigh(const char *key) { return prefs.getInt(key, 0); }

bool saveHigh(const char *key, int score) {
  if (score <= getHigh(key)) return false;
  prefs.putInt(key, score);
  return true;
}

void go(Screen s) {
  if (screen == SCR_UPLOAD && s != SCR_UPLOAD) uploadLeave();
  if (screen == SCR_RECORDER && s != SCR_RECORDER) recorderStop();
  screen = s;
  lcd.fillScreen(C_BG);
  switch (s) {
    case SCR_HOME:     homeEnter(); break;
    case SCR_MUSIC:    musicEnter(); break;
    case SCR_GAMES:    gamesEnter(); break;
    case SCR_SNAKE:    snakeEnter(); break;
    case SCR_PONG:     pongEnter(); break;
    case SCR_TETRIS:   tetrisEnter(); break;
    case SCR_BREAKOUT: breakoutEnter(); break;
    case SCR_FLAP:     flapEnter(); break;
    case SCR_2048:     g2048Enter(); break;
    case SCR_MINES:    minesEnter(); break;
    case SCR_SIMON:    simonEnter(); break;
    case SCR_RECORDER: recorderEnter(); break;
    case SCR_SETTINGS: settingsEnter(); break;
    case SCR_UPLOAD:   uploadEnter(); break;
  }
}
