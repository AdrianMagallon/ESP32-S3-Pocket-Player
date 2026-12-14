// =====================================================================
//  game_snake.cpp - Snake (tap where you want the snake to turn)
// =====================================================================
#include "app.h"

const int SN_C = 16, SN_COLS = 30, SN_ROWS = 17, SN_Y = 42;
struct Cell { int8_t x, y; };
Cell sn[SN_COLS * SN_ROWS];
int  snLen, snScore;
int8_t snDx, snDy, snNx, snNy;
Cell snFood;
bool snOver;
uint32_t snLast;

void snCell(Cell c, uint16_t col) { lcd.fillRect(c.x * SN_C + 1, SN_Y + c.y * SN_C + 1, SN_C - 2, SN_C - 2, col); }

void snNewFood() {
  for (;;) {
    snFood.x = random(SN_COLS);
    snFood.y = random(SN_ROWS);
    bool onSnake = false;
    for (int i = 0; i < snLen; i++) if (sn[i].x == snFood.x && sn[i].y == snFood.y) { onSnake = true; break; }
    if (!onSnake) break;
  }
  snCell(snFood, C_RED);
}

static int snBest = 0;
static void snShow() { drawScore("Score " + String(snScore) + "   Best " + String(snBest)); }

void snakeEnter() {
  drawTop("Snake");
  lcd.fillRect(0, 36, 480, 284, C_BG);
  snLen = 4; snScore = 0; snOver = false;
  snDx = snNx = 1; snDy = snNy = 0;
  for (int i = 0; i < snLen; i++) { sn[i].x = 8 - i; sn[i].y = 8; snCell(sn[i], C_GREEN); }
  snNewFood();
  snBest = getHigh("hs_snake");
  snShow();
  snLast = millis();
}

void snakeLoop() {
  if (snOver) { if (tPressed && ty > 40) snakeEnter(); return; }
  if (tPressed && ty > 40) {
    int dx = tx - (sn[0].x * SN_C + SN_C / 2);
    int dy = ty - (SN_Y + sn[0].y * SN_C + SN_C / 2);
    int8_t nx = 0, ny = 0;
    if (abs(dx) > abs(dy)) nx = dx > 0 ? 1 : -1; else ny = dy > 0 ? 1 : -1;
    if (!(nx == -snDx && ny == -snDy)) { snNx = nx; snNy = ny; }
  }
  if (millis() - snLast < (uint32_t)max(55, 95 - snScore * 2)) return;   // faster as it grows
  snLast = millis();
  snDx = snNx; snDy = snNy;
  Cell h = { (int8_t)(sn[0].x + snDx), (int8_t)(sn[0].y + snDy) };
  bool dead = h.x < 0 || h.x >= SN_COLS || h.y < 0 || h.y >= SN_ROWS;
  for (int i = 0; i < snLen - 1 && !dead; i++) if (sn[i].x == h.x && sn[i].y == h.y) dead = true;
  if (dead) { snOver = true; if (saveHigh("hs_snake", snScore)) { snBest = snScore; snShow(); } centerMsg("Game over", "Tap to play again"); return; }
  bool ate = (h.x == snFood.x && h.y == snFood.y);
  if (!ate) snCell(sn[snLen - 1], C_BG); else if (snLen < SN_COLS * SN_ROWS) snLen++;
  memmove(&sn[1], &sn[0], sizeof(Cell) * (snLen - 1));
  sn[0] = h;
  snCell(h, C_GREEN);
  if (ate) { snScore++; snShow(); snNewFood(); }
}
