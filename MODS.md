# Mods

Mod changes live in the decompiled source, guarded by `#ifdef CHRONICLETWO_MOD`,
so `./build.sh ps2-pal` still matches retail byte for byte.

    ./run.sh ps2-pal-mod        (run.bat ps2-pal-mod on Windows)

builds into `build/pal-mod`, masters `Dark Chronicle (PAL Build).iso` there with
the modded executable, and boots it in PCSX2. The same ISO runs on a real PS2
(burned, or through OPL).

The PC port already has the debug controls behind `game.debug_mode`
(docs/DEBUG.md). Its versions of the gameplay mods are options, listed at the end.

## Rules for a mod change

- Only edit functions that are exact C++ matches (no `#ifdef NONMATCHING` /
  `INCLUDE_ASM` pair). Drafts under `NONMATCHING` are not proven correct.
- Every unit sits at its retail address (the linker script in `ps2/config/pal/`), so a unit
  must not grow. Keep a change the same size or smaller.
- Put each change in an `#ifdef CHRONICLETWO_MOD` block with a one-line comment
  saying what it does, and list it below.

## Current mods

| Mod | Where | Effect |
| --- | --- | --- |
| Lucky chests | `AutoSetTreasureBox` (`ps2/src/dng_event.cpp`) | 10 dungeon chests in 100 hold two items, rather than 3. Same size: only two compare constants change. |
| Fair rolls | `GetRandI` (`ps2/src/menucommon.cpp`) | Small random picks use `rand()`'s high bits. Retail's `rand() % 4` just counts 2, 3, 0, 1, so a synth's +4 chance lands on exactly every fourth roll and two stats can never both hit. One more instruction, which fits in the padding before `GetRandF`. |
| Loot x3 | `_SET_DEAD_START` (`ps2/src/runscript_opcodes.cpp`) | The PS2 form of the PC port's `game.rea_loot_x3` (PR 3): monsters drop three times the money, their first item 1 in 2 (was 1 in 6) and their second item always (was 1 in 4). The changes only swap constants or drop a roll, so the unit does not grow. |
| Wider pickup | `CPullItem::IsGet` (`ps2/src/dng_object.cpp`) | Money, items and badges come to the player from twice as far (the 20-unit base becomes 40). One float constant changes. The PC port has this as the REA line's Pickup roguelike pick. |
| Debug controller unlocked | `CGamePad::DebugKeyLock` (`ps2/src/gamepad.cpp`) | Controller 2 is never locked. In retail its Circle button toggles `DebugFlag`, and L1 the performance meter. With `DebugFlag` on, pressing the right stick (R3) on controller 1 opens the dungeon debug menu (enemy loader, event runner, debug camera). |

## PC port

The PC port takes the same ideas as options on **PC SETTINGS** > **Game**, all
off by default, so they can be switched without a rebuild:

| Option | Key | Effect |
| --- | --- | --- |
| Lucky chests | `game.lucky_chests` | As the PS2 mod above. |
| Fair rolls | `game.fair_rolls` | As the PS2 mod above. |
| Deeper loot | `game.deeper_loot` | A floor's chests also draw from the next floor's treasure groups, so every floor can turn up something from further down. PC only, because on the PS2 it would grow `dng_event`. |
