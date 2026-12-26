// Run with assertions enabled. No SDL, device or player data required.
#include "../../source/ios/LandingLayout.h"
#include "../../source/ios/FlightLayout.h"
#include "../../source/ios/MobileControls.h"

#include <cassert>
#include <iostream>
#include <set>
#include <string_view>

using namespace Mobile;

int main()
{
	assert(std::string_view(FeedbackMessageCategory) == "normal");
	assert(IsFlightMenuAction(Menu) && IsFlightMenuAction(Scheme) && IsFlightMenuAction(DeployRecall));
	assert(!IsFlightMenuAction(Primary) && IsCombatAction(Primary) && IsCombatAction(Thrust));
	constexpr Role menuRoles[] = {Menu, Map, Jump, Land, Pause, Fast, Scheme, Assist, Nearest, NextWeapon, DeployRecall};
	for(int i = 0; i < 11; ++i)
		assert(IsFlightMenuAction(menuRoles[i]) && FlightMenuIndex(menuRoles[i]) == i);
	for(int role : {Primary, Secondary, Stop, Boost, Reverse, Thrust, Hail, Menu, Map, Jump, Land, Pause,
		Fast, Scheme, Assist, Nearest, NextWeapon, DeployRecall})
		assert(*IconName(static_cast<Role>(role)));
	assert(HasStateCaption(Scheme) && HasStateCaption(Assist) && HasStateCaption(Fast) && HasStateCaption(Pause));
	assert(!HasStateCaption(Menu) && !HasStateCaption(Map) && !HasStateCaption(Nearest));
	for(auto size : {std::pair{568., 320.}, {956., 440.}, {1180., 796.}})
	{
		const auto menu = FlightMenuButton(size.first, size.second);
		assert(menu.w == 44. && menu.h == 34. && menu.y == 6. && menu.x + menu.w == size.first - 6.);
		FlightLayout layout(size.first, size.second);
		assert(layout.navigation.y == 0.);
		assert(menu.y + menu.h <= layout.status.y);
		assert(layout.status.y == 6. + menu.h + FlightMenuGap);
		for(int i = 0; i < 11; ++i)
		{
			const auto item = FlightMenuItem(size.first, size.second, i);
			assert(item.w >= 100. && item.h == 42.);
			assert(item.x >= 0. && item.x + item.w <= size.first);
			assert(item.y >= 0. && item.y + item.h <= size.second);
		}
		for(int i = 11; i < 17; ++i)
			assert(IsCombatAction(layout.buttons[i].role) && layout.buttons[i].box.w < 66. && layout.buttons[i].box.h < 44.);
	}
	for(int i = Thrust; i <= Hail; ++i)
	{
		const auto role = static_cast<enum Role>(i);
		assert(ActionVisible(role, true, false) == (role == Menu));
		assert(ActionVisible(role, true, true) == (role == Menu));
		assert(ActionVisible(role, false, true) == (role == Menu || role == Map || role == Pause));
		assert(ActionVisible(role, false, false));
		assert(FlightRole(role, false) == role);
		assert(FlightRole(role, true) == (role == Boost ? Hail : role));
	}
	Controls controls;
	auto frame = [&] {
		std::set<int> roles;
		controls.Step([&](const Contact &contact) { roles.insert(contact.role); });
		return roles;
	};

	for(int role : {Primary, Secondary, Boost, Thrust})
		for(bool releaseSteeringFirst : {false, true})
		{
			assert(controls.Down(1, Steering, 0., 0.));
			assert(controls.Down(2, role, 0., 0.));
			assert(!controls.Down(3, Steering, 0., 0.));
			assert((frame() == std::set<int>{role, Steering}));
			controls.Up(releaseSteeringFirst ? 1 : 2);
			assert(frame() == std::set<int>{releaseSteeringFirst ? role : Steering});
			controls.Up(releaseSteeringFirst ? 2 : 1);
			assert(frame().empty());
		}

	controls.Down(3, Primary, 0., 0.);
	controls.Up(3);
	assert(frame() == std::set<int>{Primary});
	assert(frame().empty());
	controls.Down(4, Secondary, 0., 0.);
	controls.Up(4);
	controls.Cancel();
	assert(frame().empty());
	controls.Down(5, Primary, 0., 0.);
	controls.Down(6, Primary, 0., 0.);
	frame();
	controls.Up(5);
	assert(frame() == std::set<int>{Primary});
	controls.Move(6, 999., 999., false);
	assert(frame().empty());
	controls.Move(6, 0., 0., true);
	assert(frame().empty());
	controls.Cancel();
	for(int role : {Jump, Land, Pause, Nearest, NextWeapon, DeployRecall})
	{
		controls.Down(7, role, 0., 0.);
		assert(frame() == std::set<int>{role});
		assert(frame().empty());
		controls.Up(999);
		controls.Up(7);
		assert(frame().empty());
	}

	assert((WindowPoint(.8, .5, 440, 956, 2868, 1320) == std::pair<int, int>{764, 220}));
	assert(WindowPoint(.8, .5, 440, 956, 2868, 1320) == WindowPoint(.8, .5, 956, 440, 2868, 1320));
	assert((WindowPoint(.8, .5, 0, 956, 956, 440) == std::pair<int, int>{-1, -1}));
	assert(!PointSteer(100, 1.));
	assert(PointSteer(160, 0.));
	assert(PointSteer(20, 9.));
	for(int bits = 0; bits < 32; ++bits)
		assert(AssistCanFire(bits & 1, bits & 2, bits & 4, bits & 8, bits & 16) == (bits == 7));

	for(auto size : {std::pair{568, 320}, {667, 375}, {724, 354}, {832, 420}, {1024, 744}, {1180, 796}})
	{
		LandingLayout layout(size.first, size.second);
		assert(layout.row >= 44. && layout.column >= 44.);
		assert(layout.Top(0) >= 0. && layout.Top(5) + layout.row <= layout.height);
		assert(layout.Left(false) >= 0. && layout.Left(true) + layout.column <= layout.width);
		assert(layout.Left(true) - layout.Left(false) - layout.column >= layout.contentWidth);
		assert(layout.TextTop() + 70. <= layout.height);
		for(int i = 1; i < 6; ++i)
			assert(layout.Top(i) >= layout.Top(i - 1) + layout.row);
	}
	std::cout << "Mobile input, gesture, assistance and landing bounds passed.\n";
}
