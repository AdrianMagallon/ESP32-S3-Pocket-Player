// =====================================================================
//  player.cpp - songs, playlists, shuffle / repeat, playback
// =====================================================================
#include "app.h"

Audio audio;
SemaphoreHandle_t audioMux;
std::vector<String> tracks;
std::vector<String> playlists;
String plDir = "/music";                  // folder of the open playlist
int  curPl = 0;                           // 0 = Main (/music), 1.. = playlists[curPl-1]
int  curTrack = -1;
bool shuffleOn = false, repeatOne = false;
bool playing = false, paused = false;
static uint32_t trackStartMs = 0;

void audioTask(void *) {
  for (;;) {
    AUDIO_LOCK();
    audio.loop();
    AUDIO_UNLOCK();
    vTaskDelay(1);
  }
}

bool isAudio(String n) {
  n.toLowerCase();
  return n.endsWith(".mp3") || n.endsWith(".wav") || n.endsWith(".m4a") ||
         n.endsWith(".aac") || n.endsWith(".flac");
}

void scanPlaylists() {                    // every folder inside /music is a playlist
  String keep = (curPl > 0 && curPl <= (int)playlists.size()) ? playlists[curPl - 1] : String("");
  playlists.clear();
  if (!sdOK) return;
  if (!SD_MMC.exists("/music")) SD_MMC.mkdir("/music");
  File dir = SD_MMC.open("/music");
  if (!dir) return;
  for (File f = dir.openNextFile(); f; f = dir.openNextFile()) {
    if (f.isDirectory()) {
      String n = f.name();
      int s = n.lastIndexOf('/');
      if (s >= 0) n = n.substring(s + 1);
      if (!n.startsWith(".") && playlists.size() < 50) playlists.push_back(n);
    }
    f.close();
  }
  dir.close();
  std::sort(playlists.begin(), playlists.end(), [](const String &a, const String &b) { return a < b; });
  curPl = 0;                              // folders may have been added or removed: find the open one again
  for (int k = 0; k < (int)playlists.size(); k++) if (keep.length() && playlists[k] == keep) curPl = k + 1;
}

void scanTracks() {
  tracks.clear();
  if (!sdOK) return;
  if (!SD_MMC.exists("/music")) SD_MMC.mkdir("/music");
  File dir = SD_MMC.open(plDir);
  if (!dir) return;
  for (File f = dir.openNextFile(); f; f = dir.openNextFile()) {
    if (!f.isDirectory()) {
      String n = f.name();
      int s = n.lastIndexOf('/');
      if (s >= 0) n = n.substring(s + 1);
      if (!n.startsWith(".") && isAudio(n)) tracks.push_back(n);
    }
    f.close();
    if ((int)tracks.size() >= MAX_TRACKS) break;
  }
  dir.close();
  std::sort(tracks.begin(), tracks.end(), [](const String &a, const String &b) { return a < b; });
  if (curTrack >= (int)tracks.size()) curTrack = -1;
}

void playTrack(int i) {
  if (tracks.empty()) return;
  int n = tracks.size();
  i = ((i % n) + n) % n;
  String p = plDir + "/";
  p += tracks[i];
  AUDIO_LOCK();
  bool ok = audio.connecttoFS(SD_MMC, p.c_str());
  AUDIO_UNLOCK();
  static bool codecRestarted = false;      // set the codec up again once real audio clocks are running
  if (ok && !codecRestarted) { codecRestarted = true; delay(50); codecInit(); }
  Serial.printf("Play %s -> %s\n", p.c_str(), ok ? "ok" : "FAILED to open");
  curTrack = i;
  prefs.putString("lastPl", curPl > 0 ? playlists[curPl - 1] : String(""));   // remember for next start
  prefs.putInt("lastTr", i);
  playing = ok;
  paused = false;
  trackStartMs = millis();
}

void loadPlaylist(int i) {                // 0 = Main, 1.. = folder
  curPl = (i >= 0 && i <= (int)playlists.size()) ? i : 0;
  plDir = "/music";
  if (curPl > 0) plDir += "/" + playlists[curPl - 1];
  scanTracks();
  curTrack = -1;                          // the song that is playing finishes, then this list starts
}

int stepTrack(int dir) {                  // which song comes next
  int n = tracks.size();
  if (n == 0) return 0;
  if (shuffleOn && n > 1) {
    int r;
    do { r = random(n); } while (r == curTrack);
    return r;
  }
  return curTrack + dir;
}

void restoreLast() {
  String pl = prefs.getString("lastPl", "");
  int idx = 0;
  for (int i = 0; i < (int)playlists.size(); i++) if (playlists[i] == pl) idx = i + 1;
  loadPlaylist(idx);
  int t = prefs.getInt("lastTr", -1);
  if (t >= 0 && t < (int)tracks.size()) curTrack = t;      // Play starts this song again
}

void stopMusic() {
  AUDIO_LOCK();
  audio.stopSong();
  AUDIO_UNLOCK();
  playing = false;
  paused = false;
}

void togglePause() {
  if (!playing) { playTrack(curTrack < 0 ? 0 : curTrack); return; }
  AUDIO_LOCK();
  audio.pauseResume();
  AUDIO_UNLOCK();
  paused = !paused;
}

// auto-advance when a song ends (runs on every screen, so music keeps going in games)
bool playerService() {
  if (!playing || paused || millis() - trackStartMs < 2000) return false;
  AUDIO_LOCK();
  bool running = audio.isRunning();
  AUDIO_UNLOCK();
  if (running) return false;
  playTrack((repeatOne && curTrack >= 0) ? curTrack : stepTrack(1));
  return true;
}
