#include "AnalogInput.h"
#include "Config.h"
#include <math.h>

void AnalogInput::begin(uint8_t pin) {
  pinMode(pin, INPUT);
  analogReadResolution(12);
  analogSetPinAttenuation(pin, ADC_11db);
}

float AnalogInput::readVolts(uint8_t pin) {
  // Discard the first read after switching ADC channels, then trim outliers.
  analogReadMilliVolts(pin);
  uint32_t mv[24];
  for (uint8_t i = 0; i < 24; ++i) {
    mv[i] = analogReadMilliVolts(pin);
    delayMicroseconds(500);
  }
  for (uint8_t i = 1; i < 24; ++i) {
    const uint32_t value = mv[i];
    int j = i - 1;
    while (j >= 0 && mv[j] > value) {
      mv[j + 1] = mv[j];
      --j;
    }
    mv[j + 1] = value;
  }
  uint32_t sum = 0;
  for (uint8_t i = 4; i < 20; ++i) sum += mv[i];
  return sum / 16000.0f;
}

bool AnalogInput::usable(float volts) {
  return isfinite(volts) && volts >= Config::ADC_MIN_V && volts <= Config::ADC_MAX_V;
}
