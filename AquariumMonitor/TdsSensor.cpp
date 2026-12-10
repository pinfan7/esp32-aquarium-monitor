#include "TdsSensor.h"
#include "AnalogInput.h"
#include "Config.h"

void TdsSensor::begin() { AnalogInput::begin(Config::TDS_PIN); }
float TdsSensor::readVoltage() { return AnalogInput::readVolts(Config::TDS_PIN); }
float TdsSensor::basePpm(float volts, float temperature) {
  if (!AnalogInput::usable(volts) || volts > 2.35f || !isfinite(temperature) ||
      temperature < 0 || temperature > 55) return NAN;
  // Formula in the user's supplier archive, GravityTDSExample.ino (DFRobot).
  // Compensate VOLTAGE first, then apply the polynomial. See SOURCES.md.
  const float v25 = volts / (1.0f + 0.02f * (temperature - 25.0f));
  const float ppm = (133.42f * v25 * v25 * v25 - 255.86f * v25 * v25 + 857.39f * v25) * 0.5f;
  return isfinite(ppm) && ppm >= 0 ? ppm : NAN;
}
bool TdsSensor::calibrated(const Calibration& c) {
  return isfinite(c.tdsK) && c.tdsK >= 0.25f && c.tdsK <= 4.0f;
}
float TdsSensor::convert(float volts, float temperature, const Calibration& c) {
  if (!calibrated(c)) return NAN;
  const float ppm = basePpm(volts, temperature) * c.tdsK;
  return isfinite(ppm) && ppm >= 0 && ppm <= 1000 ? ppm : NAN;
}
