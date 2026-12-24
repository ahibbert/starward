/* Starward iOS onboarding copy. Released under the GNU GPL v3 or later. */
#pragma once

#include <array>
#include <cstdint>
#include <string>

namespace Mobile {
	inline constexpr const char *FirstHourSeenCondition = "starward: first-hour briefing offered";
	inline constexpr std::array<const char *, 4> FirstHourPoints = {{
		"Take the passenger. The Intro chain is the game's own tutorial: your first passenger approaches on the landing pad after you buy a ship and pays you to fly them. Accept the offer there, then tap Depart; they will talk you through the trip.",
		"Fly the loop. Use Map to set a route, then Jump to the next system and Land when you reach the planet.",
		"Earn. After the intro trips, use the Job Board for paid deliveries or Trading to buy low and sell high. The Trading help topic explains the details the first time you visit.",
		"Improve the ship. Spend your first spare credits at the Outfitter. A freighter's starting turret only shoots down missiles; if you want to fight, buy a gun at the Outfitter and it will be fitted to your ship."
	}};

	inline bool ShouldOfferFirstHourBriefing(std::int64_t introOffered, std::int64_t alreadyOffered)
	{
		return introOffered > 0 && alreadyOffered == 0;
	}

	template<typename Conditions, typename Save>
	void RecordFirstHourBriefingOffered(Conditions &conditions, Save save)
	{
		conditions.Set(FirstHourSeenCondition, 1);
		save();
	}

	inline std::string FirstHourBriefingText()
	{
		std::string text = "Your first hour:\n\n";
		for(const char *point : FirstHourPoints)
			text += std::string(point) + "\n\n";
		return text;
	}
}
