#pragma once

// REA mod (PC port 0.0.0.37, from rea-mods 7950a027; PORT_PLAN #15): teleport OOB/fallen live monsters back onto the floor.
// Gated by game.rea_lost_rescue under game.rea_mod. Called from ReaRespawnTick.

constexpr int kReaLostRescueInterval = 60;
constexpr int kReaLostRescueStrikes = 2;
constexpr float kReaLostRescueBelow = 300.0f;
constexpr float kReaLostRescueMinPlayerDist = 300.0f;

void ReaLostRescueFloorReset();
void ReaLostRescueTick();
