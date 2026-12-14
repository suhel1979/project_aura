#include <unity.h>

#include "core/UsAqi.h"

using UsAqi::Category;

void setUp() {}
void tearDown() {}

void test_pm25_band_edges() {
    TEST_ASSERT_EQUAL_INT(0, UsAqi::subIndexPm25(0.0f));
    TEST_ASSERT_EQUAL_INT(50, UsAqi::subIndexPm25(9.0f));
    TEST_ASSERT_EQUAL_INT(100, UsAqi::subIndexPm25(35.4f));
    TEST_ASSERT_EQUAL_INT(150, UsAqi::subIndexPm25(55.4f));
    TEST_ASSERT_EQUAL_INT(200, UsAqi::subIndexPm25(125.4f));
    TEST_ASSERT_EQUAL_INT(300, UsAqi::subIndexPm25(225.4f));
    TEST_ASSERT_EQUAL_INT(500, UsAqi::subIndexPm25(325.4f));
}

void test_pm25_delhi_reading() {
    // 113 ug/m3: India NAQI 277, US AQI ~191.
    TEST_ASSERT_EQUAL_INT(191, UsAqi::subIndexPm25(113.0f));
}

void test_pm10_band_edges() {
    TEST_ASSERT_EQUAL_INT(50, UsAqi::subIndexPm10(54.0f));
    TEST_ASSERT_EQUAL_INT(150, UsAqi::subIndexPm10(254.0f));
    TEST_ASSERT_EQUAL_INT(300, UsAqi::subIndexPm10(424.0f));
    TEST_ASSERT_EQUAL_INT(500, UsAqi::subIndexPm10(604.0f));
}

void test_not_capped_at_500() {
    // Top band: 200 index points per 100 ug/m3 PM2.5.
    TEST_ASSERT_EQUAL_INT(849, UsAqi::subIndexPm25(500.0f));
}

void test_evaluate_and_categories() {
    SensorData data{};
    TEST_ASSERT_FALSE(UsAqi::evaluate(data).valid);
    data.pm25_valid = true;
    data.pm25 = 40.0f;
    data.pm10_valid = true;
    data.pm10 = 60.0f;
    const UsAqi::Result r = UsAqi::evaluate(data);
    TEST_ASSERT_TRUE(r.valid);
    TEST_ASSERT_TRUE(r.pm25_dominant);
    TEST_ASSERT_EQUAL_INT(112, r.value);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(Category::UnhealthySensitive), static_cast<int>(r.category));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(Category::Hazardous), static_cast<int>(UsAqi::categoryFromValue(301)));
}

int main(int, char **) {
    UNITY_BEGIN();
    RUN_TEST(test_pm25_band_edges);
    RUN_TEST(test_pm25_delhi_reading);
    RUN_TEST(test_pm10_band_edges);
    RUN_TEST(test_not_capped_at_500);
    RUN_TEST(test_evaluate_and_categories);
    return UNITY_END();
}
