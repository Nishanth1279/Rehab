cmake_minimum_required(VERSION 3.20)

project(FLEXCARE_UnitTests LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(GTest REQUIRED)

enable_testing()

# --------------------------------------------------
# Actual FLEXCARE firmware source files
# --------------------------------------------------

set(FIRMWARE_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/../Core/Src/Software/exercise_logic.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../Core/Src/Software/exercise_config.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../Core/Src/Software/sensor_processing.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../Core/Src/Software/ble_link.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../Core/Src/Firmware/board_io.c
   ${CMAKE_CURRENT_SOURCE_DIR}/../Core/Src/Firmware/uart_comm.c
)

# --------------------------------------------------
# Hardware mock source files
# --------------------------------------------------

set(MOCK_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/Mocks/mock_mpu6500.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Mocks/mock_uart_hal.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Mocks/mock_hal.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Mocks/mock_board_io.c
)

# --------------------------------------------------
# GoogleTest executable
# --------------------------------------------------

add_executable(FLEXCARE_Tests

    UnitTests/test_exercise_logic.cpp
    UnitTests/test_exercise_config.cpp
    UnitTests/test_sensor_processing.cpp
   UnitTests/test_ble_link.cpp
	UnitTests/test_board_io.cpp
  UnitTests/test_uart_comm.cpp
    ${FIRMWARE_SOURCES}
    ${MOCK_SOURCES}
)

# --------------------------------------------------
# Include directories
# --------------------------------------------------

target_include_directories(FLEXCARE_Tests BEFORE PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/Mocks
)

target_include_directories(FLEXCARE_Tests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../Core/Inc
    ${CMAKE_CURRENT_SOURCE_DIR}/../Core/Inc/Software
)

# --------------------------------------------------
# Libraries
# --------------------------------------------------

target_link_libraries(FLEXCARE_Tests PRIVATE
    GTest::gtest_main
    m
)

# --------------------------------------------------
# Code coverage
# --------------------------------------------------

if(CMAKE_C_COMPILER_ID STREQUAL "GNU")

    target_compile_options(FLEXCARE_Tests PRIVATE
        --coverage
        -O0
        -g
    )

    target_link_options(FLEXCARE_Tests PRIVATE
        --coverage
    )

endif()

# --------------------------------------------------
# GoogleTest discovery
# --------------------------------------------------

include(GoogleTest)

gtest_discover_tests(FLEXCARE_Tests)
# --------------------------------------------------
# MPU6500 production driver tests
# --------------------------------------------------

add_executable(MPU6500_Tests

    UnitTests/test_mpu6500.cpp

    ../Core/Src/Firmware/mpu6500.c

    Mocks/mock_i2c_hal.c
)

target_include_directories(MPU6500_Tests BEFORE PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/Mocks
)

target_include_directories(MPU6500_Tests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../Core/Inc
    ${CMAKE_CURRENT_SOURCE_DIR}/../Core/Inc/Firmware
)

target_link_libraries(MPU6500_Tests PRIVATE
    GTest::gtest_main
)

if(CMAKE_C_COMPILER_ID STREQUAL "GNU")

    target_compile_options(MPU6500_Tests PRIVATE
        --coverage
        -O0
        -g
    )

    target_link_options(MPU6500_Tests PRIVATE
        --coverage
    )

endif()

gtest_discover_tests(MPU6500_Tests)
# ==========================================
# Power Manager and Watchdog Unit Tests
# ==========================================

add_executable(PowerManager_Tests
    UnitTests/test_power_manager.cpp
    UnitTests/test_watchdog.cpp
    ../Core/Src/Firmware/power_manager.c
    ../Core/Src/Firmware/watchdog.c
    PowerMocks/mock_power_hal.c
)

target_include_directories(PowerManager_Tests BEFORE PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/PowerMocks
)

target_include_directories(PowerManager_Tests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../Core/Inc
    ${CMAKE_CURRENT_SOURCE_DIR}/../Core/Inc/Firmware
)

target_link_libraries(PowerManager_Tests PRIVATE
    GTest::gtest_main
)

if(CMAKE_C_COMPILER_ID STREQUAL "GNU")
    target_compile_options(PowerManager_Tests PRIVATE
        --coverage -O0 -g
    )
    target_link_options(PowerManager_Tests PRIVATE
        --coverage
    )
endif()

gtest_discover_tests(PowerManager_Tests)
