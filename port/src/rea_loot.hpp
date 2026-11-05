#pragma once

// REA mod (PC port) PORT_PLAN sec4 step 19 / #1: x3 loot money + denser item drops.
// Gated by game.rea_loot_x3 under game.rea_mod. Injected into _SET_DEAD_START via header_fixups.

float PortReaLootMoneyRate();
// Retail: roll % 6 == 0 (~1/6). With x3: roll % 2 == 0 (~1/2) so roughly 3x drop chance.
bool PortReaLootItemRoll(int roll);
// Retail: roll % 4 == 0 (~1/4). With x3: always true (guaranteed second drop when table has one).
bool PortReaLootSecondRoll(int roll);
