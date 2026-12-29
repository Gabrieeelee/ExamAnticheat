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


add_executable(apl_agent
    src/main.cpp
    src/NetworkManager.cpp
    src/Config.cpp
 "src/monitor/PeriodicMonitor.cpp" "src/monitor/MonitorManager.cpp")


target_include_directories(apl_agent PRIVATE include)


target_link_libraries(apl_agent PRIVATE nlohmann_json::nlohmann_json)

if(WIN32)
    target_link_libraries(apl_agent PRIVATE ws2_32)
    target_compile_definitions(apl_agent PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
endif()

configure_file(config.example.json ${CMAKE_CURRENT_BINARY_DIR}/config.example.json COPYONLY)

enable_testing()

add_executable(event_queue_test
    test/EventQueueTest.cpp
 "src/monitor/PeriodicMonitor.cpp" "src/monitor/MonitorManager.cpp")

target_include_directories(event_queue_test PRIVATE include)

add_test(NAME EventQueueTest COMMAND event_queue_test)