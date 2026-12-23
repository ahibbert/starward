#include "../../source/ios/PilotLayout.h"

#include <array>
#include <cassert>
#include <cmath>

using Mobile::Box;
using Mobile::PilotLayout;
using Mobile::PilotSwipe;

namespace {
bool Overlap(Box a, Box b)
{
	return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h;
}

void CheckLayout(double width, double height)
{
	PilotLayout layout(width, height);
	auto inside = [&](Box box) {
		assert(box.x >= 0. && box.y >= 0. && box.x + box.w <= width && box.y + box.h <= height);
	};
	inside(layout.Heading(0));
	inside(layout.Heading(1));
	inside(layout.Summary());
	assert(layout.rows >= 3);
	const auto leftHeading = layout.Heading(0), rightHeading = layout.Heading(1);
	assert(leftHeading.w >= 44. && rightHeading.w >= 44. && leftHeading.h == 24. && rightHeading.h == 24.);
	assert(!Overlap(leftHeading, rightHeading));
	for(int column = 0; column < 2; ++column)
		for(int row = 0; row < layout.rows; ++row)
		{
			const Box box = layout.Row(column, row);
			inside(box);
			assert(box.w >= 44. && box.h >= 44.);
			assert(!Overlap(box, layout.Heading(column)) && !Overlap(box, layout.Summary()));
			for(int other = row + 1; other < layout.rows; ++other)
				assert(!Overlap(box, layout.Row(column, other)));
		}
	assert(!Overlap(layout.Summary(), layout.Button(0)));
	for(int i = 0; i < 8; ++i)
	{
		const Box button = layout.Button(i);
		inside(button);
		assert(button.w >= 44. && button.h >= 44.);
		for(int j = i + 1; j < 8; ++j)
			assert(!Overlap(button, layout.Button(j)));
	}
	for(int column = 0; column < 2; ++column)
		for(int row = 0; row < layout.rows; ++row)
			for(int button = 0; button < 8; ++button)
				assert(!Overlap(layout.Row(column, row), layout.Button(button)));
}
}

int main()
{
	for(const auto &[width, height] : std::array{
		std::pair{568., 320.}, std::pair{667., 375.}, std::pair{724., 354.},
		std::pair{832., 420.}, std::pair{1024., 744.}, std::pair{1180., 796.}})
		CheckLayout(width, height);
	for(int width = 568; width <= 1180; width += 17)
		for(int height = 320; height <= 796; height += 13)
			CheckLayout(width, height);

	PilotLayout layout(568., 320.);
	assert(layout.ClampFirst(-3, 20) == 0);
	assert(layout.ClampFirst(20, 20) == 20 - layout.rows);
	assert(layout.ClampFirst(9, 2) == 0);
	assert(layout.Reveal(5, 4, 20) == 4);
	assert(layout.Reveal(0, layout.rows + 2, 20) == 3);
	assert(layout.Reveal(9, 19, 20) == 20 - layout.rows);

	PilotSwipe swipe;
	assert(swipe.Down(1, 0, 100., 100., 4));
	assert(!swipe.Down(2, 1, 100., 100., 9));
	assert(!swipe.Move(2, 100., 20.));
	assert(swipe.Active(1) && !swipe.Dragged() && swipe.First() == 4 && swipe.Column() == 0);
	assert(swipe.Move(1, 107.9, 100.));
	assert(!swipe.Dragged());
	assert(swipe.Move(1, 108., 100.));
	assert(swipe.Dragged());
	swipe.Cancel();

	assert(swipe.Down(3, 1, 200., 200., 6));
	assert(swipe.Move(3, 200., -68.));
	assert(swipe.Dragged() && swipe.First() == 12 && swipe.Column() == 1);
	assert(swipe.Move(3, 200., 200.));
	assert(swipe.Dragged() && swipe.First() == 6);
	assert(!swipe.Move(4, 200., 100.));
	swipe.Cancel();
	assert(!swipe.Active(3) && !swipe.Dragged());

	assert(swipe.Down(5, -1, 20., 20., 0));
	assert(swipe.Column() == -1 && swipe.Move(5, 20., 28.));
	assert(swipe.Dragged() && swipe.First() == 0);
	swipe.Cancel();
	// At 568x320 the first two rows share y=84. Dispatch only the
	// identity matched on DOWN and UP, independent of the zone stack.
	const auto firstRow = layout.Row(0, 0);
	const double shared = firstRow.y + firstRow.h;
	assert(shared == layout.Row(0, 1).y);
	assert(swipe.Down(6, 0, 20., shared - 1., 0));
	assert(swipe.Move(6, 20., shared));
	assert(swipe.Matches(0, "A", "A"));
	assert(!swipe.Matches(0, "A", "B"));
	assert(!swipe.Matches(1, "A", "A"));
	assert(swipe.Move(6, 20., shared + 1.));
	assert(!swipe.Matches(0, "A", "B"));
	swipe.Cancel();
	assert(!swipe.Matches(0, "A", "A"));
	assert(swipe.Down(7, 1, 400., 120., 0));
	assert(swipe.Move(7, 80., 32.));
	assert(swipe.Column() == 1 && swipe.First() == 2);
	assert(!swipe.Matches(1, "A", "A"));
	return 0;
}
