/* iOS startup diagnostics for the TestFlight black-screen investigation. */
#pragma once

#if defined(__APPLE__) && defined(ES_GLES)
#include "../Files.h"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <mutex>
#include <sstream>
#include <string>
#include <filesystem>
#include <cstdio>

namespace Mobile {
inline void StartupLog(const std::string &stage)
{
	static std::mutex mutex;
	std::lock_guard<std::mutex> lock(mutex);
	try
	{
		const auto container = Files::Config().parent_path().parent_path().parent_path();
		const auto documents = container / "Documents";
		std::filesystem::create_directories(documents);
		const auto now = std::chrono::system_clock::now();
		const auto millis = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count();
		std::ofstream out(documents / "starward-startup.log", std::ios::app);
		out << millis << " STARWARD_STARTUP " << stage << '\n';
		out.flush();
	}
	catch(...)
	{
	}
}

inline void Trace(const std::string &event)
{
	static std::mutex mutex;
	std::lock_guard<std::mutex> lock(mutex);
	try
	{
		const auto documents = Files::Config().parent_path().parent_path().parent_path() / "Documents";
		std::filesystem::create_directories(documents);
		const auto path = documents / "starward-trace.log";
		if(std::filesystem::exists(path) && std::filesystem::file_size(path) > 1024 * 1024)
		{
			std::error_code ec;
			std::filesystem::remove(documents / "starward-trace.old.log", ec);
			ec.clear();
			std::filesystem::rename(path, documents / "starward-trace.old.log", ec);
			std::ofstream rotated(path, std::ios::app);
			rotated << "TRACE rotated previous log over 1MB\n";
			rotated.flush();
		}
		const auto millis = std::chrono::duration_cast<std::chrono::milliseconds>(
			std::chrono::system_clock::now().time_since_epoch()).count();
		std::ofstream out(path, std::ios::app);
		out << millis << " STARWARD_TRACE " << event << '\n';
		out.flush();
	}
	catch(...) {}
}
}
#endif
