#!/bin/bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/../../.." && pwd)"
SCRIPT=${1:?usage: run-replay.sh SCRIPT LABEL [SECONDS] [INTERVAL_SECONDS]}
LABEL=${2:?usage: run-replay.sh SCRIPT LABEL [SECONDS] [INTERVAL_SECONDS]}
DURATION=${3:-50}
INTERVAL=${4:-4}
DEVICE=${DEVICE:-00008140-000C31683A01801C}
BUNDLE_ID=com.pebblerocket.starward
OUT="$ROOT/artifacts/replay-$LABEL"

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
cp "$SCRIPT" "$OUT/replay-script.txt"

xcrun devicectl device copy to --device "$DEVICE" --domain-type appDataContainer \
	--domain-identifier "$BUNDLE_ID" --source "$SCRIPT" \
	--destination "Library/Application Support/starward-replay-v2/replay-script.txt"
xcrun devicectl device process launch --device "$DEVICE" --terminate-existing --console "$BUNDLE_ID" \
	> "$OUT/console.log" 2>&1 &
CONSOLE_PID=$!
trap 'kill "$CONSOLE_PID" 2>/dev/null || true; wait "$CONSOLE_PID" 2>/dev/null || true' EXIT

START=$(date +%s)
INDEX=0
while (( $(date +%s) - START < DURATION )); do
	INDEX=$((INDEX + 1))
	xcrun devicectl device capture screenshot --device "$DEVICE" \
		--destination "$OUT/screen-$(printf '%03d' "$INDEX").png" --timeout 30
	sleep "$INTERVAL"
done

xcrun devicectl device copy from --device "$DEVICE" --domain-type appDataContainer \
	--domain-identifier "$BUNDLE_ID" --source "Library/Application Support/starward-replay-v2/replay-log.txt" \
	--destination "$OUT/replay-log.txt"
kill "$CONSOLE_PID" 2>/dev/null || true
wait "$CONSOLE_PID" 2>/dev/null || true
trap - EXIT
echo "Evidence: $OUT"
