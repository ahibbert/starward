#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
WORK=$(CDPATH= cd -- "$ROOT/.." && pwd)
TOOLS="$WORK/tools"
BUILD="$WORK/build"
VCPKG="$TOOLS/vcpkg"
export PATH="/Volumes/Mac-Development/MacMini/wesnoth-revival/tools/gnu/bin:/Volumes/Mac-Development/MacMini/wesnoth-revival/tools/pkgconfig/bin:/Volumes/Mac-Development/MacMini/wesnoth-revival/tools/cmake-3.31.6-macos-universal/CMake.app/Contents/bin:/Volumes/Mac-Development/MacMini/wesnoth-revival/tools:$PATH"
export ACLOCAL_PATH=/Volumes/Mac-Development/MacMini/wesnoth-revival/tools/gnu/share/aclocal
export TMPDIR="$BUILD/tmp"
export VCPKG_DOWNLOADS="$TOOLS/vcpkg-downloads"
export VCPKG_DEFAULT_BINARY_CACHE="$BUILD/cache"
cd "$ROOT/ios/manifest"
"$VCPKG/vcpkg" install --triplet arm64-ios \
  --overlay-triplets="$ROOT/ios/overlay-triplets" \
  --overlay-ports="$ROOT/ios/overlay-ports" \
  --x-install-root="$BUILD/installed" \
  --x-buildtrees-root="$BUILD/vcpkg-buildtrees" \
  --x-packages-root="$BUILD/vcpkg-packages" \
  --downloads-root="$VCPKG_DOWNLOADS"
