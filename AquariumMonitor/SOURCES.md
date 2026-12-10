# Implementation references

The firmware is organized as an Arduino sketch with adjacent C++ modules.

- Arduino sketch specification: https://docs.arduino.cc/arduino-cli/sketch-specification/
- Espressif Arduino installation: https://docs.espressif.com/projects/arduino-esp32/en/latest/installing.html
- ESP32 ADC API: https://docs.espressif.com/projects/arduino-esp32/en/latest/api/adc.html
- ESP32 board package, normal index: https://espressif.github.io/arduino-esp32/package_esp32_index.json
- ESP32 board package, official China mirror index: https://espressif.github.io/arduino-esp32/package_esp32_index_cn.json
- DallasTemperature: https://github.com/milesburton/Arduino-Temperature-Control-Library
- Adafruit SSD1306: https://github.com/adafruit/Adafruit_SSD1306
- Original DFRobot SEN0244 specifications: https://wiki.dfrobot.com/sen0244

## TDS formula provenance

The actual local archive was read: `E:\92017\资料\GravityTDSExample.zip`, member `GravityTDSExample/GravityTDSExample.ino`.

That supplier example first compensates voltage using `V / (1 + 0.02 * (temperature - 25))`, then computes `(133.42 * V^3 - 255.86 * V^2 + 857.39 * V) * 0.5`. This firmware uses that order. It does not carry over the example's Uno-specific A1 pin, 5 V ADC reference or 1024-count conversion. ESP32 voltage sampling, trimmed averaging, module interfaces, storage and web UI are implemented separately here.

This differs from some GravityTDS library versions that compensate conductivity after the polynomial. Do not mix calibration coefficients from implementations with different compensation order. Recalibrate this version against your actual standard liquid.

Original supplier example notice retained for provenance:

> DFRobot Gravity: Analog TDS Sensor / Meter For Arduino. Created 2017-8-22. By Jason, jason.ling@dfrobot.com. GNU Lesser General Public License. See http://www.gnu.org/licenses/ for details. All above must be included in any redistribution.

The original product's electrical limits do not automatically validate a compatible module. The supplied archive contains example software, not proof of every purchased board's output range.

## Fish profile references

The built-in temperature and pH ranges are starting alarm ranges for common captive-bred aquarium fish. The source care guides explicitly note that wild-caught fish and individual species/strains may require different conditions.

- Goldfish: https://www.aqueon.com/resources/care-guides/goldfish
- Betta: https://www.aqueon.com/resources/care-guides/betta
- Guppy and other livebearers: https://www.aqueon.com/resources/care-guides/livebearer
- Angelfish: https://www.aqueon.com/resources/care-guides/angelfish
- Discus: https://www.aqueon.com/resources/care-guides/discus
- Tetras: https://www.aqueon.com/resources/care-guides/tetras
- Corydoras: https://www.aqueon.com/resources/care-guides/corydoras-catfish
- Danios: https://www.aqueon.com/resources/care-guides/danio
- Plecos: https://www.aqueon.com/resources/care-guides/plecostomus
- Rasboras: https://www.aqueon.com/resources/care-guides/rasboras

TDS is not the same measurement as GH, KH, or alkalinity, so the care-guide hardness values are not converted into TDS. The built-in TDS limits are conservative engineering starting points for this prototype and remain editable in the web UI. Species-specific husbandry, the breeder's source water, and measured aquarium stability take priority.

## Turbidity calibration

The supplied `GE_TS型浊度传感器_产品手册.pdf` was visually inspected in full. It specifies a 5 V optical transmission sensor whose output voltage falls as turbidity rises. Its production test compares 0% and 3.5% turbidity samples and reports a typical voltage difference, but it does not provide an NTU transfer equation. The firmware therefore does not pretend that the factory percentage curve is NTU.

NTU output is enabled only after the user records two real calibration points with the installed sensor and divider: clear water as 0 NTU and a certified standard liquid with a known NTU value. The firmware linearly interpolates between those points and preserves the raw ESP32 pin voltage for diagnosis. Re-recording the clear-water point invalidates the old NTU point so mismatched calibration pairs cannot be used.
