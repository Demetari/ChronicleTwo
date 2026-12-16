#pragma once

#include <cstdint>
#include <string>

// Plunder & Lightning Storm Omens (game.rea_pl_omens). Every back-floor dive (a chain that starts from a main floor)
// rolls one omen: a named twist that trades risk for reward for the whole dive, so no two dives play the same.
// Names and numbers are DRAFT (pending Rick). Applied by rea_backfloor.cpp; rea_respawn.cpp and dng_event.cpp read
// the scaled values through the ReaBackFloor* accessors.
struct ReaPlOmen {
    const char *name;        // shown on the back-floor plate
    int         monster_pct; // added to the monster life/attack percent (100 + 10 x depth)
    float       reward;      // multiplies the back-floor ABS and Gilda reward
    float       drain;       // multiplies the stamina drain rate (0 = no drain)
    float       kill;        // multiplies the stamina regained per kill
    int         rare_add;    // added to the rare-item chance (percent points), also lifts its cap
    int         mimic_depth; // back-floor depth where the King Mimic appears
    int         jester_every;// a jester chest every N back floors
};

inline constexpr int kReaPlOmenCount = 8;
inline constexpr int kReaPlOmenRareCap = 90;

// The neutral omen: every rule as it was before omens (REA 0.0.0.33 numbers).
const ReaPlOmen &ReaPlOmenNone();
// Omen i of the table (0..kReaPlOmenCount-1); out of range gives the neutral omen.
const ReaPlOmen &ReaPlOmenAt(int i);
// The omen index a dive rolls. Deterministic in its inputs so a reloaded dive gets the same omen back.
// dive = how many back floors this dungeon had reached before the dive started.
int ReaPlOmenRoll(int stage, int origin_floor, int dive);

// Pure rules with an omen applied (tests and rea_backfloor.cpp).
int   ReaPlOmenStatPercent(const ReaPlOmen &omen, int depth);
float ReaPlOmenReward(const ReaPlOmen &omen, float base);
float ReaPlOmenDrainPerFrame(const ReaPlOmen &omen, float base);
float ReaPlOmenPerKill(const ReaPlOmen &omen, float base);
int   ReaPlOmenRareChance(const ReaPlOmen &omen, int depth);
bool  ReaPlOmenMimicDue(const ReaPlOmen &omen, int depth);
bool  ReaPlOmenJesterFloor(const ReaPlOmen &omen, int depth);
