/* Exercise the same safe-area rectangles as MainPanel and Engine. */
#include "../../source/ios/FlightLayout.h"

#include <cassert>
#include <iostream>
#include <set>
#include <vector>

using Mobile::Box;

static bool Intersects(Box a, Box b)
{
	return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h;
}

static void Check(double w, double h)
{
	const Mobile::FlightLayout layout(w, h);
	std::vector<Box> occupied;
	auto add = [&](Box b) {
		assert(b.x >= 0. && b.y >= 0. && b.w > 0. && b.h > 0.);
		assert(b.x + b.w <= w + .001 && b.y + b.h <= h + .001);
		for(auto prior : occupied)
			assert(!Intersects(prior, b));
		occupied.emplace_back(b);
	};
	for(bool simple : {false, true})
	{
		occupied.clear();
		add({w / 2. - 22., h / 2. - 22., 44., 44.});
		for(int i = 0; i < (simple ? 4 : 9); ++i)
		{
			auto box = Mobile::MapButton(w, h, simple, i);
			assert(box.w >= 44. && box.h >= 44.);
			add(box);
		}
	}
	for(int count : {3, 4})
	{
		occupied.clear();
		for(int i = 0; i < count; ++i)
		{
			auto box = Mobile::MenuButton(w, h, count, i);
			assert(box.w >= 44. && box.h >= 44.);
			add(box);
		}
	}
	occupied.clear();
	std::set<int> roles;
	for(auto button : layout.buttons)
	{
		assert(button.box.w >= 44. && button.box.h >= 44.);
		assert(roles.insert(button.role).second);
		add(button.box);
	}
	assert(roles.size() == 17);
	add(layout.navigation);
	add(layout.status);
	add(layout.radar);
	add(layout.ammo);
	add(layout.escorts);
	add(layout.stick);
	add(layout.messages);
	add({w * .5 - 38., h * .5 - 28., 76., 56.});
}

int main()
{
	for(auto size : {std::pair{568, 320}, {667, 375}, {724, 354}, {832, 420}, {1024, 744}, {1180, 796}})
		Check(size.first, size.second);
	for(int width = 568; width <= 1400; width += 8)
		for(int height = 320; height <= 1050 && height <= width; height += 10)
			Check(width, height);
	std::cout << "Flight layout passed for six target sizes and a landscape size sweep.\n";
}
