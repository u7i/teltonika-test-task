cmake_minimum_required(VERSION 4.3)
project(teltonika_test_task C)

set(CMAKE_C_STANDARD 23)

include_directories(include)
include_directories(.)

add_executable(teltonika_test_task
        include/utils/log.h
        include/devices/device_session_dumper.h
        include/utils/macro.h

        include/devices/device_alert_monitor.h
        include/devices/device_storage.h
        include/devices/device.h

        include/mqtt/mqtt_message_codec.h
        include/mqtt/mqtt_device_client.h

        private/utils/log.h
        private/devices/device_session_dumper.h

        private/devices/device_alert_monitor.h
        private/devices/device_storage.h

        src/utils/log.c
        src/devices/device_session_dumper.c

        src/devices/device_alert_monitor.c

        src/mqtt/mqtt_message_codec.c

        src/main.c
        src/mqtt/mqtt_device_client.c
        private/mqtt/mqtt_device_client.h
        include/utils/error.h
        include/utils/time.h
        src/utils/time.c
        src/devices/device_storage.c
        include/utils/types.h
        include/utils/atomic.h
        src/utils/atomic.c
        include/devices/device_utils.h
        src/devices/device_utils.c
)

find_package(PkgConfig REQUIRED)
find_package(cJSON REQUIRED)

pkg_check_modules(MOSQUITTO REQUIRED IMPORTED_TARGET libmosquitto)

target_link_libraries(teltonika_test_task PRIVATE PkgConfig::MOSQUITTO cjson)