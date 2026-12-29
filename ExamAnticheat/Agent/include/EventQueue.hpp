#pragma once
#include <queue>
#include <mutex>
#include <optional>
#include <condition_variable>
#include  <cstddef>
#include <utility>

template<typename T>
class EventQueue {
public:
	explicit EventQueue(std::size_t max_size=1000) : max_size_(max_size) {}

	bool push(T item) {
		{
			std::lock_guard<std::mutex> lock(mutex_);
			if (closed_) {
				return false;
			}
			if (queue_.size() >= max_size_) {
				++dropped_count_;
				return false;
			}
			queue_.push(std::move(item));
		}
		cond_var_.notify_one();
		return true;
	}

	std::optional<T> pop() {
		std::unique_lock<std::mutex> lock(mutex_);
		cond_var_.wait(lock, [this]() { return !queue_.empty() || closed_; });

		if(queue_.empty()) {
			return std::nullopt;
		}

		T item = std::move(queue_.front());
		queue_.pop();
		return item;
	}

	void close() {
		{
			std::lock_guard<std::mutex> lock(mutex_);
			closed_ = true;
		}
		cond_var_.notify_all();
	}

	void reset() {
		std::lock_guard<std::mutex> lock(mutex_);
		std::queue<T> empty;
		std::swap(queue_, empty);
		dropped_count_ = 0;
		closed_ = false;
	}

	std::size_t dropped_count() const {
		std::lock_guard<std::mutex> lock(mutex_);
		return dropped_count_;
	}

	std::size_t size() const {
		std::lock_guard<std::mutex> lock(mutex_);
		return queue_.size();
	}

private:
	std::queue<T> queue_;
	mutable std::mutex mutex_;
	std::condition_variable cond_var_;
	std::size_t max_size_;
	std::size_t dropped_count_ = 0;
	bool closed_ = false;

	


};