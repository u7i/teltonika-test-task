// Created by Anton. Part of the Teltonika-Test-Task project
#include "private/devices/device_session_dumper.h"

#include "utils/macro.h"

#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <string.h>
#include <stdint.h>
#include <stdarg.h>

int device_sd_create(const char* filename, device_session_dumper_handle_t* handle) {
    CHECK(handle, EINVAL, "The output handle is null");
    CHECK(filename, EINVAL, "The given filename is null");

    device_session_dumper_handle_t self = calloc(1, sizeof(struct device_session_dumper_t));
    CHECK(self, ENOMEM, "Failed to allocate the handle for dump '%s'", filename);

    self->filename = strdup(filename);
    CHECK_GOTO(self->filename, free_self, "Failed to copy the filename for dump '%s'", filename);

    self->fd = fopen(filename, "w");
    CHECK_GOTO(filename, free_filename, "Failed to open the dump '%s'", filename);

    *handle = self;

    LOGI("Attached to the dump '%s'", filename);
    return 0;

free_filename:
    free(self->filename);

free_self:
    free(self);
    return ENOMEM;
}

void device_sd_destroy(device_session_dumper_handle_t* self) {
    if (!self || !*self) {
        return;
    }

    free((*self)->filename);
    fclose((*self)->fd);
    free(self);

    *self = nullptr;
}

int device_sd_add_measurement(device_session_dumper_handle_t self, const device_measurement_t* measurement) {
    CHECK(measurement, EINVAL, "The given measurement is null");

    CHECK(
        !p_dump_string(self,
            "measurement: timestamp = %d, device_id = '%s', temperature = %f, humidity = %f, battery = %f\n",
            measurement->timestamp, measurement->device_id, measurement->temperature, measurement->humidity, measurement->battery_level
        ),
        EIO, "Failed to dump the measurement to the file '%s'", self->filename
    );

    return 0;
}

int device_sd_add_alert(device_session_dumper_handle_t self, const device_alert_t* alert) {
    CHECK(alert, EINVAL, "The given alert is null");

    CHECK(
        !p_dump_string(self,
            "alert: timestamp = %d, device_id = '%s', alert = '%s', value = %f\n",
            alert->timestamp, alert->device_id, alert->type, alert->value
        ),
        EIO, "Failed to dump the alert to the file '%s'", self->filename
    );

    return 0;
}

static error_t p_dump_string(device_session_dumper_handle_t self, const char* fmt, ...) {
    char* buf = nullptr;
    va_list args = {};

    va_start(args, fmt);
    const int count = asprintf(&buf, fmt, args);
    va_end(args);

    CHECK(count != -1, TEL_ERROR, "Failed to format the string");
    CHECK(fwrite(buf, 1, count, self->fd) == count, TEL_ERROR, "Failed to write line to the dump '%s'", self->filename);
    CHECK(!fflush(self->fd), TEL_ERROR, "Failed to flush to the dump '%s'", self->filename);

    return TEL_OK;
}
