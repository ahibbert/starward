# iOS touch replay tooling

This tooling is an opt-in device test aid for reproducing touch sequences against the real Endless Sky UI. It is compiled only for iOS SDL2/OpenGL ES builds configured with `-DSTARWARD_REPLAY_TOOLS=ON`. The option defaults to `OFF`; with it off, the driver source is not compiled, its hooks and panel labels are not defined, and the shipped executable contains no replay tooling strings. Keep the normal `build/ios-engine-configure` tree configured with the default option and use `build/ios-replay` for replay builds.

The driver starts after game data and the SDL window are initialized and just before the UI loop. Script time zero is therefore driver startup, not process creation. If `replay-script.txt` is absent from `Files::Config()`, the driver has no log file, pushes no events, and does no ongoing work. `Files::Config()` is the same per-app data container that contains the `saves/` directory.

Replay is armed only when the process launch includes exactly one valid `--starward-replay-run=<run-id>` argument matching the stored run ID. The runner supplies this explicit consent after copying the script snapshot and run token. Ordinary app launches, missing or malformed consent, duplicate flags, and mismatched IDs leave replay storage and normal input untouched. Keep this opt-in argument out of ordinary launches.

The replay assembly script stamps an app as `CFBundleVersion=0.11.4d17` only when all four replay storage/session markers and the unstripped `ConfigureLaunch` symbol are present. Partial markers or missing launch support fail assembly. Clean and owner app plists retain the standard version. The runner requires an explicit `DEVICE`, checks the installed bundle version and installation URL before writing either replay file, and repeats the check before launch. It pins subsequent operations to the resolved device identifier and aborts on a failed, ambiguous, or changed app/device result. This guards against targeting another installed variant; it does not install or sign an app.

When explicitly armed, the driver logs protocol version, run token, and exact script bytes in hexadecimal, then records the sorted expanded schedule, including generated tap/key releases. Each successful push is matched to the original event at SDL dequeue by exact payload and a run-specific negative touch ID. The iOS event path records delivery to `MobileTouch` or the legacy UI, or a reason for ignoring a dequeued event, before early exits. A terminal completion receipt is emitted only after all scheduled items have run and every pushed input is accounted for. Logs append to `replay-log.txt`; only the host evidence folder is fresh per run.

Script times must be nondecreasing in source order. Down/move/up use normalized coordinates; IDs default to 1. Moves require an active down, duplicate downs remain schedulable for lost-release cases, reused IDs after release are supported, and a final held finger is intentional when the script omits its release. Keys synthesize SDL key down and up. Touch-only checking rejects them.

## Replay-only performance markers

An armed diagnostic launch logs `startup-load ms=...` when the replay driver becomes ready. This is process launch configuration through replay-driver construction, before the first scripted event; it is not a cold-start-to-first-render benchmark. At clean completion, it also logs `frame-profile frames=... median_ms=... p95_ms=... worst_ms=...` for recorded game-loop frame durations during that run. The profile includes the fixed frame wait and is useful for comparative synthetic runs using the same device, build, script and capture cadence. These fields and hooks compile only with `STARWARD_REPLAY_TOOLS`; the shipping build remains OFF.

## Script format

One command per line. Lines beginning with `#` and blank lines are ignored. Times are nonnegative milliseconds since driver startup.

```text
at 0 mark title-start
at 1200 key Return
at 2500 down 0.82 0.88
at 3000 move 0.78 0.82
at 3500 up
at 5000 tap 0.76 0.84 110
at 6000 down 0.25 0.75 11
at 6020 down 0.75 0.75 22
at 6100 move 0.30 0.70 11
at 6120 up 22
at 6150 up 11
```

- `at <ms> tap <x> <y> [hold_ms] [finger_id]` sends finger down and up at one normalized point. The default hold is 90 ms and the default ID is 1.
- `at <ms> down <x> <y> [finger_id]`, `move <x> <y> [finger_id]`, and `up [finger_id]` let a script describe one or more drags or omit a release. Coordinates must be between 0 and 1 inclusive. `up` requires a prior `down` for that ID and reuses its most recently scripted coordinates.
- `at <ms> key <SDL key name>` sends key down and key up 80 ms apart. Names are accepted by `SDL_GetKeyFromName`, for example `Escape` and `Return`.
- `at <ms> mark <label>` writes a labelled log entry without sending an input event.

Commands with the same due time retain their source order. Unrecognized or extra fields are logged as `script-error` and that line is skipped. Deliberately leaving a finger down is supported; a new down on the same ID requires release first. Script logs show scheduling and panel-stack observations; they do not prove that SDL delivered an event to a particular widget or that a user-visible action completed.

## Build and install

Configure an isolated build tree with the existing pinned iOS dependencies:

```sh
cmake -S src -B build/ios-replay -G Ninja \
  -DCMAKE_MAKE_PROGRAM="$PWD/tools/ninja" \
  -DCMAKE_TOOLCHAIN_FILE="$PWD/tools/vcpkg/scripts/buildsystems/vcpkg.cmake" \
  -DVCPKG_INSTALLED_DIR="$PWD/build/installed" \
  -DVCPKG_TARGET_TRIPLET=arm64-ios \
  -DCMAKE_SYSTEM_NAME=iOS -DCMAKE_OSX_SYSROOT=iphoneos -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET=15.0 \
  -DES_GLES=ON -DES_USE_VCPKG=ON -DES_USE_SYSTEM_LIBRARIES=OFF \
  -DBUILD_TESTING=OFF -DSTARWARD_REPLAY_TOOLS=ON
cmake --build build/ios-replay --target endless-sky -j4
APP="$PWD/build/ios-replay/endless-sky.app" sh src/ios/assemble-m1-app.sh
```

Use the established GUI signing route with the exact assembled replay package, explicit physical device and a new private install receipt. Never use the legacy default install target. For flight evidence, assemble with `STARWARD_M2_FIXTURE_DIR` pointing at the [generated five-pair store](../fixtures/README.md). Preserve the unscripted app for restoration. Confirm the device is free and unlocked, and serialize all signing, installation, testing and recovery on that device.

## Run and collect evidence

Set `DEVICE` to the selected identifier. The runner checks the installed diagnostic version, pins the resolved device, then checks the same installation URL and version again before launch. A version identifies the variant only. Record the exact signed hash and installation receipt for the test separately. Avoid device activity during a run. Restore the unscripted fixture build before owner testing.

```sh
DEVICE="$SELECTED_DEVICE" src/ios/replay/run-replay.sh /path/to/script.txt panel-exit 50 4
```

The runner copies the script to `Library/Application Support/starward-replay-v2/replay-script.txt` beside the `saves/` directory in the app data container, launches with console attached, captures screenshots at the requested interval, and pulls `Library/Application Support/starward-replay-v2/replay-log.txt`. Output goes to `artifacts/replay-<label>/` with `console.log`, numbered PNGs, and the pulled replay log. Keep these local artifacts out of commits.

Check the newest session in the cumulative log against its immutable snapshot and run manifest so an older pass, reused basename, or changed script bytes cannot mask the actual run:

```sh
python3 src/ios/replay/check_session.py artifacts/replay-two-thumb/replay-log.txt \
  artifacts/replay-two-thumb/run-manifest.json \
  --touch-only --expect menu:MenuPanel --expect game:MainPanel
```

The command above illustrates a menu-to-flight route. The bundled two-thumb sample only supplies concurrent contacts. It cannot navigate from a cold launch or prove a passenger trip. Declare the foreground transitions for the actual script and initial state. A starting panel may be visible before input. Later transitions must follow an acknowledged press. When there is just one expectation, use a new foreground destination. Background panels do not count.

For a multi-action journey, bind each destination to the specific press that should precede it. For example, if the scheduled DOWN sequences are 0 and 2, use `--expect menu:MenuPanel --expect menu:LoadPanel@0 --expect game:MainPanel@2`. Use the actual schedule indices, including any marks. An anchor must be an acknowledged DOWN in the same run. A panel that already appeared before that press cannot satisfy it. Unqualified names check foreground order after the first accepted press only.

A handled press can replace its owner before the release. The driver records the owner change against the original sequence and absorbs the matching release without sending it to the new panel. If the same panel receives a release but has no release action, the driver records it as unconsumed. Both paths require a matching accepted press with the same touch, finger and window. Other missing captures are errors unless explicitly declared for a cancellation test. Original mouse and text events invalidate a touch-only run. Text contents are omitted.

Declare every panel transition required by the scenario using observed diagnostic kinds. The checker verifies run token and exact bytes, ordered schedule and marks, exact successful-push/dequeue payload pairs, one dispatch or scenario-allowed ignore per contact, terminal completion, and ordered panel transitions. It rejects unsolicited input, parse errors, failed pushes, missing/duplicate receipts and synthetic keys in touch-only runs. Delivery evidence does not establish hit testing or successful widget semantics.

For fixture packaging, a gate profile root can be selected with `STARWARD_M2_FIXTURE_DIR=/path/to/profile`; otherwise no fixtures are assembled. The profile root is expected to contain the documented `pilots/` and `saves/` inputs.

## Shipped-binary separation check

Build and assemble the ordinary app from `build/ios-engine-configure` with `STARWARD_REPLAY_TOOLS=OFF` (the default). The acceptance scan is:

```sh
strings build/ios-engine-configure/endless-sky.app/endless-sky | rg -i 'PROBE|KBDIAG|REPLAY'
```

It must produce no matches. The option-off build does not compile the driver or its guarded panel labels and hooks. If an upstream string ever causes a match, identify its owning symbol/string in the log and add a narrower scan for this tooling's distinctive strings.

### Host producer test

Build ios/tests/replay-producer.cpp and source/ReplayDriver.cpp with STARWARD_REPLAY_TOOLS, SDL2 and the host engine library. Run python3 -B ios/tests/check_replay_driver.py /absolute/path/to/the/test-binary from the repository. The dummy video driver provides a real hidden SDL window and event queue. The dispatch sink is synthetic, so the test checks script and event fidelity only. For an intentional cancellation the manifest must declare the exact sequence and reason in an allowed_ignored object, e.g. {"5":"missing-capture"}. Normal runs allow none.

### Optional Intro fixture verification

The normal checker remains input-only. To bind replay input evidence to the fixture receipts in the newest session, add `--intro intro` or `--intro repeat`. Full runs require ordered `accept`, `takeoff`, `land`, and paid `complete` records. Use `--resumed` only when the run begins from a previously accepted Intro and therefore starts with `resume`. `--through-takeoff` is an explicitly partial check that requires only the first two records. Both modifiers require `--intro`.

For example, append `--intro intro` to the normal `check_session.py` command for a fresh Intro trip, or `--intro intro --resumed` for a resumed trip. For the isolated fare, the balance at landing must match the recorded prepayment balance. Completion requires a successful action, a 10,000-credit increase and a matching final balance. Verify save and reload independently. A background event cancels the script for that launch, including pending contacts. Start a new run after returning to the foreground.
