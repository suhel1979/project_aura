#include "core/IndiaAqi.h"

#include <cmath>

namespace {

struct Breakpoint {
    float c_lo;
    float c_hi;
    int i_lo;
    int i_hi;
};

// CPCB breakpoints, written as continuous ranges so fractional readings
// between the published integer bands (e.g. 30.4 ug/m3) are interpolated.
constexpr Breakpoint kPm25[] = {
    {0.0f, 30.0f, 0, 50},
    {30.0f, 60.0f, 50, 100},
    {60.0f, 90.0f, 100, 200},
    {90.0f, 120.0f, 200, 300},
    {120.0f, 250.0f, 300, 400},
    {250.0f, 380.0f, 400, 500},
};

constexpr Breakpoint kPm10[] = {
    {0.0f, 50.0f, 0, 50},
    {50.0f, 100.0f, 50, 100},
    {100.0f, 250.0f, 100, 200},
    {250.0f, 350.0f, 200, 300},
    {350.0f, 430.0f, 300, 400},
    {430.0f, 510.0f, 400, 500},
};

template <size_t N>
int sub_index(const Breakpoint (&table)[N], float c) {
    if (!std::isfinite(c) || c < 0.0f) {
        return -1;
    }
    for (size_t i = 0; i < N; ++i) {
        const Breakpoint &b = table[i];
        if (c <= b.c_hi) {
            const float v = static_cast<float>(b.i_lo) +
                            (static_cast<float>(b.i_hi - b.i_lo) * (c - b.c_lo)) /
                                (b.c_hi - b.c_lo);
            return static_cast<int>(lroundf(v));
        }
    }
    // Past the top CPCB band the official index stops at 500. Keep going on
    // the Severe band's slope so extreme episodes are not flattened.
    const Breakpoint &top = table[N - 1];
    const float slope = static_cast<float>(top.i_hi - top.i_lo) / (top.c_hi - top.c_lo);
    return static_cast<int>(lroundf(static_cast<float>(top.i_hi) + slope * (c - top.c_hi)));
}

} // namespace

namespace IndiaAqi {

int subIndexPm25(float ugm3) { return sub_index(kPm25, ugm3); }
int subIndexPm10(float ugm3) { return sub_index(kPm10, ugm3); }

Category categoryFromValue(int value) {
    if (value < 0) return Category::Invalid;
    if (value <= 50) return Category::Good;
    if (value <= 100) return Category::Satisfactory;
    if (value <= 200) return Category::Moderate;
    if (value <= 300) return Category::Poor;
    if (value <= 400) return Category::VeryPoor;
    return Category::Severe;
}

const char *categoryName(Category category) {
    switch (category) {
        case Category::Good: return "Good";
        case Category::Satisfactory: return "Satisfactory";
        case Category::Moderate: return "Moderate";
        case Category::Poor: return "Poor";
        case Category::VeryPoor: return "Very Poor";
        case Category::Severe: return "Severe";
        case Category::Invalid:
        default: return "Unavailable";
    }
}

Result evaluate(const SensorData &data) {
    Result result{};
    const int pm25 = data.pm25_valid ? subIndexPm25(data.pm25) : -1;
    const int pm10 = data.pm10_valid ? subIndexPm10(data.pm10) : -1;
    if (pm25 < 0 && pm10 < 0) {
        return result;
    }
    result.valid = true;
    result.pm25_dominant = pm25 >= pm10;
    result.value = result.pm25_dominant ? pm25 : pm10;
    result.category = categoryFromValue(result.value);
    return result;
}

} // namespace IndiaAqi
