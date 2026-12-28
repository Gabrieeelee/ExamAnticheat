#pragma once
#include <chrono>
#include <ctime>
#include <iomanip>
#include <nlohmann/json.hpp>
#include <sstream>
#include <string>

enum class EventType {
    WINDOW_CHANGED,
    PROCESS_STARTED,
    PROCESS_STOPPED,
    SHORTCUT_PRESSED
};

inline std::string event_type_to_string(EventType type) {
    switch (type) {
    case EventType::WINDOW_CHANGED:   return "WINDOW_CHANGED";
    case EventType::PROCESS_STARTED:  return "PROCESS_STARTED";
    case EventType::PROCESS_STOPPED:  return "PROCESS_STOPPED";
    case EventType::SHORTCUT_PRESSED: return "SHORTCUT_PRESSED";
    }
    return "UNKNOWN";
}

inline std::string current_utc_timestamp() {
    auto now = std::chrono::system_clock::now();
    std::time_t now_c = std::chrono::system_clock::to_time_t(now);
    std::tm utc_tm{};
#ifdef _WIN32
    gmtime_s(&utc_tm, &now_c);
#else
    gmtime_r(&now_c, &utc_tm);
#endif
    std::ostringstream oss;
    oss << std::put_time(&utc_tm, "%Y-%m-%dT%H:%M:%SZ");
    return oss.str();
}

struct Event {
    std::string session_id;
    std::string client_id;
    std::string event_id;
    std::string timestamp;
    EventType type;
    nlohmann::json data;

    nlohmann::json to_network_message() const {
        return {
            { "version", 1 },
            { "message_type", "EVENT" },
            { "payload",{
                { "session_id", session_id },
                { "client_id", client_id },
                { "event_id", event_id },
                { "timestamp", timestamp },
                { "type", event_type_to_string(type) },
                { "data", data }
            } }
        };
    }
};