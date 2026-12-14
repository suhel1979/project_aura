#pragma once

// US EPA Air Quality Index from particulate readings (2024 PM2.5 breakpoints).
//
// Like IndiaAqi, it is computed from the current readings (no NowCast or
// 24-hour averaging) and is not capped at 500: past the top band the index
// keeps rising on the Hazardous band's slope.

#include "config/AppData.h"

namespace UsAqi {

enum class Category : unsigned char {
    Invalid = 0,
    Good,                 //   0 - 50
    Moderate,             //  51 - 100
    UnhealthySensitive,   // 101 - 150
    Unhealthy,            // 151 - 200
    VeryUnhealthy,        // 201 - 300
    Hazardous,            // 301+
};

struct Result {
    bool valid = false;
    int value = 0;
    Category category = Category::Invalid;
    bool pm25_dominant = false;
};

int subIndexPm25(float ugm3);
int subIndexPm10(float ugm3);

Category categoryFromValue(int value);
const char *categoryName(Category category);

Result evaluate(const SensorData &data);

} // namespace UsAqi
