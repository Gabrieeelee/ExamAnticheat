#pragma once
#include<windows.h>

class ScopeHandle {
public:
	explicit ScopeHandle(HANDLE handle = nullptr) : handle_(handle) {}

	~ScopeHandle() {
		close();
	}

	ScopeHandle(const ScopeHandle&) = delete;
	ScopeHandle& operator=(const ScopeHandle&) = delete;

	ScopeHandle(ScopeHandle&& other) noexcept : handle_(other.handle_) {
		other.handle_ = nullptr;
	}

	ScopeHandle& operator=(ScopeHandle&& other) noexcept {
		if (this != &other) {
			close();
			handle_ = other.handle_;
			other.handle_ = nullptr;
		}
		return *this;
	}

	HANDLE get() const {
		return handle_;
	}

	bool is_valid() const {
		return handle_ != nullptr && handle_ != INVALID_HANDLE_VALUE;
	}

	explicit operator bool() const {
		return is_valid();
	}

	void close() {
		if (is_valid()) {
			CloseHandle(handle_);
			handle_ = nullptr;
		}
	}

private:
	HANDLE handle_ = nullptr;
};