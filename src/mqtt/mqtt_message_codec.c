// Created by Anton. Part of the Teltonika-Test-Task project
#include "mqtt/mqtt_message_codec.h"

#include "utils/macro.h"
#include "devices/device_utils.h"

#include <cjson/cJSON.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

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
        .temperature = (float)temperature->valuedouble,
        .humidity = (float)humidity->valuedouble,
        .battery = (float)battery->valuedouble,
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

    const char* type = device_alert_type_to_str(alert->type);
    CHECK(type, TEL_INVAL, "The alert type %u is invalid", alert->type);

    char* type_copy = strdup(type);
    CHECK(type, TEL_NOMEM, "Failed to copy the alert type", alert->type);

    cJSON* root = cJSON_CreateObject();
    CHECK_GOTO(root, free_type, "Failed to allocate JSON object");

    CHECK_GOTO(
        cJSON_AddStringToObject(root, "device_id", alert->device_id),
        free_json, "Failed to add 'device_id' field"
    );

    CHECK_GOTO(
        cJSON_AddStringToObject(root, "alert", type_copy),
        free_json, "Failed to add 'alert' field"
    );

    CHECK_GOTO(
        cJSON_AddNumberToObject(root, "value", round((double)alert->value * 100.0) / 100.0), // double pushes out the error
        free_json, "Failed to add 'value' field"
    );

    CHECK_GOTO(
        cJSON_AddNumberToObject(root, "timestamp", alert->timestamp),
        free_json, "Failed to add 'timestamp' field"
    );

    *out = cJSON_PrintUnformatted(root);
    CHECK_GOTO(out, free_json, "Failed to format JSON");

    *len = strlen(*out);

    cJSON_Delete(root);
    return 0;

free_json:
    cJSON_Delete(root);

free_type:
    free(type_copy);
    return TEL_NOMEM;
}
