// Test the real replay producer with the SDL2 event queue, without a device.
// The dispatch sink is synthetic. This test cannot certify a panel transition.
#include "ReplayDriver.h"
#include "Files.h"
#include <array>
#include <iostream>
#include <filesystem>

int main(int argc, char **argv)
{
	if(argc != 4 || !std::filesystem::is_regular_file(std::filesystem::path(argv[2]) / "replay-script.txt"))
		return 2;
	const char *args[] = {argv[0], "--resources", argv[1], "--config", argv[2], nullptr};
	Files::Init(args);
	SDL_setenv("SDL_VIDEODRIVER", "dummy", 1);
	if(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS) != 0)
		return 3;
	SDL_Window *window = SDL_CreateWindow("Replay unit test", 0, 0, 832, 420, SDL_WINDOW_HIDDEN);
	if(!window || SDL_GetWindowID(window) == 0)
		return 6;
	ReplayDriver driver;
	const auto deadline = SDL_GetTicks() + 1800;
	int count = 0;
	while(SDL_GetTicks() < deadline)
	{
		driver.Advance();
		SDL_Event event{};
		while(SDL_PollEvent(&event))
		{
			auto seq = driver.Dequeued(event);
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
	std::cout << "SDL2 contacts=" << count << " down=" << SDL_FINGERDOWN << " motion=" << SDL_FINGERMOTION
		<< " up=" << SDL_FINGERUP << std::endl;
	return count == std::stoi(argv[3]) ? 0 : 5;
}
