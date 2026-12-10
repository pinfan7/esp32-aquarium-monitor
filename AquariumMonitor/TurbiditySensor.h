#pragma once
#include "Models.h"
namespace TurbiditySensor {
void begin();
float readVoltage();
bool baselineCalibrated(const Calibration& c);
bool calibrated(const Calibration& c);
float relativeChange(float pinVolts, const Calibration& c);
float convert(float pinVolts, const Calibration& c);
}
