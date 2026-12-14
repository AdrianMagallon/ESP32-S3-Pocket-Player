// =====================================================================
//  battery.cpp - simple fuel gauge: battery voltage -> percent
// =====================================================================
#include "app.h"

float batV = 0;
int   batPct = 0;                         // 0..100

// Typical 3.7 V LiPo curve at light load. 3.50 V is treated as empty because the
// 3.3 V regulator stops working properly a little below that.
const float BAT_CURVE_V[11]   = {4.20f, 4.10f, 4.00f, 3.92f, 3.86f, 3.82f, 3.79f, 3.76f, 3.72f, 3.67f, 3.50f};
const int   BAT_CURVE_PCT[11] = {  100,    90,    80,    70,    60,    50,    40,    30,    20,    10,     0};

int voltsToPercent(float v) {
  if (v >= BAT_CURVE_V[0]) return 100;
  if (v <= BAT_CURVE_V[10]) return 0;
  for (int i = 0; i < 10; i++) {
    if (v >= BAT_CURVE_V[i + 1]) {         // between point i+1 and point i: straight line
      float t = (v - BAT_CURVE_V[i + 1]) / (BAT_CURVE_V[i] - BAT_CURVE_V[i + 1]);
      return BAT_CURVE_PCT[i + 1] + (int)(t * (BAT_CURVE_PCT[i] - BAT_CURVE_PCT[i + 1]) + 0.5f);
    }
  }
  return 0;
}

void readBattery() {
  uint32_t mv = 0;
  for (int i = 0; i < 16; i++) mv += analogReadMilliVolts(PIN_BAT_ADC);   // average 16 samples
  float v = (mv / 16.0f) * BAT_DIVIDER / 1000.0f;
  batV = (batV < 1.0f) ? v : batV * 0.8f + v * 0.2f;   // smooth, so the number doesn't jump around
  batPct = voltsToPercent(batV);
}
