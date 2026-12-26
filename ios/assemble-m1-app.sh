#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
APP=${APP:-"$ROOT/../build/ios-engine-configure/endless-sky.app"}
case "$APP" in
  /*.app) test -d "$APP" && test ! -L "$APP" || exit 2 ;;
  *) echo "APP must point to an existing absolute .app directory" >&2; exit 2 ;;
esac
python3 "$ROOT/ios/verify_device_binary.py" "$APP/endless-sky" "$ROOT/ios/EndlessSky-Info.plist"
# Validate every root input and destination before touching the assembled app.
root_files="copyright license.txt changelog credits.txt keys.txt"
for file in $root_files; do
  if [ ! -f "$ROOT/$file" ] || [ -L "$ROOT/$file" ] || [ ! -s "$ROOT/$file" ]; then
    echo "Missing, empty, linked or non-regular root input: $ROOT/$file" >&2
    exit 2
  fi
  if [ -e "$APP/$file" ] || [ -L "$APP/$file" ]; then
    if [ ! -f "$APP/$file" ] || [ -L "$APP/$file" ]; then
      echo "Root destination is linked or non-regular: $APP/$file" >&2
      exit 2
    fi
  fi
done
# Reject ambiguous binaries before replacing any bundled resources.
variant=$(python3 - "$APP" <<'PY'
from pathlib import Path
import subprocess, sys
app = Path(sys.argv[1])
binary = app / "endless-sky"
markers = (b"starward-replay-v2", b"replay-script.txt", b"replay-run-id.txt",
           b"session-start protocol=2")
data = binary.read_bytes()
present = [marker in data for marker in markers]
if any(present) and not all(present):
    raise SystemExit("partial replay markers; refusing app assembly")
diagnostic = all(present)
if diagnostic:
    try:
        symbols = subprocess.run(["nm", str(binary)], check=True, capture_output=True, text=True).stdout
    except (OSError, subprocess.CalledProcessError) as error:
        raise SystemExit(f"cannot verify replay launch support: {error}")
    if "12ReplayDriver15ConfigureLaunch" not in symbols:
        raise SystemExit("replay markers lack ConfigureLaunch launch-support symbol")
print("replay" if diagnostic else "standard")
PY
)
# Only explicitly requested validation builds receive disposable profiles.
# Check every input before touching an existing assembled bundle.
fixtures=${STARWARD_M2_FIXTURE_DIR:-}
if [ -n "$fixtures" ]; then
  for group in saves pilots; do
    for pilot in "M2v2 Intro Pilot" "M2v2 Sparrow Combat" "M2v2 Carrier Combat" "M2v2 Intro Repeat" "M2v2 Barge Negative"; do
      path="$fixtures/$group/$pilot.txt"
      if [ ! -f "$path" ] || [ ! -s "$path" ] || [ -L "$path" ]; then
        echo "Missing, empty or linked validation profile: $path" >&2
        exit 2
      fi
    done
  done
fi
# Stage the notices set before changing any resources in the assembled app.
vcpkg_installed=${STARWARD_VCPKG_INSTALLED_DIR:-"$ROOT/../build/installed/arm64-ios"}
notice_stage="$APP/.third-party-notices.stage"
rm -rf "$notice_stage"
python3 "$ROOT/ios/package-notices.py" "$ROOT/ios/DEPENDENCIES.md" \
	"$vcpkg_installed" "$notice_stage"
for dir in data images shaders sounds; do
  rm -rf "$APP/$dir"
  cp -R "$ROOT/$dir" "$APP/$dir"
done
for file in $root_files; do cp "$ROOT/$file" "$APP/$file"; done
rm -rf "$APP/m2-fixtures"
rm -f "$APP/m2-fixtures-manifest.tsv"
if [ -n "$fixtures" ]; then
  for group in saves pilots; do
    mkdir -p "$APP/m2-fixtures/$group"
    for pilot in "M2v2 Intro Pilot" "M2v2 Sparrow Combat" "M2v2 Carrier Combat" "M2v2 Intro Repeat" "M2v2 Barge Negative"; do
      cp "$fixtures/$group/$pilot.txt" "$APP/m2-fixtures/$group/"
    done
  done
fi
cp "$ROOT/ios/EndlessSky-Info.plist" "$APP/Info.plist"
rm -rf "$APP/third-party-notices"
mv "$notice_stage" "$APP/third-party-notices"
if [ "$variant" = replay ]; then
  python3 - "$APP/Info.plist" <<'PY'
import plistlib, sys
from pathlib import Path
path = Path(sys.argv[1])
info = plistlib.loads(path.read_bytes())
info["CFBundleVersion"] = "0.11.13d26"
path.write_bytes(plistlib.dumps(info, sort_keys=False))
PY
fi
echo "APP_VARIANT=$variant"
python3 - "$ROOT" "$APP" <<'PY'
from pathlib import Path
import hashlib,sys
root,app=map(Path,sys.argv[1:])
rows=[]
for d in ('data','images','shaders','sounds'):
 for p in sorted((app/d).rglob('*')):
  if p.is_file(): rows.append((p.relative_to(app).as_posix(),p.stat().st_size,hashlib.sha256(p.read_bytes()).hexdigest()))
manifest=app/'content-manifest.tsv'
manifest.write_text('path\tbytes\tsha256\n'+''.join(f'{a}\t{b}\t{c}\n' for a,b,c in rows))
print(f'RUNTIME_FILES={len(rows)} RUNTIME_BYTES={sum(b for _,b,_ in rows)}')
print(f'MANIFEST={manifest}')
if not (app/'m2-fixtures').is_dir():
 print('M2_FIXTURE_FILES=0')
 sys.exit(0)
fixture_rows=[]
for d in ('saves','pilots'):
 for p in sorted((app/'m2-fixtures'/d).rglob('*')):
  if p.is_file(): fixture_rows.append((p.relative_to(app).as_posix(),p.stat().st_size,hashlib.sha256(p.read_bytes()).hexdigest()))
fixture_manifest=app/'m2-fixtures-manifest.tsv'
fixture_manifest.write_text('path\tbytes\tsha256\n'+''.join(f'{a}\t{b}\t{c}\n' for a,b,c in fixture_rows))
print(f'M2_FIXTURE_FILES={len(fixture_rows)} M2_FIXTURE_BYTES={sum(b for _,b,_ in fixture_rows)}')
print(f'M2_FIXTURE_MANIFEST={fixture_manifest}')
PY
