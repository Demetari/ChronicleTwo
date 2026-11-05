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
// PORT_PLAN #43 / sec4.22: relocator_fix (PS2 0.0.0.20) - tighter when game.rea_relocator is on.
constexpr float kReaRelocatorMinDistance = 2608.0f;
constexpr float kReaRelocatorFallGap = 2000.0f;
// PS2 respawn_v2 CFG+0x28 goal; with game.rea_no_kill_cap off, waves stop once floor kills reach this.
constexpr int kReaRespawnKillCap = 25;

// Pure helper (unit tested): distance + optional fall-gap gate. Never accepts player-pos fallback.
bool ReaRespawnPointOk(float dist, float dy, bool relocator);

// PORT_PLAN #17 spawn grace (PS2 0.0.0.20 / PC 0.0.0.23b Rick tune): per-spawn daze / short idle.
constexpr int kReaSpawnDazeFrames = 60;  // 1 s piyori (1/3 of PS2 180)
constexpr int kReaSpawnIdleFrames = 30;  // 0.5 s pin for script/mimic/chest mid-floor spawns
bool ReaSpawnDaze();

// 0.0.0.23b crash fix / back-floor SpawnAt: drop stale level-3 effect bases left by a rebuilt monster stack.
bool ReaEffectBaseValid(const void *base, int base_no, const unsigned char *stack, int stack_used_qw, int def_count);
int ReaPurgeStaleEffectBases();

// Called at the end of the floor monster load (LoadMonsterFile): resets the floor state.
void ReaRespawnFloorLoaded();
// Once a frame from the main loop while a dungeon floor is in control.
void ReaRespawnTick();

// PORT_PLAN drop-landing / 0.0.0.25a: once a frame, rescue falling/landed pickups that dropped
// through sewer water (no bed under the lid). Defined in dng_pickup.cpp; gated by game.rea_drop_landing.
void ReaPickupRescueTick();

// Pure helpers (unit tested).
// Fallback ground height for a drop: enemy height, unless it lies far below the player's feet.
float ReaDropGroundY(float enemy_y, float player_y);
// True when a falling pickup needs rescuing: >40 under fallback ground, or about to time out.
bool  ReaDropNeedsRescue(float y, float ground_y, int fall_time);
// Number of monsters a wave adds: 0 when the wave is not due, a cap is reached, or (with no_kill_cap false)
// floor_kills has hit kReaRespawnKillCap; else up to want.
int ReaRespawnWaveSize(int ticks_since_load, int ticks_since_wave, int alive, int slot_cap, int floor_total, int want,
                       int floor_kills, bool no_kill_cap);
