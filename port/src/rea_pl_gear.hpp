#pragma once
// PL-0.0.0.18 gear tiers (rea_pl_gear.cpp, DRAFT). Table: rea_pl_gear_table.inc (tools18/gen_pl_gear.py).
class CBattleCharaInfo;
int   ReaPlGearArmorOf(int item_no);            // armor of one hat/boots/coat, 0 if not gear
int   ReaPlGearUnlockOf(int item_no);           // unlock progress, 0 = starting/stock, -1 = not gear
int   ReaPlGearCount();
float ReaPlGearReduce(float damage, int armor); // damage * 100 / (100 + 2 * armor), at least 1
int   ReaPlGearArmor(const CBattleCharaInfo *battle); // summed head/feet/clothes armor; 0 when PL_GEAR=0
bool  ReaPlGearUnlocked(int unlock, int progress);
bool  ReaPlGearFlag(unsigned char *blk12, int item_no, int set); // granted-once bit; set>0 sets
void  ReaPlGearTick();                          // on town entry: grants every unlocked piece not owned
