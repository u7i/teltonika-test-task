// Created by Anton. Part of the Teltonika-Test-Task project
#include "mqtt/mqtt_message_codec.h"

#include "utils/macro.h"
#include <cjson/cJSON.h>
#include <errno.h>
#include <string.h>

#define LOG_TAG "mqtt-message-codec"

error_t mqtt_mc_deserialize_measurement(const char* src, const uint32_t len, device_measurement_t* measurement) {
    CHECK(measurement, EINVAL, "The output measurement is null");

    cJSON* json = cJSON_ParseWithLength(src, len);

    if (!json) {
        const char* err = cJSON_GetErrorPtr();
        LOGE("Failed to parse measurement due to '%s'", err ? err : "no error provided");
        return TEL_INVAL;
    }

    // Load the object fields
    const cJSON* device_id = cJSON_GetObjectItemCaseSensitive(json, "device_id");
    const cJSON* temperature = cJSON_GetObjectItemCaseSensitive(json, "temperature");
    const cJSON* humidity = cJSON_GetObjectItemCaseSensitive(json, "humidity");
    const cJSON* battery = cJSON_GetObjectItemCaseSensitive(json, "battery");
    const cJSON* timestamp = cJSON_GetObjectItemCaseSensitive(json, "timestamp");

    // Validate the fields
    CHECK_GOTO(cJSON_IsString(device_id) || !device_id->valuestring, free, "The 'device_id' field is invalid");
    CHECK_GOTO(cJSON_IsNumber(temperature), free, "The 'temperature' field is invalid");
    CHECK_GOTO(cJSON_IsNumber(humidity), free, "The 'humidity' field is invalid");
    CHECK_GOTO(cJSON_IsNumber(battery), free, "The 'battery' field is invalid");
    CHECK_GOTO(cJSON_IsNumber(timestamp), free, "The 'timestamp' field is invalid");

    CHECK_GOTO(humidity->valuedouble >= 0.0 && humidity->valuedouble <= 100.0, free, "The 'humidity' field is invalid");
    CHECK_GOTO(battery->valuedouble >= 0.0 && battery->valuedouble <= 100.0, free, "The 'battery' field is invalid");
    CHECK_GOTO(timestamp->valueint >= 0, free, "The 'timestamp' field is invalid");

    // Take the ownership of the device-id
    char* device_id_copy = strdup(device_id->valuestring);
    CHECK_GOTO(device_id_copy, free, "Failed to copy the 'device_id' field value");

    *measurement = (device_measurement_t){
        .device_id = device_id_copy,
        .temperature = (float)device_id->valuedouble,
        .humidity = (float)temperature->valuedouble,
        .battery_level = (float)battery->valuedouble,
        .timestamp = timestamp->valueint
    };

    cJSON_Delete(json);
    return TEL_OK;

free:
    cJSON_Delete(json);
    return TEL_INVAL;
}

error_t mqtt_mc_serialize_alert(const device_alert_t* alert, char** out, uint32_t* len) {
    CHECK(alert, TEL_INVAL, "The given alert is null");
    CHECK(out, TEL_INVAL, "The output buffer is null");
    CHECK(len, TEL_INVAL, "The output length is null");

    const char* types[] = {
        [DEVICE_ALERT_LOW_BATTERY_LEVEL] = "LOW_BATTERY",
        [DEVICE_ALERT_HIGH_TEMPERATURE] = "HIGH_TEMPERATURE",
        [DEVICE_ALERT_HIGH_HUMIDITY] = "HIGH_HUMIDITY"
    };

    CHECK(alert->type < sizeof(types) / sizeof(types[0]) && types[alert->type], TEL_INVAL, "The alert type %u is invalid", alert->type);

    cJSON* root = cJSON_CreateObject();
    CHECK(root, TEL_NOMEM, "Failed to allocate JSON object");

    CHECK_GOTO(
        cJSON_AddStringToObject(root, "device_id", alert->device_id),
        free, "Failed to add 'device_id' field"
    );

    CHECK_GOTO(
        cJSON_AddStringToObject(root, "alert", types[alert->type]),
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

    *len = strlen(*out);

    cJSON_Delete(root);
    return 0;

free:
    cJSON_Delete(root);
    return TEL_NOMEM;
}
