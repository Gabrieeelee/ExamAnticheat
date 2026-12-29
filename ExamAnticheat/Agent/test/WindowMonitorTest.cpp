#include <monitor/WindowMonitor.hpp>
#include <cassert>
#include <iostream>
#include <optional>
#include <string>

void noEvent() {
	EventQueue<Event> queue(10);
	std::optional<std::string> current_app = "Code.exe";
	auto provider = [&current_app]() {return current_app;};
	WindowMonitor monitor(queue, provider);

	monitor.collect();
	assert(queue.size() == 0);

	monitor.collect();
	assert(queue.size() == 0);
}

void windowChanged() {
	EventQueue<Event> queue(10);
	std::optional<std::string> current_app = "Code.exe";
	auto provider = [&current_app]() {return current_app;};
	WindowMonitor monitor(queue, provider);
	monitor.collect();
	assert(queue.size() == 0);
	current_app = "Chrome.exe";
	monitor.collect();
	assert(queue.size() == 1);
	Event event = queue.pop().value();
	assert(event.type == EventType::WINDOW_CHANGED);
	assert(event.data["previous_application"] == "Code.exe");
	assert(event.data["application"] == "Chrome.exe");
}



void windowChangedToEmpty() {
	EventQueue<Event> queue(10);
	std::optional<std::string> current_app = "Code.exe";
	auto provider = [&current_app]() {return current_app;};
	WindowMonitor monitor(queue, provider);
	monitor.collect();
	assert(queue.size() == 0);
	current_app = std::nullopt;
	monitor.collect();
	assert(queue.size() == 0);
}

void windowEmpty() {
	EventQueue<Event> queue(10);
	std::optional<std::string> current_app = std::nullopt;
	auto provider = [&current_app]() {return current_app;};
	WindowMonitor monitor(queue, provider);

	monitor.collect();
	assert(queue.size() == 0);

	current_app = "Code.exe";
	monitor.collect();
	assert(queue.size() == 0);
}

void reset() {
	EventQueue<Event> queue(10);
	std::optional<std::string> current_app = "Code.exe";
	auto provider = [&current_app]() {return current_app;};
	WindowMonitor monitor(queue, provider);
	monitor.collect();
	assert(queue.size() == 0);
	current_app = "Chrome.exe";
	monitor.collect();
	assert(queue.size() == 1);
	monitor.reset();
	current_app = "Code.exe";
	monitor.collect();
	assert(queue.size() == 1);
}

void testRealWindowsQuery() {
	auto current = WindowMonitor::query_foreground_app();
	if (current.has_value()) {
		std::cout << "[INFO] App attiva reale rilevata da Windows: " << *current << "\n";
	}
	else {
		std::cout << "[INFO] Nessuna app attiva rilevata in questo istante\n";
	}
}

int main() {
	noEvent();
	windowChanged();
	windowChangedToEmpty();
	windowEmpty();
	reset();
	testRealWindowsQuery();
	std::cout << "[OK] Tutti i test di WindowMonitor sono passati\n";
	return 0;
}