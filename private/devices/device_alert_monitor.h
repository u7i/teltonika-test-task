// Created by Anton. Part of the Teltonika-Test-Task project
#pragma once

#include "devices/device_alert_monitor.h"

#define LOG_TAG "device-alert-monitor"

struct device_alert_monitor_t {
    device_alert_monitor_config_t cfg;
    struct p_device_alert_record_t* alerts;
};

struct p_device_alert_record_t {
    device_alert_t value;
    struct p_device_alert_record_t* next;
};

static error_t p_add_alert(device_alert_monitor_handle_t self, const char* device_id, device_alert_type_t type, float value);
