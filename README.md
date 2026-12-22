# Starward — Unofficial Port

**An unofficial iOS (iPhone and iPad) port of [Endless Sky](https://github.com/endless-sky/endless-sky).**

Endless Sky is a free, open source space trading and combat game created by
Michael Zahniser and the Endless Sky contributors. It has an Android port,
but no iOS version. This project brings it to modern iPhones and iPads,
starting from the pinned upstream release **v0.11.4**
(`406661ebc4920816d02ac66e7e89e18554cfe0c8`).

Upstream's own README is preserved in this repository as
[README.upstream.md](README.upstream.md).

## Why this exists

This project exists to support the open source game and its community —
nothing else. It is a labour of love by a player who wants Endless Sky in
his pocket, and who wants anything useful built here to be available to
the upstream project.

## Non-monetisation pledge

**This port is free, and it will not be monetised in any way — no price,
no ads, no in-app purchases, no paid content, ever.**

If you would like to give money, give it to the people who actually made
the game: support the Endless Sky project via
[endless-sky.github.io](https://endless-sky.github.io/). They earn it;
this port just carries their work to a new screen.

## Unofficial status and credit

This port is **not affiliated with, sponsored by, or endorsed by** the
Endless Sky project. All credit for the game — its code, art, music,
writing and design — belongs to Michael Zahniser and the Endless Sky
contributors. Touch-input work is adapted, with credit, from
[thewierdnut/endless-mobile](https://github.com/thewierdnut/endless-mobile),
the Android port; each adopted change records its origin.

The project owner will contact the Endless Sky maintainers once a working
prototype exists. Until then, nothing here should be read as speaking
for them.

## Licence

- Game code: GNU General Public License v3 or later, as upstream
  (see `license.txt`).
- Art, music and other assets: under their upstream licences, recorded
  per-file in `copyright` (GPL-3+, CC BY-SA, CC BY, CC0 and public domain,
  as applicable to each work). Those notices ship with the game.
- This repository is the complete corresponding source for any binary
  distributed from it, including the iOS patch set under `ios/` and any
  platform commits on top of the pinned upstream tag.

## Status and scope

Work in progress, started 22 December 2026. The first target is
deliberately narrow:

- Pinned upstream base: v0.11.4 (see branch name).
- iPhone and iPad, landscape, touch-first flight controls.
- Full bundled game content, offline play, local saves.
- No plugins, no TestFlight or App Store release yet — direct
  development installs only, until the flight controls have been
  proven fun on real devices.
