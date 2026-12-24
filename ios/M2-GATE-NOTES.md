# Historical M2 gate handover

**Superseded.** Use the [current four-pilot playtest](M2-PLAYTEST.md) and [device handoff](../HANDOFF.md). The old pilots, installation route and commands below are preserved as historical evidence. Do not run them for owner testing.

## Gate build

- **Gate build:** universal app assembled from source commit `bd94c73ca` (M2 slices 1–2 plus iPad device-family fix). The engine binary is unchanged from `f8baacb96b887ebf134f462d3394a6680c02eecc`; app metadata adds iPad support. This build is the same assembled bundle installed on both devices.
- Bundle: `com.pebblerocket.starward`, version `0.11.4`, bundle version `0.11.4-m1`.
- The assembled app contains 7,397 runtime files / 402,930,755 bytes and the fixture manifest contains six files / 307,812 bytes.
- Signed and installed through `ios/m2-gate-device.sh` using the existing `~/starward-stage/app` staging route. Install succeeded on the iPhone `00008140-000C31683A01801C` and iPad Air M3 `00008122-001848C43A9A801C`. The iPad app now declares `UIDeviceFamily [1, 2]` and iPad landscape orientations; the existing SDL UIKit scene delegate and empty `UILaunchScreen` declaration remain in use.

## Device evidence and verification boundary

- iPhone console and screenshot: `../artifacts/m2-gate-iphone-console.log` and `../artifacts/m2-gate-iphone.png`. Console shows app launch, GLES presentation FBO 1, landscape size chain (`956x440`, drawable `2868x1320`, logical `832x420`), then a portrait size chain (`440x956`, logical `316x936`) and `iOS app backgrounded`. The screenshot captured during the launch shows the owner's Home Screen, not Starward. No touch interaction was attempted after that; title, fixtures on load screens, flight HUD, scheme toggle, pause and speed are owner-verification-pending.
- iPad before-fix console/screenshot: `../artifacts/m2-gate-ipad-console.log` and `../artifacts/m2-gate-ipad.png`; this showed the iPhone-compat window (`480x320` / `960x640`, no insets). The app plist fix adds `UIDeviceFamily [1, 2]` and explicit iPad landscape orientations. The universal build installed successfully on iPad, but launch was then denied by SpringBoard because the device was locked (`FBSOpenApplicationErrorDomain` code 7). `../artifacts/m2-gate-ipad-fixed-console.log` records that denial and `../artifacts/m2-gate-ipad-fixed.png` is black. Therefore there is no post-fix iPad size-chain or rendered full-screen screenshot; full-screen bounds, fitted menu and larger-canvas logical sizing remain unverified pending unlock. The recorded 480x320 chain belongs to the prior iPhone-only build, not the universal gate build.
- `devicectl copy from` pulled the app-local data after the universal reinstall to `../artifacts/m2-gate-iphone-repull/` and `../artifacts/m2-gate-ipad-repull/`. On both devices, all three seeded saves and pilot profiles were present and byte-for-byte matched the bundled fixtures. This verifies fixture persistence after reinstall, not loading a pilot through the UI.
- No clean owner-driven device window was available for the game interaction sequence. No claim is made that touch-only navigation, flight controls, Intro [0] completion, combat, or repeated unaided journeys passed.

## Controls

**Default: Heading stick.** The fixed lower-left stick turns toward the touch vector in its inner band; the outer band also commands forward thrust. Separate lower-right controls provide Thrust, Reverse, Stop, and Boost. Fire is a hold control with the game's `AUTOSTEER` aim assistance.

Tap **Point / Stick** in flight to switch schemes without restarting. Point mode steers toward the touched point and adds thrust when nearly aligned. It is adapted from Rian Shelley’s 2023 `ref/endless-mobile/source/Engine.cpp` TouchScreen steering rule under GPL-3.0-or-later; attribution is in the code and prior M2 notes.

The top row provides one-tap Pause, lit Normal/Fast, Nearest hostile, and Land. **Assist off/on** enables or disables repeated nearest-hostile selection and assisted fire. The engine's `Command::NEAREST` targets hostiles. Controls use the M1 fitted `Screen` bounds, 18-point margins, and 48-point button heights. Code is gated to iOS GLES; visual and interaction behavior still needs owner verification.

## Fixtures and exact gate test

The host engine generated each pilot with `PlayerInfo::New`, the engine ship factory, and `PlayerInfo::Save`, then reloaded it with `PlayerInfo::Load`. Validation confirmed Rutilicus / New Boston, the requested flagship, and `start: default = 1`:

- **M2 Intro Pilot** — default start, Sparrow flagship; intended for the Intro [0] passenger leg.
- **M2 Sparrow Combat** — default start, Sparrow flagship.
- **M2 Carrier Combat** — default start, Carrier flagship.

The save and pilot files live in `ios/fixtures/endless-sky/{saves,pilots}/`. App startup seeds them to local save/profile directories using skip-existing copy semantics. Both device containers contained all six files, each matching the bundled source byte-for-byte. Cold combat restore is not promised; start combat trials from the provided hull fixtures.

Aydin's gate test is: load **M2 Intro Pilot**, plot New Boston → New Greenland, depart, accelerate, coast, stop, jump, approach, land, confirm the passenger outcome, then repeat unaided. Run Sparrow and Carrier combat trials, including fire, secondary, target nearest hostile, controlled abort and re-engagement. Across both devices, require two consecutive unaided journeys, reliable one-tap pause and speed, no stuck orders, no accidental secondary launch, and no friendly fire.

## Remaining owner checks and M1 carry-overs

The app is installed on both devices and fixture seeding is evidenced. All UI play tests are pending Aydin's hands-on verification. The iPad universal-build launch was blocked by device lock, so M1 fitted-title verification is still open. The iPhone universal-build console retains the expected initial landscape chain: `window=956x440`, `drawable=2868x1320`, insets `62,0,62,20`, `logical=832x420`, `fbo=1`; it later reports rotation to portrait before backgrounding. The landscape chain is unchanged, and fixture bytes match on both devices. M1 pilot save/reload on device, audio/interruption behavior, and 10 background/return cycles also remain open. No cycles were attempted in this handover.
