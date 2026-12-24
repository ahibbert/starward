/* Starward iOS input. Released under the GNU GPL v3 or later. */
#pragma once

#include <cstdint>

namespace Mobile {

	// Mirror the engine's command split: primary fire uses non-icon weapons,
	// secondary fire uses icon-bearing weapons. Special systems are autonomous.
	inline bool CanCommandFire(bool hasWeapon, bool secondaryWeapon, bool special, bool requestSecondary)
	{
		return hasWeapon && !special && secondaryWeapon == requestSecondary;
	}

	// Tracks long, uninterrupted Fire and Secondary holds. Fit is captured at
	// press time so a later equipment change cannot rewrite the explanation.
	class UnarmedHoldFeedback {
	public:
		enum class Action { PRIMARY, SECONDARY };

		void Begin(Action action, std::uint32_t ticks, bool hasCommandWeapon, bool antiMissile = false)
		{
			State &state = Get(action);
			state.active = true;
			state.started = ticks;
			state.hasCommandWeapon = hasCommandWeapon;
			state.antiMissile = antiMissile;
		}

		const char *PrimaryMessage() const
		{
			return primary.antiMissile
				? "No gun fitted. Your turret shoots down missiles on its own - buy a gun at an Outfitter to fire manually."
				: "No gun fitted. Buy a gun at an Outfitter to fire manually.";
		}

		const char *SecondaryMessage() const
		{
			return "No secondary weapon fitted. Missile launchers and other secondaries are fitted at an Outfitter.";
		}

		void End(Action action) { Get(action).active = false; }
		void Cancel() { primary.active = secondary.active = false; }

		// Returns true once when an unarmed hold reaches 500 ms. Unsigned tick
		// subtraction preserves SDL_GetTicks() wraparound behavior.
		bool Update(Action action, std::uint32_t ticks, bool held)
		{
			State &state = Get(action);
			if(!held)
			{
				state.active = false;
				return false;
			}
			if(!state.active || state.hasCommandWeapon || state.shown || ticks - state.started < 500)
				return false;
			state.shown = true;
			return true;
		}

		void Undocked()
		{
			primary = {};
			secondary = {};
		}

	private:
		struct State {
			std::uint32_t started = 0;
			bool active = false;
			bool hasCommandWeapon = false;
			bool shown = false;
			bool antiMissile = false;
		};

		State &Get(Action action) { return action == Action::PRIMARY ? primary : secondary; }

		State primary;
		State secondary;
	};
}
