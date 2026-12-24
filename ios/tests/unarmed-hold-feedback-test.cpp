// Run with assertions enabled. No SDL, device or player data required.
#include "../../source/ios/UnarmedHoldFeedback.h"

#include <cassert>
#include <iostream>
#include <string_view>

using Mobile::UnarmedHoldFeedback;

int main()
{
	using Action = UnarmedHoldFeedback::Action;

	// Fit categories match command dispatch: primary, secondary, and special
	// anti-missile / tractor systems; absent hardpoints never qualify.
	assert(Mobile::CanCommandFire(true, false, false, false));
	assert(!Mobile::CanCommandFire(true, false, false, true));
	assert(!Mobile::CanCommandFire(true, false, true, false));
	assert(!Mobile::CanCommandFire(true, true, true, true));
	assert(Mobile::CanCommandFire(true, true, false, true));
	assert(!Mobile::CanCommandFire(false, true, false, true));

	UnarmedHoldFeedback feedback;
	feedback.Begin(Action::PRIMARY, 10, false, true); // Star Barge: anti-missile turret, no gun
	assert(std::string_view(feedback.PrimaryMessage()) == "No gun fitted. Your turret shoots down missiles on its own - buy a gun at an Outfitter to fire manually.");
	assert(std::string_view(feedback.SecondaryMessage()) == "No secondary weapon fitted. Missile launchers and other secondaries are fitted at an Outfitter.");
	feedback.End(Action::PRIMARY);
	assert(!feedback.Update(Action::PRIMARY, 510, false));
	feedback.Begin(Action::PRIMARY, 100, false, false); // Shuttle: no weapons fitted
	assert(std::string_view(feedback.PrimaryMessage()) == "No gun fitted. Buy a gun at an Outfitter to fire manually.");
	assert(!feedback.Update(Action::PRIMARY, 599, true));
	assert(feedback.Update(Action::PRIMARY, 600, true));
	assert(!feedback.Update(Action::PRIMARY, 1200, true)); // once per flight
	feedback.End(Action::PRIMARY);
	feedback.Begin(Action::PRIMARY, 1300, false);
	assert(!feedback.Update(Action::PRIMARY, 1800, true)); // repress does not repeat

	feedback.Begin(Action::SECONDARY, 2000, false);
	feedback.Cancel();
	assert(!feedback.Update(Action::SECONDARY, 2600, true)); // cancellation breaks hold
	feedback.Begin(Action::SECONDARY, 3000, false);
	assert(!feedback.Update(Action::SECONDARY, 3499, true));
	assert(feedback.Update(Action::SECONDARY, 3500, true));

	feedback.Undocked();
	feedback.Begin(Action::PRIMARY, 4000, false);
	assert(feedback.Update(Action::PRIMARY, 4500, true)); // reset at undock

	feedback.Undocked();
	feedback.Begin(Action::PRIMARY, 0xFFFFFF00u, false);
	assert(!feedback.Update(Action::PRIMARY, 0x000000F3u, true));
	assert(feedback.Update(Action::PRIMARY, 0x000000F4u, true)); // tick wrap

	feedback.Undocked();
	feedback.Begin(Action::PRIMARY, 5000, true, false); // Sparrow: armed primary, no explainer
	assert(!feedback.Update(Action::PRIMARY, 6000, true)); // fitted primary is silent
	feedback.Begin(Action::SECONDARY, 7000, true, false); // Sparrow: armed secondary, no explainer
	assert(!feedback.Update(Action::SECONDARY, 8000, true)); // fitted secondary is silent

	std::cout << "Unarmed hold feedback timing, reset, cancellation and fit categories passed.\n";
}
