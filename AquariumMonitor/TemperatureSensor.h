#pragma once
#include <Arduino.h>
namespace TemperatureSensor {
void begin();
void tick();
float value();
}
