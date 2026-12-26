cmake_minimum_required(VERSION 3.20)
project(siltcrown VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(SILTCROWN_BUILD_GAME "Build the raylib game client" ON)
option(SILTCROWN_BUILD_TESTS "Build the headless test suite" ON)

add_library(siltcrown_core STATIC src/world.cpp)
target_include_directories(siltcrown_core PUBLIC "${CMAKE_SOURCE_DIR}/src")
target_compile_options(siltcrown_core PRIVATE -Wall -Wextra -Wpedantic)

if(SILTCROWN_BUILD_GAME)
    include(FetchContent)
    set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(BUILD_GAMES OFF CACHE BOOL "" FORCE)
    set(PLATFORM "Desktop" CACHE STRING "" FORCE)
    set(SUPPORT_AUDIO ON CACHE BOOL "" FORCE)
    FetchContent_Declare(
        raylib
        URL "https://github.com/raysan5/raylib/archive/refs/tags/5.5.tar.gz"
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )
    FetchContent_MakeAvailable(raylib)

    add_executable(siltcrown src/main.cpp)
    target_link_libraries(siltcrown PRIVATE siltcrown_core raylib)
    target_compile_options(siltcrown PRIVATE -Wall -Wextra)
    if(CMAKE_BUILD_TYPE STREQUAL "Release" OR CMAKE_BUILD_TYPE STREQUAL "RelWithDebInfo")
        target_compile_options(siltcrown PRIVATE -O2)
    endif()

    # Assets stay next to the executable for a portable local build.
    add_custom_command(TARGET siltcrown POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                "${CMAKE_SOURCE_DIR}/assets" "$<TARGET_FILE_DIR:siltcrown>/assets"
        COMMENT "Copying Siltcrown assets next to the binary")
endif()

if(SILTCROWN_BUILD_TESTS)
    enable_testing()
    add_executable(siltcrown_tests tests/world_tests.cpp)
    target_link_libraries(siltcrown_tests PRIVATE siltcrown_core)
    target_compile_options(siltcrown_tests PRIVATE -Wall -Wextra -Wpedantic)
    add_test(NAME world_tests COMMAND siltcrown_tests)
endif()
