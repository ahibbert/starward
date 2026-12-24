"""Check replay launch arguments and copy failures with a local devicectl stand-in."""
import json
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest


@unittest.skipUnless(os.name == "posix" and shutil.which("uuidgen"), "requires the runner's POSIX tools")
class ReplayLaunch(unittest.TestCase):
    def test_launch_requires_stable_diagnostic_install(self):
        for fail in ("script", "run-id", "neither", "owner", "query", "swap", "device-swap",
                     "ambiguous", "malformed", "no-device", "bad-url", "owner-after"):
            with self.subTest(fail=fail), tempfile.TemporaryDirectory() as temp:
                root = Path(temp)
                runner = root / "src/ios/replay/run-replay.sh"
                runner.parent.mkdir(parents=True)
                shutil.copyfile(Path(__file__).resolve().parents[1] / "replay/run-replay.sh", runner)
                shutil.copyfile(Path(__file__).resolve().parents[1] / "replay/preflight.py",
                    runner.parent / "preflight.py")
                script = root / "test.txt"
                script.write_text("at 0 tap 0.5 0.5 80\n")
                stub = root / "xcrun"
                stub.write_text("""#!/bin/bash
set -eu
case "$*" in
    "devicectl device info apps "*)
        count=$(cat "$TEST_ROOT/query-count" 2>/dev/null || echo 0); count=$((count + 1))
        echo "$count" > "$TEST_ROOT/query-count"
        [[ "$FAIL" == query ]] && exit 23
        version=0.11.4d17; [[ "$FAIL" == owner ]] && version=0.11.4-m1
        if [[ "$FAIL" == malformed ]]; then echo invalid > "${!#}"; exit 0; fi
        if [[ "$FAIL" == owner-after && "$count" -gt 1 ]]; then version=0.11.4-m1; fi
        resolved=resolved-device
        [[ "$FAIL" == device-swap && "$count" -gt 1 ]] && resolved=other-device
        extra=''
        if [[ "$FAIL" == ambiguous ]]; then extra=',{"bundleIdentifier":"com.pebblerocket.starward"}'; fi
        url=file:///Applications/Starward.app
        [[ "$FAIL" == bad-url ]] && url=invalid
        [[ "$FAIL" == swap && "$count" -gt 1 ]] && url=file:///Applications/Other.app
        cat > "${!#}" <<JSON
{"info":{"outcome":"success"},"result":{"deviceIdentifier":"$resolved","apps":[{"bundleIdentifier":"com.pebblerocket.starward","bundleVersion":"$version","url":"$url"}$extra]}}
JSON
        ;;
    "devicectl device copy to "*)
        case "$*" in
            *"/replay-$FAIL.txt") exit 23 ;;
        esac
        echo "$*" >> "$TEST_ROOT/copies" ;;
    "devicectl device process launch "*)
        printf '%s\\n' "$@" > "$TEST_ROOT/launch" ;;
    "devicectl device copy from "*)
        # The runner starts the console asynchronously.
        for i in {1..100}; do
            [[ -s "$TEST_ROOT/launch" ]] && exit 0
            sleep 0.02
        done
        exit 24 ;;
    *) exit 25 ;;
esac
""")
                stub.chmod(0o700)
                env = dict(os.environ, PATH=str(root) + os.pathsep + os.environ["PATH"],
                    DEVICE="offline-test", TEST_ROOT=str(root), FAIL=fail)
                if fail == "no-device":
                    del env["DEVICE"]
                result = subprocess.run(["/bin/bash", str(runner), str(script), "test", "0"],
                    env=env, capture_output=True, text=True, timeout=10)
                launch = root / "launch"
                if fail in ("script", "run-id"):
                    self.assertEqual(result.returncode, 23, result.stderr)
                    self.assertFalse(launch.exists())
                    continue
                if fail in ("owner", "query", "ambiguous", "malformed", "no-device", "bad-url"):
                    self.assertNotEqual(result.returncode, 0)
                    self.assertFalse((root / "copies").exists())
                    self.assertFalse(launch.exists())
                    continue
                if fail in ("swap", "device-swap", "owner-after"):
                    self.assertNotEqual(result.returncode, 0)
                    self.assertEqual(len((root / "copies").read_text().splitlines()), 2)
                    self.assertFalse(launch.exists())
                    continue
                self.assertEqual(result.returncode, 0, result.stderr)
                evidence = root / "artifacts/replay-test"
                token = json.loads((evidence / "run-manifest.json").read_text())["run_id"]
                self.assertRegex(token, r"^[a-f0-9]{32}$")
                self.assertEqual((evidence / "replay-run-id.txt").read_text(), token + "\n")
                copies = (root / "copies").read_text().splitlines()
                self.assertEqual(len(copies), 2)
                self.assertTrue(all("--device resolved-device " in line for line in copies))
                self.assertTrue(copies[0].endswith("/starward-replay-v2/replay-script.txt"))
                self.assertTrue(copies[1].endswith("/starward-replay-v2/replay-run-id.txt"))
                args = launch.read_text().splitlines()
                self.assertIn("resolved-device", args)
                self.assertEqual(args[-3:], ["com.pebblerocket.starward", "--",
                    "--starward-replay-run=" + token])
