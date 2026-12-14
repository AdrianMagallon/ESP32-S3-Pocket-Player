// =====================================================================
//  screen_games.cpp - games menu (4 x 2 tiles)
// =====================================================================
#include "app.h"

struct GameTile { const char *name; uint16_t col; Screen scr; };
static const GameTile G_TILES[8] = {
  {"Snake",  C_GREEN,  SCR_SNAKE},  {"Pong",  C_BLUE,   SCR_PONG},
  {"Tetris", C_PURPLE, SCR_TETRIS}, {"Bricks", C_ORANGE, SCR_BREAKOUT},
  {"Flap",   C_RED,    SCR_FLAP},   {"2048",  RGB(200, 160, 40), SCR_2048},
  {"Mines",  RGB(90, 100, 120), SCR_MINES}, {"Simon", RGB(0, 150, 140), SCR_SIMON},
};

static Btn tileBtn(int i) { return {6 + (i % 4) * 118, 46 + (i / 4) * 128, 112, 120}; }

void gamesEnter() {
  drawTop("Games");
  for (int i = 0; i < 8; i++) drawBtn(tileBtn(i), G_TILES[i].name, G_TILES[i].col);
  lcd.setFont(F_SMALL);
  lcd.setTextColor(C_DIM, C_BG);
  lcd.setTextDatum(D_MC);
  lcd.drawString("Music keeps playing while you play", 240, 308);
}

void gamesLoop() {
  for (int i = 0; i < 8; i++)
    if (hit(tileBtn(i))) { go(G_TILES[i].scr); return; }
}
