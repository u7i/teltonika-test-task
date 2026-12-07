// Created by Anton. Part of the Teltonika-Test-Task project
#pragma once

#include "device.h"
#include "utils/error.h"

#include <stdint.h>

typedef struct device_storage_t* device_storage_handle_t;

/** Creates a new empty storage. */
error_t device_storage_create(device_storage_handle_t* handle);

/** Destroys the stored devices. */
void device_storage_destroy(device_storage_handle_t* self);

/**
 * Updates the stored device or adds a new one based on the measurement.
 * @warning Will invalidate the pointers to the devices acquired through device_storage_at.
 */
error_t device_storage_add_measurement(device_storage_handle_t self, const device_measurement_t* measurement);

/** Returns the stored devices by its index. */
const device_t* device_storage_at(device_storage_handle_t self, uint16_t i);

/** Returns the number of stored devices in the storage. */
uint32_t device_storage_size(device_storage_handle_t self);