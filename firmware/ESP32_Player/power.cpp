// =====================================================================
//  power.cpp - BOOT button and deep sleep
// =====================================================================
#include "app.h"

#include "esp_sleep.h"
#include "driver/rtc_io.h"
#include "driver/gpio.h"

static bool bootArmed = false, bootDown = false;
static uint32_t bootT0 = 0;

void goSleep() {
  if (screen == SCR_UPLOAD) uploadLeave();
  recorderStop();                                   // save any recording first
  xSemaphoreTake(audioMux, portMAX_DELAY);          // never released: audio task stops here
  audio.stopSong();
  digitalWrite(PIN_AMP_EN, HIGH);                   // speaker amp off

  lcd.fillScreen(C_BG);
  lcd.setFont(F_BIG);
  lcd.setTextColor(C_TXT, C_BG);
  lcd.setTextDatum(D_MC);
  lcd.drawString("Sleeping...", 240, 140);
  lcd.setFont(F_SMALL);
  lcd.drawString("Press BOOT to wake up", 240, 180);
  delay(800);

  codecSleep();
  Wire.beginTransmission(ADDR_TOUCH);               // touch chip hibernate
  Wire.write(0xA5);
  Wire.write(0x03);
  Wire.endTransmission();
  lcd.setBrightness(0);
  lcd.sleep();
  if (sdOK) SD_MMC.end();

  pinMode(PIN_LCD_BL, OUTPUT);
  digitalWrite(PIN_LCD_BL, LOW);
  gpio_hold_en((gpio_num_t)PIN_LCD_BL);             // keep backlight + amp off while asleep
  gpio_hold_en((gpio_num_t)PIN_AMP_EN);
  gpio_deep_sleep_hold_en();

  while (digitalRead(PIN_BOOT) == LOW) delay(10);   // wait for button release
  delay(60);
  rtc_gpio_pullup_en((gpio_num_t)PIN_BOOT);
  rtc_gpio_pulldown_dis((gpio_num_t)PIN_BOOT);
  esp_sleep_enable_ext0_wakeup((gpio_num_t)PIN_BOOT, 0);   // wake when BOOT is pressed (LOW)
  esp_deep_sleep_start();
}

void pollBoot() {
  bool down = digitalRead(PIN_BOOT) == LOW;
  if (!bootArmed) { if (!down) bootArmed = true; return; }   // ignore the press that woke us
  if (down) {
    if (!bootDown) { bootDown = true; bootT0 = millis(); }
    else if (millis() - bootT0 > 2000) goSleep();
    lastActivity = millis();
  } else {
    if (bootDown && millis() - bootT0 < 800 && !recorderBusy()) togglePause();   // short press = play / pause
    bootDown = false;
  }
}

// Backlight off after SCREEN_OFF_SEC without a touch (music keeps playing).
// The touch or button press that wakes the screen does nothing else.
void screenService() {
  static bool off = false, swallow = false;
  if (off) {
    if (tPressed || millis() - lastActivity < 300) {
      off = false;
      swallow = tDown;
      lcd.setBrightness(bright);
      lastActivity = millis();
    }
    tPressed = false; tDown = false;
    return;
  }
  if (swallow) {                                   // ignore the waking touch until the finger lifts
    if (!tDown) swallow = false;
    tPressed = false; tDown = false;
    lastActivity = millis();
    return;
  }
  if (screen != SCR_UPLOAD && millis() - lastActivity > SCREEN_OFF_SEC * 1000UL) {
    off = true;
    lcd.setBrightness(0);
  }
}
