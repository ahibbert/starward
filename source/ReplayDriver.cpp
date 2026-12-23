/*
Copyright (c) 2026 by Aydin Sareff-Hibbert

Endless Sky is free software: you can redistribute it and/or modify it under the
terms of the GNU General Public License as published by the Free Software
Foundation, either version 3 of the License, or (at your option) any later version.
*/
#include "ReplayDriver.h"

#ifdef STARWARD_REPLAY_TOOLS

#include "Files.h"
#include "Logger.h"
#include "Panel.h"
#include "Screen.h"
#include "UI.h"

#include <algorithm>
#include <cctype>
#include <sstream>

using namespace std;

ReplayDriver::ReplayDriver()
	: started(chrono::steady_clock::now()), configPath(Files::Config() / "replay-script.txt")
{
	if(!filesystem::exists(configPath))
		return;

	log.open(Files::Config() / "replay-log.txt", ios::app);
	if(!log)
		return;
	Log("session-start script=" + configPath.filename().string());

	ifstream input(configPath);
	string line;
	size_t lineNumber = 0;
	while(getline(input, line))
	{
		++lineNumber;
		istringstream fields(line);
		string first;
		if(!(fields >> first) || first.starts_with('#'))
			continue;
		try
		{
			if(first != "at")
				throw runtime_error("expected 'at'");
			long long milliseconds;
			string operation;
			if(!(fields >> milliseconds >> operation) || milliseconds < 0)
				throw runtime_error("expected nonnegative time and operation");
			auto at = chrono::milliseconds(milliseconds);
			string remainder;
			getline(fields, remainder);
			istringstream args(remainder);
			auto fingerId = [&args]() -> SDL_FingerID
			{
				long long id = 1;
				if(args >> id)
				{
					if(id < 1)
						throw runtime_error("finger_id must be positive");
				}
				else if(!args.eof())
					throw runtime_error("finger_id must be an integer");
				return static_cast<SDL_FingerID>(id);
			};
			auto requireEnd = [&args]()
			{
				string extra;
				if(args >> extra)
					throw runtime_error("unexpected extra field: " + extra);
			};
			if(operation == "tap")
			{
				double x, y;
				long long hold = 90;
				if(!(args >> x >> y) || x < 0. || x > 1. || y < 0. || y > 1.)
					throw runtime_error("tap requires normalized x/y in [0,1]");
				if(args >> hold)
				{
					if(hold < 1)
						throw runtime_error("tap hold_ms must be positive");
				}
				else if(!args.eof())
					throw runtime_error("tap hold_ms must be an integer");
				SDL_FingerID id = fingerId();
				requireEnd();
				SDL_Event down{};
				down.type = SDL_FINGERDOWN;
				down.tfinger.touchId = 1;
				down.tfinger.fingerId = id;
				down.tfinger.x = static_cast<float>(x);
				down.tfinger.y = static_cast<float>(y);
				Schedule(down, at, "at " + to_string(milliseconds) + " tap " + to_string(x) + " " + to_string(y));
				SDL_Event up = down;
				up.type = SDL_FINGERUP;
				Schedule(up, at + chrono::milliseconds(hold), "tap release");
			}
			else if(operation == "down" || operation == "move")
			{
				double x, y;
				if(!(args >> x >> y) || x < 0. || x > 1. || y < 0. || y > 1.)
					throw runtime_error(operation + " requires normalized x/y in [0,1]");
				SDL_FingerID id = fingerId();
				requireEnd();
				SDL_Event event{};
				event.type = operation == "down" ? SDL_FINGERDOWN : SDL_FINGERMOTION;
				event.tfinger.touchId = 1;
				event.tfinger.fingerId = id;
				event.tfinger.x = static_cast<float>(x);
				event.tfinger.y = static_cast<float>(y);
				fingerPositions[id] = {event.tfinger.x, event.tfinger.y};
				Schedule(event, at, line);
			}
			else if(operation == "up")
			{
				SDL_FingerID id = fingerId();
				requireEnd();
				auto position = fingerPositions.find(id);
				if(position == fingerPositions.end())
					throw runtime_error("up requires a preceding down for this finger_id");
				SDL_Event event{};
				event.type = SDL_FINGERUP;
				event.tfinger.touchId = 1;
				event.tfinger.fingerId = id;
				event.tfinger.x = position->second.first;
				event.tfinger.y = position->second.second;
				fingerPositions.erase(position);
				Schedule(event, at, line);
			}
			else if(operation == "key")
			{
				string keyName;
				getline(args >> ws, keyName);
				if(keyName.empty())
					throw runtime_error("key requires an SDL key name");
				SDL_Keycode key = SDL_GetKeyFromName(keyName.c_str());
				if(key == SDLK_UNKNOWN)
					throw runtime_error("unknown SDL key name: " + keyName);
				SDL_Event down{};
				down.type = SDL_KEYDOWN;
#ifdef ES_USE_SDL3
				down.key.key = key;
#else
				down.key.keysym.sym = key;
#endif
				Schedule(down, at, line + " (down)");
				SDL_Event up = down;
				up.type = SDL_KEYUP;
				Schedule(up, at + chrono::milliseconds(80), line + " (up)");
			}
			else if(operation == "mark")
			{
				string label;
				getline(args >> ws, label);
				if(label.empty())
					throw runtime_error("mark requires a label");
				commands.push_back({at, {}, "at " + to_string(milliseconds) + " mark " + label, true});
			}
			else
				throw runtime_error("unknown operation: " + operation);
		}
		catch(const exception &error)
		{
			Log("script-error line=" + to_string(lineNumber) + " detail=" + error.what());
		}
	}
	stable_sort(commands.begin(), commands.end(), [](const Scheduled &a, const Scheduled &b) { return a.at < b.at; });
	Log("script-loaded commands=" + to_string(commands.size()) + " clock=milliseconds-since-app-start");
}

void ReplayDriver::Schedule(SDL_Event event, chrono::milliseconds at, string description)
{
	commands.push_back({at, event, std::move(description), false});
}

void ReplayDriver::Advance()
{
	if(!log)
		return;
	auto elapsed = chrono::duration_cast<chrono::milliseconds>(chrono::steady_clock::now() - started);
	while(nextCommand < commands.size() && commands[nextCommand].at <= elapsed)
	{
		Scheduled &command = commands[nextCommand++];
		Log("command " + command.description);
		if(command.isMark)
			continue;
		SDL_Window *window = SDL_GetKeyboardFocus();
		if(!window)
			window = SDL_GetWindowFromID(1);
		if(window)
		{
			Uint32 windowId = SDL_GetWindowID(window);
			if(command.event.type == SDL_FINGERDOWN || command.event.type == SDL_FINGERMOTION
				|| command.event.type == SDL_FINGERUP)
				command.event.tfinger.windowID = windowId;
			else if(command.event.type == SDL_KEYDOWN || command.event.type == SDL_KEYUP)
				command.event.key.windowID = windowId;
		}
		if(SDL_PushEvent(&command.event) != 1)
			Log("push-failed type=" + to_string(command.event.type));
	}
}

void ReplayDriver::Observe(const SDL_Event &event, const UI &menuPanels, const UI &gamePanels)
{
	if(!log)
		return;
	if(event.type == SDL_APP_WILLENTERBACKGROUND || event.type == SDL_APP_DIDENTERFOREGROUND
		|| (event.type == SDL_WINDOWEVENT && (event.window.event == SDL_WINDOWEVENT_RESIZED
			|| event.window.event == SDL_WINDOWEVENT_SIZE_CHANGED)))
	{
		int width = 0, height = 0;
		if(SDL_Window *window = SDL_GetWindowFromID(event.window.windowID ? event.window.windowID : 1))
			SDL_GetWindowSize(window, &width, &height);
		Log("window-event type=" + to_string(event.type) + " window=" + to_string(width) + "x"
			+ to_string(height) + " logical=" + to_string(Screen::Width()) + "x" + to_string(Screen::Height()));
	}
	auto describe = [](const UI &ui)
	{
		const vector<shared_ptr<Panel>> &stack = ui.Stack();
		return "depth=" + to_string(stack.size()) + " top=" + (stack.empty()
			? string("none") : string(stack.back()->DiagnosticKind()));
	};
	string description = "menu{" + describe(menuPanels) + "} game{" + describe(gamePanels) + "}";
	if(description != previousStack)
	{
		Log("panel-stack " + description);
		previousStack = std::move(description);
	}
}

void ReplayDriver::Log(const string &message)
{
	if(!log)
		return;
	auto elapsed = chrono::duration_cast<chrono::milliseconds>(chrono::steady_clock::now() - started).count();
	log << "elapsed_ms=" << elapsed << ' ' << message << '\n';
	log.flush();
}

#endif
