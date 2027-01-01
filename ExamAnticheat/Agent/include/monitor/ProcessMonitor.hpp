#pragma once
#include <Event.hpp>
#include <EventQueue.hpp>
#include <monitor/PeriodicMonitor.hpp>
#include <monitor/ProcessInfo.hpp>
#include <chrono>
#include <cstdint>
#include <functional>
#include <mutex>
#include <optional>
#include <unordered_map>

class ProcessMonitor final : public PeriodicMonitor {
public:
	using ProcessMap = std::unordered_map<std::uint32_t, ProcessInfo>;
	using ProcessProvider = std::function<std::optional<ProcessMap>()>;

	explicit ProcessMonitor(EventQueue<Event>& event_queue, ProcessProvider process_provider = query_running_processes, std::chrono::milliseconds interval = std::chrono::milliseconds(1000));

	~ProcessMonitor() override;
	void collect() override;
	std::optional<ProcessMap> snapshot();
	void reset();
	static std::optional<ProcessMap> query_running_processes();

private:
	EventQueue<Event>& event_queue_;
	ProcessProvider process_provider_;
	std::mutex mutex_;
	std::optional<ProcessMap> last_processes_;

};