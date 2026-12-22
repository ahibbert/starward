#include <SDL.h>
#include <SDL_syswm.h>
#include "../Logger.h"
#import <UIKit/UIKit.h>
#include <string>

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

extern "C" void ES_LogUIKitState(SDL_Window *window, const char *tag)
{
	if(!window)
		return;
	SDL_SysWMinfo info;
	SDL_VERSION(&info.version);
	if(!SDL_GetWindowWMInfo(window, &info) || info.subsystem != SDL_SYSWM_UIKIT || !info.info.uikit.window)
		return;
	@autoreleasepool {
		UIWindow *uiwindow = (__bridge UIWindow *)info.info.uikit.window;
		if(!uiwindow)
			return;
		UIViewController *controller = uiwindow.rootViewController;
		UIView *view = controller.view;
		CGRect wb = uiwindow.bounds, wf = uiwindow.frame;
		CGRect vb = view ? view.bounds : CGRectZero, vf = view ? view.frame : CGRectZero;
		CGPoint vc = view ? view.center : CGPointZero;
		CGAffineTransform t = view ? view.transform : CGAffineTransformIdentity;
		CGRect sb = UIScreen.mainScreen.bounds;
		int sw = 0, sh = 0, dw = 0, dh = 0;
		SDL_GetWindowSize(window, &sw, &sh);
		SDL_GL_GetDrawableSize(window, &dw, &dh);
		NSString *line = [NSString stringWithFormat:@"iOS UIKit state tag=%s uiwindow.bounds=%.1fx%.1f uiwindow.frame=(%.1f,%.1f,%.1fx%.1f) root.bounds=%.1fx%.1f view.frame=(%.1f,%.1f,%.1fx%.1f) view.center=(%.1f,%.1f) transform=(%.4f,%.4f,%.4f,%.4f,%.1f,%.1f) screen.bounds=%.1fx%.1f orientation=%ld SDL.window=%dx%d SDL.drawable=%dx%d",
			tag ? tag : "(null)", wb.size.width, wb.size.height, wf.origin.x, wf.origin.y, wf.size.width, wf.size.height,
			vb.size.width, vb.size.height, vf.origin.x, vf.origin.y, vf.size.width, vf.size.height, vc.x, vc.y,
			t.a, t.b, t.c, t.d, t.tx, t.ty, sb.size.width, sb.size.height,
			(long)UIApplication.sharedApplication.statusBarOrientation, sw, sh, dw, dh];
		const char *utf8 = line ? line.UTF8String : nullptr;
		Logger::Log(std::string(utf8 ? utf8 : "iOS UIKit state unavailable"), Logger::Level::INFO);
	}
}

extern "C" bool ES_RestoreLandscapeGeometry(SDL_Window *window)
{
	if(!window || !NSThread.isMainThread)
		return false;
	SDL_SysWMinfo info;
	SDL_VERSION(&info.version);
	if(!SDL_GetWindowWMInfo(window, &info) || info.subsystem != SDL_SYSWM_UIKIT || !info.info.uikit.window)
		return false;
	@autoreleasepool {
		UIWindow *uiwindow = (__bridge UIWindow *)info.info.uikit.window;
		UIViewController *controller = uiwindow ? uiwindow.rootViewController : nil;
		UIView *view = controller ? controller.view : nil;
		if(!uiwindow || !view)
			return false;
		CGSize windowSize = uiwindow.bounds.size;
		CGSize oldSize = view.bounds.size;
		if(windowSize.width <= windowSize.height || oldSize.height <= oldSize.width)
			return false;
		view.frame = CGRectMake(0, 0, windowSize.width, windowSize.height);
		[view setNeedsLayout];
		NSString *line = [NSString stringWithFormat:@"iOS geometry restore: view bounds %.1fx%.1f -> %.1fx%.1f",
			oldSize.width, oldSize.height, windowSize.width, windowSize.height];
		const char *utf8 = line ? line.UTF8String : nullptr;
		Logger::Log(std::string(utf8 ? utf8 : "iOS geometry restore"), Logger::Level::INFO);
		return true;
	}
}
