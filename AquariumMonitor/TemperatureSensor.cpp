#include "TemperatureSensor.h"
#include "Config.h"
#include <OneWire.h>
#include <DallasTemperature.h>
#include <math.h>

namespace {
OneWire bus;
DallasTemperature sensor(&bus);
DeviceAddress address;
bool found = false;
bool converting = false;
uint32_t requestedAt = 0;
uint32_t lastGoodAt = 0;
float latest = NAN;
}

void TemperatureSensor::begin() {
  bus.begin(Config::TEMP_PIN); // Do not touch D4 when another test mode is selected.
  sensor.begin();
  found = sensor.getAddress(address, 0) && address[0] == 0x28;
  Serial.printf("[TEMP] DS18B20 %s on GPIO%u\n", found ? "found" : "NOT FOUND", Config::TEMP_PIN);
  if (!found) return;
  sensor.setResolution(address, 10);
  sensor.setWaitForConversion(false);
  sensor.requestTemperaturesByAddress(address);
  requestedAt = millis();
  converting = true;
}

void TemperatureSensor::tick() {
  if (!found) return; // Fix wiring with power off, then reset to discover again.
  const uint32_t now = millis();
  if (converting && now - requestedAt >= 200) {
    const float result = sensor.getTempC(address);
    latest = (result != DEVICE_DISCONNECTED_C && isfinite(result) &&
              result >= -55 && result <= 125) ? result : NAN;
    if (isfinite(latest)) lastGoodAt = now;
    converting = false;
  }
  if (!converting && now - requestedAt >= Config::SAMPLE_MS) {
    sensor.requestTemperaturesByAddress(address);
    requestedAt = now;
    converting = true;
  }
}

float TemperatureSensor::value() {
  return isfinite(latest) && millis() - lastGoodAt <= Config::FRESH_MS ? latest : NAN;
}
