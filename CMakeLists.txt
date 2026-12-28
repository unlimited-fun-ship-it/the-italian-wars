cmake_minimum_required(VERSION 3.20)
project(italian-wars VERSION 1.42.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(ITALIAN_WARS_BUILD_GAME "Build the raylib game client" ON)
option(ITALIAN_WARS_BUILD_TESTS "Build the headless test suite" ON)
set(ITALIAN_WARS_VERSION_OVERRIDE "" CACHE STRING "Override the version reported by the updater (testing only)")

if(ITALIAN_WARS_VERSION_OVERRIDE)
    set(ITALIAN_WARS_VERSION_STRING "${ITALIAN_WARS_VERSION_OVERRIDE}")
else()
    set(ITALIAN_WARS_VERSION_STRING "${PROJECT_VERSION}")
endif()

set(ITALIAN_WARS_SQUIRREL_SOURCES
    third_party/squirrel/squirrel/sqapi.cpp
    third_party/squirrel/squirrel/sqbaselib.cpp
    third_party/squirrel/squirrel/sqclass.cpp
    third_party/squirrel/squirrel/sqcompiler.cpp
    third_party/squirrel/squirrel/sqdebug.cpp
    third_party/squirrel/squirrel/sqfuncstate.cpp
    third_party/squirrel/squirrel/sqlexer.cpp
    third_party/squirrel/squirrel/sqmem.cpp
    third_party/squirrel/squirrel/sqobject.cpp
    third_party/squirrel/squirrel/sqstate.cpp
    third_party/squirrel/squirrel/sqtable.cpp
    third_party/squirrel/squirrel/sqvm.cpp
)
add_library(italian_wars_squirrel STATIC ${ITALIAN_WARS_SQUIRREL_SOURCES})
target_include_directories(italian_wars_squirrel PUBLIC "${CMAKE_SOURCE_DIR}/third_party/squirrel/include")
target_include_directories(italian_wars_squirrel PRIVATE "${CMAKE_SOURCE_DIR}/third_party/squirrel/squirrel")
set_target_properties(italian_wars_squirrel PROPERTIES CXX_STANDARD 11 CXX_STANDARD_REQUIRED ON)
if(CMAKE_SIZEOF_VOID_P EQUAL 8)
    target_compile_definitions(italian_wars_squirrel PUBLIC _SQ64)
endif()
if(NOT MSVC)
    target_compile_options(italian_wars_squirrel PRIVATE -w)
endif()

add_library(italian_wars_core STATIC src/world.cpp src/battle.cpp src/updater.cpp src/family.cpp src/content.cpp src/scripting.cpp)
target_link_libraries(italian_wars_core PUBLIC italian_wars_squirrel)
target_include_directories(italian_wars_core PUBLIC "${CMAKE_SOURCE_DIR}/src" "${CMAKE_SOURCE_DIR}/third_party")
target_compile_options(italian_wars_core PRIVATE -Wall -Wextra -Wpedantic)
target_compile_definitions(italian_wars_core PUBLIC ITALIAN_WARS_VERSION="${ITALIAN_WARS_VERSION_STRING}")

if(ITALIAN_WARS_BUILD_GAME)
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

    if(WIN32)
        enable_language(RC)
        configure_file("${CMAKE_SOURCE_DIR}/assets/win/italian-wars.rc.in" "${CMAKE_BINARY_DIR}/italian-wars.rc" @ONLY)
    endif()

    add_executable(italian-wars src/main.cpp)
    target_link_libraries(italian-wars PRIVATE italian_wars_core raylib)
    target_compile_options(italian-wars PRIVATE -Wall -Wextra)
    if(WIN32)
        target_sources(italian-wars PRIVATE "${CMAKE_BINARY_DIR}/italian-wars.rc")
    endif()
    if(MINGW)
        # Portable Windows build: GUI subsystem (no console window on double
        # click) with the C++/GCC runtimes linked in, so no MinGW DLLs are
        # needed next to the .exe.
        target_link_options(italian-wars PRIVATE -mwindows -static -static-libgcc -static-libstdc++)
    endif()
    if(CMAKE_BUILD_TYPE STREQUAL "Release" OR CMAKE_BUILD_TYPE STREQUAL "RelWithDebInfo")
        target_compile_options(italian-wars PRIVATE -O2)
    endif()

    # Assets stay next to the executable for a portable local build.
    add_custom_command(TARGET italian-wars POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                "${CMAKE_SOURCE_DIR}/assets" "$<TARGET_FILE_DIR:italian-wars>/assets"
        COMMENT "Copying Italian Wars assets next to the binary")
endif()

if(ITALIAN_WARS_BUILD_TESTS)
    enable_testing()
    add_executable(italian-wars_tests tests/world_tests.cpp)
    target_link_libraries(italian-wars_tests PRIVATE italian_wars_core)
    target_compile_definitions(italian-wars_tests PRIVATE ITALIAN_WARS_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
    target_compile_options(italian-wars_tests PRIVATE -Wall -Wextra -Wpedantic)
    add_test(NAME world_tests COMMAND italian-wars_tests)
    set_tests_properties(world_tests PROPERTIES WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")

    add_executable(italian-wars_battle_tests tests/battle_tests.cpp)
    target_link_libraries(italian-wars_battle_tests PRIVATE italian_wars_core)
    target_compile_options(italian-wars_battle_tests PRIVATE -Wall -Wextra -Wpedantic)
    add_test(NAME battle_tests COMMAND italian-wars_battle_tests)
    set_tests_properties(battle_tests PROPERTIES WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")

    add_executable(italian-wars_updater_tests tests/updater_tests.cpp)
    target_link_libraries(italian-wars_updater_tests PRIVATE italian_wars_core)
    target_compile_options(italian-wars_updater_tests PRIVATE -Wall -Wextra -Wpedantic)
    add_test(NAME updater_tests COMMAND italian-wars_updater_tests)
    set_tests_properties(updater_tests PROPERTIES WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
endif()
