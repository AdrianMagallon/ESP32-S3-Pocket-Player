// =====================================================================
//  game_pong.cpp - Pong (drag your finger up/down, you are the left paddle)
// =====================================================================
#include "app.h"

const int PG_TOP = 40, PG_PW = 8, PG_PH = 54, PG_BS = 8, PG_PX = 10, PG_CX = 462;
float pgBx, pgBy, pgVx, pgVy;
int   pgPy, pgCy, pgPs, pgCs;
uint32_t pgLast;

void pongServe(int dir) {
  pgBx = 236; pgBy = 176;
  pgVx = 5.5f * dir;
  pgVy = random(-20, 21) / 10.0f;
}

void pongEnter() {
  drawTop("Pong");
  lcd.fillRect(0, 36, 480, 284, C_BG);
  pgPy = pgCy = 150; pgPs = pgCs = 0;
  pongServe(1);
  drawScore("You 0  :  0 CPU");
  pgLast = millis();
}

void pongLoop() {
  if (millis() - pgLast < 12) return;
  pgLast = millis();
  int oPy = pgPy, oCy = pgCy;
  lcd.fillRect((int)pgBx, (int)pgBy, PG_BS, PG_BS, C_BG);

  if (tDown && ty > PG_TOP) pgPy = constrain(ty - PG_PH / 2, PG_TOP, 320 - PG_PH);
  int target = (int)pgBy + PG_BS / 2 - PG_PH / 2;
  pgCy = constrain(pgCy + constrain(target - pgCy, -5, 5), PG_TOP, 320 - PG_PH);

  pgBx += pgVx; pgBy += pgVy;
  if (pgBy < PG_TOP) { pgBy = PG_TOP; pgVy = -pgVy; }
  if (pgBy > 320 - PG_BS) { pgBy = 320 - PG_BS; pgVy = -pgVy; }

  if (pgVx < 0 && pgBx <= PG_PX + PG_PW && pgBx + PG_BS >= PG_PX && pgBy + PG_BS >= pgPy && pgBy <= pgPy + PG_PH) {
    pgBx = PG_PX + PG_PW;
    pgVx = min(-pgVx * 1.06f, 13.0f);
    pgVy += ((pgBy + PG_BS / 2) - (pgPy + PG_PH / 2)) * 0.08f;
  }
  if (pgVx > 0 && pgBx + PG_BS >= PG_CX && pgBx <= PG_CX + PG_PW && pgBy + PG_BS >= pgCy && pgBy <= pgCy + PG_PH) {
    pgBx = PG_CX - PG_BS;
    pgVx = max(-pgVx * 1.06f, -13.0f);
    pgVy += ((pgBy + PG_BS / 2) - (pgCy + PG_PH / 2)) * 0.08f;
  }
  pgVy = constrain(pgVy, -6.0f, 6.0f);

  bool scored = false;
  if (pgBx < -PG_BS) { pgCs++; pongServe(1); scored = true; }
  else if (pgBx > 480) { pgPs++; pongServe(-1); scored = true; }
  if (scored) drawScore("You " + String(pgPs) + "  :  " + String(pgCs) + " CPU");

  if (oPy != pgPy) lcd.fillRect(PG_PX, oPy, PG_PW, PG_PH, C_BG);
  if (oCy != pgCy) lcd.fillRect(PG_CX, oCy, PG_PW, PG_PH, C_BG);
  lcd.fillRect(PG_PX, pgPy, PG_PW, PG_PH, C_TXT);
  lcd.fillRect(PG_CX, pgCy, PG_PW, PG_PH, C_TXT);
  lcd.fillRect((int)pgBx, (int)pgBy, PG_BS, PG_BS, C_ORANGE);
}
