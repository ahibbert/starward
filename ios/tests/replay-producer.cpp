// Test the real replay producer with the SDL2 event queue, without a device.
// The dispatch sink is synthetic. This test cannot certify a panel transition.
#include "ReplayDriver.h"
#include "Files.h"
#include "UI.h"
#include <array>
#include <iostream>
#include <filesystem>

int main(int argc, char **argv)
{
	if(argc < 5 || !std::filesystem::is_regular_file(std::filesystem::path(argv[2]) / "replay-script.txt"))
		return 2;
	const char *args[] = {argv[0], "--resources", argv[1], "--config", argv[2], nullptr};
	Files::Init(args);
	SDL_setenv("SDL_VIDEODRIVER", "dummy", 1);
	if(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS) != 0)
		return 3;
	SDL_Window *window = SDL_CreateWindow("Replay unit test", 0, 0, 832, 420, SDL_WINDOW_HIDDEN);
	if(!window || SDL_GetWindowID(window) == 0)
		return 6;
	ReplayDriver::ConfigureLaunch(argc, argv);
	SDL_Event startupMotion{};
	startupMotion.type = SDL_MOUSEMOTION;
	startupMotion.motion.windowID = SDL_GetWindowID(window);
	startupMotion.motion.which = 17;
	startupMotion.motion.state = SDL_BUTTON_LMASK;
	startupMotion.motion.x = 123;
	startupMotion.motion.y = 234;
	startupMotion.motion.xrel = 5;
	startupMotion.motion.yrel = -3;
	startupMotion.motion.timestamp = 9876;
	if(SDL_PushEvent(&startupMotion) != 1)
		return 7;
	SDL_Event startupClick{};
	startupClick.type = SDL_MOUSEBUTTONDOWN;
	startupClick.button.windowID = SDL_GetWindowID(window);
	startupClick.button.button = SDL_BUTTON_LEFT;
	if(SDL_PushEvent(&startupClick) != 1)
		return 8;
	ReplayDriver driver;
	SDL_Event retainedClick{};
	if(SDL_PeepEvents(&retainedClick, 1, SDL_PEEKEVENT, SDL_MOUSEBUTTONDOWN, SDL_MOUSEBUTTONDOWN) != 1
		|| retainedClick.button.button != SDL_BUTTON_LEFT)
		return 9;
	if(SDL_PeepEvents(&retainedClick, 1, SDL_GETEVENT, SDL_MOUSEBUTTONDOWN, SDL_MOUSEBUTTONDOWN) != 1)
		return 10;
	const bool injectActiveDesktopInput = std::string(argv[4]) == "external";
	if(injectActiveDesktopInput)
	{
		SDL_Event activeMotion = startupMotion;
		activeMotion.motion.timestamp = 9877;
		SDL_Event activeClick = startupClick;
		if(SDL_PushEvent(&activeMotion) != 1 || SDL_PushEvent(&activeClick) != 1)
			return 11;
	}
	const auto deadline = SDL_GetTicks() + 1800;
	int count = 0;
	int blocked = 0;
	int interruptedDequeues = 0;
	bool injectedLifecycle = false;
	UI menuPanels, gamePanels;
	while(SDL_GetTicks() < deadline)
	{
		const std::string mode(argv[4]);
		if(!injectedLifecycle && mode.starts_with("interrupt"))
		{
			SDL_Event background{};
			background.type = SDL_APP_WILLENTERBACKGROUND;
			SDL_Event foreground{};
			foreground.type = SDL_APP_DIDENTERFOREGROUND;
			if(SDL_PushEvent(&background) != 1
				|| (mode == "interrupt-due" && SDL_PushEvent(&foreground) != 1))
				return 12;
			injectedLifecycle = true;
		}
		driver.Advance();
		SDL_Event event{};
		while(SDL_PollEvent(&event))
		{
			if(event.type == SDL_APP_WILLENTERBACKGROUND || event.type == SDL_APP_DIDENTERFOREGROUND)
				driver.Observe(event, menuPanels, gamePanels);
			auto seq = driver.Dequeued(event);
			if(seq && driver.IsInterrupted())
			{
				++interruptedDequeues;
				continue;
			}
			if(driver.HasScript() && !seq && ReplayDriver::IsRawMouseEvent(event))
			{
				++blocked;
				continue;
			}
			if(!seq)
				continue;
			auto type = event.type;
			if(type != SDL_FINGERDOWN && type != SDL_FINGERUP && type != SDL_FINGERMOTION)
				return 4;
			driver.Delivered(*seq, "MobileTouch", type == SDL_FINGERDOWN ? "down" : type == SDL_FINGERUP ? "up" : "move");
			++count;
		}
		SDL_Delay(5);
	}
	SDL_DestroyWindow(window);
	SDL_Quit();
	std::cout << "SDL2 contacts=" << count << " blocked=" << blocked << " interrupted_dequeues="
		<< interruptedDequeues << " down=" << SDL_FINGERDOWN
		<< " motion=" << SDL_FINGERMOTION << " up=" << SDL_FINGERUP << std::endl;
	if(std::string(argv[4]) == "interrupt-due")
		return count == 0 && interruptedDequeues == 2 ? 0 : 5;
	if(std::string(argv[4]) == "interrupt-no-resume")
		return count == 0 && interruptedDequeues == 0 ? 0 : 5;
	if(std::string(argv[4]).starts_with("ordinary-"))
		return count == 0 && blocked == 0 ? 0 : 5;
	return count == std::stoi(argv[3]) && blocked == (injectActiveDesktopInput ? 2 : 0) ? 0 : 5;
}
