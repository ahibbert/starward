#!/bin/bash
set -eu
export HOME=/Users/aydinsareff-hibbert
W=/Volumes/Mac-Development/MacMini/starward
APP=${APP:-$W/build/ios-engine-configure/endless-sky.app}
echo "APP_SOURCE=$APP"
PROFILE=/tmp/starward-dev.mobileprovision
IDENTITY=1D3FBBD2762DE7B0157CDEF3344AC6DA12B50755
DEVICE=${DEVICE:-00008140-000C31683A01801C}
STAGE=$HOME/starward-stage/app
echo "=== START $(date) ==="
rm -rf "$STAGE"; mkdir -p "$STAGE"; cp -R "$APP" "$STAGE/EndlessSky.app"; APP="$STAGE/EndlessSky.app"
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
xcrun devicectl device process launch --device "$DEVICE" --terminate-existing --console com.pebblerocket.starward > "$W/artifacts/m1-iphone-console.log" 2>&1 &
P=$!
# Capture while the app process is still presenting; devicectl terminates it
# when the console stream is closed below.
sleep 8
xcrun devicectl device capture screenshot --device "$DEVICE" --destination "$W/artifacts/m1-phonefit-after.png" --timeout 30
sleep 22
kill "$P" 2>/dev/null || true; wait "$P" 2>/dev/null || true
echo "=== LAUNCH OUTPUT ==="; cat "$W/artifacts/m1-iphone-console.log"
echo "=== END $(date) ==="
