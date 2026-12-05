// Created by Anton. Part of the Teltonika-Test-Task project
#pragma once

#include <time.h>

typedef struct {
    const char* id;
    float temperature;
    float humidity;
    float battery_level;
    struct timespec last_message_at;
} device_t;

typedef struct {
    const char* device_id;
    float temperature;
    float humidity;
    float battery_level;
    time_t timestamp;
} device_measurement_t;

typedef struct {
    const char* device_id;
    const char* type;
    float value;
    time_t timestamp;
} device_alert_t;
