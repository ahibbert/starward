/* MainPanel.cpp
Copyright (c) 2014 by Michael Zahniser

Endless Sky is free software: you can redistribute it and/or modify it under the
terms of the GNU General Public License as published by the Free Software
Foundation, either version 3 of the License, or (at your option) any later version.

Endless Sky is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A
PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with
this program. If not, see <https://www.gnu.org/licenses/>.
*/

#include "MainPanel.h"

#include "BoardingPanel.h"
#include "Application.h"
#include "comparators/ByGivenOrder.h"
#include "CategoryList.h"
#include "CoreStartData.h"
#include "DialogPanel.h"
#include "text/Format.h"
#include "GameData.h"
#include "Government.h"
#include "HailPanel.h"
#include "shader/LineShader.h"
#include "shader/RingShader.h"
#include "MapDetailPanel.h"
#include "MessageLogPanel.h"
#include "Messages.h"
#include "Mission.h"
#include "Planet.h"
#include "PlanetPanel.h"
#include "PlayerInfo.h"
#include "PilotProfile.h"
#include "Mission.h"
#include "PilotProfile.h"
#include "PlayerInfoPanel.h"
#include "Preferences.h"
#include "Ship.h"
#include "ShipEvent.h"
#include "StellarObject.h"
#include "System.h"
#include "UI.h"
#include "Screen.h"
#include "GameWindow.h"
#if defined(__APPLE__) && defined(ES_GLES)
#include "ios/StartupLog.h"
#endif
#if defined(__APPLE__) && defined(ES_GLES) && !defined(ES_USE_SDL3)
#include "Hardpoint.h"
#include "Weapon.h"
#include "HowToFlyPanel.h"
#include "ios/FlightCanvas.h"
#endif
#include "shader/FillShader.h"
#include "image/Sprite.h"
#include "image/SpriteSet.h"
#include "shader/SpriteShader.h"
#include "text/Font.h"
#include "text/FontSet.h"

#include "opengl.h"

#include <array>
#include <cmath>
#include <sstream>
#include <string>
#include <set>

using namespace std;

namespace {
	const double MINIMUM_DRAG_BOX_SIZE = 25.;

#if defined(__APPLE__) && defined(ES_GLES) && !defined(ES_USE_SDL3)
	void DrawMobileButton(const Rectangle &box, const char *label, bool active = false)
	{
		FillShader::Fill(box, active ? Color(.12f, .52f, .68f, .88f) : Color(.08f, .12f, .18f, .78f));
		const Font &large = FontSet::Get(18);
		const Font &font = large.Width(label) + 6. <= box.Width() ? large : FontSet::Get(14);
		font.Draw(label, box.Center() - Point(font.Width(label) / 2., font.Height() / 2.), Color(.95f));
	}

	void DrawMobileCombatButton(const Rectangle &box, Mobile::Role role, bool active = false)
	{
		const char *icon = role == Mobile::Primary ? "+" : role == Mobile::Secondary ? "o"
			: role == Mobile::Stop ? "[]" : role == Mobile::Boost ? ">>"
			: role == Mobile::Reverse ? "<" : role == Mobile::Thrust ? "^" : "?";
		FillShader::Fill(box, active ? Color(.12f, .52f, .68f, .88f) : Color(.08f, .12f, .18f, .78f));
		const char *name = Mobile::IconName(role);
		const Sprite *sprite = SpriteSet::Get(name);
		if(sprite && sprite->Width() > 0.f && sprite->Height() > 0.f)
		{
			const double scale = .70 * min(box.Width(), box.Height()) / max(sprite->Width(), sprite->Height());
			SpriteShader::Draw(sprite, box.Center() - Point(sprite->Width() * scale, sprite->Height() * scale) / 2., scale);
		}
		else
		{
			static set<string> logged;
			if(logged.insert(name).second)
			{
				Mobile::StartupLog(string("missing mobile sprite ") + name);
				Mobile::Trace(string("icon-miss name=") + name);
			}
			const Font &font = FontSet::Get(18);
			font.Draw(icon, box.Center() - Point(font.Width(icon) / 2., font.Height() / 2.), Color(.95f));
		}
	}

	void DrawMobileMenuButton(const Rectangle &box, Mobile::Role role, const char *label, bool active)
	{
		FillShader::Fill(box, active ? Color(.12f, .52f, .68f, .88f) : Color(.08f, .12f, .18f, .78f));
		const char *name = Mobile::IconName(role);
		const Sprite *sprite = SpriteSet::Get(name);
		const bool caption = Mobile::HasStateCaption(role);
		if(sprite && sprite->Width() > 0.f && sprite->Height() > 0.f)
		{
			const double avail = box.Height() - (caption ? 14. : 0.);
			const double scale = .70 * min(box.Width(), avail) / max(sprite->Width(), sprite->Height());
			const double shift = caption ? -7. : 0.;
			SpriteShader::Draw(sprite, box.Center() - Point(sprite->Width() * scale, sprite->Height() * scale) / 2.
				+ Point(0., shift), scale);
		}
		else
		{
			static set<string> logged;
			if(logged.insert(name).second)
			{
				Mobile::StartupLog(string("missing mobile sprite ") + name);
				Mobile::Trace(string("icon-miss name=") + name);
			}
			const Font &font = FontSet::Get(18);
			font.Draw(label, box.Center() - Point(font.Width(label) / 2., font.Height() / 2.), Color(.95f));
		}
		if(caption)
		{
			const Font &font = FontSet::Get(14);
			font.Draw(label, box.Center() + Point(-font.Width(label) / 2., box.Height() * .5 - font.Height() - 2.), Color(.95f));
		}
	}
#endif
}



MainPanel::MainPanel(PlayerInfo &player)
	: player(player), engine(player)
{
	SetIsFullScreen(true);
#if defined(__APPLE__) && defined(ES_GLES) && !defined(ES_USE_SDL3)
	if(player.Pilot())
		coachMarks.Load(player.Pilot()->Conditions());
#endif
#if defined(__APPLE__) && defined(ES_GLES)
	Mobile::StartupLog(std::string("main-panel-constructed pilot=") + (player.Pilot() ? "loaded" : "null"));
	GameWindow::LogStartupSizeChain();
#endif
}



void MainPanel::Step()
{
	engine.Wait();

	// Depending on what UI element is on top, the game is "paused." This
	// checks only already-drawn panels.
	bool isActive = GetUI().IsTop(this);

	// If the player is dead, don't show anything.
	if(player.IsDead())
		show = Command::NONE;

	// Display any requested panels.
	if(show.Has(Command::MAP))
	{
		GetUI().Push(new MapDetailPanel(player));
		isActive = false;
	}
	else if(show.Has(Command::INFO))
	{
		GetUI().Push(new PlayerInfoPanel(player));
		isActive = false;
	}
	else if(show.Has(Command::MESSAGE_LOG))
	{
		GetUI().Push(new MessageLogPanel());
		isActive = false;
	}
	else if(show.Has(Command::HAIL))
		isActive = !ShowHailPanel();
	else if(show.Has(Command::HELP))
		isActive = !ShowHelp(true);
	show = Command::NONE;

	// If the player just landed, pop up the planet panel. When it closes, it
	// will call this object's OnCallback() function;
	if(isActive && player.GetPlanet() && !player.GetPlanet()->IsWormhole())
	{
#if defined(__APPLE__) && defined(ES_GLES)
	Mobile::Trace(string("land system=") + player.GetSystem()->TrueName() + " planet=" + player.GetPlanet()->TrueName());
#endif
		engine.DisengageAutopilot();
		GetUI().Push(new PlanetPanel(player, bind(&MainPanel::OnCallback, this)));
		player.Land(GetUI());
		isActive = false;
	}

	// Offer the next available in-flight mission.
	if(isActive && player.HasAvailableInflightMissions() && player.Flagship())
	{
		Mission *mission = player.TransitionMission();
		if(!mission)
			mission = player.EnteringMission();
		if(mission)
			mission->Do(Mission::OFFER, player, &GetUI());
		else
			player.HandleBlockedInflightMissions(GetUI());
		// Determine if a Dialog or ConversationPanel is being drawn next frame.
		isActive = (GetUI().Top().get() == this);
	}

	// Display any relevant help/tutorial messages.
	if(isActive)
		isActive = !ShowHelp(false);

#if defined(__APPLE__) && defined(ES_GLES) && !defined(ES_USE_SDL3)
	const bool flightActive = isActive && !player.IsDead() && !player.GetPlanet() && GetUI().Top().get() == this;
	if(!flightActive)
		CancelMobileControls();
	else if(mobileWasActive)
		UpdateMobileControl();
	if(flightActive && !engine.IsPaused() && Preferences::Has("Tips disabled") == false)
	{
		const Uint32 now = SDL_GetTicks();
		if(!coachSteeringStarted)
		{
			coachSteeringStarted = now;
			coachMarks.Trigger(Mobile::CoachMark::STEERING, true);
		}
		for(const Mission &mission : player.Missions())
			if(mission.Destination() && mission.Destination()->GetSystem() == player.GetSystem())
				coachMarks.Trigger(Mobile::CoachMark::ARRIVAL, true, true);
		if(coachThrustSeen && now - coachSteeringStarted >= 10000)
			coachMarks.Trigger(Mobile::CoachMark::NAVIGATION, true);
	}
	mobileWasActive = flightActive;
#endif
	engine.Step(isActive);

	if(isActive && !engine.IsPaused())
		player.StepMissionTimers(GetUI());



	// Splice new events onto the eventQueue for (eventual) handling. No
	// other classes use Engine::Events() after Engine::Step() completes.
	eventQueue.splice(eventQueue.end(), engine.Events());
	// Handle as many ShipEvents as possible (stopping if no longer active
	// and updating the isActive flag).
	StepEvents(isActive);
#if defined(__APPLE__) && defined(ES_GLES) && !defined(ES_USE_SDL3)
	if(!isActive || GetUI().Top().get() != this)
		CancelMobileControls();
#endif

	if(isActive)
		engine.Go();
	else
		canDrag = false;
	canClick = isActive;
}



void MainPanel::Draw()
{
	glClear(GL_COLOR_BUFFER_BIT);

#if defined(__APPLE__) && defined(ES_GLES) && !defined(ES_USE_SDL3)
	// While landed, the planet panel owns the screen; drawing the flight
	// scene and HUD underneath only bleeds radar and status art around it.
	if(!player.GetPlanet())
		engine.Draw();
#else
	engine.Draw();
#endif

	if(isDragging)
	{
		if(canDrag)
		{
			bool validDrag = dragPoint.DistanceSquared(dragSource) > MINIMUM_DRAG_BOX_SIZE;
			const Color &dragColor = *GameData::Colors().Get(validDrag ? "drag select" : "drag select invalid");
			LineShader::Draw(dragSource, Point(dragSource.X(), dragPoint.Y()), .8f, dragColor);
			LineShader::Draw(Point(dragSource.X(), dragPoint.Y()), dragPoint, .8f, dragColor);
			LineShader::Draw(dragPoint, Point(dragPoint.X(), dragSource.Y()), .8f, dragColor);
			LineShader::Draw(Point(dragPoint.X(), dragSource.Y()), dragSource, .8f, dragColor);
		}
		else
			isDragging = false;
	}

#if defined(__APPLE__) && defined(ES_GLES) && !defined(ES_USE_SDL3)
	if(GetUI().IsTop(this) && !player.GetPlanet())
		DrawMobileControls();
#endif
}



// The planet panel calls this when it closes.
void MainPanel::OnCallback()
{
#if defined(__APPLE__) && defined(ES_GLES) && !defined(ES_USE_SDL3)
	if(player.Pilot()) { player.Pilot()->Conditions().Set("starward: has flown", 1); player.Pilot()->Save(); }
	coachMarks.Expire(Mobile::CoachMark::ARRIVAL);
	// The planet panel also calls back when the pilot dies. Only a live pilot
	// returning from that panel has completed a takeoff and starts a new flight.
	if(!player.IsDead())
		mobileUnarmedFeedback.Undocked();
#endif
	engine.Place();
	// Run one step of the simulation to fill in the new planet locations.
	engine.Go();
	engine.Wait();
	engine.Step(true);
	// Start the next step of the simulation because Step() above still
	// thinks the planet panel is up and therefore will not start it.
	engine.Go();
}



// The hail panel calls this when it closes.
void MainPanel::OnBribeCallback(const Government *bribed)
{
	engine.BreakTargeting(bribed);
}



bool MainPanel::AllowsFastForward() const noexcept
{
	return true;
}



Engine &MainPanel::GetEngine()
{
	return engine;
}



// Only override the ones you need; the default action is to return false.
bool MainPanel::KeyDown(SDL_Keycode key, Uint16 mod, const Command &command, bool isNewPress)
{
	if(player.IsDead())
		return true;

	if(command.Has(Command::MAP | Command::INFO | Command::MESSAGE_LOG | Command::HAIL | Command::HELP))
		show = command;
	else if(command.Has(Command::TURRET_TRACKING))
	{
		bool newValue = !Preferences::Has("Turrets focus fire");
		Preferences::Set("Turrets focus fire", newValue);
		Messages::Add(*GameData::Messages().Get(newValue ?
			"turret tracking focused" : "turret tracking opportunistic"));
	}
	else if(command.Has(Command::AMMO))
	{
		Preferences::ToggleAmmoUsage();
		Messages::Add(*GameData::Messages().Get(
			Preferences::Has("Escorts expend ammo") ? (Preferences::Has("Escorts use ammo frugally") ?
			"expend ammo frugally" : "expend ammo always") : "expend ammo never"));
	}
	else if((key == SDLK_MINUS || key == SDLK_KP_MINUS) && !command)
		Preferences::ZoomViewOut();
	else if((key == SDLK_PLUS || key == SDLK_KP_PLUS || key == SDLK_EQUALS) && !command)
		Preferences::ZoomViewIn();
	else if(key >= '0' && key <= '9' && !command)
		engine.SelectGroup(key - '0', mod & KMOD_SHIFT, mod & (KMOD_CTRL | KMOD_GUI));
	else
		return false;

	return true;
}



bool MainPanel::Click(int x, int y, MouseButton button, int clicks)
{
	switch(button)
	{
		case MouseButton::MIDDLE:
		case MouseButton::RIGHT:
			engine.RightOrMiddleClick(Point(x, y), button, clicks);
			return true;
		case MouseButton::LEFT:
			break;
		default:
			return false;
	}

	// Don't respond to clicks if another panel is active.
	if(!canClick)
		return true;


	// Only allow drags that start when clicking was possible.
	canDrag = true;

	dragSource = Point(x, y);
	dragPoint = dragSource;

	SDL_Keymod mod = SDL_GetModState();
	hasShift = (mod & KMOD_SHIFT);
	hasControl = (mod & KMOD_CTRL);

#if defined(__APPLE__) && defined(ES_GLES) && !defined(ES_USE_SDL3)
	mobileHostileAssist = false;
#endif
	engine.LeftClick(dragSource, hasShift, hasControl, clicks);

	return true;
}



bool MainPanel::Drag(double dx, double dy)
{

	if(!canDrag)
		return true;

	dragPoint += Point(dx, dy);
	isDragging = true;
	return true;
}



bool MainPanel::Release(int x, int y, MouseButton button)
{
	if(button != MouseButton::LEFT)
		return false;



	if(isDragging)
	{
		dragPoint = Point(x, y);
		if(dragPoint.DistanceSquared(dragSource) > MINIMUM_DRAG_BOX_SIZE)
			engine.ReleaseDrag(dragSource, dragPoint);

		isDragging = false;
	}

	return true;
}



#if defined(__APPLE__) && defined(ES_GLES) && !defined(ES_USE_SDL3)
namespace {
	struct MobileButton {
		Mobile::Role role;
		Rectangle box;
		const char *label;
	};

	array<MobileButton, 17> MobileButtons(const Ship *ship)
	{
		array<MobileButton, 17> result;
		const auto layout = Mobile::Canvas();
		const bool needsHelp = ship && (ship->IsDisabled() || !ship->JumpsRemaining());
		for(size_t i = 0; i < result.size(); ++i)
		{
			const auto &action = layout.buttons[i];
			const auto role = Mobile::FlightRole(action.role, needsHelp);
			result[i] = {role, Mobile::Rect(action.box), role == Mobile::Hail ? "Hail" : action.label};
		}
		return result;
	}

	Point MobileStick()
	{
		return Mobile::Rect(Mobile::Canvas().stick).Center();
	}

	Rectangle HowToFlyPauseButton()
	{
		return Mobile::Rect({(Screen::RawWidth() - 160.) * .5, Screen::RawHeight() * .5 - 24., 160., 44.});
	}

	double StickRadius()
	{
		return .5 * Mobile::Canvas().stick.w * Mobile::Units();
	}
}



void MainPanel::DrawMobileControls() const
{
	const auto &layout = Mobile::Canvas();
	if(mobileActionsOpen)
	{
		const auto item = Mobile::FlightMenuItem(layout.width, layout.height, 0);
		const double panelWidth = item.w * 3. + 16.;
		const double panelHeight = item.h * 4. + 24.;
		FillShader::Fill(Mobile::Rect({(layout.width - panelWidth) * .5, (layout.height - panelHeight) * .5,
			panelWidth, panelHeight}), Color(.03f, .07f, .12f, .92f));
	}
	for(const auto &button : MobileButtons(player.Flagship()))
	{
		if(!Mobile::ActionVisible(button.role, player.IsDead(), engine.IsPaused()))
			continue;
		Rectangle box = button.box;
		if(Mobile::IsFlightMenuAction(button.role))
		{
			if(!mobileActionsOpen)
				continue;
			box = Mobile::Rect(Mobile::FlightMenuItem(layout.width, layout.height, Mobile::FlightMenuIndex(button.role)));
		}
		else if(Mobile::IsCombatAction(button.role))
		{
			DrawMobileCombatButton(box, button.role, mobileControls.Held(button.role));
			continue;
		}
		else
			continue;
		const char *label = button.label;
		if(button.role == Mobile::Scheme)
			label = mobilePointSteering ? "Point" : "Stick";
		if(button.role == Mobile::Assist)
			label = mobileHostileAssist ? "Auto" : "Assist";
		if(button.role == Mobile::Fast)
			label = IsFastForwardFromTouch() ? "Fast" : "Normal";
		if(button.role == Mobile::Pause && engine.IsPaused())
			label = "Resume";
		DrawMobileMenuButton(box, button.role, label, mobileControls.Held(button.role)
			|| (button.role == Mobile::Assist && mobileHostileAssist)
			|| (button.role == Mobile::Pause && engine.IsPaused()));
	}
	const auto menuBox = Mobile::Rect(Mobile::FlightMenuButton(layout.width, layout.height));
	FillShader::Fill(menuBox, mobileActionsOpen ? Color(.12f, .52f, .68f, .88f) : Color(.08f, .12f, .18f, .78f));
	const Sprite *hamburger = SpriteSet::Get("ui/mobile/hamburger");
	if(hamburger && hamburger->Width() > 0.f && hamburger->Height() > 0.f)
	{
		const double scale = .70 * min(menuBox.Width(), menuBox.Height()) / max(hamburger->Width(), hamburger->Height());
		SpriteShader::Draw(hamburger, menuBox.Center() - Point(hamburger->Width() * scale, hamburger->Height() * scale) / 2., scale);
	}
	else
	{
		Mobile::StartupLog("missing mobile sprite ui/mobile/hamburger");
		Mobile::Trace("icon-miss name=ui/mobile/hamburger");
		DrawMobileButton(menuBox, "=", mobileActionsOpen);
	}
	if(engine.IsPaused())
		DrawMobileButton(HowToFlyPauseButton(), "How to Fly");
	if(!mobilePointSteering && !engine.IsPaused() && !player.IsDead())
	{
		RingShader::Draw(MobileStick(), StickRadius(), 2., 1., Color(.64f, .85f, .95f, .72f));
		RingShader::Draw(MobileStick(), 34. * Mobile::Units(), 1.2f, 1., Color(.52f, .74f, .83f, .54f));
	}
	auto coachTarget = player.Flagship() ? player.Flagship()->GetTargetShip() : shared_ptr<Ship>();
	const bool coachCombat = coachTarget && coachTarget->GetGovernment() && player.Flagship()
		&& coachTarget->GetGovernment()->IsEnemy(player.Flagship()->GetGovernment());
	if(coachMarks.Active() != Mobile::CoachMark::COUNT && !engine.IsPaused() && !player.IsDead() && !coachCombat)
	{
		const auto mark = coachMarks.Active();
		const auto &layout = Mobile::Canvas();
		Point anchor = mark == Mobile::CoachMark::STEERING ? MobileStick()
			: mark == Mobile::CoachMark::POINT_STEERING ? Mobile::Rect(Mobile::FlightLayout(layout.width, layout.height).buttons[6].box).Center()
			: mark == Mobile::CoachMark::ARRIVAL ? Mobile::Rect(Mobile::FlightLayout(layout.width, layout.height).buttons[3].box).Center()
			: Mobile::Rect(Mobile::FlightLayout(layout.width, layout.height).buttons[1].box).Center();
		Rectangle card = Rectangle::FromCorner(anchor + Point(-120., -104.), Point(240., 92.));
		FillShader::Fill(card, Color(.03f, .12f, .18f, .96f));
		const Font &font = FontSet::Get(14);
		font.Draw(Mobile::CoachMarkCopy[static_cast<size_t>(mark)], card.TopLeft() + Point(8., 8.), Color(.95f));
		font.Draw("Got it", card.BottomLeft() + Point(8., -20.), Color(.95f));
		if(!coachMarks.HasProgress()) font.Draw("Skip tips", card.BottomRight() + Point(-78., -20.), Color(.95f));
	}
}



bool MainPanel::MobileTouch(int64_t id, TouchPhase phase, const Point &point)
{
	if(phase == TouchPhase::DOWN)
	{
		if(!canClick || player.GetPlanet())
			return false;
		const auto &layout = Mobile::Canvas();
		if(Mobile::Rect(Mobile::FlightMenuButton(layout.width, layout.height)).Contains(point))
		{
			const bool open = !mobileActionsOpen;
			CancelMobileControls();
			mobileActionsOpen = open;
			Mobile::Trace(open ? "menu-grid open" : "menu-grid close");
			return true;
		}
		if(coachMarks.Active() != Mobile::CoachMark::COUNT)
		{
			const bool skip = !coachMarks.HasProgress() && point.X() > Mobile::Canvas().width - 100. && point.Y() > Mobile::Canvas().height - 60.;
			if(skip) coachMarks.Skip(); else coachMarks.Dismiss();
			coachMarks.SaveSeen(player.Pilot()->Conditions(), [this] { player.Pilot()->Save(); });
			return true;
		}
		if(engine.IsPaused() && HowToFlyPauseButton().Contains(point))
		{
			CancelMobileControls();
			GetUI().Push(new HowToFlyPanel(mobilePointSteering, true));
			return true;
		}
		for(const auto &button : MobileButtons(player.Flagship()))
		{
			if(!Mobile::ActionVisible(button.role, player.IsDead(), engine.IsPaused()))
				continue;
			Rectangle box = button.box;
			if(Mobile::IsFlightMenuAction(button.role))
			{
				if(!mobileActionsOpen)
					continue;
				box = Mobile::Rect(Mobile::FlightMenuItem(layout.width, layout.height, Mobile::FlightMenuIndex(button.role)));
			}
			else if(!Mobile::IsCombatAction(button.role))
				continue;
			if(box.Contains(point))
			{
				Mobile::Trace(string("button role=") + button.label + " icon=" + Mobile::IconName(button.role)
					+ " action=" + button.label);
				if(Mobile::IsFlightMenuAction(button.role))
					mobileActionsOpen = false;
				if(button.role == Mobile::Menu || button.role == Mobile::Map || button.role == Mobile::Hail)
				{
					CancelMobileControls();
					if(button.role == Mobile::Menu)
						RequestMobileMenu();
					else
						show = button.role == Mobile::Hail ? Command::HAIL : Command::MAP;
					return true;
				}
				if(button.role == Mobile::Jump)
				{
					mobileJumpShip = player.Flagship();
					mobileJumpSystem = player.GetSystem();
					mobileJumpRoute = player.TravelPlan();
				}
				const bool alreadyHeld = mobileControls.Held(button.role);
				const bool accepted = mobileControls.Down(id, button.role, point.X(), point.Y());
				if(accepted && !alreadyHeld && (button.role == Mobile::Primary || button.role == Mobile::Secondary))
				{
					const Ship *ship = player.Flagship();
					bool hasCommandWeapon = false;
					bool antiMissile = false;
					if(ship)
						for(const Hardpoint &hardpoint : ship->Weapons())
						{
							const Weapon *weapon = hardpoint.GetWeapon();
							if(!weapon)
								continue;
							// AI uses icon-less weapons for PRIMARY and icon-bearing
							// weapons for SECONDARY command firing.
							antiMissile |= weapon->AntiMissile() > 0;
							const bool secondaryWeapon = weapon->Icon() != nullptr;
							if(Mobile::CanCommandFire(true, secondaryWeapon, hardpoint.IsSpecial(),
								button.role == Mobile::Secondary))
							{
								hasCommandWeapon = true;
								break;
							}
						}
					mobileUnarmedFeedback.Begin(button.role == Mobile::Primary
						? Mobile::UnarmedHoldFeedback::Action::PRIMARY
						: Mobile::UnarmedHoldFeedback::Action::SECONDARY, SDL_GetTicks(), hasCommandWeapon, antiMissile);
				}
				return true;
			}
		}
		if(mobileActionsOpen)
		{
			mobileActionsOpen = false;
			return true;
		}

		if(player.IsDead())
			return true;
		// The full paused instruments use the same selection path as a world tap.
		if(engine.IsPaused())
			return false;
		if(mobilePointSteering)
		{
			if(!pointContact && !mobileControls.Held(Mobile::Steering))
			{
				pointContact = id;
				pointStart = SDL_GetTicks();
				pointOrigin = point;
			}
			return true;
		}
		if(point.Distance(MobileStick()) <= StickRadius())
		{
			mobileControls.Down(id, Mobile::Steering, point.X(), point.Y());
			return true;
		}
		return false;
	}

	if(id == pointContact)
	{
		if(Mobile::PointSteer(SDL_GetTicks() - pointStart, point.Distance(pointOrigin) * Screen::Zoom() / 100.))
		{
			mobileControls.Down(id, Mobile::Steering, point.X(), point.Y());
			pointContact = 0;
		}
		else if(phase == TouchPhase::UP)
		{
			pointContact = 0;
			mobileHostileAssist = false;
			engine.LeftClick(point, false, false, 1);
		}
	}
	bool inside = false;
	for(const auto &button : MobileButtons(player.Flagship()))
		if(button.role == mobileControls.Role(id) && button.box.Contains(point))
			inside = true;
	mobileControls.Move(id, point.X(), point.Y(), inside);
	if(phase == TouchPhase::UP)
	{
		const int role = mobileControls.Role(id);
		mobileControls.Up(id);
		if(role == Mobile::Primary && !mobileControls.Held(Mobile::Primary))
			mobileUnarmedFeedback.End(Mobile::UnarmedHoldFeedback::Action::PRIMARY);
		else if(role == Mobile::Secondary && !mobileControls.Held(Mobile::Secondary))
			mobileUnarmedFeedback.End(Mobile::UnarmedHoldFeedback::Action::SECONDARY);
	}
	return true;
}



void MainPanel::CancelMobileControls()
{
	mobileControls.Cancel();
	mobileUnarmedFeedback.Cancel();
	pointContact = 0;
	mobileHostileAssist = false;
	mobileWasActive = false;
	mobileActionsOpen = false;
	mobileJumpShip = nullptr;
	mobileJumpSystem = nullptr;
	mobileJumpRoute.clear();
	isDragging = false;
	canDrag = false;
}



void MainPanel::UpdateMobileControl()
{
	const Uint32 now = SDL_GetTicks();
	if(mobileUnarmedFeedback.Update(Mobile::UnarmedHoldFeedback::Action::PRIMARY, now,
		mobileControls.Held(Mobile::Primary)))
		Messages::Add({mobileUnarmedFeedback.PrimaryMessage(),
			GameData::MessageCategories().Get(Mobile::FeedbackMessageCategory)});
	if(mobileUnarmedFeedback.Update(Mobile::UnarmedHoldFeedback::Action::SECONDARY, now,
		mobileControls.Held(Mobile::Secondary)))
		Messages::Add({mobileUnarmedFeedback.SecondaryMessage(),
			GameData::MessageCategories().Get(Mobile::FeedbackMessageCategory)});
	if(pointContact && Mobile::PointSteer(SDL_GetTicks() - pointStart, 0.))
	{
		mobileControls.Down(pointContact, Mobile::Steering, pointOrigin.X(), pointOrigin.Y());
		pointContact = 0;
	}
	bool reset = false;
	mobileControls.Step([&](const Mobile::Contact &contact) {
		switch(contact.role)
		{
			case Mobile::Thrust: coachThrustSeen = true; engine.GiveCommand(Command::FORWARD); break;
			case Mobile::Reverse: engine.GiveCommand(Command::BACK); break;
			case Mobile::Boost: engine.GiveCommand(Command::AFTERBURNER | Command::FORWARD); break;
			case Mobile::Primary: engine.GiveCommand(Command::PRIMARY | Command::AUTOSTEER); break;
			case Mobile::Secondary: engine.GiveCommand(Command::SECONDARY); break;
			case Mobile::Nearest: engine.GiveCommand(Command::NEAREST); break;
			case Mobile::Steering:
			{
				// Point steering adapted from Rian Shelley’s endless-mobile
				// TouchScreen steering rule under GPL-3.0-or-later.
				const Point direction = Point(contact.x, contact.y) - (mobilePointSteering ? Point() : MobileStick());
				if(direction.Length() > 6. && player.Flagship())
				{
					Command cmd;
					const double degrees = (player.Flagship()->Facing() - Angle(direction)).Degrees();
					if(degrees < -2.)
						cmd.Set(Command::RIGHT);
					else if(degrees > 2.)
						cmd.Set(Command::LEFT);
					if(mobilePointSteering ? abs(degrees) < 25. : direction.Length() > 34. * 100. / Screen::Zoom())
						cmd.Set(Command::FORWARD);
					engine.GiveCommand(cmd);
				}
				break;
			}
			case Mobile::Jump:
			{
				const Ship *ship = player.Flagship();
				const System *next = mobileJumpRoute.empty() ? nullptr : mobileJumpRoute.back();
				if(next && ship && ship == mobileJumpShip && player.GetSystem() == mobileJumpSystem
					&& player.TravelPlan() == mobileJumpRoute && ship->JumpNavigation().CanJump(player.GetSystem(), next)
					&& ship->JumpNavigation().JumpFuel(next) > 0. && ship->FuelLevel() >= ship->JumpNavigation().JumpFuel(next))
				{
					engine.GiveCommand(Command::JUMP);
					Messages::Add({"Jump requested. Stop cancels autopilot.",
						GameData::MessageCategories().Get(Mobile::FeedbackMessageCategory)});
				}
				else
					Messages::Add({"Check your route and fuel on Map.", GameData::MessageCategories().Get("high")});
				mobileJumpShip = nullptr;
				mobileJumpRoute.clear();
				break;
			}
			case Mobile::Land: engine.GiveCommand(Command::LAND); break;
			case Mobile::Pause: engine.TogglePause(); reset = true; break;
			case Mobile::Scheme:
				mobilePointSteering = !mobilePointSteering;
				if(mobilePointSteering && Preferences::Has("Tips disabled") == false)
					coachMarks.Trigger(Mobile::CoachMark::POINT_STEERING, true);
				reset = true;
				Messages::Add({mobilePointSteering ? "Hold or drag to steer. Tap to target." : "Drag the stick to steer.",
					GameData::MessageCategories().Get(Mobile::FeedbackMessageCategory)});
				break;
			case Mobile::Assist: mobileHostileAssist = !mobileHostileAssist; break;
			case Mobile::NextWeapon: engine.GiveCommand(Command::SELECT); break;
			case Mobile::DeployRecall: engine.GiveCommand(Command::DEPLOY); break;
			case Mobile::Stop: engine.GiveCommand(Command::STOP); reset = true; break;
			case Mobile::Fast:
				ToggleFastForwardFromTouch();
				break;
		}
	});
	if(reset)
		CancelMobileControls();
	if(mobileHostileAssist && player.Flagship() && !engine.IsPaused())
	{
		const Ship &ship = *player.Flagship();
		auto target = ship.GetTargetShip();
		if(target && target->GetGovernment() && ship.GetGovernment()
			&& Mobile::AssistCanFire(target->GetGovernment()->IsEnemy(ship.GetGovernment()),
			target->GetSystem() == ship.GetSystem(), target->IsTargetable(), target->IsDisabled(), target->IsYours()))
			engine.GiveCommand(Command::MOBILE_ASSIST);
		else
			engine.GiveCommand(Command::NEAREST);
	}
}
#endif



bool MainPanel::Scroll(double dx, double dy)
{
	if(dy < 0)
		Preferences::ZoomViewOut();
	else if(dy > 0)
		Preferences::ZoomViewIn();
	else
		return false;

	return true;
}



void MainPanel::ShowScanDialog(const ShipEvent &event)
{
	const shared_ptr<Ship> &target = event.Target();
	string name = target->DisplayModelName();
	if(!target->GivenName().empty())
		name += " \"" + target->GivenName() + "\"";

	ostringstream out;
	if(event.Type() & ShipEvent::SCAN_CARGO)
	{
		bool first = true;
		for(const auto &[commodity, count] : target->Cargo().Commodities())
			if(count)
			{
				if(first)
					out << "This " + name + " is carrying:\n";
				first = false;

				out << "\t" << Format::CargoString(count, commodity) << "\n";
			}
		for(const auto &[outfit, count] : target->Cargo().Outfits())
			if(count)
			{
				if(first)
					out << "This " + name + " is carrying:\n";
				first = false;

				out << "\t";
				if(outfit->Get("installable") < 0.)
				{
					int tons = ceil(count * outfit->Mass());
					out << Format::CargoString(tons, Format::LowerCase(outfit->PluralName())) << "\n";
				}
				else
					out << count << " " << (count == 1 ? outfit->DisplayName() : outfit->PluralName()) << "\n";
			}
		if(first)
			out << "This " + name + " is not carrying any cargo.\n";
	}
	if((event.Type() & ShipEvent::SCAN_OUTFITS) && target->Inscrutable())
		out << "Your scanners cannot make any sense of the interior of the " + name + ".";
	else if(event.Type() & ShipEvent::SCAN_OUTFITS)
	{
		if(!target->Outfits().empty())
			out << "This " + name + " is equipped with:\n";
		else
			out << "This " + name + " is not equipped with any outfits.\n";

		// Split target->Outfits() into categories, then iterate over them in order.
		vector<string> categories;
		for(const auto &category : GameData::GetCategory(CategoryType::OUTFIT))
			categories.push_back(category.Name());
		auto comparator = ByGivenOrder<string>(categories);
		map<string, map<const string, int>, ByGivenOrder<string>> outfitsByCategory(comparator);
		for(const auto &[outfit, count] : target->Outfits())
		{
			string outfitNameForDisplay = (count == 1 ? outfit->DisplayName() : outfit->PluralName());
			if(outfit->IsDefined() && !outfit->Category().empty() && !outfitNameForDisplay.empty())
				outfitsByCategory[outfit->Category()].emplace(std::move(outfitNameForDisplay), count);
		}
		for(const auto &[category, outfits] : outfitsByCategory)
		{
			if(outfits.empty())
				continue;

			// Print the category's name and outfits in it.
			out << "\t" << (category.empty() ? "Unknown" : category) << "\n";
			for(const auto &[outfit, count] : outfits)
				if(!outfit.empty() && count > 0)
					out << "\t\t" << count << " " << outfit << "\n";
		}

		map<string, int> count;
		for(const Ship::Bay &bay : target->Bays())
			if(bay.ship)
			{
				int &value = count[bay.ship->DisplayModelName()];
				if(value)
				{
					// If the name and the plural name are the same string, just
					// update the count. Otherwise, clear the count for the
					// singular name and set it for the plural.
					int &pluralValue = count[bay.ship->PluralModelName()];
					if(!pluralValue)
					{
						value = -1;
						pluralValue = 1;
					}
					++pluralValue;
				}
				else
					++value;
			}
		if(!count.empty())
		{
			out << "This " + name + " is carrying:\n";
			for(const auto &[shipName, count] : count)
				if(count > 0)
					out << "\t" << count << " " << shipName << "\n";
		}
	}
	GetUI().Push(DialogPanel::Info(out.str()));
}



bool MainPanel::ShowHailPanel()
{
	// An exploding ship cannot communicate.
	const Ship *flagship = player.Flagship();
	if(!flagship || flagship->IsDestroyed())
		return false;

	// Player cannot hail while landing / departing.
	if(flagship->Zoom() < 1.)
		return false;

	shared_ptr<Ship> target = flagship->GetTargetShip();
	if((SDL_GetModState() & KMOD_SHIFT) && flagship->GetTargetStellar())
		target.reset();

	if(flagship->IsEnteringHyperspace())
		Messages::Add(*GameData::Messages().Get("cannot hail while jumping"));
	else if(flagship->IsCloaked() && !flagship->CanCommunicateWhileCloaked())
		Messages::Add(*GameData::Messages().Get("cannot hail while cloaked"));
	else if(target)
	{
		// If the target is out of system, always report a generic response
		// because the player has no way of telling if it's presently jumping or
		// not. If it's in system and jumping, report that.
		if(target->Zoom() < 1. || target->IsDestroyed() || target->GetSystem() != player.GetSystem()
				|| target->IsCloaked())
			Messages::Add({"Unable to hail target " + target->Noun() + ".", GameData::MessageCategories().Get("high")});
		else if(target->IsEnteringHyperspace())
			Messages::Add({"Unable to send hail: " + target->Noun() + " is entering hyperspace.",
				GameData::MessageCategories().Get("high")});
		else
		{
			GetUI().Push(new HailPanel(player, target,
				[&](const Government *bribed) { MainPanel::OnBribeCallback(bribed); }));
			return true;
		}
	}
	else if(flagship->GetTargetStellar())
	{
		const Planet *planet = flagship->GetTargetStellar()->GetPlanet();
		if(!planet)
			Messages::Add(*GameData::Messages().Get("cannot hail"));
		else if(planet->IsWormhole())
			Messages::Add(*GameData::Messages().Get("wormhole hail"));
		else if(planet->IsInhabited())
		{
			GetUI().Push(new HailPanel(player, flagship->GetTargetStellar()));
			return true;
		}
		else
			Messages::Add({"Unable to send hail: " + planet->Noun() + " is not inhabited.",
				GameData::MessageCategories().Get("high")});
	}
	else
		Messages::Add(*GameData::Messages().Get("cannot hail without target"));

	return false;
}



bool MainPanel::ShowHelp(bool force)
{
	const Ship *flagship = player.Flagship();
	if(!flagship)
		return false;

	vector<string> forced;
#if defined(__APPLE__) && defined(ES_GLES) && !defined(ES_USE_SDL3)
	const string deathHelp = "recovery mobile";
	const string disabledHelp = "disabled mobile";
	const string strandedHelp = "stranded mobile";
	const string escortHelp = "escorts mobile";
#else
	const string deathHelp = "dead";
	const string disabledHelp = "disabled";
	const string strandedHelp = "stranded";
	const string escortHelp = "multiple ship controls";
#endif
	// Check if any help messages should be shown.
	if(Preferences::Has("Control ship with mouse"))
	{
		if(force)
			forced.push_back("control ship with mouse");
		else if(DoHelp("control ship with mouse"))
			return true;
	}
	if(flagship->IsTargetable())
	{
#if defined(__APPLE__) && defined(ES_GLES)
		const string navigationHelp = "navigation mobile";
#else
		const string navigationHelp = "navigation";
#endif
		if(force)
			forced.push_back(navigationHelp);
		else if(DoHelp(navigationHelp))
			return true;
	}
	if(flagship->IsDestroyed())
	{
		if(force)
			forced.push_back(deathHelp);
		else if(DoHelp(deathHelp))
			return true;
	}
	else if(flagship->IsDisabled())
	{
		if(force)
			forced.push_back(disabledHelp);
		else if(DoHelp(disabledHelp))
			return true;
	}
	bool canRefuel = player.GetSystem()->HasFuelFor(*flagship);
	if(!flagship->IsHyperspacing() && !flagship->JumpsRemaining() && !canRefuel)
	{
		if(force)
			forced.push_back(strandedHelp);
		else if(DoHelp(strandedHelp))
			return true;
	}
	shared_ptr<Ship> target = flagship->GetTargetShip();
	if(target && target->IsDisabled() && target->GetGovernment() && !target->GetGovernment()->IsEnemy())
	{
		if(force)
			forced.push_back("friendly disabled");
		else if(DoHelp("friendly disabled"))
			return true;
	}
	if(player.Ships().size() > 1)
	{
		if(force)
			forced.push_back(escortHelp);
		else if(DoHelp(escortHelp))
			return true;
	}
#if !defined(__APPLE__) || !defined(ES_GLES) || defined(ES_USE_SDL3)
	// The desktop harvest tutorial requires a command with no touch binding.
	if(flagship->IsTargetable() && player.Ships().size() > 1)
	{
		if(force)
			forced.push_back("fleet harvest tutorial");
		else if(DoHelp("fleet harvest tutorial"))
			return true;
	}
#endif
	if(flagship->IsTargetable() && flagship->AsteroidScanPower() && player.Ships().size() > 1)
	{
		// Different order of these messages is intentional,
		// because we're displaying the forced messages in reverse order.
		if(force)
		{
			forced.push_back("fleet asteroid mining");
			forced.push_back("fleet asteroid mining shortcuts");
		}
		else if(DoHelp("fleet asteroid mining shortcuts") && DoHelp("fleet asteroid mining"))
			return true;
	}
	if(player.DisplayCarrierHelp())
	{
		if(force)
			forced.push_back("try out fighters transfer cargo");
		else if(DoHelp("try out fighters transfer cargo"))
			return true;
	}
	if(Preferences::Has("Fighters transfer cargo"))
	{
		if(force)
			forced.push_back("fighters transfer cargo");
		else if(DoHelp("fighters transfer cargo"))
			return true;
	}
	if(!flagship->IsHyperspacing() && flagship->Position().Length() > 10000.
			&& player.GetDate() <= player.StartData().GetDate() + 4)
	{
		++lostness;
		int count = 1 + lostness / 3600;
		if(count > lostCount && count <= 7)
		{
			string message = "lost 1";
			message.back() += lostCount;
			++lostCount;
			if(force)
				forced.push_back(message);
			else if(DoHelp(message))
				return true;
		}
	}

	if(!force || forced.empty())
		return false;

	bool hasValidHelp = false;
	// Reverse-iterate so that the player will see the basic messages first.
	for(auto it = forced.rbegin(); it != forced.rend(); ++it)
		hasValidHelp |= DoHelp(*it, true);
	return hasValidHelp;
}



// Handle ShipEvents from this and previous Engine::Step calls. Start with the
// oldest and then process events until any create a new UI element.
void MainPanel::StepEvents(bool &isActive)
{
	while(isActive && !eventQueue.empty())
	{
		const ShipEvent &event = eventQueue.front();
		const Government *actor = event.ActorGovernment();

		// Pass this event to the player, to update conditions and make
		// any new UI elements (e.g. an "on enter" dialog) from their
		// active missions.
		if(!handledFront)
			player.HandleEvent(event, GetUI());
		handledFront = true;
		isActive = (GetUI().Top().get() == this);

		// If we can't safely display a new UI element (i.e. an active
		// mission created a UI element), then stop processing events
		// until the current Conversation or Dialog is resolved. This
		// will keep the current event in the queue, so we can still
		// check it for various special cases involving the player.
		if(!isActive)
			break;

		// Handle boarding events.
		// 1. Boarding an NPC may "complete" it (i.e. "npc board"). Any UI element that
		// completion created has now closed, possibly destroying the event target.
		// 2. Boarding an NPC may create a mission (e.g. it thanks you for the repair/refuel,
		// asks you to complete a quest, bribes you into leaving it alone, or silently spawns
		// hostile ships). If boarding creates a mission with an "on offer" conversation, the
		// ConversationPanel will only let the player plunder a hostile NPC if the mission is
		// declined or deferred - an "accept" is assumed to have bought the NPC its life.
		// 3. Boarding a hostile NPC that does not display a mission UI element will display
		// the BoardingPanel, allowing the player to plunder it.
		const Ship *flagship = player.Flagship();
		if((event.Type() & (ShipEvent::BOARD | ShipEvent::ASSIST)) && actor->IsPlayer()
				&& !event.Target()->IsDestroyed() && flagship && event.Actor().get() == flagship)
		{
			auto boardedShip = event.Target();
			Mission *mission = player.BoardingMission(boardedShip);
			if(mission && mission->HasSpace(*flagship))
				mission->Do(Mission::OFFER, player, &GetUI(), boardedShip);
			else if(mission)
				player.HandleBlockedMissions((event.Type() & ShipEvent::BOARD) ? Mission::BOARDING : Mission::ASSISTING,
					GetUI());
			// Determine if a Dialog or ConversationPanel is being drawn next frame.
			isActive = (GetUI().Top().get() == this);

			// Confirm that this event's target is not destroyed and still an
			// enemy before showing the BoardingPanel (as a mission NPC's
			// completion conversation may have allowed it to be destroyed or
			// captured).
			// TODO: This BoardingPanel should not be displayed if a mission NPC
			// completion conversation creates a BoardingPanel for it, or if the
			// NPC completion conversation ends via `accept,` even if the ship is
			// still hostile.
			if(isActive && (event.Type() == ShipEvent::BOARD) && !boardedShip->IsDestroyed()
					&& boardedShip->GetGovernment()->IsEnemy())
			{
				// Either no mission activated, or the one that did was "silent."
				GetUI().Push(new BoardingPanel(player, boardedShip));
				isActive = false;
			}
		}

		// Handle scan events of or by the player.
		if(event.Type() & (ShipEvent::SCAN_CARGO | ShipEvent::SCAN_OUTFITS))
		{
			if(actor->IsPlayer())
			{
				ShowScanDialog(event);
				isActive = false;
			}
			else if(event.TargetGovernment() && event.TargetGovernment()->IsPlayer())
			{
				string message = actor->Fine(player, event.Type(), &*event.Target()).second;
				if(!message.empty())
				{
					GetUI().Push(DialogPanel::Info(message));
					isActive = false;
				}
			}
		}

		// Handle jump events from the player's flagship. This means we should check
		// for entering missions that can be offered.
		if((event.Type() & ShipEvent::JUMP) && flagship && event.Actor().get() == flagship)
			player.CreateEnteringMissions();

		// Remove the fully-handled event.
		eventQueue.pop_front();
		handledFront = false;
	}
}
