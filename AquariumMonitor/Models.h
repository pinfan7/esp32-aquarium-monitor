#pragma once
#include <Arduino.h>
#include <math.h>

struct Calibration {
  float phV1 = NAN;
  float phRef1 = NAN;
  float phV2 = NAN;
  float phRef2 = NAN;
  float phV3 = NAN;
  float phRef3 = NAN;
  float tdsK = NAN;
  float cleanV = NAN;       // 0 NTU / clear-water point
  float turbStdV = NAN;     // known turbidity standard voltage
  float turbStdNtu = NAN;   // standard value entered by the user
};

struct FishProfile {
  float tempMin = 0;
  float tempMax = 0;
  float phMin = 0;
  float phMax = 0;
  float tdsMax = 0;       // 0 disables only this comparison
  float turbidityMax = 0; // Calibrated NTU; 0 disables only this comparison
  bool confirmed = false;
};

constexpr uint8_t FISH_PROFILE_COUNT = 10;

struct Settings {
  uint32_t version = 4;
  Calibration calibration;
  // 初始报警范围，可在网页中按实际鱼种、饲养条件和标定结果修改。
  // 浊度上限为 0：在探头与清水基线就绪前不参与报警。
  FishProfile fish[FISH_PROFILE_COUNT] = {
    {20.0f, 23.5f, 7.0f, 8.4f, 500.0f, 0.0f, true}, // 金鱼（文种/蛋种）
    {24.5f, 29.5f, 6.8f, 7.5f, 300.0f, 0.0f, true}, // 斗鱼
    {23.0f, 26.0f, 7.0f, 8.4f, 500.0f, 0.0f, true}, // 孔雀鱼
    {25.5f, 29.0f, 6.8f, 7.8f, 400.0f, 0.0f, true}, // 神仙鱼
    {28.0f, 30.0f, 6.0f, 7.0f, 250.0f, 0.0f, true}, // 七彩神仙
    {24.0f, 27.0f, 6.8f, 7.8f, 350.0f, 0.0f, true}, // 灯科鱼（多数人工繁殖种）
    {23.5f, 26.5f, 7.0f, 8.0f, 400.0f, 0.0f, true}, // 鼠鱼（多数人工繁殖种）
    {21.0f, 25.5f, 7.0f, 7.8f, 500.0f, 0.0f, true}, // 斑马鱼
    {23.5f, 26.5f, 7.0f, 8.0f, 500.0f, 0.0f, true}, // 异型鱼（多数人工繁殖种）
    {24.0f, 27.0f, 6.8f, 7.8f, 350.0f, 0.0f, true}  // 三角灯（人工繁殖）
  };
  uint8_t activeFish = 0;
};

struct Readings {
  float temperature = NAN;
  float ph = NAN;
  float tds = NAN;
  float turbidity = NAN;       // calibrated NTU; NAN until two-point calibration
  float turbidityChange = NAN;
  float phV = NAN;         // Voltage AT THE ESP32 PIN, after divider
  float tdsV = NAN;
  float turbidityV = NAN;  // Voltage AT THE ESP32 PIN, after divider
  uint32_t sampledAt = 0;
  bool sampled = false;
};

inline const char* fishName(uint8_t id) {
  const char* names[] = {
    "金鱼", "斗鱼", "孔雀鱼", "神仙鱼", "七彩神仙",
    "灯科鱼", "鼠鱼", "斑马鱼", "异型鱼", "三角灯"
  };
  return names[id < FISH_PROFILE_COUNT ? id : 0];
}
inline const char* fishAscii(uint8_t id) {
  const char* names[] = {
    "Goldfish", "Betta", "Guppy", "Angelfish", "Discus",
    "Tetra", "Corydoras", "Zebra danio", "Pleco", "Rasbora"
  };
  return names[id < FISH_PROFILE_COUNT ? id : 0];
}
inline bool validProfile(const FishProfile& p) {
  return p.confirmed && isfinite(p.tempMin) && isfinite(p.tempMax) &&
    p.tempMin >= 0 && p.tempMax <= 50 && p.tempMin < p.tempMax &&
    isfinite(p.phMin) && isfinite(p.phMax) && p.phMin >= 0 &&
    p.phMax <= 14 && p.phMin < p.phMax &&
    isfinite(p.tdsMax) && p.tdsMax >= 0 && p.tdsMax <= 1000 &&
    isfinite(p.turbidityMax) && p.turbidityMax >= 0 && p.turbidityMax <= 2000;
}
