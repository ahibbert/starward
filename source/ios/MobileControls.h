/* Starward iOS input. Released under the GNU GPL v3 or later. */
#pragma once

#include <cstdint>
#include <map>
#include <utility>

namespace Mobile {
	// Message categories are loaded from data/_ui/messages.txt. Keep mobile
	// feedback on an existing category; a missing name yields an empty category
	// whose colour is dereferenced during the next Engine::Draw.
	inline constexpr const char *FeedbackMessageCategory = "normal";

	enum Role {
		None, Thrust, Reverse, Boost, Primary, Secondary, Steering,
		Menu, Map, Jump, Land, Pause, Scheme, Assist, NextWeapon, DeployRecall, Stop, Fast, Nearest, Hail
	};

	inline const char *IconName(Role role)
	{
		switch(role)
		{
			case Primary: return "ui/mobile/fire";
			case Secondary: return "ui/mobile/secondary";
			case Stop: return "ui/mobile/stop";
			case Boost: return "ui/mobile/boost";
			case Reverse: return "ui/mobile/reverse";
			case Thrust: return "ui/mobile/thrust";
			case Hail: case Nearest: return "ui/mobile/nearest";
			case Menu: return "ui/mobile/home";
			case Map: return "ui/mobile/map";
			case Jump: return "ui/mobile/jump";
			case Land: return "ui/mobile/land";
			case Pause: return "ui/mobile/pause";
			case Fast: return "ui/mobile/speed";
			case Scheme: return "ui/mobile/stick";
			case Assist: return "ui/mobile/assist";
			case NextWeapon: return "ui/mobile/cycle";
			case DeployRecall: return "ui/mobile/fighters";
			default: return "";
		}
	}

	inline bool HasStateCaption(Role role)
	{
		return role == Scheme || role == Assist || role == Fast || role == Pause;
	}

	inline bool ActionVisible(Role role, bool dead, bool paused)
	{
		if(dead)
			return role == Menu;
		return !paused || role == Menu || role == Pause || role == Map;
	}

	inline Role FlightRole(Role role, bool needsHelp)
	{
		return role == Boost && needsHelp ? Hail : role;
	}

	struct Contact {
		int role;
		double x, y;
		bool live = true;
		bool pending = true;
	};

	// Track a held action per finger. Preserve one edge from a press and
	// release in the same input pump, even on the first active flight frame.
	class Controls {
	public:
		bool Down(std::int64_t id, int role, double x, double y)
		{
			if(!role || contacts.count(id) || (role == Steering && Held(Steering)))
				return false;
			contacts.emplace(id, Contact{role, x, y});
			return true;
		}

		void Move(std::int64_t id, double x, double y, bool inside)
		{
			auto it = contacts.find(id);
			if(it == contacts.end())
				return;
			Contact &contact = it->second;
			contact.x = x;
			contact.y = y;
			if(contact.role != Steering && !inside)
			{
				contact.role = None;
				contact.pending = false;
			}
		}

		void Up(std::int64_t id)
		{
			auto it = contacts.find(id);
			if(it != contacts.end())
				it->second.live = false;
		}

		void Cancel() { contacts.clear(); }

		int Role(std::int64_t id) const
		{
			auto it = contacts.find(id);
			return it == contacts.end() ? None : it->second.role;
		}

		bool Held(int role) const
		{
			for(const auto &entry : contacts)
				if(entry.second.role == role && entry.second.live)
					return true;
			return false;
		}

		template<class F>
		void Step(F apply)
		{
			for(auto it = contacts.begin(); it != contacts.end(); )
			{
				Contact &contact = it->second;
				const bool continuous = contact.role >= Thrust && contact.role <= Steering;
				if(contact.role && ((continuous && contact.live) || contact.pending))
					apply(contact);
				contact.pending = false;
				if(!contact.live)
					it = contacts.erase(it);
				else
					++it;
			}
		}

	private:
		std::map<std::int64_t, Contact> contacts;
	};

	inline std::pair<int, int> WindowPoint(double x, double y, int w, int h, int dw, int dh)
	{
		if(w <= 0 || h <= 0 || dw <= 0 || dh <= 0)
			return {-1, -1};
		if((w > h) != (dw > dh))
			std::swap(w, h);
		return {static_cast<int>(x * w), static_cast<int>(y * h)};
	}

	inline bool PointSteer(std::uint32_t elapsedMs, double distancePoints)
	{
		return elapsedMs >= 160 || distancePoints >= 8.;
	}

	inline bool AssistCanFire(bool enemy, bool sameSystem, bool targetable, bool disabled, bool owned)
	{
		return enemy && sameSystem && targetable && !disabled && !owned;
	}
}
