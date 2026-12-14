// =====================================================================
//  app.h - everything the modules share (include this in every .cpp)
// =====================================================================
#pragma once
#include <Arduino.h>
#include <Wire.h>
#include <vector>
#include <algorithm>
#include <FS.h>
#include <SD_MMC.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include "Audio.h"
#include "config.h"
#include "display.h"

enum Screen { SCR_HOME, SCR_MUSIC, SCR_GAMES, SCR_SNAKE, SCR_PONG, SCR_TETRIS, SCR_BREAKOUT, SCR_FLAP, SCR_2048, SCR_MINES, SCR_SIMON, SCR_RECORDER, SCR_SETTINGS, SCR_UPLOAD };

// ---------------- app.cpp ----------------
extern Screen screen;
extern Preferences prefs;
extern int  volume, bright, sleepIdx;
extern bool sdOK;
extern uint32_t lastActivity, lastBat;
void go(Screen s);
int  getHigh(const char *key);                 // saved high score
bool saveHigh(const char *key, int score);     // true if it is a new best

// ---------------- touch.cpp ----------------
extern int  tx, ty;
extern bool tDown, tPressed;
void touchReset();
void pollTouch();
bool inBtn(const Btn &b);
bool hit(const Btn &b);
bool held(const Btn &b);

// ---------------- codec.cpp ----------------
extern bool codecOK;
void codecInit();
void codecSleep();
void codecMicGain(int g);                      // 0..7 = 0..42 dB

// ---------------- player.cpp ----------------
extern Audio audio;
extern SemaphoreHandle_t audioMux;
#define AUDIO_LOCK()   xSemaphoreTake(audioMux, portMAX_DELAY)
#define AUDIO_UNLOCK() xSemaphoreGive(audioMux)
extern std::vector<String> tracks;        // songs in the open playlist
extern std::vector<String> playlists;     // sub-folders of /music
extern String plDir;
extern int  curPl, curTrack;
extern bool shuffleOn, repeatOne, playing, paused;
void audioTask(void *);
bool isAudio(String n);
void scanPlaylists();
void scanTracks();
void loadPlaylist(int i);
int  stepTrack(int dir);
void playTrack(int i);
void stopMusic();
void togglePause();
bool playerService();
void restoreLast();                            // reopen the last playlist / song after a restart

// ---------------- battery.cpp ----------------
extern float batV;
extern int   batPct;
int  voltsToPercent(float v);
void readBattery();

// ---------------- power.cpp ----------------
void pollBoot();
void screenService();                          // backlight off when idle, touch to wake
void goSleep();

// ---------------- screens and games ----------------
void homeEnter();      void homeLoop();
void musicEnter();     void musicLoop(bool trackChanged);
void gamesEnter();     void gamesLoop();
void snakeEnter();     void snakeLoop();
void pongEnter();      void pongLoop();
void tetrisEnter();    void tetrisLoop();
void breakoutEnter();  void breakoutLoop();
void flapEnter();      void flapLoop();
void g2048Enter();     void g2048Loop();
void minesEnter();     void minesLoop();
void simonEnter();     void simonLoop();
void settingsEnter();  void settingsLoop();
void uploadEnter();    void uploadLoop();    void uploadLeave();
void recorderEnter();  void recorderLoop();
void recorderStop();                           // stops and saves a recording if one is running
bool recorderBusy();

// ---------------- keyboard.cpp ----------------
void   kbOpen(const char *title, const String &text, int maxLen);
int    kbLoop();                               // 0 typing, 1 Done, -1 Cancel
String kbText();
