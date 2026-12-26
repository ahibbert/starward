"""Exercise the shipping shell script on a temporary miniature app; no live profiles."""
from pathlib import Path
import os
import plistlib
import shutil
import struct
import subprocess
import tempfile
import unittest

IOS = Path(__file__).resolve().parents[1]
PILOTS = ("M2v2 Intro Pilot", "M2v2 Sparrow Combat", "M2v2 Carrier Combat", "M2v2 Intro Repeat", "M2v2 Barge Negative")


class FixturePackaging(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name)
        self.app = self.root / "Game.app"
        self.app.mkdir()
        self.header = struct.pack("<8I", 0xFEEDFACF, 0x0100000C, 0, 2, 1, 24, 0, 0)
        self.executable = self.app / "endless-sky"
        self.executable.write_bytes(self.header + struct.pack("<6I", 0x32, 24, 2, 15 << 16, 0, 0))
        self.gate = self.root / "gate profiles"
        (self.root / "ios").mkdir()
        for name in ("assemble-m1-app.sh", "EndlessSky-Info.plist", "verify_device_binary.py", "package-notices.py"):
            shutil.copy(IOS / name, self.root / "ios")
        (self.root / "ios/DEPENDENCIES.md").write_text(
            "| Port | Resolved version / port-version | Use and result |\n"
            "| sdl2 | 2.32.10 | SDL |\n"
            "| openal-soft | 1.23.1 | audio |\n")
        self.installed = self.root / "vcpkg-installed/arm64-ios"
        for port in ("sdl2", "openal-soft"):
            folder = self.installed / "share" / port
            folder.mkdir(parents=True)
            notice = "test license for " + port + "\n"
            if port == "openal-soft":
                notice += "GNU LIBRARY GENERAL PUBLIC LICENSE\nVersion 2, June 1991\nEND OF TERMS AND CONDITIONS\n"
            (folder / "copyright").write_text(notice)
        for name in ("data", "images", "shaders", "sounds"):
            (self.root / name).mkdir()
            (self.root / name / "asset").write_text("sample")
        mobile = self.root / "images/ui/mobile"
        mobile.mkdir(parents=True)
        for name in ("fire", "secondary", "stop", "boost", "reverse", "thrust", "hamburger", "home", "map", "jump", "land", "pause", "speed", "stick", "assist", "nearest", "cycle", "fighters"):
            (mobile / (name + ".png")).write_bytes(b"png")
        for name in ("credits.txt", "copyright", "license.txt", "keys.txt", "changelog"):
            (self.root / name).write_text(name)
        for folder in ("pilots", "saves"):
            for base in (self.gate, self.root / "ios/fixtures/endless-sky"):
                (base / folder).mkdir(parents=True)
                for pilot in PILOTS:
                    (base / folder / (pilot + ".txt")).write_text(pilot)
        (self.gate / "saves/Unrelated pilot.txt").write_text("private")
        (self.gate / "recent.txt").write_text("private")

    def assemble(self, gate=False):
        env = dict(os.environ, APP=str(self.app), PATH=str(self.root / "bin") + os.pathsep + os.environ["PATH"])
        env["STARWARD_VCPKG_INSTALLED_DIR"] = str(self.installed)
        env.pop("STARWARD_M2_FIXTURE_DIR", None)
        if gate:
            env["STARWARD_M2_FIXTURE_DIR"] = str(self.gate)
        return subprocess.run(["sh", str(self.root / "ios/assemble-m1-app.sh")],
            env=env, capture_output=True, text=True)

    def snapshot_app(self):
        return {p.relative_to(self.app).as_posix():
            ("link", os.readlink(p)) if p.is_symlink() else
            ("dir",) if p.is_dir() else ("file", p.read_bytes())
            for p in sorted(self.app.rglob("*"))}

    def test_invalid_root_inputs_leave_assembled_app_unchanged(self):
        for name in ("credits.txt", "keys.txt"):
            for kind in ("missing", "empty", "linked"):
                with self.subTest(name=name, kind=kind):
                    (self.root / name).write_text(name)
                    self.assertEqual(self.assemble(True).returncode, 0)
                    (self.app / "data/sentinel").write_text("preserve")
                    before = self.snapshot_app()
                    source = self.root / name
                    if kind == "missing":
                        source.unlink()
                    elif kind == "empty":
                        source.write_bytes(b"")
                    else:
                        source.unlink()
                        source.symlink_to(self.root / "copyright")
                    try:
                        result = self.assemble(True)
                        self.assertNotEqual(result.returncode, 0)
                        self.assertEqual(self.snapshot_app(), before)
                    finally:
                        if source.is_symlink() or source.exists():
                            source.unlink()
                        source.write_text(name)

    def test_standard_app_contains_all_mobile_icons(self):
        result = self.assemble()
        self.assertEqual(result.returncode, 0, result.stderr)
        for name in ("fire", "secondary", "stop", "boost", "reverse", "thrust", "hamburger", "home", "map", "jump", "land", "pause", "speed", "stick", "assist", "nearest", "cycle", "fighters"):
            self.assertTrue((self.app / "images/ui/mobile" / (name + ".png")).is_file(), name)
    def test_invalid_root_destinations_leave_assembled_app_unchanged(self):
        for kind in ("directory", "symlink"):
            with self.subTest(kind=kind):
                self.app = self.root / (kind + ".app")
                self.app.mkdir()
                shutil.copy(self.executable, self.app / "endless-sky")
                destination = self.app / "credits.txt"
                self.assertEqual(self.assemble(True).returncode, 0)
                (self.app / "data/sentinel").write_text("preserve")
                destination.unlink()
                if kind == "directory":
                    destination.mkdir()
                else:
                    destination.symlink_to(self.root / "copyright")
                before = self.snapshot_app()
                result = self.assemble(True)
                self.assertNotEqual(result.returncode, 0)
                self.assertEqual(self.snapshot_app(), before)
                self.assertEqual((self.root / "copyright").read_text(), "copyright")

    def test_stale_regular_root_destinations_are_refreshed(self):
        self.assertEqual(self.assemble(True).returncode, 0)
        for name in ("copyright", "license.txt", "changelog", "credits.txt", "keys.txt"):
            (self.app / name).write_text("stale")
        result = self.assemble(True)
        self.assertEqual(result.returncode, 0, result.stderr)
        for name in ("copyright", "license.txt", "changelog", "credits.txt", "keys.txt"):
            self.assertEqual((self.app / name).read_bytes(), (self.root / name).read_bytes())

    def test_invalid_target_leaves_resources_untouched(self):
        self.assertEqual(self.assemble(True).returncode, 0)
        marker = self.app / "data/marker"
        marker.write_text("original")
        for platform, minimum in ((2, (27 << 16) + (3 << 8)), (7, 15 << 16)):
            self.executable.write_bytes(self.header + struct.pack("<6I", 0x32, 24, platform, minimum, 0, 0))
            self.assertNotEqual(self.assemble().returncode, 0)
            self.assertEqual(marker.read_text(), "original")
        self.executable.write_bytes(self.header)
        self.assertNotEqual(self.assemble().returncode, 0)
        self.executable.unlink()
        self.assertNotEqual(self.assemble().returncode, 0)
        self.assertEqual(marker.read_text(), "original")

    def test_clean_reassembly_removes_gate_content(self):
        result = self.assemble(True)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(len((self.app / "m2-fixtures-manifest.tsv").read_text().splitlines()), 11)
        self.assertEqual({str(p.relative_to(self.app / "m2-fixtures")) for p in
            (self.app / "m2-fixtures").rglob("*") if p.is_file()},
            {f"{group}/{pilot}.txt" for group in ("pilots", "saves") for pilot in PILOTS})
        result = self.assemble()
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(list(self.app.glob("m2-fixtures*")), [])
        notices = self.app / "third-party-notices"
        self.assertEqual((notices / "sdl2.txt").read_text(), "test license for sdl2\n")
        self.assertIn("END OF TERMS AND CONDITIONS", (notices / "openal-soft.txt").read_text())
        self.assertEqual(len(__import__("json").loads((notices / "SHA256.json").read_text())), 2)
        self.assertEqual(len((self.app / "content-manifest.tsv").read_text().splitlines()), 23)
        self.assertEqual((self.gate / "saves/Unrelated pilot.txt").read_text(), "private")

    def test_missing_save_rejected_before_app_changes(self):
        (self.gate / "saves/M2v2 Intro Pilot.txt").unlink()
        self.assertNotEqual(self.assemble(True).returncode, 0)
        self.assertEqual(list(self.app.iterdir()), [self.executable])
        self.assertEqual(self.executable.read_bytes(), self.header + struct.pack("<6I", 0x32, 24, 2, 15 << 16, 0, 0))

    def test_missing_package_notice_rejected_before_app_changes(self):
        self.assertEqual(self.assemble(True).returncode, 0)
        (self.app / "data/sentinel").write_text("preserve")
        before = self.snapshot_app()
        (self.installed / "share/openal-soft/copyright").unlink()
        result = self.assemble(True)
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("Missing installed vcpkg copyright notice", result.stderr)
        self.assertEqual(self.snapshot_app(), before)

    def test_missing_repeat_save_rejected_before_app_changes(self):
        (self.gate / "saves/M2v2 Intro Repeat.txt").unlink()
        self.assertNotEqual(self.assemble(True).returncode, 0)
        self.assertEqual(list(self.app.iterdir()), [self.executable])
        self.assertEqual(self.executable.read_bytes(), self.header + struct.pack("<6I", 0x32, 24, 2, 15 << 16, 0, 0))

    def test_missing_repeat_profile_rejected_before_app_changes(self):
        (self.gate / "pilots/M2v2 Intro Repeat.txt").unlink()
        self.assertNotEqual(self.assemble(True).returncode, 0)
        self.assertEqual(list(self.app.iterdir()), [self.executable])
        self.assertEqual(self.executable.read_bytes(), self.header + struct.pack("<6I", 0x32, 24, 2, 15 << 16, 0, 0))

    def test_symlink_cannot_package_an_unrelated_save(self):
        entry = self.gate / "saves/M2v2 Intro Pilot.txt"
        entry.unlink()
        entry.symlink_to(self.gate / "saves/Unrelated pilot.txt")
        self.assertNotEqual(self.assemble(True).returncode, 0)
        self.assertEqual(list(self.app.iterdir()), [self.executable])
        self.assertEqual(self.executable.read_bytes(), self.header + struct.pack("<6I", 0x32, 24, 2, 15 << 16, 0, 0))

    def test_only_complete_replay_build_is_stamped(self):
        binary = self.root / "bin/nm"
        binary.parent.mkdir()
        binary.write_text("#!/bin/sh\necho __ZN12ReplayDriver15ConfigureLaunchEiPKPc\n")
        binary.chmod(0o700)
        info = self.root / "ios/EndlessSky-Info.plist"
        baseline = plistlib.loads(info.read_bytes())
        scene = baseline["UIApplicationSceneManifest"]
        self.assertFalse(scene["UIApplicationSupportsMultipleScenes"])
        self.assertEqual(scene["UISceneConfigurations"]["UIWindowSceneSessionRoleApplication"][0]
                         ["UISceneDelegateClassName"], "SDLUIKitSceneDelegate")
        for gate in (False, True):
            self.assertEqual(self.assemble(gate).returncode, 0)
            self.assertEqual((self.app / "Info.plist").read_bytes(), info.read_bytes())
        sentinel = self.app / "data/keep"
        sentinel.write_text("unchanged")
        markers = (b"starward-replay-v2", b"replay-script.txt", b"replay-run-id.txt",
                   b"session-start protocol=2")
        self.executable.write_bytes(self.executable.read_bytes() + b" ".join(markers))
        correct_symbol = binary.read_text()
        binary.write_text("#!/bin/sh\necho _UnrelatedConfigureLaunch\n")
        self.assertNotEqual(self.assemble().returncode, 0)
        self.assertEqual(sentinel.read_text(), "unchanged")
        self.assertEqual((self.app / "Info.plist").read_bytes(), info.read_bytes())
        binary.write_text(correct_symbol)
        result = self.assemble()
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(plistlib.loads((self.app / "Info.plist").read_bytes())["CFBundleVersion"], "0.11.10d23")
        self.executable.write_bytes(self.header + struct.pack("<6I", 0x32, 24, 2, 15 << 16, 0, 0)
            + b" replay-script.txt")
        result = self.assemble()
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("partial replay markers", result.stderr)
        self.assertEqual(baseline["CFBundleVersion"], "0.11.10")


if __name__ == "__main__":
    unittest.main()
