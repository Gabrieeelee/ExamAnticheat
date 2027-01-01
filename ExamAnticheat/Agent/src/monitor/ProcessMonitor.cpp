#include <monitor/ProcessMonitor.hpp>
#include <utils/ScopeHandle.hpp>
#include <utils/StringUtils.hpp>
#include <cstdio>
#include <string>
#include <utility>
#include <windows.h>
#include <tlhelp32.h>


namespace {
	bool is_same_instance(const ProcessInfo& a, const ProcessInfo& b) {
		if (a.application != b.application) {
			return false;
		}
		
		if (a.creation_time.has_value() && b.creation_time.has_value()) {
			return *a.creation_time == *b.creation_time;
		}
		return true;
	}

    std::optional<std::string> filetime_to_iso8601(std::uint64_t raw_filetime) {
        ULARGE_INTEGER uli{};
        uli.QuadPart = raw_filetime;

        FILETIME ft{};
        ft.dwLowDateTime = uli.LowPart;
        ft.dwHighDateTime = uli.HighPart;

        SYSTEMTIME st{};
        if (!FileTimeToSystemTime(&ft, &st)) {
            return std::nullopt;
        }

        char buffer[32];
        std::snprintf(
            buffer, sizeof(buffer),
            "%04u-%02u-%02uT%02u:%02u:%02uZ",
            st.wYear, st.wMonth, st.wDay,
            st.wHour, st.wMinute, st.wSecond
        );
        return std::string(buffer);
    }

	Event make_process_event(EventType type, std::uint32_t pid, const ProcessInfo& process_info, const std::string& timestamp) {
        nlohmann::json creation_time_json = nullptr;
		if (process_info.creation_time.has_value()) {
            if (auto iso = filetime_to_iso8601(*process_info.creation_time)) {
                creation_time_json = *iso;
            }
		}

        Event ev;
        ev.timestamp = timestamp;
		ev.type = type;
		ev.data = {
			{ "pid", pid },
			{ "application", process_info.application },
			{ "creation_time", creation_time_json }
		};

		return ev;
	}

    std::optional<std::uint64_t> query_process_creation_time(DWORD pid) {
		ScopeHandle process(OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid));
		if (!process) {
			return std::nullopt;
		}

        FILETIME creation_ft{};
		FILETIME exit_ft{};
		FILETIME kernel_ft{};
		FILETIME user_ft{};
		if (!GetProcessTimes(process.get(), &creation_ft, &exit_ft, &kernel_ft, &user_ft)) {
			return std::nullopt;
		}

		ULARGE_INTEGER uli{};
		uli.LowPart = creation_ft.dwLowDateTime;
		uli.HighPart = creation_ft.dwHighDateTime;
		return static_cast<std::uint64_t>(uli.QuadPart);
    }
}

ProcessMonitor::ProcessMonitor(EventQueue<Event>& event_queue, ProcessProvider process_provider, std::chrono::milliseconds interval)
	: PeriodicMonitor(interval), event_queue_(event_queue), process_provider_(std::move(process_provider)) {}

ProcessMonitor::~ProcessMonitor() {
	stop();
}

std::optional<ProcessMonitor::ProcessMap> ProcessMonitor::snapshot() {
	auto current = process_provider_ ? process_provider_() : std::nullopt;
	std::lock_guard<std::mutex> lock(mutex_);
	if (current.has_value()) {
		last_processes_ = *current;
	}
	return current;
}


void ProcessMonitor::reset() {
	std::lock_guard<std::mutex> lock(mutex_);
	last_processes_.reset();
}

void ProcessMonitor::collect() {
	if (!process_provider_) {
		return;
	}

	auto current_processes = process_provider_();
	if (!current_processes.has_value()) {
		return;
	}

	ProcessMap previous_process;
	ProcessMap current_process = std::move(*current_processes);
	{
		std::lock_guard<std::mutex> lock(mutex_);
		if (!last_processes_.has_value()) {
			last_processes_ = std::move(current_process);
			return;
		}
		previous_process = std::move(*last_processes_);
		last_processes_ = current_process;
	}

	const std::string now_timestamp = current_utc_timestamp();

	for (const auto& [pid, prev_info] : previous_process) {
		auto it = current_process.find(pid);
		if (it == current_process.end()) {
			event_queue_.push(make_process_event(EventType::PROCESS_STOPPED, pid, prev_info, now_timestamp));
		}
		else if (!is_same_instance(prev_info, it->second)) {
			event_queue_.push(make_process_event(EventType::PROCESS_STOPPED, pid, prev_info, now_timestamp));
			event_queue_.push(make_process_event(EventType::PROCESS_STARTED, pid, it->second, now_timestamp));
		}
	}

	for (const auto& [pid, curr_info] : current_process) {
		if (!previous_process.contains(pid)) {
			event_queue_.push(make_process_event(EventType::PROCESS_STARTED, pid, curr_info, now_timestamp));
		}
	}
}

std::optional<ProcessMonitor::ProcessMap> ProcessMonitor::query_running_processes() {
	ScopeHandle snapshot(CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0));
	if (!snapshot){
		return std::nullopt;
	}

	PROCESSENTRY32W entry{};
	entry.dwSize = sizeof(PROCESSENTRY32W);

	if (!Process32FirstW(snapshot.get(), &entry)) {
		return std::nullopt;
	}
	
	ProcessMap processes;
	do {
		std::string app_name = utils::wstring_to_utf8(entry.szExeFile);
		if (app_name.empty()) {
			continue;
		}
		ProcessInfo info;
		info.application = std::move(app_name);
		info.creation_time = query_process_creation_time(entry.th32ProcessID);
		processes.emplace(static_cast<std::uint32_t>(entry.th32ProcessID), std::move(info));
	} while (Process32NextW(snapshot.get(), &entry));

	if (GetLastError() != ERROR_NO_MORE_FILES) {
		return std::nullopt;
	}

	return processes;
}
