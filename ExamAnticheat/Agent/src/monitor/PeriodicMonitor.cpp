#include <monitor/PeriodicMonitor.hpp>
#include<iostream>
#include<exception>

PeriodicMonitor::PeriodicMonitor(std::chrono::milliseconds interval)
	: interval_(interval) {}

PeriodicMonitor::~PeriodicMonitor() {
	stop();
}

void PeriodicMonitor::start() {
	std::lock_guard<std::mutex> lifecycle(lifecycle_mutex_);

	{
		std::lock_guard<std::mutex> lock(mutex_);

		if (running_) {
			return;
		}
	}

	if (worker_.joinable()) {
		worker_.join();
	}

	std::lock_guard<std::mutex> lock(mutex_);

	worker_ = std::thread(&PeriodicMonitor::run_loop, this);
	running_ = true;
}

void PeriodicMonitor::stop() {
	std::lock_guard<std::mutex> lifecycle(lifecycle_mutex_);

	{
		std::lock_guard<std::mutex> lock(mutex_);
		running_ = false;
	}

	cv_.notify_all();

	if (worker_.joinable()) {
		worker_.join();
	}
}

void PeriodicMonitor::run_loop() {
	std::unique_lock<std::mutex> lock(mutex_);
	while (running_) {
		lock.unlock();
		try {
			collect();
		}
		catch (const std::exception& e) {
			std::cerr << "[Monitor] Errore durante la raccolta: "
					  << e.what() << '\n';

			lock.lock();
			running_ = false;
			return;
		}
		catch (...) {
			std::cerr << "[Monitor] Errore sconosciuto\n";

			lock.lock();
			running_ = false;
			return;
		}
		lock.lock();
		cv_.wait_for(lock, interval_, [this]() { return !running_; });
	}
}