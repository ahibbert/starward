#include <SDL.h>
#include <SDL_syswm.h>
#import <UIKit/UIKit.h>

extern "C" void ES_GetSafeAreaInsets(SDL_Window *window, float *top, float *left, float *bottom, float *right)
{
	*top = *left = *bottom = *right = 0.f;
	SDL_SysWMinfo info;
	SDL_VERSION(&info.version);
	if(window && SDL_GetWindowWMInfo(window, &info) && info.subsystem == SDL_SYSWM_UIKIT && info.info.uikit.window) {
		UIEdgeInsets insets = ((UIWindow *)info.info.uikit.window).safeAreaInsets;
		*top = insets.top; *left = insets.left; *bottom = insets.bottom; *right = insets.right;
	}
}
