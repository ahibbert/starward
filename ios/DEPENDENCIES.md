# Starward iOS dependency lock

Registry baseline: vcpkg commit `a3476c776ee5604e46bc6f71845a5e35026e1865`. The vcpkg checkout is `../tools/vcpkg`; arm64 iOS packages are installed under `../build/installed/arm64-ios` using the committed overlay triplet and SDL2 overlay.

## Resolved arm64-ios ports

| Port | Resolved version / port-version | Use and result |
|---|---:|---|
| sdl2 | 2.32.10#1 | Existing M0 UIScene overlay, installed |
| zlib | 1.3.1 | PNG/zip dependency, installed |
| libpng | 1.6.50 | Installed |
| libjpeg-turbo | 3.1.2 | Installed |
| libavif | 1.3.0 | Installed with the single `dav1d` AV1 decoder feature |
| dav1d | 1.5.1#1 | AV1 decoder for libavif, installed |
| libyuv | 1916 | libavif dependency, installed |
| openal-soft | 1.24.3#1 | Installed from the pinned upstream vcpkg port; Apple CoreAudio backend required and enabled |
| libmad | 0.16.4#4 | MP3 decoder, installed |
| libflac | 1.5.0 | Engine audio dependency, installed |
| libogg | 1.3.6#1 | FLAC dependency, installed |
| minizip | 1.3.1#1 | Installed |
| libuuid | 1.0.3#15 | Installed |
| fmt | 12.0.0 | OpenAL Soft dependency, installed |

OpenAL Soft configuration evidence is in `../build/vcpkg-buildtrees/openal-soft/arm64-ios-rel/CMakeCache.txt`: `ALSOFT_BACKEND_COREAUDIO=ON` and `ALSOFT_REQUIRE_COREAUDIO=ON`; the debug cache has the same values. Its generated `openal.pc` links static `-lopenal` plus Apple AudioToolbox, CoreFoundation and CoreAudio frameworks. This records the backend and declared platform link requirements; final app link validation belongs to the engine-build slice. OpenAL Soft is LGPL-2.0-or-later; retain notices and provide the corresponding relinking materials/source as required when distributing a binary.

## Full-engine device configure

Configured successfully (configure/generate only; the engine was not built) into `../build/ios-engine-configure` with CMake 3.31.6, `CMAKE_SYSTEM_NAME=iOS`, `CMAKE_OSX_SYSROOT=iphoneos`, arm64, SDL2, `ES_GLES=ON`, `ES_USE_SYSTEM_LIBRARIES=OFF`, `ES_STEAM=OFF`, `ES_CREATE_BUNDLE=OFF`, and `BUILD_TESTING=OFF`. The iOS GLES branch links the SDK OpenGLES framework directly; GLEW discovery is excluded by the existing `if(NOT APPLE)` guard. Generated Ninja files contain `-framework OpenGLES`.

## M1 slice 2 — arm64 engine and assembled bundle

- Changed `EndlessSkyLib` from an object library to a static library. It publicly exports `ExternalLibraries`, so SDL2, PNG/JPEG, AVIF, OpenAL Soft, minizip, FLAC, libmad, UUID, pthread and native OpenGLES framework requirements propagate to the executable.
- Moved reusable game startup and frame-loop implementation from `source/main.cpp` to `source/Application.cpp` / `source/Application.h`. Desktop `source/main.cpp` remains a thin entry wrapper; `source/ios/main.cpp` provides the single SDL UIScene `SDL_main` entry point.
- Added an iOS-specific OpenGLES include in `source/opengl.h`; the first full build exposed the desktop-only `<OpenGL/gl3.h>` include. No other iOS source workaround was needed for this compile/link slice.
- Full arm64 device engine build succeeded. The output is `../build/ios-engine-configure/endless-sky.app/endless-sky`; static engine archive is `../build/ios-engine-configure/source/libEndlessSkyLib.a`. Link emitted only a duplicate `-lpthread` warning.
- Assembled the app bundle with all tracked runtime files from `data/`, `images/`, `shaders/` and `sounds/`: 7,397 files, 402,930,755 bytes before notices. Plan reference is 402,939,522 bytes, a measured difference of -8,767 bytes. No runtime files were excluded. Added `copyright`, `license.txt`, and `changelog` (759,179 bytes combined); app payload including these notices is 403,689,934 bytes, excluding the generated manifest and executable. The complete per-file size/SHA-256 manifest is `../build/ios-engine-configure/endless-sky.app/content-manifest.tsv`.
- Host decode checks used files from the assembled bundle: JPEG `images/land/space2.jpg` (720x360) and PNG `images/ship/saryd runabout.png` (90x110) converted with `sips`; WAV `sounds/plankton bite.wav` and MP3 `sounds/ambient/machinery.mp3` converted to CAF with `afconvert`. Outputs are retained under `../build/ios-engine-configure/decode-proof/`.
- No signing or installation was performed in this slice.
