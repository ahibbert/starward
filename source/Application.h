/* Application.h
Copyright (c) 2014 by Michael Zahniser

Endless Sky is free software: you can redistribute it and/or modify it under the
terms of the GNU General Public License as published by the Free Software
Foundation, either version 3 of the License, or (at your option) any later version.
*/
#pragma once

int RunApplication(int argc, char *argv[]);

#if defined(__APPLE__) && defined(ES_GLES)
// Queue a fast-forward toggle through the normal application event loop.
void ToggleFastForwardFromTouch();
bool IsFastForwardFromTouch();
void RequestMobileMenu();
#endif
