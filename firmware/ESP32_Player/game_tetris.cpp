// =====================================================================
//  game_tetris.cpp - Tetris
// =====================================================================
#include "app.h"

const int T_COLS = 10, T_ROWS = 16, T_C = 17, T_X = 155, T_Y = 44;
const uint16_t T_SHAPE[7][4] = {
  {0x0F00, 0x2222, 0x00F0, 0x4444},   // I
  {0x44C0, 0x8E00, 0x6440, 0x0E20},   // J
  {0x4460, 0x0E80, 0xC440, 0x2E00},   // L
  {0xCC00, 0xCC00, 0xCC00, 0xCC00},   // O
  {0x06C0, 0x8C40, 0x6C00, 0x4620},   // S
  {0x0E40, 0x4C40, 0x4E00, 0x4640},   // T
  {0x0C60, 0x4C80, 0xC600, 0x2640}    // Z
};
const uint16_t T_COL[7] = { RGB(0, 220, 230), RGB(40, 90, 255), RGB(255, 150, 30), RGB(250, 220, 40),
                            RGB(40, 200, 90), RGB(160, 90, 255), RGB(230, 60, 60) };
const Btn T_LEFT = {8, 60, 135, 110}, T_ROT = {8, 190, 135, 110};
const Btn T_RIGHT = {337, 60, 135, 110}, T_DROP = {337, 190, 135, 110};
uint8_t tb[T_ROWS][T_COLS];
int  tP, tR, tPx, tPy, tLines, tScore;
bool tOver;
uint32_t tFall, tHoldT0, tRep;

bool tBit(int p, int r, int i, int j) { return T_SHAPE[p][r] & (0x8000 >> (j * 4 + i)); }

bool tFits(int p, int r, int x, int y) {
  for (int j = 0; j < 4; j++) for (int i = 0; i < 4; i++) {
    if (!tBit(p, r, i, j)) continue;
    int cx = x + i, cy = y + j;
    if (cx < 0 || cx >= T_COLS || cy >= T_ROWS) return false;
    if (cy >= 0 && tb[cy][cx]) return false;
  }
  return true;
}

void tCell(int cx, int cy, uint8_t c) {
  if (cy < 0) return;
  lcd.fillRect(T_X + cx * T_C + 1, T_Y + cy * T_C + 1, T_C - 1, T_C - 1, c ? T_COL[c - 1] : C_BG);
}

void tPiece(bool on) {
  for (int j = 0; j < 4; j++) for (int i = 0; i < 4; i++)
    if (tBit(tP, tR, i, j)) tCell(tPx + i, tPy + j, on ? tP + 1 : 0);
}

void tBoard() {
  for (int y = 0; y < T_ROWS; y++) for (int x = 0; x < T_COLS; x++) tCell(x, y, tb[y][x]);
}

void tShowScore() { drawScore("Lines " + String(tLines) + "   Score " + String(tScore)); }

void tSpawn() {
  tP = random(7); tR = 0; tPx = 3; tPy = -1;
  if (!tFits(tP, tR, tPx, tPy)) {
    tOver = true;
    saveHigh("hs_tetris", tScore);
    centerMsg("Game over", ("Best " + String(getHigh("hs_tetris")) + "  -  tap to play again").c_str());
    return;
  }
  tPiece(true);
}

bool tMove(int dx, int dy, int dr) {
  int nr = (tR + dr) & 3;
  if (!tFits(tP, nr, tPx + dx, tPy + dy)) return false;
  tPiece(false);
  tPx += dx; tPy += dy; tR = nr;
  tPiece(true);
  return true;
}

void tLock() {
  for (int j = 0; j < 4; j++) for (int i = 0; i < 4; i++)
    if (tBit(tP, tR, i, j) && tPy + j >= 0) tb[tPy + j][tPx + i] = tP + 1;
  int n = 0;
  for (int y = T_ROWS - 1; y >= 0; y--) {
    bool full = true;
    for (int x = 0; x < T_COLS; x++) if (!tb[y][x]) { full = false; break; }
    if (!full) continue;
    for (int yy = y; yy > 0; yy--) memcpy(tb[yy], tb[yy - 1], T_COLS);
    memset(tb[0], 0, T_COLS);
    n++; y++;                              // check the same row again
  }
  if (n) {
    static const int pts[5] = {0, 100, 300, 500, 800};
    tLines += n; tScore += pts[n];
    tBoard(); tShowScore();
  }
  tSpawn();
  tFall = millis();
}

void tetrisEnter() {
  drawTop("Tetris");
  lcd.fillRect(0, 36, 480, 284, C_BG);
  lcd.drawRect(T_X - 1, T_Y - 1, T_COLS * T_C + 3, T_ROWS * T_C + 3, C_BTN);
  drawBtn(T_LEFT, "LEFT", C_BTN);
  drawBtn(T_ROT, "ROTATE", C_BTN);
  drawBtn(T_RIGHT, "RIGHT", C_BTN);
  drawBtn(T_DROP, "DROP", C_BTN);
  memset(tb, 0, sizeof(tb));
  tLines = tScore = 0; tOver = false;
  tShowScore();
  tSpawn();
  tFall = millis();
}

void tetrisLoop() {
  if (tOver) { if (tPressed && ty > 40) tetrisEnter(); return; }
  uint32_t now = millis();
  if (tPressed) {
    tHoldT0 = now; tRep = now;
    if (inBtn(T_LEFT)) tMove(-1, 0, 0);
    else if (inBtn(T_RIGHT)) tMove(1, 0, 0);
    else if (inBtn(T_ROT)) tMove(0, 0, 1);
    else if (inBtn(T_DROP)) { while (tMove(0, 1, 0)) {} tLock(); return; }
  } else if (tDown && now - tHoldT0 > 170 && now - tRep > 55) {   // auto-repeat
    tRep = now;
    if (inBtn(T_LEFT)) tMove(-1, 0, 0);
    else if (inBtn(T_RIGHT)) tMove(1, 0, 0);
  }
  uint32_t interval = (uint32_t)max(80, 450 - tLines * 20);
  if (now - tFall >= interval) {
    tFall = now;
    if (!tMove(0, 1, 0)) tLock();
  }
}
