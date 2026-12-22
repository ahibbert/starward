# Starward iOS port — M1 report

## Slice 3: physical iPhone title boot

The signed arm64 Endless Sky app installed and launched on physical iPhone `00008140-000C31683A01801C` using the GUI-session stage `~/starward-stage/app/EndlessSky.app`. The app reached the real Endless Sky 0.11.4 title screen from its bundled data. The screenshot shows the title logo/starfield, welcome/about text, Preferences and Quit buttons, and Manage Pilots/New Pilot controls.

Evidence:

- `../artifacts/m1-iphone-console.log` — GUI-route launch console. It records the game version and startup, SDL/UIKit messages and no resource-directory failure on the successful launch.
- `../artifacts/m1-iphone-scene.png` — screenshot captured while the game was running. The captured screen includes iOS screenshot-preview chrome around the landscape game screen; the actual game title is visible and legible inside it.

The initial launch attempt terminated with a resource lookup exception. `Files::Init` identifies the resource root by `credits.txt`; the bundle initially had the large runtime directories and copyright/license/changelog but omitted `credits.txt` and `keys.txt`. Both files were added to the assembly script and the next signed install reached the title screen.

The game logged an iOS logical display resolution warning (440×956 against its desktop minimum 1024×768) and that SDL swap interval/VSync changes are unsupported. The engine still presented the title screen. The game uses no network dependency for title startup; this run did not disable the device's network radios, so a fully offline boot is not claimed.

## Slice 4: iPhone landscape safe-area fit

The iOS window now reads `UIWindow.safeAreaInsets` through a small Objective-C++ SDL/UIKit bridge. The game canvas and OpenGL viewport use the usable rectangle; mouse/touch coordinates subtract the same left/top inset. The automatic UI fit may reach 80% on iOS when the safe rectangle is smaller than the desktop menu minimum. Desktop zoom behavior is unchanged. UIKit initially supplied portrait display bounds during startup, so the iOS window's initial SDL bounds are normalized to landscape before creation.

On the iPhone in landscape, the live console measured safe-area insets of left/right 62 pt (186 px each at 3×), top 0 pt/px, and bottom 20 pt (60 px). The SDL window settled at 956×440 pt; the drawable was 2868×1320 px, with viewport origin (186, 60) px and size 2496×1260 px. The startup diagnostic now reports 956×440 landscape bounds rather than the earlier portrait 440×956 warning. The remaining “too small” diagnostic compares this physical landscape size to the desktop minimum of 1024×768.

The before image is the prior title-screen capture, where edge panels meet the display boundary. The after image is a live capture of the revised title screen: both side panels and all main-menu button rows sit inside the measured safe rectangle, clear of the camera and home-indicator edges. A system picture-in-picture video was active during capture and covers some non-button text in the right panel; it does not cover the panel controls. The safe-area-aware event transform keeps controls tappable within the inset canvas.

Evidence:

- `../artifacts/m1-phonefit-before.png` — previous title screen before safe-area fitting.
- `../artifacts/m1-phonefit-after.png` — live landscape title screen after fitting (2868×1320 px).
- `../artifacts/m1-iphone-console.log` — live startup lines with inset points, drawable pixels, viewport, and final 956×440 landscape window dimensions.

## Remaining M1 gates

Slice 3 title boot is evidenced. The full M1 exit is not yet claimed: credits/panel interaction, pilot save/reload, audio/interruption, second launch, iPad boot, 10× lifecycle cycles, and content/dependency contamination checks remain for the next slice.
