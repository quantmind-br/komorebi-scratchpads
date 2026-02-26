cmake_minimum_required(VERSION 3.20)
project(komorebi-scratchpads VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(WIN32)
    add_definitions(-DUNICODE -D_UNICODE -DWIN32_LEAN_AND_MEAN -DNOMINMAX)
endif()

# Common library (shared between daemon and CLI)
add_library(kspad_common STATIC
    src/common/logging.cpp
    src/common/winapi_helpers.cpp
)
target_include_directories(kspad_common PUBLIC src/common src)

# Daemon executable
add_executable(kspad WIN32
    src/daemon/main.cpp
    src/daemon/daemon.cpp
    src/daemon/scratchpad.cpp
    src/daemon/window_matcher.cpp
    src/daemon/config.cpp
    src/daemon/ipc_server.cpp
    src/daemon/animation.cpp
    src/daemon/komorebi.cpp
)
target_include_directories(kspad PRIVATE src/daemon src/common src)
target_link_libraries(kspad PRIVATE kspad_common dwmapi)

# CLI executable
add_executable(kspadc
    src/cli/main.cpp
    src/cli/ipc_client.cpp
)
target_include_directories(kspadc PRIVATE src/cli src/common src)
target_link_libraries(kspadc PRIVATE kspad_common)

install(TARGETS kspad kspadc RUNTIME DESTINATION bin)
