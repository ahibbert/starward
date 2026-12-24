# Starward — New-Player Onboarding Design

**Date:** 24 December 2026 · **Status:** Design only — no code. Commissioned by Aydin 24 Dec 2026 after his first real play session ("I have no idea what or how to do").
**Scope rule:** no new game content, no changes to game balance or missions. Everything below is presentation layer: overlays, one reference screen, message-channel explainers, and reuse of upstream's existing help system.

---

## 0. What exists today (verified in the repo, 24 Dec)

- **The flight pad** (`source/ios/FlightLayout.h`) has 17 labelled buttons plus a steering stick:
  - Top row: **Menu, Map, Jump, Land, Pause, Speed**
  - Bottom-centre row: **Stick, Assist, Nearest, Cycle, Fighters**
  - Bottom-right pad: **Fire, Secondary, Stop, Boost, Reverse, Thrust**
  - Bottom-left: the steering stick area.
- **Fire is press-and-hold** (`MainPanel::UpdateMobileControl`): holding **Fire** issues `Command::PRIMARY | AUTOSTEER` (the ship also turns toward its target); holding **Secondary** issues `Command::SECONDARY`. Nothing in the game tells a touch player this.
- **Two steering schemes**, toggled by the **Stick** button (`Mobile::Scheme`). Switching already posts a one-line message — *"Hold or drag to steer. Tap to target."* (Point) or *"Drag the stick to steer."* (Stick) — via `Messages::Add`, the same transient message channel the **Jump** button uses for *"Check your route and fuel on Map."* That channel is the established, in-style place for the new explainers in §3.
- **Upstream's help system ships in the port**: `data/_ui/help.txt` holds ~40 contextual topics shown once, in context (first visit to the outfitter, first time stranded, etc.). The port has already begun adapting it — there are touch variants (`help "navigation mobile"`, `"map mobile"`, `"stranded mobile"`, `"disabled mobile"`, `"escorts mobile"`, `"recovery mobile"`). But the desktop topics still speak in keyboard terms (`<Initiate hyperspace jump>`, "press…"), and **no topic explains the flight pad itself**.
- **Upstream's intro missions ship and run**: `data/human/intro missions.txt` — `Intro [0]` (the passenger trip, New Boston → New Greenland in Aydin's save) and the ship-specific `[1..3 Transport]` / `[1..3 Freighter]` follow-ups, with a passenger who gives tips en route. They teach the *game*; nothing teaches the *controls*.
- **The prompting case**: a stock **Star Barge** (category "Light Freighter", `data/human/ships.txt`) fits exactly one weapon outfit — an **Anti-Missile Turret**, which fires automatically at incoming projectiles and can never be fired by command (`Ship::Fire` branches anti-missile weapons away from command firing). It has weapon capacity 20 and outfit space 130, so a gun *can* be fitted — at an outfitter. Pressing Fire or Secondary in a stock Barge therefore does nothing, silently, forever. That silence is the bug this design fixes.

**Design principle:** extend the patterns the port already has (one-shot contextual help topics; `Messages::Add` one-liners; labelled buttons) rather than inventing a new tutorial system. Every element is dismissible, shows at most once per pilot unless stated, and never blocks input.

---

## 1. First-flight tutorial: contextual coach-marks

Five moments, one short overlay each. An overlay is a small card anchored near the control it names, with one sentence and a single **Got it** tap; tapping anywhere else also dismisses it. Each fires once per pilot, is recorded in the pilot's conditions alongside the existing `help:` flags (same persistence, same "never again" semantics), and the whole sequence can be switched off at the first card ("Skip tips" link) or in Preferences (§5).

| # | Trigger | Anchored to | Copy (draft, upstream tone) |
|---|---|---|---|
| 1 | First launch of a new pilot, on the planet screen | The **Depart** button | "This is your ship. When you're ready to fly, tap **Depart**. Your passenger is waiting — check the **Spaceport** if you haven't met them yet." |
| 2 | First undock (first frame in space, engine unpaused) | The steering stick (bottom-left) | "Drag the stick to steer. Hold **Thrust** to move, **Stop** to brake. Take your time — nothing out here is in a hurry." |
| 3 | 10 seconds after #2, or first **Thrust** hold, whichever is later | The top row | "**Map** shows the star chart and your route. **Jump** flies to the next system on that route. **Land** sets you down when you're near a planet." |
| 4 | First time the flagship is in the same system as its mission destination | The **Land** button | "You're here. Fly close to the planet, then tap **Land**." |
| 5 | First landing after any flight | The planet panel service buttons | "Planets are where things happen: the **Outfitter** changes your ship, **Trading** buys and sells cargo, the **Job Board** and **Spaceport** offer work." |

Rules:
- Never two cards on screen at once; if a trigger fires while another card is up, it queues until the current one is dismissed, and expires unshown if its moment passes (e.g. #4 if the player lands without it).
- Cards never appear in combat (hostile target on the flagship), while paused, or while any dialog/mission panel is open.
- Cards are per-pilot, not per-device: a second pilot sees them again (they're short); a "Tips" toggle in Preferences turns them off globally.
- Total reading load: five sentences across the first ~15 minutes. Anything longer belongs in §2/§3, on demand.

 Deliberately **not** coached: Assist, Cycle, Fighters, Speed, Boost, Reverse. They are discoverable from the reference screen (§2) and irrelevant in the first hour; coaching them would be noise.

---

## 2. "How to fly" reference screen

One screen, reachable from the main menu (a **How to Fly** button beside Preferences) and from the pause menu. It is a static diagram of the flight pad exactly as `FlightLayout` draws it — same positions, same labels — with a one-line plain-language gloss under each control. It reuses the existing button art and fonts; no new assets beyond layout.

| Control | Gloss for the reference screen |
|---|---|
| Steering stick (bottom-left) | Drag to turn your ship. In Point steering (§4), touch and drag anywhere instead. |
| **Thrust** | Hold to fly forward. |
| **Reverse** | Hold to thrust backwards — slow, but useful for docking your aim. |
| **Boost** | Hold for afterburner: faster, hotter, burns extra fuel. *(When your ship is disabled or stranded, this button becomes **Hail** — use it to ask a nearby friendly ship for help.)* |
| **Stop** | Brake to a halt. Also cancels a jump in progress. |
| **Fire** | Hold to fire your guns. Your ship turns toward your target while you hold it. Only works if a gun is fitted — see your ship's outfits. |
| **Secondary** | Hold to fire secondary weapons (like missile launchers), if fitted. |
| **Cycle** | Cycle which weapon group Secondary fires. |
| **Nearest** | Target the nearest ship. Tap a ship on screen to target that one instead. |
| **Assist** | Toggle: your ship automatically engages the hostile ship you've targeted. |
| **Fighters** | Launch carried fighters; tap again to call them back to dock. |
| **Stick** | Switch steering between Stick and Point (§4). |
| **Map** | The star chart: pick a destination system to set your route. Prices you've seen are shown here too. |
| **Jump** | Jump to the next system on your route. Needs fuel — the button will tell you if something's missing. |
| **Land** | Land on the planet or station you're near. |
| **Pause** | Pause the game. The map and menu still work while paused. |
| **Speed** | Toggle fast-forward, for long quiet flights. |
| **Menu** | Main menu: save, load, preferences, and this screen. |

Footer line: "New to the game itself? Your first passenger will explain the rest — and the **Spaceport** is where work finds you."

---

## 3. "Your first hour" guide + the unarmed-ship explainer

### 3a. The intended path (surfaced, not enforced)

Upstream already built the path; the port just never points at it. The guide is a single help-style dialog, offered once from the planet screen of a brand-new pilot ("New captain? Tap for a 1-minute briefing") and permanently reachable from **How to Fly** (§2). Content, in upstream's voice:

1. **Take the passenger.** The Intro chain (`Intro [0]` → the Freighter/Transport follow-ups) is the game's own tutorial: a passenger pays you to fly them, and talks you through the trip. Point 1 of the guide simply says: accept it in the **Spaceport**, then **Depart**.
2. **Fly the loop.** Map → set route → Jump → Land. The guide names the four buttons (§1 cards 3–4 reinforce in context).
3. **Earn.** After the intro trips: the **Job Board** for paid deliveries, **Trading** for buy-low/sell-high (the existing `help "trading"` topic covers mechanics on first visit).
4. **Improve the ship.** First spare credits go to the **Outfitter**: this is where the guide plants the seed for §3b — "a freighter's starting turret only shoots down missiles; if you want to fight, buy a gun here and it will be fitted to your ship."

No missions are added, altered, or rebalanced; the guide only describes the chain that already exists and is already active in a new pilot's save.

### 3b. The unarmed-ship explainer (the fix for Aydin's report)

When the player holds **Fire** and the flagship has **no outfit capable of command firing** (no gun/turret weapon other than anti-missile point defence), post one message via `Messages::Add` — the same channel and style as the existing Jump and steering messages:

> **"No gun fitted. Your turret shoots down missiles on its own — buy a gun at an Outfitter to fire manually."**

Rules:
- Fires at most once per flight (undock resets it), and only on a genuine hold (≥ ~0.5 s), not a stray tap.
- If the ship has a gun fitted but it cannot fire for a transient reason, this message does not apply — silence is correct there, the gun visibly works the rest of the time.
- **Secondary** gets the twin message when held with no secondary-capable outfit fitted:

> **"No secondary weapon fitted. Missile launchers and other secondaries are fitted at an Outfitter."**

- Both messages also exist as entries reachable from §2, so the explanation survives after the message fades.
- Detection is a ship-fit query at press time (weapons among outfits, excluding anti-missile-only), not a hard-coded ship list — it stays correct for every starter ship and every later fit.

This is the single highest-value element in the document: it converts a silent, confidence-destroying nothing into a one-line answer at the exact moment of confusion.

---

## 4. Steering modes, explained at first use

Today the only explanation is the transient line posted when the **Stick** button is tapped. Design:

- **Default for a new pilot: Stick.** It is the mode with a visible control; Point has no on-screen affordance at all.
- The first time a player taps **Stick** to change mode, show coach-mark #6 (same system as §1, once per pilot), anchored to the button:
  - Switching to Point: "Point steering: hold or drag anywhere to steer toward your finger. Tap a ship to target it. The stick is hidden in this mode."
  - (The existing one-line message still posts on every later toggle.)
- In Point mode, a **tap is a target selection** (the port's `PointSteer` rule: a press that becomes a drag of ≥8 pt or a hold of ≥160 ms becomes steering; a clean tap targets). The coach-mark says this in one sentence, above — it is the one non-obvious gesture in the whole control scheme.
- The **How to Fly** screen (§2) shows both modes with a line each, and states which is currently active.

---

## 5. Reuse vs port-new

| Element | Source |
|---|---|
| Intro mission chain, passenger tips | **Reuse upstream as-is** (`data/human/intro missions.txt`). The guide (§3a) only points at it. |
| Contextual help topics (outfitter, trading, shipyard, bank, stranded…) | **Reuse upstream** (`data/_ui/help.txt`), including the port's existing `"… mobile"` variants. |
| Desktop help topics that speak in keyboard terms | **Port task, data-only:** add `"… mobile"` variants for the handful a first-hour player actually meets (navigation and map already done; add outfitter, trading, shipyard), selected on touch the same way the existing mobile variants are. No engine change. |
| Coach-marks (§1, §4) | **Port-new**, small: one overlay card type + per-pilot once-flags in the same conditions store the help system already uses. |
| How to Fly screen (§2) | **Port-new**, one static panel reusing flight-pad art and labels from `FlightLayout`. |
| First-hour guide (§3a) | **Port-new text**, delivered through the existing help-dialog machinery. |
| Unarmed-ship explainers (§3b) | **Port-new**, two `Messages::Add` call sites in `UpdateMobileControl` + a ship-fit check. Smallest element in the design. |
| Preferences toggle for tips | **Port-new**, one boolean alongside existing preferences. |

Tone: all new copy follows upstream's register — dry, brief, second person, no exclamation marks, no "tutorial voice". Drafts above are written to that standard and should be edited against `help.txt` before shipping.

---

## 6. Scope, effort, and the recommended v1

Effort is stated in the programme's working units — one focused Codex session ≈ half a day of agent work including build + device verification.

| Element | Effort | Notes |
|---|---|---|
| §3b Unarmed-ship explainers (Fire + Secondary) | **0.5 session** | Two message call sites + fit check + once-per-flight gating. Device-verify on a stock Star Barge and on an armed ship. |
| §2 How to Fly screen | **1 session** | Static panel; the work is layout at iPad + iPhone sizes and wiring the menu entry. Copy is written above. |
| §3a First-hour guide dialog | **0.5 session** | Text + one help-style dialog trigger; copy above needs an upstream-tone edit pass. |
| §1 Coach-marks (5 cards + §4 card) | **1.5–2 sessions** | The overlay card, trigger plumbing, once-flags, combat/dialog suppression, queueing. The only element with real interaction risk. |
| §5 Mobile help variants (outfitter, trading, shipyard) | **0.5 session** | Data-only; write and wire three topics. |
| Preferences tips toggle | **0.25 session** | Rides along with §1. |
| **Total** | **≈ 4–4.5 sessions** | |

### Recommended v1 — the smallest version that would have un-stuck Aydin

1. **§3b explainers** — had this existed, his report would have been answered by the game itself, in one line, at the moment he pressed Fire.
2. **§2 How to Fly screen** — answers "what do all these buttons do" in one place, including the Fire-needs-a-gun fact and both steering modes.
3. **§3a first-hour guide** — answers "what do I actually *do*" by pointing at the intro chain that was already sitting in his mission list.

**v1 total: ≈ 2 sessions.** Defer to v2: the §1/§4 coach-mark system (valuable, but it is the only element with interaction risk, and v1 already covers its content on demand) and the §5 extra help variants (polish on an already-working system).

---

*Prepared for Aydin's ruling on the v1 subset. No code written; no game data changed.*
