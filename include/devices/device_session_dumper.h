// Created by Anton. Part of the Teltonika-Test-Task project
#pragma once

#include "device.h"

typedef struct device_session_dumper_t* device_session_dumper_handle_t;

/**
 * Creates a new session dumper which points to the file at the given path.
 * If the file does not exist, it will be automatically created.
 *
 * @warning If the dump file will be removed during the sink lifetime, the dumper will not reattach to the new inode
 *          and will continue to write into the deleted file.
 */
int device_sd_create(const char* filename, device_session_dumper_handle_t* handle);

/** Destroys the sink. */
void device_sd_destroy(device_session_dumper_handle_t* self);

/** Dumps the measurement to the file. */
int device_sd_add_measurement(device_session_dumper_handle_t self, const device_measurement_t* measurement);

/** Dumps the alert to the file. */
int device_sd_add_alert(device_session_dumper_handle_t self, const device_alert_t* alert);
