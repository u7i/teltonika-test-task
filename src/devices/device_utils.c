// Created by Anton. Part of the Teltonika-Test-Task project
#include "devices/device_utils.h"

const char* device_alert_type_to_str(device_alert_type_t type) {
    const char* types[] = {
        [DEVICE_ALERT_LOW_BATTERY_LEVEL] = "LOW_BATTERY",
        [DEVICE_ALERT_HIGH_TEMPERATURE] = "HIGH_TEMPERATURE",
        [DEVICE_ALERT_HIGH_HUMIDITY] = "HIGH_HUMIDITY"
    };

    if (type >= sizeof(types) / sizeof(types[0]) || !types[type]) {
        return nullptr;
    }

    return types[type];
}

