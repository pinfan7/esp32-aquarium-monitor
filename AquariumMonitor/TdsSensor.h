#pragma once
#include "Models.h"
namespace TdsSensor {
void begin();
float readVoltage();
float basePpm(float volts, float temperature);
bool calibrated(const Calibration& c);
float convert(float volts, float temperature, const Calibration& c);
}
