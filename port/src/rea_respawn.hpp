#pragma once

// REA mod (PC port) PORT_PLAN #13/#14: dungeon respawn waves with PS2 ISO mod 0.0.0.20 tuning, and no
// 25-kill floor-clear stop (PS2 0.0.0.15). Gated by game.rea_respawns and game.rea_no_kill_cap under
// game.rea_mod. ps2/src stays untouched.

class CActiveMonster;

// Tuning from the PS2 ISO mod 0.0.0.20: one wave every 30 s, at most 80 respawns a floor, 40 live slots,
// 3 s grace after a floor loads, spawn points at least 800 units from the player.
constexpr int   kReaRespawnIntervalTicks = 30 * 60;
constexpr int   kReaRespawnFloorTotal = 80;
constexpr int   kReaRespawnSlotCap = 40;
constexpr int   kReaRespawnGraceTicks = 3 * 60;
constexpr float kReaRespawnMinDistance = 800.0f;
// PS2 respawn_v2 CFG+0x28 goal; with game.rea_no_kill_cap off, waves stop once floor kills reach this.
constexpr int kReaRespawnKillCap = 25;

// Called at the end of the floor monster load (LoadMonsterFile): resets the floor state.
void ReaRespawnFloorLoaded();
// Once a frame from the main loop while a dungeon floor is in control.
void ReaRespawnTick();

// Pure helpers (unit tested).
// Number of monsters a wave adds: 0 when the wave is not due, a cap is reached, or (with no_kill_cap false)
// floor_kills has hit kReaRespawnKillCap; else up to want.
int ReaRespawnWaveSize(int ticks_since_load, int ticks_since_wave, int alive, int slot_cap, int floor_total, int want,
                       int floor_kills, bool no_kill_cap);
