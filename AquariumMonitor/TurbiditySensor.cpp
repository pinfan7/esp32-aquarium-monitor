#include "TurbiditySensor.h"
#include "AnalogInput.h"
#include "Config.h"

void TurbiditySensor::begin() { AnalogInput::begin(Config::TURBIDITY_PIN); }
float TurbiditySensor::readVoltage() { return AnalogInput::readVolts(Config::TURBIDITY_PIN); }
bool TurbiditySensor::baselineCalibrated(const Calibration& c) {
  return AnalogInput::usable(c.cleanV);
}
bool TurbiditySensor::calibrated(const Calibration& c) {
  return baselineCalibrated(c) && AnalogInput::usable(c.turbStdV) &&
    isfinite(c.turbStdNtu) && c.turbStdNtu > 0 && c.turbStdNtu <= 2000 &&
    c.cleanV - c.turbStdV > 0.01f;
}
float TurbiditySensor::relativeChange(float pinVolts, const Calibration& c) {
  if (!AnalogInput::usable(pinVolts) || !baselineCalibrated(c)) return NAN;
  return 100.0f * fabsf(pinVolts - c.cleanV) / c.cleanV;
}
float TurbiditySensor::convert(float pinVolts, const Calibration& c) {
  if (!AnalogInput::usable(pinVolts) || !calibrated(c)) return NAN;
  // The TS manual specifies only a falling optical voltage. NTU therefore
  // comes from the user's real 0-NTU and known-standard points, not a generic
  // factory polynomial. Linear interpolation also permits cautious extrapolation.
  const float ntu = c.turbStdNtu * (c.cleanV - pinVolts) /
                    (c.cleanV - c.turbStdV);
  return isfinite(ntu) && ntu <= 5000.0f ? fmaxf(0.0f, ntu) : NAN;
}
