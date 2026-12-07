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

typedef struct {
    char* device_id;
    char* type;
    float value;
    sec_i32_t timestamp;
} device_alert_t;
