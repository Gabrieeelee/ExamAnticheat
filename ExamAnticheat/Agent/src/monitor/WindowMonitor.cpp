#include <monitor/WindowMonitor.hpp>
#include <utils/ScopeHandle.hpp>
#include <filesystem>
#include <utility>
#include <vector>
#include <windows.h>


namespace {
	std::string wstring_to_utf8(const std::wstring& wstr) {

		if (wstr.empty()) 
			return std::string();

		int size_needed = WideCharToMultiByte(CP_UTF8, 0, wstr.data(), static_cast<int>(wstr.size()), nullptr, 0, nullptr, nullptr);

		if (size_needed <= 0)
			return {};

		std::string utf8(static_cast<size_t>(size_needed), '\0');
		WideCharToMultiByte(CP_UTF8, 0, wstr.data(), static_cast<int>(wstr.size()), utf8.data(), size_needed, nullptr, nullptr);
		return utf8;
	} 
}

WindowMonitor::WindowMonitor(EventQueue<Event>& queue, AppProvider app_provider, std::chrono::milliseconds interval)
	: event_queue(queue), app_provider_(std::move(app_provider)), PeriodicMonitor(interval)  {}

WindowMonitor::~WindowMonitor() {
	stop();
}

std::optional<std::string> WindowMonitor::snapshot() {

	auto current_app = app_provider_ ? app_provider_() : std::nullopt;

	std::lock_guard<std::mutex> lock(mutex_);

	if (current_app && !current_app->empty()) {
		last_app_ = *current_app;
	}
	return current_app;
}

void WindowMonitor::reset() {
	std::lock_guard<std::mutex> lock(mutex_);
	last_app_.reset();
}

void WindowMonitor::collect() {
	if (!app_provider_) {
		return;
	}

	auto current_app = app_provider_();
	if (!current_app || current_app->empty()) {
		return;
	}

	std::optional<std::string> previous_app;
	{
		std::lock_guard<std::mutex> lock(mutex_);

		if(!last_app_.has_value()) {
			last_app_ = *current_app;
			return;
		}

		if(*last_app_==*current_app) {
			return;
		}

		previous_app = *last_app_;
		last_app_ = *current_app;
	}

	Event event;
	event.timestamp = current_utc_timestamp();
	event.type = EventType::WINDOW_CHANGED;
	event.data = {
		{ "previous_application", previous_app.value_or("") },
		{ "application", *current_app }
	};

	event_queue.push(std::move(event));
	
}

std::optional<std::string> WindowMonitor::query_foreground_app() {
	
	HWND hwnd = GetForegroundWindow();
	if (hwnd==nullptr) {
		return std::nullopt;
	}

	DWORD process_id = 0;
	GetWindowThreadProcessId(hwnd, &process_id);
	if (process_id == 0) {
		return std::nullopt;
	}

	ScopeHandle process(OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, process_id));
	if(!process)
		return std::nullopt;

	DWORD size = 1024;
	std::wstring buffer(size, L'\0');
	if (!QueryFullProcessImageNameW(process.get(), 0, buffer.data(), &size)) {
		return std::nullopt;
	}
	buffer.resize(size);

	std::wstring filename = std::filesystem::path(buffer).filename().wstring();
	std::string utf8_filename = wstring_to_utf8(filename);
	if (utf8_filename.empty()) {
		return std::nullopt;
	}

	return utf8_filename;
}