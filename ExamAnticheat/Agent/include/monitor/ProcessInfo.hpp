#pragma once
#include<cstdint>
#include<optional>
#include<string>

struct ProcessInfo {
	std::string application;
	std::optional<std::uint64_t> creation_time;
};