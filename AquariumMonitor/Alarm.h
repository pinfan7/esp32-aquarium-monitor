#pragma once
#include "Models.h"
namespace Alarm {
void begin();
void evaluate(const Readings& r, const Settings& settings);
void reset();
void pauseForCalibration();
void tick();
void mute();
const char* state();
String detail();
bool active();
bool muted();
}
