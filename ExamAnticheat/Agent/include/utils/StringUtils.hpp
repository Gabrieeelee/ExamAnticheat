#pragma once
#include<string>
#include<windows.h>

namespace utils {
	inline std::string wstring_to_utf8(const std::wstring& wstr) {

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