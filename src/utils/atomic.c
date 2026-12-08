// Created by Anton. Part of the Teltonika-Test-Task project
#include "utils/atomic.h"

void atomic_bool_store(_Atomic(bool) *self, bool value) {
    __atomic_store_n(self, value, __ATOMIC_SEQ_CST);
}

bool atomic_bool_load(_Atomic(bool)* self) {
    const _Atomic(bool) state = __atomic_load_n(self, __ATOMIC_SEQ_CST);
    return state;
}