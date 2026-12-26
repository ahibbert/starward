#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
APP=${APP:?set APP to an existing simulator .app directory}
BIN="$APP/endless-sky"
[ -d "$APP" ] && [ -f "$BIN" ] || { echo "Invalid simulator app bundle" >&2; exit 1; }
PLATFORM=$(xcrun vtool -show-build "$BIN" | awk '/platform / {print $2; exit}')
[ "$PLATFORM" = IOSSIMULATOR ] || { echo "Invalid Starward app: expected an iOS simulator build" >&2; exit 1; }
if [ "${STARWARD_REQUIRE_REPLAY:-0}" = 1 ]; then
	strings "$BIN" | grep -q 'starward-replay-v2' || { echo "Replay instrumentation is missing" >&2; exit 1; }
fi
python3 - "$ROOT/ios/EndlessSky-Info.plist" "$APP/Info.plist" <<'PY'
import plistlib,sys
with open(sys.argv[1],'rb') as f: p=plistlib.load(f)
p['CFBundleIdentifier']='com.pebblerocket.starward'
p['CFBundleVersion']='0.11.13d26-sim'
p['CFBundleSupportedPlatforms']=['iPhoneSimulator']
p['DTPlatformName']='iphonesimulator'
p['MinimumOSVersion']='15.0'
p.pop('UIRequiredDeviceCapabilities', None)
with open(sys.argv[2],'wb') as f: plistlib.dump(p,f,fmt=plistlib.FMT_XML,sort_keys=False)
PY
/usr/libexec/PlistBuddy -c 'Print :CFBundleIdentifier' "$APP/Info.plist"
/usr/libexec/PlistBuddy -c 'Print :CFBundleSupportedPlatforms:0' "$APP/Info.plist"
echo SIMULATOR_ASSEMBLY_OK
