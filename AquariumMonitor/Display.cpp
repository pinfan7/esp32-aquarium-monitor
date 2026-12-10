#include "Display.h"
#include "Config.h"
#include "AnalogInput.h"
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

namespace {
// The library changes Wire's clock during every transfer. Set both clocks
// explicitly so the module really stays at 100 kHz while drawing as well.
Adafruit_SSD1306 screen(128, 64, &Wire, -1, 100000UL, 100000UL);
bool ready = false;
uint8_t detectedAddress = 0;
void startFrame() {
  screen.clearDisplay();
  screen.setTextSize(1);
  screen.setTextColor(SSD1306_WHITE);
  screen.setTextWrap(false);
  screen.setCursor(0, 0);
}
void number(const char* label, float value, uint8_t digits, const char* unit) {
  screen.print(label);
  if (isfinite(value)) screen.print(value, digits); else screen.print("--");
  screen.println(unit);
}
}

bool Display::begin() {
  Wire.begin(Config::OLED_SDA, Config::OLED_SCL);
  Wire.setClock(100000);
  Wire.setTimeOut(50);
  const uint8_t candidates[] = {0x3C, 0x3D};
  for (uint8_t addr : candidates) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) { detectedAddress = addr; break; }
  }
  ready = detectedAddress && screen.begin(SSD1306_SWITCHCAPVCC, detectedAddress, true, false);
  Serial.printf("[OLED] %s address=0x%02X SDA=%u SCL=%u\n",
    ready ? "initialized (check screen visually)" : "NOT FOUND/INIT FAILED",
    detectedAddress, Config::OLED_SDA, Config::OLED_SCL);
  if (ready) showTest();
  return ready;
}

void Display::showTest() {
  if (!ready) return;
  startFrame();
  screen.println("OLED TEST - SSD1306");
  screen.println("128 x 64 / I2C");
  screen.print("Address: 0x"); screen.println(detectedAddress, HEX);
  screen.println("SDA=21  SCL=22");
  screen.println("Power: 3V3 + GND");
  screen.print("Uptime: "); screen.print(millis() / 1000); screen.println("s");
  screen.drawRect(0, 50, 128, 14, SSD1306_WHITE);
  screen.fillRect(2, 52, 1 + (millis() / 1000) % 123, 10, SSD1306_WHITE);
  screen.display();
}

void Display::show(const Readings& r, const Settings& s, const char* state, const String& ip) {
  if (!ready) return;
  startFrame();
  screen.print("Fish: "); screen.println(fishAscii(s.activeFish));
  number("Temp: ", r.temperature, 1, " C");
  number("pH:   ", r.ph, 2, "");
  number("TDS:  ", r.tds, 0, " ppm");
  number("Turb: ", r.turbidity, 1, " NTU");
  screen.print("State: "); screen.println(state);
  screen.println(ip);
  screen.print("Up: "); screen.print(millis() / 1000); screen.println("s");
  screen.display();
}

void Display::showTurbidity(const Readings& r) {
  if (!ready) return;
  const bool signalOk = AnalogInput::usable(r.turbidityV);
  startFrame();
  screen.println("TURBIDITY MONITOR");
  screen.print("Signal: "); screen.println(signalOk ? "OK" : "CHECK");
  number("Pin:    ", r.turbidityV, 3, " V");
  number("NTU:    ", r.turbidity, 1, "");
  number("Change: ", r.turbidityChange, 1, " %");
  screen.println("Valid: 0.15-2.60 V");
  screen.println("ADC: GPIO32");
  screen.print("Up: "); screen.print(millis() / 1000); screen.println("s");
  screen.display();
}
bool Display::available() { return ready; }
uint8_t Display::address() { return detectedAddress; }
uint8_t Display::probeBus() {
  if (!detectedAddress) return 255; // No address was discovered at startup.
  Wire.beginTransmission(detectedAddress);
  return Wire.endTransmission(); // ACK checks the bus, not the visible pixels.
}
