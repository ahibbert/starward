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
    def test_launch_only_after_both_copies(self):
        for fail in ("script", "run-id", "neither"):
            with self.subTest(fail=fail), tempfile.TemporaryDirectory() as temp:
                root = Path(temp)
                runner = root / "src/ios/replay/run-replay.sh"
                runner.parent.mkdir(parents=True)
                shutil.copyfile(Path(__file__).resolve().parents[1] / "replay/run-replay.sh", runner)
                script = root / "test.txt"
                script.write_text("at 0 tap 0.5 0.5 80\n")
                stub = root / "xcrun"
                stub.write_text("""#!/bin/bash
set -eu
case "$*" in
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
                result = subprocess.run(["/bin/bash", str(runner), str(script), "test", "0"],
                    env=env, capture_output=True, text=True, timeout=10)
                launch = root / "launch"
                if fail != "neither":
                    self.assertEqual(result.returncode, 23, result.stderr)
                    self.assertFalse(launch.exists())
                    continue
                self.assertEqual(result.returncode, 0, result.stderr)
                evidence = root / "artifacts/replay-test"
                token = json.loads((evidence / "run-manifest.json").read_text())["run_id"]
                self.assertRegex(token, r"^[a-f0-9]{32}$")
                self.assertEqual((evidence / "replay-run-id.txt").read_text(), token + "\n")
                copies = (root / "copies").read_text().splitlines()
                self.assertEqual(len(copies), 2)
                self.assertTrue(copies[0].endswith("/starward-replay-v2/replay-script.txt"))
                self.assertTrue(copies[1].endswith("/starward-replay-v2/replay-run-id.txt"))
                args = launch.read_text().splitlines()
                self.assertEqual(args[-3:], ["com.pebblerocket.starward", "--",
                    "--starward-replay-run=" + token])
