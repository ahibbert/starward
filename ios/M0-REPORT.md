# Starward M0 report

## Current status

Run started 2026-12-22. Stage 1 dependency qualification is in progress. No iOS device probe has run; no verdict yet.

## Environment and admission

- Source branch: `starward/0.11.4-ios`; upstream pin is to remain at `406661ebc4920816d02ac66e7e89e18554cfe0c8`.
- Coordinator observation at 2026-12-22T10:13:15Z: queue empty, reservation unreserved, 0/2 slots active.
- Pinned external volume UUID `177486B3-BD58-46E8-8732-74394525B9EE` verified; external free space 567,150,968,832 bytes.
- Internal free space 15,146,180,608 bytes (above the 10 GiB admission floor, below the 50 GB target). Any job must declare its expected internal growth and preserve the floor.
- No package versions or port revisions have yet been resolved.

## Stage results

### Stage 1 — dependency qualification

- Checked out vcpkg at the exact required baseline `a3476c776ee5604e46bc6f71845a5e35026e1865` under `../tools/vcpkg`; bootstrap is underway.
- Added an iOS arm64 chainload toolchain and `arm64-ios` overlay triplet, plus a small probe manifest for SDL2, libpng and libjpeg-turbo.
- Successfully built and installed SDL2 2.32.10, libpng 1.6.50, libjpeg-turbo 3.1.2, and transitive zlib 1.3.1 for arm64-ios. All baseline port versions are port-version 0; ABI hashes and evidence path are in `ios/DEPENDENCIES.md`.
- Full game iOS/GLES configuration ran with the brief's requested flags and found SDL2, PNG, and JPEG. It stopped at missing libavif (`CMakeLists.txt:86`); this and subsequent full-engine media/audio dependencies are explicitly out of scope for M0. Stage 1 dependency qualification is complete.

### Stage 2 — shader probe

Started native GLES probe implementation under `ios/probe/`. It builds for arm64 iOS and packages/signs/installs on the iPhone. Two launches terminated with signal 5 before shader/link/GL log output was captured; see `~/starward-sign.log`. A device screenshot is retained at `../artifacts/iphone-native-probe.png`, but it does not establish that the probe presented. The current draw is only a minimal diagnostic (not the required representative scene), lifecycle ×10 and offscreen tests are not implemented, and ANGLE remains pending. Stage 2 is blocked on isolating the native startup/termination failure and completing the required probe coverage.

### Stage 3 — device run

- Probe app installed on iPhone UDID `00008140-000C31683A01801C` using the GUI LaunchAgent route; install reported success.
- Launch attempts terminated with signal 5 before usable probe logs. Pulled iPhone crash reports under `../artifacts/iphone-crashlogs/`; the report identifies `EXC_BREAKPOINT` in UIKit's `___UIApplicationEvaluateRuntimeIssueForNoSceneLifecycleAdoption_block_invoke` during scene creation, before `main`/SDL rendering. This isolates the current smallest reproducer to a minimal SDL2 iOS app using the legacy UIApplication lifecycle on iOS 27.2.1, not a shader or GLES failure. No accepted scene screenshot or runtime shader results. iPad and ANGLE were not attempted.

## Verdict

Pending physical iPhone evidence. The M0 hard exit criterion has not been met. No backend verdict is claimed.

## Superseded checkpoints

The installed Mac Code bridge reports the queue empty and unreserved, with native build, signing/delivery, and coding capabilities marked as recorded capabilities rather than automatic admission. No build was submitted in this checkpoint. The worker requires a fresh owner reservation and exact admitted job/resource contract; these have not yet been prepared, so dependency installation and device work remain unstarted. The storage guard is currently satisfied for the 10 GiB floor but reports the internal 50 GB target unmet. This is not treated as a build failure or a reason to fall back from the external SSD.

Immediate next action: prepare a finite, source-pinned Stage 1 native job contract under the SSD and claim a short reservation before creating vcpkg/build outputs. Keep install/build roots on the external SSD and declare any unavoidable internal writes. Do not claim a graphics verdict until a physical iPhone probe presents and the required evidence is captured.

The following earlier admission checkpoints are retained for history only; their blockers were superseded by the explicit v2 owner-commissioned-session ruling and admitted job.

Resumed under `CODEX-M0-BRIEF-V2.md`; the live Todoist owner task `6jFFrfC9rc2CJMWR` is active and explicitly commissions this M0 work. The brief's working-mode ruling says not to prepare phase contracts. Current installed host coordinator guidance (`Tools/queue-efficiency-v1/CLIENTS.md` and `PREPARED-PHASES.md`) still requires exact registered phase contracts and existing Mac Code CLI/worker control for coding, native builds, signing and device work. Current coordinator status is fresh and reports unreserved/empty. These requirements conflict at the admission boundary. I have not created build outputs, submitted work, or bypassed the queue.

The supplied storage contract SHA-256 is `736e55c636fd9fb3789d7c635b4f8a0f84355830cd6d0d3ce53ed53a673e06f8`; live preflight at 2026-12-22 reports `valid: true` for the pinned volume and all declared routes. Stage 1 remains unrun. A direct invocation of `development_storage.py` was denied by the filesystem executable bit, so that check was not represented as a pass. No device probe or graphics verdict exists.

**Blocking decision needed:** host execution policy must either accept this owner-commissioned interactive session as an exception to phase admission, or the v2 no-phase ruling must be superseded so an exact phase can be prepared and registered. Until resolved, M0 cannot proceed to build or device execution. No source pin changed.

### 2026-12-22 continuation (v3)

- Confirmed live Mac Code reservation `ace737d1c2c34b1cae7ae8dc7fc79e67` is still held for this task; coordinator shows a running process, so the owner-checkpoint event does not indicate a released reservation.
- Read v3 brief and the sibling Wesnoth fix at `0a5740346742f84e0e29755b14967dd18db7aac5`. Its device-verified fix requires both `UIApplicationSceneManifest` and SDL's `SDLUIKitSceneDelegate` plus attaching SDL's window to the connected `UIWindowScene`.
- Added that scene manifest to the probe and brought the sibling's pinned SDL2 overlay port, including its UIScene patch, into `ios/overlay-ports/sdl2`; dependency script now selects the overlay. This is source preparation only; it has not yet been rebuilt, signed, installed, or device-verified.
- Next admitted checkpoint: rebuild SDL2/probe with the overlay, then run the existing GUI sign/install route and verify launch on the iPhone. M0 verdict remains pending; shader coverage, representative rendering, lifecycle cycles, ANGLE, device screenshot, iPad, and remote push remain outstanding.

### 2026-12-22 continuation (v4, admitted coding job)

- Verified the live coding job `20261222T103833-a5d0a386` is running for task `6jFFrfC9rc2CJMWR`, under reservation generation `ace737d1c2c34b1cae7ae8dc7fc79e67`; storage contract is at `../storage-contract.json`.
- Packet A begins with rebuilding the current UIScene SDL overlay and the probe. Packet B follows on the same physical device run path after launch is proven.
- Prior job `20261222T103442-452735f1` ended `failed_children`; its prior process was stopped and is not being replayed. This v4 job is distinct and currently admitted.

### 2026-12-22 continuation (v4 Packet A result)

- Rebuilt SDL2 2.32.10 port-version 1 from `ios/overlay-ports/sdl2`; vcpkg confirmed `0005-uiscene-lifecycle.patch` was applied. The probe manifest is now selected by running vcpkg from `ios/manifest` in `build-probe-deps.sh`.
- Rebuilt and packaged `../build/Starward.app`, then invoked `io.starward.sign` through `launchctl kickstart gui/501/io.starward.sign`. Install succeeded. The GUI route's console client remained attached after its 30-second capture interval; terminating that owned client allowed the agent to close while leaving the app running on-device.
- Packet A launch proof: iPhone 16 Pro Max UDID `00008140-000C31683A01801C`, process `StarwardM0Probe` PID 99470 remained alive. Captured console is `../artifacts/iphone-console.log`; screenshot captured while the process was alive is `../artifacts/iphone-native-probe-presented.png` (1320×2868).
- Console evidence: GL ES 3.0 / GLSL ES 3.00, max texture size 16384, array layers 2048; all 11 programs logged `LINK=OK`; first frame 178.431 ms. SDL/UIKit emitted unbalanced appearance transition warnings.

### 2026-12-22 continuation (v4 Packet B disposition)

- Packet B is **not complete**. The current on-device image is still the minimal diagnostic draw. It does not render the required palette-swizzled ship over a starfield, translucent effect sprite, ring, bitmap-font text, or clipped offscreen panel with saved/restored framebuffer binding. No default-FBO id was logged, and ten background/return cycles were not exercised.
- The same evidence log confirms successful compile/link of the 11 unchanged game shader pairs through the probe's compile/link flow and captures GL strings, limits and first-frame time. However, the probe does not yet reproduce every `Shader.cpp` behavior or log shader-pair compile results separately.
- The exact remaining Packet B blockers are probe implementation and lifecycle interaction coverage, not an iPhone launch crash. No ANGLE work was started. M0 verdict remains pending ANGLE pending completion of Packet B and its evidence.

### Wrap-up route status

- Requested GUI push could not be performed: `/Users/aydinsareff-hibbert/starward-push.sh` and LaunchAgent `io.starward.push` are absent (`launchctl print gui/501/io.starward.push` reports no such service). Local commits are retained on `starward/0.11.4-ios`; remote head was not verified.
- No native M0 acceptance or ANGLE verdict is claimed. Packet B remains the outstanding source/device work described above.

### 2026-12-22 continuation (v5 Packet B attempt)

- Read the complete v5 brief. The exact admitted coding job is still running as `20261222T105230-b4e7f396` for task `6jFFrfC9rc2CJMWR`, under reservation generation `ace737d1c2c34b1cae7ae8dc7fc79e67`; coordinator sample at 2026-12-22T10:53:06Z shows this generation reserved and no other queued job. The bound storage contract is present and declares the SSD source, dependency, cache, temporary, output and artifact routes plus its demonstrated 1 GiB internal signing-stage exception.
- Re-inspected the probe and game shader sources. Current `ios/probe/main.cpp` still prepends a fixed `#version 300 es`, emits link but not compile outcomes, draws only a clear/scissor diagnostic and exits on quit. The current packaged app has shaders but no real image/font texture-array assets. The requested representative scene, exact `Shader.cpp` version synthesis behavior, offscreen FBO binding evidence, and ten completed background/return cycles therefore remain unimplemented and unverified in this packet.
- No new device run or scene screenshot was produced. The prior `iphone-native-probe-presented.png` is Packet A evidence only and is not relabelled as Packet B evidence. `../artifacts/iphone-native-console.log` and `../artifacts/iphone-native-scene.png` do not yet exist.
- This is an incomplete checkpoint, not a claim that Packet B is accepted. ANGLE remains pending and was not started. The admitted job is still live; do not infer job completion or reservation release from this report.
- Push route inspection: `~/starward-push.sh` and `io.starward.push.plist` now exist, contrary to the prior v4 wrap-up note. Push outcome is recorded after invoking the route below.

### 2026-12-22 continuation (v5 implementation attempt)

- Updated `ios/probe/main.cpp` to synthesize the shader version prefix using the live `GL_SHADING_LANGUAGE_VERSION`, following `Shader.cpp` digit extraction and ` es` suffix behavior, and to log vertex/fragment compile outcomes separately from program link outcomes.
- Rebuilt the probe successfully in the foreground with `./ios/build-probe.sh`; the build completed with 28 existing iOS OpenGLES deprecation warnings and no errors.
- Packet B remains incomplete: the current draw loop is still the diagnostic clear/scissor, and it does not implement game starfield/sprite/font/ring/renderBuffer drawing, FBO save/restore, or ten successful lifecycle cycles. The requested new console and scene screenshot are not yet present. No Packet B device run was performed.

### 2026-12-22 continuation (probe diagnostics)

- Committed the prior probe source transition and deletion of `ios/probe/main.cpp` as `9ec75678b`.
- Added a second logging sink to the probe that writes GL strings, shader compile/link records, texture dimensions/format, FBO bindings and frame diagnostics to `Documents/iphone-native-console.log`, intended for retrieval through the appDataContainer domain. The initial preference-directory retrieval attempt returned device error 7005 (file absent); logging was moved to Documents and the revised probe builds successfully.
- Current iPhone capture `../artifacts/iphone-native-scene.png` is not representative-scene evidence: visual inspection showed flat tan/black regions. The app-container log has not yet been retrieved for the revised build. Ten background/return cycles have not been implemented or verified. Stage 2/3 remain incomplete; overall M0 verdict is pending ANGLE.

### 2026-12-22 continuation (live evidence capture)

- Rebuilt, signed, installed and launched the probe on iPhone `00008140-000C31683A01801C`. Captured `../artifacts/iphone-native-scene.png` while PID 99719 was running, before termination. Visual inspection shows a palette-colored ship and clipped blue panel on a dark background; the requested visible starfield, ring and bitmap-font text are absent. This is not a representative-scene pass.
- Console output from the live GUI route confirms GL ES 3.0 / GLSL ES 3.00; vertex and fragment compile plus link OK for sprite, starfield, ring, font and renderBuffer; textures decoded as ship 90x110, effect 60x100 and font 3528x36 RGBA8; default FBO 1 and panel pass binding 2 restored to 1. The probe emitted `FATAL lifecycle cycle automation requires native background route; no cycles claimed`.
- A `devicectl` screenshot taken before termination contains the ship and panel, but no ten-cycle lifecycle proof. The pulled log was zero bytes: TeeBuf::sync short-circuits the file-buffer sync after the stdout sync succeeds. Corrected the tee sync implementation to flush both sinks. This correction is not yet rebuilt or device-verified.
- The available `devicectl device simulate` commands on this device expose biometrics, location, shake and statusBar only; none drives app background/foreground. Process suspend/resume is not accepted as a genuine iOS background/return cycle. No `RETURN cycles=10` claim is made. Stage 2/3 remain incomplete; overall verdict pending ANGLE.

### 2026-12-22 continuation (scene evidence diagnosis)

- Fresh iPhone launch PID 99749 was captured before termination. The appDataContainer pull succeeded but produced a zero-byte log despite the prior tee sync correction. Process termination via SIGTERM exceeded the 10-second wait; the GUI route remained responsible for eventual closure.
- Identified the remaining log defect: TeeBuf::overflow writes into the filebuf without synchronizing it, and newline output does not invoke TeeBuf::sync. Added a filebuf sync after each emitted character and rebuilt successfully. This latest flush correction is not yet signed or device-verified.
- The prior live screenshot evidence showed ship and panel, with starfield, ring and text absent. This run has not yet obtained usable per-element diagnostics or a complete scene. Lifecycle cycles remain not run. Stage 2/3 incomplete; overall verdict pending ANGLE.

### 2026-12-22 continuation (live draw diagnostics)

- Captured the host-side live console through the GUI sign/install route and screenshot while PID 99777 was presenting. Pulled `../artifacts/iphone-native-console.log` from `Documents/iphone-native-console.log`; it is 160,344 bytes and contains GL/shader/FBO and per-element draw diagnostics. File log sink was left unchanged as requested.
- Scene screenshot inspection: ship and clipped composited panel are visible, and the bitmap `M` glyph now appears. Starfield and ring remain visually absent. Per-draw console records show starfield 216 vertices, ring 4 vertices, font 4 vertices; every recorded GL error is 0x0 with blend enabled, depth/scissor disabled. The star shader uses triangles, not GL_POINTS/gl_PointSize. An explicit full-size ring quad and per-vertex font UVs were added; font is now visible, but ring and stars still need diagnosis.
- Root causes fixed so far: ring used a half-size quad although ring.vert expects unit-square vertices; font's `corner` attribute was a constant zero instead of per-vertex UV corners. Increasing star quad size/brightness did not make stars visible. Lifecycle cycles remain not-yet-run. Packet B scene is incomplete; overall M0 verdict pending ANGLE.

### 2026-12-22 continuation (procedural vertex placement)

- Logged generated star vertices and ring clip bounds to the live console. First star clip positions are approximately (-0.875,-0.900), (-0.950,-0.825), (-0.950,-0.975); ring bounds are (0.2135,-0.414) through (0.5565,0.174). These are inside GLES clip space. Logged sprite center is near (0,0).
- Fresh screenshot was captured while PID 99785 was running and inspected. It still shows ship, panel and bitmap M; starfield and ring are absent despite in-clip CPU-computed positions and zero GL errors. The vertex-placement hypothesis is not sufficient; scene remains incomplete and no root cause is claimed for starfield/ring.
- The live console log is available at `../artifacts/iphone-native-console.log` with per-draw state and positions. Lifecycle cycles remain not-yet-run due the documented lack of a physical-device background/foreground driver in the available devicectl route. Overall M0 remains pending ANGLE.
