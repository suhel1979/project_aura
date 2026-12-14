#include <unity.h>

#include "core/IndiaAqi.h"

using IndiaAqi::Category;

void setUp() {}
void tearDown() {}

void test_pm25_band_edges() {
    TEST_ASSERT_EQUAL_INT(0, IndiaAqi::subIndexPm25(0.0f));
    TEST_ASSERT_EQUAL_INT(50, IndiaAqi::subIndexPm25(30.0f));
    TEST_ASSERT_EQUAL_INT(100, IndiaAqi::subIndexPm25(60.0f));
    TEST_ASSERT_EQUAL_INT(200, IndiaAqi::subIndexPm25(90.0f));
    TEST_ASSERT_EQUAL_INT(300, IndiaAqi::subIndexPm25(120.0f));
    TEST_ASSERT_EQUAL_INT(400, IndiaAqi::subIndexPm25(250.0f));
    TEST_ASSERT_EQUAL_INT(500, IndiaAqi::subIndexPm25(380.0f));
}

void test_pm25_interpolates_inside_band() {
    // 105 ug/m3 is halfway through the 90-120 band -> 250.
    TEST_ASSERT_EQUAL_INT(250, IndiaAqi::subIndexPm25(105.0f));
    // Delhi-style reading well past Aura's own 0-100 cap.
    TEST_ASSERT_EQUAL_INT(277, IndiaAqi::subIndexPm25(113.0f));
}

void test_pm10_band_edges() {
    TEST_ASSERT_EQUAL_INT(50, IndiaAqi::subIndexPm10(50.0f));
    TEST_ASSERT_EQUAL_INT(100, IndiaAqi::subIndexPm10(100.0f));
    TEST_ASSERT_EQUAL_INT(200, IndiaAqi::subIndexPm10(250.0f));
    TEST_ASSERT_EQUAL_INT(300, IndiaAqi::subIndexPm10(350.0f));
    TEST_ASSERT_EQUAL_INT(400, IndiaAqi::subIndexPm10(430.0f));
}

void test_not_capped_at_500() {
    // Severe band slope: 100 index points per 130 ug/m3 (PM2.5), 100 per 80 (PM10).
    TEST_ASSERT_EQUAL_INT(977, IndiaAqi::subIndexPm25(1000.0f));
    TEST_ASSERT_EQUAL_INT(1113, IndiaAqi::subIndexPm10(1000.0f));
    SensorData data{};
    data.pm25_valid = true;
    data.pm25 = 700.0f;
    const IndiaAqi::Result r = IndiaAqi::evaluate(data);
    TEST_ASSERT_EQUAL_INT(746, r.value);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(Category::Severe), static_cast<int>(r.category));
}

void test_invalid_inputs() {
    TEST_ASSERT_EQUAL_INT(-1, IndiaAqi::subIndexPm25(-1.0f));
    SensorData data{};
    const IndiaAqi::Result r = IndiaAqi::evaluate(data);
    TEST_ASSERT_FALSE(r.valid);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(Category::Invalid), static_cast<int>(r.category));
}

void test_evaluate_takes_worst_pollutant() {
    SensorData data{};
    data.pm25_valid = true;
    data.pm25 = 45.0f;   // sub-index 75
    data.pm10_valid = true;
    data.pm10 = 300.0f;  // sub-index 250
    const IndiaAqi::Result r = IndiaAqi::evaluate(data);
    TEST_ASSERT_TRUE(r.valid);
    TEST_ASSERT_EQUAL_INT(250, r.value);
    TEST_ASSERT_FALSE(r.pm25_dominant);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(Category::Poor), static_cast<int>(r.category));
}

void test_categories() {
    TEST_ASSERT_EQUAL_INT(static_cast<int>(Category::Good), static_cast<int>(IndiaAqi::categoryFromValue(50)));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(Category::Satisfactory), static_cast<int>(IndiaAqi::categoryFromValue(51)));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(Category::Moderate), static_cast<int>(IndiaAqi::categoryFromValue(200)));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(Category::VeryPoor), static_cast<int>(IndiaAqi::categoryFromValue(301)));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(Category::Severe), static_cast<int>(IndiaAqi::categoryFromValue(401)));
}

int main(int, char **) {
    UNITY_BEGIN();
    RUN_TEST(test_pm25_band_edges);
    RUN_TEST(test_pm25_interpolates_inside_band);
    RUN_TEST(test_pm10_band_edges);
    RUN_TEST(test_not_capped_at_500);
    RUN_TEST(test_invalid_inputs);
    RUN_TEST(test_evaluate_takes_worst_pollutant);
    RUN_TEST(test_categories);
    return UNITY_END();
}
