cmake_minimum_required(VERSION 4.3)
project(teltonika_test_task C)

set(CMAKE_C_STANDARD 23)

include_directories(include)
include_directories(.)

add_executable(teltonika_test_task
        include/utils/log.h
        include/utils/log_file_sink.h
        include/utils/log_macro.h

        include/measurements/measurement.h

        include/devices/device_storage.h
        include/devices/device.h

        include/alerts/alert.h
        include/alerts/alert_monitor.h

        include/mqtt/mqtt_message_parser.h
        include/mqtt/mqtt_device_client.h

        private/utils/log.h
        private/utils/log_file_sink.h

        src/utils/log.c
        src/utils/log_file_sink.c
        src/main.c
)

find_package(PkgConfig REQUIRED)
pkg_check_modules(MOSQUITTO REQUIRED IMPORTED_TARGET libmosquitto)

target_link_libraries(teltonika_test_task PRIVATE PkgConfig::MOSQUITTO)