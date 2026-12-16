#include "rea_pl_omen.hpp"

#include "rea_backfloor.hpp"

#include <algorithm>

namespace {

// DRAFT table. Each omen pays for its upside with a matching risk, so the choice to keep diving stays interesting.
constexpr ReaPlOmen kNone{"", 0, 1.0f, 1.0f, 1.0f, 0, kReaMimicBossDepth, kReaBackFloorJesterEvery};
constexpr ReaPlOmen kOmens[kReaPlOmenCount] = {
    // Calm dive: no hunger clock, but the haul is the plain main-floor rate.
    {"Fair Winds", 0, 1.0f / kReaBackFloorRewardScale, 0.0f, 1.0f, 0, kReaMimicBossDepth, kReaBackFloorJesterEvery},
    // Tougher monsters, much bigger haul.
    {"Squall", 30, 1.35f, 1.0f, 1.0f, 0, kReaMimicBossDepth, kReaBackFloorJesterEvery},
    // Rich but hungry: the clock runs twice as fast.
    {"Gold Fever", 0, 1.75f, 2.0f, 1.0f, 0, kReaMimicBossDepth, kReaBackFloorJesterEvery},
    // The King Mimic surfaces at depth 5, and chests are far more likely to hold rare finds.
    {"Mimic Moon", 0, 1.0f, 1.0f, 1.0f, 15, 5, kReaBackFloorJesterEvery},
    // Every kill feeds you; rare finds are a little likelier.
    {"Lightning Storm", 10, 1.0f, 1.0f, 2.0f, 10, kReaMimicBossDepth, kReaBackFloorJesterEvery},
    // A jester chest on every back floor, against tougher monsters.
    {"Fool's Night", 15, 1.0f, 1.0f, 1.0f, 0, kReaMimicBossDepth, 1},
    // A gentle dive: weaker monsters, a slow clock, a smaller haul.
    {"Dead Calm", -10, 0.85f, 0.5f, 1.0f, 0, kReaMimicBossDepth, kReaBackFloorJesterEvery},
    // Everything at once: brutal monsters, a fast clock, the best rewards in the game.
    {"Thunderhead", 50, 2.0f, 1.5f, 1.0f, 25, 7, kReaBackFloorJesterEvery},
};

uint32_t Mix(uint32_t x) {
    x ^= x >> 16;
    x *= 0x7feb352dU;
    x ^= x >> 15;
    x *= 0x846ca68bU;
    x ^= x >> 16;
    return x;
}

} // namespace

const ReaPlOmen &ReaPlOmenNone() { return kNone; }

const ReaPlOmen &ReaPlOmenAt(int i) { return i >= 0 && i < kReaPlOmenCount ? kOmens[i] : kNone; }

int ReaPlOmenRoll(int stage, int origin_floor, int dive) {
    const uint32_t seed = Mix(static_cast<uint32_t>(stage) * 0x9E3779B1U ^ Mix(static_cast<uint32_t>(origin_floor) + 0x85EBCA77U) ^
                              Mix(static_cast<uint32_t>(dive) * 0xC2B2AE3DU + 1U));
    return static_cast<int>(seed % kReaPlOmenCount);
}

int ReaPlOmenStatPercent(const ReaPlOmen &omen, int depth) {
    const int base = ReaBackFloorStatPercent(depth);
    return depth > 0 ? std::max(50, base + omen.monster_pct) : base;
}

float ReaPlOmenReward(const ReaPlOmen &omen, float base) { return base * omen.reward; }

float ReaPlOmenDrainPerFrame(const ReaPlOmen &omen, float base) { return base * omen.drain; }

float ReaPlOmenPerKill(const ReaPlOmen &omen, float base) { return base * omen.kill; }

int ReaPlOmenRareChance(const ReaPlOmen &omen, int depth) {
    if (depth <= 0) {
        return 0;
    }
    const int cap = std::min(kReaPlOmenRareCap, kReaRareChanceMax + omen.rare_add);
    return std::clamp(kReaRareChancePerDepth * depth + omen.rare_add, 0, cap);
}

bool ReaPlOmenMimicDue(const ReaPlOmen &omen, int depth) { return depth > 0 && depth >= omen.mimic_depth; }

bool ReaPlOmenJesterFloor(const ReaPlOmen &omen, int depth) {
    return depth > 0 && omen.jester_every > 0 && depth % omen.jester_every == 0;
}
