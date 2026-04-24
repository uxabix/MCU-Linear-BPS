#pragma once

#include <Arduino.h>

#include "adc/IAdcDeviceDriver.h"

namespace adc {

enum class SensorType : uint8_t {
  Voltage = 0,
  Current = 1,
  Temperature = 2,
};

enum class TemperatureUnit : uint8_t {
  Celsius = 0,
  Fahrenheit = 1,
  Kelvin = 2,
};

struct VoltageDividerConfig {
  float topOhms{0.0F};
  float bottomOhms{0.0F};
};

struct CurrentSenseConfig {
  float shuntOhms{0.1F};
  float amplifierGain{1.0F};
};

struct ThermistorConfig {
  float seriesResistorOhms{10000.0F};
  float nominalResistanceOhms{10000.0F};
  float nominalTemperatureC{25.0F};
  float beta{3950.0F};
  float referenceVoltage{3.3F};
  bool thermistorToGround{true};
};

struct AdcSensorConfig {
  const char *name{"sensor"};
  SensorType type{SensorType::Voltage};
  AdcMeasurementMode mode{AdcMeasurementMode::SingleEnded};
  uint8_t positiveChannel{0};
  int8_t negativeChannel{-1};

  float calibrationGain{1.0F};
  float calibrationOffset{0.0F};

  VoltageDividerConfig divider{};
  CurrentSenseConfig current{};
  ThermistorConfig thermistor{};
  TemperatureUnit temperatureUnit{TemperatureUnit::Celsius};
};

struct SensorReading {
  bool ok{false};
  const char *name{nullptr};
  SensorType type{SensorType::Voltage};
  int16_t rawCode{0};
  float adcInputVoltage{0.0F};
  float value{0.0F};
  const char *unit{"?"};
};

class AdcSensor {
 public:
  AdcSensor(IAdcDeviceDriver &driver, const AdcSensorConfig &config);

  bool begin();
  SensorReading read();
  const AdcSensorConfig &config() const;

 private:
  static float dividerScale(const VoltageDividerConfig &divider);
  static bool resistanceFromVoltage(float voltage, const ThermistorConfig &cfg, float &outResistance);
  static float celsiusToRequestedUnit(float celsius, TemperatureUnit unit);

  IAdcDeviceDriver &driver_;
  AdcSensorConfig config_;
};

}  // namespace adc
