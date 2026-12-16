#pragma once

// REA mod (PC port 0.0.0.37, from rea-mods 7950a027; PORT_PLAN #15): teleport OOB/fallen live monsters back onto the floor.
// Gated by game.rea_lost_rescue under game.rea_mod. Called from ReaRespawnTick.

constexpr int kReaLostRescueInterval = 60;
constexpr int kReaLostRescueStrikes = 2;
constexpr float kReaLostRescueBelow = 300.0f;
constexpr float kReaLostRescueMinPlayerDist = 300.0f;

// The grid cell under a world x/z, as retail maps it (CAutoMapGen::MinimapDoorOpen): cell n is centred on n * size,
// cell 0 at the world origin. 0.0.0.37 TEST fix: the first port assumed a grid centred on the origin, so most live
// monsters looked "outside the floor" and were moved again and again (130 rescues in one short run on Xenomecca).
// False when the point is off the grid.
bool ReaLostRescueCell(float x, float z, float cell_w, float cell_d, int grid_w, int grid_h, int *cx, int *cz);

void ReaLostRescueFloorReset();
void ReaLostRescueTick();
