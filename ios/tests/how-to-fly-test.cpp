#include "../../source/ios/FlightLayout.h"
#include "../../source/ios/HowToFlyContent.h"

#include <array>
#include <cassert>
#include <string_view>

int main()
{
	using namespace std::literals;
	constexpr std::array<std::string_view, 18> labels = {
		"Steering stick", "Thrust", "Reverse", "Boost", "Stop", "Fire", "Secondary", "Cycle", "Nearest",
		"Assist", "Fighters", "Stick", "Map", "Jump", "Land", "Pause", "Speed", "Menu"
	};
	constexpr std::array<std::string_view, 18> glosses = {
		"Drag to turn your ship. In Point steering (section 4), touch and drag anywhere instead."sv,
		"Hold to fly forward."sv,
		"Hold to thrust backwards - slow, but useful for docking your aim."sv,
		"Hold for afterburner: faster, hotter, burns extra fuel. (When your ship is disabled or stranded, this button becomes Hail - use it to ask a nearby friendly ship for help.)"sv,
		"Brake to a halt. Also cancels a jump in progress."sv,
		"Hold to fire your guns. Your ship turns toward your target while you hold it. Only works if a gun is fitted - see your ship's outfits."sv,
		"Hold to fire secondary weapons (like missile launchers), if fitted."sv,
		"Cycle which weapon group Secondary fires."sv,
		"Target the nearest ship. Tap a ship on screen to target that one instead."sv,
		"Toggle: your ship automatically engages the hostile ship you've targeted."sv,
		"Launch carried fighters; tap again to call them back to dock."sv,
		"Switch steering between Stick and Point (section 4)."sv,
		"The star chart: pick a destination system to set your route. Prices you've seen are shown here too."sv,
		"Jump to the next system on your route. Needs fuel - the button will tell you if something's missing."sv,
		"Land on the planet or station you're near."sv,
		"Pause the game. The map and menu still work while paused."sv,
		"Toggle fast-forward, for long quiet flights."sv,
		"Main menu: save, load, preferences, and this screen."sv
	};
	assert(Mobile::FlightGlosses.size() == labels.size());
	for(size_t i = 0; i < labels.size(); ++i)
	{
		assert(labels[i] == Mobile::FlightGlosses[i].label);
		assert(glosses[i] == Mobile::FlightGlosses[i].text);
	}
	assert(std::string_view(Mobile::HowToFlyFooter) ==
		"New to the game itself? Your first passenger will explain the rest - and the Spaceport is where work finds you.");

	constexpr std::array<std::string_view, 17> diagramLabels = {
		"Menu", "Map", "Jump", "Land", "Pause", "Speed", "Stick", "Assist", "Nearest",
		"Cycle", "Fighters", "Fire", "Secondary", "Stop", "Boost", "Reverse", "Thrust"
	};
	const Mobile::FlightLayout layout(900., 400.);
	assert(layout.buttons.size() == diagramLabels.size());
	for(size_t i = 0; i < diagramLabels.size(); ++i)
		assert(diagramLabels[i] == layout.buttons[i].label);
	assert(layout.stick.w > 0. && layout.stick.h > 0.);
}
