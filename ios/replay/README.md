# iOS touch replay tooling

This tooling is an opt-in device test aid for reproducing touch sequences against the real Endless Sky UI. It is compiled only for iOS SDL2/OpenGL ES builds configured with `-DSTARWARD_REPLAY_TOOLS=ON`. The option defaults to `OFF`; with it off, the driver source is not compiled, its hooks and panel labels are not defined, and the shipped executable contains no replay tooling strings. Keep the normal `build/ios-engine-configure` tree configured with the default option and use `build/ios-replay` for replay builds.

The driver starts after game data and the SDL window are initialized and just before the UI loop. Script time zero is therefore driver startup, not process creation. If `replay-script.txt` is absent from `Files::Config()`, the driver has no log file, pushes no events, and does no ongoing work. `Files::Config()` is the same per-app data container that contains the `saves/` directory.

When a script exists, each scheduled command is logged and pushed through `SDL_PushEvent`. Finger commands use one synthetic primary finger, normalized SDL window coordinates, and the same `SDL_FINGER*` conversion already used for physical input. Key commands synthesize SDL key down and up. The application handles every event in its ordinary pump. The driver also logs menu and game stack changes with depth and the top panel kind, plus window and logical dimensions on resize and background/foreground lifecycle events. It appends to `replay-log.txt`; the host runner clears only its local evidence folder, not device config data.

## Script format

One command per line. Lines beginning with `#` and blank lines are ignored. Times are nonnegative milliseconds since driver startup.

```text
at 0 mark title-start
at 1200 key Return
at 2500 down 0.82 0.88
at 3000 move 0.78 0.82
at 3500 up
at 5000 tap 0.76 0.84 110
```

- `at <ms> tap <x> <y> [hold_ms]` sends finger down and up at one normalized point. The default hold is 90 ms.
- `at <ms> down <x> <y>`, `move <x> <y>`, and `up` let a script describe a drag or omit a release. Coordinates must be between 0 and 1 inclusive.
- `at <ms> key <SDL key name>` sends key down and key up 80 ms apart. Names are accepted by `SDL_GetKeyFromName`, for example `Escape` and `Return`.
- `at <ms> mark <label>` writes a labelled log entry without sending an input event.

Commands with the same due time retain their source order. The synthetic finger ID is 1. Deliberately leaving a finger down is supported; a later down can exercise the application's lost-release recovery.

## Build and install

Configure an isolated build tree with the existing pinned iOS dependencies:

```sh
cmake -S src -B build/ios-replay -G Ninja \
  -DCMAKE_MAKE_PROGRAM="$PWD/tools/ninja" \
  -DCMAKE_TOOLCHAIN_FILE="$PWD/tools/vcpkg/scripts/buildsystems/vcpkg.cmake" \
  -DVCPKG_INSTALLED_DIR="$PWD/build/installed" \
  -DVCPKG_TARGET_TRIPLET=arm64-ios \
  -DCMAKE_SYSTEM_NAME=iOS -DCMAKE_OSX_SYSROOT=iphoneos -DCMAKE_OSX_ARCHITECTURES=arm64 \
  -DES_GLES=ON -DES_USE_VCPKG=ON -DES_USE_SYSTEM_LIBRARIES=OFF \
  -DBUILD_TESTING=OFF -DSTARWARD_REPLAY_TOOLS=ON
cmake --build build/ios-replay --target endless-sky -j4
APP="$PWD/build/ios-replay/endless-sky.app" sh src/ios/assemble-m1-app.sh
```

To use the existing GUI signing/install route, pass the bundle path to the existing LaunchAgent for that run. Its default remains `build/ios-engine-configure/endless-sky.app`. In a GUI login shell where `launchctl setenv` reaches the `gui/501` domain, use:

```sh
launchctl setenv APP "$PWD/build/ios-replay/endless-sky.app"
launchctl kickstart -k gui/501/io.starward.sign
# Wait for the sign/install log to report successful install and launch.
launchctl unsetenv APP
```

If `launchctl setenv` is issued from a non-GUI bootstrap domain, temporarily add `APP` under the LaunchAgent's `EnvironmentVariables`, boot out and bootstrap that same `io.starward.sign` job, kickstart it, then restore the original plist and bootstrap it again. Do not leave the override in place after install.

The iPhone is the default device. Set `DEVICE` to the iPad UDID to target the iPad instead.

## Run and collect evidence

```sh
src/ios/replay/run-replay.sh /path/to/script.txt panel-exit 50 4
DEVICE=00008122-001848C43A9A801C src/ios/replay/run-replay.sh /path/to/script.txt ipad-panel-exit 50 4
```

The runner copies the script to `Library/Application Support/endless-sky/replay-script.txt` beside the `saves/` directory in the app data container, launches with console attached, captures screenshots at the requested interval, and pulls `Library/Application Support/endless-sky/replay-log.txt`. Output goes to `artifacts/replay-<label>/` with `console.log`, numbered PNGs, and the pulled replay log. Keep these local artifacts out of commits.

## Shipped-binary separation check

Build and assemble the ordinary app from `build/ios-engine-configure` with `STARWARD_REPLAY_TOOLS=OFF` (the default). The acceptance scan is:

```sh
strings build/ios-engine-configure/endless-sky.app/endless-sky | rg -i 'PROBE|KBDIAG|REPLAY'
```

It must produce no matches. The option-off build does not compile the driver or its guarded panel labels and hooks. If an upstream string ever causes a match, identify its owning symbol/string in the log and add a narrower scan for this tooling's distinctive strings.
