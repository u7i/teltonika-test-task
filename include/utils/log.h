// Created by Anton. Part of the Teltonika-Test-Task project
#pragma once

#include <time.h>

/** The sink for the log messages. Should not use any log methods internally. */
typedef void(*log_sink_t)(const char* level, struct timespec time, const char* tag, const char* text, void* arg);

/** Prints the info message. */
void logi(const char* tag, const char* fmt, ...);

/** Prints the warning message. */
void logw(const char* tag, const char* fmt, ...);

/** Prints the error message. */
void loge(const char* tag, const char* fmt, ...);

/** Sets an additional user sink in addition to the existing console one. */
void log_set_user_sink(log_sink_t sink, void* arg);

/** Utility macro which logs an info using the module LOG_TAG. */
#define LOGI(Fmt, ...) logi(LOG_TAG, Fmt, ##__VA_ARGS__);

/** Utility macro which logs a warning using the module LOG_TAG. */
#define LOGW(Fmt, ...) logw(LOG_TAG, Fmt, ##__VA_ARGS__);

/** Utility macro which logs an error using the module LOG_TAG. */
#define LOGE(Fmt, ...) loge(LOG_TAG, Fmt, ##__VA_ARGS__);
