#include "../../source/DataFile.h"
#include "../../source/Files.h"
#include "../../source/GameData.h"
#include "../../source/PilotProfile.h"
#include "../../source/PlayerInfo.h"
#include "../../source/Planet.h"
#include "../../source/System.h"
#include "../../source/TaskQueue.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

namespace {
	std::string Read(const std::filesystem::path &path)
	{
		std::ifstream input(path, std::ios::binary);
		return {std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
	}

	bool Attempt(const std::string &name, const std::string &bytes)
	{
		const std::filesystem::path save = Files::Saves() / (name + ".txt");
		{
			std::ofstream output(save, std::ios::binary);
			output.write(bytes.data(), bytes.size());
		}
		auto pilot = PilotProfile::NewProfile();
		pilot->SetIdentifier(name);
		PlayerInfo loaded;
		try
		{
			loaded.Load(save, pilot);
			std::cout << "SAVE_CASE " << name << " loaded=" << loaded.IsLoaded()
				<< " system=" << (loaded.GetSystem() ? loaded.GetSystem()->TrueName() : "none")
				<< " planet=" << (loaded.GetPlanet() ? loaded.GetPlanet()->TrueName() : "none") << '\n';
			return loaded.IsLoaded() && loaded.GetSystem() && loaded.GetPlanet();
		}
		catch(const std::exception &error)
		{
			std::cout << "SAVE_CASE " << name << " rejected=" << error.what() << '\n';
			return false;
		}
	}
}

int main(int argc, char **argv)
{
	if(argc != 3)
		return 2;
	const char *args[] = {argv[0], "--resources", argv[1], "--config", argv[2], nullptr};
	try
	{
		TaskQueue::SetWorkerThreadCount(8);
		std::filesystem::create_directories(argv[2]);
		Files::Init(args);
		PlayerInfo empty;
		TaskQueue queue;
		GameData::BeginLoad(queue, empty, true, false, false).get();
		GameData::CheckReferences();
		GameData::FinishLoading();

		const std::string fixture = Read(Files::Resources() / "ios/fixtures/endless-sky/saves/M2 Intro Pilot.txt");
		if(fixture.empty())
			return 3;
		bool passed = Attempt("M3 Robust Extra Field", fixture + "future field ignored-value\n");

		std::string corrupt = fixture;
		const auto credits = corrupt.find("credits ");
		if(credits != std::string::npos)
		{
			const auto end = corrupt.find('\n', credits);
			corrupt.replace(credits, end - credits, "credits not-a-number");
		}
		passed &= Attempt("M3 Robust Corrupt Value", corrupt);

		std::string missing = fixture;
		const auto system = missing.find("system ");
		if(system != std::string::npos)
		{
			const auto end = missing.find('\n', system);
			missing.erase(system, end - system + 1);
		}
		passed &= Attempt("M3 Robust Missing System", missing);

		passed &= Attempt("M3 Robust Truncated Half", fixture.substr(0, fixture.size() / 2));
		for(std::size_t length : {std::size_t{0}, std::size_t{1}, std::size_t{64}, fixture.size() - 1})
			passed &= Attempt("M3 Robust Interrupted " + std::to_string(length), fixture.substr(0, length));

		// Current save syntax has no versioned header. Loading the unmodified
		// repository fixture is the compatibility probe for the older format.
		passed &= Attempt("M3 Robust Older Fixture", fixture);
		if(Read(Files::Resources() / "ios/fixtures/endless-sky/saves/M2 Intro Pilot.txt") != fixture)
			return 4;
		std::cout << "SOURCE_FIXTURE_UNCHANGED\n";
		return passed ? 0 : 5;
	}
	catch(const std::exception &error)
	{
		std::cerr << "SAVE_ROBUSTNESS_SETUP_FAILED " << error.what() << '\n';
		return 1;
	}
}
