#!/usr/bin/env python3
"""Reconcile the newest replay session against its immutable run manifest."""
from __future__ import annotations

import argparse
import hashlib
import json
import re
import sys
import struct
from pathlib import Path


def _float6(value: str) -> str:
    number = struct.unpack("f", struct.pack("f", float(value)))[0]
    return f"{number:.6f}"


def expected_schedule(script: bytes) -> list[tuple[int, str]]:
    text = script.decode("utf-8")
    schedule: list[tuple[int, int, str]] = []
    positions: dict[int, tuple[str, str]] = {}
    active: set[int] = set()
    releases: dict[int, int] = {}
    insertion = 0
    previous_at = -1
    for line_number, raw in enumerate(text.splitlines(), 1):
        fields = raw.split()
        if not fields or fields[0].startswith("#"):
            continue
        if len(fields) < 3 or fields[0] != "at":
            raise ValueError(f"script line {line_number}: invalid command")
        at, op = int(fields[1]), fields[2]
        if at < previous_at:
            raise ValueError(f"script line {line_number}: nonmonotonic schedule")
        previous_at = at
        args = fields[3:]
        if op == "mark" and args:
            payload = "type=mark label=" + " ".join(args)
            schedule.append((at, insertion, payload)); insertion += 1
        elif op in {"down", "move"} and len(args) in {2, 3}:
            x, y = _float6(args[0]), _float6(args[1])
            finger = int(args[2]) if len(args) == 3 else 1
            kind = {"down": "1792", "move": "1794"}[op]
            if op == "down" and (finger in active or at < releases.get(finger, 0)):
                raise ValueError(f"script line {line_number}: overlapping down")
            if op == "move" and finger not in active:
                raise ValueError(f"script line {line_number}: move without prior down")
            schedule.append((at, insertion, f"type={kind} touch=TOUCH window=0 finger={finger} x={x} y={y}")); insertion += 1
            positions[finger] = (x, y)
            if op == "down":
                active.add(finger)
        elif op == "up" and len(args) in {0, 1}:
            finger = int(args[0]) if args else 1
            if finger not in positions or finger not in active:
                raise ValueError(f"script line {line_number}: up without prior contact")
            x, y = positions.pop(finger)
            active.remove(finger)
            schedule.append((at, insertion, f"type=1793 touch=TOUCH window=0 finger={finger} x={x} y={y}")); insertion += 1
        elif op == "tap" and len(args) in {2, 3, 4}:
            x, y = _float6(args[0]), _float6(args[1])
            hold = int(args[2]) if len(args) >= 3 else 90
            finger = int(args[3]) if len(args) == 4 else 1
            if finger in active or at < releases.get(finger, 0):
                raise ValueError(f"script line {line_number}: overlapping tap")
            releases[finger] = at + hold
            down = f"type=1792 touch=TOUCH window=0 finger={finger} x={x} y={y}"
            up = f"type=1793 touch=TOUCH window=0 finger={finger} x={x} y={y}"
            schedule.append((at, insertion, down)); insertion += 1
            schedule.append((at + hold, insertion, up)); insertion += 1
        elif op == "key":
            raise ValueError("touch-only manifest contains a key command")
        else:
            raise ValueError(f"script line {line_number}: invalid or unsupported command")
    return [(at, payload) for at, _, payload in sorted(schedule)]


def check(log_path: Path, manifest_path: Path, expected: list[str], touch_only: bool,
          intro: str | None = None, resumed: bool = False, through_takeoff: bool = False) -> list[str]:
    errors: list[str] = []
    manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
    script_path = manifest_path.parent / manifest["script"]
    script = script_path.read_bytes()
    run_id = manifest["run_id"]
    if hashlib.sha256(script).hexdigest() != manifest.get("sha256"):
        return ["manifest script digest mismatch"]
    lines = log_path.read_text(encoding="utf-8", errors="replace").splitlines()
    starts = [index for index, line in enumerate(lines) if " session-start " in line]
    if not starts:
        return ["no session-start found"]
    session = lines[starts[-1]:]
    start = session[0]
    header = re.search(r"\bsession-start protocol=(\d+) run=([^ ]+) touch=(-?\d+) script_hex=([0-9a-f]*)\s*$", start)
    if not header or header.group(1) != "2":
        errors.append("newest session has no supported identity header")
        return errors
    if header.group(2) != run_id:
        errors.append("newest session run token does not match manifest")
    try:
        if bytes.fromhex(header.group(4)) != script:
            errors.append("newest session script bytes do not match immutable snapshot")
    except ValueError:
        errors.append("newest session has invalid script byte encoding")
    touch = header.group(3)
    if not touch.startswith("-"):
        errors.append("newest session has no replay-specific touch namespace")
    if any("script-error " in line or "session-error " in line for line in session):
        errors.append("newest session contains a script/session error")
    if any(re.search(r"\bwindow-event type=(?:259|260)\b", line) for line in session):
        errors.append("newest session contains a background interruption")
    if any("external-input " in line or "replay-unmatched " in line for line in session):
        errors.append("newest session contains unsolicited or unmatched input")
    if touch_only and any(re.search(r"\bschedule\b.*\bkey=", line) for line in session):
        errors.append("touch-only session contains a synthetic key command")

    try:
        expected_items = expected_schedule(script)
        expected_plan = [(at, item.replace("touch=TOUCH", f"touch={touch}")) for at, item in expected_items]
    except (ValueError, UnicodeError) as error:
        return errors + [f"manifest schedule is invalid: {error}"]
    actual_schedule: list[tuple[int, str]] = []
    for line in session:
        match = re.search(r"\bschedule seq=(\d+) at=(\d+) (.*)$", line)
        if match:
            if int(match.group(1)) != len(actual_schedule):
                errors.append("scheduled sequence is duplicated or out of order")
            actual_schedule.append((int(match.group(2)), match.group(3)))
    if actual_schedule != expected_plan:
        errors.append("scheduled events do not exactly match the script snapshot")
    loaded = [line for line in session if " script-loaded " in line]
    if len(loaded) != 1 or not re.search(rf"\bscript-loaded commands={len(expected_plan)}\b", loaded[0] if loaded else ""):
        errors.append("script-loaded count does not match expanded schedule")

    pushed: dict[int, str] = {}
    dequeued: dict[int, str] = {}
    accounted: dict[int, str] = {}
    push_order: list[int] = []
    dequeue_order: list[int] = []
    outcome_order: list[int] = []
    for line in session:
        for name, target in (("push", pushed), ("dequeue", dequeued)):
            match = re.search(rf"\b{name} seq=(\d+) (.*)$", line)
            if match:
                seq, payload = int(match.group(1)), match.group(2)
                if seq in target:
                    errors.append(f"duplicate {name} receipt for sequence {seq}")
                if name == "dequeue" and seq not in pushed:
                    errors.append(f"dequeue precedes push for sequence {seq}")
                target[seq] = payload
                (push_order if name == "push" else dequeue_order).append(seq)
        match = re.search(r"\b(dispatch|ignored) seq=(\d+) (.*)$", line)
        if match:
            seq = int(match.group(2))
            if seq not in dequeued:
                errors.append(f"outcome precedes dequeue for sequence {seq}")
            if seq in accounted:
                errors.append(f"duplicate dispatch/ignored receipt for sequence {seq}")
            accounted[seq] = match.group(1) + " " + match.group(3)
            outcome_order.append(seq)
    if any("push-failed " in line for line in session):
        errors.append("newest session contains a failed SDL event push")
    if set(pushed) != set(dequeued):
        errors.append("successful pushes do not match original SDL dequeues")
    if push_order != sorted(push_order) or dequeue_order != sorted(dequeue_order) or outcome_order != sorted(outcome_order):
        errors.append("push, dequeue, or delivery receipts are out of sequence")
    for seq in pushed.keys() & dequeued.keys():
        if pushed[seq] != dequeued[seq]:
            errors.append(f"push/dequeue payload mismatch for sequence {seq}")
    expected_events = {i for i, (_, value) in enumerate(expected_plan) if "type=mark " not in value}
    if not expected_events:
        errors.append("touch-only session has zero scheduled contacts")
    expected_marks = {i for i, (_, value) in enumerate(expected_plan) if "type=mark " in value}
    marks = [int(match.group(1)) for line in session if (match := re.search(r"\bmark seq=(\d+)\b", line))]
    if marks != sorted(expected_marks):
        errors.append("mark receipts do not match scheduled marks")
    if set(pushed) != expected_events:
        errors.append("successful push sequence set does not match scheduled inputs")
    for seq, payload in pushed.items():
        if seq < len(expected_plan):
            expected_payload = re.sub(r"\bwindow=0\b", "window=WINDOW", expected_plan[seq][1])
            pushed_payload = re.sub(r"\bwindow=\d+\b", "window=WINDOW", payload)
            window = re.search(r"\bwindow=(\d+)\b", payload)
            if pushed_payload != expected_payload or not window or int(window.group(1)) <= 0:
                errors.append(f"pushed payload does not match scheduled input for sequence {seq}")
    if set(accounted) != expected_events:
        errors.append("scheduled contacts are not exactly accounted by dispatch or ignore")
    if any(seq not in dequeued for seq in accounted):
        errors.append("an input was accounted without an original SDL dequeue")
    allowed_ignored = {int(n): reason for n, reason in manifest.get("allowed_ignored", {}).items()}
    ignored_sequences = {seq for seq, result in accounted.items() if result.startswith("ignored ")}
    if ignored_sequences != set(allowed_ignored) or any(
            accounted.get(n) != f"ignored reason={reason}" for n, reason in allowed_ignored.items()):
        errors.append("ignored contact receipts differ from scenario allowances")
    # A release may legitimately be unconsumed or cancelled by navigation.
    # Require the accepted DOWN and its exact finger, touch device and window.
    positions = {}
    transitions = {}
    for index, line in enumerate(session):
        if match := re.search(r"\b(?:dispatch|ignored) seq=(\d+) ", line):
            positions[int(match.group(1))] = index
        if match := re.search(r"\bowner-change down=(\d+)$", line):
            down = int(match.group(1))
            if down in transitions:
                errors.append(f"duplicate owner change for sequence {down}")
            transitions[down] = index
    live = {}
    acknowledged = set()
    first_action = len(session)
    for seq in sorted(accounted):
        result = accounted[seq]
        prior = None
        contact = re.match(r"type=(179[234]) touch=(-?\d+) window=(\d+) finger=(-?\d+) ", pushed.get(seq, ""))
        if contact:
            kind, *key = contact.groups()
            identity = tuple(key)
            if kind == "1792":
                live[identity] = seq
                if result in ("dispatch target=MobileTouch phase=down", "dispatch target=legacy-UI phase=handled"):
                    first_action = min(first_action, positions[seq])
            elif kind == "1793":
                prior = live.pop(identity, None)
                if prior in transitions and not result.startswith("dispatch target=release phase=owner-changed "):
                    errors.append(f"owner change not reconciled at sequence {seq}")
        if result.startswith("dispatch target=release "):
            release = re.fullmatch(r"dispatch target=release phase=(owner-changed|legacy-unconsumed) down=(\d+)", result)
            if not release or not contact or kind != "1793" or prior != int(release.group(2)):
                errors.append(f"release does not match its contact for sequence {seq}")
                continue
            accepted = accounted.get(prior, "")
            if release.group(1) == "legacy-unconsumed":
                if accepted != "dispatch target=legacy-UI phase=handled" or prior in transitions:
                    errors.append(f"unconsumed release lacks handled legacy press for sequence {seq}")
            elif accepted not in ("dispatch target=MobileTouch phase=down", "dispatch target=legacy-UI phase=handled") or not (
                    positions[prior] < transitions.get(prior, -1) < positions[seq]):
                errors.append(f"release lacks a matching owner change for sequence {seq}")
            else:
                acknowledged.add(prior)
            continue
        if result.startswith("dispatch target=MobileTouch") and seq in pushed:
            phase = {"type=1792": "down", "type=1793": "up", "type=1794": "move"}.get(pushed[seq].split()[0])
            if result != f"dispatch target=MobileTouch phase={phase}":
                errors.append(f"wrong mobile phase for sequence {seq}")
        if result.startswith("dispatch ") and not re.fullmatch(
                r"dispatch target=(?:MobileTouch phase=(?:down|move|up)|legacy-UI phase=handled)", result):
            errors.append(f"invalid delivery receipt for sequence {seq}")
    if set(transitions) != acknowledged:
        errors.append("unmatched owner-change receipt")
    completions = [line for line in session if " complete " in line]
    if len(completions) != 1:
        errors.append("newest session does not have exactly one terminal completion receipt")
    elif not re.search(rf"\bcomplete scheduled={len(expected_plan)}\s*$", completions[0]):
        errors.append("terminal scheduled count does not match expanded script")
    elif any(re.search(r"\b(?:schedule|mark|push|dequeue|dispatch|ignored) seq=", line)
             for line in session[session.index(completions[0]) + 1:]):
        errors.append("terminal completion precedes a schedule or receipt")
    else:
        elapsed = re.match(r"elapsed_ms=(\d+)", completions[0])
        if not elapsed or (expected_plan and int(elapsed.group(1)) < max(at for at, _ in expected_plan)):
            errors.append("terminal completion precedes the final scheduled time")

    # Only the initial state may precede the first acknowledged press.
    # Read the foreground stack, not a game panel hidden behind a menu.
    observed = []
    for index, line in enumerate(session):
        if " panel-stack " not in line:
            continue
        stack = re.findall(r"(menu|game)\{depth=(\d+) top=([^}]+)\}", line)
        if len(stack) != 2 or [item[0] for item in stack] != ["menu", "game"]:
            errors.append("invalid panel-stack receipt")
            continue
        channel, depth, top = stack[0] if int(stack[0][1]) else stack[1]
        value = f"{channel}:{top}"
        if int(depth) and (not observed or observed[-1][0] != value):
            observed.append((value, index))
    cursor = 0
    for step, milestone in enumerate(expected):
        item, separator, sequence = milestone.partition("@")
        threshold = first_action if step > 0 or len(expected) == 1 else -1
        if separator:
            anchor = int(sequence) if sequence.isascii() and sequence.isdecimal() else -1
            if (not pushed.get(anchor, "").startswith("type=1792 ") or accounted.get(anchor) not in
                    ("dispatch target=MobileTouch phase=down", "dispatch target=legacy-UI phase=handled")):
                errors.append(f"milestone requires an accepted DOWN sequence: {milestone}")
                break
            threshold = positions[anchor]
        found = next((i for i in range(cursor, len(observed)) if observed[i][0] == item
                      and observed[i][1] > threshold), None)
        if found is None:
            errors.append(f"expected ordered panel transition not found: {milestone}")
            break
        cursor = found + 1
    if intro is None and (resumed or through_takeoff):
        errors.append("Intro modifiers require a named fixture")
    if intro is not None:
        errors.extend(check_intro_session(session, run_id, intro, resumed, through_takeoff))
    return errors


def check_intro_session(session: list[str], run_id: str, fixture: str,
                        resumed: bool, through_takeoff: bool) -> list[str]:
    errors: list[str] = []
    records = [line for line in session if "fixture-state" in line]
    start_phase = "resume" if resumed else "accept"
    phases = [start_phase, "takeoff"] if through_takeoff else [start_phase, "takeoff", "land", "complete"]
    if len(records) != len(phases):
        errors.append(f"Intro {'partial' if through_takeoff else 'full'} evidence has unexpected record count")
    parsed = []
    pattern = re.compile(
        r"elapsed_ms=\d+ fixture-state run=(\S+) fixture=(intro|repeat) phase=(\S+) system=(.*?) planet=(.*?) "
        r"active=(-?\d+) done=(-?\d+) pooled_passengers=(-?\d+) flagship_passengers=(-?\d+) credits=(-?\d+)"
        r"(?: action_success=(-?\d+) before=(-?\d+) after=(-?\d+) delta=(-?\d+))?\s*$")
    for line in records:
        match = pattern.fullmatch(line)
        if not match:
            errors.append("malformed Intro fixture-state record")
            continue
        record = match.groups()
        if record[0] != run_id:
            errors.append("Intro fixture-state run token does not match manifest")
        if record[1] != fixture:
            errors.append("Intro fixture-state pilot does not match --intro")
        parsed.append(record)
    if len(parsed) != len(phases):
        return errors
    actual_phases = [record[2] for record in parsed]
    if actual_phases != phases:
        errors.append("Intro fixture-state phases are missing, duplicated, or out of order")
    locations = [("Rutilicus", "New Boston"), ("Rutilicus", "New Boston"),
                 ("Arcturus", "New Greenland"), ("Arcturus", "New Greenland")]
    passenger_counts = [("1", "0"), ("0", "1"), ("1", "0"), ("0", "0")]
    states = [("1", "0"), ("1", "0"), ("1", "0"), ("0", "1")]
    for phase_index, record in enumerate(parsed):
        if (record[3], record[4]) != locations[phase_index]:
            errors.append(f"Intro {record[2]} location mismatch")
        if (record[7], record[8]) != passenger_counts[phase_index]:
            errors.append(f"Intro {record[2]} passenger counts mismatch")
        if (record[5], record[6]) != states[phase_index]:
            errors.append(f"Intro {record[2]} active/done state mismatch")
        payment = record[10:14]
        if record[2] == "complete":
            if any(value is None for value in payment):
                errors.append("Intro completion payment fields are missing")
            else:
                action, before, after, delta = map(int, payment)
                if (action != 1 or delta != 10000 or after - before != 10000
                        or int(record[9]) != after or int(parsed[2][9]) != before):
                    errors.append("Intro completion payment is unsuccessful or inconsistent")
        elif any(value is not None for value in payment):
            errors.append(f"Intro {record[2]} has unexpected payment fields")
    return errors


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path)
    parser.add_argument("manifest", type=Path)
    parser.add_argument("--expect", action="append", default=[], metavar="CHANNEL:TOP[@DOWN_SEQ]")
    parser.add_argument("--touch-only", action="store_true")
    parser.add_argument("--intro", choices=("intro", "repeat"))
    parser.add_argument("--resumed", action="store_true")
    parser.add_argument("--through-takeoff", action="store_true")
    args = parser.parse_args()
    if not args.touch_only or not args.expect:
        parser.error("--touch-only and at least one --expect are required")
    if (args.resumed or args.through_takeoff) and not args.intro:
        parser.error("--resumed and --through-takeoff require --intro")
    errors = check(args.log, args.manifest, args.expect, args.touch_only,
        args.intro, args.resumed, args.through_takeoff)
    if errors:
        for error in errors:
            print(f"FAIL: {error}", file=sys.stderr)
        return 1
    if args.intro and args.through_takeoff:
        print(f"PASS: partial Intro {args.intro} evidence through takeoff reconciles with input")
    elif args.intro:
        label = "resumed" if args.resumed else "fresh"
        print(f"PASS: full {label} Intro {args.intro} trip reconciles with input")
    else:
        print("PASS: input-only newest replay session reconciles with manifest")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
