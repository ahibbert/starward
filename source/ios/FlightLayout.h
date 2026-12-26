/* Starward iOS flight layout. Released under the GNU GPL v3 or later. */
#pragma once

#include "MobileControls.h"

#include <algorithm>
#include <array>

namespace Mobile {
	// Coordinates are UIKit points relative to the safe canvas, independent
	// of the logical UI zoom. Rendering and input share these measurements.
	struct Box {
		double x, y, w, h;
	};

	struct MapLegendLayout {
		double startY;
		double spacing;
	};

	inline MapLegendLayout DetailMapLegend(double logicalHeight)
	{
		return logicalHeight < 444.
			? MapLegendLayout{302., std::min(20., (logicalHeight - 314.) / 6.)}
			: MapLegendLayout{310., 20.};
	}

	inline Box MapButton(double width, double height, bool simple, int index)
	{
		const int columns = simple ? 2 : 3;
		const int row = index / columns, column = index % columns;
		const double w = std::clamp(.12 * width, 68., 84.);
		return {width - 6. - (columns - column) * (w + 4.) + 4.,
			height - 6. - (columns - row) * 48. + 4., w, 44.};
	}

	inline bool CompactDetailMapButtons(double height, double zoom)
	{
		return height - 146. < 460. * zoom;
	}

	inline Box CompactDetailMapButton(double width, double height, double zoom, int index)
	{
		const double left = 200. * zoom + 4.;
		const double right = width - 155. * zoom - 4.;
		const double buttonWidth = std::min(84., (right - left - 16.) / 5.);
		const int row = index / 5;
		const int column = index % 5;
		const int columns = row == 0 ? 5 : 4;
		return {right - columns * buttonWidth - (columns - 1) * 4. + column * (buttonWidth + 4.),
			height - (row == 0 ? 96. : 48.), buttonWidth, 44.};
	}

	// On a short, wide screen the left edge fits but the last lines can
	// still sit under the two rows of detail controls.
	inline bool NeedsDetailDescriptionFit(double logicalLeft, double height, double zoom)
	{
		return logicalLeft < 245. || 290. * zoom > height - 100.;
	}

	inline Box ConstrainedDetailDescription(double width, double height, double zoom)
	{
		const double left = std::max(245. * zoom, width - 740. * zoom);
		const double right = width - 260. * zoom;
		const double top = 50. * zoom;
		const double bottom = std::min(290. * zoom, height - 100.);
		return {left, top, right - left, bottom - top};
	}

	inline Box MenuButton(double width, double height, int count, int index)
	{
		const double gap = 8.;
		const double w = std::min(178., (width - 24. - (count - 1) * gap) / count);
		const double left = .5 * (width - count * w - (count - 1) * gap);
		return {left + index * (w + gap), height - 54., w, 46.};
	}

	struct ActionBox {
		Role role;
		Box box;
		const char *label;
	};

	inline bool IsFlightMenuAction(Role role)
	{
		return role == Menu || role == Map || role == Jump || role == Land || role == Pause || role == Fast
			|| role == Scheme || role == Assist || role == Nearest || role == NextWeapon || role == DeployRecall;
	}

	inline bool IsCombatAction(Role role)
	{
		return role == Primary || role == Secondary || role == Stop || role == Boost || role == Reverse || role == Thrust
			|| role == Hail;
	}

	inline Box FlightMenuButton(double width, double)
	{
		constexpr double margin = 6.;
		return {width - margin - 44., margin, 44., 34.};
	}

	inline constexpr double FlightMenuGap = 6.;

	inline int FlightMenuIndex(Role role)
	{
		static constexpr Role roles[] = {Menu, Map, Jump, Land, Pause, Fast, Scheme, Assist, Nearest, NextWeapon, DeployRecall};
		for(int i = 0; i < 11; ++i)
			if(roles[i] == role)
				return i;
		return -1;
	}

	inline Box FlightMenuItem(double width, double height, int index)
	{
		constexpr double gap = 8.;
		const double buttonWidth = std::min(112., (width - 32. - 2. * gap) / 3.);
		const double buttonHeight = 42.;
		const double panelWidth = buttonWidth * 3. + gap * 2.;
		const double panelHeight = buttonHeight * 4. + gap * 3.;
		const double left = (width - panelWidth) * .5;
		const double top = (height - panelHeight) * .5;
		return {left + (index % 3) * (buttonWidth + gap), top + (index / 3) * (buttonHeight + gap), buttonWidth, buttonHeight};
	}

	struct FlightLayout {
		explicit FlightLayout(double width, double height) : width(width), height(height)
		{
			const double side = std::clamp(width * .15, 108., 150.);
			const double margin = 6.;
			const double gap = 4.;
			const double row = std::clamp(height * .10, 44., 52.);
			const double topW = std::min(84., (width - 2. * (side + margin) - 5. * gap) / 6.);
			const double topX = (width - topW * 6. - gap * 5.) / 2.;
			const double bottom = height - margin - row;
			const double padW = std::clamp(width * .07, 54., 62.);
			const double padH = std::clamp(height * .08, 38., 42.);
			const double padLeft = width - margin - 2. * padW - gap;
			const double padBottom = height - margin - padH;
			const double padTop = padBottom - 2. * (padH + gap);
			const double auxW = std::min(82., (width - 2. * (width - padLeft + gap) - 4. * gap) / 5.);
			const double auxX = (width - auxW * 5. - gap * 4.) / 2.;
			const auto top = [&](int i) { return Box{topX + (topW + gap) * i, margin, topW, row}; };
			const auto aux = [&](int i) { return Box{auxX + (auxW + gap) * i, bottom, auxW, row}; };
			const auto pad = [&](int i, int j) {
				return Box{padLeft + (padW + gap) * i, padTop + (padH + gap) * j, padW, padH};
			};
			buttons = {{
				{Menu, top(0), "Menu"}, {Map, top(1), "Map"}, {Jump, top(2), "Jump"},
				{Land, top(3), "Land"}, {Pause, top(4), "Pause"}, {Fast, top(5), "Speed"},
				{Scheme, aux(0), "Stick"}, {Assist, aux(1), "Assist"}, {Nearest, aux(2), "Nearest"},
				{NextWeapon, aux(3), "Cycle"}, {DeployRecall, aux(4), "Fighters"},
				{Primary, pad(0, 0), "Fire"}, {Secondary, pad(1, 0), "Secondary"},
				{Stop, pad(0, 1), "Stop"}, {Boost, pad(1, 1), "Boost"},
				{Reverse, pad(0, 2), "Reverse"}, {Thrust, pad(1, 2), "Thrust"}
			}};
			const double stickSize = std::min(136., width - padLeft - 2. * margin);
			stick = {margin, height - margin - stickSize, stickSize, stickSize};
			radar = {margin, margin, side - 2. * margin, side - 2. * margin};
			status = {width - side + margin, margin + FlightMenuButton(width, height).h + FlightMenuGap,
				side - 2. * margin, 100.};
			navigation = {side + margin, 0., width - 2. * (side + margin), 43.};
			ammo = {width - side, status.y + status.h + gap, side, padTop - status.y - status.h - 2. * gap};
			escorts = {0., side, side, stick.y - side - gap};
			messages = {width - padLeft + gap, bottom - gap - std::min(82., height * .16),
				2. * padLeft - width - 2. * gap, std::min(82., height * .16)};
		}

		double width, height;
		Box radar, status, navigation, ammo, escorts, messages, stick;
		std::array<ActionBox, 17> buttons;
	};
}
