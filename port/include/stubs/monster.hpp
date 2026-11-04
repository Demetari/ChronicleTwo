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
