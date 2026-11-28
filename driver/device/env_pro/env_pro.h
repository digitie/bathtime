#pragma once

#include <bme68x/bme68x.h>
#include <bsec_interface_multi.h>

#include "esphome/components/i2c/i2c.h"
#include "esphome/components/sensor/sensor.h"
#include "esphome/core/component.h"
#include "esphome/core/preferences.h"

namespace esphome::env_pro {

class EnvPro : public Component, public i2c::I2CDevice {
 public:
  void set_channels(sensor::Sensor *temperature, sensor::Sensor *humidity, sensor::Sensor *pressure, sensor::Sensor *iaq,
                    sensor::Sensor *co2, sensor::Sensor *voc, sensor::Sensor *accuracy);
  void setup() override;
  float get_setup_priority() const override { return setup_priority::DATA; }

 private:
  bool initialize_();
  void run_();
  bool configure_mode_(uint8_t mode);
  void read_sample_(int64_t timestamp_ns, uint8_t mode);
  void process_sample_(int64_t timestamp_ns, uint8_t mode, const bme68x_data &sample);
  void save_state_(uint8_t accuracy);
  void schedule_next_(uint32_t delay_ms);
  int64_t now_ns_();

  bme68x_dev device_{};
  bme68x_conf config_{};
  bsec_bme_settings_t settings_{};
  static constexpr size_t BSEC_INSTANCE_CAPACITY = 3272;
  alignas(uint64_t) uint8_t bsec_instance_[BSEC_INSTANCE_CAPACITY]{};
  uint8_t work_buffer_[BSEC_MAX_WORKBUFFER_SIZE]{};
  ESPPreferenceObject preference_{};
  sensor::Sensor *temperature_{};
  sensor::Sensor *humidity_{};
  sensor::Sensor *pressure_{};
  sensor::Sensor *iaq_{};
  sensor::Sensor *co2_{};
  sensor::Sensor *voc_{};
  sensor::Sensor *accuracy_{};
  uint32_t clock_last_ms_{0};
  uint64_t clock_offset_ms_{0};
  uint32_t last_save_ms_{0};
  uint8_t mode_{BME68X_SLEEP_MODE};
  bool saved_state_{false};
  bool initialized_{false};
};

}  // namespace esphome::env_pro
