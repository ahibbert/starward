/*
Copyright (c) 2026 by Aydin Sareff-Hibbert

Endless Sky is free software: you can redistribute it and/or modify it under the
terms of the GNU General Public License as published by the Free Software
Foundation, either version 3 of the License, or (at your option) any later version.
*/
#pragma once

#ifdef STARWARD_REPLAY_TOOLS

#include "SDL.h"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <map>
#include <optional>
#include <deque>
#include <string>
#include <utility>
#include <vector>

class UI;

// Optional device-side scripted input. Every input goes through SDL's queue.
class ReplayDriver final {
public:
	ReplayDriver();
	~ReplayDriver();
	static void ConfigureLaunch(int argc, char *const argv[]);
	static void RecordFixture(const std::string &state);
	bool HasScript() const;
	bool IsInterrupted() const;
	static bool IsRawMouseEvent(const SDL_Event &event);
	void Advance();
	void RecordFrameTime(std::chrono::steady_clock::duration elapsed);
	std::optional<size_t> Dequeued(const SDL_Event &event);
	void Delivered(size_t sequence, const std::string &target, const std::string &phase);
	void OwnerChanged(size_t downSequence);
	void Ignored(size_t sequence, const std::string &reason);
	void Observe(const SDL_Event &event, const UI &menuPanels, const UI &gamePanels);

private:
	struct Scheduled {
		std::chrono::milliseconds at{};
		SDL_Event event{};
		std::string description;
		size_t sequence = 0;
		bool isMark = false;
	};
	struct Pending {
		size_t sequence;
		SDL_Event event;
		bool dequeued = false;
	};

	void Log(const std::string &message);
	void Schedule(SDL_Event event, std::chrono::milliseconds at, std::string description);
	void MaybeComplete();
	void DrainStartupMouseMotion();

	std::chrono::steady_clock::time_point started;
	std::filesystem::path configPath;
	std::ofstream log;
	std::vector<Scheduled> commands;
	std::deque<Pending> pending;
	std::vector<bool> accounted;
	std::vector<double> frameTimesMs;
	std::map<SDL_FingerID, std::pair<float, float>> fingerPositions;
	size_t nextCommand = 0;
	SDL_TouchID replayTouch = 0;
	std::string runId;
	bool completionLogged = false;
	bool interrupted = false;
	bool scriptLoaded = false;
	bool profileLogged = false;
	std::string previousStack;
};

#endif
