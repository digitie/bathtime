#include "env_pro.h"

#include <iterator>

#include "esphome/core/hal.h"
#include "esphome/core/log.h"

namespace esphome::env_pro {

static constexpr const char *TAG = "env_pro";
static constexpr uint32_t RETRY_MS = 3000;
static constexpr int64_t NS_PER_MS = 1000000;
static constexpr uint16_t PARALLEL_PERIOD_MS = 140;
static constexpr uint32_t SAVE_INTERVAL_MS = 6 * 60 * 60 * 1000;
// BSEC2 state format v2.6.1, specific to the D1 Grove BME688.
static constexpr uint32_t STATE_KEY = 0xB6882610;
using StateBlob = uint8_t[BSEC_MAX_STATE_BLOB_SIZE];
static constexpr uint8_t AIR_QUALITY_PROFILE[] = {
#include <config/bme688/bme688_sel_33v_3s_4d/bsec_selectivity.txt>
};

void EnvPro::set_channels(sensor::Sensor *temperature, sensor::Sensor *humidity, sensor::Sensor *pressure,
                          sensor::Sensor *iaq, sensor::Sensor *co2, sensor::Sensor *voc, sensor::Sensor *accuracy) {
  this->temperature_ = temperature;
  this->humidity_ = humidity;
  this->pressure_ = pressure;
  this->iaq_ = iaq;
  this->co2_ = co2;
  this->voc_ = voc;
  this->accuracy_ = accuracy;
}

void EnvPro::setup() {
  this->preference_ = global_preferences->make_preference<StateBlob>(STATE_KEY, true);
  this->run_();
}

bool EnvPro::initialize_() {
  this->device_.intf = BME68X_I2C_INTF;
  this->device_.intf_ptr = this;
  this->device_.amb_temp = 25;
  this->device_.read = [](uint8_t reg, uint8_t *data, uint32_t size, void *context) {
    return static_cast<BME68X_INTF_RET_TYPE>(static_cast<EnvPro *>(context)->read_register(reg, data, size));
  };
  this->device_.write = [](uint8_t reg, const uint8_t *data, uint32_t size, void *context) {
    return static_cast<BME68X_INTF_RET_TYPE>(static_cast<EnvPro *>(context)->write_register(reg, data, size));
  };
  this->device_.delay_us = [](uint32_t period, void *) { delayMicroseconds(period); };
  const auto sensor_status = bme68x_init(&this->device_);
  if (sensor_status != BME68X_OK) {
    ESP_LOGW(TAG, "BME688 initialization failed (%d)", sensor_status);
    return false;
  }

  if (bsec_get_instance_size_m() > sizeof(this->bsec_instance_) || bsec_init_m(this->bsec_instance_) != BSEC_OK) {
    ESP_LOGW(TAG, "BSEC2 initialization failed");
    return false;
  }

  const auto profile_status = bsec_set_configuration_m(this->bsec_instance_, AIR_QUALITY_PROFILE,
                                                       sizeof(AIR_QUALITY_PROFILE), this->work_buffer_,
                                                       sizeof(this->work_buffer_));
  if (profile_status != BSEC_OK) {
    ESP_LOGW(TAG, "BSEC2 configuration failed (%d)", profile_status);
    return false;
  }

  StateBlob state{};
  if (this->preference_.load(&state)) {
    this->saved_state_ =
        bsec_set_state_m(this->bsec_instance_, state, sizeof(state), this->work_buffer_, sizeof(this->work_buffer_)) == BSEC_OK;
    this->last_save_ms_ = millis();
  }

  bsec_sensor_configuration_t outputs[] = {
      {BSEC_SAMPLE_RATE_LP, BSEC_OUTPUT_SENSOR_HEAT_COMPENSATED_TEMPERATURE},
      {BSEC_SAMPLE_RATE_LP, BSEC_OUTPUT_SENSOR_HEAT_COMPENSATED_HUMIDITY},
      {BSEC_SAMPLE_RATE_LP, BSEC_OUTPUT_RAW_PRESSURE},
      {BSEC_SAMPLE_RATE_LP, BSEC_OUTPUT_IAQ},
      {BSEC_SAMPLE_RATE_LP, BSEC_OUTPUT_CO2_EQUIVALENT},
      {BSEC_SAMPLE_RATE_LP, BSEC_OUTPUT_BREATH_VOC_EQUIVALENT},
  };
  bsec_sensor_configuration_t required[BSEC_MAX_PHYSICAL_SENSOR]{};
  uint8_t required_count = std::size(required);
  const auto status =
      bsec_update_subscription_m(this->bsec_instance_, outputs, std::size(outputs), required, &required_count);
  if (status != BSEC_OK) {
    ESP_LOGW(TAG, "BSEC2 subscription failed (%d)", status);
    return false;
  }

  this->settings_ = {};
  this->mode_ = BME68X_SLEEP_MODE;
  return true;
}

int64_t EnvPro::now_ns_() {
  const uint32_t current = millis();
  if (current < this->clock_last_ms_) {
    this->clock_offset_ms_ += UINT64_C(1) << 32;
  }
  this->clock_last_ms_ = current;
  return static_cast<int64_t>(this->clock_offset_ms_ + current) * NS_PER_MS;
}

void EnvPro::schedule_next_(uint32_t delay_ms) {
  this->set_timeout("bsec_control", delay_ms, [this]() { this->run_(); });
}

void EnvPro::run_() {
  if (!this->initialized_) {
    this->initialized_ = this->initialize_();
    if (!this->initialized_) {
      this->schedule_next_(RETRY_MS);
      return;
    }
  }

  const auto now = this->now_ns_();
  const auto status = bsec_sensor_control_m(this->bsec_instance_, now, &this->settings_);
  if (status < BSEC_OK) {
    ESP_LOGW(TAG, "BSEC2 control failed (%d)", status);
    this->schedule_next_(RETRY_MS);
    return;
  }

  const uint8_t mode = this->settings_.op_mode;
  if (!this->configure_mode_(mode)) {
    ESP_LOGW(TAG, "BME688 could not enter measurement mode %u", mode);
    this->initialized_ = false;
    this->schedule_next_(RETRY_MS);
    return;
  }

  if (this->settings_.trigger_measurement && mode != BME68X_SLEEP_MODE) {
    uint32_t read_after = PARALLEL_PERIOD_MS;
    if (mode == BME68X_FORCED_MODE) {
      const auto duration = bme68x_get_meas_dur(mode, &this->config_, &this->device_);
      read_after = (duration + 999U) / 1000U + this->settings_.heater_duration + 2U;
    }
    this->set_timeout("bsec_read", read_after, [this, now, mode]() { this->read_sample_(now, mode); });
  }

  const auto until_next = this->settings_.next_call - now;
  this->schedule_next_(until_next > 0 ? (until_next + NS_PER_MS - 1) / NS_PER_MS : RETRY_MS);
}

bool EnvPro::configure_mode_(uint8_t mode) {
  if (mode == BME68X_SLEEP_MODE) {
    if (this->mode_ != BME68X_SLEEP_MODE && bme68x_set_op_mode(mode, &this->device_) != BME68X_OK) {
      return false;
    }
    this->mode_ = mode;
    return true;
  }

  if (mode == BME68X_PARALLEL_MODE && this->mode_ == mode) {
    return true;
  }
  if (mode != BME68X_FORCED_MODE && mode != BME68X_PARALLEL_MODE) {
    return false;
  }

  this->config_.os_temp = this->settings_.temperature_oversampling;
  this->config_.os_hum = this->settings_.humidity_oversampling;
  this->config_.os_pres = this->settings_.pressure_oversampling;
  this->config_.odr = BME68X_ODR_NONE;
  if (bme68x_set_conf(&this->config_, &this->device_) != BME68X_OK) {
    return false;
  }

  bme68x_heatr_conf heater{};
  heater.enable = BME68X_ENABLE;
  if (mode == BME68X_FORCED_MODE) {
    heater.heatr_temp = this->settings_.heater_temperature;
    heater.heatr_dur = this->settings_.heater_duration;
  } else {
    const uint32_t duration = bme68x_get_meas_dur(mode, &this->config_, &this->device_) / 1000U;
    if (duration >= PARALLEL_PERIOD_MS || this->settings_.heater_profile_len == 0) {
      return false;
    }
    heater.heatr_temp_prof = this->settings_.heater_temperature_profile;
    heater.heatr_dur_prof = this->settings_.heater_duration_profile;
    heater.profile_len = this->settings_.heater_profile_len;
    heater.shared_heatr_dur = PARALLEL_PERIOD_MS - duration;
  }

  if (bme68x_set_heatr_conf(mode, &heater, &this->device_) != BME68X_OK ||
      bme68x_set_op_mode(mode, &this->device_) != BME68X_OK) {
    return false;
  }
  this->mode_ = mode;
  return true;
}

void EnvPro::read_sample_(int64_t timestamp_ns, uint8_t mode) {
  bme68x_data samples[3]{};
  uint8_t fields = 0;
  const auto result = bme68x_get_data(mode, samples, &fields, &this->device_);
  if (result < BME68X_OK) {
    ESP_LOGW(TAG, "BME688 read failed (%d)", result);
    this->initialized_ = false;
    return;
  }
  for (uint8_t i = 0; i < fields; ++i) {
    this->process_sample_(timestamp_ns, mode, samples[i]);
  }
}

void EnvPro::process_sample_(int64_t timestamp_ns, uint8_t mode, const bme68x_data &sample) {
  bsec_input_t inputs[BSEC_MAX_PHYSICAL_SENSOR]{};
  uint8_t count = 0;
  const auto add_input = [&](uint8_t id, float value) {
    if (this->settings_.process_data & (1U << (id - 1))) {
      inputs[count].sensor_id = id;
      inputs[count].signal = value;
      inputs[count].time_stamp = timestamp_ns;
      ++count;
    }
  };
  add_input(BSEC_INPUT_TEMPERATURE, sample.temperature);
  add_input(BSEC_INPUT_HUMIDITY, sample.humidity);
  add_input(BSEC_INPUT_PRESSURE, sample.pressure);
  add_input(BSEC_INPUT_HEATSOURCE, 0.0f);
  if ((sample.status & BME68X_GASM_VALID_MSK) != 0) {
    add_input(BSEC_INPUT_GASRESISTOR, sample.gas_resistance);
    add_input(BSEC_INPUT_PROFILE_PART, mode == BME68X_FORCED_MODE ? 0.0f : sample.gas_index);
  }
  if (count == 0) {
    return;
  }

  bsec_output_t results[BSEC_NUMBER_OUTPUTS]{};
  uint8_t size = std::size(results);
  const auto status = bsec_do_steps_m(this->bsec_instance_, inputs, count, results, &size);
  if (status < BSEC_OK) {
    ESP_LOGW(TAG, "BSEC2 calculation failed (%d)", status);
    return;
  }

  for (uint8_t i = 0; i < size; ++i) {
    const auto &value = results[i];
    switch (value.sensor_id) {
      case BSEC_OUTPUT_SENSOR_HEAT_COMPENSATED_TEMPERATURE:
        this->temperature_->publish_state(value.signal);
        break;
      case BSEC_OUTPUT_SENSOR_HEAT_COMPENSATED_HUMIDITY:
        this->humidity_->publish_state(value.signal);
        break;
      case BSEC_OUTPUT_RAW_PRESSURE:
        this->pressure_->publish_state(value.signal / 100.0f);
        break;
      case BSEC_OUTPUT_IAQ:
        this->iaq_->publish_state(value.signal);
        this->accuracy_->publish_state(value.accuracy);
        this->save_state_(value.accuracy);
        break;
      case BSEC_OUTPUT_CO2_EQUIVALENT:
        this->co2_->publish_state(value.signal);
        break;
      case BSEC_OUTPUT_BREATH_VOC_EQUIVALENT:
        this->voc_->publish_state(value.signal);
        break;
      default:
        break;
    }
  }
}

void EnvPro::save_state_(uint8_t accuracy) {
  const auto now = millis();
  if (accuracy != 3 || (this->saved_state_ && now - this->last_save_ms_ < SAVE_INTERVAL_MS)) {
    return;
  }
  this->last_save_ms_ = now;

  StateBlob state{};
  uint32_t length = 0;
  if (bsec_get_state_m(this->bsec_instance_, 0, state, sizeof(state), this->work_buffer_, sizeof(this->work_buffer_), &length) == BSEC_OK) {
    this->saved_state_ = this->preference_.save(&state);
  }
}

}  // namespace esphome::env_pro
