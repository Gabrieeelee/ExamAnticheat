cmake_minimum_required(VERSION 3.20)
project(AplExamAgent VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)
FetchContent_Declare(
    json
    URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz
)
FetchContent_MakeAvailable(json)

# --- Eseguibile principale ---
add_executable(apl_agent
    src/main.cpp
    src/NetworkManager.cpp
    src/Config.cpp
    src/monitor/PeriodicMonitor.cpp
    src/monitor/MonitorManager.cpp
    src/monitor/WindowMonitor.cpp
    src/monitor/ProcessMonitor.cpp
)
target_include_directories(apl_agent PRIVATE include)
target_link_libraries(apl_agent PRIVATE nlohmann_json::nlohmann_json)
if(WIN32)
    target_link_libraries(apl_agent PRIVATE ws2_32)
    target_compile_definitions(apl_agent PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
endif()

configure_file(config.example.json ${CMAKE_CURRENT_BINARY_DIR}/config.example.json COPYONLY)

# --- Test ---
enable_testing()

add_executable(event_queue_test
    test/EventQueueTest.cpp
)
target_include_directories(event_queue_test PRIVATE include)
add_test(NAME EventQueueTest COMMAND event_queue_test)

add_executable(window_monitor_test
    test/WindowMonitorTest.cpp
    src/monitor/PeriodicMonitor.cpp
    src/monitor/WindowMonitor.cpp
 )
target_include_directories(window_monitor_test PRIVATE include)
target_link_libraries(window_monitor_test PRIVATE nlohmann_json::nlohmann_json)
if(WIN32)
    target_compile_definitions(window_monitor_test PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
endif()
add_test(NAME WindowMonitorTest COMMAND window_monitor_test)


add_executable(process_monitor_test
    test/ProcessMonitorTest.cpp
    src/monitor/PeriodicMonitor.cpp
    src/monitor/ProcessMonitor.cpp
)
target_include_directories(process_monitor_test PRIVATE include)
target_link_libraries(process_monitor_test PRIVATE nlohmann_json::nlohmann_json)
if(WIN32)
    target_compile_definitions(process_monitor_test PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
endif()
add_test(NAME ProcessMonitorTest COMMAND process_monitor_test)