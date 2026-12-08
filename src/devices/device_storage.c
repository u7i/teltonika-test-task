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

error_t device_storage_add_measurement(device_storage_handle_t self, const device_measurement_t* measurement) {
    CHECK(measurement, TEL_INVAL, "The given measurement is null");
    CHECK(measurement->device_id, TEL_INVAL, "The given measurement device-id is null");

    for (uint32_t i = 0; i < self->size; i++) {
        if (strcmp(measurement->device_id, self->devices[i].id) != 0) {
            continue;
        }

        if (measurement->timestamp > self->devices[i].last_message_at) {
            self->devices[i].temperature = measurement->temperature;
            self->devices[i].humidity = measurement->humidity;
            self->devices[i].battery_level = measurement->battery_level;
            self->devices[i].last_message_at = measurement->timestamp;
        }

        return TEL_OK;
    }

    char* device_id_copy = strdup(measurement->device_id);
    CHECK(device_id_copy, TEL_NOMEM, "Failed to duplicate device '%s' id", measurement->device_id);

    device_t* new_devices = realloc(self->devices, (self->size + 1) * sizeof(device_t));
    CHECK_GOTO(new_devices, free_device_id, "Failed to allocate the space for the device '%s'", measurement->device_id);

    self->devices = new_devices;
    self->devices[self->size++] = (device_t){
        .id = device_id_copy,
        .temperature = measurement->temperature,
        .humidity = measurement->humidity,
        .battery_level = measurement->battery_level,
        .last_message_at = measurement->timestamp,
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


