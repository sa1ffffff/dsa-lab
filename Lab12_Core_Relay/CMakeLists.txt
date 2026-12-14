cmake_minimum_required(VERSION 3.16)
project(CoreRelay LANGUAGES C CXX)

option(RELAY_BUILD_WINDOW "Build the raylib programs" ON)
set(RELAY_RAYLIB_SOURCE_DIR "" CACHE PATH "Optional path to an unpacked raylib source tree")

# simulation + instructor helpers (no raylib)
add_library(relay_support STATIC src/relay_support.cpp src/relay_core.cpp)
target_include_directories(relay_support PUBLIC include)
target_compile_features(relay_support PUBLIC cxx_std_17)

# console checks for Tasks 1, 4, 5, 6
add_executable(relay_console src/console_tests.cpp)
target_link_libraries(relay_console PRIVATE relay_support)

if(RELAY_BUILD_WINDOW)
    if(RELAY_RAYLIB_SOURCE_DIR)
        set(BUILD_EXAMPLES OFF CACHE BOOL "Build raylib examples" FORCE)
        add_subdirectory("${RELAY_RAYLIB_SOURCE_DIR}" "${CMAKE_BINARY_DIR}/raylib")
    else()
        find_package(raylib CONFIG REQUIRED)
    endif()
    add_executable(core_relay src/main.cpp)
    target_link_libraries(core_relay PRIVATE relay_support raylib)

    add_executable(relay_warmup src/warmup.cpp)
    target_link_libraries(relay_warmup PRIVATE raylib)
endif()
