// Created by Anton. Part of the Teltonika-Test-Task project
#include "private/devices/device_storage.h"

#include "utils/macro.h"

#include <stdlib.h>
#include <string.h>

error_t device_storage_create(device_storage_handle_t* handle) {
    CHECK(handle, TEL_INVAL, "The output handle is null");

    device_storage_handle_t self = calloc(1, sizeof(struct device_storage_t));
    CHECK(self, TEL_NOMEM, "Failed to allocate the device storage handle");

    *handle = self;
    return TEL_OK;
}

void device_storage_destroy(device_storage_handle_t* self) {
    if (!self || !*self) {
        return;
    }

    for (uint32_t i = 0; i < (*self)->size; i++) {
        free((*self)->devices[i].id);
    }

    free((*self)->devices);
    free(*self);

    *self = nullptr;
}

error_t device_storage_add_telemetry(device_storage_handle_t self, const device_telemetry_t* telemetry) {
    CHECK(telemetry, TEL_INVAL, "The given telemetry is null");
    CHECK(telemetry->device_id, TEL_INVAL, "The given telemetry device-id is null");

    for (uint32_t i = 0; i < self->size; i++) {
        if (strcmp(telemetry->device_id, self->devices[i].id) != 0) {
            continue;
        }

        if (telemetry->timestamp > self->devices[i].last_message_at) {
            self->devices[i].temperature = telemetry->temperature;
            self->devices[i].humidity = telemetry->humidity;
            self->devices[i].battery = telemetry->battery;
            self->devices[i].last_message_at = telemetry->timestamp;
        }

        return TEL_OK;
    }

    char* device_id_copy = strdup(telemetry->device_id);
    CHECK(device_id_copy, TEL_NOMEM, "Failed to duplicate device '%s' id", telemetry->device_id);

    device_t* new_devices = realloc(self->devices, (self->size + 1) * sizeof(device_t));
    CHECK_GOTO(new_devices, free_device_id, "Failed to allocate the space for the device '%s'", telemetry->device_id);

    self->devices = new_devices;
    self->devices[self->size++] = (device_t){
        .id = device_id_copy,
        .temperature = telemetry->temperature,
        .humidity = telemetry->humidity,
        .battery = telemetry->battery,
        .last_message_at = telemetry->timestamp,
    };

    return TEL_OK;

free_device_id:
    free(device_id_copy);
    return TEL_NOMEM;
}

const device_t* device_storage_at(device_storage_handle_t self, const uint16_t i) {
    return &self->devices[i];
}

uint32_t device_storage_size(device_storage_handle_t self) {
    return self->size;
}


