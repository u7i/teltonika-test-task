// Created by Anton. Part of the Teltonika-Test-Task project
#pragma once

#include "device.h"
#include "utils/error.h"

typedef struct {
    float max_temperature;
    float max_humidity;
    float min_battery_level;
} device_alert_monitor_config_t;

/** Finds the anomalies in the incoming stream of device measurements. */
typedef struct device_alert_monitor_t* device_alert_monitor_handle_t;

/** Creates a new alert monitor with the given config. */
error_t device_am_create(const device_alert_monitor_config_t* cfg, device_alert_monitor_handle_t* handle);

/** Destroys the previously created alert monitor. */
void device_am_destroy(device_alert_monitor_handle_t* self);

/** Records the given measurement for further analysis. */
error_t device_am_add_measurement(device_alert_monitor_handle_t self, const device_measurement_t* measurement);

/** Retrieve the stored alert. */
bool device_am_poll_alert(device_alert_monitor_handle_t self, device_alert_t* alert);