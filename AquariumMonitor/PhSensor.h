#pragma once
#include "Models.h"
namespace PhSensor {
void begin();
float readVoltage();
bool calibrated(const Calibration& c);
uint8_t pointCount(const Calibration& c);
float convert(float pinVolts, const Calibration& c);
}
