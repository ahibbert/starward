# Starward release register

This is the shared status record for the 30 findings from the 24 December 2026 assessment of `206e459eb`. Keep the IDs stable. The initial findings describe that baseline. The rows below distinguish what changed from what still needs proof. Record later results with the affected candidate, device, outcome and evidence in [HANDOFF.md](HANDOFF.md). The [owner playtest](ios/M2-PLAYTEST.md) records personal acceptance separately.

P0 blocks a valid M2 test. P1 is a high-impact risk or missing release evidence. P2 is polish. A pending check alone does not establish a defect. Codex owns technical checks and repairs on iPhone and iPad unless a row names another decision maker. Use isolated pilots only.

## M2 and save protection

The current owner package has the unscripted `e12d2f6c2` executable and four pilot/save pairs. See the handoff for exact hashes, install receipts and device state. The later five-pair diagnostic package and its test driver are separate. No owner trials have been scored.

| ID | Priority | Evidence so far | Next acceptance check |
|---|---|---|---|
| SW-01 | P0 | Map and Jump are wired. Phone touch evidence reaches departure with one passenger. Host flight reached New Greenland. | On both devices plot, depart, cancel and replot, jump, land and confirm the single fare. Try insufficient fuel and invalid destinations. |
| SW-02 | P0 | Original Intro and combat saves lacked the required offer or equipment. The [generator](ios/fixtures/README.md) validates separate Intro, armed Sparrow and Carrier pairs. The four owner pairs were verified on each device. The iPhone opened to No Pilot Loaded with Manage Pilots visible. | Cold-load by name. Confirm stock Intro ships and fare offer, secondary ammunition, an owned fighter and actual deployment. |
| SW-03 | P0 | Independent contacts and release paths landed in `ea68c6e86`. Portable and SDL cases passed. | Steer and fire or boost in both press orders. Release either first, slide outside, add a third contact and switch modes. |
| SW-04 | P1 | Modal and lifecycle cancellation added. `db7bcb4f6` also stops pending replay contacts permanently on background. | Interrupt while steering and firing. Return hands-off, then open a dialog or map, land and relaunch. Require no stale order. |
| SW-05 | P1 | The original resume mismatch was fixed in `206e459eb` and the panel transition was retested. | Check stationary touches, map drags and steering after keyboard dismissal, rotation and repeated returns on both devices. |
| SW-06 | P1 | In-flight Menu, recovery and Hail paths exist. | Open from landed and flight states, change settings, return and recover after death without a keyboard. |
| SW-07 | P1 | Muse’s `d2074c104` showed the beam, 7 → 5 → 4 missiles and no offensive Barge shot. Host tests exercised fighter return. | Against real opposition withdraw and re-engage on both hulls. Check neutral crossings, target changes, release, missile count and Dagger recovery. |
| SW-08 | P1 | Planet layout and service return paths were revised. | Return from Trading, Bank and Hiring in different orders. Compare the photo, description, enabled actions and exit. |
| SW-09 | P1 | Geometry checks passed. The dialogue number and map grid needed additional corrections. | Check the final map and tutorial on each display. Tap adjacent rows and scroll without activating a purchase or answer. |
| SW-10 | P1 | At 94afa6ab7, 5 C++ suites, 32 Python tests and the native build pass. A separate starter-ship check fails for the turretless Shuttle. Restore fit-specific copy. Reference, briefing, contextual hints and help topics remain open. | Follow the actual approved design. Verify new players can find and revisit help, understand weapon availability and return to play unaided. |
| SW-11 | P1 | Physical acceptance pending. Automated actions cannot determine effort or enjoyment. | Aydin completes the two trips and both combat trials per device, checks one-tap pause and speed, then records steering preference and go or revise. |
| SW-12 | P1 | Host tests cover ordered outcomes, cancellation and launch consent. Both owner installs were rejected. The iPhone diagnostic app accepted the exact argument and script, but the background run stopped before input. | Demonstrate foreground touch dispatch with the guarded build. Reject stale, interrupted and incomplete runs. Confirm actual mission, passenger and credit changes. |
| SW-13 | P1 | Fare persistence passed on the host. Direct save-write failure and recovery are separate risks. No owner data loss observed. | On disposable copies inject short writes, low space and interruption. Relaunch into an intact old or new save, with no false success or pointer drift. |
| SW-14 | P1 | Normal quit and takeoff checks do not establish suspended termination safety. | Compare landed cargo, mission, options and credits after background termination. Respect pending dialogs, flight rollback, death and restricted saves. |

## Later journeys and release

Wider game implementation waits for Aydin’s M2 decision. Retain earlier evidence where inputs still match. These are open checks unless a result is recorded.

| ID | Priority | Risk or evidence | Next acceptance check |
|---|---|---|---|
| SW-15 | P1 | A seeded pilot skips real first launch. | Start fresh in a disposable store. Test native keyboard editing, duplicates, accents, cancel, reopen and both orientations. |
| SW-16 | P1 | Trading, hiring, bank and fleet layouts showed dense or underused space. | Use multiple pilots and snapshots. Exercise loans, crew, ship parking and fit at both screen sizes. |
| SW-17 | P1 | Map legend and planet text were revised through `e12d2f6c2`. | Select adjacent stars, pan without changing destination, edit and undo a multi-hop route, search, and verify the next leg and fuel. |
| SW-18 | P1 | Panel visits alone cannot prove a purchase. | Earn and spend credits, trade between systems, deliver a job, change equipment and ships, then reconcile inventories after reload. |
| SW-19 | P1 | Advanced commands and Point-mode boarding need touch review. | Scan, hail, request aid, board, capture, transfer crew and issue fleet orders without desktop shortcuts. |
| SW-20 | P1 | Long conversations and late campaign states lack end-to-end evidence. | Accept, decline, defer, complete and fail objectives. Scroll choices and confirm persistent consequences. |
| SW-21 | P1 | Upgrade and recovery paths need destructive testing on copies only. | Upgrade a disposable older save, recover backups and snapshots, isolate a corrupt pilot and keep others usable. |
| SW-22 | P1 | Geometry sweeps cannot establish hardware resizing behavior. | Test phone safe areas, tablet resizing, both landscape directions, keyboard, Home and lock while landed and in flight. |
| SW-23 | P1 | Background audio recovery was reported. A real interruption remains distinct. | Verify audio focus, volume and route recovery after a permitted real interruption and headphone change. |
| SW-24 | P2 | Repeated geometry logging was reduced. | Measure idle title and flight log growth for one minute. Confirm genuine geometry changes still appear. |
| SW-25 | P1 | Sustained performance and visual integrity remain unmeasured. | Compare quiet and fleet flight, speed changes, particles, maps and repeated service visits. Record frame time, memory, heat and visual faults. |
| SW-26 | P2 | Readability and assistance need hands-on evaluation. | Check text size, one-handed menus, disabled states, assist settings and persistence on both displays. |
| SW-27 | P1 | Validation stores are isolated. The clean package excluded diagnostic code and fixtures. | Verify the final archive and an isolated install and upgrade. Deleted test pilots must stay deleted in production. Protect modified pilot data. |
| SW-28 | P1 | Native arm64 deployment target now matches iOS 15. Version 0.11.4d17 is reserved for guarded replay. Clean and owner builds still share a version. The assembler now rejects invalid startup assets before modifying an app. | Match intended display name, version, signing, entitlements, SDK, deployment floor, symbols and hashes to one candidate. |
| SW-29 | P1 | The release inventory and public-facing notices need review. | Reconcile bundled and missing content, dependencies, attribution, rights and privacy behavior. Confirm notices work offline. |
| SW-30 | P1 | No exact candidate accepted. Neither of the two required clean independent rounds has been credited. | Resolve critical, high-impact and data-loss risks. Fix or explicitly accept lesser findings. Require two independent clean reviews on different journeys and Aydin’s acceptance of the exact candidate. Keep distribution separately authorized. |
