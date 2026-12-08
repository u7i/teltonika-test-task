cmake_minimum_required(VERSION 4.3)
project(teltonika_test_task C)

set(CMAKE_C_STANDARD 23)

include_directories(include)
include_directories(.)

add_library(teltonika_test_task_src
        include/utils/log.h
        include/utils/macro.h
        include/utils/error.h
        include/utils/time.h
        include/utils/types.h
        include/utils/atomic.h

        include/devices/device_session_dumper.h
        include/devices/device_alert_monitor.h
        include/devices/device_storage.h
        include/devices/device_utils.h
        include/devices/device.h

        include/mqtt/mqtt_message_codec.h
        include/mqtt/mqtt_device_client.h

        private/utils/log.h

        private/devices/device_session_dumper.h
        private/devices/device_alert_monitor.h
        private/devices/device_storage.h

        src/devices/device_session_dumper.c
        src/devices/device_alert_monitor.c
        src/devices/device_storage.c
        src/devices/device_utils.c

        private/mqtt/mqtt_device_client.h

        src/mqtt/mqtt_message_codec.c
        src/mqtt/mqtt_device_client.c

        src/utils/log.c
        src/utils/time.c
        src/utils/atomic.c
)

add_executable(teltonika_test_task_tests tests/mqtt_message_codec.c)
add_executable(teltonika_test_task src/main.c)

# target_compile_options(teltonika_test_task_src PRIVATE -Wall -Wextra -Werror)
# target_compile_options(teltonika_test_task_tests PRIVATE -Wall -Wextra -Werror)
# target_compile_options(teltonika_test_task_app PRIVATE -Wall -Wextra -Werror)

find_package(PkgConfig REQUIRED)
find_package(cJSON REQUIRED)
find_package(cmocka REQUIRED)

pkg_check_modules(MOSQUITTO REQUIRED IMPORTED_TARGET libmosquitto)

target_link_libraries(teltonika_test_task_src PRIVATE PkgConfig::MOSQUITTO cjson)
target_link_libraries(teltonika_test_task_tests PRIVATE teltonika_test_task_src cmocka::cmocka)
target_link_libraries(teltonika_test_task PRIVATE teltonika_test_task_src)