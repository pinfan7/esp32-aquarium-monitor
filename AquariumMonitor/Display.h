#pragma once
#include "Models.h"
namespace Display {
bool begin();
void show(const Readings& readings, const Settings& settings, const char* state, const String& ip);
void showTurbidity(const Readings& readings);
void showTest();
bool available();
uint8_t address();
uint8_t probeBus();
}
