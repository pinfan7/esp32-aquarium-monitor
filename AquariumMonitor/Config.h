#pragma once
#include <Arduino.h>

// 默认保持 MODE_FULL，可直接使用全部功能。
// 排查单个模块时，才把 AQUARIUM_MODE 改成对应测试模式并重新上传。
// MODE_FULL=完整联调；其余模式只初始化对应硬件；MODE_WEB 不读取传感器。
#define MODE_FULL          0
#define MODE_TEMPERATURE   1
#define MODE_PH            2
#define MODE_TDS           3
#define MODE_TURBIDITY     4
#define MODE_OLED          5
#define MODE_WEB           6

#ifndef AQUARIUM_MODE
// 主程序：温度、pH、TDS/硬度参考、浊度、OLED、网页与报警全部启用。
#define AQUARIUM_MODE MODE_FULL
#endif

static_assert(AQUARIUM_MODE >= MODE_FULL && AQUARIUM_MODE <= MODE_WEB,
              "Unknown AQUARIUM_MODE in Config.h");

namespace Config {
constexpr uint8_t TEMP_PIN = 4;
constexpr uint8_t PH_PIN = 34;       // Po -> 10k/10k divider -> D34
constexpr uint8_t TDS_PIN = 35;      // A -> D35, only after confirming safe output
constexpr uint8_t TURBIDITY_PIN = 32;// A -> a separate 10k/10k divider -> D32
constexpr uint8_t OLED_SDA = 21;
constexpr uint8_t OLED_SCL = 22;
constexpr uint8_t BUZZER_PIN = 25;
constexpr bool USE_BUZZER = true;
constexpr bool BUZZER_ACTIVE_LOW = true;
// 浊度上限设为 0 时不报警；完成 NTU 两点校准并设置大于 0 的上限后参与判定。
constexpr bool USE_TURBIDITY_ALARM = true;
constexpr uint32_t SERIAL_BAUD = 115200;
constexpr uint32_t SAMPLE_MS = 2000;
constexpr uint32_t FRESH_MS = 6000;
constexpr uint8_t ALARM_SAMPLES = 3;
constexpr uint32_t MUTE_MS = 5UL * 60UL * 1000UL;
constexpr char AP_SSID[] = "Aquarium-ESP32";
constexpr char AP_PASSWORD[] = "Aquarium123";
// A software acceptance band, NOT electrical protection or unplug detection.
constexpr float ADC_MIN_V = 0.15f;
constexpr float ADC_MAX_V = 2.60f;
// Two pH calibration points must differ by at least this much at GPIO34.
// 10 mV rejects the measured ~5 mV noise while supporting low-gain interface boards.
constexpr float PH_CAL_MIN_DELTA_V = 0.010f;

constexpr bool FULL = AQUARIUM_MODE == MODE_FULL;
constexpr bool TEMP = FULL || AQUARIUM_MODE == MODE_TEMPERATURE;
constexpr bool PH = FULL || AQUARIUM_MODE == MODE_PH;
constexpr bool TDS = FULL || AQUARIUM_MODE == MODE_TDS;
constexpr bool TURBIDITY = FULL || AQUARIUM_MODE == MODE_TURBIDITY;
// 浊度测试模式同时启用 OLED：传感器有正常电压输出时，
// 屏幕会显示实时电压、相对变化和信号状态。
constexpr bool OLED = FULL || AQUARIUM_MODE == MODE_OLED || AQUARIUM_MODE == MODE_TURBIDITY;
constexpr bool WEB = FULL || AQUARIUM_MODE == MODE_WEB;
inline const char* modeName() {
  const char* names[] = {"FULL", "TEMPERATURE", "PH", "TDS", "TURBIDITY", "OLED", "WEB"};
  return names[AQUARIUM_MODE];
}
}
