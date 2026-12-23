/* Starward iOS landing layout. Released under the GNU GPL v3 or later. */
#pragma once

#include <algorithm>

namespace Mobile {
	// Distances in safe-area points from the top left of the game canvas.
	// The two six-row columns stay in place as services become unavailable.
	struct LandingLayout {
		explicit LandingLayout(double width, double height)
			: width(width), height(height),
			margin(std::clamp(height * .025, 5., 16.)),
			gap(std::clamp((height - 6. * 44. - 2. * margin) / 5., 2., 10.)),
			row(std::clamp((height - 2. * margin - 5. * gap) / 6., 1., 56.)),
			column(std::min(156., width * .215)),
			top((height - 6. * row - 5. * gap) / 2.),
			contentWidth(width - 2. * (column + 2. * margin))
		{
		}

		double Left(bool right) const { return right ? width - margin - column : margin; }
		double Top(int index) const { return top + index * (row + gap); }
		double ImageHeight() const { return std::min(height * .42, contentWidth * .5); }
		double TextTop() const { return 2. * margin + ImageHeight() + 28.; }

		double width, height, margin, gap, row, column, top, contentWidth;
	};
}
