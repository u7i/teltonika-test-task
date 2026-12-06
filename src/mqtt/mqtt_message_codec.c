// Created by Anton. Part of the Teltonika-Test-Task project
#include "mqtt/mqtt_message_codec.h"

#include "utils/macro.h"
#include <cjson/cJSON.h>
#include <errno.h>

#define LOG_TAG "mqtt-message-codec"

int mqtt_mc_deserialize_measurement(const char* message, device_measurement_t* measurement) {
    CHECK(measurement, EINVAL, "The output measurement is null");

    cJSON* json = cJSON_Parse(message);
    if (!json) {
        const char* err = cJSON_GetErrorPtr();
        LOGE("Failed to parse measurement due to '%s'", err ? err : "no error provided");
        return EINVAL;
    }

    // Load the object fields
    const cJSON* device_id = cJSON_GetObjectItemCaseSensitive(json, "device_id");
    const cJSON* temperature = cJSON_GetObjectItemCaseSensitive(json, "temperature");
    const cJSON* humidity = cJSON_GetObjectItemCaseSensitive(json, "humidity");
    const cJSON* battery = cJSON_GetObjectItemCaseSensitive(json, "battery");
    const cJSON* timestamp = cJSON_GetObjectItemCaseSensitive(json, "timestamp");

    // Validate the fields
    CHECK_GOTO(!cJSON_IsString(device_id) || !device_id->valuestring, free, "The 'device_id' field is invalid");
    CHECK_GOTO(!cJSON_IsNumber(temperature) || !temperature->valuedouble, free, "The 'temperature' field is invalid");
    CHECK_GOTO(!cJSON_IsNumber(humidity) || !humidity->valuedouble, free, "The 'humidity' field is invalid");
    CHECK_GOTO(!cJSON_IsNumber(battery) || !battery->valuedouble, free, "The 'battery' field is invalid");
    CHECK_GOTO(!cJSON_IsNumber(timestamp) || !timestamp->valueint, free, "The 'timestamp' field is invalid");

    CHECK_GOTO(humidity->valuedouble < 0.0 || humidity->valuedouble > 100.0, free, "The 'humidity' field is invalid");
    CHECK_GOTO(battery->valuedouble < 0.0 || battery->valuedouble > 100.0, free, "The 'battery' field is invalid");
    CHECK_GOTO(timestamp->valueint < 0, free, "The 'timestamp' field is invalid");

    *measurement = (device_measurement_t){
        .device_id = device_id->valuestring,
        .temperature = (float)device_id->valuedouble,
        .humidity = (float)temperature->valuedouble,
        .battery_level = (float)battery->valuedouble,
        .timestamp = timestamp->valueint
    };

    cJSON_Delete(json);
    return 0;

free:
    cJSON_Delete(json);
    return EINVAL;
}

int mqtt_mc_serialize_alert(const device_alert_t* alert, char** out) {
    CHECK(out, EINVAL, "The output string is null");

    cJSON* root = cJSON_CreateObject();
    CHECK(root, ENOMEM, "Failed to allocate JSON object");

    CHECK_GOTO(
        cJSON_AddStringToObject(root, "device_id", alert->device_id),
        free, "Failed to add 'device_id' field"
    );

    CHECK_GOTO(
        cJSON_AddStringToObject(root, "alert", alert->type),
        free, "Failed to add 'alert' field"
    );

    CHECK_GOTO(
        cJSON_AddNumberToObject(root, "value", alert->value),
        free, "Failed to add 'value' field"
    );

    CHECK_GOTO(
        cJSON_AddNumberToObject(root, "timestamp", alert->timestamp),
        free, "Failed to add 'timestamp' field"
    );

    *out = cJSON_PrintUnformatted(root);
    CHECK_GOTO(out, free, "Failed to format JSON");

    cJSON_Delete(root);
    return 0;

free:
    cJSON_Delete(root);
    return ENOMEM;
}
