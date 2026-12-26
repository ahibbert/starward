#include "../../source/ios/TraceWriter.h"
#include <cassert>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

int main()
{
	auto dir = std::filesystem::temp_directory_path() /
		("starward-trace-test-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
	auto path = dir / "starward-trace.log";
	assert(Mobile::AppendTraceLine(path, "100 STARWARD_TRACE session-start first"));
	assert(Mobile::AppendTraceLine(path, "200 STARWARD_TRACE session-start second"));
	std::ifstream in(path);
	std::string first, second, extra;
	std::getline(in, first); std::getline(in, second);
	assert(!std::getline(in, extra));
	assert(first == "100 STARWARD_TRACE session-start first");
	assert(second == "200 STARWARD_TRACE session-start second");
	std::string full(1024 * 1024 + 16, 'x');
	{ std::ofstream out(path, std::ios::trunc); out << full; }
	assert(Mobile::AppendTraceLine(path, "300 STARWARD_TRACE session-start after-rotation"));
	std::ifstream old(dir / "starward-trace.old.log");
	std::string archived((std::istreambuf_iterator<char>(old)), {});
	assert(archived == full);
	std::ifstream fresh(path);
	std::getline(fresh, first); std::getline(fresh, second);
	assert(first == "TRACE rotated previous log over 1MB");
	assert(second == "300 STARWARD_TRACE session-start after-rotation");
	assert(!std::getline(fresh, extra));
}
