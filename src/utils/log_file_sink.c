// Created by Anton. Part of the Teltonika-Test-Task project
#include "private/utils/log_file_sink.h"

#include "utils/macro.h"

#include <stdio.h>
#include <stdlib.h>
#include <errno.h>

int lfs_create(const char* filename, log_file_sink_handle_t* handle) {
    CHECK(handle, EINVAL, "The given handle is null");

    log_file_sink_handle_t self = calloc(1, sizeof(struct log_file_sink_t));
    CHECK(self, ENOMEM, "Failed to allocate the handle for file '%s'", filename);

    self->fd = fopen(filename, "w");
    CHECK_GOTO(filename, free, "Failed to open the file '%s'", filename);

    pthread_mutex_init(&self->lock, nullptr);
    *handle = self;

    LOGI("Attached to the file '%s'", filename);
    return 0;

free:
    free(self);
    return ENOMEM;
}

void lfs_destroy(log_file_sink_handle_t* self) {
    if (!self || !*self) {
        return;
    }

    fclose((*self)->fd);
    free(self);

    *self = nullptr;
}

log_sink_t lfs_sink() {
    return p_log_sink;
}

void p_log_sink(const char* level, struct timespec time, const char* tag, const char* text, void* arg) {
    log_file_sink_handle_t self = arg;

    // Format time down to seconds
    struct tm tm = {0};
    localtime_r(&time.tv_sec, &tm);

    char fmt_time_sec[32];
    strftime(fmt_time_sec, sizeof(fmt_time_sec), "%Y-%m-%d %H:%M:%S", &tm);

    // Use the default console logger format
    char buf[2048];
    const int n = snprintf(buf, sizeof(buf), "%s %s.%03ld [%s] %s\n", level, fmt_time_sec, time.tv_nsec / 1'000'000, tag, text);

    // We don't care about the errors, as any errors publishing in the sink may cause infinite loop
    pthread_mutex_lock(&self->lock);
    fwrite(buf, 1, n, self->fd);
    pthread_mutex_unlock(&self->lock);
}
