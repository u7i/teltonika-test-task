// Created by Anton. Part of the Teltonika-Test-Task project
#include "private/utils/log.h"

#include "utils/time.h"

#include <stdio.h>
#include <stdarg.h>

void logi(const char* tag, const char* fmt, ...) {
    va_list args = {0};
    va_start(args, fmt);
    p_log_message("I", tag, fmt, args);
    va_end(args);
}

void logw(const char* tag, const char* fmt, ...) {
    va_list args = {0};
    va_start(args, fmt);
    p_log_message("W", tag, fmt, args);
    va_end(args);
}

void loge(const char* tag, const char* fmt, ...) {
    va_list args = {0};
    va_start(args, fmt);
    p_log_message("E", tag, fmt, args);
    va_end(args);
}

static void p_log_message(const char* level, const char* tag, const char* fmt, va_list args) {
    char text[1024];
    vsnprintf(text, sizeof(text), fmt, args);

    const ms_i64_t time = now_utc_ms();
    const time_t time_sec = (time_t)(time / 1000);

    // Format time down to seconds
    struct tm tm = {0};
    localtime_r(&time_sec, &tm);

    char fmt_time_sec[32];
    strftime(fmt_time_sec, sizeof(fmt_time_sec), "%Y-%m-%d %H:%M:%S", &tm);

    // Use mutex to ensure that messages will not be interrupted
    pthread_mutex_lock(&p_console_sink_mtx);
    printf("%s %s.%03u [%s] %s\n", level, fmt_time_sec, (uint32_t)(time % 1000), tag, text);
    pthread_mutex_unlock(&p_console_sink_mtx);
}
