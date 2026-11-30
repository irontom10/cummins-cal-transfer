cmake_minimum_required(VERSION 3.22.1)
project(calibrationtransfer C)

set(CMAKE_C_STANDARD 90)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(ERRS_LIB "${CMAKE_CURRENT_LIST_DIR}/../../../errs-lib")
if(NOT EXISTS "${ERRS_LIB}/include/j_string.h")
    message(FATAL_ERROR "Initialize errs-lib: git submodule update --init --recursive")
endif()

add_library(caltransfer SHARED
    src/main/cpp/native_bridge.c
    src/main/cpp/rp1210_transport_android.c

    ../../core/ct_platform.c
    ../../core/config_store.c
    "${ERRS_LIB}/src/j_string.c"
    "${ERRS_LIB}/src/j_config.c"
    "${ERRS_LIB}/src/j_int.c"
    "${ERRS_LIB}/src/j_time.c"
    ../../core/j1939_transport.c
    ../../core/clip_transfer.c
    ../../core/echo_transfer.c
    ../../core/clip_crypto.c
    ../../core/clip_cal.c
    "${ERRS_LIB}/src/j_endian.c"
    ../../core/xcal_crc.c
)

target_include_directories(caltransfer PRIVATE
    src/main/cpp
    ../../core
    "${ERRS_LIB}/include"
)

find_library(log-lib log)
find_library(dl-lib dl)

target_link_libraries(caltransfer
    ${log-lib}
    ${dl-lib}
)
