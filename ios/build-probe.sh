#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
WORK=$(CDPATH= cd -- "$ROOT/.." && pwd)
export PATH=/Volumes/Mac-Development/MacMini/wesnoth-revival/tools/cmake-3.31.6-macos-universal/CMake.app/Contents/bin:/Volumes/Mac-Development/MacMini/wesnoth-revival/tools:/usr/bin:/bin
export TMPDIR="$WORK/build/tmp"
cmake -S "$ROOT/ios/probe" -B "$WORK/build/probe-native" -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$WORK/tools/vcpkg/scripts/buildsystems/vcpkg.cmake" \
  -DVCPKG_TARGET_TRIPLET=arm64-ios -DVCPKG_INSTALLED_DIR="$WORK/build/installed" \
  -DVCPKG_MANIFEST_MODE=OFF -DVCPKG_CHAINLOAD_TOOLCHAIN_FILE="$ROOT/ios/toolchain-ios.cmake" \
  -DCMAKE_BUILD_TYPE=Release
cmake --build "$WORK/build/probe-native" --parallel 8
