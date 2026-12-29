#include<monitor/MonitorManager.hpp>
#include<utility>
#include<stdexcept>

MonitorManager::MonitorManager() = default;

MonitorManager::~MonitorManager() {
	stop_all();
}

void MonitorManager::add_monitor(std::unique_ptr<Monitor> monitor) {
	if (!monitor) {
		throw std::invalid_argument("Monitor cannot be null");
	}
	monitors_.push_back(std::move(monitor));
}

void MonitorManager::start_all() {
	for (const auto& monitor : monitors_) {
		monitor->start();
	}
}

void MonitorManager::stop_all() {
	for (const auto& monitor : monitors_) {
		monitor->stop();
	}
}