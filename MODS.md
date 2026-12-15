# Mods

Mod changes live in the decompiled source, guarded by `#ifdef CHRONICLETWO_MOD`,
so the normal build still matches retail byte for byte.

    MOD=1 ./run.sh

builds into `build/pal-mod`, masters `Dark Chronicle (PAL Build).iso` there with
the modded executable, and boots it in PCSX2. The same ISO runs on a real PS2
(burned, or through OPL).

## Rules for a mod change

- Only edit functions that are exact C++ matches (no `#ifdef NONMATCHING` /
  `INCLUDE_ASM` pair). Drafts under `NONMATCHING` are not proven correct.
- Every unit sits at its retail address (see `scripts/build/lcf.py`), so a unit
  must not grow. Keep a change the same size or smaller.
- Put each change in an `#ifdef CHRONICLETWO_MOD` block with a one-line comment
  saying what it does, and list it below.

## Current mods

| Mod | Where | Effect |
| --- | --- | --- |
| Debug controller unlocked | `CGamePad::DebugKeyLock` (`ps2/src/gamepad.cpp`) | Controller 2 is never locked. In retail its Circle button toggles `DebugFlag`, and L1 the performance meter. With `DebugFlag` on, pressing the right stick (R3) on controller 1 opens the dungeon debug menu (enemy loader, event runner, debug camera). |
