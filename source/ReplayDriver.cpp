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
#include <cstdint>
#include <iomanip>
#include <iterator>
#include <limits>
#include <map>
#include <sstream>
#include <string_view>

using namespace std;

namespace {
thread_local ReplayDriver *activeFixtureDriver = nullptr;
string explicitRunToken;
bool validExplicitRunToken = false;
chrono::steady_clock::time_point launchConfiguredAt{};

bool IsRunToken(const string &token)
{
	return token.size() == 32 && all_of(token.begin(), token.end(), [](unsigned char c) { return isxdigit(c); });
}

string ReplayPayload(const SDL_Event &event)
{
	if(event.type == SDL_FINGERDOWN || event.type == SDL_FINGERMOTION || event.type == SDL_FINGERUP)
		return "type=" + to_string(event.type) + " touch=" + to_string(event.tfinger.touchId)
			+ " window=" + to_string(event.tfinger.windowID) + " finger=" + to_string(event.tfinger.fingerId) + " x=" + to_string(event.tfinger.x)
			+ " y=" + to_string(event.tfinger.y);
	if(event.type == SDL_KEYDOWN || event.type == SDL_KEYUP)
	{
#ifdef ES_USE_SDL3
		return "type=" + to_string(event.type) + " window=" + to_string(event.key.windowID) + " key=" + to_string(event.key.key);
#else
		return "type=" + to_string(event.type) + " window=" + to_string(event.key.windowID) + " key=" + to_string(event.key.keysym.sym);
#endif
	}
	return "type=" + to_string(event.type);
}
}

ReplayDriver::ReplayDriver()
	: started(chrono::steady_clock::now()), configPath(Files::Config() / "replay-script.txt")
{
	if(!validExplicitRunToken)
		return;
	if(!filesystem::exists(configPath))
		return;
	ifstream runInput(Files::Config() / "replay-run-id.txt");
	if(!getline(runInput, runId) || !IsRunToken(runId) || runId != explicitRunToken)
		return;
	string extraRunId;
	if(runInput >> extraRunId)
		return;

	log.open(Files::Config() / "replay-log.txt", ios::app);
	if(!log)
		return;

	ifstream input(configPath, ios::binary);
	if(!input.is_open())
	{
		Log("session-start protocol=2 run=" + runId + " touch=0 script_hex=");
		Log("session-error script-open-failed");
		return;
	}
	string script((istreambuf_iterator<char>(input)), istreambuf_iterator<char>());
	if(input.bad())
	{
		Log("session-start protocol=2 run=" + runId + " touch=0 script_hex=");
		Log("session-error script-read-failed");
		return;
	}
	uint64_t token = 0;
	for(char c : runId)
		if(isxdigit(static_cast<unsigned char>(c)))
			token = (token << 4) ^ static_cast<uint64_t>(isdigit(static_cast<unsigned char>(c)) ? c - '0'
				: tolower(static_cast<unsigned char>(c)) - 'a' + 10);
	replayTouch = static_cast<SDL_TouchID>(-(static_cast<int64_t>(token & 0x3fffffffffffffffULL) + 1));
	string encoded;
	static constexpr char digits[] = "0123456789abcdef";
	for(unsigned char c : script)
	{
		encoded += digits[c >> 4];
		encoded += digits[c & 15];
	}
	Log("session-start protocol=2 run=" + runId + " touch=" + to_string(replayTouch) + " script_hex=" + encoded);
	Log("startup-load ms=" + to_string(chrono::duration_cast<chrono::milliseconds>(
		chrono::steady_clock::now() - launchConfiguredAt).count()));

	istringstream inputLines(script);
	string line;
	size_t lineNumber = 0;
	bool validScript = true;
	chrono::milliseconds lastInputAt{-1};
	map<SDL_FingerID, chrono::milliseconds> tapRelease;
	while(getline(inputLines, line))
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
			if(at < lastInputAt)
				throw runtime_error("schedule times must be nondecreasing");
			lastInputAt = at;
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
				down.tfinger.touchId = replayTouch;
				down.tfinger.fingerId = id;
				down.tfinger.x = static_cast<float>(x);
				down.tfinger.y = static_cast<float>(y);
				if(fingerPositions.contains(id) || at < tapRelease[id])
					throw runtime_error("overlapping tap");
				tapRelease[id] = at + chrono::milliseconds(hold);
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
				event.tfinger.touchId = replayTouch;
				event.tfinger.fingerId = id;
				event.tfinger.x = static_cast<float>(x);
				event.tfinger.y = static_cast<float>(y);
				if(operation == "move" && !fingerPositions.contains(id))
					throw runtime_error("move without down");
				if(operation == "down" && (fingerPositions.contains(id) || at < tapRelease[id]))
					throw runtime_error("overlapping down");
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
				event.tfinger.touchId = replayTouch;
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
				Schedule({}, at, "mark " + label);
				commands.back().isMark = true;
			}
			else
				throw runtime_error("unknown operation: " + operation);
		}
		catch(const exception &error)
		{
			validScript = false;
			Log("script-error line=" + to_string(lineNumber) + " detail=" + error.what());
		}
	}
	stable_sort(commands.begin(), commands.end(), [](const Scheduled &a, const Scheduled &b) { return a.at < b.at; });
	accounted.assign(commands.size(), false);
	for(size_t i = 0; i < commands.size(); ++i)
	{
		commands[i].sequence = i;
		const Scheduled &command = commands[i];
		if(command.isMark)
			Log("schedule seq=" + to_string(i) + " at=" + to_string(command.at.count())
				+ " type=mark label=" + command.description.substr(5));
		else
			Log("schedule seq=" + to_string(i) + " at=" + to_string(command.at.count()) + " "
				+ ReplayPayload(command.event));
	}
	Log("script-loaded commands=" + to_string(commands.size()) + " clock=milliseconds-since-app-start");
	scriptLoaded = true;
	if(validScript)
		activeFixtureDriver = this;
#ifndef ES_USE_SDL3
	DrainStartupMouseMotion();
#endif
}


void ReplayDriver::ConfigureLaunch(int argc, char *const argv[])
{
	launchConfiguredAt = chrono::steady_clock::now();
	explicitRunToken.clear();
	validExplicitRunToken = false;
	constexpr string_view prefix = "--starward-replay-run";
	int found = 0;
	string token;
	for(int i = 1; i < argc; ++i)
	{
		string_view arg(argv[i]);
		if(!arg.starts_with(prefix))
			continue;
		++found;
		if(arg.size() <= prefix.size() || arg[prefix.size()] != '=')
			continue;
		token = string(arg.substr(prefix.size() + 1));
	}
	if(found == 1 && IsRunToken(token))
	{
		explicitRunToken = std::move(token);
		validExplicitRunToken = true;
	}
}


ReplayDriver::~ReplayDriver()
{
	if(activeFixtureDriver == this)
		activeFixtureDriver = nullptr;
}


void ReplayDriver::RecordFixture(const string &state)
{
	if(activeFixtureDriver && activeFixtureDriver->scriptLoaded && !activeFixtureDriver->interrupted)
		activeFixtureDriver->Log("fixture-state run=" + activeFixtureDriver->runId + " " + state);
}


bool ReplayDriver::HasScript() const
{
	return scriptLoaded;
}


bool ReplayDriver::IsInterrupted() const
{
	return interrupted;
}


bool ReplayDriver::IsRawMouseEvent(const SDL_Event &event)
{
#ifdef ES_USE_SDL3
	return event.type == SDL_EVENT_MOUSE_BUTTON_DOWN || event.type == SDL_EVENT_MOUSE_BUTTON_UP
		|| event.type == SDL_EVENT_MOUSE_MOTION || event.type == SDL_EVENT_MOUSE_WHEEL;
#else
	return event.type == SDL_MOUSEBUTTONDOWN || event.type == SDL_MOUSEBUTTONUP
		|| event.type == SDL_MOUSEMOTION || event.type == SDL_MOUSEWHEEL;
#endif
}


void ReplayDriver::DrainStartupMouseMotion()
{
#ifndef ES_USE_SDL3
	SDL_PumpEvents();
	int count = 0;
	SDL_Event events[64];
	int drained;
	do
	{
		drained = SDL_PeepEvents(events, 64, SDL_GETEVENT, SDL_MOUSEMOTION, SDL_MOUSEMOTION);
		for(int i = 0; i < drained; ++i)
		{
			const SDL_MouseMotionEvent &motion = events[i].motion;
			Log("startup-motion window=" + to_string(motion.windowID) + " device=" + to_string(motion.which)
				+ " buttons=" + to_string(motion.state) + " x=" + to_string(motion.x) + " y=" + to_string(motion.y)
				+ " rel=" + to_string(motion.xrel) + "," + to_string(motion.yrel)
				+ " timestamp=" + to_string(motion.timestamp));
			++count;
		}
	} while(drained > 0);
	Log("startup-motion-drained count=" + to_string(count));
#endif
}

void ReplayDriver::Schedule(SDL_Event event, chrono::milliseconds at, string description)
{
	commands.push_back({at, event, std::move(description), 0, false});
}

void ReplayDriver::Advance()
{
	if(!log || interrupted)
		return;
	auto elapsed = chrono::duration_cast<chrono::milliseconds>(chrono::steady_clock::now() - started);
	while(nextCommand < commands.size() && commands[nextCommand].at <= elapsed)
	{
		Scheduled &command = commands[nextCommand++];
		if(command.isMark)
		{
			Log("mark seq=" + to_string(command.sequence));
			accounted[command.sequence] = true;
			continue;
		}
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
		{
			Log("push-failed seq=" + to_string(command.sequence) + " type=" + to_string(command.event.type));
			accounted[command.sequence] = true;
		}
		else
		{
			Log("push seq=" + to_string(command.sequence) + " " + ReplayPayload(command.event));
			pending.push_back({command.sequence, command.event, false});
		}
	}
	MaybeComplete();
}


optional<size_t> ReplayDriver::Dequeued(const SDL_Event &event)
{
	if(!log)
		return nullopt;
	if(event.type == SDL_APP_WILLENTERBACKGROUND || event.type == SDL_APP_DIDENTERBACKGROUND)
	{
		if(!interrupted)
		{
			interrupted = true;
			Log("session-error background-interrupted");
		}
		return nullopt;
	}
	for(Pending &item : pending)
	{
		if(item.dequeued || item.event.type != event.type)
			continue;
		bool matches = false;
		if(event.type == SDL_FINGERDOWN || event.type == SDL_FINGERMOTION || event.type == SDL_FINGERUP)
			matches = item.event.tfinger.touchId == event.tfinger.touchId && event.tfinger.touchId == replayTouch
				&& item.event.tfinger.windowID == event.tfinger.windowID
				&& item.event.tfinger.fingerId == event.tfinger.fingerId && item.event.tfinger.x == event.tfinger.x
				&& item.event.tfinger.y == event.tfinger.y;
		else if(event.type == SDL_KEYDOWN || event.type == SDL_KEYUP)
		{
#ifdef ES_USE_SDL3
			matches = item.event.key.windowID == event.key.windowID && item.event.key.key == event.key.key;
#else
			matches = item.event.key.windowID == event.key.windowID && item.event.key.keysym.sym == event.key.keysym.sym;
#endif
		}
		if(matches)
		{
			item.dequeued = true;
			Log("dequeue seq=" + to_string(item.sequence) + " " + ReplayPayload(event));
			if(interrupted)
				Log("cancelled-input seq=" + to_string(item.sequence));
			return item.sequence;
		}
	}
	if(event.type == SDL_FINGERDOWN || event.type == SDL_FINGERMOTION || event.type == SDL_FINGERUP)
		Log(event.tfinger.touchId == replayTouch ? "replay-unmatched " + ReplayPayload(event)
			: "external-input " + ReplayPayload(event));
	else if(event.type == SDL_KEYDOWN || event.type == SDL_KEYUP)
		Log("external-input " + ReplayPayload(event));
	else
	{
		bool external = false;
#ifdef ES_USE_SDL3
		external = event.type == SDL_EVENT_MOUSE_BUTTON_DOWN || event.type == SDL_EVENT_MOUSE_BUTTON_UP
			|| event.type == SDL_EVENT_MOUSE_MOTION || event.type == SDL_EVENT_MOUSE_WHEEL
			|| event.type == SDL_EVENT_TEXT_INPUT;
#else
		external = event.type == SDL_MOUSEBUTTONDOWN || event.type == SDL_MOUSEBUTTONUP
			|| event.type == SDL_MOUSEMOTION || event.type == SDL_MOUSEWHEEL || event.type == SDL_TEXTINPUT;
#endif
		if(external)
			Log("external-input " + ReplayPayload(event));
	}
	return nullopt;
}


void ReplayDriver::Delivered(size_t sequence, const string &target, const string &phase)
{
	if(sequence < accounted.size())
	{
		Log("dispatch seq=" + to_string(sequence) + " target=" + target + " phase=" + phase);
		accounted[sequence] = true;
		MaybeComplete();
	}
}



void ReplayDriver::OwnerChanged(size_t downSequence)
{
	if(log)
		Log("owner-change down=" + to_string(downSequence));
}


void ReplayDriver::Ignored(size_t sequence, const string &reason)
{
	if(sequence < accounted.size())
	{
		Log("ignored seq=" + to_string(sequence) + " reason=" + reason);
		accounted[sequence] = true;
		MaybeComplete();
	}
}


void ReplayDriver::MaybeComplete()
{
	if(!interrupted && !completionLogged && nextCommand == commands.size()
		&& all_of(accounted.begin(), accounted.end(), [](bool value) { return value; }))
	{
		Log("complete scheduled=" + to_string(commands.size()));
		completionLogged = true;
		if(!profileLogged && !frameTimesMs.empty())
		{
			vector<double> samples = frameTimesMs;
			sort(samples.begin(), samples.end());
			auto percentile = [&samples](size_t percent)
			{
				const size_t index = (percent * samples.size() + 99) / 100 - 1;
				return samples[min(index, samples.size() - 1)];
			};
			ostringstream profile;
			profile << fixed << setprecision(3) << "frame-profile frames=" << samples.size()
				<< " median_ms=" << percentile(50) << " p95_ms=" << percentile(95)
				<< " worst_ms=" << samples.back();
			Log(profile.str());
			profileLogged = true;
		}
	}
}



void ReplayDriver::RecordFrameTime(chrono::steady_clock::duration elapsed)
{
	if(log && scriptLoaded && !interrupted && !profileLogged)
		frameTimesMs.push_back(chrono::duration<double, milli>(elapsed).count());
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
