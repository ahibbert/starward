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

## Slice 4b: aspect fit and presentation framebuffer

The 05:04 two-sided crop is explained by the slice 4 resize path: it reduced `Screen::Raw` to the safe-area rectangle but still clamped the automatic UI zoom to 100%, leaving the desktop-width menu wider than the phone's 832 pt usable width. The iOS-only 80% automatic floor fits the 1000×500 minimum menu canvas into 832×420 pt; the 05:13 and 05:20/05:22 live landscape captures show the full title/menu panels and all button labels inside the fitted canvas. The earlier 440×956 display-mode report was an initial portrait bounds issue; the 05:04 landscape crop itself was the 100% zoom floor. Later live logs show SDL switching from 956×440 to 440×956 when the app is backgrounded as Messages takes the device. That background resize is not counted as a successful landscape presentation.

The real game had a second FBO issue: `RenderBuffer` construction explicitly rebound framebuffer 0 after setting up an offscreen target. Device startup now queries `GL_FRAMEBUFFER_BINDING` as `iOS presentation framebuffer=1`, and the constructor restores the queried binding instead of assuming 0. This aligns the game path with the M0 probe evidence that iOS default FBO ids vary. Aydin's specific 05:05 black-screen run has no saved console/crash file in the workspace, so its exact runtime binding cannot be recovered. Current live launches show FBO 1; after the app is backgrounded, iOS emits Metal “GPU work from background” messages, which are also recorded separately from a foreground render failure.

Post-fix evidence includes two live captures with the complete fitted main menu. Other attempts were not counted as successful menu frames: one screenshot caught Messages after the app had been backgrounded, and one was taken during title backdrop startup before the panels appeared. This leaves a third stable, foregrounded launch screenshot to confirm with the phone held in landscape; devicectl launch does not keep the game in front when the owner switches to Messages.

Evidence:

- `../artifacts/m1-fit-fixed.png` and `../artifacts/m1-fit-run3.png` — live landscape title/menu captures with the full scene fitted inside the safe area.
- `../artifacts/m1-fit-fixed-launches.log` — concatenated console output for the repeated attempts; includes queried presentation FBO and landscape/portrait resize events.
- `../artifacts/m1-fit-run2.png` — excluded from visual acceptance because Messages was foregrounded.
- `../artifacts/m1-fit-run4.png` — excluded from visual acceptance because capture preceded menu-panel presentation.

## Slice 4c: deterministic drawable sizing (implementation complete; device gate pending)

4b had already corrected the 100% zoom-floor crop and preserved the nonzero presentation framebuffer in `RenderBuffer` construction. This slice adds the missing runtime sizing seam: `AdjustViewport` derives the logical canvas from the actual SDL drawable, scales safe-area insets into drawable pixels, caches the resulting size chain, and ignores duplicate resize events that produce the same final dimensions. The normal and integration draw loops reconcile the drawable before drawing each iOS frame. `GameWindow::Step` re-queries the active framebuffer before swap and restores the context's queried presentation FBO if an offscreen target leaked. Each changed size chain logs reported window points, drawable pixels, whether bounds were transposed, inset points, chosen logical size, viewport pixels, and bound FBO.

The six cold-launch attempts on this host did not pass visual acceptance. The iPhone stayed on the owner's foreground promotion app; the three requested capture attempts show that app, not Endless Sky. The console stream was closed during force-quit, so `m1-cold-launch-1.log` through `m1-cold-launch-6.log` contain no size-chain evidence. No launch is marked as a fitted-menu success from that series. The previously captured post-4b landscape menu images (`m1-fit-fixed.png` and `m1-fit-run3.png`) remain valid visual evidence for the aspect-fit layout, but they predate the deterministic size-chain change. Six cold launches with the game held in the foreground and their per-launch size-chain lines remain required before determinism can be claimed.

Cold-launch capture results:

| Attempt | Screenshot | Result |
| --- | --- | --- |
| 1 | `../artifacts/m1-launch-verify-1.png` | Foreground promotion app; not a game frame |
| 2 | Not captured | Not visually verified |
| 3 | `../artifacts/m1-launch-verify-3.png` | Foreground promotion app; not a game frame |
| 4 | Not captured | Not visually verified |
| 5 | Not captured | Not visually verified |
| 6 | `../artifacts/m1-launch-verify-6.png` | Foreground promotion app; not a game frame |

## Remaining M1 gates

Slice 3 title boot is evidenced. The full M1 exit is not yet claimed: credits/panel interaction, pilot save/reload, audio/interruption, second launch, iPad boot, 10× lifecycle cycles, and content/dependency contamination checks remain for the next slice.
