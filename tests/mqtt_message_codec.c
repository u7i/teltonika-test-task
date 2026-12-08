// Created by Anton. Part of the Teltonika-Test-Task project
#include <stdint.h>
#include <string.h>
#include <cmocka.h>

#include "mqtt/mqtt_message_codec.h"

static void test_valid_telemetry(void**) {
    const char *src = "{\"device_id\": \"sensor_01\", \"temperature\": 31.2, \"humidity\": 97.1, \"battery\": 7, \"timestamp\": 1796751652}";
    device_telemetry_t telemetry = {0};

    assert_int_equal(mqtt_mc_deserialize_telemetry(src, strlen(src), &telemetry), TEL_OK);
    assert_string_equal(telemetry.device_id, "sensor_01");
    assert_float_equal(telemetry.temperature, telemetry.temperature, 31.2);
    assert_float_equal(telemetry.humidity, telemetry.humidity, 97.1);
    assert_float_equal(telemetry.battery, telemetry.battery, 7);
    assert_int_equal(telemetry.timestamp, 1796751652);
}

static void test_missing_field(void**) {
    const char *src = "{\"device_id\": \"sensor_01\", \"temperature\": 31.2, \"humidity\": 97.1, \"battery\": 7}";
    device_telemetry_t telemetry = {0};
    assert_int_equal(mqtt_mc_deserialize_telemetry(src, strlen(src), &telemetry), TEL_INVAL);
}

static void test_wrong_device_id_field_type(void**) {
    const char *src = "{\"device_id\": null, \"temperature\": 31.2, \"humidity\": 97.1, \"battery\": 7, \"timestamp\": 1796751652}";
    device_telemetry_t telemetry = {0};
    assert_int_equal(mqtt_mc_deserialize_telemetry(src, strlen(src), &telemetry), TEL_INVAL);
}

static void test_wrong_temperature_field_type(void**) {
    const char *src = "{\"device_id\": \"sensor_01\", \"temperature\": \"abc\", \"humidity\": 97.1, \"battery\": 7, \"timestamp\": 1796751652}";
    device_telemetry_t telemetry = {0};
    assert_int_equal(mqtt_mc_deserialize_telemetry(src, strlen(src), &telemetry), TEL_INVAL);
}

static void test_wrong_humidity_field_type(void**) {
    const char *src = "{\"device_id\": \"sensor_01\", \"temperature\": 31.2, \"humidity\": \"abc\", \"battery\": 7, \"timestamp\": 1796751652}";
    device_telemetry_t telemetry = {0};
    assert_int_equal(mqtt_mc_deserialize_telemetry(src, strlen(src), &telemetry), TEL_INVAL);
}

static void test_wrong_battery_field_type(void**) {
    const char *src = "{\"device_id\": \"sensor_01\", \"temperature\": 31.2, \"humidity\": 97.1, \"battery\": \"abc\", \"timestamp\": 1796751652}";
    device_telemetry_t telemetry = {0};
    assert_int_equal(mqtt_mc_deserialize_telemetry(src, strlen(src), &telemetry), TEL_INVAL);
}

static void test_wrong_timestamp_field_type(void**) {
    const char *src = "{\"device_id\": \"sensor_01\", \"temperature\": 31.2, \"humidity\": 97.1, \"battery\": 7, \"timestamp\": \"abc\"}";
    device_telemetry_t telemetry = {0};
    assert_int_equal(mqtt_mc_deserialize_telemetry(src, strlen(src), &telemetry), TEL_INVAL);
}

static void test_humidity_field_out_of_range(void**) {
    device_telemetry_t telemetry = {0};

    const char *src1 = "{\"device_id\": \"sensor_01\", \"temperature\": 31.2, \"humidity\": -1, \"battery\": 7, \"timestamp\": 100}";
    assert_int_equal(mqtt_mc_deserialize_telemetry(src1, strlen(src1), &telemetry), TEL_INVAL);

    const char *src2 = "{\"device_id\": \"sensor_01\", \"temperature\": 31.2, \"humidity\": 0, \"battery\": 7, \"timestamp\": 100}";
    assert_int_equal(mqtt_mc_deserialize_telemetry(src2, strlen(src2), &telemetry), TEL_OK);

    const char *src3 = "{\"device_id\": \"sensor_01\", \"temperature\": 31.2, \"humidity\": 101, \"battery\": 7, \"timestamp\": 100}";
    assert_int_equal(mqtt_mc_deserialize_telemetry(src3, strlen(src3), &telemetry), TEL_INVAL);

    const char *src4 = "{\"device_id\": \"sensor_01\", \"temperature\": 31.2, \"humidity\": 100, \"battery\": 7, \"timestamp\": 100}";
    assert_int_equal(mqtt_mc_deserialize_telemetry(src4, strlen(src4), &telemetry), TEL_OK);
}

static void test_battery_field_out_of_range(void**) {
    device_telemetry_t telemetry = {0};

    const char *src1 = "{\"device_id\": \"sensor_01\", \"temperature\": 31.2, \"humidity\": 97.1, \"battery\": -1, \"timestamp\": 100}";
    assert_int_equal(mqtt_mc_deserialize_telemetry(src1, strlen(src1), &telemetry), TEL_INVAL);

    const char *src2 = "{\"device_id\": \"sensor_01\", \"temperature\": 31.2, \"humidity\": 97.1, \"battery\": 0, \"timestamp\": 100}";
    assert_int_equal(mqtt_mc_deserialize_telemetry(src2, strlen(src2), &telemetry), TEL_OK);

    const char *src3 = "{\"device_id\": \"sensor_01\", \"temperature\": 31.2, \"humidity\": 97.1, \"battery\": 100, \"timestamp\": 100}";
    assert_int_equal(mqtt_mc_deserialize_telemetry(src3, strlen(src3), &telemetry), TEL_OK);

    const char *src4 = "{\"device_id\": \"sensor_01\", \"temperature\": 31.2, \"humidity\": 97.1, \"battery\": 101, \"timestamp\": 100}";
    assert_int_equal(mqtt_mc_deserialize_telemetry(src4, strlen(src4), &telemetry), TEL_INVAL);
}

static void test_timestamp_field_out_of_range(void**) {
    const char *src = "{\"device_id\": \"sensor_01\", \"temperature\": 31.2, \"humidity\": 97.1, \"battery\": 7, \"timestamp\": -100}";
    device_telemetry_t telemetry = {0};
    assert_int_equal(mqtt_mc_deserialize_telemetry(src, strlen(src), &telemetry), TEL_INVAL);
}

int main() {
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_valid_telemetry),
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