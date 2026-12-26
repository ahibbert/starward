/* Starward iOS flight instruments. Released under the GNU GPL v3 or later. */
#pragma once

#include "FlightLayout.h"
#include "../Color.h"
#include "../Information.h"
#include "../Rectangle.h"
#include "../Screen.h"
#include "../shader/FillShader.h"
#include "../shader/RingShader.h"
#include "../text/Alignment.h"
#include "../text/Truncate.h"
#include "../text/DisplayText.h"
#include "../text/Font.h"
#include "../text/FontSet.h"

namespace Mobile {
	inline double Units()
	{
		return 100. / Screen::Zoom();
	}

	inline Rectangle Rect(Box box)
	{
		return Rectangle::FromCorner(Screen::TopLeft() + Point(box.x, box.y) * Units(),
			Point(box.w, box.h) * Units());
	}

	inline FlightLayout Canvas()
	{
		return FlightLayout(Screen::RawWidth(), Screen::RawHeight());
	}

	inline double RadarRadius(Box box)
	{
		return (box.w / 2. - 10.) * Units();
	}

	inline double RadarScale(Box box, double scale, double radius)
	{
		return radius > 0. ? scale * RadarRadius(box) / radius : scale;
	}

	inline void Instruments(const FlightLayout &layout, const Information &info, const Point &direction)
	{
		const Color backdrop(.025f, .06f, .085f, .84f);
		const Color normal(.81f, .90f, .94f);
		const Color warning(1.f, .46f, .28f);
		const Color cyan(.35f, .84f, 1.f);
		const Font &font = FontSet::Get(Screen::Zoom() < 100 ? 18 : 14);
		const auto nav = Rect(layout.navigation);
		FillShader::Fill(nav, Color(.025f, .06f, .085f, .50f));
		auto line = [&](const std::string &text, double offset, const Color &color) {
			font.Draw({text, {static_cast<int>(nav.Width() - 12. * Units()), Alignment::CENTER, Truncate::BACK}},
				Point(nav.Left() + 6. * Units(), nav.Top() + offset * Units()), color);
		};
		std::string course = info.GetString("navigation mode") + " " + info.GetString("destination");
		line(info.GetString("location") + "   /   " + course, 1., cyan);
		std::string target = info.GetString("target name");
		const auto &government = info.GetString("target government");
		if(!government.empty())
			target += "  /  " + government;
		const bool nuke = info.HasCondition("nuke alert");
		const bool alert = nuke || info.HasCondition("red alert");
		line((nuke ? "MISSILE ALERT   " : alert ? "RED ALERT   " : "") + target, 20., alert ? warning : normal);
		const auto radar = Rect(layout.radar);
		const double r = RadarRadius(layout.radar);
		RingShader::Draw(radar.Center(), r, 0.f, Color(.015f, .04f, .06f, .78f));
		RingShader::Draw(radar.Center(), r, 1.4f, 1.f, alert ? warning : Color(.19f, .49f, .56f));
		if(direction.Length() > 20.)
			RingShader::Draw(radar.Center() + direction.Unit() * (r - 4.), 3.f, 0.f, normal);

		FillShader::Fill(Rect(layout.status), backdrop);
		const auto meter = [&](int slot, const char *label, const char *name, const Color &color) {
			const auto &panel = layout.status;
			const double y = panel.y + slot * 20.;
			const double x = panel.x + 4.;
			font.Draw(label, Screen::TopLeft() + Point(x, y) * Units(), normal);
			const double w = panel.w - 55.;
			const double value = std::clamp(info.BarValue(name), 0., 1.);
			FillShader::Fill(Rect({x + 47., y + 7., w, 6.}), Color(.18f, .24f, .27f));
			if(value > 0.)
				FillShader::Fill(Rect({x + 47., y + 7., w * value, 6.}), color);
		};
		meter(0, "Shield", "shields", cyan);
		meter(1, "Hull", "hull", info.BarValue("hull") < .3 ? warning : normal);
		meter(2, "Fuel", "fuel", info.BarValue("fuel") < .2 ? warning : Color(.48f, .92f, .65f));
		meter(3, "Power", "energy", Color(.99f, .8f, .36f));
		meter(4, "Heat", "heat", info.BarValue("heat") > .8 ? warning : Color(.99f, .73f, .47f));
	}
}
