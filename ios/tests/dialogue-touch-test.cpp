#include "../../source/ios/DialogueTouch.h"

#include <cassert>
#include <vector>

using DialogueTouch::Gesture;
using DialogueTouch::Rect;
using DialogueTouch::Target;

int main()
{
	const std::vector<Target> targets{{4, {0., 0., 100., 40.}}};
	Gesture gesture;
	gesture.Sync(2, 0, targets);

	assert(gesture.Down(10, 20., 20.));
	assert(!gesture.Down(11, 20., 20.));
	assert(!gesture.Up(11, 20., 20.));
	assert(gesture.Up(10, 20., 20.) == 4);
	assert(!gesture.Up(10, 20., 20.));

	assert(gesture.Down(12, 20., 20.));
	assert(gesture.Move(12, 28., 20.));
	assert(gesture.Move(12, 20., 20.));
	assert(!gesture.Up(12, 20., 20.));

	assert(gesture.Down(13, 20., 20.));
	assert(gesture.Move(13, 28., 20.));
	assert(!gesture.Up(13, 20., 20.));

	assert(gesture.Down(14, 20., 20.));
	gesture.Sync(3, 0, targets);
	assert(!gesture.Up(14, 20., 20.));

	assert(gesture.Down(15, 20., 20.));
	gesture.Sync(3, 1, targets);
	assert(!gesture.Up(15, 20., 20.));

	assert(gesture.Down(16, 20., 20.));
	gesture.Sync(3, 1, {{4, {0., 0., 99., 40.}}});
	assert(!gesture.Up(16, 20., 20.));

	gesture.Sync(3, 1, targets);
	assert(gesture.Down(17, 20., 20.));
	assert(!gesture.Up(17, 100., 40.));
	assert(gesture.Down(18, 20., 20., .8));
	assert(gesture.Move(18, 29., 20.));
	assert(!gesture.Scrolling());
	assert(gesture.Up(18, 29., 20.) == 4);
	assert(gesture.Down(19, 20., 20., .8));
	assert(!gesture.Up(19, 30., 20.));
	assert(gesture.Down(20, 120., 80.));
	assert(gesture.Move(20, 120., 60.) && gesture.Scrolling());
	assert(!gesture.Up(20, 20., 20.));
	assert(gesture.Down(21, 20., 20.));
	gesture.Invalidate();
	assert(!gesture.Up(21, 20., 20.));
	assert(gesture.Down(22, 20., 20.));
	assert(!gesture.Up(22, 20., 20.));
	gesture.Sync(-1, 0, {{-1, {0., 0., 100., 44.}}});
	assert(gesture.Down(23, 98., 40.));
	assert(gesture.Up(23, 100., 44.) == -1);
	// A second complete tap can follow before UI applies the queued pop.
	assert(gesture.Down(24, 98., 40.));
	if(gesture.Up(24, 100., 44.))
		return 24;
	return 0;
}
