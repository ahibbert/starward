# Starward iOS port — M1 report

## Slice 3: physical iPhone title boot

The signed arm64 Endless Sky app installed and launched on physical iPhone `00008140-000C31683A01801C` using the GUI-session stage `~/starward-stage/app/EndlessSky.app`. The app reached the real Endless Sky 0.11.4 title screen from its bundled data. The screenshot shows the title logo/starfield, welcome/about text, Preferences and Quit buttons, and Manage Pilots/New Pilot controls.

Evidence:

- `../artifacts/m1-iphone-console.log` — GUI-route launch console. It records the game version and startup, SDL/UIKit messages and no resource-directory failure on the successful launch.
- `../artifacts/m1-iphone-scene.png` — screenshot captured while the game was running. The captured screen includes iOS screenshot-preview chrome around the landscape game screen; the actual game title is visible and legible inside it.

The initial launch attempt terminated with a resource lookup exception. `Files::Init` identifies the resource root by `credits.txt`; the bundle initially had the large runtime directories and copyright/license/changelog but omitted `credits.txt` and `keys.txt`. Both files were added to the assembly script and the next signed install reached the title screen.

The game logged an iOS logical display resolution warning (440×956 against its desktop minimum 1024×768) and that SDL swap interval/VSync changes are unsupported. The engine still presented the title screen. The game uses no network dependency for title startup; this run did not disable the device's network radios, so a fully offline boot is not claimed.

## Remaining M1 gates

Slice 3 title boot is evidenced. The full M1 exit is not yet claimed: credits/panel interaction, pilot save/reload, audio/interruption, second launch, iPad boot, 10× lifecycle cycles, and content/dependency contamination checks remain for the next slice.
