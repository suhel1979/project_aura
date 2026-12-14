#pragma once

// India National Air Quality Index (CPCB NAQI) from particulate readings.
//
// Aura's own AirQualityEngine score is a 0-100 comfort index that saturates
// around PM2.5 = 83 ug/m3. This module adds the 0-500 CPCB scale that Indian
// AQI apps and dashboards report, so the device can be compared with them.
// Unlike the official index, values are not capped at 500: readings past the
// top band are extended on the Severe band's slope.
//
// The official NAQI uses 24-hour averages; this is computed from the current
// SEN66 readings, so it tracks faster than the published city figure.

#include "config/AppData.h"

namespace IndiaAqi {

enum class Category : unsigned char {
    Invalid = 0,
    Good,          //   0 - 50
    Satisfactory,  //  51 - 100
    Moderate,      // 101 - 200
    Poor,          // 201 - 300
    VeryPoor,      // 301 - 400
    Severe,        // 401+ (uncapped)
};

struct Result {
    bool valid = false;
    int value = 0;
    Category category = Category::Invalid;
    bool pm25_dominant = false;
};

// Sub-index for one pollutant; returns -1 when the input is not usable.
int subIndexPm25(float ugm3);
int subIndexPm10(float ugm3);

Category categoryFromValue(int value);
const char *categoryName(Category category);

// NAQI = worst sub-index among the available particulate readings.
Result evaluate(const SensorData &data);

} // namespace IndiaAqi
