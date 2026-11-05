#pragma once

// The monster slot limits of the current floor (port/src/monster.cpp).
int PortMonsterLatchLimits();
int PortMonsterActiveLimit();

// game.monster_clip_scale (+ game.rea_clip_range 3x): multiplies every monster's draw distance.
float PortMonsterClipScale();
// CheckView fade-out margin; retail 30, PS2 0.0.0.20 / game.rea_clip_range uses 400.
float PortMonsterClipHysteresis();

// game.rea_enemy_stats_25: +25% life/attack/defense at spawn (PS2 gen6 formula).
int PortReaEnemyStat25(int value);

// PORT_PLAN sec4 step 13 / #20 #21 #31: CMonsterMan::CheckDamage helpers.
// Injected ahead of the fixed-up ps2 monster.cpp unit.
float PortReaRescaleDamage(float atk, float defense, int skip_min1);
float PortReaLockOnBlessDamage(float damage, int player_lock_on, int player_target_no, int monster_scene_no);
float PortReaBackstabDamage(float damage, float monster_x, float monster_z, float monster_ry,
                            float player_x, float player_z, int attacker);
