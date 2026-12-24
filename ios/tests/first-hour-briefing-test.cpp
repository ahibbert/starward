#include "../../source/ios/FirstHourBriefing.h"

#include <array>
#include <cassert>
#include <cstdint>
#include <string>
#include <string_view>

#include <fstream>
#include <iterator>

struct FakeConditions {
	std::string name;
	std::int64_t value = 0;
	void Set(const std::string &condition, std::int64_t setValue)
	{
		name = condition;
		value = setValue;
	}
};

int main()
{
	using namespace std::literals;
	using namespace Mobile;
	assert(!ShouldOfferFirstHourBriefing(0, 0)); // not a new Intro pilot
	assert(ShouldOfferFirstHourBriefing(1, 0));
	assert(!ShouldOfferFirstHourBriefing(1, 1)); // persisted once-only dismissal
	assert(!ShouldOfferFirstHourBriefing(0, 1));

	FakeConditions conditions;
	bool saved = false;
	RecordFirstHourBriefingOffered(conditions, [&] { saved = true; });
	assert(conditions.name == FirstHourSeenCondition && conditions.value == 1 && saved);
	assert(!ShouldOfferFirstHourBriefing(1, conditions.value));

	constexpr std::array<std::string_view, 4> expected = {
		"Take the passenger. The Intro chain is the game's own tutorial: your first passenger approaches on the landing pad after you buy a ship and pays you to fly them. Accept the offer there, then tap Depart; they will talk you through the trip."sv,
		"Fly the loop. Use Map to set a route, then Jump to the next system and Land when you reach the planet."sv,
		"Earn. After the intro trips, use the Job Board for paid deliveries or Trading to buy low and sell high. The Trading help topic explains the details the first time you visit."sv,
		"Improve the ship. Spend your first spare credits at the Outfitter. A freighter's starting turret only shoots down missiles; if you want to fight, buy a gun at the Outfitter and it will be fitted to your ship."sv
	};
	assert(FirstHourPoints.size() == expected.size());
	for(size_t i = 0; i < expected.size(); ++i)
		assert(expected[i] == FirstHourPoints[i]);
	assert(FirstHourBriefingText().find("first passenger approaches on the landing pad") != std::string::npos);

	// Keep the permanent How to Fly entry wired to the same guide copy.
	std::ifstream panelFile("source/HowToFlyPanel.cpp");
	assert(panelFile);
	const std::string panelSource((std::istreambuf_iterator<char>(panelFile)), {});
	assert(panelSource.find("First-hour guide") != std::string::npos);
	assert(panelSource.find("DialogPanel::Info(Mobile::FirstHourBriefingText())") != std::string::npos);
}
