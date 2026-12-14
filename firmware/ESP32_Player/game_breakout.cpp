// =====================================================================
//  game_breakout.cpp - Breakout (drag your finger left/right to move the paddle)
// =====================================================================
#include "app.h"

static const int BK_COLS = 8, BK_ROWS = 5, BK_CW = 60, BK_RH = 18, BK_Y0 = 50;
static const int BK_TOP = 40, BK_PW = 70, BK_PH = 8, BK_PY = 302, BK_BS = 8;
static const uint16_t BK_COL[BK_ROWS] = {C_RED, C_ORANGE, RGB(250, 220, 40), C_GREEN, C_BLUE};

static bool  bk[BK_ROWS][BK_COLS];
static float bkX, bkY, bkVx, bkVy;
static int   bkPx, bkScore, bkLives, bkLeft, bkLevel, bkBest;
static bool  bkOver;
static uint32_t bkLast;

static void bkShow() {
  drawScore("Lives " + String(bkLives) + "  Score " + String(bkScore) + "  Best " + String(bkBest));
}

static void bkServe() {
  bkX = bkPx + BK_PW / 2 - BK_BS / 2;
  bkY = BK_PY - BK_BS - 2;
  float sp = 5.0f + 0.6f * bkLevel;
  bkVx = (random(2) ? 1 : -1) * sp * 0.6f;
  bkVy = -sp;
}

static void bkBricks() {
  for (int r = 0; r < BK_ROWS; r++) for (int c = 0; c < BK_COLS; c++) {
    bk[r][c] = true;
    lcd.fillRect(c * BK_CW + 2, BK_Y0 + r * BK_RH, BK_CW - 4, BK_RH - 4, BK_COL[r]);
  }
  bkLeft = BK_ROWS * BK_COLS;
}

void breakoutEnter() {
  drawTop("Breakout");
  lcd.fillRect(0, 36, 480, 284, C_BG);
  bkScore = 0; bkLives = 3; bkLevel = 0; bkOver = false;
  bkBest = getHigh("hs_break");
  bkPx = 240 - BK_PW / 2;
  bkBricks();
  bkServe();
  bkShow();
  bkLast = millis();
}

void breakoutLoop() {
  if (bkOver) { if (tPressed && ty > 40) breakoutEnter(); return; }
  if (millis() - bkLast < 12) return;
  bkLast = millis();

  int oldPx = bkPx;
  float oy = bkY;
  lcd.fillRect((int)bkX, (int)bkY, BK_BS, BK_BS, C_BG);
  if (tDown && ty > BK_TOP) bkPx = constrain(tx - BK_PW / 2, 0, 480 - BK_PW);

  bkX += bkVx; bkY += bkVy;
  if (bkX < 0) { bkX = 0; bkVx = -bkVx; }
  if (bkX > 480 - BK_BS) { bkX = 480 - BK_BS; bkVx = -bkVx; }
  if (bkY < BK_TOP) { bkY = BK_TOP; bkVy = -bkVy; }

  // paddle
  if (bkVy > 0 && bkY + BK_BS >= BK_PY && bkY + BK_BS <= BK_PY + BK_PH + 8 &&
      bkX + BK_BS >= bkPx && bkX <= bkPx + BK_PW) {
    bkY = BK_PY - BK_BS;
    bkVy = -bkVy;
    bkVx = constrain(((bkX + BK_BS / 2) - (bkPx + BK_PW / 2)) * 0.12f, -5.0f, 5.0f);
  }

  // bricks
  float cx = bkX + BK_BS / 2, cy = bkY + BK_BS / 2;
  if (cy >= BK_Y0 && cy < BK_Y0 + BK_ROWS * BK_RH) {
    int r = (int)(cy - BK_Y0) / BK_RH, c = (int)cx / BK_CW;
    if (c >= 0 && c < BK_COLS && bk[r][c]) {
      bk[r][c] = false;
      lcd.fillRect(c * BK_CW + 2, BK_Y0 + r * BK_RH, BK_CW - 4, BK_RH - 4, C_BG);
      float ocy = oy + BK_BS / 2;
      int oldRow = (ocy >= BK_Y0) ? (int)(ocy - BK_Y0) / BK_RH : -1;
      if (oldRow != r) bkVy = -bkVy; else bkVx = -bkVx;   // hit from above/below or from the side
      bkScore += 10;
      bkLeft--;
      bkShow();
      if (bkLeft == 0) {                                   // level cleared: new wall, faster ball
        bkLevel++;
        bkBricks();
        bkServe();
      }
    }
  }

  // ball lost
  if (bkY > 320) {
    bkLives--;
    if (bkLives <= 0) {
      bkOver = true;
      if (saveHigh("hs_break", bkScore)) bkBest = bkScore;
      bkShow();
      centerMsg("Game over", "Tap to play again");
      return;
    }
    bkServe();
    bkShow();
  }

  if (oldPx != bkPx) lcd.fillRect(oldPx, BK_PY, BK_PW, BK_PH, C_BG);
  lcd.fillRect(bkPx, BK_PY, BK_PW, BK_PH, C_TXT);
  lcd.fillRect((int)bkX, (int)bkY, BK_BS, BK_BS, C_TXT);
}
