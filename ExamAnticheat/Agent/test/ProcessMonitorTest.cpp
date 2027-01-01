#include <cassert>
#include <cstdint>
#include <iostream>
#include <optional>
#include <string>
#include <Event.hpp>
#include <EventQueue.hpp>
#include <monitor/ProcessMonitor.hpp>

using ProcessMap = ProcessMonitor::ProcessMap;

void testNoChange() {
	EventQueue<Event> queue(10);
	std::optional<ProcessMap> fake_processes = ProcessMap{
		{ 1234,{ "app1.exe", 1000 } },
		{ 5678,{ "app2.exe", 2000 } }
	};
	ProcessMonitor monitor(queue, [&fake_processes]() {return fake_processes; });
	monitor.collect();
	assert(queue.size() == 0);
	monitor.collect();
	assert(queue.size() == 0);
}

void startAndStopIstances() {
	EventQueue<Event> queue(10);
	std::optional<ProcessMap> fake_processes = ProcessMap{
		{ 100,{ "explorer.exe", 0ULL } },
		{ 200,{ "chrome.exe", 0ULL } },
		{ 300,{ "notepad.exe", 0ULL } }
	};
	ProcessMonitor monitor(queue, [&fake_processes]() {return fake_processes; });
	monitor.collect();
	assert(queue.size() == 0);
	
	fake_processes->erase(300);
	fake_processes->emplace(600, ProcessInfo{ "chrome.exe", 0ULL });
	monitor.collect();
	assert(queue.size() == 2);

	auto stopped_event = queue.pop();
	assert(stopped_event.has_value());
	assert(stopped_event->type == EventType::PROCESS_STOPPED);
	assert(stopped_event->data["application"] == "notepad.exe");
	assert(stopped_event->data["pid"] == 300);
	assert(stopped_event->data["creation_time"] == "1601-01-01T00:00:00Z");
	assert(!stopped_event->timestamp.empty());

	auto started_event = queue.pop();
	assert(started_event.has_value());
	assert(started_event->type == EventType::PROCESS_STARTED);
	assert(started_event->data["application"] == "chrome.exe");
	assert(started_event->data["pid"] == 600);
	assert(started_event->data["creation_time"] == "1601-01-01T00:00:00Z");
	assert(!started_event->timestamp.empty());

	fake_processes->emplace(700, ProcessInfo{ "notepad.exe", std::nullopt });
	monitor.collect();
	assert(queue.size() == 1);
	auto event_no_time = queue.pop();
	assert(event_no_time.has_value());
	assert(event_no_time->type == EventType::PROCESS_STARTED);
	assert(event_no_time->data["application"] == "notepad.exe");
	assert(event_no_time->data["pid"] == 700);
	assert(event_no_time->data["creation_time"].is_null());
}

void testPidReuseAndMissingCreationTime() {
    EventQueue<Event> queue(10);
    std::optional<ProcessMap> fake_processes = ProcessMap{
        { 300,{ "notepad.exe", 0ULL } }
    };

    ProcessMonitor monitor(queue, [&fake_processes]() { return fake_processes; });
    monitor.collect(); 

   
    (*fake_processes)[300] = ProcessInfo{ "notepad.exe", 600'000'000ULL };
    monitor.collect();

    assert(queue.size() == 2);
    auto old_stopped = queue.pop();
    auto new_started = queue.pop();
    assert(old_stopped.has_value() && new_started.has_value());

    assert(old_stopped->type == EventType::PROCESS_STOPPED);
    assert(old_stopped->data["pid"] == 300);
    assert(old_stopped->data["application"] == "notepad.exe");
    assert(old_stopped->data["creation_time"] == "1601-01-01T00:00:00Z");

    assert(new_started->type == EventType::PROCESS_STARTED);
    assert(new_started->data["pid"] == 300);
    assert(new_started->data["application"] == "notepad.exe");
    assert(new_started->data["creation_time"] == "1601-01-01T00:01:00Z");

    
    (*fake_processes)[300] = ProcessInfo{ "notepad.exe", std::nullopt };
    monitor.collect();
    assert(queue.size() == 0);

   
    (*fake_processes)[300] = ProcessInfo{ "calc.exe", std::nullopt };
    monitor.collect();

    assert(queue.size() == 2);
    auto stopped_notepad = queue.pop();
    auto started_calc = queue.pop();
    assert(stopped_notepad.has_value() && started_calc.has_value());

    assert(stopped_notepad->type == EventType::PROCESS_STOPPED);
    assert(stopped_notepad->data["application"] == "notepad.exe");

    assert(started_calc->type == EventType::PROCESS_STARTED);
    assert(started_calc->data["application"] == "calc.exe");

    std::cout << "[OK] Riutilizzo PID e gestione creation_time mancante\n";
}

void testProviderFailureIgnored() {
    EventQueue<Event> queue(10);
    ProcessMap stable_state = {
        { 100,{ "Code.exe", 0ULL } }
    };
    std::optional<ProcessMap> fake_processes = stable_state;

    ProcessMonitor monitor(queue, [&fake_processes]() { return fake_processes; });
    monitor.collect();

   
    fake_processes = std::nullopt;
    monitor.collect();
    assert(queue.size() == 0);

    
    fake_processes = stable_state;
    monitor.collect();
    assert(queue.size() == 0);

    std::cout << "[OK] Fallimento provider (nullopt) ignorato\n";
}

void testResetAndSnapshot() {
    EventQueue<Event> queue(10);
    std::optional<ProcessMap> fake_processes = ProcessMap{
        { 100,{ "Code.exe", 0ULL } }
    };

    ProcessMonitor monitor(queue, [&fake_processes]() { return fake_processes; });

   
    monitor.collect();
    fake_processes->emplace(200, ProcessInfo{ "chrome.exe", 0ULL });
    monitor.collect();
    assert(queue.size() == 1);

   
    queue.pop();
    assert(queue.size() == 0);
    monitor.reset();

   
    fake_processes = ProcessMap{
        { 100,{ "Code.exe", 0ULL } },
        { 300,{ "notepad.exe", 0ULL } }
    };
    auto snap = monitor.snapshot();
    assert(snap.has_value());
    assert(snap->size() == 2);
    assert(queue.size() == 0);

   
    monitor.collect();
    assert(queue.size() == 0);

   
    fake_processes->erase(300);
    monitor.collect();
    assert(queue.size() == 1);

    auto ev = queue.pop();
    assert(ev.has_value());
    assert(ev->type == EventType::PROCESS_STOPPED);
    assert(ev->data["pid"] == 300);
    assert(ev->data["application"] == "notepad.exe");

    std::cout << "[OK] Reset e snapshot tra sessioni\n";
}

void testRealWindowsQuery() {
    auto processes = ProcessMonitor::query_running_processes();
    assert(processes.has_value());
    assert(!processes->empty());

    std::size_t with_time = 0;
    std::size_t without_time = 0;
    for (const auto& [pid, info] : *processes) {
        if (info.creation_time.has_value()) {
            ++with_time;
        }
        else {
            ++without_time;
        }
    }

    std::cout << "[INFO] Processi reali rilevati su Windows: " << processes->size()
        << " (con creation_time: " << with_time
        << ", senza: " << without_time << ")\n";

    std::size_t printed = 0;
    for (const auto& [pid, info] : *processes) {
        std::cout << "  - PID " << pid << " | " << info.application
            << " | creation_time: "
            << (info.creation_time ? "disponibile" : "null") << "\n";
        if (++printed >= 5) {
            break;
        }
    }
}

int main() {
    testNoChange();
    startAndStopIstances();
    testPidReuseAndMissingCreationTime();
    testProviderFailureIgnored();
    testResetAndSnapshot();
    testRealWindowsQuery();

    std::cout << "[OK] Tutti i test di ProcessMonitor sono passati!\n";
    return 0;
}