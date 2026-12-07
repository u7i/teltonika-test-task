// Created by Anton. Part of the Teltonika-Test-Task project
#pragma once

#include <stdint.h>
#include <time.h>

/** Cosmetic alias for the seconds. */
typedef time_t sec_i32_t;

/** Cosmetic alias for the milliseconds. */
typedef int64_t ms_i64_t;

/** Sleeps for given number of milliseconds. */
void sleep_ms(ms_i64_t duration_ms);

/** Returns the UTC Unix timestamp in milliseconds. */
ms_i64_t now_utc_ms();
