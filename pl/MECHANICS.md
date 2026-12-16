# Plunder & Lightning mechanics spec

Engine-neutral rules for P&L. Each rule is prototyped in the Dark Cloud 2 port
mod first, then carried into the original Unreal Engine 5 game from this text,
never from Dark Cloud code or data. Rules marked DRAFT are not approved yet.
"Proven" names the port build where the rule was seen working.

Keep this file in step with the port: when a port build changes a rule, update
the rule here in the same change.

## 1. Death and escape

- **Bail-Out Flare** (DRAFT name). A fatal hit in a dungeon uses one flare
  instead of ending the game. The player returns to town and loses half of the
  loot gathered on this run. Without a flare, the normal game over applies.
  Proven: PL-0.0.0.3.

## 2. Dungeon floors

- **Undervaults** (DRAFT name for back floors). Hidden floors branch off the
  main floors and chain downward.
- **Fool's Coffer** (DRAFT name for the jester chest). Every second back floor
  holds one. Opening it offers a choice of permanent run upgrades; the chosen
  upgrade is applied at once. Proven: PL-0.0.0.5.
- **King Mimic.** Below the tenth back floor, chests can be mimics.
- **Floor layout.** Floors use the DC1 room-and-corridor generator: rooms,
  joining corridors, a heal spot, pillars and stairs, with a different layout
  variant on each visit unless a seed is set. Proven: PL-0.0.0.5.
- **Monsters.** Friendly fire between monsters stays on. The monster cap is
  never lowered (40 active per floor; the port places up to 104). Measure
  active against placed before tuning.

- **Storm Omens** (DRAFT names). Each Undervault dive rolls one omen that
  holds for the whole chain and is named on the status plate. The roll is
  repeatable: the same stage, entry floor and dive count give the same omen,
  so a reload cannot reroll it. Each omen trades risk for reward, so no two
  dives play alike and the player weighs whether to push deeper or bail out.

  | Omen | Monster stats (on top of depth) | Reward (times the Undervault bonus) | Stamina drain | Other |
  |---|---|---|---|---|
  | Fair Winds | normal | main-floor rate, no bonus | none | |
  | Squall | +30% | x1.35 | normal | |
  | Gold Fever | normal | x1.75 | x2 | |
  | Mimic Moon | normal | normal | normal | rare chests +15%, King Mimic from depth 5 |
  | Lightning Storm | +10% | normal | normal | stamina per kill x2, rare +10% |
  | Fool's Night | +15% | normal | normal | Fool's Coffer on every floor |
  | Dead Calm | -10% | x0.85 | x0.5 | |
  | Thunderhead | +50% | x2 | x1.5 | rare +25%, King Mimic from depth 7 |

  Rare-chest chance is 5% per depth plus the omen bonus, capped at 50% plus
  the bonus and never above 90%. Monster stats never drop below 50%. Without
  an omen (setting `game.rea_pl_omens` off) the old rules apply: King Mimic
  from depth 10, Fool's Coffer every second floor. Prototyped on branch
  `claude/project-thread-25omm5-pl`; not yet proven in a play build.

## 3. Weapons

- 40 DC1 weapons join the hero's weapon list with their DC1 stats, elements
  and build-up chain. Proven: PL-0.0.0.9 (equip), PL-0.0.0.14 (first build-up).
- **Weapon break** (DC1 rule): a weapon at zero durability breaks unless
  repaired. Off by default; test zero durability and repair in both modes.
- Open: verify synthesis, every build-up branch and save recovery.

## 4. Gear and armor (DRAFT)

- Start kit: Worn Tricorne, Worn Sea Boots, Worn Deckhand Clothes.
- 30 pieces in three slots (head, feet, clothes), ten tiers each. Each piece
  unlocks once at story chapter 2 to 10 and is granted only once, even if sold.
- Armor per tier: head and feet 2, 4 ... 20; clothes 3, 6 ... 30.
- Damage taken = damage x 100 / (100 + 2 x total armor), at least 1.
  Proven: PL-0.0.0.18.

## 5. Evade

- A dodge toward the movement stick gives 0.4 seconds of invulnerability from
  the start of the move. With no stick input, or while locked on, it is a
  backward flip with the same window. Proven: PL-0.0.0.19 (uses the backflip
  animation; a real roll needs new animation).

## 6. Lightning

- Lightning, Plunder's pet, follows beside and behind him in towns and
  dungeons, with five expressions (happy, hurt and others). There is always
  exactly one Lightning, including after crew swaps and reloads. Lightning
  never takes a crew slot. Proven: PL-0.0.0.11.

## 7. Crew (prototype in `pl/crew`)

- Three on the field: the player-controlled lead in slot 0 and two AI allies.
  Any recruited member can be swapped in at any time, including the lead.
- Orders per member: Focus (the marked target), Free (the nearest enemy),
  Defend (whatever threatens the lead), Hold (no action), plus permission to
  use supplies.
- An ally with supply permission asks for a supply when it is in critical
  condition and supplies exist; requests resolve in slot order against one
  shared inventory. Otherwise it follows its order. Focus waits when there is
  no mark.
- Orders and the line-up are saved per member and travel with the member.
- Each member has one field skill used in dungeons (DRAFT: grapple, read
  currents, leap gaps, clear rubble).

## 8. Town raising (DRAFT, not prototyped)

- Dungeon rewards grant town parts. Placing a part, assigning a resident and
  meeting a resident's request raise the town. Residents stand by their house
  door. Proven in part: PL-0.0.0.18 (residents appear at their house).

## 9. Not yet designed

Chart of the Seas skill nodes, the unified menu, co-op, job classes, voice
lines, and the hero's pirate-to-warrior growth across the story.
