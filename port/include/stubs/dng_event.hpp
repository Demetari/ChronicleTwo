#pragma once

// The monster slot limits of the current floor (port/src/monster.cpp).
int PortMonsterLatchLimits();
int PortMonsterActiveLimit();

// Logs the monsters a floor placed against its slot limit.
void PortMonsterLogPlaced(int requested);

// PORT_PLAN sec4 step 18 / #30: after AutoSetTreasureBox, convert ~1/3 loot chests.
void ReaBlessingMaybeFloorChest();

void ReaGuestsAfterLoad();
void ReaGuestsAutoSetMonster();
