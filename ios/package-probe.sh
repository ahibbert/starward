#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
WORK=$(CDPATH= cd -- "$ROOT/.." && pwd)
APP="$WORK/build/Starward.app"
rm -rf "$APP"
mkdir -p "$APP/shaders"
cp "$WORK/build/probe-native/StarwardM0Probe.app/StarwardM0Probe" "$APP/"
cp "$ROOT/ios/probe/Info.plist" "$APP/"
cp "$ROOT"/shaders/*.vert "$ROOT"/shaders/*.frag "$APP/shaders/"
printf 'APPL????' > "$APP/PkgInfo"
echo "$APP"
