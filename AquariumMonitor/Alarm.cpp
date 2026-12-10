#include "Alarm.h"
#include "Config.h"

namespace {
uint8_t badCount = 0;
uint8_t goodCount = 0;
bool alarmOn = false;
bool quiet = false;
uint32_t mutedAt = 0;
const char* currentState = "SETUP";
String reason = "请完成校准并设置鱼种阈值";
void drive(bool on) {
  if (!Config::USE_BUZZER || !Config::FULL) return;
  const uint8_t level = (on != Config::BUZZER_ACTIVE_LOW) ? HIGH : LOW;
  digitalWrite(Config::BUZZER_PIN, level);
}
}

void Alarm::begin() {
  if (Config::USE_BUZZER && Config::FULL) {
    digitalWrite(Config::BUZZER_PIN, Config::BUZZER_ACTIVE_LOW ? HIGH : LOW);
    pinMode(Config::BUZZER_PIN, OUTPUT);
  }
  reset();
}
void Alarm::reset() {
  badCount = goodCount = 0;
  alarmOn = false;
  currentState = "SETUP";
  reason = "等待完整有效的测量和鱼种阈值";
  drive(false);
}
void Alarm::evaluate(const Readings& r, const Settings& settings) {
  const FishProfile& p = settings.fish[settings.activeFish];
  if (!validProfile(p)) {
    reset();
    reason = "请在网页确认当前鱼种的阈值";
    return;
  }
  // 没有浊度探头时，不影响温度、pH 和 TDS 的判定；未取得可靠读数时
  // 不把“缺失”误报成“越限”，蜂鸣器保持关闭。
  if (!r.sampled || millis() - r.sampledAt > Config::FRESH_MS ||
      !isfinite(r.temperature) || !isfinite(r.ph) ||
      (p.tdsMax > 0 && !isfinite(r.tds)) ||
      (Config::USE_TURBIDITY_ALARM && p.turbidityMax > 0 && !isfinite(r.turbidity))) {
    alarmOn = false;
    badCount = goodCount = 0;
    currentState = "CHECK";
    reason = "数据不完整：检查接线、校准和量程；无法判定水质";
    drive(false);
    return;
  }
  String exceeded;
  if (r.temperature < p.tempMin || r.temperature > p.tempMax) exceeded += "温度 ";
  if (r.ph < p.phMin || r.ph > p.phMax) exceeded += "pH ";
  if (p.tdsMax > 0 && r.tds > p.tdsMax) exceeded += "TDS ";
  if (Config::USE_TURBIDITY_ALARM && p.turbidityMax > 0 &&
      r.turbidity > p.turbidityMax) exceeded += "浊度 ";
  if (exceeded.length()) {
    goodCount = 0;
    if (badCount < Config::ALARM_SAMPLES) ++badCount;
    if (badCount >= Config::ALARM_SAMPLES) alarmOn = true;
    currentState = alarmOn ? "ALARM" : "PENDING";
    reason = exceeded + "超出设定范围";
  } else {
    badCount = 0;
    if (goodCount < Config::ALARM_SAMPLES) ++goodCount;
    if (goodCount >= Config::ALARM_SAMPLES) alarmOn = false;
    currentState = alarmOn ? "ALARM" : "OK";
    reason = alarmOn ? "读数已恢复，等待连续三次确认" : "当前有效读数在设定阈值内";
  }
}
void Alarm::pauseForCalibration() {
  reset();
  currentState = "CAL";
  reason = "校准中，水质报警暂停";
}
void Alarm::tick() {
  if (quiet && millis() - mutedAt >= Config::MUTE_MS) quiet = false;
  drive(alarmOn && !quiet && millis() % 1000 < 120);
}
void Alarm::mute() { quiet = true; mutedAt = millis(); drive(false); }
const char* Alarm::state() { return currentState; }
String Alarm::detail() { return reason; }
bool Alarm::active() { return alarmOn; }
bool Alarm::muted() { return quiet; }
