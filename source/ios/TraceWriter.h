#pragma once

#include <filesystem>
#include <fstream>
#include <mutex>
#include <string>

namespace Mobile {
inline bool AppendTraceLine(const std::filesystem::path &path, const std::string &line)
{
	static std::mutex mutex;
	std::lock_guard<std::mutex> lock(mutex);
	try
	{
		std::filesystem::create_directories(path.parent_path());
		if(std::filesystem::exists(path) && std::filesystem::file_size(path) > 1024 * 1024)
		{
			std::error_code ec;
			const auto old = path.parent_path() / "starward-trace.old.log";
			std::filesystem::remove(old, ec);
			ec.clear();
			std::filesystem::rename(path, old, ec);
			if(ec) return false;
			std::ofstream rotated(path, std::ios::app);
			rotated << "TRACE rotated previous log over 1MB\n";
			rotated.flush();
		}
		std::ofstream out(path, std::ios::app);
		out << line << '\n';
		out.flush();
		return static_cast<bool>(out);
	}
	catch(...) { return false; }
}
}
