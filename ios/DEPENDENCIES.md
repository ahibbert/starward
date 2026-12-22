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
