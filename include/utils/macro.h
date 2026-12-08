// Created by Anton. Part of the Teltonika-Test-Task project
#pragma once

#include "log.h"

#define CHECK(Expr, Err, Message, ...)     \
    do {                                   \
        if (!(Expr)) {                     \
            LOGE(Message, ##__VA_ARGS__);  \
            return (Err);                  \
        }                                  \
    } while(0)

#define CHECK_VOID(Expr, Message, ...)     \
    do {                                   \
        if (!(Expr)) {                     \
            LOGE(Message, ##__VA_ARGS__);  \
            return;                        \
        }                                  \
    } while(0)


#define CHECK_GOTO(Expr, Lbl, Message, ...) \
    do {                                    \
        if (!(Expr)) {                      \
            LOGE(Message, ##__VA_ARGS__);   \
            goto Lbl;                       \
        }                                   \
    } while (0)

#define CHECK_GOTO_FULL(Expr, Lbl, Err, Message, ...) \
    do {                                              \
        if (!(Expr)) {                                \
            LOGE(Message, ##__VA_ARGS__);             \
            error = (Err);                            \
            goto Lbl;                                 \
        }                                             \
    } while (0)

#define CHECKW(Expr, Err, Message, ...)   \
    do {                                  \
        if (!(Expr)) {                    \
            LOGW(Message, ##__VA_ARGS__); \
            return (Err);                 \
        }                                 \
    } while (0)

#define CHECKW_GOTO(Expr, Lbl, Message, ...) \
    do {                                     \
        if (!(Expr)) {                       \
            LOGW(Message, ##__VA_ARGS__);    \
            goto Lbl;                        \
        }                                    \
    } while (0)

#define CHECKW_VOID(Expr, Message, ...)      \
    do {                                     \
        if (!(Expr)) {                       \
            LOGW(Message, ##__VA_ARGS__);    \
            return;                          \
        }                                    \
    } while (0)
