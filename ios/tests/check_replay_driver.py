#!/usr/bin/env python3
# Check the real SDL2 queue and synthetic dispatch without a device.
import hashlib
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import uuid

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT))
from ios.replay.check_session import check


def main():
    executable = Path(sys.argv[1]).resolve(strict=True)
    cases = [
        ("two", (ROOT / "ios/replay/scripts/05_two_thumb.txt").read_bytes(), 6),
        ("tap", b"at 20 tap 0.61 0.42 80 12\nat 60 down 0.3 0.6 22\nat 240 up 22\n", 4),
        ("reuse", b"at 0 tap 0.5 0.5\nat 90 down 0.2 0.3\nat 150 up\n", 4),
        ("held", b"at 0 down 0.3 0.4 88\n", 1),
    ]
    with tempfile.TemporaryDirectory(prefix="replay-driver-") as temp:
        for case, script, count in cases:
            directory = Path(temp) / case
            directory.mkdir()
            token = uuid.uuid4().hex
            (directory / "replay-script.txt").write_bytes(script)
            (directory / "replay-run-id.txt").write_text(token + "\n", encoding="ascii")
            manifest = directory / "run-manifest.json"
            manifest.write_text(json.dumps(dict(run_id=token, script="replay-script.txt",
                sha256=hashlib.sha256(script).hexdigest())), encoding="utf-8")
            subprocess.run([str(executable), str(ROOT), str(directory), str(count)], check=True, timeout=15)
            # The headless test deliberately makes no claims about panel transitions.
            errors = check(directory / "replay-log.txt", manifest, [], True)
            if errors:
                raise SystemExit(f"{case} failed: {errors}")
            print(f"{case} passed with {count} SDL contacts")


if __name__ == "__main__":
    main()
