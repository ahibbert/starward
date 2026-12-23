#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
APP=${APP:-"$ROOT/../build/ios-engine-configure/endless-sky.app"}
for dir in data images shaders sounds; do
  rm -rf "$APP/$dir"
  cp -R "$ROOT/$dir" "$APP/$dir"
done
for file in copyright license.txt changelog credits.txt keys.txt; do cp "$ROOT/$file" "$APP/$file"; done
rm -rf "$APP/m2-fixtures"
cp -R "$ROOT/ios/fixtures/endless-sky" "$APP/m2-fixtures"
cp "$ROOT/ios/EndlessSky-Info.plist" "$APP/Info.plist"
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
fixture_rows=[]
for d in ('saves','pilots'):
 for p in sorted((app/'m2-fixtures'/d).rglob('*')):
  if p.is_file(): fixture_rows.append((p.relative_to(app).as_posix(),p.stat().st_size,hashlib.sha256(p.read_bytes()).hexdigest()))
fixture_manifest=app/'m2-fixtures-manifest.tsv'
fixture_manifest.write_text('path\tbytes\tsha256\n'+''.join(f'{a}\t{b}\t{c}\n' for a,b,c in fixture_rows))
print(f'M2_FIXTURE_FILES={len(fixture_rows)} M2_FIXTURE_BYTES={sum(b for _,b,_ in fixture_rows)}')
print(f'M2_FIXTURE_MANIFEST={fixture_manifest}')
PY
