#include "../../source/ios/DialogueTouch.h"

#include <cassert>
#include <vector>

using DialogueTouch::Gesture;
using DialogueTouch::Rect;
using DialogueTouch::Target;

int main()
{
	const double oldTutorialTolerance = 15.;
	const double tutorialHitTolerance = DialogueTouch::MinimumHitTolerance(oldTutorialTolerance, 80);
	assert(20. > oldTutorialTolerance * .8); // a 20-point offset missed the original tutorial target
	assert(20. < tutorialHitTolerance * .8); // the same offset is inside the expanded target
	assert(22.1 > DialogueTouch::MinimumHitTolerance(oldTutorialTolerance, 80) * .8);
	assert(22.1 > DialogueTouch::MinimumHitTolerance(oldTutorialTolerance, 100));
	assert(DialogueTouch::MinimumHitTolerance(40., 80) == 40.);
	assert(DialogueTouch::MinimumHitTolerance(40., 100) == 40.);
	assert(DialogueTouch::MinimumHitTolerance(15., 100) == 22.);
	for(int zoom : {50, 80, 100, 125, 200})
	{
		const double hitHeight = std::ceil(44. * 100. / zoom);
		const auto single = DialogueTouch::ChoiceRow(20., 10., 540., 20., zoom);
		const auto wrapped = DialogueTouch::ChoiceRow(20., 60., 540., 78., zoom);
		assert(single.bottom - single.top >= hitHeight);
		assert(wrapped.bottom - wrapped.top >= 78.);
		assert(single.left == 5. && single.right == 560.);
		assert(DialogueTouch::CenteredTextTop(single.top, single.bottom - single.top, 20.)
			== single.top + (single.bottom - single.top - 20.) * .5);
		assert(!single.Contains(single.right, 20.));
		assert(wrapped.Contains(wrapped.left, wrapped.top));
		assert(!single.Contains(20., single.bottom));
	}
	const auto firstRow = DialogueTouch::ChoiceRow(20., 0., 540., 20., 100);
	const auto secondRow = DialogueTouch::ChoiceRow(20., firstRow.bottom, 540., 60., 100);
	assert(!firstRow.Contains(20., firstRow.bottom));
	assert(secondRow.Contains(20., secondRow.top));
	assert(DialogueTouch::ScrollLimit(210., 100., 20.) == 0.);
	assert(DialogueTouch::ScrollLimit(210., 270., 20.) == -80.);
	Gesture labels;
	labels.Sync(1, 0, {{0, firstRow}, {1, secondRow}});
	assert(labels.Down(70, 7., 15.));
	assert(labels.Up(70, 7., 15.) == 0);
	labels.Sync(1, 0, {{0, firstRow}, {1, secondRow}});
	assert(labels.Down(71, 7., firstRow.bottom));
	assert(labels.Up(71, 7., firstRow.bottom) == 1);
	assert(DialogueTouch::ClampScroll(10., -20.) == 0.);
	assert(DialogueTouch::ClampScroll(-100., -20.) == -20.);
	assert(DialogueTouch::ClampScroll(-10., -20.) == -10.);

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
	assert(gesture.Up(23, 99.9, 43.9) == -1);
	// A second complete tap can follow before UI applies the queued pop.
	assert(gesture.Down(24, 98., 40.));
	if(gesture.Up(24, 99.9, 43.9))
		return 24;
	return 0;
}
