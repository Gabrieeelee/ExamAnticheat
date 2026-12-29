#pragma once

#include <monitor/PeriodicMonitor.hpp>
#include <EventQueue.hpp>
#include <Event.hpp>
#include <chrono>
#include <optional>
#include <string>
#include<functional>

class WindowMonitor final : public PeriodicMonitor {
public:
	using AppProvider = std::function<std::optional<std::string>()>;
	WindowMonitor(EventQueue<Event>& event_queue, AppProvider app_provider=query_foreground_app, std::chrono::milliseconds interval = std::chrono::milliseconds(500));
	~WindowMonitor() override;

	void collect() override;

	std::optional<std::string>snapshot();

	void reset();

	static std::optional<std::string> query_foreground_app();

private:
	EventQueue<Event>& event_queue;
	AppProvider app_provider_;
	std::mutex mutex_;
	std::optional<std::string> last_app_;


};