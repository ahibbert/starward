"""Protocol-faithful tests for the newest replay session checker."""
from pathlib import Path
import hashlib
import json
import subprocess
import sys
import tempfile
import unittest

from ios.replay.check_session import check, expected_schedule


ROOT = Path(__file__).resolve().parents[2]
SCRIPT = ROOT / "ios/replay/scripts/05_two_thumb.txt"
TRACE = ROOT / "ios/review-evidence/replay-cumulative.log"
EXPECTED = ["menu:MenuPanel", "game:MainPanel"]
RUN = "0123456789abcdef0123456789abcdef"
TOUCH = "-1337"


def protocol_trace(script: bytes, run_id: str = RUN, *, touch: str = TOUCH,
                   omit: set[int] | None = None, panel: bool = True) -> str:
    omit = omit or set()
    plan = [(at, item.replace("touch=TOUCH", f"touch={touch}")) for at, item in expected_schedule(script)]
    lines = [f"elapsed_ms=0 session-start protocol=2 run={run_id} touch={touch} script_hex={script.hex()}"]
    for seq, (time_ms, item) in enumerate(plan):
        at = str(time_ms)
        payload = item
        if "type=mark " in item:
            label = item.split("label=", 1)[1]
            lines.append(f"elapsed_ms={at} schedule seq={seq} at={at} type=mark label={label}")
            if seq not in omit:
                lines.append(f"elapsed_ms={at} mark seq={seq}")
            continue
        lines.append(f"elapsed_ms={at} schedule seq={seq} at={at} {payload}")
        if seq not in omit:
            delivered_payload = payload.replace("window=0", "window=1")
            lines.extend((f"elapsed_ms={at} push seq={seq} {delivered_payload}",
                          f"elapsed_ms={at} dequeue seq={seq} {delivered_payload}",
                          f"elapsed_ms={at} dispatch seq={seq} target=legacy-UI phase=handled"))
    lines.append(f"elapsed_ms=2000 script-loaded commands={len(plan)} clock=milliseconds-since-app-start")
    if panel:
        lines.extend(("elapsed_ms=2001 panel-stack menu{depth=1 top=MenuPanel} game{depth=0 top=none}",
                      "elapsed_ms=2002 panel-stack menu{depth=0 top=none} game{depth=1 top=MainPanel}"))
    if not omit:
        lines.append(f"elapsed_ms=2100 complete scheduled={len(plan)}")
    return "\n".join(lines) + "\n"


class ReplaySessionCheck(unittest.TestCase):
    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory()
        self.root = Path(self.temporary.name)
        self.script_path = self.root / "replay-script.txt"
        self.manifest_path = self.root / "run-manifest.json"
        self.log_path = self.root / "replay-log.txt"
        self.write_script(SCRIPT.read_bytes())

    def tearDown(self):
        self.temporary.cleanup()

    def write_script(self, content: bytes):
        self.script_path.write_bytes(content)
        self.manifest_path.write_text(json.dumps({"run_id": RUN, "script": self.script_path.name,
            "sha256": hashlib.sha256(content).hexdigest()}), encoding="utf-8")

    def run_trace(self, trace: str | None = None, **options):
        self.log_path.write_text(trace if trace is not None else protocol_trace(self.script_path.read_bytes()), encoding="utf-8")
        return check(self.log_path, self.manifest_path, EXPECTED, True, **options)

    @staticmethod
    def fixture_record(phase, *, run=RUN, fixture="intro", system=None, planet=None,
                       active=None, done=None, pooled=None, flagship=None, payment="auto"):
        defaults = {
            "accept": ("Rutilicus", "New Boston", 1, 0, 1, 0),
            "resume": ("Rutilicus", "New Boston", 1, 0, 1, 0),
            "takeoff": ("Rutilicus", "New Boston", 1, 0, 0, 1),
            "land": ("Arcturus", "New Greenland", 1, 0, 1, 0),
            "complete": ("Arcturus", "New Greenland", 0, 1, 0, 0),
        }
        values = defaults[phase]
        system = values[0] if system is None else system
        planet = values[1] if planet is None else planet
        active = values[2] if active is None else active
        done = values[3] if done is None else done
        pooled = values[4] if pooled is None else pooled
        flagship = values[5] if flagship is None else flagship
        suffix = (" action_success=1 before=474994 after=484994 delta=10000" if phase == "complete" else "") \
            if payment == "auto" else (payment or "")
        credits = {"accept": 480000, "resume": 480000, "takeoff": 480000,
                   "land": 474994, "complete": 484994}[phase]
        return (f"elapsed_ms=2200 fixture-state run={run} fixture={fixture} phase={phase} system={system} "
                f"planet={planet} active={active} done={done} pooled_passengers={pooled} "
                f"flagship_passengers={flagship} credits={credits}{suffix}\n")

    def intro_trace(self, *, fixture="intro", resumed=False, partial=False, records=None):
        phases = (["resume"] if resumed else ["accept"]) + ["takeoff"]
        if not partial:
            phases += ["land", "complete"]
        if records is None:
            records = "".join(self.fixture_record(phase, fixture=fixture) for phase in phases)
        return protocol_trace(self.script_path.read_bytes()) + records

    def test_protocol_faithful_synthetic_trace_passes(self):
        self.log_path.write_text(TRACE.read_text(encoding="utf-8"), encoding="utf-8")
        self.assertEqual(check(self.log_path, self.manifest_path, EXPECTED, True), [])

    def test_fixed_name_old_header_and_different_bytes_fail(self):
        legacy = "elapsed_ms=0 session-start script=replay-script.txt\n"
        self.assertTrue(self.run_trace(legacy))
        self.write_script(SCRIPT.read_bytes() + b"# different bytes\n")
        self.assertIn("script bytes do not match immutable", " ".join(self.run_trace(protocol_trace(SCRIPT.read_bytes()))))

    def test_same_content_wrong_run_token_and_newest_failure_fail(self):
        old = protocol_trace(SCRIPT.read_bytes(), run_id="f" * 32)
        self.assertIn("run token does not match manifest", " ".join(self.run_trace(old)))
        trace = protocol_trace(SCRIPT.read_bytes()) + "elapsed_ms=2200 session-start protocol=2 run=" + RUN + " touch=" + TOUCH + " script_hex=" + SCRIPT.read_bytes().hex() + "\nelapsed_ms=2201 script-error line=1 detail=bad\n"
        errors = self.run_trace(trace)
        self.assertIn("newest session contains a script/session error", errors)
        self.assertIn("terminal completion", " ".join(errors))

    def test_zero_contacts_missing_release_and_missing_final_mark_fail(self):
        plan = expected_schedule(SCRIPT.read_bytes())
        without_contacts = b"at 0 mark only\n"
        self.write_script(without_contacts)
        self.assertIn("zero scheduled contacts", " ".join(self.run_trace(protocol_trace(without_contacts))))
        self.write_script(SCRIPT.read_bytes())
        self.assertIn("successful push sequence", " ".join(self.run_trace(protocol_trace(SCRIPT.read_bytes(), omit={6}))))
        self.assertEqual(plan[-1][1], "type=mark label=two-thumb-release")
        trace = protocol_trace(SCRIPT.read_bytes()).replace("mark seq=7\n", "")
        self.assertIn("mark receipts", " ".join(self.run_trace(trace)))

    def test_push_without_dequeue_truncated_duplicate_and_order_errors_fail(self):
        good = protocol_trace(SCRIPT.read_bytes())
        self.assertIn("successful pushes do not match", " ".join(self.run_trace(good.replace("dequeue seq=1", "dequeue seq=99"))))
        self.assertIn("exactly one terminal", " ".join(self.run_trace(good.replace("complete scheduled=8", ""))))
        self.assertIn("duplicate", " ".join(self.run_trace(good + "elapsed_ms=2200 push seq=1 type=1792\n")))
        self.assertIn("out of order", " ".join(self.run_trace(good.replace("schedule seq=2", "schedule seq=1"))))

    def test_payload_changes_and_background_ignored_fail(self):
        good = protocol_trace(SCRIPT.read_bytes())
        altered_id = good.replace("push seq=1 type=1792 touch=-1337 window=1 finger=11", "push seq=1 type=1792 touch=-1337 window=1 finger=12", 1)
        self.assertIn("payload", " ".join(self.run_trace(altered_id)))
        altered_xy = good.replace("push seq=1 type=1792 touch=-1337 window=1 finger=11 x=0.270000", "push seq=1 type=1792 touch=-1337 window=1 finger=11 x=0.280000", 1)
        self.assertIn("payload", " ".join(self.run_trace(altered_xy)))
        bad_window = good.replace("push seq=1 type=1792 touch=-1337 window=1", "push seq=1 type=1792 touch=-1337 window=0", 1)
        self.assertIn("payload", " ".join(self.run_trace(bad_window)))
        self.assertIn("schedule", " ".join(self.run_trace(good.replace("type=1792", "type=1794", 1))))
        self.assertIn("ignored contact", " ".join(self.run_trace(good.replace("dispatch seq=1 target=legacy-UI phase=handled", "ignored seq=1 reason=background"))))

    def test_background_window_events_fail_but_foreground_alone_is_valid(self):
        good = protocol_trace(SCRIPT.read_bytes())
        self.assertIn("background interruption", " ".join(self.run_trace(good.replace(
            "elapsed_ms=2001 panel-stack", "elapsed_ms=2000 window-event type=259 window=1x1 logical=1x1\nelapsed_ms=2001 panel-stack"))))
        self.assertIn("background interruption", " ".join(self.run_trace(good.replace(
            "elapsed_ms=2001 panel-stack", "elapsed_ms=2000 window-event type=260 window=1x1 logical=1x1\nelapsed_ms=2001 panel-stack"))))
        self.assertEqual(self.run_trace(good.replace(
            "elapsed_ms=2001 panel-stack", "elapsed_ms=2000 window-event type=262 window=1x1 logical=1x1\nelapsed_ms=2001 panel-stack")), [])

    def test_false_completion_external_panel_input_and_touch_only_keys_fail(self):
        good = protocol_trace(SCRIPT.read_bytes())
        self.assertIn("scheduled count", " ".join(self.run_trace(good.replace("complete scheduled=8", "complete scheduled=7"))))
        self.assertIn("unsolicited", " ".join(self.run_trace(good.replace("panel-stack menu{depth=1", "external-input type=1792\nelapsed_ms=2001 panel-stack menu{depth=1"))))
        self.assertIn("synthetic key command", " ".join(self.run_trace(good + "elapsed_ms=2200 schedule seq=8 at=0 type=768 key=13\n")))

    def test_failed_push_and_scenario_allowed_cancellation(self):
        good = protocol_trace(SCRIPT.read_bytes())
        failed = good.replace("push seq=1 type=1792 touch=-1337 window=1 finger=11 x=0.270000 y=0.760000\n", "push-failed seq=1 type=1792\n")
        failed = failed.replace("dequeue seq=1 type=1792 touch=-1337 window=1 finger=11 x=0.270000 y=0.760000\n", "")
        failed = failed.replace("dispatch seq=1 target=legacy-UI phase=handled\n", "")
        self.assertIn("failed SDL", " ".join(self.run_trace(failed)))
        cancelled = good.replace("dispatch seq=5 target=legacy-UI phase=handled", "ignored seq=5 reason=missing-capture")
        self.assertIn("ignored contact", " ".join(self.run_trace(cancelled)))
        self.manifest_path.write_text(json.dumps({"run_id": RUN, "script": self.script_path.name,
            "sha256": hashlib.sha256(self.script_path.read_bytes()).hexdigest(), "allowed_ignored": {"5": "missing-capture"}}), encoding="utf-8")
        self.assertEqual(self.run_trace(cancelled), [])

    def test_expected_schedule_stable_tap_interleave_reuse_and_held_end(self):
        script = (b"at 0 down 0.1 0.2 11\n"
                  b"at 10 tap 0.5 0.5 20 22\n"
                  b"at 25 down 0.8 0.8 33\n"
                  b"at 30 move 0.1 0.2 11\n"
                  b"at 40 up 11\n"
                  b"at 50 down 0.3 0.4 11\n")
        plan = expected_schedule(script)
        self.assertEqual([x[1].split()[0] for x in plan].count("type=1792"), 4)
        self.assertEqual([x[1].split()[0] for x in plan].count("type=1793"), 2)
        self.assertEqual([x[0] for x in plan], sorted(x[0] for x in plan))
        tap_release = next(i for i, (at, item) in enumerate(plan) if at == 30 and item.startswith("type=1793"))
        same_time_move = next(i for i, (at, item) in enumerate(plan) if at == 30 and item.startswith("type=1794"))
        self.assertLess(tap_release, same_time_move)
        repeated = expected_schedule(b"at 0 down .2 .3 4\nat 1 move .2 .3 4\nat 2 move .2 .3 4\nat 3 up 4\n")
        self.assertEqual([x[1].split()[0] for x in repeated].count("type=1794"), 2)
        for script in (b"at 0 down .1 .2 1\nat 1 down .2 .3 2\nat 2 up 1\nat 3 up 2\n",
                       b"at 0 down .1 .2 1\nat 1 down .2 .3 2\nat 2 up 2\nat 3 up 1\n"):
            self.assertEqual([x[1].split()[0] for x in expected_schedule(script)].count("type=1793"), 2)
        with self.assertRaisesRegex(ValueError, "overlapping down"):
            expected_schedule(b"at 0 down .1 .2 9\nat 1 down .2 .3 9\nat 2 up 9\n")
        with self.assertRaisesRegex(ValueError, "overlapping"):
            expected_schedule(b"at 0 tap .1 .2 80 9\nat 30 down .2 .3 9\n")
        with self.assertRaisesRegex(ValueError, "nonmonotonic"):
            expected_schedule(b"at 20 mark later\nat 10 mark earlier\n")
        with self.assertRaisesRegex(ValueError, "move without"):
            expected_schedule(b"at 0 move 0.2 0.3 7\n")
        with self.assertRaisesRegex(ValueError, "up without"):
            expected_schedule(b"at 0 up 7\n")

    def test_new_session_only_and_causal_order(self):
        trace = protocol_trace(SCRIPT.read_bytes())
        self.assertEqual(self.run_trace(trace + trace), [])
        self.assertTrue(self.run_trace(trace + trace.replace("complete scheduled=8", "complete scheduled=0")))
        self.assertTrue(self.run_trace(trace.replace("legacy-UI phase=handled", "MobileTouch phase=up", 1)))
        self.assertTrue(self.run_trace(trace.replace("push seq=1", "TEMP", 1).replace(
            "dequeue seq=1", "push seq=1", 1).replace("TEMP", "dequeue seq=1", 1)))

    def test_intro_fresh_resumed_partial_and_repeat(self):
        self.assertEqual(self.run_trace(self.intro_trace(), intro="intro"), [])
        self.assertEqual(self.run_trace(self.intro_trace(fixture="repeat"), intro="repeat"), [])
        self.assertEqual(self.run_trace(self.intro_trace(resumed=True), intro="intro", resumed=True), [])
        self.assertEqual(self.run_trace(self.intro_trace(partial=True), intro="intro", through_takeoff=True), [])
        self.assertTrue(self.run_trace(self.intro_trace(resumed=True), intro="intro"))
        self.assertTrue(self.run_trace(self.intro_trace(), intro="intro", resumed=True))

    def test_intro_strict_identity_order_location_state_counts_and_record_shape(self):
        good = self.intro_trace()
        changed = good.replace("fixture-state run=" + RUN, "fixture-state run=" + "f" * 32, 1)
        self.assertIn("run token", " ".join(self.run_trace(changed, intro="intro")))
        self.assertIn("pilot", " ".join(self.run_trace(self.intro_trace(fixture="repeat"), intro="intro")))
        wrong_location = good.replace("system=Rutilicus planet=New Boston", "system=Wrong planet=Wrong", 1)
        self.assertIn("location mismatch", " ".join(self.run_trace(wrong_location, intro="intro")))
        wrong_counts = good.replace("pooled_passengers=0 flagship_passengers=1", "pooled_passengers=1 flagship_passengers=0", 1)
        self.assertIn("passenger counts", " ".join(self.run_trace(wrong_counts, intro="intro")))
        self.assertIn("malformed", " ".join(self.run_trace(good.replace("phase=land", "phase=land unexpected=1"), intro="intro")))
        self.assertIn("record count", " ".join(self.run_trace(good + self.fixture_record("land"), intro="intro")))
        stale = self.fixture_record("complete", run="f" * 32) + good
        self.assertEqual(self.run_trace(stale, intro="intro"), [])

    def test_intro_requires_landing_and_successful_consistent_single_payment(self):
        phases = ["accept", "takeoff", "land", "complete"]
        no_landing = "".join(self.fixture_record(phase) for phase in ("accept", "takeoff", "complete"))
        self.assertIn("record count", " ".join(self.run_trace(self.intro_trace(records=no_landing), intro="intro")))
        for payment in (
                None,
                " action_success=0 before=474994 after=484994 delta=10000",
                " action_success=1 before=474994 after=494994 delta=20000",
                " action_success=1 before=474994 after=484994 delta=0",
                " action_success=1 before=474994 after=484994 delta=20000"):
            records = "".join(self.fixture_record(phase, payment=payment if phase == "complete" else None)
                              for phase in phases)
            self.assertIn("payment", " ".join(self.run_trace(self.intro_trace(records=records), intro="intro")))
        self.assertIn("script/session error", " ".join(self.run_trace(
            self.intro_trace() + "elapsed_ms=2200 session-error aborted\n", intro="intro")))

    def test_intro_rejects_quoted_receipts_and_unrelated_balances(self):
        good = self.intro_trace()
        self.assertTrue(self.run_trace(good.replace(" fixture-state ", " debug fixture-state "), intro="intro"))
        shifted = good.replace("before=474994 after=484994", "before=574994 after=584994").replace(
            "credits=484994 action_success=", "credits=584994 action_success=")
        self.assertIn("payment", " ".join(self.run_trace(shifted, intro="intro")))
        self.assertTrue(self.run_trace(good, resumed=True))
        self.assertTrue(self.run_trace(good, through_takeoff=True))
        self.assertTrue(self.run_trace(good.replace("phase=land", "phase=takeoff"), intro="intro"))
        self.assertTrue(self.run_trace(good + self.fixture_record("complete"), intro="intro"))

    def test_intro_keeps_existing_input_errors(self):
        trace = self.intro_trace().replace("elapsed_ms=2001 panel-stack",
            "elapsed_ms=2000 external-input type=1024\nelapsed_ms=2001 panel-stack")
        errors = self.run_trace(trace, intro="intro")
        self.assertIn("unsolicited", " ".join(errors))

    def test_intro_modifiers_require_intro_option(self):
        self.log_path.write_text(protocol_trace(self.script_path.read_bytes()), encoding="utf-8")
        result = subprocess.run([sys.executable, str(ROOT / "ios/replay/check_session.py"),
            str(self.log_path), str(self.manifest_path), "--touch-only", "--expect", "game:MainPanel",
            "--through-takeoff"], capture_output=True, text=True, check=False)
        self.assertEqual(result.returncode, 2)
        self.assertIn("require --intro", result.stderr)

    def test_correlated_release_requires_exact_down_and_owner_change(self):
        script = b"at 10 tap .2 .4 80 7\n"
        self.write_script(script)
        trace = protocol_trace(script)
        release = "dispatch seq=1 target=legacy-UI phase=handled"
        same = trace.replace(release, "dispatch seq=1 target=release phase=legacy-unconsumed down=0")
        self.assertEqual(self.run_trace(same), [])
        self.assertTrue(self.run_trace(same.replace("down=0", "down=1")))
        self.assertTrue(self.run_trace(same.replace("legacy-UI phase=handled", "MobileTouch phase=down")))
        self.assertTrue(self.run_trace(same.replace("dequeue seq=1 type=1793 touch=-1337 window=1",
                                                  "dequeue seq=1 type=1793 touch=-1337 window=2")))
        changed = same.replace("legacy-unconsumed", "owner-changed")
        self.assertTrue(self.run_trace(changed))
        changed = changed.replace("elapsed_ms=90 push", "elapsed_ms=12 owner-change down=0\nelapsed_ms=90 push")
        self.assertEqual(self.run_trace(changed), [])
        self.assertTrue(self.run_trace(changed.replace("owner-change down=0", "owner-change down=1")))
        self.assertTrue(self.run_trace(changed.replace("owner-change down=0", "owner-change down=0\nowner-change down=0")))
        self.assertTrue(self.run_trace(changed.replace("dispatch seq=0 target=legacy-UI phase=handled",
                                                       "ignored seq=0 reason=background")))
        self.assertTrue(self.run_trace(changed.replace("owner-changed", "legacy-unconsumed")))
        self.assertTrue(self.run_trace(trace.replace(release, "ignored seq=1 reason=missing-capture")))

    def test_foreground_transitions_require_an_input(self):
        lines = protocol_trace(SCRIPT.read_bytes()).splitlines(keepends=True)
        snapshots = [line for line in lines if " panel-stack " in line]
        rest = [line for line in lines if " panel-stack " not in line]
        self.assertTrue(self.run_trace("".join(rest[:1] + snapshots + rest[1:])))
        hidden = "".join(lines).replace("menu{depth=0 top=none}", "menu{depth=1 top=MenuPanel}")
        self.assertTrue(self.run_trace(hidden))
        for kind in (768, 771, 1024, 1025, 1026, 1027):
            self.assertTrue(self.run_trace("".join(lines) + f"elapsed_ms=2110 external-input type={kind}\n"))

    def test_route_milestones_follow_their_own_press(self):
        script = b"at 10 tap .2 .4 80 7\nat 100 tap .6 .2 70 7\n"
        self.write_script(script)
        lines = protocol_trace(script, panel=False).splitlines(keepends=True)
        menu = "elapsed_ms=0 panel-stack menu{depth=1 top=MenuPanel} game{depth=0 top=none}\n"
        load = "elapsed_ms=12 panel-stack menu{depth=2 top=LoadPanel} game{depth=0 top=none}\n"
        game = "elapsed_ms=101 panel-stack menu{depth=0 top=none} game{depth=1 top=MainPanel}\n"
        lines.insert(1, menu)
        first = next(i for i, line in enumerate(lines) if "dispatch seq=0 " in line)
        lines.insert(first + 1, load)
        second = next(i for i, line in enumerate(lines) if "dispatch seq=2 " in line)
        def run(index, anchor):
            self.log_path.write_text("".join(lines[:index] + [game] + lines[index:]), encoding="utf-8")
            return check(self.log_path, self.manifest_path,
                         ["menu:MenuPanel", "menu:LoadPanel@0", "game:MainPanel@" + anchor], True)
        self.assertEqual(run(second + 1, "2"), [])
        self.assertTrue(run(first + 2, "2"))
        self.assertTrue(run(second + 1, "1"))
        self.assertTrue(run(second + 1, "999"))
        self.assertTrue(run(second + 1, "n/a"))

    def test_held_final_contact_is_valid(self):
        held = b"at 0 down 0.2 0.3 7\n"
        self.write_script(held)
        self.assertEqual(self.run_trace(protocol_trace(held)), [])


if __name__ == "__main__":
    unittest.main()
