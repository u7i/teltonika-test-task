// Created by Anton. Part of the Teltonika-Test-Task project
#include "private/devices/device_alert_monitor.h"

#include "utils/macro.h"

#include <stdlib.h>
#include <string.h>

#include "devices/device_utils.h"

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
    }

    free(*self);
    *self = nullptr;
}

error_t device_am_add_measurement(device_alert_monitor_handle_t self, const device_measurement_t* measurement) {
    CHECK(measurement, TEL_INVAL, "The given measurement is null");
    CHECK(measurement->device_id, TEL_INVAL, "The given measurement device id is null");

    // For such a toy scenario the complex alert storage is an overkill. But in the real system the
    // alert handling logic is expected to be much more complex.
    const bool low_battery = measurement->battery < self->cfg.min_battery;
    const bool too_wet = measurement->humidity > self->cfg.max_humidity;
    const bool too_hot = measurement->temperature > self->cfg.max_temperature;

    if (low_battery && p_add_alert(self, measurement->device_id, DEVICE_ALERT_LOW_BATTERY, measurement->battery)) {
        LOGW("Failed to add the '%s' alert", device_alert_type_to_str(DEVICE_ALERT_LOW_BATTERY))
    }

    if (too_wet && p_add_alert(self, measurement->device_id, DEVICE_ALERT_HIGH_HUMIDITY, measurement->humidity)) {
        LOGW("Failed to add the '%s' alert", device_alert_type_to_str(DEVICE_ALERT_HIGH_HUMIDITY))
    }

    if (too_hot && p_add_alert(self, measurement->device_id, DEVICE_ALERT_HIGH_TEMPERATURE, measurement->temperature)) {
        LOGW("Failed to add the '%s' alert", device_alert_type_to_str(DEVICE_ALERT_HIGH_TEMPERATURE))
    }

    return TEL_OK;
}

bool device_am_poll_alert(device_alert_monitor_handle_t self, device_alert_t* alert) {
    CHECKW(alert, false, "The given alert is null");

    if (!self->alerts) {
        return false;
    }

    struct p_device_alert_record_t* root = self->alerts;
    *alert = root->value;

    self->alerts = root->next;
    free(root);

    return true;
}

error_t p_add_alert(device_alert_monitor_handle_t self, const char* device_id, device_alert_type_t type, float value) {
    struct p_device_alert_record_t* root = calloc(1, sizeof(struct p_device_alert_record_t));
    CHECK(root, TEL_NOMEM, "Failed to add an alert");

    char* device_id_copy = strdup(device_id);
    CHECK_GOTO(device_id_copy, free, "Failed to copy device id");

    const device_alert_t alert = {
        .device_id = device_id_copy,
        .type = type,
        .value = value,
        .timestamp = now_utc_ms() / 1000
    };

    *root = (struct p_device_alert_record_t) { .next = self->alerts, .value = alert };
    self->alerts = root;

    return TEL_OK;

free:
    free(root);
    return TEL_NOMEM;
}
