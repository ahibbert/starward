# M0 iOS dependency lock

The package registry is vcpkg baseline `a3476c776ee5604e46bc6f71845a5e35026e1865` (vcpkg repository commit, checked out under `../tools/vcpkg`). The target triplet is the committed `arm64-ios` overlay in `ios/overlay-triplets`.

| Port | Requested | Resolved version / port tree | Result |
|---|---|---|---|
| sdl2 | 2.32.10 minimum | pending | Stage 1 running |
| libpng | baseline | pending | Stage 1 running |
| libjpeg-turbo | baseline | pending | Stage 1 running |

The vcpkg installed status file and build logs under `../build` are the resolution evidence. This probe manifest intentionally excludes audio and media ports; full engine linking is outside M0.
