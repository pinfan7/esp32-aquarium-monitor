#include "Storage.h"
#include <Preferences.h>

namespace {
Preferences preferences;
bool ready = false;
constexpr char KEY[] = "settings";

struct LegacyCalibration {
  float phV1;
  float phRef1;
  float phV2;
  float phRef2;
  float tdsK;
  float cleanV;
};

// v1/v2: 3 fish profiles. v3: 10 fish profiles. Keep both layouts so this
// firmware can add pH point 3 and NTU calibration without erasing old data.
struct LegacySettingsV2 {
  uint32_t version;
  LegacyCalibration calibration;
  FishProfile fish[3];
  uint8_t activeFish;
};
struct LegacySettingsV3 {
  uint32_t version;
  LegacyCalibration calibration;
  FishProfile fish[FISH_PROFILE_COUNT];
  uint8_t activeFish;
};

void copyLegacyCalibration(const LegacyCalibration& source, Calibration& target) {
  target.phV1 = source.phV1; target.phRef1 = source.phRef1;
  target.phV2 = source.phV2; target.phRef2 = source.phRef2;
  target.tdsK = source.tdsK; target.cleanV = source.cleanV;
}
}

bool Storage::begin(Settings& settings) {
  ready = preferences.begin("fishmod1", false);
  if (!ready) return false;
  const size_t storedSize = preferences.getBytesLength(KEY);
  if (storedSize == sizeof(LegacySettingsV2)) {
    LegacySettingsV2 saved;
    if (preferences.getBytes(KEY, &saved, sizeof(saved)) != sizeof(saved)) return false;
    if ((saved.version != 1 && saved.version != 2) || saved.activeFish >= 3) return true;
    Settings migrated;
    copyLegacyCalibration(saved.calibration, migrated.calibration);
    migrated.activeFish = saved.activeFish;
    for (uint8_t i = 0; i < 3; ++i) {
      if (validProfile(saved.fish[i])) migrated.fish[i] = saved.fish[i];
    }
    settings = migrated;
    return preferences.putBytes(KEY, &settings, sizeof(settings)) == sizeof(settings);
  }
  if (storedSize == sizeof(LegacySettingsV3)) {
    LegacySettingsV3 saved;
    if (preferences.getBytes(KEY, &saved, sizeof(saved)) != sizeof(saved)) return false;
    if (saved.version != 3 || saved.activeFish >= FISH_PROFILE_COUNT) return true;
    Settings migrated;
    copyLegacyCalibration(saved.calibration, migrated.calibration);
    migrated.activeFish = saved.activeFish;
    for (uint8_t i = 0; i < FISH_PROFILE_COUNT; ++i) {
      if (validProfile(saved.fish[i])) migrated.fish[i] = saved.fish[i];
    }
    settings = migrated;
    return preferences.putBytes(KEY, &settings, sizeof(settings)) == sizeof(settings);
  }
  if (storedSize != sizeof(Settings)) return true;
  Settings saved;
  if (preferences.getBytes(KEY, &saved, sizeof(saved)) != sizeof(saved)) return false;
  if (saved.version != 4 || saved.activeFish >= FISH_PROFILE_COUNT) return true;
  for (uint8_t i = 0; i < FISH_PROFILE_COUNT; ++i) {
    if (saved.fish[i].confirmed && !validProfile(saved.fish[i])) return true;
  }
  settings = saved;
  return true;
}

bool Storage::save(const Settings& settings) {
  return ready && preferences.putBytes(KEY, &settings, sizeof(settings)) == sizeof(settings);
}
bool Storage::available() { return ready; }
