// Created by Anton. Part of the Teltonika-Test-Task project
#include "private/devices/device_alert_monitor.h"

#include "utils/macro.h"

#include <stdlib.h>
#include <errno.h>
#include <stdint.h>

error_t device_am_create(const device_alert_monitor_config_t* cfg, device_alert_monitor_handle_t* handle) {
    CHECK(cfg, TEL_INVAL, "The given config is null");
    CHECK(handle, TEL_INVAL, "The output handle is null");

    device_alert_monitor_handle_t self = calloc(1, sizeof(struct device_alert_monitor_t));
    CHECK(self, TEL_NOMEM, "Failed to allocate the handle for device alert monitor");

    self->alerts = nullptr;
    self->cfg = *cfg;

    *handle = self;
    return 0;
}

void device_am_destroy(device_alert_monitor_handle_t* self) {
    if (!self || !*self) {
        return;
    }

    for (device_alert_t a = {0}; device_am_poll_alert(*self, &a);) {
        free(a.device_id);
        free(a.type);
    }

    free(*self);
    *self = nullptr;
}

error_t device_am_add_measurement(device_alert_monitor_handle_t self, const device_measurement_t* measurement) {
    CHECK(measurement, TEL_INVAL, "The given measurement is null");

    // For such a toy scenario the complex alert storage is an overkill. But in the real system the
    // alert handling logic is expected to be much more complex.
    device_alert_t alerts[3] = {0};
    uint8_t alerts_num = 0;

    if (measurement->battery_level < self->cfg.min_battery_level) {
        alerts[alerts_num++] = (device_alert_t) {
            .device_id = measurement->device_id,
            .type = "LOW_BATTERY",
            .value = measurement->battery_level,
            .timestamp = time(nullptr)
        };
    }

    if (measurement->humidity > self->cfg.max_humidity) {
        alerts[alerts_num++] = (device_alert_t) {
            .device_id = measurement->device_id,
            .type = "HIGH_HUMIDITY",
            .value = measurement->humidity,
            .timestamp = time(nullptr)
        };
    }

    if (measurement->temperature > self->cfg.max_temperature) {
        alerts[alerts_num++] = (device_alert_t) {
            .device_id = measurement->device_id,
            .type = "HIGH_TEMPERATURE",
            .value = measurement->temperature,
            .timestamp = time(nullptr)
        };
    }

    // Add the alerts to the front of the linked-list
    int16_t alerts_written = 0;

    for (; alerts_written < alerts_num; alerts_written++) {
        struct p_device_alert_record_t* root = calloc(1, sizeof(struct p_device_alert_record_t));
        CHECK_GOTO(root, free, "Failed to add an alert");

        *root = (struct p_device_alert_record_t) { .next = self->alerts, .value = alerts[alerts_written] };
        self->alerts = root;
    }

    return 0;

free:
    // Try to leave no garbage in case of failure
    for (device_alert_t a = {0}; alerts_written && device_am_poll_alert(self, &a); --alerts_written) {}
    return TEL_NOMEM;
}

bool device_am_poll_alert(device_alert_monitor_handle_t self, device_alert_t* alert) {
    CHECK_WARN(alert, false, "The given alert is null");

    if (!self->alerts) {
        return false;
    }

    struct p_device_alert_record_t* root = self->alerts;
    *alert = root->value;

    self->alerts = root->next;
    free(root);

    return true;
}