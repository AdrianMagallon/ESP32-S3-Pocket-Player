// =====================================================================
//  game_mines.cpp - Minesweeper (12 x 8, 15 mines)
//  "Dig" mode opens cells, "Flag" mode marks mines. First tap is always safe.
// =====================================================================
#include "app.h"

static const int MN_COLS = 12, MN_ROWS = 8, MN_SIZE = 34, MN_X = 2, MN_Y = 42, MN_MINES = 15;
static uint8_t mine[MN_ROWS][MN_COLS], adj[MN_ROWS][MN_COLS], cst[MN_ROWS][MN_COLS];       // cst: 0 hidden, 1 open, 2 flag
static bool placed, mOver, flagMode;
static int opened, flags, mBest;
static uint32_t mT0, mSecs, mLastShow;
static const Btn M_MODE = {414, 46, 62, 120}, M_NEW = {414, 176, 62, 70};
static const uint16_t NUMCOL[9] = {0, RGB(80, 140, 255), RGB(40, 200, 90), RGB(230, 60, 60), RGB(160, 90, 255),
                                   RGB(255, 150, 30), RGB(0, 200, 210), RGB(255, 255, 255), RGB(150, 155, 165)};

static String mmss(uint32_t s) {
  char b[12];
  snprintf(b, sizeof(b), "%lu:%02lu", (unsigned long)(s / 60), (unsigned long)(s % 60));
  return String(b);
}

static void mShow() {
  drawScore("Mines " + String(MN_MINES - flags) + "   " + mmss(mSecs) + "   Best " + (mBest ? mmss(mBest) : String("--")));
}

static void mCell(int r, int c) {
  int x = MN_X + c * MN_SIZE, y = MN_Y + r * MN_SIZE;
  if (cst[r][c] == 1) {
    lcd.fillRect(x + 1, y + 1, MN_SIZE - 2, MN_SIZE - 2, mine[r][c] ? C_RED : C_BAR);
    if (mine[r][c]) {
      lcd.fillCircle(x + MN_SIZE / 2, y + MN_SIZE / 2, 9, C_BG);
    } else if (adj[r][c]) {
      lcd.setFont(F_BIG);
      lcd.setTextColor(NUMCOL[adj[r][c]], C_BAR);
      lcd.setTextDatum(D_MC);
      lcd.drawString(String((int)adj[r][c]).c_str(), x + MN_SIZE / 2, y + MN_SIZE / 2 + 1);
    }
  } else {
    lcd.fillRoundRect(x + 1, y + 1, MN_SIZE - 2, MN_SIZE - 2, 4, C_BTN);
    if (cst[r][c] == 2) {                                   // flag
      lcd.fillRect(x + 11, y + 7, 3, 20, C_TXT);
      lcd.fillTriangle(x + 14, y + 7, x + 14, y + 17, x + 25, y + 12, C_RED);
    }
  }
}

static void mDrawAll() { for (int r = 0; r < MN_ROWS; r++) for (int c = 0; c < MN_COLS; c++) mCell(r, c); }

static void mDrawMode() {
  drawBtn(M_MODE, flagMode ? "Flag" : "Dig", flagMode ? C_RED : C_BLUE, F_SMALL);
  drawBtn(M_NEW, "New", C_BTN, F_SMALL);
}

static void mPlace(int r0, int c0) {
  int n = 0;
  while (n < MN_MINES) {
    int r = random(MN_ROWS), c = random(MN_COLS);
    if (mine[r][c] || (abs(r - r0) <= 1 && abs(c - c0) <= 1)) continue;   // keep the first tap area clear
    mine[r][c] = 1;
    n++;
  }
  for (int r = 0; r < MN_ROWS; r++)
    for (int c = 0; c < MN_COLS; c++) {
      int k = 0;
      for (int dr = -1; dr <= 1; dr++)
        for (int dc = -1; dc <= 1; dc++) {
          int rr = r + dr, cc = c + dc;
          if (rr >= 0 && rr < MN_ROWS && cc >= 0 && cc < MN_COLS && mine[rr][cc]) k++;
        }
      adj[r][c] = k;
    }
}

static void mOpen(int r0, int c0) {
  static int16_t stack[MN_ROWS * MN_COLS];
  int sp = 0;
  stack[sp++] = r0 * MN_COLS + c0;
  while (sp) {
    int i = stack[--sp], r = i / MN_COLS, c = i % MN_COLS;
    if (cst[r][c] != 0) continue;
    cst[r][c] = 1;
    opened++;
    mCell(r, c);
    if (adj[r][c] == 0)                                     // empty: open the neighbours too
      for (int dr = -1; dr <= 1; dr++)
        for (int dc = -1; dc <= 1; dc++) {
          int rr = r + dr, cc = c + dc;
          if (rr >= 0 && rr < MN_ROWS && cc >= 0 && cc < MN_COLS && cst[rr][cc] == 0 && sp < MN_ROWS * MN_COLS)
            stack[sp++] = rr * MN_COLS + cc;
        }
  }
}

void minesEnter() {
  drawTop("Mines");
  lcd.fillRect(0, 36, 480, 284, C_BG);
  memset(mine, 0, sizeof(mine));
  memset(cst, 0, sizeof(cst));
  placed = false; mOver = false; flagMode = false;
  opened = 0; flags = 0; mSecs = 0;
  mBest = prefs.getInt("hs_mines", 0);
  mDrawAll();
  mDrawMode();
  lcd.setFont(F_SMALL);
  lcd.setTextColor(C_DIM, C_BG);
  lcd.setTextDatum(D_MC);
  lcd.drawString("Tap to", 445, 270);
  lcd.drawString("switch", 445, 290);
  mShow();
}

void minesLoop() {
  if (hit(M_NEW)) { minesEnter(); return; }
  if (hit(M_MODE)) { flagMode = !flagMode; mDrawMode(); return; }
  if (placed && !mOver && millis() - mLastShow > 1000) {
    mLastShow = millis();
    mSecs = (millis() - mT0) / 1000;
    mShow();
  }
  if (mOver || !tPressed) return;
  if (tx >= MN_X + MN_COLS * MN_SIZE || ty < MN_Y || ty >= MN_Y + MN_ROWS * MN_SIZE) return;
  int c = (tx - MN_X) / MN_SIZE, r = (ty - MN_Y) / MN_SIZE;

  if (flagMode) {
    if (cst[r][c] == 0) { cst[r][c] = 2; flags++; }
    else if (cst[r][c] == 2) { cst[r][c] = 0; flags--; }
    mCell(r, c);
    mShow();
    return;
  }
  if (cst[r][c] != 0) return;                               // flagged or already open
  if (!placed) { mPlace(r, c); placed = true; mT0 = millis(); }

  if (mine[r][c]) {                                         // boom
    mOver = true;
    for (int rr = 0; rr < MN_ROWS; rr++)
      for (int cc = 0; cc < MN_COLS; cc++)
        if (mine[rr][cc]) { cst[rr][cc] = 1; mCell(rr, cc); }
    centerMsg("Boom!", "Tap New to play again");
    return;
  }
  mOpen(r, c);
  if (opened == MN_ROWS * MN_COLS - MN_MINES) {                         // every safe cell open
    mOver = true;
    mSecs = (millis() - mT0) / 1000;
    if (!mBest || (int)mSecs < mBest) { mBest = mSecs; prefs.putInt("hs_mines", mBest); }
    mShow();
    centerMsg("You win!", ("Time " + mmss(mSecs) + "  -  tap New").c_str());
  }
}
