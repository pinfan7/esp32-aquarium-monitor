#pragma once
#include "Models.h"
namespace WebUi {
bool begin(Readings& readings, Settings& settings);
void tick();
String ip();
bool calibrating();
}
