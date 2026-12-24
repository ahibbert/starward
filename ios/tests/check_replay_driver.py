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
        ("interrupt-due", b"at 0 down 0.5 0.5 11\nat 0 up 11\nat 900 tap 0.6 0.6 30\n", 0, "interrupt-due"),
        ("interrupt-no-resume", b"at 900 tap 0.5 0.5 30\n", 0, "interrupt-no-resume"),
        ("ordinary-missing", b"at 0 tap 0.5 0.5 30\n", 0, "ordinary-missing"),
        ("ordinary-mismatch", b"at 0 tap 0.5 0.5 30\n", 0, "ordinary-mismatch"),
        ("ordinary-malformed", b"at 0 tap 0.5 0.5 30\n", 0, "ordinary-malformed"),
        ("ordinary-duplicate", b"at 0 tap 0.5 0.5 30\n", 0, "ordinary-duplicate"),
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
            command = [str(executable), str(ROOT), str(directory), str(count), mode]
            if mode.startswith("ordinary-"):
                if mode == "ordinary-mismatch":
                    command.append("--starward-replay-run=" + "f" * 32)
                elif mode == "ordinary-malformed":
                    command.append("--starward-replay-run=bad")
                elif mode == "ordinary-duplicate":
                    command.extend(("--starward-replay-run=" + token, "--starward-replay-run=" + token))
            else:
                command.append("--starward-replay-run=" + token)
            sentinel = b"sentinel log must not be touched\n"
            (directory / "replay-log.txt").write_bytes(sentinel)
            subprocess.run(command, check=True, timeout=15)
            if mode.startswith("ordinary-"):
                if (directory / "replay-log.txt").read_bytes() != sentinel:
                    raise SystemExit(f"{case}: inactive launch mutated replay log")
                print(f"{case} passed with zero replay contacts and unchanged log")
                continue
            log = (directory / "replay-log.txt").read_text(encoding="utf-8")
            if "startup-motion-drained count=1" not in log or not all(field in log for field in (
                    "startup-motion window=", "device=17", "buttons=1", "x=123", "y=234",
                    "rel=5,-3", "timestamp=")):
                raise SystemExit(f"{case}: startup motion was not fully recorded and drained\n{log}")
            # The headless test deliberately makes no claims about panel transitions.
            errors = check(directory / "replay-log.txt", manifest, [], True)
            if mode.startswith("interrupt"):
                if not any("background interruption" in error for error in errors):
                    raise SystemExit(f"{case}: checker did not reject background interruption: {errors}")
                if "script-error " in log or " complete " in log or "session-error background-interrupted" not in log:
                    raise SystemExit(f"{case}: interruption did not suppress completion")
                if "dispatch seq=" in log:
                    raise SystemExit(f"{case}: replay input reached the dispatch sink")
                pushed = log.count(" push seq=")
                expected_pushes = 2 if mode == "interrupt-due" else 0
                if log.count("session-error background-interrupted") != 1 or " push seq=" in log.split(
                        "session-error background-interrupted", 1)[1]:
                    raise SystemExit(f"{case}: expected one interruption and no later pushes")
                if log.count(" cancelled-input seq=") != expected_pushes:
                    raise SystemExit(f"{case}: already queued contacts were not cancelled")
                if pushed != expected_pushes:
                    raise SystemExit(f"{case}: expected {expected_pushes} pushes before/after interruption, got {pushed}")
            elif mode == "external":
                if errors != ["newest session contains unsolicited or unmatched input"]:
                    raise SystemExit(f"{case}: expected only the unsolicited-input rejection: {errors}")
                if log.count("external-input type=") != 2:
                    raise SystemExit(f"{case}: expected blocked motion and click evidence")
            elif errors:
                raise SystemExit(f"{case} failed: {errors}")
            print(f"{case} passed with {count} SDL contacts; startup motion drained; "
                  + ("active desktop input blocked and checker rejected it" if mode == "external" else
                     "interrupted replay rejected" if mode.startswith("interrupt") else "clean replay"))

        for phase, script, mode in (
                ("complete", b"at 0 tap 0.5 0.5 30\n", "clean"),
                ("interrupt", b"at 0 down 0.5 0.5 11\nat 0 up 11\nat 900 tap 0.6 0.6 30\n", "interrupt-due")):
            directory = Path(temp) / ("relaunch-" + phase)
            directory.mkdir()
            token = uuid.uuid4().hex
            (directory / "replay-script.txt").write_bytes(script)
            (directory / "replay-run-id.txt").write_text(token + "\n", encoding="ascii")
            (directory / "replay-log.txt").write_bytes(b"")
            expected = 2 if mode == "clean" else 0
            subprocess.run([str(executable), str(ROOT), str(directory), str(expected), mode,
                "--starward-replay-run=" + token], check=True, timeout=15)
            prior_log = (directory / "replay-log.txt").read_bytes()
            subprocess.run([str(executable), str(ROOT), str(directory), "0", "ordinary-missing"],
                check=True, timeout=15)
            if (directory / "replay-log.txt").read_bytes() != prior_log:
                raise SystemExit(f"ordinary relaunch after {phase} modified replay log")
            print(f"ordinary relaunch after {phase} passed with files retained and zero contacts")


if __name__ == "__main__":
    main()
