// Created by Anton. Part of the Teltonika-Test-Task project
#include "private/devices/device_session_dumper.h"

#include "devices/device_utils.h"
#include "utils/macro.h"

#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <string.h>
#include <stdarg.h>
#include <unistd.h>

int device_sd_create(const char* filename, device_session_dumper_handle_t* handle) {
    CHECK(handle, EINVAL, "The output handle is null");
    CHECK(filename, EINVAL, "The given filename is null");

    device_session_dumper_handle_t self = calloc(1, sizeof(struct device_session_dumper_t));
    CHECK(self, ENOMEM, "Failed to allocate the handle for dump '%s'", filename);

    self->filename = strdup(filename);
    CHECK_GOTO(self->filename, free, "Failed to copy the filename for dump '%s'", filename);

    self->fd = fopen(filename, "w");
    CHECK_GOTO(self->fd, free, "Failed to open the dump '%s'", filename);

    *handle = self;

    LOGI("Created the dump '%s'", filename);
    return 0;

free:
    free(self->filename);
    free(self);
    return ENOMEM;
}

void device_sd_destroy(device_session_dumper_handle_t* self) {
    if (!self || !*self) {
        return;
    }

    free((*self)->filename);
    fclose((*self)->fd);
    free(*self);

    *self = nullptr;
}

int device_sd_add_measurement(device_session_dumper_handle_t self, const device_measurement_t* measurement) {
    CHECK(measurement, EINVAL, "The given measurement is null");

    CHECK(
        !p_dump_string(self,
            "measurement: timestamp = %d, device_id = '%s', temperature = %.02f, humidity = %.02f, battery = %.02f\n",
            measurement->timestamp, measurement->device_id, measurement->temperature, measurement->humidity, measurement->battery
        ),
        EIO, "Failed to dump the measurement to the file '%s'", self->filename
    );

    return 0;
}

int device_sd_add_alert(device_session_dumper_handle_t self, const device_alert_t* alert) {
    CHECK(alert, EINVAL, "The given alert is null");

    CHECK(
        !p_dump_string(self,
            "alert: timestamp = %d, device_id = '%s', alert = '%s', value = %.02f\n",
            alert->timestamp, alert->device_id, device_alert_type_to_str(alert->type), alert->value
        ),
        EIO, "Failed to dump the alert to the file '%s'", self->filename
    );

    return 0;
}

static error_t p_dump_string(device_session_dumper_handle_t self, const char* fmt, ...) {
    char* buf = nullptr;
    va_list args = {};

    va_start(args, fmt);
    const int count = vasprintf(&buf, fmt, args);
    va_end(args);

    CHECK(count >= 0, TEL_ERROR, "Failed to format the string");
    CHECK(fwrite(buf, 1, count, self->fd) == (size_t)count, TEL_ERROR, "Failed to write line to the dump '%s'", self->filename);
    CHECK(!fflush(self->fd), TEL_ERROR, "Failed to flush to the dump '%s'", self->filename);
    CHECK(!fsync(fileno(self->fd)), TEL_ERROR, "Failed to sync the dump '%s' to disk", self->filename);

    return TEL_OK;
}
