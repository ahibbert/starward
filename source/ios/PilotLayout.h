/* Starward iOS pilot layout. Released under the GNU GPL v3 or later. */
#pragma once

#include "FlightLayout.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string_view>

namespace Mobile {
	struct PilotLayout {
		explicit PilotLayout(double width, double height) : width(width), height(height)
		{
			const double summaryY = height - margin - 2. * buttonHeight - buttonGap - sectionGap - summaryHeight;
			const double rowsTop = margin + headingHeight + sectionGap;
			rows = std::max(3, static_cast<int>((summaryY - rowsTop) / rowHeight));
		}

		Box Heading(int column) const
		{
			return {margin + column * (columnWidth + columnGap), margin, columnWidth, headingHeight};
		}

		Box Row(int column, int visibleIndex) const
		{
			const double top = margin + headingHeight + sectionGap;
			return {margin + column * (columnWidth + columnGap), top + visibleIndex * rowHeight,
				columnWidth, rowHeight};
		}

		Box Summary() const
		{
			return {margin, height - margin - 2. * buttonHeight - buttonGap - sectionGap - summaryHeight,
				width - 2. * margin, summaryHeight};
		}

		Box Button(int index) const
		{
			const int row = index / 4;
			const int column = index % 4;
			const double buttonWidth = (width - 2. * margin - 3. * buttonGap) / 4.;
			const double top = height - margin - 2. * buttonHeight - buttonGap;
			return {margin + column * (buttonWidth + buttonGap), top + row * (buttonHeight + buttonGap),
				buttonWidth, buttonHeight};
		}

		int ClampFirst(int first, int total) const
		{
			return std::clamp(first, 0, std::max(0, total - rows));
		}

		int Reveal(int first, int selected, int total) const
		{
			first = ClampFirst(first, total);
			if(selected < 0 || selected >= total)
				return first;
			if(selected < first)
				first = selected;
			else if(selected >= first + rows)
				first = selected - rows + 1;
			return ClampFirst(first, total);
		}

		int rows = 3;

	private:
		static constexpr double margin = 8.;
		static constexpr double columnGap = 8.;
		static constexpr double buttonGap = 8.;
		static constexpr double sectionGap = 8.;
		static constexpr double headingHeight = 24.;
		static constexpr double rowHeight = 44.;
		static constexpr double summaryHeight = 24.;
		static constexpr double buttonHeight = 44.;
		double width;
		double height;
		double columnWidth = (width - 2. * margin - columnGap) / 2.;
	};

	class PilotSwipe {
	public:
		bool Down(std::int64_t id, int column, double x, double y, int initialFirst)
		{
			if(active)
				return false;
			active = true;
			dragged = false;
			contact = id;
			initialColumn = column;
			originX = x;
			originY = y;
			this->initialFirst = first = initialFirst;
			return true;
		}

		bool Move(std::int64_t id, double x, double y)
		{
			if(!Active(id))
				return false;
			const double dx = x - originX;
			const double dy = y - originY;
			if(dx * dx + dy * dy >= 64.)
				dragged = true;
			if(dragged)
				first = initialFirst - static_cast<int>(std::lround(dy / rowStep));
			return true;
		}

		bool Active(std::int64_t id) const { return active && id == contact; }
		bool Matches(int column, std::string_view press, std::string_view release) const
		{
			return active && !dragged && column == initialColumn && !press.empty() && press == release;
		}
		bool Dragged() const { return dragged; }
		int First() const { return first; }
		int Column() const { return initialColumn; }
		void Cancel() { active = false; dragged = false; }

	private:
		static constexpr double rowStep = 44.;
		std::int64_t contact = 0;
		int initialColumn = -1;
		int initialFirst = 0;
		int first = 0;
		double originX = 0.;
		double originY = 0.;
		bool active = false;
		bool dragged = false;
	};
}
