#pragma once

// The monster slot limits of the current floor (port/src/monster.cpp).
int PortMonsterLatchLimits();
int PortMonsterActiveLimit();

// game.monster_clip_scale: multiplies every monster's draw distance.
float PortMonsterClipScale();

// game.rea_enemy_stats_25: +25% life/attack/defense at spawn (PS2 gen6 formula).
int PortReaEnemyStat25(int value);
