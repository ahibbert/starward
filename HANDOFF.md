# Starward · Codex handoff

- **Project** — Starward, the unofficial Endless Sky iOS port
- **Codex thread** — `01a2a99a-693d-73d1-bf17-4163cf0c38ce` (Muse; control migrated 25 Dec 2026 from retired desktop thread `01a2a47f-9eb7-7103-8248-49eb3769f026` after its thread-store live-writer lock persisted through app restart)
- **Working directory** — `/Volumes/Mac-Development/MacMini/starward/src` (Git root inside the canonical `/Volumes/Mac-Development/MacMini/starward` tree)
- **Branch** — `polish/m2-touch-20261224` on `github` (`ahibbert/starward`)
- **Checkpoint** — 25 Dec 2026, 06:57 AEDT. Muse owns implementation and device coordination. Desktop thread `01a2a47f-9eb7-7103-8248-49eb3769f026` independently checked `94afa6ab7` after the takeover process exited. The native build passed. The stock Shuttle still gets false turret advice. M2 owner trials remain pending.

## Notes from Claude

Muse can leave dated notes here. Preserve this section across updates.

Owner ruling (Aydin, 24 Dec): build the FULL onboarding design from ~/workspace/apps/starward-onboarding-design-2026-12-24.md on Muse's machine — all of it, not just the v1 subset: the unarmed-ship explainers, the How to Fly screen, the first-hour guide, AND the v2 items (coach-mark system and extra mobile help-text variants). Sequence it as the design doc orders the work; the M2 flight-feel verdict remains Aydin's and is separate.

## Shared playtest and register

Use the [current four-pilot playtest](ios/M2-PLAYTEST.md) and [shared release register](Starward-register.md). Both are now in this checkout. The older three-pilot report has been marked historical. Do not use the diagnostic runner against an unscripted or unverified installation. The shared bundle ID alone does not establish which app would launch.

## Revision goal and decision

Qualify touch-first flight and combat on iPhone and iPad before expanding the port. The M2 owner decision remains open. No unaided trips or owner verdict are recorded here. A scripted touch, a host-engine journey and an owner playtest answer different questions.

**iPhone 16 Pro Max · restored at 19:08 AEDT.** The signed `e12d2f6c2` owner app opened normally at 18:56. The 2868 × 1320 landscape capture shows No Pilot Loaded with Preferences, Manage Pilots and New Pilot visible. Select **Manage Pilots** for the existing test pilots. The app logged backgrounding at 18:57:58 and its process subsequently disappeared. The reason is unknown. No further foreground takeover occurred. Aydin’s own run and the pilot list still need observation.

**Restoration verified.** After the diagnostic check below, the GUI installer returned the same signed unscripted app. The current installation URL, bundle ID and device matched the new receipt. The runner rejected the owner build. Eight owner test files and eight original pilot/save files matched their respective pre-test copies by name and SHA-256. The GUI signing agent was restored. Use the latest receipt at `../artifacts/m2v2-devices-5291e8776-1129/phone/gate18-return/` for future phone identity checks. Earlier installation URLs are obsolete.

**iPad** — The 12:47 unscripted installation still matched the installed app URL and device at 17:43. The iPad was locked. Starward and Wesnoth both had processes present. Neither was interrupted. Confirm availability and current fixture progress before testing. A process alone gives no evidence of gameplay.

## Onboarding · 25 Dec

Aydin confirmed the full 24 Dec design, including the six coach cards, Preferences and three mobile help topics. The supplied document matches both copies on the mini. No change to missions, balance or M2 acceptance.

- The design document `starward-onboarding-design-2026-12-24.md` is present in this checkout, so the earlier request for Muse to supply the onboarding source is satisfied.
- §3b Shuttle explainer fix: restored the press-time anti-missile flag from `a0db08c26`. Star Barge (Anti-Missile Turret only) keeps the design-verbatim turret line; bare Shuttle gets `No gun fitted. Buy a gun at an Outfitter to fire manually.` Secondary retains its single design message because the original anti-missile distinction applied only to Primary. `ios/tests/unarmed-hold-feedback-test.cpp` now asserts both primary lines and confirms an armed Sparrow stays silent on held Fire and Secondary. All five `ios/tests/*-test.cpp` executables passed from fresh builds in `../build/shuttle-explainer-20261225/`; output is in that directory. `ninja -C ../build/m2v2-ios15 -j 2` rebuilt and linked the arm64 iOS app. The CMake cache has `STARWARD_REPLAY_TOOLS=OFF`; no device work occurred. The direct build used the existing iOS build tree; the separate host cache’s doubled relative vcpkg overlay path was not involved.
- §2 How to Fly reference is implemented by `HowToFlyPanel` with the full-size `FlightLayout` diagram (17 buttons and the steering rings in their exact positions), the 18 documented glosses, footer and scrollable page. The iOS main menu puts How to Fly beside Preferences; the paused flight HUD also has a direct How to Fly button, and Done/Escape return to the prior panel. `ios/tests/how-to-fly-test.cpp` checks all 18 labels/glosses, the footer and the FlightLayout control set. All six `ios/tests/*-test.cpp` executables passed after fresh compilation to `../build/how-to-fly-20261225/`. The arm64 iOS 15 target built and linked with `ninja -C ../build/m2v2-ios15 -j 2`; `STARWARD_REPLAY_TOOLS=OFF`. No Python files or device state were involved. The existing font contains ASCII glyphs only, so the exact source copy retains `§` and em dashes, but those glyphs may not render. Long glosses wrap on narrow screens to keep their full wording visible.
- Section 2 milestone `ee16c2ac017826634a718a42088ea20578e51f66` was pushed via `launchctl kickstart gui/501/io.starward.pushm2`; the LaunchAgent log and `git ls-remote github refs/heads/polish/m2-touch-20261224` verified that exact remote SHA at 07:16 AEDT, 25 Dec 2026.
- Push completed 25 Dec 07:08 AEDT via the GUI session (io.starward.pushm2 LaunchAgent running ~/starward-push-m2.sh; the direct SSH run failed on the keyring-bound credential helper). ls-remote verified the remote at 4c14b972383d5ef31fb5eb9c50e405773782bc3f, matching local HEAD; this note corrects the earlier unpushed record.
- Independent verification at `94afa6ab7` under the 23 Dec direct workflow passed all five `ios/tests/*-test.cpp` executables, 32 Python tests and `ninja -C ../build/m2v2-ios15 -j 2` (arm64 iOS 15, replay OFF, MainPanel compiled and app linked). Evidence in `../build/independent-94afa6ab7.feYw89/` includes stock.cpp, stock.txt, python.log, ios15.log and ios15.sha. No phone, save or sign-in operations in this review.
- The host regeneration failure is separate. The overlay exists. The cached relative path resolves under the build directory, duplicating part of the path. Use absolute `VCPKG_OVERLAY_PORTS` pointing to `/Volumes/Mac-Development/MacMini/starward/build/host-fixture-engine/overlay-ports`. The existing host cache has BUILD_TESTING off.
- For the first briefing and Depart card, the first passenger approaches on the landing pad after ship purchase. See `data/human/intro missions.txt:579` and `source/PlanetPanel.cpp:202–211`. The Spaceport is for follow-up work. The MenuPanel can read active steering through the game UI root, as Application already does for MainPanel. Keep the reference read-only.

## Done and evidence

- Restore evidence on the mini, relative to this checkout: `../artifacts/m2v2-restore-preflight.7s8c6n/verification.txt`, `../artifacts/m2v2-devices-5291e8776-1129/phone/gate-restore-3bb19ffbf/device-check.txt` and `../artifacts/coord-phone.ko5XJz/fixture-check.txt`. Both signed packages passed strict verification and matched the earlier signed hashes, device profiles, 7,397 runtime files and eight validation files. Neither includes replay tooling. The iPhone signed executable SHA-256 is `5a35f31f163c6de903717de0cabaadd3206858b5ab898789426ef222fd8abfe2`. Private device data stays outside Git.

- `206e459eb` fixed touch mapping on resume. Subsequent M2 work added independent touch controls, cancellation, navigation and combat actions. `e12d2f6c2` adjusted the map, planet text and tutorial target.
- On iPhone, engineering input accepted a New Greenland passenger, plotted the route and departed. A copied checkpoint and a separate fresh fixture completed the trip in the Mac engine, earned 10,000 credits once each and reloaded paid. Physical arrival, payment and persistence remain open.
- `db7bcb4f6` through `27b5f6128` cancel diagnostic input after backgrounding and check run-specific pilot, transfers, landing and fare. Four C++ suites, 27 Python tests and seven SDL cases passed at that checkpoint. The unsigned gate executable matched `e12d2f6c2` (SHA-256 `a6194dea7ddbbe65b4a2bcae1a4f0044b87c7c66d69dddfcd57fd84223ba142b`).
- At the morning installs, all eight original phone files and six original iPad files matched the private backups. The iPad background parse initialized all eight isolated files and reported success. The console timed out at 35 seconds. The matched probe was stopped and verified gone. Normal foreground launch remains unverified by that probe. See `../artifacts/m2v2-27b5f6128c821c4699e691320e1227c34ee2e822/pad-receipt.json` and private receipts under `../artifacts/m2v2-devices-5291e8776-1129/`. Keep these off Git.
- Muse's `d2074c104` added the fifth fixture, Barge Negative, and iPhone fire scripts. Use existing evidence under `../artifacts/`. In `replay-fire-primary` frames 014–015 show the Sparrow beam. In `replay-fire-secondary-selected` frames 015–017 show ammo 7 → 5 → 4 after Cycle selected the secondary. Missile visibility was inconclusive. In `replay-fire-barge` the stock anti-missile-only Barge stayed alive with no offensive shot through frame 019. Do not repeat that work or count it as owner combat acceptance.

### Replay relaunch protection · 17:52 AEDT

The old diagnostic driver issued the same tap on both launches with one saved script and run ID. The SDL reproducer recorded two dispatches, then four cumulative. See `../build/m2v2-relaunch15.jwBxPk/`. The new runner passes a matching 32-hex ID as an explicit process argument. A normal relaunch leaves the saved script inert and the log unchanged, including after an interruption. An operator deliberately supplying the same matching argument can still replay it. The fix does not change any app already installed.

- Use the matching runner and rebuilt diagnostic app together. Copying two files alone no longer starts a run. iPhone argument forwarding is now verified. Foreground dispatch in this build is still open. Do not use the earlier phone replay for owner trials.
- The real SDL producer passed seven prior scenarios, four missing or invalid argument cases and two retained-file relaunches. See `../build/m2v2-consent16/test.log`. All 28 Python tests passed, including the launcher stub for successful forwarding and failure of either file transfer.
- Both arm64 iOS 15 variants built. The clean binary is byte-identical to the previous clean build and excluded all replay symbols and validation fixtures. The diagnostic executable SHA-256 is `89f0a53b1c9651f43b04ed9c10d306df55141d1a9da889963ed69a936076c7a7`. Both had 7,397 matching runtime files. All ten generated diagnostic fixture files matched by size and hash. See `../artifacts/m2v2-relaunch15.mK3AxK/`.
- Assemble the five-pair validation package from engine-generated fixtures such as `../build/host-fixture-engine/fireproof-fixtures-config-2/` after checking the generation receipt. The checked-in examples alone lack four v2 pairs. Assembly correctly refused that incomplete input.

### Preventing wrong-app launches · 18:16 AEDT

The [replay runner](ios/replay/README.md) previously used the shared bundle ID and a default phone. It could launch an unscripted app, including one that opens the live store. New diagnostic assemblies reserve `CFBundleVersion 0.11.4d17` only for binaries with all four replay markers and the launch guard. Use an explicit device. The runner now checks the installed diagnostic version before copying, pins the resolved device, and rechecks version, device and installation URL before launch. Keep the device exclusive. A variant marker does not prove exact source or prevent a concurrent reinstall.

- All 29 Python tests passed, including failed transfers and rejected device or app changes. Actual arm64 packaging refused the older replay driver. The current replay packaged successfully. Shipping and owner plists and executables were unchanged and all three runtime manifests matched. See `../build/m2v2-preflight18/integration.log` and `../artifacts/m2v2-variant17.rOztLN/checks.txt`.
- Read-only installed-app queries on both devices matched the owner receipts. Both were correctly rejected by the new replay check. Both devices required a passcode. Nothing was installed, copied to either device or launched. The later iPhone trial below establishes diagnostic identity and launch argument forwarding. Use the new diagnostic package only, with its own receipt. Do not reuse an older replay signing script with pinned hashes.

### iPhone diagnostic launch · 19:02–19:06 AEDT

The signed `c32d57799` replay build (`0.11.4d17`, signed executable SHA-256 `8c55bd16a8aa87811557346d4003ecb0bda2f01b9f222f3cd124a8f89c69aa63`) passed both installed-app checks. A non-activating launch captured the exact run ID and script. It reached the initial panel stack at 41 ms and recorded zero pushes, dispatches or completions. The checker correctly rejected the incomplete menu test. A second non-activating launch without the argument retained both input files and left the log unchanged. Both probes reached SDL startup. Normal termination timed out, so only the two matched probe processes were force-stopped. All ten diagnostic pilot/save files were unchanged. The script was disarmed before restoration.

Private evidence is under `../artifacts/m2v2-phone18.16mJIx/`. See `owner-launch.png`, `menu18/final-check.txt`, `unarmed18/after/`, `owner-after/result.txt` and `checksums.sha256`. No gameplay pass follows from a background launch. Wait for an uninterrupted foreground window. Do not infer a crash, player input or consent to interrupt another app from process state.

### Startup investigation and bundle protection · 19:19 AEDT

No Starward crash report for the 24 Dec iPhone session appeared in the accessible device reports. This does not establish why the app left the foreground. The historical 23 Dec 04:52 report shows an exception in `Files::Init`. The [M1 report](ios/M1-REPORT.md) and `97f618112` document the missing resource files and the original repair. The signed owner app has the correct `credits.txt` and `keys.txt`.

The assembly script could still replace resources before discovering a missing startup file, and accepted empty files or symbolic links. It now checks the five root inputs and their destinations before mutation. In ephemeral tests the previous script failed all eight invalid-input and destination cases. The new script passed all 32 Python tests. Fresh assemblies of clean, gate and replay matched every file in their respective previous unsigned packages (7,405 / 7,416 / 7,416). This change addresses invalid root inputs. It does not guarantee recovery after an unrelated I/O failure during copying. No device reinstall is needed.

Evidence on the mini is in `../build/m2v2-rootfiles19/{before,after}.log` and `../artifacts/m2v2-startup19.AoKdWR/` (control, suite and bundle comparisons). The simulator queries did not respond. Only this session’s read-only queries were stopped. No shared service reset was attempted. The installed Starward SDL and audio archives are device builds, not simulator builds.

## Next work, in order

1. **Onboarding** — Build §3a first-hour guide, then §1/§4 coach-mark system and Preferences switch, then §5 mobile help variants. Verify on both form factors. Use fixture stores only.
2. **Codex** — The iPhone restoration is done. Do not reinstall on the basis of the earlier warning. Verify the installed variant and isolated progress again before use. Confirm the intended pilot and save pairs before and after a relaunch. The four-pair owner build and later five-pair diagnostic package have different manifests. Never select pilots by row number.
3. **Codex** — Confirm the pilot menu and cold-load by name, then check map text and scrolling, tutorial dismissal, jump, landing, single fare payment and reload on hardware. The iPad still needs normal startup verification. Check cancellation after interruption. Keep engineering and owner trials separate. Restore the unscripted fixture candidate after any engineering runs. Record actual source, package, device, OS and results here.
4. **Aydin** — Complete two unaided New Boston → New Greenland trips per device using separate Intro Pilot and Intro Repeat fixtures. Compare Stick and Point. Withdraw and deliberately re-engage with Sparrow and Carrier, including fighter launch and recovery. Record the steering preference, whether play feels enjoyable and a go or revise decision on the exact candidate. Wider game work waits for that decision.

## Standing constraints

- Read this file, its Claude notes, Git status and log before work. One writer per tree. Coordinate with Muse and record any concurrent work here. Fetch the topic branch and integrate incoming commits without rewriting history. Commit this handoff with each milestone and push to `github/polish/m2-touch-20261224` through the GUI session. Verify the remote SHA. The default push helper targets another branch. Never push to upstream `origin`.
- Aydin's 23 Dec Wesnoth ruling applies. Use a direct login shell in the canonical checkout, with one Mac worker and one device at a time. No admission stack. Use the established GUI signing route. No external distribution.
- Native GLES3. No ANGLE unless required by Apple. Keep replay and verification code behind `STARWARD_REPLAY_TOOLS`, default OFF and absent from shipping builds. Keep validation fixtures out of shipping packages.
- Fixtures only. Never load, drive, modify or reset Aydin's real pilot or use the live save store for testing. The unscripted fixture store is `starward-m2-v2`. Diagnostic runs use `starward-replay-v2`. A fixture-free shipping build uses the live store and must not be launched for these tests.
- Onboarding scope and M2 acceptance are separate decisions. Follow the owner’s ruling and the actual design document. Preserve Muse’s notes above.
