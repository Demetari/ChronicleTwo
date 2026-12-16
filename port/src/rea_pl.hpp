#pragma once

// Plunder & Lightning (PL-0.0.0.2) data-layer mechanics on top of the REA systems (rea_pl.cpp).
// Escape Powder on death (game.rea_pl_death_escape) and the jester chest boost (game.rea_pl_jester_boost).
// King Mimic (depth 10+, 50% every 5 s, live cap) and the every-2nd-back-floor jester chest live in rea_backfloor.cpp.

class CBattleCharaInfo;
class CTreasureBoxManager;

// actionchara.cpp seam (unit_copy.py): fatal damage without Resurrection Powder. True = an Escape Powder was used:
// the retail revive branch runs (50% HP), then the next field frame leaves the dungeon for town.
bool ReaPlDeathEscape(CBattleCharaInfo *battle);
void ReaPlTick();
void ReaPlBeforeLoopInit(int loop_no);
void ReaPlChestPlaced(CTreasureBoxManager *manager, int index, int flags);
// Pure helpers (tests).
bool ReaPlEscapeAllowed(bool gate_on, bool in_run, bool on_field, int escape_powders);
bool ReaPlIsJesterChest(int flags, int back_floor_depth);

// PL-0.0.0.19 directional evade (game.rea_pl_dodge), actionchara.cpp HumanMoveIF R1+Square branch (REA backflip).
// The stock backflip travels backward from the facing; with the stick pushed (not locked on) Plunder turns away from
// the stick direction so the same flip carries him toward it. i-frames via CActionChara::muteki_time.
inline constexpr int   kReaPlDodgeIframes = 24;   // steps without damage (about 0.4 s)
inline constexpr float kReaPlDodgeDeadzone = 0.3f;
bool  ReaPlDodge();
// Facing to use for the flip. Returns yaw unchanged when locked on or the stick is inside the deadzone.
float ReaPlDodgeFacing(float yaw, float stick_x, float stick_y, float camera_angle, bool locked_on);// villagermngr.cpp (PL-0.0.0.18): residents of the active town's placed houses and a standing spot by each
// (house position + PL_HOUSE_VILLAGER_DIST forward, w = facing). Gives the count, at most max. 0 when off.
int ReaPlHouseResidents(int *ids, float (*pos)[4], int max);
// Pure helper (tests): spot k of a house's residents, fanned in front of the door.
void ReaPlResidentSpot(const float house[4], float yaw, int k, float dist, float out[4]);
