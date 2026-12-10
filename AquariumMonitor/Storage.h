#pragma once
#include "Models.h"
namespace Storage {
bool begin(Settings& settings);
bool save(const Settings& settings);
bool available();
}
