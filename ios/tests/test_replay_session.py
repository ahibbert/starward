"""Check replay logs without connecting to an iOS device."""
from pathlib import Path
import tempfile
import unittest

from ios.replay.check_session import check


ROOT = Path(__file__).resolve().parents[2]
TRACE = ROOT / "ios/review-evidence/replay-cumulative.log"
EXPECTED = ["menu:MenuPanel", "game:MainPanel"]


class ReplaySessionCheck(unittest.TestCase):
    def test_checked_cumulative_trace_uses_latest_matching_session(self):
        self.assertEqual(check(TRACE, "05_two_thumb.txt", EXPECTED, True), [])

    def test_prior_pass_cannot_mask_latest_session_error(self):
        trace = TRACE.read_text(encoding="utf-8")
        trace += (
            "elapsed_ms=0 session-start script=05_two_thumb.txt\n"
            "elapsed_ms=1 script-error line=4 detail=bad-input\n"
            "elapsed_ms=2 script-loaded commands=0 clock=milliseconds-since-app-start\n"
        )
        with tempfile.TemporaryDirectory() as temporary:
            path = Path(temporary) / "replay-log.txt"
            path.write_text(trace, encoding="utf-8")
            errors = check(path, "05_two_thumb.txt", EXPECTED, True)
        self.assertIn("newest session contains a script/parse error", errors)
        self.assertIn("expected ordered panel transition not found: menu:MenuPanel", errors)

    def test_rejects_touch_only_key_and_push_failure(self):
        trace = (
            "elapsed_ms=0 session-start script=05_two_thumb.txt\n"
            "elapsed_ms=1 script-loaded commands=1 clock=milliseconds-since-app-start\n"
            "elapsed_ms=2 command at 0 key Return\n"
            "elapsed_ms=3 push-failed type=768\n"
            "elapsed_ms=4 panel-stack menu{depth=1 top=MenuPanel} game{depth=0 top=none}\n"
            "elapsed_ms=5 panel-stack menu{depth=0 top=none} game{depth=1 top=MainPanel}\n"
        )
        with tempfile.TemporaryDirectory() as temporary:
            path = Path(temporary) / "replay-log.txt"
            path.write_text(trace, encoding="utf-8")
            errors = check(path, "05_two_thumb.txt", EXPECTED, True)
        self.assertTrue(any("synthetic key" in error for error in errors))
        self.assertTrue(any("failed SDL event push" in error for error in errors))

    def test_requires_ordered_panel_transitions(self):
        trace = (
            "elapsed_ms=0 session-start script=05_two_thumb.txt\n"
            "elapsed_ms=1 script-loaded commands=1 clock=milliseconds-since-app-start\n"
            "elapsed_ms=2 panel-stack menu{depth=0 top=none} game{depth=1 top=MainPanel}\n"
            "elapsed_ms=3 panel-stack menu{depth=1 top=MenuPanel} game{depth=0 top=none}\n"
        )
        with tempfile.TemporaryDirectory() as temporary:
            path = Path(temporary) / "replay-log.txt"
            path.write_text(trace, encoding="utf-8")
            errors = check(path, "05_two_thumb.txt", EXPECTED, True)
        self.assertIn("expected ordered panel transition not found: game:MainPanel", errors)


if __name__ == "__main__":
    unittest.main()
