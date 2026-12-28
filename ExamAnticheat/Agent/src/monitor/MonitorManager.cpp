#pragma once
#include<monitor/MonitorManager.hpp>
#include<utility>
#include<exception>

MonitorManager::MonitorManager() = default;

MonitorManager::~MonitorManager() {
	stop_all();
}

void MonitorManager::add_monitor(std::unique_ptr<Monitor> monitor) {
	if (monitor == nullptr) {
		return;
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