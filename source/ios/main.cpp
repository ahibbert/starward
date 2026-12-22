/* main.cpp
Copyright (c) 2014 by Michael Zahniser

Endless Sky is free software: you can redistribute it and/or modify it under the
terms of the GNU General Public License, either version 3 of the License, or
(at your option) any later version.
*/
#include <SDL.h>
#include "../Application.h"

// SDL's UIScene delegate calls this single iOS entry point after scene creation.
extern "C" int SDL_main(int argc, char *argv[])
{
	return RunApplication(argc, argv);
}
