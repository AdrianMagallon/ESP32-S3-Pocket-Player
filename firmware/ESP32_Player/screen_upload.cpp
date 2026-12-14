// =====================================================================
//  screen_upload.cpp - WiFi upload (the board makes its own WiFi network)
// =====================================================================
#include "app.h"

static WebServer server(80);
static File upFile;
static int  upCount = 0;
static String upLast = "";
static bool upDirty = false;

void webRoot() {
  String h = F("<!DOCTYPE html><html><head><meta name='viewport' content='width=device-width,initial-scale=1'>"
               "<title>ESP32 Player</title></head><body style='font-family:sans-serif;max-width:600px;margin:20px auto'>"
               "<h2>ESP32 Player upload</h2>"
               "<form method='POST' action='/upload' enctype='multipart/form-data' "
               "onsubmit=\"this.action='/upload?pl='+encodeURIComponent(document.getElementById('pl').value)\">"
               "<input id='pl' placeholder='Playlist name (optional)'><br><br>"
               "<input type='file' name='f' multiple><br><br><input type='submit' value='Upload'></form>"
               "<p>Audio files (.mp3 .wav .m4a .aac .flac) go to /music, or to /music/&lt;playlist&gt; "
               "if you type a playlist name.</p><h3>Songs in Main</h3><ul>");
  File dir = SD_MMC.open("/music");
  if (dir) {
    for (File f = dir.openNextFile(); f; f = dir.openNextFile()) {
      String n = f.name();
      int s = n.lastIndexOf('/');
      if (s >= 0) n = n.substring(s + 1);
      if (!f.isDirectory() && !n.startsWith("."))
        h += "<li>" + n + " (" + String((unsigned long)(f.size() / 1024)) + " kB) <a href='/del?n=" + n + "'>delete</a></li>";
      f.close();
    }
    dir.close();
  }
  h += F("</ul></body></html>");
  server.send(200, "text/html", h);
}

void webUpload() {
  HTTPUpload &up = server.upload();
  if (up.status == UPLOAD_FILE_START) {
    String n = up.filename;
    int s = n.lastIndexOf('/');
    if (s >= 0) n = n.substring(s + 1);
    String path = "/";
    if (isAudio(n)) {
      path = "/music/";
      String pl = server.arg("pl");               // playlist name from the web form
      pl.trim();
      pl.replace("/", "");
      pl.replace("..", "");
      if (pl.length()) {
        String d = "/music/" + pl;
        if (!SD_MMC.exists(d)) SD_MMC.mkdir(d);
        path = d + "/";
      }
    }
    path += n;
    upLast = n;
    upFile = SD_MMC.open(path, FILE_WRITE);
  } else if (up.status == UPLOAD_FILE_WRITE) {
    if (upFile) upFile.write(up.buf, up.currentSize);
    lastActivity = millis();
  } else if (up.status == UPLOAD_FILE_END) {
    if (upFile) { upFile.close(); upCount++; }
    upDirty = true;
  } else if (up.status == UPLOAD_FILE_ABORTED) {
    if (upFile) upFile.close();
  }
}

void webDelete() {
  String n = server.arg("n");
  if (n.length() && n.indexOf('/') < 0) SD_MMC.remove("/music/" + n);
  server.sendHeader("Location", "/");
  server.send(303);
}

void uploadStatus() {
  lcd.fillRect(0, 230, 480, 60, C_BG);
  lcd.setFont(F_SMALL);
  lcd.setTextColor(C_GREEN, C_BG);
  lcd.setTextDatum(D_ML);
  lcd.drawString(("Files received: " + String(upCount)).c_str(), 16, 245);
  String n = upLast;
  if (n.length() > 48) n = n.substring(0, 47) + "~";
  if (n.length()) lcd.drawString(("Last: " + n).c_str(), 16, 270);
}

void uploadEnter() {
  stopMusic();
  drawTop("Upload");
  lcd.setFont(F_BIG);
  lcd.setTextColor(C_TXT, C_BG);
  lcd.setTextDatum(D_ML);
  if (!sdOK) { lcd.drawString("No SD card found", 16, 80); return; }
  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASS);
  static bool routesSet = false;
  if (!routesSet) {                                  // web pages: list, upload, delete
    routesSet = true;
    server.on("/", HTTP_GET, webRoot);
    server.on("/upload", HTTP_POST, []() { server.sendHeader("Location", "/"); server.send(303); }, webUpload);
    server.on("/del", HTTP_GET, webDelete);
  }
  server.begin();
  upCount = 0; upLast = "";
  lcd.drawString("1. Join WiFi:  " AP_SSID, 16, 70);
  lcd.drawString("    Password:  " AP_PASS, 16, 105);
  lcd.drawString(("2. Open  http://" + WiFi.softAPIP().toString()).c_str(), 16, 150);
  lcd.drawString("3. Pick files, press Upload", 16, 195);
  uploadStatus();
}

void uploadLeave() {
  if (!sdOK) return;
  server.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_OFF);
  scanPlaylists();
  loadPlaylist(0);
}

void uploadLoop() {
  if (!sdOK) return;
  server.handleClient();
  if (upDirty) { upDirty = false; uploadStatus(); }
}
