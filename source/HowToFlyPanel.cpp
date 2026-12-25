/* Starward onboarding reference screen. Released under the GNU GPL v3 or later. */
#include "HowToFlyPanel.h"

#include "Command.h"
#include "Color.h"
#include "DialogPanel.h"
#include "Screen.h"
#include "ios/FlightCanvas.h"
#include "ios/FirstHourBriefing.h"
#include "ios/HowToFlyContent.h"
#include "text/Font.h"
#include "text/FontSet.h"
#include "UI.h"
#include "opengl.h"

#include <algorithm>
#include <sstream>
#include <string>
#include <vector>

using namespace std;

namespace {
	vector<string> Wrap(const Font &font, const string &text, int maxWidth)
	{
		istringstream words(text);
		vector<string> lines;
		string word;
		while(words >> word)
		{
			if(lines.empty() || font.Width(lines.back() + " " + word) > maxWidth)
				lines.emplace_back(word);
			else
				lines.back() += " " + word;
		}
		return lines;
	}
}

HowToFlyPanel::HowToFlyPanel(bool pointSteering, bool hasPilot) : pointSteering(pointSteering), hasPilot(hasPilot)
{
	SetIsFullScreen(true);
}

void HowToFlyPanel::Draw()
{
	DrawBackdrop();
	const double units = Mobile::Units();
	const double width = Screen::RawWidth();
	const double height = Screen::RawHeight();
	const Font &heading = FontSet::Get(18);
	const Font &font = FontSet::Get(14);
	const Color white(.92f, .96f, .98f);
	const Color muted(.72f, .82f, .87f);

	heading.Draw("How to Fly", Screen::TopLeft() + Point(14. * units, 48. * units), white);
	const char *steering = hasPilot
		? (pointSteering ? "Steering: Stick or Point. Active mode: Point." : "Steering: Stick or Point. Active mode: Stick.")
		: "Steering modes: Stick and Point. New pilots start with Stick.";
	font.Draw(steering, Screen::TopLeft() + Point(180. * units, 18. * units), muted);
	const Rectangle guide = Mobile::Rect({12., 8., 148., 34.});
	FillShader::Fill(guide, Color(.06f, .2f, .26f, .95f));
	font.Draw("First-hour guide", guide.Center() - Point(font.Width("First-hour guide") * .5, font.Height() * .5), white);
	AddZone(guide, [this] { GetUI().Push(DialogPanel::Info(Mobile::FirstHourBriefingText())); });
	const Mobile::FlightLayout layout(width, height);
	for(const auto &button : layout.buttons)
	{
		const Rectangle box = Mobile::Rect({button.box.x, button.box.y - scroll, button.box.w, button.box.h});
		FillShader::Fill(box, Color(.08f, .12f, .18f, .92f));
		const Font &labelFont = FontSet::Get(14);
		labelFont.Draw({button.label, {static_cast<int>(box.Width() - 4.), Alignment::CENTER, Truncate::BACK}},
			Point(box.Left() + 2., box.Center().Y() - labelFont.Height() * .5), white);
	}
	const Rectangle stick = Mobile::Rect({layout.stick.x, layout.stick.y - scroll, layout.stick.w, layout.stick.h});
	RingShader::Draw(stick.Center(), stick.Width() * .5, 2., 1., Color(.64f, .85f, .95f, .72f));
	RingShader::Draw(stick.Center(), 34. * units, 1.2f, 1., Color(.52f, .74f, .83f, .54f));

	const double listTop = height + 16.;
	const double lineHeight = font.Height() + 4.;
	vector<vector<string>> glossLines;
	double contentHeight = 0.;
	for(const auto &gloss : Mobile::FlightGlosses)
	{
		glossLines.push_back(Wrap(font, string(gloss.label) + ": " + gloss.text, static_cast<int>(width - 28.)));
		contentHeight += max(1u, static_cast<unsigned>(glossLines.back().size())) * lineHeight;
	}
	vector<string> footerLines = Wrap(font, Mobile::HowToFlyFooter, static_cast<int>(width - 28.));
	contentHeight += footerLines.size() * lineHeight + 12.;
	const double maxScroll = max(0., listTop + contentHeight - height + 10.);
	scroll = clamp(scroll, 0., maxScroll);
	for(size_t i = 0; i < Mobile::FlightGlosses.size(); ++i)
	{
		double y = listTop - scroll;
		for(size_t earlier = 0; earlier < i; ++earlier)
			y += max(1u, static_cast<unsigned>(glossLines[earlier].size())) * lineHeight;
		for(const string &line : glossLines[i])
		{
			if(y >= listTop - lineHeight && y <= height)
				font.Draw(line, Screen::TopLeft() + Point(14. * units, y * units), muted);
			y += lineHeight;
		}
	}
	double footerY = listTop - scroll;
	for(const auto &lines : glossLines)
		footerY += max(1u, static_cast<unsigned>(lines.size())) * lineHeight;
	footerY += 12.;
	for(const string &line : footerLines)
	{
		if(footerY >= listTop - lineHeight && footerY <= height)
			font.Draw(line, Screen::TopLeft() + Point(14. * units, footerY * units), white);
		footerY += lineHeight;
	}

	const Rectangle close = Mobile::Rect({width - 86., 8., 74., 32.});
	FillShader::Fill(close, Color(.06f, .2f, .26f, .95f));
	font.Draw("Done", close.Center() - Point(font.Width("Done") * .5, font.Height() * .5), white);
	AddZone(close, [this] { GetUI().Pop(this); });
}

bool HowToFlyPanel::KeyDown(SDL_Keycode key, Uint16, const Command &command, bool)
{
	if(key == SDLK_ESCAPE || command.Has(Command::MENU))
	{
		GetUI().Pop(this);
		return true;
	}
	return false;
}

bool HowToFlyPanel::Scroll(double, double dy)
{
	scroll = max(0., scroll - dy * 30.);
	return true;
}

bool HowToFlyPanel::Drag(double, double dy)
{
	scroll = max(0., scroll - dy);
	return true;
}
