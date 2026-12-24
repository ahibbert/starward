/* Starward iOS onboarding copy. Released under the GNU GPL v3 or later. */
#pragma once

#include <array>

namespace Mobile {
	struct FlightGloss {
		const char *label;
		const char *text;
	};

	inline constexpr std::array<FlightGloss, 18> FlightGlosses = {{
		{"Steering stick", "Drag to turn your ship. In Point steering (section 4), touch and drag anywhere instead."},
		{"Thrust", "Hold to fly forward."},
		{"Reverse", "Hold to thrust backwards - slow, but useful for docking your aim."},
		{"Boost", "Hold for afterburner: faster, hotter, burns extra fuel. (When your ship is disabled or stranded, this button becomes Hail - use it to ask a nearby friendly ship for help.)"},
		{"Stop", "Brake to a halt. Also cancels a jump in progress."},
		{"Fire", "Hold to fire your guns. Your ship turns toward your target while you hold it. Only works if a gun is fitted - see your ship's outfits."},
		{"Secondary", "Hold to fire secondary weapons (like missile launchers), if fitted."},
		{"Cycle", "Cycle which weapon group Secondary fires."},
		{"Nearest", "Target the nearest ship. Tap a ship on screen to target that one instead."},
		{"Assist", "Toggle: your ship automatically engages the hostile ship you've targeted."},
		{"Fighters", "Launch carried fighters; tap again to call them back to dock."},
		{"Stick", "Switch steering between Stick and Point (section 4)."},
		{"Map", "The star chart: pick a destination system to set your route. Prices you've seen are shown here too."},
		{"Jump", "Jump to the next system on your route. Needs fuel - the button will tell you if something's missing."},
		{"Land", "Land on the planet or station you're near."},
		{"Pause", "Pause the game. The map and menu still work while paused."},
		{"Speed", "Toggle fast-forward, for long quiet flights."},
		{"Menu", "Main menu: save, load, preferences, and this screen."}
	}};

	inline constexpr const char *HowToFlyFooter =
		"New to the game itself? Your first passenger will explain the rest - and the Spaceport is where work finds you.";
}
