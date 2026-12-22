# M0 iOS dependency lock

The package registry is vcpkg baseline `a3476c776ee5604e46bc6f71845a5e35026e1865` (vcpkg repository commit, checked out under `../tools/vcpkg`). The target triplet is the committed `arm64-ios` overlay in `ios/overlay-triplets`.

| Port | Requested | Resolved version / port tree | Result |
|---|---|---|---|
| sdl2 | 2.32.10 | 2.32.10, port-version 0 | built and installed for arm64-ios |
| libpng | baseline | 1.6.50, port-version 0 | built and installed for arm64-ios |
| libjpeg-turbo | baseline | 3.1.2, port-version 0 | built and installed for arm64-ios |
| zlib | transitive | 1.3.1, port-version 0 | built and installed for arm64-ios |

The versions and port-versions are from `versions/baseline.json` at the pinned vcpkg commit; successful arm64-ios installations are recorded in `../build/installed/vcpkg/status`. ABI hashes: libjpeg-turbo `212ce7d7f236af4b2fb1babf4b4668b04c312af484d7b2ad97385fbdea7ad09e`, zlib `f554e08e20f85b5018efe23d05844ef322b2552abcd90c122805897326828798`, libpng `d49b88cfca7367a9d32d8439c30ff0c7484a4284bcb0dd61336c4c3f59cafa3f`, SDL2 `2c3497be8fab1926a4a71a603abbcce9e3bbb0a0b0c2d0e59b6680429d15031f`. This probe manifest intentionally excludes audio and media ports; full engine linking is outside M0.
