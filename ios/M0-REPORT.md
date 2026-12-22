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

Not yet run. Next: pin vcpkg to manifest baseline `a3476c776ee5604e46bc6f71845a5e35026e1865`, add iOS toolchain/triplet and configure/build SDL2 2.32.10, libpng and libjpeg-turbo. Full engine audio/media dependencies are out of scope; record blockers if encountered.

### Stage 2 — shader probe

Not started. Both ANGLE and native GLES device probe results are pending.

### Stage 3 — device run

Not started. Device install, console evidence and screenshot are pending.

## Verdict

Pending physical iPhone evidence. The M0 hard exit criterion has not been met.
