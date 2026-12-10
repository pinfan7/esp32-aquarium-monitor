#include "PhSensor.h"
#include "AnalogInput.h"
#include "Config.h"

void PhSensor::begin() { AnalogInput::begin(Config::PH_PIN); }
float PhSensor::readVoltage() { return AnalogInput::readVolts(Config::PH_PIN); }
namespace {
bool validPoint(float volts, float ref) {
  return AnalogInput::usable(volts) && isfinite(ref) && ref >= 0 && ref <= 14;
}
bool separated(float v1, float r1, float v2, float r2) {
  return fabsf(v2 - v1) >= Config::PH_CAL_MIN_DELTA_V && fabsf(r2 - r1) >= 0.5f;
}
float interpolate(float volts, float v1, float r1, float v2, float r2) {
  return r1 + (volts - v1) * (r2 - r1) / (v2 - v1);
}
}

uint8_t PhSensor::pointCount(const Calibration& c) {
  if (!validPoint(c.phV1, c.phRef1) || !validPoint(c.phV2, c.phRef2) ||
      !separated(c.phV1, c.phRef1, c.phV2, c.phRef2)) return 0;
  if (validPoint(c.phV3, c.phRef3) &&
      separated(c.phV1, c.phRef1, c.phV3, c.phRef3) &&
      separated(c.phV2, c.phRef2, c.phV3, c.phRef3)) return 3;
  return 2;
}
bool PhSensor::calibrated(const Calibration& c) { return pointCount(c) >= 2; }
float PhSensor::convert(float pinVolts, const Calibration& c) {
  if (!AnalogInput::usable(pinVolts) || !calibrated(c)) return NAN;
  // Calibration and measurement both use the DIVIDED pin voltage: no extra x2.
  float volts[] = {c.phV1, c.phV2, c.phV3};
  float refs[] = {c.phRef1, c.phRef2, c.phRef3};
  const uint8_t count = pointCount(c);
  if (count == 3) {
    // Sort by voltage, then interpolate on the adjacent segment. This supports
    // interface boards whose voltage-to-pH slope has either polarity.
    for (uint8_t i = 0; i < 2; ++i) {
      for (uint8_t j = i + 1; j < 3; ++j) {
        if (volts[j] < volts[i]) {
          const float tv = volts[i], tr = refs[i];
          volts[i] = volts[j]; refs[i] = refs[j];
          volts[j] = tv; refs[j] = tr;
        }
      }
    }
  }
  const uint8_t first = count == 3 && pinVolts > volts[1] ? 1 : 0;
  const float ph = interpolate(pinVolts, volts[first], refs[first],
                               volts[first + 1], refs[first + 1]);
  return isfinite(ph) && ph >= 0 && ph <= 14 ? ph : NAN;
}
