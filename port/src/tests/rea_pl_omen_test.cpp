#include <gtest/gtest.h>
#include "rea_backfloor.hpp"
#include "rea_pl_omen.hpp"
#include <set>
#include <string>

TEST(ReaPlOmen, NeutralOmenKeepsTheOldRules) {
    const ReaPlOmen &none = ReaPlOmenNone();
    for (int depth : {0, 1, 3, 9, 10, 40}) {
        EXPECT_EQ(ReaPlOmenStatPercent(none, depth), ReaBackFloorStatPercent(depth)) << depth;
        EXPECT_EQ(ReaPlOmenRareChance(none, depth), ReaBackFloorRareChance(depth)) << depth;
        EXPECT_EQ(ReaPlOmenMimicDue(none, depth), ReaBackFloorMimicBossDue(depth)) << depth;
        EXPECT_EQ(ReaPlOmenJesterFloor(none, depth), depth > 0 && depth % kReaBackFloorJesterEvery == 0) << depth;
    }
    EXPECT_FLOAT_EQ(ReaPlOmenReward(none, kReaBackFloorRewardScale), kReaBackFloorRewardScale);
    EXPECT_FLOAT_EQ(ReaPlOmenDrainPerFrame(none, 2.0f), 2.0f);
    EXPECT_FLOAT_EQ(ReaPlOmenPerKill(none, kReaStaminaPerKill), kReaStaminaPerKill);
    EXPECT_EQ(&ReaPlOmenAt(-1), &none);
    EXPECT_EQ(&ReaPlOmenAt(kReaPlOmenCount), &none);
}

TEST(ReaPlOmen, EveryOmenIsNamedAndTradesRiskForReward) {
    std::set<std::string> names;
    for (int i = 0; i < kReaPlOmenCount; ++i) {
        const ReaPlOmen &o = ReaPlOmenAt(i);
        ASSERT_NE(o.name, nullptr);
        EXPECT_FALSE(std::string(o.name).empty()) << i;
        names.insert(o.name);
        // An omen that pays more than the plain back-floor rate must cost something.
        const bool upside = o.reward > 1.0f || o.rare_add > 0 || o.kill > 1.0f || o.jester_every < kReaBackFloorJesterEvery;
        const bool risk = o.monster_pct > 0 || o.drain > 1.0f || o.mimic_depth < kReaMimicBossDepth;
        if (upside) {
            EXPECT_TRUE(risk) << o.name;
        }
        EXPECT_GT(o.jester_every, 0) << o.name;
        EXPECT_GE(o.drain, 0.0f) << o.name;
    }
    EXPECT_EQ(names.size(), static_cast<size_t>(kReaPlOmenCount));
}

TEST(ReaPlOmen, RollIsRepeatableAndCoversTheTable) {
    std::set<int> seen;
    for (int stage = 0; stage < kReaBackFloorDungeons; ++stage) {
        for (int floor = 0; floor < 12; ++floor) {
            for (int dive = 0; dive < 6; ++dive) {
                const int a = ReaPlOmenRoll(stage, floor, dive);
                EXPECT_EQ(a, ReaPlOmenRoll(stage, floor, dive));
                ASSERT_GE(a, 0);
                ASSERT_LT(a, kReaPlOmenCount);
                seen.insert(a);
            }
        }
    }
    EXPECT_EQ(seen.size(), static_cast<size_t>(kReaPlOmenCount));
    // Diving again from the same floor can change the omen.
    std::set<int> same_floor;
    for (int dive = 0; dive < 20; ++dive) {
        same_floor.insert(ReaPlOmenRoll(0, 3, dive));
    }
    EXPECT_GT(same_floor.size(), 3u);
}

TEST(ReaPlOmen, RareChanceAndMimicFollowTheOmen) {
    ReaPlOmen o = ReaPlOmenNone();
    o.rare_add = 25;
    EXPECT_EQ(ReaPlOmenRareChance(o, 0), 0);
    EXPECT_EQ(ReaPlOmenRareChance(o, 1), 30);
    EXPECT_EQ(ReaPlOmenRareChance(o, 40), kReaRareChanceMax + 25);
    o.rare_add = 80;
    EXPECT_EQ(ReaPlOmenRareChance(o, 40), kReaPlOmenRareCap);
    o.mimic_depth = 5;
    EXPECT_FALSE(ReaPlOmenMimicDue(o, 4));
    EXPECT_TRUE(ReaPlOmenMimicDue(o, 5));
    EXPECT_FALSE(ReaPlOmenMimicDue(o, 0));
    o.jester_every = 1;
    EXPECT_TRUE(ReaPlOmenJesterFloor(o, 1));
    EXPECT_FALSE(ReaPlOmenJesterFloor(o, 0));
    o.monster_pct = -80;
    EXPECT_EQ(ReaPlOmenStatPercent(o, 1), 50); // never below half strength
    EXPECT_EQ(ReaPlOmenStatPercent(o, 0), 100); // main floors untouched
}

TEST(ReaPlOmen, JesterEveryParameterKeepsTheDefault) {
    EXPECT_TRUE(ReaBackFloorWantsJester(3, false, 0x40, 10, 1));
    EXPECT_FALSE(ReaBackFloorWantsJester(3, false, 0x40, 10));
    EXPECT_FALSE(ReaBackFloorWantsJester(3, false, 0x40, 10, 0));
}

TEST(ReaPlOmen, StatusPlateNamesTheOmen) {
    EXPECT_EQ(ReaBackFloorStatusText(2, 80.0f, false, "Squall"), "Back Floor 2   Stamina 80   Squall");
    EXPECT_EQ(ReaBackFloorStatusText(2, 80.0f, false), "Back Floor 2   Stamina 80");
    EXPECT_EQ(ReaBackFloorStatusText(0, 80.0f, false, "Squall"), "");
}
