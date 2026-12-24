# Isolated M2v2 engine fixtures

`generate.cpp` is a host executable entry point, built against the same engine
objects/libraries as this checkout (excluding the normal main), with `-I source`
and the project's C++ standard/dependencies. It has no machine-specific includes
or paths. Build and run directly in the host checkout. This is a host-only test tool.

```text
fixture-generator <absolute resource-root> <fresh disposable config dir>
```

The resource root contains `data/starts.txt`. The config directory must be an
absolute path that does not exist, including an empty existing directory. Never
pass an owner config directory. A failed run leaves diagnostic output in its new
directory; use another fresh directory for the next run. No old fixtures are read,
overwritten or removed.

The [owner playtest](../M2-PLAYTEST.md) uses the earlier four-pair package. The current generator adds a fifth pair for the diagnostic Barge control. The examples under `ios/fixtures/endless-sky` do not form a complete v2 package. Always use fresh generator output for new validation packages.

On success each of `saves/` and `pilots/` contains five files. Use
`M2v2 Intro Pilot` for the first passenger trip and `M2v2 Intro Repeat` for
the second. Both use the stock Sparrow and keep separate progress. Confirm
that each pilot is still at New Boston with the fare available before starting.
Existing saves survive a relaunch. Use `M2v2 Sparrow Combat` and
`M2v2 Carrier Combat` for the armed trials.

The engine also creates support files in the disposable config. The redundant
spaceport snapshot created by the engine's initial Save is removed from this
new disposable directory and its profile registration, leaving one save per pilot.

One stable PlayerInfo owns every condition binding during GameData loading,
per-player default StartConditions, generation and reload. No start or mission
flags are fabricated. After gifting all ships, the generator calls
`UpdateCargoCapacities()` because adding a ship updates its cargo hold but not
the player's aggregate capacity; mission offer checks use that aggregate free
bunk count. Each pair passes checks before saving and after loading:
the five default conditions/license, New Boston/Rutilicus, legitimate owned
flagship, crew/location, capacity, individual and fleet FlightCheck, and derived
ship conditions. All five retain the exact offered Intro [0] landing mission:
one passenger destined for New Greenland. If the first landing offer is the
exact invisible `Archon Personality Compatibility Patch`, the generator calls
its `Mission::OFFER` action with a UI object and verifies that it opened no UI,
then queries the offer again. It never accepts an offer or bypasses a visible
choice. Both Intro Sparrows keep their stock loadout. The combat Sparrow exchanges one
Beam Laser for a Meteor Missile Pod and seven missiles using engine
capacity/outfit APIs: the 14-space Meteor Missile Launcher exceeds the 12 space
left after removing the beam laser. The Carrier keeps its stock armed
secondary loadout and owns a compatible Dagger Fighter. Both combat flagships must
have a mounted secondary with ammunition after reload.

`M2v2 Barge Negative` is generated with the stock Star Barge starter, preserving
its stock Anti-Missile Turret as its only weapon. The generator validates that exact
flagship and outfit after save and reload. `ENGINE_RELOAD_OK` is printed for each
pair and `M2V2_FIXTURES_OK` only after all five checks pass. Reload clears PlayerInfo and reads saved data; it is not a fresh
process. These are offered missions, not accepted passenger saves. Acceptance,
arrival, single 10000-credit payment, actual missile firing/ammo decrement,
takeoff bay loading, deploy/recall and physical-device touch acceptance remain
separate checks. A landed carrier normally has empty bays; the owned fighter and
engine compatibility/flight checks establish its readiness, not deploy success.
