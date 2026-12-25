/* Starward iOS onboarding coach-mark state. Released under the GNU GPL v3 or later. */
#pragma once

#include <array>
#include <cstdint>

namespace Mobile {
	inline bool TipsEnabled(bool disabled) { return !disabled; }
	enum class CoachMark : std::uint8_t { DEPART, STEERING, NAVIGATION, ARRIVAL, SERVICES, POINT_STEERING, COUNT };

	inline constexpr std::array<const char *, 6> CoachMarkConditions = {{
		"starward: coach depart", "starward: coach steering", "starward: coach navigation",
		"starward: coach arrival", "starward: coach services", "starward: coach point steering"
	}};
	inline constexpr std::array<const char *, 6> CoachMarkCopy = {{
		"This is your ship. When you're ready to fly, tap Depart. Your passenger is waiting - check the Spaceport if you haven't met them yet.",
		"Drag the stick to steer. Hold Thrust to move, Stop to brake. Take your time - nothing out here is in a hurry.",
		"Map shows the star chart and your route. Jump flies to the next system on that route. Land sets you down when you're near a planet.",
		"You're here. Fly close to the planet, then tap Land.",
		"Planets are where things happen: the Outfitter changes your ship, Trading buys and sells cargo, the Job Board and Spaceport offer work.",
		"Point steering: hold or drag anywhere to steer toward your finger. Tap a ship to target it. The stick is hidden in this mode."
	}};

	class CoachMarkQueue {
	public:
		void Trigger(CoachMark mark, bool eligible, bool expires = false)
		{
			const auto index = static_cast<std::size_t>(mark);
			if(!eligible || seen[index] || queued[index] || (expires && active != CoachMark::COUNT))
				return;
			queued[index] = true;
			if(active == CoachMark::COUNT)
				active = mark;
		}
		void Expire(CoachMark mark)
		{
			const auto index = static_cast<std::size_t>(mark);
			queued[index] = false;
			if(active == mark)
			{
				active = CoachMark::COUNT;
				for(std::size_t i = 0; i < queued.size(); ++i)
					if(queued[i]) { active = static_cast<CoachMark>(i); break; }
			}
		}
		void Dismiss()
		{
			if(active == CoachMark::COUNT)
				return;
			seen[static_cast<std::size_t>(active)] = true;
			queued[static_cast<std::size_t>(active)] = false;
			active = CoachMark::COUNT;
			for(std::size_t i = 0; i < queued.size(); ++i)
				if(queued[i]) { active = static_cast<CoachMark>(i); break; }
		}
		void Skip() { seen.fill(true); queued.fill(false); active = CoachMark::COUNT; }
		CoachMark Active() const { return active; }
		bool Seen(CoachMark mark) const { return seen[static_cast<std::size_t>(mark)]; }
		void Load(std::size_t index, bool value) { seen[index] = value; }
		template<typename Conditions> void Load(const Conditions &conditions)
		{ for(std::size_t i = 0; i < seen.size(); ++i) seen[i] = conditions.Get(CoachMarkConditions[i]) != 0; }
		template<typename Conditions, typename Save> void SaveSeen(Conditions &conditions, Save save)
		{ for(std::size_t i = 0; i < seen.size(); ++i) if(seen[i]) conditions.Set(CoachMarkConditions[i], 1); save(); }
		bool HasProgress() const { for(bool value : seen) if(value) return true; return false; }
	private:
		std::array<bool, 6> seen{};
		std::array<bool, 6> queued{};
		CoachMark active = CoachMark::COUNT;
	};
}
