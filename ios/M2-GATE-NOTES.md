# M2 gate notes — draft

## Slice 1: touch foundation

The iOS GLES SDL event pump maps one active `SDL_FINGER` stream to ordinary SDL left-button events before dispatch to the existing `UI` stack. Finger down/up become mouse down/up; finger motion becomes left-button mouse motion with SDL window-point position and delta. Secondary simultaneous fingers are ignored. SDL's automatic touch-to-mouse stream is disabled to prevent duplicate clicks. The existing `UI` coordinate conversion then subtracts `GameWindow::SafeInsetLeft/Top()` and applies `Screen::Zoom()`, matching the fitted M1 canvas once without duplicating insets.

Verification so far is **device-unverified**. The arm64 iOS target compiled with the mapping. At the available check, the iPhone was in another foreground app and the iPad was locked; no title → New Pilot → planet → Take Off touch sequence was observed. No host event-injection harness has yet exercised this mapper, so the real panel path is not claimed as verified.

## Prepared gate fixtures

- **Intro [0] passenger leg:** required start is `data/starts.txt` start `default` at New Boston; the mission is `data/human/intro missions.txt` mission `Intro [0]`, offered at New Boston. No eligible local pilot save exists in the Mac user's `Application Support/endless-sky` configuration or the source/test tree. A valid save cannot be synthesized safely from the available text fixtures. A game-generated default-start local save remains required.
- **Combat hulls:** the current data defines `Sparrow` in `data/human/ships.txt` and `Carrier` in the same file, with combat variants in `data/human/variants.txt`. No test-hull pilot saves were available. Preparing valid local saves with those hulls needs a game-generated save or an unlocked device session; no fixture is claimed yet.

## Deferred M2 gates

This draft covers touch foundation only. Flight controls, alternate steering, flight-loop work, combat trials and the gate-build handover have not started. Title → New Pilot → Take Off, prepared pilot/hull saves, iPhone/iPad device testing, and the remaining M1 checks are still open.
