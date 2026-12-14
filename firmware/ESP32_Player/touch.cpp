// =====================================================================
//  touch.cpp - FT6336 touch panel over I2C
// =====================================================================
#include "app.h"

int  tx = 0, ty = 0;
bool tDown = false, tPressed = false;
static bool tPrev = false;

void touchReset() {
  pinMode(PIN_TP_RST, OUTPUT);
  digitalWrite(PIN_TP_RST, LOW);
  delay(10);
  digitalWrite(PIN_TP_RST, HIGH);
}

bool touchRead(int &x, int &y) {
  Wire.beginTransmission(ADDR_TOUCH);
  Wire.write(0x02);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((uint8_t)ADDR_TOUCH, (uint8_t)5) != 5) return false;
  uint8_t n  = Wire.read() & 0x0F;
  uint8_t xh = Wire.read(), xl = Wire.read(), yh = Wire.read(), yl = Wire.read();
  if (n == 0 || n > 2) return false;
  int rx = ((xh & 0x0F) << 8) | xl;       // 0..319 (portrait)
  int ry = ((yh & 0x0F) << 8) | yl;       // 0..479
  x = TOUCH_FLIP_X ? 479 - ry : ry;       // landscape mapping
  y = TOUCH_FLIP_Y ? rx : 319 - rx;
  x = constrain(x, 0, 479);
  y = constrain(y, 0, 319);
  return true;
}

void pollTouch() {
  int x, y;
  bool d = touchRead(x, y);
  if (d) { tx = x; ty = y; }
  tPressed = d && !tPrev;
  tDown = d;
  tPrev = d;
}

bool inBtn(const Btn &b) { return tx >= b.x && tx < b.x + b.w && ty >= b.y && ty < b.y + b.h; }
bool hit(const Btn &b)   { return tPressed && inBtn(b); }
bool held(const Btn &b)  { return tDown && inBtn(b); }
