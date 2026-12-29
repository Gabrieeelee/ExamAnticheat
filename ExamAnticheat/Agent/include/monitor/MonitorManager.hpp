#pragma once

#include <memory>
#include <vector>
#include <monitor/Monitor.hpp>

class MonitorManager {
public:
    MonitorManager();
    ~MonitorManager();

    MonitorManager(const MonitorManager&) = delete;
    MonitorManager& operator=(const MonitorManager&) = delete;

    void add_monitor(std::unique_ptr<Monitor> monitor);
    void start_all();
    void stop_all();

private:
    std::vector<std::unique_ptr<Monitor>> monitors_;
};