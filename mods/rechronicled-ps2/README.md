# Dark Cloud 2 Rechronicled: PS2 ISO mod (Grokbot era, v0.0.0.1 to v0.0.0.35)

This folder holds the patch scripts, notes and QA tools that Grokbot Zebu wrote
between Oct 22 and Nov 4, 2026. Until now they existed only on Rick's machine.
They were recovered from:

- `D:\Master Media Archive\Games\Iso's\Console ISOs\PS2 ISOs\Dark Cloud 2 Mods\`
  (built ISOs, `v0022g`..`v0024`, `work25`..`work33`)
- `C:\Users\rickf\dcqa\` (QA harness, v34 and v35 patchers, crash notes)

No game data is committed here: no ISOs, no ELFs and no extracted assets.

## What it targets

**NTSC-U Dark Cloud 2, v2.00 (`SCUS-972.13`, PCSX2 CRC `1DF41F33`).** This is
not the PAL Dark Chronicle that the decompilation in `ps2/` and the PC port in
`port/` are built from. So the addresses here (ELF VA = file offset + `0xFFF80`)
do not carry over to the decomp source as they are. Each feature has to be
re-expressed as C++ or Luau against the decomp, which is the plan below.

## How the mod is built

The mod is a chain of binary patches. Each `patchers/mkNN_*.py` takes the
previous version's ISO, checks the source ELF's MD5, patches words in
`SCUS_972.13` and sometimes records in `DATA.DAT`/`DATA.HD2`/`DATA.HD3`, then
writes `DST.partial`, reads it back and renames it. New code goes into "caves",
which are dead function bodies such as `sceDevFont` and `sceDevConsMessage`.
Hooks are `j`/`jal` words placed over stock instructions.

```
python patchers/mk23_standalone.py DC2_mod_0.0.0.22i_droplanding_poolwading.iso out_23.iso
```

`source/v22h`, `source/v22i` and `source/v23` contain the generators (Keystone
MIPS assembly to JSON word deltas) for those versions. Later versions embed
their deltas in the patcher as compressed base64.

**Gap:** no script remains for stock to 0.0.0.22f. Versions 1 to 22f exist
only as built ISOs, plus `pnach/1DF41F33.pnach`, which holds the early cheat
forms of More Loot, Enemy Respawn x3 and Auto Escape. To rebuild from a
clean ISO, diff the 22f ISO against stock and save the result as `mk22f`.
That is the first task below.

## Feature history (from ISO names and patcher headers)

| Version | Adds |
|---|---|
| 0.0.0.1 to 0.0.0.4 | Enemy respawn x3; auto-escape (fatal hit + Escape Powder means survive at 1 HP, lose about half the run's loot, go back to town); respawn fix; full start |
| 0.0.0.5 to 0.0.0.10 | Jump, run-jump, Square jump; L-trigger items; L3 camera; stats and minimap; synth roll; lost monsters |
| 0.0.0.13r to 0.0.0.15 | Guest (foreign) monsters; 40-monster cap; bigger floors; backflip, squat, springs; rescale; backstab; monster variants; guests without key; cross items; trap fix |
| 0.0.0.16 to 0.0.0.20 | Title logo; costumes; chest fix; zoom; landing; clowns; Bomb Nut x3; jump air attack; sewer without walls; no-shot grace |
| 0.0.0.21 to 0.0.0.22f | Sewer water and map 25; loot stacks to 255; blessing; pickup 60; shop sort; load logo; chest loot; freeze fix; guard HP; foreign respawn; blue marker; L2 throw; L3 map zoom; butterfly restore |
| 0.0.0.22g | Jump fix, camera vs walls, spawn stun |
| 0.0.0.22h | Fair synth +4 roll (the LCG low-bit bug), up to 6 guest species per floor, guest stats from refer 0, RSF Joker renamed Jester Reaper (see `source/v22h/CHANGELOG_22h.md`) |
| 0.0.0.22i | Drops no longer fall through the map (poly cap 128 to 512, ground mask, rescue hook); sewer pool wading |
| 0.0.0.23 | Monster friendly fire ("PS2 edition" title) |
| 0.0.0.24 | "Rechronicled" title, Jester Reaper name, title nudge |
| 0.0.0.25, 26 | L3 minimap 7-step rotation and dimming; rainbow dot for variants |
| 0.0.0.27 to 29 | Per-monster variant byte, class hue pulse, lock-on Brute/Fury label and gaiji icons, Gilda pickup HUD with running total |
| 0.0.0.30 | Max's outfit recoloured; random hat and boots each run |
| 0.0.0.31, 32 | **Back floors**: falling off a floor re-enters it one level deeper, +10% monster HP/ATK per depth, deeper chest table, up to depth 99, all non-boss dungeons, "Back Floor N" plate, jester chest on even depths |
| 0.0.0.33 | Back-floor depth saved in spare `CSaveData` bytes |
| 0.0.0.34_ffguard | Friendly fire no longer reads a stale `$s1` (TLB miss on floor entry) |
| 0.0.0.34_floor3fix | Guest-species preload off (max guests 6 to 0) to stop a floor-3 NULL allocation |
| 0.0.0.35 (a to f) | Diagnostic builds: dungeon stage heap moved to EE `0x02000000` (needs PCSX2 `ExtraMemory = true`), FMV buffers given a private 16 MB pool, mod hooks reverted one at a time |

## Where it stopped (Nov 4)

The open bug is a **crash on floor 3**. A stage-memory `Alloc` returns NULL, and
the FMV or stage loader then writes to low RAM, giving a TLB miss at pc `0x14d498`.
`qa/progress_local.txt` notes that with every friendly-fire hook reverted, the
22i code still crashes. So the hooks are not the root cause. Memory pressure
from the guest monsters, the 40-monster cap and bigger floors is the likely
cause. v34_floor3fix avoids it by turning guests off. v35 tries to give the game
more room by using PCSX2's 128 MB extra-memory mode. That only works in an
emulator, not on real PS2 hardware.

## Plan: move features into the decomp and PC port

1. Recover a stock-to-22f patcher (diff the ISOs) so the whole chain can be rebuilt from a clean disc.
2. Port the gameplay features with the most value for replayability (back floors, guest monsters, variants, respawn, fair synth) into the PC port. Use C++ behind an option, or Luau/JSON in `port/gameplay/`, where memory limits don't apply.
3. Keep the PS2 ISO line alive by rebuilding it on NTSC-U once the decomp gains a US config, or by re-targeting these patches to PAL addresses using the decomp symbols.

## Layout

- `patchers/`: one script per version, applied in order 22g to 35.
- `source/`: generators and changelogs for 22h, 22i and 23.
- `pnach/`: the PCSX2 cheat file with the earliest features.
- `tools/`: `mkvar.py` (one-word ELF variant builder), `isodiff.py`, `isols.py`.
- `qa/`: the PowerShell harness that drove PCSX2 (key presses, screenshots, log scraping) and the last crash notes.
