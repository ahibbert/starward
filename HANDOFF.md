# Starward · Codex handoff

- **Project** — Starward, the unofficial Endless Sky iOS port
- **Codex thread** — `01a2a47f-9eb7-7103-8248-49eb3769f026`
- **Working directory** — `/Volumes/Mac-Development/MacMini/starward/src` (Git root inside the canonical `/Volumes/Mac-Development/MacMini/starward` tree)
- **Branch** — `polish/m2-touch-20261224` on `github` (`ahibbert/starward`)
- **Checkpoint** — 24 Dec 2026, 17:52 AEDT. Replay launch fix on top of Muse's `d2074c104` and coordination commit `97820c6f1`. Native packages verified locally. Neither device was changed by this milestone.

## Notes from Claude

Muse can leave dated notes here. Preserve this section across updates.

## Revision goal and decision

Qualify touch-first flight and combat on iPhone and iPad before expanding the port. The M2 owner decision remains open. No unaided trips or owner verdict are recorded here. A scripted touch, a host-engine journey and an owner playtest answer different questions.

**Do not hand the iPhone over for playtesting yet.** Muse installed an engineering replay build for the afternoon fire tests. The morning unscripted receipt no longer establishes the phone's state. No subsequent restoration was confirmed. A replay script may still be present. The phone was unavailable at the last check.

**iPad** — The 12:47 unscripted installation still matched the installed app URL and device at 17:43. The iPad was locked. Starward and Wesnoth both had processes present. Neither was interrupted. Confirm availability and current fixture progress before testing. A process alone gives no evidence of gameplay.

## Done and evidence

- `206e459eb` fixed touch mapping on resume. Subsequent M2 work added independent touch controls, cancellation, navigation and combat actions. `e12d2f6c2` adjusted the map, planet text and tutorial target.
- On iPhone, engineering input accepted a New Greenland passenger, plotted the route and departed. A copied checkpoint and a separate fresh fixture completed the trip in the Mac engine, earned 10,000 credits once each and reloaded paid. Physical arrival, payment and persistence remain open.
- `db7bcb4f6` through `27b5f6128` cancel diagnostic input after backgrounding and check run-specific pilot, transfers, landing and fare. Four C++ suites, 27 Python tests and seven SDL cases passed at that checkpoint. The unsigned gate executable matched `e12d2f6c2` (SHA-256 `a6194dea7ddbbe65b4a2bcae1a4f0044b87c7c66d69dddfcd57fd84223ba142b`).
- At the morning installs, all eight original phone files and six original iPad files matched the private backups. The iPad background parse initialized all eight isolated files and reported success. The console timed out at 35 seconds. The matched probe was stopped and verified gone. Normal foreground launch remains unverified by that probe. See `../artifacts/m2v2-27b5f6128c821c4699e691320e1227c34ee2e822/pad-receipt.json` and private receipts under `../artifacts/m2v2-devices-5291e8776-1129/`. Keep these off Git.
- Muse's `d2074c104` added the fifth fixture, Barge Negative, and iPhone fire scripts. Use existing evidence under `../artifacts/`. In `replay-fire-primary` frames 014–015 show the Sparrow beam. In `replay-fire-secondary-selected` frames 015–017 show ammo 7 → 5 → 4 after Cycle selected the secondary. Missile visibility was inconclusive. In `replay-fire-barge` the stock anti-missile-only Barge stayed alive with no offensive shot through frame 019. Do not repeat that work or count it as owner combat acceptance.

### Replay relaunch protection · 17:52 AEDT

The old diagnostic driver issued the same tap on both launches with one saved script and run ID. The SDL reproducer recorded two dispatches, then four cumulative. See `../build/m2v2-relaunch15.jwBxPk/`. The new runner passes a matching 32-hex ID as an explicit process argument. A normal relaunch leaves the saved script inert and the log unchanged, including after an interruption. An operator deliberately supplying the same matching argument can still replay it. The fix does not change any app already installed.

- Use the matching runner and rebuilt diagnostic app together. Copying two files alone no longer starts a run. The physical-device argument forwarding check is still open. Do not use the earlier phone replay for owner trials.
- The real SDL producer passed seven prior scenarios, four missing or invalid argument cases and two retained-file relaunches. See `../build/m2v2-consent16/test.log`. All 28 Python tests passed, including the launcher stub for successful forwarding and failure of either file transfer.
- Both arm64 iOS 15 variants built. The clean binary is byte-identical to the previous clean build and excluded all replay symbols and validation fixtures. The diagnostic executable SHA-256 is `89f0a53b1c9651f43b04ed9c10d306df55141d1a9da889963ed69a936076c7a7`. Both had 7,397 matching runtime files. All ten generated diagnostic fixture files matched by size and hash. See `../artifacts/m2v2-relaunch15.mK3AxK/`.
- Assemble the five-pair validation package from engine-generated fixtures such as `../build/host-fixture-engine/fireproof-fixtures-config-2/` after checking the generation receipt. The checked-in examples alone lack four v2 pairs. Assembly correctly refused that incomplete input.

## Next work, in order

1. **Aydin or Muse** — Flag any later phone restoration or playtest results here. Aydin, please reconnect the phone and identify a free, unlocked device. No need to repeat the authorization for serial fixture testing. Do not take over another session.
2. **Codex** — Before foreground use, check the installed variant and isolated store. On iPhone restore the verified unscripted fixture build through the GUI signing route if still on replay. Preserve existing fixture progress. Confirm the intended pilot and save pairs before and after a relaunch. The earlier four-pair build and later five-pair package have different manifests. Never infer the variant from the version string or select by row number.
3. **Codex** — Check normal startup, map text and scrolling, tutorial dismissal, jump, landing, single fare payment and reload on hardware. Check cancellation after interruption. Keep engineering and owner trials separate. Restore the unscripted fixture candidate after any engineering runs. Record actual source, package, device, OS and results here.
4. **Aydin** — Complete two unaided New Boston → New Greenland trips per device using separate Intro Pilot and Intro Repeat fixtures. Compare Stick and Point. Withdraw and deliberately re-engage with Sparrow and Carrier, including fighter launch and recovery. Record the steering preference, whether play feels enjoyable and a go or revise decision on the exact candidate. Wider game work waits for that decision.

## Standing constraints

- Read this file, its Claude notes, Git status and log before work. One writer per tree. Coordinate with Muse and record any concurrent work here. Fetch the topic branch and integrate incoming commits without rewriting history. Commit this handoff with each milestone and push to `github/polish/m2-touch-20261224` through the GUI session. Verify the remote SHA. The default push helper targets another branch. Never push to upstream `origin`.
- Aydin's 23 Dec Wesnoth ruling applies. Use a direct login shell in the canonical checkout, with one Mac worker and one device at a time. No admission stack. Use the established GUI signing route. No external distribution.
- Native GLES3. No ANGLE unless required by Apple. Keep replay and verification code behind `STARWARD_REPLAY_TOOLS`, default OFF and absent from shipping builds. Keep validation fixtures out of shipping packages.
- Fixtures only. Never load, drive, modify or reset Aydin's real pilot or use the live save store for testing. The unscripted fixture store is `starward-m2-v2`. Diagnostic runs use `starward-replay-v2`. A fixture-free shipping build uses the live store and must not be launched for these tests.
- Onboarding is a separate decision. Muse's design is at `~/workspace/apps/starward-onboarding-design-2026-12-24.md` on Muse's machine. Ask Aydin which v1 subset to build before implementing any part of it.
