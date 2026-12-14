// =====================================================================
//  game_flap.cpp - Flap (tap to fly up, get through the gaps)
// =====================================================================
#include "app.h"

static const int FL_TOP = 40, FL_BX = 100, FL_BS = 14;          // field top, bird x, bird size
static const int FL_N = 3, FL_PW = 46, FL_GAP = 100, FL_SPACE = 190, FL_SPEED = 4;

static float flY, flV;
static int   flPx[FL_N], flGy[FL_N];                            // pipe x, gap top y
static bool  flDone[FL_N];
static int   flScore, flBest;
static bool  flOver, flStarted;
static uint32_t flLast;

static void flShow() { drawScore("Score " + String(flScore) + "   Best " + String(flBest)); }

// draw (or erase) the columns x0..x1 of a pipe, clipped to the screen
static void flStrip(int x0, int x1, int gy, uint16_t col) {
  x0 = max(x0, 0); x1 = min(x1, 480);
  if (x1 <= x0) return;
  lcd.fillRect(x0, FL_TOP, x1 - x0, gy - FL_TOP, col);
  lcd.fillRect(x0, gy + FL_GAP, x1 - x0, 320 - (gy + FL_GAP), col);
}

static int flNewGap() { return random(FL_TOP + 30, 320 - FL_GAP - 30); }

void flapEnter() {
  drawTop("Flap");
  lcd.fillRect(0, 36, 480, 284, C_BG);
  flY = 160; flV = 0; flScore = 0; flOver = false; flStarted = false;
  flBest = getHigh("hs_flap");
  for (int i = 0; i < FL_N; i++) { flPx[i] = 520 + i * FL_SPACE; flGy[i] = flNewGap(); flDone[i] = false; }
  flShow();
  lcd.fillRect(FL_BX, (int)flY, FL_BS, FL_BS, C_ORANGE);
  lcd.setFont(F_SMALL);
  lcd.setTextColor(C_DIM, C_BG);
  lcd.setTextDatum(D_MC);
  lcd.drawString("Tap to start, tap to flap", 240, 250);
  flLast = millis();
}

void flapLoop() {
  if (flOver) { if (tPressed && ty > 40) flapEnter(); return; }
  if (!flStarted) {
    if (tPressed && ty > 40) { flStarted = true; flV = -5.8f; lcd.fillRect(100, 240, 280, 20, C_BG); }
    return;
  }
  if (tPressed && ty > 40) flV = -5.8f;
  if (millis() - flLast < 16) return;
  flLast = millis();

  // bird
  lcd.fillRect(FL_BX, (int)flY, FL_BS, FL_BS, C_BG);
  flV += 0.42f;
  flY += flV;
  if (flY < FL_TOP) { flY = FL_TOP; flV = 0; }
  bool dead = flY + FL_BS > 320;

  // pipes
  for (int i = 0; i < FL_N; i++) {
    int ox = flPx[i], nx = ox - FL_SPEED;
    flStrip(nx, ox, flGy[i], C_GREEN);                        // new leading edge
    flStrip(nx + FL_PW, ox + FL_PW, flGy[i], C_BG);           // erase trailing edge
    flPx[i] = nx;
    if (nx + FL_PW < 0) {                                     // off screen: reuse it on the right
      int far = 0;
      for (int k = 0; k < FL_N; k++) far = max(far, flPx[k]);
      flPx[i] = max(far + FL_SPACE, 480);
      flGy[i] = flNewGap();
      flDone[i] = false;
    }
    if (FL_BX + FL_BS > flPx[i] && FL_BX < flPx[i] + FL_PW &&
        (flY < flGy[i] || flY + FL_BS > flGy[i] + FL_GAP)) dead = true;
    if (!flDone[i] && flPx[i] + FL_PW < FL_BX) { flDone[i] = true; flScore++; flShow(); }
  }

  lcd.fillRect(FL_BX, (int)min(flY, (float)(320 - FL_BS)), FL_BS, FL_BS, C_ORANGE);
  if (dead) {
    flOver = true;
    if (saveHigh("hs_flap", flScore)) { flBest = flScore; flShow(); }
    centerMsg("Game over", "Tap to play again");
  }
}
