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
        ("two", (ROOT / "ios/replay/scripts/05_two_thumb.txt").read_bytes(), 6, "clean"),
        ("tap", b"at 20 tap 0.61 0.42 80 12\nat 60 down 0.3 0.6 22\nat 240 up 22\n", 4, "clean"),
        ("reuse", b"at 0 tap 0.5 0.5\nat 90 down 0.2 0.3\nat 150 up\n", 4, "clean"),
        ("held", b"at 0 down 0.3 0.4 88\n", 1, "clean"),
        ("external", b"at 0 tap 0.5 0.5 80\n", 2, "external"),
    ]
    with tempfile.TemporaryDirectory(prefix="replay-driver-") as temp:
        for case, script, count, mode in cases:
            directory = Path(temp) / case
            directory.mkdir()
            token = uuid.uuid4().hex
            (directory / "replay-script.txt").write_bytes(script)
            (directory / "replay-run-id.txt").write_text(token + "\n", encoding="ascii")
            manifest = directory / "run-manifest.json"
            manifest.write_text(json.dumps(dict(run_id=token, script="replay-script.txt",
                sha256=hashlib.sha256(script).hexdigest())), encoding="utf-8")
            subprocess.run([str(executable), str(ROOT), str(directory), str(count), mode], check=True, timeout=15)
            log = (directory / "replay-log.txt").read_text(encoding="utf-8")
            if "startup-motion-drained count=1" not in log or not all(field in log for field in (
                    "startup-motion window=", "device=17", "buttons=1", "x=123", "y=234",
                    "rel=5,-3", "timestamp=")):
                raise SystemExit(f"{case}: startup motion was not fully recorded and drained\n{log}")
            # The headless test deliberately makes no claims about panel transitions.
            errors = check(directory / "replay-log.txt", manifest, [], True)
            if mode == "external":
                if not any("unsolicited or unmatched input" in error for error in errors):
                    raise SystemExit(f"{case}: checker did not reject blocked active desktop input: {errors}")
                if log.count("external-input type=") != 2:
                    raise SystemExit(f"{case}: expected blocked motion and click evidence")
            elif errors:
                raise SystemExit(f"{case} failed: {errors}")
            print(f"{case} passed with {count} SDL contacts; startup motion drained; "
                  + ("active desktop input blocked and checker rejected it" if mode == "external" else "clean replay"))


if __name__ == "__main__":
    main()
