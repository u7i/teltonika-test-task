// Created by Anton. Part of the Teltonika-Test-Task project
#pragma once

#define LOGI(Fmt, ...) logi(LOG_TAG, Fmt, ##__VA_ARGS__);

#define LOGW(Fmt, ...) logw(LOG_TAG, Fmt, ##__VA_ARGS__);

#define LOGE(Fmt, ...) loge(LOG_TAG, Fmt, ##__VA_ARGS__);

#define CHECK(Expr, Err, Message, ...) \
    if (!(Expr)) {                     \
        LOGE(Message, ##__VA_ARGS__);  \
        return (Err);                  \
    }

#define CHECK_GOTO(Expr, Lbl, Message, ...) \
    if (!(Expr)) {                          \
        LOGE(Message, ##__VA_ARGS__);       \
        goto Lbl;                           \
    }