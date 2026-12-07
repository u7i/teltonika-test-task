// Created by Anton. Part of the Teltonika-Test-Task project
#include "utils/time.h"

void sleep_ms(const ms_i64_t duration_ms) {
    struct timespec ts;
    ts.tv_sec = (time_t)(duration_ms / 1000);
    ts.tv_nsec = (time_t)(duration_ms % 1000) * 1000000L;
    nanosleep(&ts, nullptr);
}

ms_i64_t now_utc_ms() {
    struct timespec ts = {0};
    clock_gettime(CLOCK_REALTIME, &ts);
    return 1000*ts.tv_sec + ts.tv_nsec / 1'000'000;
}
