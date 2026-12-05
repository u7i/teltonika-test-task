// Created by Anton. Part of the Teltonika-Test-Task project
#include "private/utils/log.h"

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

void log_set_user_sink(const log_sink_t sink, void* arg) {
    pthread_mutex_lock(&p_user_sink_lock);
    p_user_sink = sink;
    p_user_sink_arg = arg;
    pthread_mutex_unlock(&p_user_sink_lock);
}

void p_log_message(const char* level, const char* tag, const char* fmt, va_list args) {
    char buf[1024];
    vsnprintf(buf, sizeof(buf), fmt, args);

    struct timespec ts = {0};
    clock_gettime(CLOCK_REALTIME, &ts);

    p_console_sink(level, ts, tag, buf);

    if (p_user_sink) {
        p_user_sink(level, ts, tag, buf, p_user_sink_arg);
    }
}

void p_console_sink(const char *level, const struct timespec time, const char *tag, const char *text) {
    // Format time down to seconds
    struct tm tm = {0};
    localtime_r(&time.tv_sec, &tm);

    char fmt_time_sec[32];
    strftime(fmt_time_sec, sizeof(fmt_time_sec), "%Y-%m-%d %H:%M:%S", &tm);

    // Use mutex to ensure that messages will not be interrupted
    pthread_mutex_lock(&p_console_sink_lock);
    printf("%s %s.%03ld [%s] %s\n", level, fmt_time_sec, time.tv_nsec / 1'000'000, tag, text);
    pthread_mutex_unlock(&p_console_sink_lock);
}
