#!/bin/bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/../../.." && pwd)"
SCRIPT=${1:?usage: run-replay.sh SCRIPT LABEL [SECONDS] [INTERVAL_SECONDS]}
LABEL=${2:?usage: run-replay.sh SCRIPT LABEL [SECONDS] [INTERVAL_SECONDS]}
DURATION=${3:-50}
INTERVAL=${4:-4}
DEVICE=${DEVICE:?set DEVICE to the intended device UDID}
BUNDLE_ID=com.pebblerocket.starward
OUT="$ROOT/artifacts/replay-$LABEL"
PREFLIGHT="$(dirname "$0")/preflight.py"

if [[ ! -f "$SCRIPT" ]]; then
	echo "script not found: $SCRIPT" >&2
	exit 2
fi
if [[ ! "$LABEL" =~ ^[A-Za-z0-9._-]+$ ]]; then
	echo "label may contain only letters, numbers, dot, underscore and dash" >&2
	exit 2
fi
mkdir -p "$ROOT/artifacts"
mkdir "$OUT" || { echo "Choose an unused evidence label" >&2; exit 2; }
query_app() {
	local json parsed
	json=$(mktemp "$OUT/device-app.XXXXXX")
	if ! xcrun devicectl device info apps --device "$1" --bundle-id "$BUNDLE_ID" \
		--timeout 15 --json-output "$json" >/dev/null; then
		rm -f "$json"
		echo "Installed-app preflight query failed" >&2
		return 1
	fi
	if ! parsed=$(python3 "$PREFLIGHT" "$json"); then
		rm -f "$json"
		return 1
	fi
	rm -f "$json"
	printf '%s\n' "$parsed"
}
FIRST=$(query_app "$DEVICE") || exit 2
RESOLVED_DEVICE=${FIRST%%$'\t'*}
INSTALL_URL=${FIRST#*$'\t'}
if [[ -z "$RESOLVED_DEVICE" || -z "$INSTALL_URL" ]]; then
	echo "Installed-app preflight returned incomplete identity" >&2
	exit 2
fi
cp "$SCRIPT" "$OUT/replay-script.txt"
RUN_ID=$(uuidgen | tr '[:upper:]' '[:lower:]' | tr -d '-')
printf '%s\n' "$RUN_ID" > "$OUT/replay-run-id.txt"
python3 - "$OUT" "$RUN_ID" <<'PY'
import hashlib
import json
import sys
from pathlib import Path
out = Path(sys.argv[1])
script = (out / "replay-script.txt").read_bytes()
(out / "run-manifest.json").write_text(json.dumps({
    "run_id": sys.argv[2], "script": "replay-script.txt",
    "sha256": hashlib.sha256(script).hexdigest()
}, indent=2) + "\n", encoding="utf-8")
PY

xcrun devicectl device copy to --device "$RESOLVED_DEVICE" --domain-type appDataContainer \
	--domain-identifier "$BUNDLE_ID" --source "$OUT/replay-script.txt" \
	--destination "Library/Application Support/starward-replay-v2/replay-script.txt"
xcrun devicectl device copy to --device "$RESOLVED_DEVICE" --domain-type appDataContainer \
	--domain-identifier "$BUNDLE_ID" --source "$OUT/replay-run-id.txt" \
	--destination "Library/Application Support/starward-replay-v2/replay-run-id.txt"
SECOND=$(query_app "$RESOLVED_DEVICE") || exit 2
if [[ "$SECOND" != "$FIRST" ]]; then
	echo "Installed device or app changed during replay preparation" >&2
	exit 2
fi
xcrun devicectl device process launch --device "$RESOLVED_DEVICE" --terminate-existing --console "$BUNDLE_ID" \
	-- "--starward-replay-run=$RUN_ID" \
	> "$OUT/console.log" 2>&1 &
CONSOLE_PID=$!
trap 'kill "$CONSOLE_PID" 2>/dev/null || true; wait "$CONSOLE_PID" 2>/dev/null || true' EXIT

START=$(date +%s)
INDEX=0
while (( $(date +%s) - START < DURATION )); do
	INDEX=$((INDEX + 1))
	xcrun devicectl device capture screenshot --device "$RESOLVED_DEVICE" \
		--destination "$OUT/screen-$(printf '%03d' "$INDEX").png" --timeout 30
	sleep "$INTERVAL"
done

xcrun devicectl device copy from --device "$RESOLVED_DEVICE" --domain-type appDataContainer \
	--domain-identifier "$BUNDLE_ID" --source "Library/Application Support/starward-replay-v2/replay-log.txt" \
	--destination "$OUT/replay-log.txt"
kill "$CONSOLE_PID" 2>/dev/null || true
wait "$CONSOLE_PID" 2>/dev/null || true
trap - EXIT
echo "Evidence: $OUT"
