// =====================================================================
//  codec.cpp - ES8311 audio chip over I2C (MCLK = 256 x sample rate)
// =====================================================================
#include "app.h"

bool codecOK = false;

static bool es(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(ADDR_CODEC);
  Wire.write(reg);
  Wire.write(val);
  return Wire.endTransmission() == 0;
}

// Full ES8311 start-up, following Espressif's ES8311 driver order:
// clock setup -> bias / reference -> slave mode -> serial format -> DAC + output on.
// Run it while MCLK is running (after audio.setPinout), see setup() and playTrack().
void codecInit() {
  codecOK = es(0x00, 0x1F);               // reset everything
  delay(20);
  es(0x00, 0x00);
  es(0x01, 0x30);                         // clocks off while configuring
  es(0x02, 0x00);                         // MCLK pre-divide 1, multiply 1  (MCLK = 256 x fs)
  es(0x03, 0x10);                         // ADC: single speed, OSR
  es(0x16, 0x24);                         // ADC: mic gain / sync
  es(0x04, 0x10);                         // DAC: OSR
  es(0x05, 0x00);                         // ADC / DAC clock divide 1
  es(0x0B, 0x00);                         // power-up timing
  es(0x0C, 0x00);
  es(0x10, 0x1F);                         // internal bias / reference on
  es(0x11, 0x7F);
  es(0x00, 0x80);                         // power on, slave mode (ESP32 drives BCLK + LRCK)
  es(0x01, 0x3F);                         // all clocks on, MCLK from the MCLK pin
  es(0x06, 0x03);                         // BCLK divider (only used in master mode)
  es(0x07, 0x00);                         // LRCK divider (only used in master mode)
  es(0x08, 0xFF);
  es(0x09, 0x0C);                         // DAC input:  I2S, 16 bit
  es(0x0A, 0x0C);                         // ADC output: I2S, 16 bit
  es(0x13, 0x10);                         // headphone/line driver on
  es(0x1B, 0x0A);                         // ADC filters
  es(0x1C, 0x6A);
  es(0x0E, 0x02);                         // analog PGA / modulator on
  es(0x12, 0x00);                         // DAC power up
  es(0x14, 0x1A);                         // analog input select (mic)
  es(0x0D, 0x01);                         // analog circuits power up
  es(0x15, 0x40);
  es(0x37, 0x08);                         // DAC: bypass equalizer
  es(0x45, 0x00);
  es(0x31, 0x00);                         // DAC un-mute
  es(0x32, 0xBF);                         // DAC volume 0 dB (loudness is set by audio.setVolume)
}

// Microphone gain. Step 0..7 = 12..54 dB total, in 6 dB steps.
// Analog mic amp (PGA) does 0..42 dB; above that the ADC adds digital boost.
void codecMicGain(int step) {
  int total = 12 + 6 * constrain(step, 0, 7);          // dB
  int pga   = min(total, 42) / 6;                      // 0..7 -> 0..42 dB
  int boost = total - pga * 6;                         // 0, 6 or 12 dB of digital gain
  es(0x14, 0x1A);                                      // analog mic input
  es(0x16, (uint8_t)pga);                              // mic PGA gain
  es(0x17, (uint8_t)(0xBF + boost * 2));               // ADC volume: 0xBF = 0 dB, 0.5 dB per step
}

void codecSleep() {
  es(0x32, 0x00); es(0x17, 0x00); es(0x0E, 0xFF); es(0x12, 0x02);
  es(0x14, 0x00); es(0x0D, 0xFA); es(0x15, 0x00); es(0x02, 0x10);
  es(0x00, 0x00); es(0x00, 0x1F); es(0x01, 0x30); es(0x01, 0x00);
  es(0x45, 0x00); es(0x0D, 0xFC); es(0x02, 0x00);
}
