#pragma once

#include <monitor/Monitor.hpp>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <thread>

class PeriodicMonitor : public Monitor {
public:
    explicit PeriodicMonitor(
        std::chrono::milliseconds interval
    );

    ~PeriodicMonitor() override;

    PeriodicMonitor(const PeriodicMonitor&) = delete;

    PeriodicMonitor& operator=(
        const PeriodicMonitor&
        ) = delete;

    void start() override;
    void stop() override;


    virtual void collect() = 0;

private:
    void run_loop();

    const std::chrono::milliseconds interval_;

    std::mutex lifecycle_mutex_;
    std::thread worker_;

    std::mutex mutex_;
    std::condition_variable cv_;

    bool running_ = false;
};