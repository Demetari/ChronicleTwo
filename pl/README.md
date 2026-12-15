# Plunder & Lightning (P&L) on Chronicle Two

Plunder & Lightning is Self Actus's spiritual successor to Dark Cloud 1 and 2.
It starts as a mod of this DC2 port, merges in DC1 content, and replaces Dark
Cloud code and assets with original ones a piece at a time. This folder is
where that original code lands in this repository. Nothing here is wired into
the game build yet, so the retail-matching PS2 build and the port are unchanged.

## Where the work stood on 15 December 2026

Zebu's team built P&L as `rea-pl-merge`, a local branch on FrankenPuter
(`C:\REA\build\CT-plmerge`, off `rea-0035`). That branch was never pushed, so
its engine code (`rea_pl_*`, back floors, gear, dodge) is not in this
repository or on Xenomecca. Builds and notes are:

| Item | Where |
|---|---|
| Builds PL-0.0.0.7 to PL-0.0.0.19 (exe, `rea_packs`, changelogs, plans) | `K:\Interconnect\pl_stage\PL-0.0.0.*` |
| Lore bible, art references, UE5 plan | `K:\Self Actus Studios\GAME PROJECT RELATED\Plunder & Lightning` |
| Crew trial (Dec 14) | Drive `PL-Crew.zip`, now `pl/crew` here |

What the builds do, newest first:

- **0.0.0.19** (Nov 9, test): directional evade with 0.4 s of invulnerability, reusing the backflip.
- **0.0.0.18** (Nov 4, staged): house residents spawn by their Georama house, 30 gear pieces with an armor formula, a voice-bank hook, and all script-generated character art excluded under the art rule.
- **0.0.0.17**: rejected as a partial build. Use it only for regression leads.
- **0.0.0.16** (Nov 4, test reference): 40 DC1 weapons (item 429-468) with DC1 build-up, Lightning following Plunder, F5 quick save, renamed monsters and items.
- **0.0.0.1-0.0.0.15**: overlay packs, the Bail-Out Flare death escape, jester boost chests, DC1 floor layouts on DC2 collision, and the pirate re-theme of names.

## How the work runs (Rick, 15 December 2026)

P&L has to match or beat the Level-5 originals, so every idea is prototyped
in the Dark Cloud port mods first and then carried into the original Unreal
Engine 5 game. Both run in tandem: as a rule settles in the mod, it is written
into [MECHANICS.md](MECHANICS.md), and the UE5 design is updated from that
file. No Dark Cloud code, data or art goes into the UE5 game.

The UE5 plan (approved Nov 18) is in
`K:\Self Actus Studios\GAME PROJECT RELATED\Plunder & Lightning\UE5`. No UE5
project for P&L exists on the drives yet.

## Crew module (`pl/crew`)

Original C++17 code for the three-on-field crew: recruitment, swaps, per-member
orders (Focus, Free, Defend, Hold, item use), the intent each ally returns, and
the `PLC1` save string. It holds no engine or Dark Cloud code.

```sh
cmake -S pl/crew -B build-pl && cmake --build build-pl && ctest --test-dir build-pl
node pl/crew/menu_test.js | build-pl/pl_crew_test --stdin
```

`Crew.html` is the offline menu trial. The member names Wren, Bramble and
Oddny are drafts.

## Next steps

Order from the Dec 14 crew roadmap:

1. Weapon regression: equip, synthesis, build-up branches, save recovery, breakage off by default.
2. Crew integration behind an off-by-default option, one crew per save, exactly one Lightning.
3. Two AI allies resolving supply requests in slot order, with friendly fire kept on.
4. Chart of the Seas unlock nodes.
5. Raising (DC1 Atla parts into Georama).
6. One menu for Items, Weapons, Party, Chart, Raising and Map.

Hard rules from the merge plan stay in force: friendly fire on, the monster cap
never lowered, no script-generated character art, and every new name is a
draft until Rick approves it.
