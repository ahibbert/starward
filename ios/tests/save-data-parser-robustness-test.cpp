#include "../../source/DataFile.h"
#include "../../source/Files.h"
#include "../../source/Logger.h"

#include <cassert>
#include <cstddef>
#include <iterator>
#include <sstream>
#include <string>

void Logger::SetLogCallback(std::function<void(const std::string &, Level)>) {}
void Logger::Log(const std::string &, Level) {}
Logger::Session::Session(bool) {}
Logger::Session::~Session() = default;
std::string Files::Read(const std::filesystem::path &) { return {}; }
std::string Files::Read(std::shared_ptr<std::iostream>) { return {}; }
void Files::Write(const std::filesystem::path &, const std::string &) {}
void Files::Write(std::shared_ptr<std::iostream>, const std::string &) {}

// Save files are DataFiles. This parser-level fixture test exercises the real
// save text parser against interrupted writes and forward-compatible fields.
// The separate save-load-robustness-test exercises PlayerInfo::Load against
// disposable fixture mutations and a disposable config store.
int main()
{
	const std::string valid =
		"pilot Test Captain\n"
		"date 3013 1 1\n"
		"system Rutilicus\n"
		"planet New Boston\n"
		"credits 12500\n"
		"future field ignored-value\n";

	for(std::size_t length = 0; length <= valid.size(); ++length)
	{
		std::istringstream stream(valid.substr(0, length));
		const DataFile file(stream);
		// A killed write can end at any byte, including in a token or line.
		// DataFile must produce a bounded tree without crashing.
		for(const DataNode &node : file)
			assert(node.Size() > 0);
	}

	const std::string malformed =
		"pilot Test Captain\n"
		"credits not-a-number\n"
		"unknown field payload\n"
		"system Rutilicus\n";
	std::istringstream stream(malformed);
	const DataFile file(stream);
	assert(file.begin() != file.end());
	assert(file.begin()->Token(0) == "pilot");
	assert(std::next(file.begin())->Value(1) == 0.);
	assert(std::next(file.begin(), 2)->Token(0) == "unknown");
}
