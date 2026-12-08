// Created by Anton. Part of the Teltonika-Test-Task project
#pragma once

#include "utils/time.h"
#include "utils/types.h"


typedef struct {
    char* id;
    deg_f_t temperature;
    pct_f_t humidity;
    pct_f_t battery_level;
    sec_i32_t last_message_at;
} device_t;

typedef struct {
    char* device_id;
    deg_f_t temperature;
    pct_f_t humidity;
    pct_f_t battery_level;
    sec_i32_t timestamp;
} device_measurement_t;

typedef enum {
    DEVICE_ALERT_LOW_BATTERY_LEVEL = 0,
    DEVICE_ALERT_HIGH_TEMPERATURE = 1,
    DEVICE_ALERT_HIGH_HUMIDITY = 2,
} device_alert_type_t;

typedef struct {
    char* device_id;
    device_alert_type_t type;
    float value;
    sec_i32_t timestamp;
} device_alert_t;
