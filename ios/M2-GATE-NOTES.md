# M2 gate notes — slice 2

## Touch foundation carried from slice 1

The iOS GLES SDL event pump maps one active `SDL_FINGER` stream to ordinary SDL left-button events before dispatch to the existing `UI` stack. Finger down/up become mouse down/up; finger motion becomes left-button mouse motion with SDL window-point position and delta. Secondary simultaneous fingers are ignored. SDL's automatic touch-to-mouse stream is disabled to prevent duplicate clicks. The existing UI coordinate conversion subtracts the M1 safe-area insets and applies the fitted logical zoom once.

The mapping is included in the arm64 iOS target. There is no device tap-through or host event-injection result in this slice, so end-to-end panel operability remains device-unverified.

## Flight controls

- **Default scheme — Heading stick.** The fixed lower-left stick turns in its inner radius; holding in the outer band adds forward thrust. Independent lower-right controls provide Thrust, Reverse, Stop, and Boost. Fire is a hold control that sends primary fire with the game's existing `AUTOSTEER` aim assistance (When Firing).
- **Alternative — Point steering.** Touching the flight canvas steers toward the touch vector and adds thrust when aligned, following the point-steering rule adapted from Rian Shelley’s 2023 `ref/endless-mobile/source/Engine.cpp` (GPL-3.0-or-later). The in-flight **Point / Stick** button changes schemes without restarting. No Preferences entry is used.
- **Flight basics.** Top-row controls provide Pause, a lit Normal/Fast speed toggle, Nearest hostile, and Land. **Assist off/on** is an opt-in hostile-only assisted-fire hold: while enabled it repeatedly selects the nearest hostile and fires with aim assistance. Friendlies are excluded by the engine’s `Command::NEAREST` semantics.
- Controls use the M1 fitted `Screen` bounds, with 48-point button heights and 18-point interior margins. This is iOS/GLES-gated; desktop controls and input remain unchanged.

The full arm64 iOS device target compiled with these controls. There has not been a device flight or visual fit test in this slice; physical hit targets, safe-area placement, scheme behaviour, pause/speed presentation, and combat assistance still need hands-on verification.

## Validated gate fixtures

All fixtures were created by the host engine (`PlayerInfo::New`, engine ship factory, `PlayerInfo::Save`) and then loaded again through `PlayerInfo::Load`. The generator checked system `Rutilicus`, planet `New Boston`, hull model, and `start: default = 1`. Host validation output:

```text
ENGINE_LOAD_OK pilot=M2 Intro Pilot system=Rutilicus planet=New Boston ship=Sparrow start_default=1
ENGINE_LOAD_OK pilot=M2 Sparrow Combat system=Rutilicus planet=New Boston ship=Sparrow start_default=1
ENGINE_LOAD_OK pilot=M2 Carrier Combat system=Rutilicus planet=New Boston ship=Carrier start_default=1
```

The Intro [0] mission is defined at New Boston in `data/human/intro missions.txt`; its offer condition is `start: default`, and its acceptance condition requires total ships to exceed Fighter and Drone counts. The fixture has the default start condition and a Sparrow flagship. The two combat fixtures use Sparrow and Carrier flagships. Each fixture includes one save and one pilot profile:

- `ios/fixtures/endless-sky/saves/`
- `ios/fixtures/endless-sky/pilots/`

`ios/assemble-m1-app.sh` bundles these under `endless-sky.app/m2-fixtures/`. On iOS GLES startup, `Files::Init` seeds each file into the app’s local `saves/` or `pilots/` directory with `skip_existing`, preserving a user's same-named files. The assembled app has `m2-fixtures-manifest.tsv` with size and SHA-256 records; six files total 307,812 bytes. Seeding has compiled into the device target and is part of the assembled app, but a physical-device first-launch copy and load have not yet been observed.

## Slice 2 verification and remaining M2 gates

- Arm64 iOS engine and app target: built successfully. Assembled runtime data: 7,397 files, 402,930,755 bytes; fixture manifest: six files, 307,812 bytes.
- Host engine fixture generation and all three save reload checks: passed.
- No iPhone/iPad install, GUI play-through, touch-only panel test, or in-flight visual verification was performed for this slice.
- Flight-loop, combat trials, audio/lifecycle checks, and final M2 gate acceptance remain open.
