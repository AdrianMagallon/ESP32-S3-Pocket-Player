// =====================================================================
//  game_2048.cpp - 2048 (swipe to slide the tiles, equal tiles merge)
// =====================================================================
#include "app.h"

static const int G2_CELL = 60, G2_GAP = 6, G2_W = 4 * G2_CELL + 5 * G2_GAP;      // board 270 x 270
static const int G2_X = 240 - G2_W / 2, G2_Y = 44;
static int g[4][4];
static int score2, best2;
static bool over2, won2;
static int sx0, sy0;
static bool swiping;
static uint32_t lastSave;

static uint16_t tileCol(int v) {
  switch (v) {
    case 0:    return RGB(50, 54, 64);
    case 2:    return RGB(238, 228, 218);
    case 4:    return RGB(237, 224, 200);
    case 8:    return RGB(242, 177, 121);
    case 16:   return RGB(245, 149, 99);
    case 32:   return RGB(246, 124, 95);
    case 64:   return RGB(246, 94, 59);
    case 128:  return RGB(237, 207, 114);
    case 256:  return RGB(237, 204, 97);
    case 512:  return RGB(237, 200, 80);
    case 1024: return RGB(237, 197, 63);
    default:   return RGB(237, 194, 46);
  }
}

static void show2() { drawScore("Score " + String(score2) + "   Best " + String(best2)); }

static void draw2() {
  lcd.fillRoundRect(G2_X, G2_Y, G2_W, G2_W, 8, C_BAR);
  lcd.setFont(F_BIG);
  lcd.setTextDatum(D_MC);
  for (int r = 0; r < 4; r++)
    for (int c = 0; c < 4; c++) {
      int x = G2_X + G2_GAP + c * (G2_CELL + G2_GAP), y = G2_Y + G2_GAP + r * (G2_CELL + G2_GAP), v = g[r][c];
      uint16_t col = tileCol(v);
      lcd.fillRoundRect(x, y, G2_CELL, G2_CELL, 6, col);
      if (v) {
        lcd.setTextColor(v <= 4 ? RGB(119, 110, 101) : C_TXT, col);
        lcd.drawString(String(v).c_str(), x + G2_CELL / 2, y + G2_CELL / 2);
      }
    }
  show2();
}

static void add2() {
  int empty[16], n = 0;
  for (int i = 0; i < 16; i++) if (!g[i / 4][i % 4]) empty[n++] = i;
  if (!n) return;
  int i = empty[random(n)];
  g[i / 4][i % 4] = random(10) == 0 ? 4 : 2;
}

static bool canMove() {
  for (int r = 0; r < 4; r++)
    for (int c = 0; c < 4; c++) {
      if (!g[r][c]) return true;
      if (c < 3 && g[r][c] == g[r][c + 1]) return true;
      if (r < 3 && g[r][c] == g[r + 1][c]) return true;
    }
  return false;
}

// dir: 0 left, 1 right, 2 up, 3 down
static bool slide(int dir) {
  bool moved = false;
  for (int i = 0; i < 4; i++) {
    int *cell[4];
    for (int k = 0; k < 4; k++) {
      int r, c;
      switch (dir) {
        case 0:  r = i;     c = k;     break;
        case 1:  r = i;     c = 3 - k; break;
        case 2:  r = k;     c = i;     break;
        default: r = 3 - k; c = i;     break;
      }
      cell[k] = &g[r][c];
    }
    int vals[4], n = 0;
    for (int k = 0; k < 4; k++) if (*cell[k]) vals[n++] = *cell[k];
    int out[4] = {0, 0, 0, 0}, m = 0;
    for (int k = 0; k < n; k++) {
      if (k + 1 < n && vals[k] == vals[k + 1]) {
        out[m++] = vals[k] * 2;
        score2 += vals[k] * 2;
        k++;
      } else {
        out[m++] = vals[k];
      }
    }
    for (int k = 0; k < 4; k++)
      if (*cell[k] != out[k]) { *cell[k] = out[k]; moved = true; }
  }
  return moved;
}

static bool has2048() {
  for (int r = 0; r < 4; r++) for (int c = 0; c < 4; c++) if (g[r][c] >= 2048) return true;
  return false;
}

void g2048Enter() {
  drawTop("2048");
  lcd.fillRect(0, 36, 480, 284, C_BG);
  memset(g, 0, sizeof(g));
  score2 = 0; over2 = false; won2 = false; swiping = false;
  best2 = getHigh("hs_2048");
  add2(); add2();
  draw2();
  lcd.setFont(F_SMALL);
  lcd.setTextColor(C_DIM, C_BG);
  lcd.setTextDatum(D_MC);
  lcd.drawString("Swipe", 52, 170);
  lcd.drawString("to move", 52, 190);
}

void g2048Loop() {
  if (over2) { if (tPressed && ty > 40) g2048Enter(); return; }
  if (tPressed && ty > 40) { swiping = true; sx0 = tx; sy0 = ty; return; }
  if (!swiping || tDown) return;
  swiping = false;                                   // finger lifted: tx, ty hold the last point
  int dx = tx - sx0, dy = ty - sy0;
  if (abs(dx) < 25 && abs(dy) < 25) return;          // too short to count as a swipe
  int dir = abs(dx) > abs(dy) ? (dx < 0 ? 0 : 1) : (dy < 0 ? 2 : 3);
  if (!slide(dir)) return;
  add2();
  if (score2 > best2) {
    best2 = score2;
    if (millis() - lastSave > 3000) { saveHigh("hs_2048", score2); lastSave = millis(); }
  }
  draw2();
  if (!won2 && has2048()) { won2 = true; centerMsg("2048!", "Swipe to keep going"); }
  if (!canMove()) {
    over2 = true;
    saveHigh("hs_2048", score2);
    centerMsg("Game over", "Tap to play again");
  }
}
