#include "WebUi.h"
#include "WebPage.h"
#include "Config.h"
#include "AnalogInput.h"
#include "PhSensor.h"
#include "TdsSensor.h"
#include "TurbiditySensor.h"
#include "Storage.h"
#include "Display.h"
#include "Alarm.h"
#include "App.h"
#include <WiFi.h>
#include <WebServer.h>
#include <stdlib.h>

namespace {
WebServer server(80);
Readings* readings = nullptr;
Settings* settings = nullptr;
bool started = false;
bool calibrationMode = false;
float stagedPhV1 = NAN;
float stagedPhRef1 = NAN;
uint32_t stagedAt = 0;

String numberJson(float value, unsigned int digits = 3) {
  return isfinite(value) ? String(value, digits) : String("null");
}
String quote(const String& value) {
  String result = "\"";
  for (size_t i = 0; i < value.length(); ++i) {
    const char c = value[i];
    if (c == '\\' || c == '"') { result += '\\'; result += c; }
    else if (c == '\n') result += "\\n";
    else if (c == '\r') result += "\\r";
    else if (static_cast<unsigned char>(c) >= 32) result += c;
  }
  return result + '"';
}
void respond(int code, const String& text) {
  server.sendHeader("Cache-Control", "no-store");
  server.send(code, "text/plain; charset=utf-8", text);
}
bool argumentFloat(const char* name, float& value) {
  if (!server.hasArg(name)) return false;
  const String raw = server.arg(name);
  if (!raw.length()) return false;
  char* end = nullptr;
  value = strtof(raw.c_str(), &end);
  return end != raw.c_str() && *end == '\0' && isfinite(value);
}
bool fresh() {
  return readings->sampled && millis() - readings->sampledAt <= Config::FRESH_MS;
}
bool commit(const Settings& candidate) {
  if (!Storage::save(candidate)) {
    respond(500, "保存失败，设置未生效。请查看串口中的 NVS 提示。");
    return false;
  }
  *settings = candidate;
  Alarm::reset();
  App::requestSample();
  return true;
}
void holdCalibration() {
  calibrationMode = true;
  Alarm::pauseForCalibration();
}
void clearStagedPh() {
  stagedPhV1 = stagedPhRef1 = NAN;
  stagedAt = 0;
}

void dataHandler() {
  const Readings& r = *readings;
  const Calibration& c = settings->calibration;
  const bool current = fresh();
  const char* state = Config::FULL ? (current ? Alarm::state() : "CHECK") : "WEB_TEST";
  String detail = Config::FULL ? (current ? Alarm::detail() : String("尚无新鲜采样数据"))
                               : String("网页独立测试；传感器未启用，不生成模拟读数");
  if (calibrationMode) { state = "CALIBRATING"; detail = "校准中，水质报警暂停；完成后点击结束校准"; }
  String json;
  json.reserve(1200);
  json = "{\"mode\":" + quote(Config::modeName());
  json += ",\"fish\":" + quote(fishName(settings->activeFish));
  json += ",\"state\":" + quote(state);
  json += ",\"detail\":" + quote(detail);
  json += ",\"temperature\":" + numberJson(current ? r.temperature : NAN);
  json += ",\"ph\":" + numberJson(current ? r.ph : NAN);
  json += ",\"tds\":" + numberJson(current ? r.tds : NAN);
  json += ",\"turbidity\":" + numberJson(current ? r.turbidity : NAN);
  json += ",\"turbidityChange\":" + numberJson(current ? r.turbidityChange : NAN);
  json += ",\"phV\":" + numberJson(current ? r.phV : NAN);
  json += ",\"tdsV\":" + numberJson(current ? r.tdsV : NAN);
  json += ",\"turbidityV\":" + numberJson(current ? r.turbidityV : NAN);
  json += ",\"ageMs\":" + (r.sampled ? String(millis() - r.sampledAt) : String("null"));
  json += ",\"oled\":" + String(Display::available() ? "true" : "false");
  json += ",\"storage\":" + String(Storage::available() ? "true" : "false");
  json += ",\"phCal\":" + String(PhSensor::calibrated(c) ? "true" : "false");
  json += ",\"phPoints\":" + String(PhSensor::pointCount(c));
  json += ",\"tdsCal\":" + String(TdsSensor::calibrated(c) ? "true" : "false");
  json += ",\"cleanCal\":" + String(TurbiditySensor::baselineCalibrated(c) ? "true" : "false");
  json += ",\"turbidityCal\":" + String(TurbiditySensor::calibrated(c) ? "true" : "false");
  json += ",\"muted\":" + String(Alarm::muted() ? "true" : "false");
  json += '}';
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json; charset=utf-8", json);
}

void profilesHandler() {
  String json = "{\"active\":" + String(settings->activeFish) + ",\"profiles\":[";
  for (uint8_t i = 0; i < FISH_PROFILE_COUNT; ++i) {
    if (i) json += ',';
    const FishProfile& p = settings->fish[i];
    json += "{\"confirmed\":" + String(p.confirmed ? "true" : "false") + ",\"values\":[";
    const float values[] = {p.tempMin, p.tempMax, p.phMin, p.phMax, p.tdsMax, p.turbidityMax};
    for (uint8_t j = 0; j < 6; ++j) { if (j) json += ','; json += numberJson(values[j]); }
    json += "]}";
  }
  json += "]}";
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json; charset=utf-8", json);
}

void profileHandler() {
  float id;
  float values[6];
  if (!argumentFloat("fish", id) || id < 0 || id >= FISH_PROFILE_COUNT || floorf(id) != id || server.arg("confirmed") != "1") {
    respond(400, "请选择有效鱼种并勾选阈值确认。"); return;
  }
  for (uint8_t i = 0; i < 6; ++i) {
    const String key = "v" + String(i);
    if (!argumentFloat(key.c_str(), values[i])) { respond(400, "六个阈值都必须填写有效数字。"); return; }
  }
  FishProfile p;
  p.tempMin = values[0]; p.tempMax = values[1];
  p.phMin = values[2]; p.phMax = values[3];
  p.tdsMax = values[4]; p.turbidityMax = values[5]; p.confirmed = true;
  if (!validProfile(p)) {
    respond(400, "阈值无效：水温 0–50 且下限小于上限；pH 0–14 且下限小于上限；TDS 上限 0–1000；浊度上限 0–2000 NTU（0 表示关闭）。"); return;
  }
  Settings candidate = *settings;
  candidate.activeFish = static_cast<uint8_t>(id);
  candidate.fish[candidate.activeFish] = p;
  if (commit(candidate)) respond(200, String("已保存并启用：") + fishName(candidate.activeFish));
}

void calibrationHandler() {
  if (!Config::FULL) { respond(409, "当前为网页独立测试。切换 Config.h 为 MODE_FULL、上传后再校准。"); return; }
  const String op = server.arg("op");
  if (op == "begin") {
    clearStagedPh();
    holdCalibration();
    respond(200, "已进入校准模式，水质报警暂停。请将探头放入对应标准液。"); return;
  }
  if (op == "finish") {
    calibrationMode = false;
    clearStagedPh();
    Alarm::reset(); App::requestSample();
    respond(200, "已结束校准。请将探头放回鱼缸；未完成的校准仍会显示 CHECK。"); return;
  }
  if (op == "reset") {
    Settings candidate = *settings;
    candidate.calibration = Calibration{};
    if (commit(candidate)) {
      clearStagedPh(); holdCalibration();
      respond(200, "全部校准已清除，鱼种阈值保留。请重新校准。");
    }
    return;
  }
  if (!fresh()) { respond(409, "尚无新鲜读数，请等待采样完成。"); return; }
  Settings candidate = *settings;
  Calibration& c = candidate.calibration;
  float ref;
  if (op == "ph1" || op == "ph2") {
    const float capturedPhV = PhSensor::readVoltage();
    readings->phV = capturedPhV;
    if (!argumentFloat("ref", ref) || ref < 0 || ref > 14 || !AnalogInput::usable(capturedPhV)) {
      respond(400, "pH 标称值或引脚电压无效。请检查接线、分压和标准液数值。"); return;
    }
    if (op == "ph1") {
      stagedPhV1 = capturedPhV; stagedPhRef1 = ref; stagedAt = millis();
      holdCalibration();
      respond(200, "pH 第一点已暂存（" + String(capturedPhV, 3) + " V）。冲洗探头，待第二种标准液稳定后记录第二点并保存。"); return;
    }
    if (!isfinite(stagedPhV1) || millis() - stagedAt > 30UL * 60UL * 1000UL) {
      respond(409, "请先重新记录 pH 第一点；暂存点未建立或已经超时。"); return;
    }
    c.phV1 = stagedPhV1; c.phRef1 = stagedPhRef1;
    c.phV2 = capturedPhV; c.phRef2 = ref;
    c.phV3 = NAN; c.phRef3 = NAN;
    if (PhSensor::pointCount(c) < 2) {
      const float deltaMv = fabsf(c.phV2 - c.phV1) * 1000.0f;
      respond(400, "两点电压只相差 " + String(deltaMv, 1) + " mV；至少需要 " +
                   String(Config::PH_CAL_MIN_DELTA_V * 1000.0f, 0) +
                   " mV。请确认已更换标准液并等待稳定。"); return;
    }
    if (commit(candidate)) {
      clearStagedPh(); holdCalibration();
      respond(200, "pH 两点校准已保存：" + String(c.phV1, 3) + " V / " +
                   String(c.phV2, 3) + " V，将按两点直线换算。");
    }
  } else if (op == "tds") {
    if (!argumentFloat("ref", ref) || ref <= 0 || ref > 1000) { respond(400, "请输入 0–1000 范围内且大于 0 的标准液 ppm 值。"); return; }
    const float base = TdsSensor::basePpm(readings->tdsV, readings->temperature);
    if (!isfinite(base) || base <= 1) { respond(400, "TDS 电压或水温无效。确保 DS18B20 与 TDS 探头在同一份标准液中。"); return; }
    c.tdsK = ref / base;
    if (!TdsSensor::calibrated(c)) { respond(400, "校准系数超出 0.25–4，请检查接线、量程和标准液单位。"); return; }
    if (commit(candidate)) { holdCalibration(); respond(200, "TDS 校准已保存。结束全部校准后，请恢复监测。"); }
  } else if (op == "clean") {
    c.cleanV = readings->turbidityV;
    c.turbStdV = c.turbStdNtu = NAN;
    if (!TurbiditySensor::baselineCalibrated(c)) { respond(400, "浊度引脚电压无效，无法记录 0 NTU 清水点。"); return; }
    if (commit(candidate)) { holdCalibration(); respond(200, "浊度清水点已保存为 0 NTU。请冲洗探头并放入已知 NTU 标准液。"); }
  } else if (op == "turbidity") {
    if (!argumentFloat("ref", ref) || ref <= 0 || ref > 2000) {
      respond(400, "请输入大于 0 且不超过 2000 的浊度标准液 NTU 值。"); return;
    }
    if (!TurbiditySensor::baselineCalibrated(c)) {
      respond(409, "请先用清水记录 0 NTU 校准点。"); return;
    }
    c.turbStdV = readings->turbidityV; c.turbStdNtu = ref;
    if (!TurbiditySensor::calibrated(c)) {
      respond(400, "标准液电压必须明显低于清水点；请检查接线、清洁探头并等待读数稳定。"); return;
    }
    if (commit(candidate)) { holdCalibration(); respond(200, "浊度两点校准已保存，实时页面将显示 NTU。"); }
  } else respond(400, "未知校准操作。");
}
}

bool WebUi::begin(Readings& r, Settings& s) {
  readings = &r; settings = &s;
  WiFi.mode(WIFI_AP);
  const IPAddress address(192, 168, 4, 1), mask(255, 255, 255, 0);
  if (!WiFi.softAPConfig(address, address, mask) || !WiFi.softAP(Config::AP_SSID, Config::AP_PASSWORD)) {
    Serial.println("[WEB] Access point failed to start"); return false;
  }
  server.on("/", HTTP_GET, [] { server.send_P(200, "text/html; charset=utf-8", WEB_PAGE); });
  server.on("/data", HTTP_GET, dataHandler);
  server.on("/profiles", HTTP_GET, profilesHandler);
  server.on("/profile", HTTP_POST, profileHandler);
  server.on("/cal", HTTP_POST, calibrationHandler);
  server.on("/mute", HTTP_POST, [] { Alarm::mute(); respond(200, "已静音五分钟，网页报警状态仍保留。"); });
  server.onNotFound([] { respond(404, "未找到此接口"); });
  server.begin(); started = true;
  Serial.printf("[WEB] SSID=%s password=%s http://%s\n", Config::AP_SSID, Config::AP_PASSWORD, ip().c_str());
  return true;
}
void WebUi::tick() { if (started) server.handleClient(); }
String WebUi::ip() { return started ? WiFi.softAPIP().toString() : String("offline"); }
bool WebUi::calibrating() { return calibrationMode; }
