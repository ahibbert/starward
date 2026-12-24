/* Starward iOS dialogue input. Released under the GNU GPL v3 or later. */
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>
#include <vector>

namespace DialogueTouch {
	inline double MinimumHitTolerance(double existingLogicalTolerance, int zoom)
	{
		return std::max(existingLogicalTolerance, 22. * 100. / std::max(1, zoom));
	}

	struct Rect {
		double left;
		double top;
		double right;
		double bottom;
		bool Contains(double x, double y) const
		{
			return x >= left && x < right && y >= top && y < bottom;
		}
		bool operator==(const Rect &) const = default;
	};

	inline double ChoiceRowHeight(double paragraphHeight, int zoom)
	{
		const double hitHeight = std::ceil(44. * 100. / std::max(1, zoom));
		return std::max(paragraphHeight, hitHeight);
	}

	inline Rect ChoiceRow(double x, double y, double width, double paragraphHeight, int zoom)
	{
		return {x - 15., y, x + width, y + ChoiceRowHeight(paragraphHeight, zoom)};
	}

	inline double CenteredTextTop(double rowTop, double rowHeight, double textHeight)
	{
		return rowTop + (rowHeight - textHeight) * .5;
	}

	inline double ScrollLimit(double screenBottom, double contentBottom, double margin)
	{
		return std::min(0., screenBottom - contentBottom - margin);
	}

	inline double ClampScroll(double scroll, double scrollLimit)
	{
		return std::min(0., std::max(scrollLimit, scroll));
	}

	struct Target {
		int action;
		Rect box;
		bool operator==(const Target &) const = default;
	};

	class Gesture {
	public:
		void Sync(int node, int focus, const std::vector<Target> &targets)
		{
			if(node != currentNode || focus != currentFocus)
				Cancel();
			else if(targets != currentTargets && active)
				cancelled = true;
			currentNode = node;
			currentFocus = focus;
			currentTargets = targets;
		}

		bool Down(std::int64_t id, double x, double y, double pointsPerUnit = 1.)
		{
			if(active)
				return false;
			active = true;
			cancelled = false;
			contact = id;
			originX = x;
			originY = y;
			scale = pointsPerUnit;
			downTarget = std::nullopt;
			for(const Target &target : currentTargets)
				if(target.box.Contains(x, y))
				{
					downTarget = target;
					break;
				}
			// A touch starting on the story may scroll but never choose.
			return true;
		}

		bool Scrolling() const { return active && cancelled; }

		bool Move(std::int64_t id, double x, double y)
		{
			if(!active || id != contact)
				return false;
			const double dx = (x - originX) * scale;
			const double dy = (y - originY) * scale;
			if(dx * dx + dy * dy >= 64.)
				cancelled = true;
			return true;
		}

		std::optional<int> Up(std::int64_t id, double x, double y)
		{
			if(!active || id != contact)
				return std::nullopt;
			// SDL can coalesce a quick flick into DOWN and UP alone.
			Move(id, x, y);
			std::optional<int> action;
			if(!cancelled && downTarget && downTarget->box.Contains(x, y)
				&& std::find(currentTargets.begin(), currentTargets.end(), *downTarget) != currentTargets.end())
				action = downTarget->action;
			// A successful action can change the node or queue a pop. Wait
			// for fresh targets before accepting another tap in this batch.
			if(action)
				Invalidate();
			else
				Cancel();
			return action;
		}

		void Invalidate()
		{
			Cancel();
			currentTargets.clear();
		}

		void Cancel()
		{
			active = false;
			cancelled = false;
		}

	private:
		int currentNode = -1;
		int currentFocus = -1;
		std::vector<Target> currentTargets;
		std::optional<Target> downTarget;
		double scale = 1.;
		std::int64_t contact = 0;
		double originX = 0.;
		double originY = 0.;
		bool active = false;
		bool cancelled = false;
	};
}
