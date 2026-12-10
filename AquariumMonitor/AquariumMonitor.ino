// Arduino entry point. Open this file; Arduino also compiles the adjacent .cpp files.
// The release defaults to MODE_FULL. Use a single-sensor mode in Config.h only for troubleshooting.
#include "App.h"

void setup() {
  App::begin();
}

void loop() {
  App::tick();
}
