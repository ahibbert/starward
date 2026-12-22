#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
WORK=$(CDPATH= cd -- "$ROOT/.." && pwd)
APP="$WORK/build/Starward.app"
rm -rf "$APP"
mkdir -p "$APP/shaders" "$APP/assets"
cp "$WORK/build/probe-native/StarwardM0Probe.app/StarwardM0Probe" "$APP/"
cp "$ROOT/ios/probe/Info.plist" "$APP/"
cp "$ROOT/images/ship/saryd runabout.png" "$APP/assets/ship.png"
cp "$ROOT/images/effect/acuit hit^0.png" "$APP/assets/effect.png"
cp "$ROOT/images/font/ubuntu18r.png" "$APP/assets/font.png"
cp "$ROOT"/shaders/*.vert "$ROOT"/shaders/*.frag "$APP/shaders/"
printf 'APPL????' > "$APP/PkgInfo"
echo "$APP"
