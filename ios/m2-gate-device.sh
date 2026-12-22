#!/bin/bash
set -eu
export HOME=/Users/aydinsareff-hibbert
W=/Volumes/Mac-Development/MacMini/starward
APP=$W/build/ios-engine-configure/endless-sky.app
PROFILE=/tmp/starward-dev.mobileprovision
IDENTITY=1D3FBBD2762DE7B0157CDEF3344AC6DA12B50755
DEVICE=${1:?device id required}
LABEL=${2:?short evidence label required}
STAGE=$HOME/starward-stage/app
ARTIFACTS=$W/artifacts
mkdir -p "$ARTIFACTS"
echo "=== M2 GATE $LABEL START $(date) ==="
rm -rf "$STAGE"
mkdir -p "$STAGE"
cp -R "$APP" "$STAGE/EndlessSky.app"
APP="$STAGE/EndlessSky.app"
security cms -D -i "$PROFILE" > /tmp/starward-profile.plist 2>/dev/null
python3 - <<'PY'
import plistlib
with open('/tmp/starward-profile.plist','rb') as f: p=plistlib.load(f)
e=p['Entitlements']; out={k:e[k] for k in ('application-identifier','com.apple.developer.team-identifier') if k in e}
out['get-task-allow']=True; out['keychain-access-groups']=e.get('keychain-access-groups',[])
with open('/tmp/starward-entitlements.plist','wb') as f: plistlib.dump(out,f)
PY
cp "$PROFILE" "$APP/embedded.mobileprovision"
codesign -f -s "$IDENTITY" --entitlements /tmp/starward-entitlements.plist --timestamp=none "$APP"
codesign -v "$APP"
xcrun devicectl device install app --device "$DEVICE" "$APP"
xcrun devicectl device process launch --device "$DEVICE" --terminate-existing --console com.pebblerocket.starward > "$ARTIFACTS/m2-gate-$LABEL-console.log" 2>&1 &
P=$!
sleep 12
xcrun devicectl device capture screenshot --device "$DEVICE" --destination "$ARTIFACTS/m2-gate-$LABEL.png" --timeout 30
sleep 15
kill "$P" 2>/dev/null || true
wait "$P" 2>/dev/null || true
echo "=== M2 GATE $LABEL CONSOLE ==="
cat "$ARTIFACTS/m2-gate-$LABEL-console.log"
echo "=== M2 GATE $LABEL END $(date) ==="
