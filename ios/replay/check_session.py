#!/usr/bin/env python3
"""Check the newest session in an append-only Starward replay log."""
from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path


def check(log_path: Path, script: str, expected: list[str], touch_only: bool) -> list[str]:
    lines = log_path.read_text(encoding="utf-8", errors="replace").splitlines()
    starts = [index for index, line in enumerate(lines) if " session-start " in line]
    if not starts:
        return ["no session-start found"]
    session = lines[starts[-1]:]
    errors: list[str] = []
    if not re.search(r"\bsession-start\s+script=" + re.escape(Path(script).name) + r"(?:\s|$)", session[0]):
        errors.append("newest session does not match the requested script")
    if not any(" script-loaded " in line for line in session):
        errors.append("newest session has no script-loaded record")
    for line in session:
        if "script-error " in line or "parse-error " in line:
            errors.append("newest session contains a script/parse error")
            break
    if any("push-failed " in line for line in session):
        errors.append("newest session contains a failed SDL event push")
    if touch_only and any(re.search(r"\bcommand\s+at\s+\d+\s+key\s+", line) for line in session):
        errors.append("touch-only session contains a synthetic key command")

    observed: list[str] = []
    for line in session:
        if " panel-stack " not in line:
            continue
        for channel, top in re.findall(r"\b(menu|game)\{depth=\d+ top=([^}]+)\}", line):
            value = f"{channel}:{top}"
            if not observed or observed[-1] != value:
                observed.append(value)
    cursor = 0
    for item in expected:
        try:
            cursor = observed.index(item, cursor) + 1
        except ValueError:
            errors.append(f"expected ordered panel transition not found: {item}")
            break
    return errors


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path)
    parser.add_argument("script", help="script filename expected in the newest session-start")
    parser.add_argument("--expect", action="append", default=[], metavar="CHANNEL:TOP",
        help="required ordered panel transition, for example menu:TitlePanel")
    parser.add_argument("--touch-only", action="store_true",
        help="reject any synthetic key command in the newest session")
    args = parser.parse_args()
    if not args.touch_only:
        parser.error("--touch-only must be declared for this checker")
    if not args.expect:
        parser.error("at least one --expect panel transition is required")
    errors = check(args.log, args.script, args.expect, args.touch_only)
    if errors:
        for error in errors:
            print(f"FAIL: {error}", file=sys.stderr)
        return 1
    print(f"PASS: newest session matches {Path(args.script).name}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
