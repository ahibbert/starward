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

extern "C" void ES_ShareDiagnostics(const char *directory)
{
	if(!NSThread.isMainThread || !directory) return;
	@autoreleasepool {
		NSString *dir = [NSString stringWithUTF8String:directory];
		NSMutableArray *items = [NSMutableArray array];
		for(NSString *name in @[@"starward-trace.log", @"starward-startup.log"]) {
			NSString *path = [dir stringByAppendingPathComponent:name];
			if([NSFileManager.defaultManager fileExistsAtPath:path]) [items addObject:[NSURL fileURLWithPath:path]];
		}
		if(items.count == 0) {
			NSString *path = [dir stringByAppendingPathComponent:@"starward-diagnostics-empty.txt"];
			[[NSString stringWithFormat:@"No Starward diagnostics trace or startup log has been written yet.\n"] writeToFile:path atomically:YES encoding:NSUTF8StringEncoding error:nil];
			[items addObject:[NSURL fileURLWithPath:path]];
		}
		UIActivityViewController *share = [[UIActivityViewController alloc] initWithActivityItems:items applicationActivities:nil];
		UIWindow *window = UIApplication.sharedApplication.windows.firstObject;
		UIViewController *root = window.rootViewController;
		while(root.presentedViewController) root = root.presentedViewController;
		[root presentViewController:share animated:YES completion:nil];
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
