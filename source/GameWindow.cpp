/* GameWindow.cpp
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

#include "GameWindow.h"
#include "Logger.h"
#include "Screen.h"
#if defined(__APPLE__) && defined(ES_GLES)
#include "ios/StartupLog.h"
#endif

#ifdef _WIN32
#include "windows/WinWindow.h"
#endif

#include "opengl.h"
#include "SDL.h"

#ifdef __APPLE__
#ifdef ES_GLES
extern "C" void ES_GetSafeAreaInsets(SDL_Window *, float *, float *, float *, float *);
extern "C" bool ES_RestoreLandscapeGeometry(SDL_Window *);
#endif
#endif

#include <cstring>
#include <sstream>
#include <string>

using namespace std;

namespace {
	// The minimal screen resolution requirements.
	constexpr int minWidth = 1024;
	constexpr int minHeight = 768;

	SDL_Window *mainWindow = nullptr;
	SDL_GLContext context = nullptr;
	int width = 0;
	int height = 0;
	int currentWindowWidth = 0;
	int currentWindowHeight = 0;
	int drawWidth = 0;
	int drawHeight = 0;
	int viewportX = 0;
	int viewportY = 0;
	int viewportWidth = 0;
	int viewportHeight = 0;
#if defined(__APPLE__) && defined(ES_GLES)
	string startupSizeChainLine;
#endif
	int safeInsetLeft = 0;
	int safeInsetTop = 0;
	GLuint presentationFramebuffer = 0;
	int configuredDrawableWidth = 0;
	int configuredDrawableHeight = 0;
	int configuredInsetLeft = -1;
	int configuredInsetTop = -1;
	int configuredInsetRight = -1;
	int configuredInsetBottom = -1;
	bool supportsAdaptiveVSync = false;

	// Logs SDL errors and returns true if found
	bool checkSDLerror()
	{
		string message = SDL_GetError();
		if(!message.empty())
		{
			Logger::Log("(SDL message: \"" + message + "\")", Logger::Level::ERROR);
			SDL_ClearError();
			return true;
		}

		return false;
	}

	// Checks if the SDL call succeeded. Wrapper for SDL2/3 compatibility for non-C APIs.
	// Returns true on success.
#ifdef ES_USE_SDL3
	bool checkSDL(bool result)
	{
		if(!result)
			checkSDLerror();
		return result;
	}
#else
	bool checkSDL(int result)
	{
		if(result != 0)
		{
			checkSDLerror();
			return false;
		}
		return true;
	}
#endif
}



string GameWindow::SDLVersions()
{
#ifdef ES_USE_SDL3
	int built = SDL_VERSION;
	int linked = SDL_GetVersion();

	auto toString = [](int v) -> string
	{
		return to_string(SDL_VERSIONNUM_MAJOR(v)) + "." + to_string(SDL_VERSIONNUM_MINOR(v)) + "." +
			to_string(SDL_VERSIONNUM_MICRO(v));
	};
#else
	SDL_version built;
	SDL_version linked;
	SDL_VERSION(&built);
	SDL_GetVersion(&linked);

	auto toString = [](const SDL_version &v) -> string
	{
		return to_string(v.major) + "." + to_string(v.minor) + "." + to_string(v.patch);
	};
#endif
	return "Compiled against SDL v" + toString(built) + "\nUsing SDL v" + toString(linked);
}



bool GameWindow::Init(bool headless)
{
#ifdef _WIN32
#ifndef ES_USE_SDL3
	// Tell Windows this process is high dpi aware and doesn't need to get scaled.
	SDL_SetHint(SDL_HINT_WINDOWS_DPI_AWARENESS, "permonitorv2");
#endif
#elif defined(__linux__)
	// Set the class name for the window on Linux. Used to set the application icon.
	// This sets it for both X11 and Wayland.
	setenv("SDL_VIDEO_X11_WMCLASS", "io.github.endless_sky.endless_sky", true);
#endif

	// When running the integration tests, don't create a window nor an OpenGL context.
	if(headless)
	{
#if defined(__linux__)
		setenv("SDL_VIDEODRIVER", "dummy", true);
#endif
		SDL_SetHint(SDL_HINT_VIDEODRIVER, "dummy");
	}

	// This needs to be called before any other SDL commands.
#if defined(__APPLE__) && defined(ES_GLES)
	// Avoid SDL's second touch-to-mouse stream; Application.cpp maps touch
	// itself so all taps and drags share the fitted UI coordinate path once.
	SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0");
#endif
	if(!checkSDL(SDL_Init(SDL_INIT_VIDEO)))
		return false;

	// Get details about the current display.
#ifdef ES_USE_SDL3
	SDL_DisplayID primaryDisplay = SDL_GetPrimaryDisplay();
	if(primaryDisplay == 0)
	{
		checkSDLerror();
		ExitWithError("Unable to query primary display!");
		return false;
	}
	const SDL_DisplayMode *modePtr = SDL_GetCurrentDisplayMode(primaryDisplay);
	if(!modePtr)
	{
		checkSDLerror();
		ExitWithError("Unable to query monitor resolution!");
		return false;
	}
	const SDL_DisplayMode &mode = *modePtr;
#else
	SDL_DisplayMode mode;
	if(SDL_GetCurrentDisplayMode(0, &mode))
	{
		ExitWithError("Unable to query monitor resolution!");
		return false;
	}
#endif
	if(mode.refresh_rate && mode.refresh_rate < 60)
		Logger::Log("Low monitor frame rate detected (" + to_string(mode.refresh_rate) + ")."
			" The game will run more slowly.", Logger::Level::WARNING);

	// Make the window just slightly smaller than the monitor resolution.
	int maxWidth = mode.w;
	int maxHeight = mode.h;
#ifdef __APPLE__
#ifdef ES_GLES
	// UIKit reports the device's portrait mode during SDL startup even though
	// this app only supports landscape. Create the initial SDL bounds landscape
	// too, so the game does not start with a portrait logical canvas.
	if(maxWidth < maxHeight)
		std::swap(maxWidth, maxHeight);
#endif
#endif
	if(maxWidth < minWidth || maxHeight < minHeight)
		Logger::Log("Monitor resolution is too small! Minimal requirement is "
			+ to_string(minWidth) + 'x' + to_string(minHeight)
			+ ", while your resolution is " + to_string(maxWidth) + 'x' + to_string(maxHeight) + '.',
			Logger::Level::WARNING);

	int windowWidth = maxWidth - 100;
	int windowHeight = maxHeight - 100;

	// Decide how big the window should be.
	if(Screen::RawWidth() && Screen::RawHeight())
	{
		// Load the previously saved window dimensions.
		windowWidth = min(windowWidth, Screen::RawWidth());
		windowHeight = min(windowHeight, Screen::RawHeight());
	}

	if(!Preferences::Has("Block screen saver"))
		SDL_EnableScreenSaver();

	// Settings that must be declared before the window creation.
	Uint32 flags = SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI;

	if(Preferences::ScreenModeSetting() == "fullscreen")
		flags |= SDL_WINDOW_FULLSCREEN_DESKTOP;
	else if(Preferences::Has("maximized"))
		flags |= SDL_WINDOW_MAXIMIZED;

	// The main window spawns visibly at this point.
#ifdef ES_USE_SDL3
	mainWindow = SDL_CreateWindow("Endless Sky", windowWidth, windowHeight, headless ? 0 : flags);
#else
	mainWindow = SDL_CreateWindow("Endless Sky", SDL_WINDOWPOS_UNDEFINED,
		SDL_WINDOWPOS_UNDEFINED, windowWidth, windowHeight, headless ? 0 : flags);
#endif

	if(!mainWindow)
	{
		ExitWithError("Unable to create window!");
		return false;
	}

	// Bail out early if we are in headless mode; no need to initialize all the OpenGL stuff.
	if(headless)
	{
		width = windowWidth;
		height = windowHeight;
		Screen::SetRaw(width, height, true);
		return true;
	}

	// Settings that must be declared before the context creation.
	SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
#ifdef _WIN32
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#endif
#ifdef ES_GLES
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
#else
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
#endif
	SDL_GL_SetAttribute(SDL_GL_ACCELERATED_VISUAL, 1);

	context = SDL_GL_CreateContext(mainWindow);
#ifndef ES_GLES
	if(!context)
	{
		Logger::Log("OpenGL context creation failed. Retrying with experimental OpenGL 2 support.",
			Logger::Level::WARNING);
		SDL_ClearError();
#ifdef _WIN32
		SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
#endif
		SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, 0);
		context = SDL_GL_CreateContext(mainWindow);
	}
#endif
	if(!context)
	{
		ExitWithError("Unable to create OpenGL context! Check if your system supports OpenGL 3.0.");
		return false;
	}

	if(!checkSDL(SDL_GL_MakeCurrent(mainWindow, context)))
	{
		ExitWithError("Unable to set the current OpenGL context!");
		return false;
	}

	// Initialize GLEW.
#if !defined(__APPLE__) && !defined(ES_GLES)
	glewExperimental = GL_TRUE;
	GLenum err = glewInit();
#ifdef GLEW_ERROR_NO_GLX_DISPLAY
	if(err != GLEW_OK && err != GLEW_ERROR_NO_GLX_DISPLAY)
#else
	if(err != GLEW_OK)
#endif
	{
		ExitWithError("Unable to initialize GLEW!");
		return false;
	}
#endif

	// Check that the OpenGL version is high enough.
	const char *glVersion = reinterpret_cast<const char *>(glGetString(GL_VERSION));
	if(!glVersion || !*glVersion)
	{
		ExitWithError("Unable to query the OpenGL version!");
		return false;
	}

	if(*glVersion < '2')
	{
		ostringstream out;
		out << "Endless Sky requires OpenGL version 2.0 or higher, and 3.0 is recommended." << endl;
		out << "Your OpenGL version is " << glVersion << "." << endl;
		out << "Please update your graphics drivers.";
		ExitWithError(out.str());
		return false;
	}

	const char *glslVersion = reinterpret_cast<const char *>(glGetString(GL_SHADING_LANGUAGE_VERSION));
	if(!glslVersion || !*glslVersion)
	{
		ostringstream out;
		out << "Unable to query the GLSL version. OpenGL version is " << glVersion << ".";
		ExitWithError(out.str());
		return false;
	}

#ifndef ES_GLES
	if(*glVersion == '2')
	{
		OpenGL::DisableOpenGL3();
		Logger::Log("Experimental OpenGL 2 support has been enabled.", Logger::Level::INFO);
	}
#endif

	// OpenGL settings
	glClearColor(0.f, 0.f, 0.0f, 1.f);
	glEnable(GL_BLEND);
	glDisable(GL_DEPTH_TEST);
	glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
#ifdef __APPLE__
#ifdef ES_GLES
	glGetIntegerv(GL_FRAMEBUFFER_BINDING, reinterpret_cast<GLint *>(&presentationFramebuffer));
	Logger::Log("iOS presentation framebuffer=" + std::to_string(presentationFramebuffer), Logger::Level::INFO);
#endif
#endif

	// Check for support of various graphical features.
	supportsAdaptiveVSync = OpenGL::HasAdaptiveVSyncSupport();

	// Enable the user's preferred VSync state, otherwise update to an available
	// value (e.g. if an external program is forcing a particular VSync state).
	if(!SetVSync(Preferences::VSyncState()))
		Preferences::ToggleVSync();

	// Make sure the screen size and view-port are set correctly.
	AdjustViewport(true);

#ifdef _WIN32
	UpdateTitleBarTheme();
	UpdateWindowRounding();
#endif

	return true;
}



// Clean up the SDL context, window, and shut down SDL.
void GameWindow::Quit()
{
	// Make sure the cursor is visible.
#ifdef ES_USE_SDL3
	SDL_ShowCursor();
#else
	SDL_ShowCursor(true);
#endif

	// Clean up in the reverse order that everything is launched.
	if(context)
		SDL_GL_DeleteContext(context);
	if(mainWindow)
		SDL_DestroyWindow(mainWindow);

	SDL_Quit();
}



void GameWindow::Step()
{
#ifdef __APPLE__
#ifdef ES_GLES
	// Re-query the current binding at presentation. A RenderBuffer must never
	// leak its offscreen target into SDL's swap path.
	GLint currentFramebuffer = 0;
	glGetIntegerv(GL_FRAMEBUFFER_BINDING, &currentFramebuffer);
	if(static_cast<GLuint>(currentFramebuffer) != presentationFramebuffer)
	{
		Logger::Log("iOS present restored framebuffer from=" + std::to_string(currentFramebuffer)
			+ " to=" + std::to_string(presentationFramebuffer), Logger::Level::WARNING);
		glBindFramebuffer(GL_FRAMEBUFFER, presentationFramebuffer);
	}
#endif
#endif
	SDL_GL_SwapWindow(mainWindow);
}



void GameWindow::AdjustViewport(bool noResizeEvent)
{
	if(!mainWindow)
		return;

	// Get the SDL window size for input/save state, but derive the render canvas
	// from drawable pixels: UIKit can report stale pre-rotation point bounds.
	int windowWidth, windowHeight;
	SDL_GetWindowSize(mainWindow, &windowWidth, &windowHeight);
	currentWindowWidth = windowWidth;
	currentWindowHeight = windowHeight;

	// Only save the window size when not in fullscreen mode.
	if(!GameWindow::IsFullscreen())
	{
		width = windowWidth;
		height = windowHeight;
	}

	// iOS lays out the game's canvas inside UIKit's safe area so edge-anchored
	// menu panels and controls clear the camera housing and home indicator.
	int insetLeft = 0, insetTop = 0, insetRight = 0, insetBottom = 0;
#ifdef __APPLE__
#ifdef ES_GLES
	float top = 0.f, left = 0.f, bottom = 0.f, right = 0.f;
	ES_GetSafeAreaInsets(mainWindow, &top, &left, &bottom, &right);
	insetLeft = static_cast<int>(left + 0.5f); insetTop = static_cast<int>(top + 0.5f);
	insetRight = static_cast<int>(right + 0.5f); insetBottom = static_cast<int>(bottom + 0.5f);
#endif
#endif
	safeInsetLeft = insetLeft; safeInsetTop = insetTop;
	if(!context)
	{
		int contentWidth = max(2, windowWidth - insetLeft - insetRight);
		int contentHeight = max(2, windowHeight - insetTop - insetBottom);
		Screen::SetRaw((contentWidth + 1) & ~1, (contentHeight + 1) & ~1, noResizeEvent);
		return;
	}

	SDL_GL_GetDrawableSize(mainWindow, &drawWidth, &drawHeight);
	if(drawWidth <= 0 || drawHeight <= 0 || windowWidth <= 0 || windowHeight <= 0)
		return;
#if defined(__APPLE__) && defined(ES_GLES)
	if(windowHeight > windowWidth && !SDL_IsTextInputActive())
	{
		static Uint32 lastRestoreAttempt = 0;
		Uint32 now = SDL_GetTicks();
		if(!lastRestoreAttempt || now - lastRestoreAttempt >= 500)
		{
			lastRestoreAttempt = now;
			bool restored = ES_RestoreLandscapeGeometry(mainWindow);
			Logger::Log(string("iOS geometry restore attempted=") + (restored ? "1" : "0"), Logger::Level::INFO);
		}
	}
#endif
	const bool transposedBounds = (windowWidth > windowHeight) != (drawWidth > drawHeight);
	const int pointWidth = transposedBounds ? windowHeight : windowWidth;
	const int pointHeight = transposedBounds ? windowWidth : windowHeight;
	const double scaleX = static_cast<double>(drawWidth) / pointWidth;
	const double scaleY = static_cast<double>(drawHeight) / pointHeight;
	const int pixelLeft = static_cast<int>(insetLeft * scaleX + 0.5);
	const int pixelRight = static_cast<int>(insetRight * scaleX + 0.5);
	const int pixelTop = static_cast<int>(insetTop * scaleY + 0.5);
	const int pixelBottom = static_cast<int>(insetBottom * scaleY + 0.5);
	int roundWidth = max(2, drawWidth - pixelLeft - pixelRight);
	int roundHeight = max(2, drawHeight - pixelTop - pixelBottom);
	const double logicalScale = min(scaleX, scaleY);
	roundWidth = max(2, static_cast<int>(roundWidth / logicalScale + 0.5));
	roundHeight = max(2, static_cast<int>(roundHeight / logicalScale + 0.5));
	roundWidth = (roundWidth + 1) & ~1;
	roundHeight = (roundHeight + 1) & ~1;
	if(roundWidth == Screen::RawWidth() && roundHeight == Screen::RawHeight()
		&& drawWidth == configuredDrawableWidth && drawHeight == configuredDrawableHeight
		&& insetLeft == configuredInsetLeft && insetTop == configuredInsetTop
		&& insetRight == configuredInsetRight && insetBottom == configuredInsetBottom)
		return;
	configuredDrawableWidth = drawWidth;
	configuredDrawableHeight = drawHeight;
	configuredInsetLeft = insetLeft;
	configuredInsetTop = insetTop;
	configuredInsetRight = insetRight;
	configuredInsetBottom = insetBottom;
	Screen::SetRaw(roundWidth, roundHeight, noResizeEvent);
	viewportX = pixelLeft;
	viewportY = pixelBottom;
	viewportWidth = max(2, drawWidth - pixelLeft - pixelRight);
	viewportHeight = max(2, drawHeight - pixelTop - pixelBottom);
	glViewport(viewportX, viewportY, viewportWidth, viewportHeight);
#ifdef __APPLE__
#ifdef ES_GLES
	GLint fbo = 0;
	glGetIntegerv(GL_FRAMEBUFFER_BINDING, &fbo);
	Logger::Log("iOS size-chain window=" + std::to_string(windowWidth) + "x" + std::to_string(windowHeight)
		+ " drawable=" + std::to_string(drawWidth) + "x" + std::to_string(drawHeight)
		+ " transposed=" + std::to_string(transposedBounds)
		+ " insetPts=" + std::to_string(insetLeft) + "," + std::to_string(insetTop) + ","
		+ std::to_string(insetRight) + "," + std::to_string(insetBottom)
		+ " logical=" + std::to_string(roundWidth) + "x" + std::to_string(roundHeight)
		+ " viewportPx=" + std::to_string(viewportX) + "," + std::to_string(viewportY) + ","
		+ std::to_string(viewportWidth) + "x" + std::to_string(viewportHeight)
		+ " fbo=" + std::to_string(fbo), Logger::Level::INFO);
	startupSizeChainLine = "size-chain window=" + std::to_string(windowWidth) + "x" + std::to_string(windowHeight)
			+ " drawable=" + std::to_string(drawWidth) + "x" + std::to_string(drawHeight)
			+ " transposed=" + std::to_string(transposedBounds)
			+ " viewport=" + std::to_string(viewportX) + "," + std::to_string(viewportY) + ","
			+ std::to_string(viewportWidth) + "," + std::to_string(viewportHeight)
			+ " fbo=" + std::to_string(fbo);
#endif
#endif
}



// Attempts to set the requested SDL Window VSync to the given state. Returns false
// if the operation could not be completed successfully.
bool GameWindow::SetVSync(Preferences::VSync state)
{
	if(!context)
		return false;

#ifdef ES_USE_SDL3
	int originalState = 1;
	if(!SDL_GL_GetSwapInterval(&originalState))
	{
		checkSDLerror();
		return false;
	}
#else
	const int originalState = SDL_GL_GetSwapInterval();
#endif
	int interval = 1;
	switch(state)
	{
		case Preferences::VSync::adaptive:
			interval = -1;
			break;
		case Preferences::VSync::off:
			interval = 0;
			break;
		case Preferences::VSync::on:
			interval = 1;
			break;
		default:
			return false;
	}
	// Do not attempt to enable adaptive VSync when unsupported,
	// as this can crash older video drivers.
	if(interval == -1 && !supportsAdaptiveVSync)
		return false;

	if(!checkSDL(SDL_GL_SetSwapInterval(interval)))
	{
		SDL_GL_SetSwapInterval(originalState);
		return false;
	}
#ifdef ES_USE_SDL3
	SDL_GL_GetSwapInterval(&originalState);
	return originalState == interval;
#else
	return SDL_GL_GetSwapInterval() == interval;
#endif
}



// Last window width, in windowed mode.
int GameWindow::Width()
{
	return width;
}



// Last window height, in windowed mode.
int GameWindow::Height()
{
	return height;
}

int GameWindow::CurrentWindowWidth() { return currentWindowWidth; }
int GameWindow::CurrentWindowHeight() { return currentWindowHeight; }



int GameWindow::DrawWidth()
{
	return drawWidth;
}



int GameWindow::DrawHeight()
{
	return drawHeight;
}

int GameWindow::ViewportX() { return viewportX; }
int GameWindow::ViewportY() { return viewportY; }
int GameWindow::ViewportWidth() { return viewportWidth; }
int GameWindow::ViewportHeight() { return viewportHeight; }

void GameWindow::LogStartupSizeChain()
{
#if defined(__APPLE__) && defined(ES_GLES)
	if(!startupSizeChainLine.empty())
		Mobile::StartupLog(startupSizeChainLine);
#endif
}

int GameWindow::SafeInsetLeft() { return safeInsetLeft; }
int GameWindow::SafeInsetTop() { return safeInsetTop; }



bool GameWindow::IsInFocus()
{
	return (SDL_GetWindowFlags(mainWindow) & SDL_WINDOW_INPUT_FOCUS);
}



bool GameWindow::IsMaximized()
{
	return (SDL_GetWindowFlags(mainWindow) & SDL_WINDOW_MAXIMIZED);
}



bool GameWindow::IsFullscreen()
{
	return (SDL_GetWindowFlags(mainWindow) & SDL_WINDOW_FULLSCREEN_DESKTOP);
}



void GameWindow::ToggleFullscreen()
{
	// This will generate a window size change event,
	// no need to adjust the viewport here.
	if(IsFullscreen())
	{
		SDL_SetWindowFullscreen(mainWindow, 0);
		SDL_SetWindowSize(mainWindow, width, height);
	}
	else
		SDL_SetWindowFullscreen(mainWindow, SDL_WINDOW_FULLSCREEN_DESKTOP);
}



void GameWindow::ToggleBlockScreenSaver()
{
	if(SDL_IsScreenSaverEnabled())
		SDL_DisableScreenSaver();
	else
		SDL_EnableScreenSaver();
}



void GameWindow::ExitWithError(const string &message, bool doPopUp)
{
	// Print the error message in the terminal and the error file.
	Logger::Log(message, Logger::Level::ERROR);
	checkSDLerror();

	// Show the error message in a message box.
	if(doPopUp)
	{
		SDL_MessageBoxData box;
		box.flags = SDL_MESSAGEBOX_ERROR;
		box.window = nullptr;
		box.title = "Endless Sky: Error";
		box.message = message.c_str();
		box.colorScheme = nullptr;

		SDL_MessageBoxButtonData button;
		button.flags = SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT;
#ifdef ES_USE_SDL3
		button.buttonID = 0;
#else
		button.buttonid = 0;
#endif
		button.text = "OK";
		box.numbuttons = 1;
		box.buttons = &button;

		int result = 0;
		SDL_ShowMessageBox(&box, &result);
	}

	GameWindow::Quit();
}



#ifdef _WIN32
void GameWindow::UpdateTitleBarTheme()
{
	WinWindow::UpdateTitleBarTheme(mainWindow);
}



void GameWindow::UpdateWindowRounding()
{
	WinWindow::UpdateWindowRounding(mainWindow);
}
#endif
