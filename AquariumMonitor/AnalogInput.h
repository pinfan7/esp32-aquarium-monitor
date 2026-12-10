#pragma once
#include <Arduino.h>
namespace AnalogInput {
void begin(uint8_t pin);
float readVolts(uint8_t pin);
bool usable(float volts);
}
