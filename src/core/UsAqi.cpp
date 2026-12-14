#include "core/UsAqi.h"

#include <cmath>

namespace {

struct Breakpoint {
    float c_lo;
    float c_hi;
    int i_lo;
    int i_hi;
};

// EPA breakpoints (PM2.5 as revised in 2024), written as continuous ranges.
constexpr Breakpoint kPm25[] = {
    {0.0f, 9.0f, 0, 50},
    {9.0f, 35.4f, 50, 100},
    {35.4f, 55.4f, 100, 150},
    {55.4f, 125.4f, 150, 200},
    {125.4f, 225.4f, 200, 300},
    {225.4f, 325.4f, 300, 500},
};

constexpr Breakpoint kPm10[] = {
    {0.0f, 54.0f, 0, 50},
    {54.0f, 154.0f, 50, 100},
    {154.0f, 254.0f, 100, 150},
    {254.0f, 354.0f, 150, 200},
    {354.0f, 424.0f, 200, 300},
    {424.0f, 604.0f, 300, 500},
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
    const Breakpoint &top = table[N - 1];
    const float slope = static_cast<float>(top.i_hi - top.i_lo) / (top.c_hi - top.c_lo);
    return static_cast<int>(lroundf(static_cast<float>(top.i_hi) + slope * (c - top.c_hi)));
}

} // namespace

namespace UsAqi {

int subIndexPm25(float ugm3) { return sub_index(kPm25, ugm3); }
int subIndexPm10(float ugm3) { return sub_index(kPm10, ugm3); }

Category categoryFromValue(int value) {
    if (value < 0) return Category::Invalid;
    if (value <= 50) return Category::Good;
    if (value <= 100) return Category::Moderate;
    if (value <= 150) return Category::UnhealthySensitive;
    if (value <= 200) return Category::Unhealthy;
    if (value <= 300) return Category::VeryUnhealthy;
    return Category::Hazardous;
}

const char *categoryName(Category category) {
    switch (category) {
        case Category::Good: return "Good";
        case Category::Moderate: return "Moderate";
        case Category::UnhealthySensitive: return "Unhealthy for Sensitive Groups";
        case Category::Unhealthy: return "Unhealthy";
        case Category::VeryUnhealthy: return "Very Unhealthy";
        case Category::Hazardous: return "Hazardous";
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

} // namespace UsAqi
