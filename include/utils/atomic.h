// Created by Anton. Part of the Teltonika-Test-Task project
#pragma once

///< Writes the value to the atomic bool
void atomic_bool_store(_Atomic(bool)* self, bool value);

///< Reads the value of the atomic bool
bool atomic_bool_load(_Atomic(bool)* self);