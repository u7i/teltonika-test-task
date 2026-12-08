// Created by Anton. Part of the Teltonika-Test-Task project
#include <stdint.h>
#include <string.h>
#include <cmocka.h>

#include "mqtt/mqtt_message_codec.h"

static void test_valid_measurement(void**) {
    const char *src = "{\"device_id\": \"sensor_01\", \"temperature\": 31.2, \"humidity\": 97.1, \"battery\": 7, \"timestamp\": 1796751652}";
    device_measurement_t measurement = {0};

    assert_int_equal(mqtt_mc_deserialize_measurement(src, strlen(src), &measurement), TEL_OK);
    assert_string_equal(measurement.device_id, "sensor_01");
    assert_float_equal(measurement.temperature, measurement.temperature, 31.2);
    assert_float_equal(measurement.humidity, measurement.humidity, 97.1);
    assert_float_equal(measurement.battery, measurement.battery, 7);
    assert_int_equal(measurement.timestamp, 1796751652);
}

static void test_missing_field(void**) {
    const char *src = "{\"device_id\": \"sensor_01\", \"temperature\": 31.2, \"humidity\": 97.1, \"battery\": 7}";
    device_measurement_t measurement = {0};
    assert_int_equal(mqtt_mc_deserialize_measurement(src, strlen(src), &measurement), TEL_INVAL);
}

static void test_wrong_device_id_field_type(void**) {
    const char *src = "{\"device_id\": null, \"temperature\": 31.2, \"humidity\": 97.1, \"battery\": 7, \"timestamp\": 1796751652}";
    device_measurement_t measurement = {0};
    assert_int_equal(mqtt_mc_deserialize_measurement(src, strlen(src), &measurement), TEL_INVAL);
}

static void test_wrong_temperature_field_type(void**) {
    const char *src = "{\"device_id\": \"sensor_01\", \"temperature\": \"abc\", \"humidity\": 97.1, \"battery\": 7, \"timestamp\": 1796751652}";
    device_measurement_t measurement = {0};
    assert_int_equal(mqtt_mc_deserialize_measurement(src, strlen(src), &measurement), TEL_INVAL);
}

static void test_wrong_humidity_field_type(void**) {
    const char *src = "{\"device_id\": \"sensor_01\", \"temperature\": 31.2, \"humidity\": \"abc\", \"battery\": 7, \"timestamp\": 1796751652}";
    device_measurement_t measurement = {0};
    assert_int_equal(mqtt_mc_deserialize_measurement(src, strlen(src), &measurement), TEL_INVAL);
}

static void test_wrong_battery_field_type(void**) {
    const char *src = "{\"device_id\": \"sensor_01\", \"temperature\": 31.2, \"humidity\": 97.1, \"battery\": \"abc\", \"timestamp\": 1796751652}";
    device_measurement_t measurement = {0};
    assert_int_equal(mqtt_mc_deserialize_measurement(src, strlen(src), &measurement), TEL_INVAL);
}

static void test_wrong_timestamp_field_type(void**) {
    const char *src = "{\"device_id\": \"sensor_01\", \"temperature\": 31.2, \"humidity\": 97.1, \"battery\": 7, \"timestamp\": \"abc\"}";
    device_measurement_t measurement = {0};
    assert_int_equal(mqtt_mc_deserialize_measurement(src, strlen(src), &measurement), TEL_INVAL);
}

static void test_humidity_field_out_of_range(void**) {
    device_measurement_t measurement = {0};

    const char *src1 = "{\"device_id\": \"sensor_01\", \"temperature\": 31.2, \"humidity\": -1, \"battery\": 7, \"timestamp\": 100}";
    assert_int_equal(mqtt_mc_deserialize_measurement(src1, strlen(src1), &measurement), TEL_INVAL);

    const char *src2 = "{\"device_id\": \"sensor_01\", \"temperature\": 31.2, \"humidity\": 0, \"battery\": 7, \"timestamp\": 100}";
    assert_int_equal(mqtt_mc_deserialize_measurement(src2, strlen(src2), &measurement), TEL_OK);

    const char *src3 = "{\"device_id\": \"sensor_01\", \"temperature\": 31.2, \"humidity\": 101, \"battery\": 7, \"timestamp\": 100}";
    assert_int_equal(mqtt_mc_deserialize_measurement(src3, strlen(src3), &measurement), TEL_INVAL);

    const char *src4 = "{\"device_id\": \"sensor_01\", \"temperature\": 31.2, \"humidity\": 100, \"battery\": 7, \"timestamp\": 100}";
    assert_int_equal(mqtt_mc_deserialize_measurement(src4, strlen(src4), &measurement), TEL_OK);
}

static void test_battery_field_out_of_range(void**) {
    device_measurement_t measurement = {0};

    const char *src1 = "{\"device_id\": \"sensor_01\", \"temperature\": 31.2, \"humidity\": 97.1, \"battery\": -1, \"timestamp\": 100}";
    assert_int_equal(mqtt_mc_deserialize_measurement(src1, strlen(src1), &measurement), TEL_INVAL);

    const char *src2 = "{\"device_id\": \"sensor_01\", \"temperature\": 31.2, \"humidity\": 97.1, \"battery\": 0, \"timestamp\": 100}";
    assert_int_equal(mqtt_mc_deserialize_measurement(src2, strlen(src2), &measurement), TEL_OK);

    const char *src3 = "{\"device_id\": \"sensor_01\", \"temperature\": 31.2, \"humidity\": 97.1, \"battery\": 100, \"timestamp\": 100}";
    assert_int_equal(mqtt_mc_deserialize_measurement(src3, strlen(src3), &measurement), TEL_OK);

    const char *src4 = "{\"device_id\": \"sensor_01\", \"temperature\": 31.2, \"humidity\": 97.1, \"battery\": 101, \"timestamp\": 100}";
    assert_int_equal(mqtt_mc_deserialize_measurement(src4, strlen(src4), &measurement), TEL_INVAL);
}

static void test_timestamp_field_out_of_range(void**) {
    const char *src = "{\"device_id\": \"sensor_01\", \"temperature\": 31.2, \"humidity\": 97.1, \"battery\": 7, \"timestamp\": -100}";
    device_measurement_t measurement = {0};
    assert_int_equal(mqtt_mc_deserialize_measurement(src, strlen(src), &measurement), TEL_INVAL);
}

int main() {
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_valid_measurement),
        cmocka_unit_test(test_missing_field),
        cmocka_unit_test(test_wrong_device_id_field_type),
        cmocka_unit_test(test_wrong_temperature_field_type),
        cmocka_unit_test(test_wrong_humidity_field_type),
        cmocka_unit_test(test_wrong_battery_field_type),
        cmocka_unit_test(test_wrong_timestamp_field_type),
        cmocka_unit_test(test_humidity_field_out_of_range),
        cmocka_unit_test(test_battery_field_out_of_range),
        cmocka_unit_test(test_timestamp_field_out_of_range)
    };

    return cmocka_run_group_tests(tests, nullptr, nullptr);
}