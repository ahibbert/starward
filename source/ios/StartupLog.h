/* iOS startup diagnostics for the TestFlight black-screen investigation. */
#pragma once

#if defined(__APPLE__) && defined(ES_GLES)
#include "../Files.h"
#include "TraceWriter.h"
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
	try {
		const auto documents = Files::Config().parent_path().parent_path().parent_path() / "Documents";
		const auto now = std::chrono::duration_cast<std::chrono::milliseconds>(
			std::chrono::system_clock::now().time_since_epoch()).count();
		AppendTraceLine(documents / "starward-trace.log", std::to_string(now) + " STARWARD_TRACE " + event);
	} catch(...) {}
}
}
#endif
