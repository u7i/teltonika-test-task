// Created by Anton. Part of the Teltonika-Test-Task project
#pragma once

#include "log.h"

#define CHECK(Expr, Err, Message, ...) \
    if (!(Expr)) {                     \
        LOGE(Message, ##__VA_ARGS__);  \
        return (Err);                  \
    }

#define CHECK_WARN(Expr, Err, Message, ...) \
    if (!(Expr)) {                          \
        LOGW(Message, ##__VA_ARGS__);       \
        return (Err);                       \
    }

#define CHECK_GOTO(Expr, Lbl, Message, ...) \
    if (!(Expr)) {                          \
        LOGE(Message, ##__VA_ARGS__);       \
        goto Lbl;                           \
    }
