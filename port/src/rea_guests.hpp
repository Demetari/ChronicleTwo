#pragma once

// REA mod (PC port) PORT_PLAN sec4 step 19 / #16+#11: guest foreign spawn (~2%) + full-start locate padding.
// Gated by game.rea_guests / game.rea_full_start under game.rea_mod. ps2/src stays untouched.

class CActiveMonster;

// PS2 foreign_spawn RATE: rand()%10000 < 200 (~2%).
constexpr int kReaGuestRate = 200;
constexpr int kReaGuestRateDenom = 10000;
// full_start TARGET leaves 2 slots for mimics/summons/respawn under MONSTER_ACTIVE_MAX 24.
constexpr int kReaFullStartTarget = 22;
// Floor needs at least this many locate entries before guest preload tries.
constexpr int kReaGuestMinLocate = 4;

// After CreatMonsterFloorInfo + EntryRefer loop: pad locate list, then try one guest preload.
void ReaGuestsAfterLoad();
// Override path for AutoSetMonster: place with optional guest swap; gate key never on a guest.
void ReaGuestsAutoSetMonster();

// Pure helpers (unit tested).
bool ReaGuestsShouldSwap(int roll, int rate = kReaGuestRate);
int  ReaGuestsPadCount(int locate_num, int target = kReaFullStartTarget, int locate_max = 32);
