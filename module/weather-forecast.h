#pragma once

#include <array>
#include <cmath>
#include <string>

#include "esphome/components/json/json_util.h"
#include "esphome/core/time.h"

namespace bathtime {

struct ForecastDay {
  int date{};
  std::string am;
  std::string pm;
  float low{NAN};
  float high{NAN};
  float am_rain{NAN};
  float pm_rain{NAN};
  float pm10{NAN};
  float pm25{NAN};
};

class ForecastFeed {
 public:
  void update(const std::string &payload) {
    if (payload == this->payload_) {
      return;
    }
    this->payload_ = payload;
    this->days_ = {};
    if (payload.compare(0, 3, "v1:") != 0) {
      return;
    }

    const auto *data = reinterpret_cast<const uint8_t *>(payload.data() + 3);
    esphome::json::parse_json(data, payload.size() - 3, [this](JsonObject root) {
      const JsonArrayConst rows = root["days"].as<JsonArrayConst>();
      size_t index = 0;
      for (JsonObjectConst row : rows) {
        if (index == this->days_.size()) {
          break;
        }
        auto &day = this->days_[index++];
        day.date = row["date"] | 0;
        day.am = row["am"] | "";
        day.pm = row["pm"] | "";
        day.low = row["low"] | NAN;
        day.high = row["high"] | NAN;
        day.am_rain = row["am_rain"] | NAN;
        day.pm_rain = row["pm_rain"] | NAN;
        day.pm10 = row["pm10"] | NAN;
        day.pm25 = row["pm25"] | NAN;
      }
      return true;
    });
  }

  const ForecastDay *find(const esphome::ESPTime &day) const {
    const int key = day.year * 10000 + day.month * 100 + day.day_of_month;
    for (const auto &entry : this->days_) {
      if (entry.date == key && (!entry.am.empty() || !entry.pm.empty() ||
                                std::isfinite(entry.low) || std::isfinite(entry.high) ||
                                std::isfinite(entry.pm10) || std::isfinite(entry.pm25))) {
        return &entry;
      }
    }
    return nullptr;
  }

 private:
  std::string payload_;
  std::array<ForecastDay, 7> days_{};
};

}  // namespace bathtime
