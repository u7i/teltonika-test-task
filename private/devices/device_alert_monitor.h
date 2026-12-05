// Created by Anton. Part of the Teltonika-Test-Task project
#pragma once

#include "devices/device_alert_monitor.h"

#define LOG_TAG "device-alert-monitor"

struct device_alert_monitor_t {
    device_alert_monitor_config_t cfg;
    struct p_device_alert_record_t* alerts;
};

struct p_device_alert_record_t {
    device_alert_t alert;
    struct p_device_alert_record_t* next;
};
