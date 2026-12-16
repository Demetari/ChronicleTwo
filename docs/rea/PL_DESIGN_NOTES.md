# Design notes for Plunder & Lightning (from the DC2 mod work)

Rick, Dec 15 2026: the DC1/DC2 mods are where Plunder & Lightning (the UE5 spiritual successor) ideas get
prototyped first. Each entry records a mod decision in engine-neutral terms so the P&L spec can pick it up.
Format: what it does, why, the tuned numbers, and what playtesting said (if anything yet).

## Input
- **Press-to-join** (PC port 0.0.0.28, restored 0.0.0.37). Controllers don't get a player slot when they connect; they
  join on their first button or stick input (stick past ~50%), taking the lowest free slot. Why: an idle paired
  Bluetooth pad grabbed Player 1 and made the pad in hand look dead. P&L: same rule for local co-op.
- **Keyboard/mouse defaults** (0.0.0.28). Left mouse confirm/attack, right mouse sub-weapon, middle mouse and F guard,
  jump on Square / Space, quick item on L2 / Q or E (0.0.0.37, Rick: jump and item never share a button). Camera zoom reset has no default key. P&L: guard on a mouse button, not a far keyboard key.

## Audio
- **Audio standard**: game audio at 1.1x game speed with time-stretch, original pitch and tempo. P&L: game speed and
  music speed are separate clocks; never pitch-shift music with game speed.
- **5.1 surround** (0.0.0.37): an upmix of the stereo mix, switchable live. P&L: author in surround natively.

## Combat
- **Guarding blocks all damage** (0.0.0.35a), whatever the attack. Why: a guarded hit taking you to 1 HP felt unfair.
- **Attack steering** (0.0.0.35b): 12 degrees a tick during a swing and for 20 ticks after; off while locked on (DC1 feel).
- **Limit Break / Engineering** level-up picks (0.0.0.35a): broken weapons still deal 1% x level of their damage;
  level% (max 50%) chance a breaking hit auto-repairs instead.
- **One upgrade system** (0.0.0.37, Rick's call): level-ups and "blessed" chests feed the same pick screen and the same
  save, instead of a second blessing system. 13 picks: Throw Speed, Attack Range, Attack Power, Stealth, Stack Size,
  Limit Break, Engineering, Max HP (+10), Defense (+2), Lock-On (+2% a level vs the locked target), Pickup (+10% radius
  a level), Move Speed (+3% a level, max +60%), Jump (+5% height a level). "Decide later" banks a point.
  P&L: one progression screen fed by several sources; a reward chest that also hands out loot feels better than an
  empty one. Blessed chests glow gold and each floor announces how many it has, so exploring has a goal.
- **Upgrade cards** (0.0.0.37): a pick deals 3 random upgrades, not the full list. Common +1 level 70%, Rare +2 24%,
  Epic +3 6%; blessed chests Rare 70%, Epic 30%. Owned upgrades weigh 1.5x so builds can form; one reroll a pick; putting a
  pick off keeps the same cards. Why: with the full list every run took the same best order. Not playtested yet.
- **Kill-loop picks** (0.0.0.38): Bloodlust (kills under 4 s apart stack +1% damage per level each, 10 stacks) and
  Vampire (heal per kill). Why: most picks only grow numbers; these reward aggressive, fast play and change pacing.
  P&L: give the upgrade pool verbs and rhythms, not just stats.

## Dungeons
- **Monsters stay visible** (0.0.0.37): DC2 shows and runs monsters only within 4 cells' walk of the player, so most
  of a floor's monsters pop in and out. The mod widens it to 40 (QA: 10 still popped). P&L: cull by distance and camera, not by walk depth,
  and keep sleeping monsters visible.
- **Back floors** (0.0.0.30-0.0.0.35a): a chain of deeper bonus floors reached by dropping off ledges. +10% monster HP
  and attack per depth, deeper loot tables, a jester (2-item) chest every second depth, a mimic boss at depth 10,
  and a Stamina timer (100 to 0 over 4 minutes, +10 a kill, 2% HP a second at 0, never below 1 HP).
- **Respawn waves** (0.0.0.23): one wave about every minute (coded as 30 s at 60 Hz, but game logic ticks at 30 Hz; QA kept the slower pace once every monster stayed awake), at most 80 a floor, 40 live, 800 units from the player, drawn
  from other dungeons' monster pools and shown blue on the minimap.
