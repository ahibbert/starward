# M2 gate handover

## Gate build

- Source build commit: `f8baacb96b887ebf134f462d3394a6680c02eecc` (M2 slices 1–2). The final slice adds this handover and the device capture helper; the installed app binary is from the source build at that commit.
- Bundle: `com.pebblerocket.starward`, version `0.11.4`, bundle version `0.11.4-m1`.
- The assembled app contains 7,397 runtime files / 402,930,755 bytes and the fixture manifest contains six files / 307,812 bytes.
- Signed and installed through `ios/m2-gate-device.sh` using the existing `~/starward-stage/app` staging route. Install succeeded on the iPhone `00008140-000C31683A01801C` and iPad Air M3 `00008122-001848C43A9A801C`.

## Device evidence and verification boundary

- iPhone console and screenshot: `../artifacts/m2-gate-iphone-console.log` and `../artifacts/m2-gate-iphone.png`. Console shows app launch, GLES presentation FBO 1, landscape size chain (`956x440`, drawable `2868x1320`, logical `832x420`), then a portrait size chain (`440x956`, logical `316x936`) and `iOS app backgrounded`. The screenshot captured during the launch shows the owner's Home Screen, not Starward. No touch interaction was attempted after that; title, fixtures on load screens, flight HUD, scheme toggle, pause and speed are owner-verification-pending.
- iPad console and screenshot: `../artifacts/m2-gate-ipad-console.log` and `../artifacts/m2-gate-ipad.png`. Console shows launch and GLES presentation FBO 1; reported window/drawable are `480x320` / `960x640` with zero safe insets. The screenshot shows a small centered game window against black, with title content visible but not a fitted full-screen title. I did not drive the UI; fitted-title and touch checks remain owner-verification-pending.
- `devicectl copy from` pulled each app's local data directory to `../artifacts/m2-gate-iphone-container/` and `../artifacts/m2-gate-ipad-container/`. On both devices, all three seeded saves and pilot profiles were present and byte-for-byte matched the bundled fixtures. This verifies first-launch seeding, not loading a pilot through the UI.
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

The app is installed on both devices and fixture seeding is evidenced. All UI play tests are pending Aydin's hands-on verification. The iPad launch screenshot does not satisfy M1 fitted-title verification. M1 pilot save/reload on device, audio/interruption behavior, and 10 background/return cycles also remain open. No cycles were attempted in this handover.
