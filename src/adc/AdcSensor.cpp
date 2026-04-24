#include "adc/AdcSensor.h"

#include <cmath>

namespace adc {

AdcSensor::AdcSensor(IAdcDeviceDriver &driver, const AdcSensorConfig &config)
    : driver_(driver), config_(config) {}

bool AdcSensor::begin() { return driver_.begin(); }

SensorReading AdcSensor::read() {
  AdcSample sample{};
  if (config_.mode == AdcMeasurementMode::Differential && config_.negativeChannel >= 0) {
    sample = driver_.readDifferential(config_.positiveChannel,
                                      static_cast<uint8_t>(config_.negativeChannel));
  } else {
    sample = driver_.readSingleEnded(config_.positiveChannel);
  }

  SensorReading reading{
      .ok = sample.ok,
      .name = config_.name,
      .type = config_.type,
      .rawCode = sample.rawCode,
      .adcInputVoltage = sample.inputVoltage,
      .value = 0.0F,
      .unit = "?",
  };

  if (!sample.ok) {
    return reading;
  }

  const float scaledVoltage = sample.inputVoltage * dividerScale(config_.divider);

  switch (config_.type) {
    case SensorType::Voltage:
      reading.value = scaledVoltage;
      reading.unit = "V";
      break;
    case SensorType::Current: {
      const float shunt = config_.current.shuntOhms > 0.0F ? config_.current.shuntOhms : 0.1F;
      const float ampGain =
          config_.current.amplifierGain > 0.0F ? config_.current.amplifierGain : 1.0F;
      reading.value = scaledVoltage / (shunt * ampGain);
      reading.unit = "A";
      break;
    }
    case SensorType::Temperature: {
      float rThermistor = 0.0F;
      if (!resistanceFromVoltage(scaledVoltage, config_.thermistor, rThermistor) ||
          rThermistor <= 0.0F) {
        reading.ok = false;
        return reading;
      }

      const float t0K = config_.thermistor.nominalTemperatureC + 273.15F;
      const float beta = config_.thermistor.beta > 0.0F ? config_.thermistor.beta : 3950.0F;
      const float r0 = config_.thermistor.nominalResistanceOhms > 0.0F
                           ? config_.thermistor.nominalResistanceOhms
                           : 10000.0F;
      const float invT = (1.0F / t0K) + (1.0F / beta) * std::log(rThermistor / r0);
      const float temperatureC = (1.0F / invT) - 273.15F;
      reading.value = celsiusToRequestedUnit(temperatureC, config_.temperatureUnit);
      reading.unit = config_.temperatureUnit == TemperatureUnit::Fahrenheit
                         ? "F"
                         : (config_.temperatureUnit == TemperatureUnit::Kelvin ? "K" : "C");
      break;
    }
    default:
      reading.ok = false;
      return reading;
  }

  reading.value = reading.value * config_.calibrationGain + config_.calibrationOffset;
  return reading;
}

const AdcSensorConfig &AdcSensor::config() const { return config_; }

float AdcSensor::dividerScale(const VoltageDividerConfig &divider) {
  if (divider.topOhms <= 0.0F || divider.bottomOhms <= 0.0F) {
    return 1.0F;
  }

  const float denom = divider.bottomOhms;
  const float num = divider.topOhms + divider.bottomOhms;
  return num / denom;
}

bool AdcSensor::resistanceFromVoltage(float voltage, const ThermistorConfig &cfg,
                                      float &outResistance) {
  if (cfg.referenceVoltage <= 0.0F || cfg.seriesResistorOhms <= 0.0F || voltage <= 0.0F) {
    return false;
  }

  const float vref = cfg.referenceVoltage;
  if (voltage >= vref) {
    return false;
  }

  if (cfg.thermistorToGround) {
    outResistance = cfg.seriesResistorOhms * voltage / (vref - voltage);
  } else {
    outResistance = cfg.seriesResistorOhms * (vref - voltage) / voltage;
  }

  return outResistance > 0.0F;
}

float AdcSensor::celsiusToRequestedUnit(float celsius, TemperatureUnit unit) {
  switch (unit) {
    case TemperatureUnit::Celsius:
      return celsius;
    case TemperatureUnit::Fahrenheit:
      return celsius * 1.8F + 32.0F;
    case TemperatureUnit::Kelvin:
      return celsius + 273.15F;
    default:
      return celsius;
  }
}

}  // namespace adc
