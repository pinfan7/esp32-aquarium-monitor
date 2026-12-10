#include "App.h"
#include "Config.h"
#include "Models.h"
#include "AnalogInput.h"
#include "TemperatureSensor.h"
#include "PhSensor.h"
#include "TdsSensor.h"
#include "TurbiditySensor.h"
#include "Display.h"
#include "Storage.h"
#include "Alarm.h"
#include "WebUi.h"

namespace {
Settings settings;
Readings readings;
uint32_t lastSample = 0;
uint32_t lastDisplay = 0;
bool immediate = false;

void printNumber(const char* label, float value, uint8_t digits = 3) {
  Serial.print(label);
  if (isfinite(value)) Serial.print(value, digits); else Serial.print("--");
}

void sample() {
  if (Config::TEMP) readings.temperature = TemperatureSensor::value();
  if (Config::PH) {
    readings.phV = PhSensor::readVoltage();
    readings.ph = PhSensor::convert(readings.phV, settings.calibration);
  }
  if (Config::TDS) {
    readings.tdsV = TdsSensor::readVoltage();
    // Full mode NEVER substitutes a made-up temperature.
    readings.tds = TdsSensor::convert(readings.tdsV, readings.temperature, settings.calibration);
  }
  if (Config::TURBIDITY) {
    readings.turbidityV = TurbiditySensor::readVoltage();
    readings.turbidityChange = TurbiditySensor::relativeChange(readings.turbidityV, settings.calibration);
    readings.turbidity = TurbiditySensor::convert(readings.turbidityV, settings.calibration);
  }
  readings.sampledAt = millis();
  readings.sampled = Config::TEMP || Config::PH || Config::TDS || Config::TURBIDITY;
  if (Config::FULL) {
    if (WebUi::calibrating()) Alarm::pauseForCalibration();
    else Alarm::evaluate(readings, settings);
  }
}

void printStatus() {
  Serial.printf("[%s] t=%lus", Config::modeName(), millis() / 1000UL);
  if (Config::TEMP) printNumber(" temp_C=", readings.temperature, 2);
  if (Config::PH) {
    printNumber(" pin_V=", readings.phV);
    printNumber(" pH=", readings.ph, 2);
    Serial.printf(" voltage=%s cal=%s", AnalogInput::usable(readings.phV) ? "IN_BAND" : "CHECK",
      PhSensor::calibrated(settings.calibration) ? "YES" : "NO");
  }
  if (Config::TDS) {
    printNumber(" tds_pin_V=", readings.tdsV);
    if (Config::FULL) printNumber(" TDS_ppm=", readings.tds, 1);
    else {
      printNumber(" UNCAL_ESTIMATE_at_ASSUMED_25C_ppm=", TdsSensor::basePpm(readings.tdsV, 25), 1);
      Serial.print(" (signal test only; no real temperature or calibration)");
    }
  }
  if (Config::TURBIDITY) {
    printNumber(" turb_pin_V=", readings.turbidityV);
    printNumber(" relative_change_pct=", readings.turbidityChange, 1);
    printNumber(" turbidity_NTU=", readings.turbidity, 1);
    Serial.printf(" cal=%s", TurbiditySensor::calibrated(settings.calibration) ? "YES" : "NO");
  }
  if (AQUARIUM_MODE == MODE_OLED) {
    const uint8_t busError = Display::probeBus();
    Serial.printf(" init=%s addr=0x%02X i2c=%s err=%u clock=100kHz",
      Display::available() ? "YES" : "NO", Display::address(),
      busError == 0 ? "ACK" : (busError == 255 ? "NO_ADDRESS" : "FAIL"), busError);
  }
  if (Config::WEB) { Serial.print(" IP="); Serial.print(WebUi::ip()); }
  if (Config::FULL) { Serial.print(" state="); Serial.print(Alarm::state()); }
  Serial.println();
}
}

void App::begin() {
  Serial.begin(Config::SERIAL_BAUD);
  delay(300);
  Serial.printf("\nAquarium modular firmware | mode=%s\n", Config::modeName());
  Serial.println("Select one MODE in Config.h. Unused sensors are not initialized.");
  if (!Storage::begin(settings)) Serial.println("[NVS] Storage initialization/read failed");
  if (Config::TEMP) TemperatureSensor::begin();
  if (Config::PH) PhSensor::begin();
  if (Config::TDS) TdsSensor::begin();
  if (Config::TURBIDITY) TurbiditySensor::begin();
  if (Config::OLED) Display::begin();
  if (Config::FULL) Alarm::begin();
  if (Config::WEB) WebUi::begin(readings, settings);
  lastSample = millis();
  // 上电后立即采样，避免浊度模式先等待一个完整采样周期才显示数据。
  immediate = true;
}

void App::tick() {
  if (Config::TEMP) TemperatureSensor::tick();
  if (Config::WEB) WebUi::tick();
  if (immediate || millis() - lastSample >= Config::SAMPLE_MS) {
    immediate = false;
    lastSample = millis();
    sample();
    printStatus();
  }
  if (Config::FULL) Alarm::tick();
  if (Config::OLED && millis() - lastDisplay >= 1000) {
    lastDisplay = millis();
    if (Config::FULL) Display::show(readings, settings, Alarm::state(), WebUi::ip());
    else if (AQUARIUM_MODE == MODE_TURBIDITY) Display::showTurbidity(readings);
    else Display::showTest();
  }
  delay(1);
}
void App::requestSample() { immediate = true; }
