// =====================================================================
//  screen_music.cpp - music screen (songs / playlists, shuffle, repeat one)
// =====================================================================
#include "app.h"

static int  mPage = 0;
static bool mShowLists = false;
static uint32_t mLastUi = 0;

const int M_ROWS = 6, M_ROWH = 35, M_Y0 = 40;
const Btn M_UP = {416, 42, 60, 48}, M_DN = {416, 94, 60, 48};
const Btn M_SHUF = {416, 146, 60, 48}, M_REP = {416, 198, 60, 48};
const Btn M_LISTS = {296, 2, 108, 32};
const Btn M_PREV = {6, 258, 64, 56}, M_PLAY = {76, 258, 64, 56}, M_NEXT = {146, 258, 64, 56};
const Btn M_VDN = {372, 258, 50, 56}, M_VUP = {426, 258, 50, 56};      // volume - / +

int mCount() { return mShowLists ? (int)playlists.size() + 1 : (int)tracks.size(); }

void musicDrawTop() {
  String t = (curPl == 0) ? String("Main") : playlists[curPl - 1];
  if (t.length() > 13) t = t.substring(0, 12) + "~";
  drawTop(mShowLists ? "Playlists" : t.c_str());
  drawBtn(M_LISTS, mShowLists ? "Songs" : "Playlists", C_BTN, F_SMALL);
}

void musicDrawModes() {
  drawBtn(M_SHUF, "Shuffle", shuffleOn ? C_GREEN : C_BTN, F_SMALL);
  drawBtn(M_REP, "Repeat 1", repeatOne ? C_GREEN : C_BTN, F_SMALL);
}

void musicDrawList() {
  lcd.fillRect(0, M_Y0, 412, M_ROWS * M_ROWH, C_BG);
  lcd.setFont(F_SMALL);
  lcd.setTextDatum(D_ML);
  if (!mShowLists && tracks.empty()) {
    lcd.setTextColor(C_DIM, C_BG);
    lcd.drawString(sdOK ? "No songs in this playlist." : "No SD card found", 12, M_Y0 + 20);
    lcd.drawString("Put MP3 files in /music (folders = playlists) or use Upload.", 12, M_Y0 + 44);
    return;
  }
  for (int r = 0; r < M_ROWS; r++) {
    int i = mPage * M_ROWS + r;
    if (i >= mCount()) break;
    int y = M_Y0 + r * M_ROWH;
    bool sel = mShowLists ? (i == curPl) : (i == curTrack);
    uint16_t bg = sel ? C_BLUE : C_BG;
    lcd.fillRect(0, y, 412, M_ROWH - 1, bg);
    lcd.setTextColor(C_TXT, bg);
    String n = mShowLists ? (i == 0 ? String("Main  (songs directly in /music)") : playlists[i - 1]) : tracks[i];
    if (n.length() > 46) n = n.substring(0, 45) + "~";
    lcd.drawString(n.c_str(), 10, y + M_ROWH / 2);
  }
}

void musicDrawBar() {
  drawBtn(M_PLAY, (playing && !paused) ? "||" : ">", C_BLUE);
  lcd.fillRect(218, 256, 150, 64, C_BG);
  lcd.setFont(F_SMALL);
  lcd.setTextDatum(D_TL);
  lcd.setTextColor(C_TXT, C_BG);
  String n = (curTrack >= 0 && curTrack < (int)tracks.size()) ? tracks[curTrack]
             : String(playing ? "Playing (other playlist)" : "Nothing playing");
  if (n.length() > 19) n = n.substring(0, 18) + "~";
  lcd.drawString(n.c_str(), 222, 262);
  if (playing) {
    AUDIO_LOCK();
    uint32_t cur = audio.getAudioCurrentTime();
    uint32_t dur = audio.getAudioFileDuration();
    AUDIO_UNLOCK();
    char buf[32];
    snprintf(buf, sizeof(buf), "%lu:%02lu / %lu:%02lu",
             (unsigned long)(cur / 60), (unsigned long)(cur % 60),
             (unsigned long)(dur / 60), (unsigned long)(dur % 60));
    lcd.setTextColor(C_DIM, C_BG);
    lcd.drawString(buf, 222, 290);
  }
  lcd.setTextColor(C_TXT, C_BG);                   // current volume, 0..21
  lcd.setTextDatum(D_MR);
  lcd.drawString(("Vol " + String(volume)).c_str(), 364, 298);
}

void musicEnter() {
  mShowLists = false;
  mPage = (curTrack >= 0) ? curTrack / M_ROWS : 0;
  musicDrawTop();
  drawBtn(M_UP, "^", C_BTN);
  drawBtn(M_DN, "v", C_BTN);
  musicDrawModes();
  lcd.drawFastHLine(0, 252, 480, C_BTN);
  drawBtn(M_PREV, "|<", C_BTN);
  drawBtn(M_NEXT, ">|", C_BTN);
  drawBtn(M_VDN, "-", C_BTN);
  drawBtn(M_VUP, "+", C_BTN);
  musicDrawList();
  musicDrawBar();
}

void musicLoop(bool trackChanged) {
  int pages = max(1, (mCount() + M_ROWS - 1) / M_ROWS);
  bool redraw = trackChanged;
  if (hit(M_LISTS)) {
    mShowLists = !mShowLists;
    mPage = (!mShowLists && curTrack >= 0) ? curTrack / M_ROWS : 0;
    musicDrawTop();
    redraw = true;
  }
  else if (hit(M_UP) && mPage > 0) { mPage--; redraw = true; }
  else if (hit(M_DN) && mPage < pages - 1) { mPage++; redraw = true; }
  else if (hit(M_SHUF)) { shuffleOn = !shuffleOn; prefs.putBool("shuf", shuffleOn); musicDrawModes(); }
  else if (hit(M_REP)) { repeatOne = !repeatOne; prefs.putBool("rep1", repeatOne); musicDrawModes(); }
  else if (hit(M_PREV)) { playTrack(stepTrack(-1)); redraw = true; }
  else if (hit(M_NEXT)) { playTrack(stepTrack(1)); redraw = true; }
  else if (hit(M_PLAY)) { togglePause(); redraw = true; }
  else if (hit(M_VDN) || hit(M_VUP)) {
    volume = constrain(volume + (hit(M_VUP) ? 1 : -1), 0, 21);
    AUDIO_LOCK();
    audio.setVolume(volume);
    AUDIO_UNLOCK();
    prefs.putInt("vol", volume);
    musicDrawBar();
    mLastUi = millis();
  }
  else if (tPressed && tx < 412 && ty >= M_Y0 && ty < M_Y0 + M_ROWS * M_ROWH) {
    int i = mPage * M_ROWS + (ty - M_Y0) / M_ROWH;
    if (i < mCount()) {
      if (mShowLists) { loadPlaylist(i); mShowLists = false; mPage = 0; musicDrawTop(); }
      else playTrack(i);
      redraw = true;
    }
  }
  if (redraw) { musicDrawList(); musicDrawBar(); mLastUi = millis(); }
  else if (millis() - mLastUi > 1000) { musicDrawBar(); mLastUi = millis(); }
}
