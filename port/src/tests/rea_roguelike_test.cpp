#include <gtest/gtest.h>

#include <string>

#include "platform/config.hpp"
#include "rea_mod.hpp"
#include "rea_roguelike.hpp"

TEST(ReaRoguelike, ThrowSpeedStacksFivePercentToEightyFiveCap) {
    ReaModTestScope rea;
    ReaRoguelikeResetForTest();
    EXPECT_EQ(std::string(ReaRoguelikePick(ReaChoice::ThrowSpeed)), "Throw Speed Lv 1: -5% throw delay");
    EXPECT_EQ(std::string(ReaRoguelikePick(ReaChoice::ThrowSpeed)), "Throw Speed Lv 2: -10% throw delay");
    EXPECT_EQ(std::string(ReaRoguelikePick(ReaChoice::ThrowSpeed)), "Throw Speed Lv 3: -15% throw delay");
    for (int i = 3; i < 16; i++) {
        ReaRoguelikePick(ReaChoice::ThrowSpeed);
    }
    EXPECT_EQ(std::string(ReaRoguelikePick(ReaChoice::ThrowSpeed)), "Throw Speed Lv 17: -85% throw delay (MAX)");
    EXPECT_EQ(std::string(ReaRoguelikePick(ReaChoice::ThrowSpeed)), "");
    EXPECT_EQ(ReaRoguelikeLevel(ReaChoice::ThrowSpeed), 17);
    EXPECT_NEAR(ReaRoguelikeThrowDelayScale(), 0.15f, 1e-5f);
}

TEST(ReaRoguelike, AttackRangeStacksToDoubleAtTwenty) {
    ReaModTestScope rea;
    ReaRoguelikeResetForTest();
    EXPECT_NEAR(ReaRoguelikeFalloffScale(), 1.0f, 1e-5f);
    EXPECT_EQ(std::string(ReaRoguelikePick(ReaChoice::AttackRange)),
              "Attack Range Lv 1: +5% projectile range, falloff 10% further");
    EXPECT_NEAR(ReaRoguelikeFalloffScale(), 1.1f, 1e-5f);
    for (int i = 1; i < 19; i++) {
        ReaRoguelikePick(ReaChoice::AttackRange);
    }
    EXPECT_NEAR(ReaRoguelikeFalloffScale(), 2.9f, 1e-5f);
    EXPECT_EQ(std::string(ReaRoguelikePick(ReaChoice::AttackRange)),
              "Attack Range Lv 20: +100% projectile range, no distance falloff (MAX)");
    EXPECT_GE(ReaRoguelikeFalloffScale(), kReaNoFalloffScale);
    EXPECT_EQ(std::string(ReaRoguelikePick(ReaChoice::AttackRange)), "");
    EXPECT_NEAR(ReaRoguelikeRangeScale(), 2.0f, 1e-5f);
    ReaRoguelikeResetForTest();
}

TEST(ReaRoguelike, ThirdChoiceAttackPowerStacksToDoubleAtTwenty) {
    ReaModTestScope rea;
    ReaRoguelikeResetForTest();
    EXPECT_EQ(static_cast<int>(ReaChoice::Count), 15); // 0.0.0.34: + Stack Size; 0.0.0.35a: + Limit Break, Engineering;
    // 0.0.0.37: + the six blessings
    EXPECT_EQ(std::string(ReaRoguelikePick(ReaChoice::AttackPower)), "Attack Power Lv 1: +5% damage");
    for (int i = 1; i < 20; i++) {
        ReaRoguelikePick(ReaChoice::AttackPower);
    }
    EXPECT_EQ(std::string(ReaRoguelikePick(ReaChoice::AttackPower)), "");
    EXPECT_NEAR(ReaRoguelikeDamageScale(), 2.0f, 1e-5f);
    ReaRoguelikeResetForTest();
    EXPECT_NEAR(ReaRoguelikeDamageScale(), 1.0f, 1e-5f);
}

TEST(ReaRoguelike, DecideLaterBanksThePointAndSpendingUsesIt) {
    ReaModTestScope rea;
    ReaRoguelikeResetForTest();
    EXPECT_FALSE(ReaRoguelikeSpendBankedForTest(ReaChoice::ThrowSpeed));
    ReaRoguelikeDecideLaterForTest();
    ReaRoguelikeDecideLaterForTest();
    EXPECT_EQ(ReaRoguelikeBanked(), 2);
    EXPECT_EQ(ReaRoguelikeLevel(ReaChoice::AttackPower), 0);
    EXPECT_TRUE(ReaRoguelikeSpendBankedForTest(ReaChoice::AttackPower));
    EXPECT_EQ(ReaRoguelikeBanked(), 1);
    EXPECT_EQ(ReaRoguelikeLevel(ReaChoice::AttackPower), 1);
    ReaRoguelikeResetForTest();
    EXPECT_EQ(ReaRoguelikeBanked(), 0);
}

TEST(ReaRoguelike, StealthCutsAggroFivePercentToHalf) {
    ReaModTestScope rea;
    ReaRoguelikeResetForTest();
    EXPECT_EQ(std::string(ReaRoguelikePick(ReaChoice::Stealth)), "Stealth Lv 1: -5% monster aggro range");
    for (int i = 1; i < 9; i++) {
        ReaRoguelikePick(ReaChoice::Stealth);
    }
    EXPECT_EQ(std::string(ReaRoguelikePick(ReaChoice::Stealth)), "Stealth Lv 10: -50% monster aggro range (MAX)");
    EXPECT_EQ(std::string(ReaRoguelikePick(ReaChoice::Stealth)), "");
    EXPECT_NEAR(ReaRoguelikeStealthScale(), 0.5f, 1e-5f);
    ReaRoguelikeResetForTest();
}

TEST(ReaRoguelike, SwitchOffMakesEveryPickNeutral) {
    ReaModTestScope rea;
    ReaRoguelikeResetForTest();
    ReaRoguelikePick(ReaChoice::AttackPower);
    ReaRoguelikePick(ReaChoice::Stealth);
    ReaRoguelikePick(ReaChoice::AttackRange);
    ReaRoguelikePick(ReaChoice::ThrowSpeed);
    const Config saved = ConfigGet();
    Config off = saved;
    off.rea_roguelike = false;
    ASSERT_TRUE(ConfigChange(off));
    EXPECT_NEAR(ReaRoguelikeDamageScale(), 1.0f, 1e-5f);
    EXPECT_NEAR(ReaRoguelikeStealthScale(), 1.0f, 1e-5f);
    EXPECT_NEAR(ReaRoguelikeRangeScale(), 1.0f, 1e-5f);
    EXPECT_NEAR(ReaRoguelikeFalloffScale(), 1.0f, 1e-5f);
    EXPECT_NEAR(ReaRoguelikeThrowDelayScale(), 1.0f, 1e-5f);
    ConfigChange(saved);
    ReaRoguelikeResetForTest();
}

TEST(ReaRoguelike, AggroRemapKeepsCloseRangeAndStretchesFar) {
    EXPECT_NEAR(ReaAggroRemap(50.0f, 2.5f), 50.0f, 1e-4f);
    EXPECT_NEAR(ReaAggroRemap(100.0f, 2.5f), 100.0f, 1e-4f);
    EXPECT_NEAR(ReaAggroRemap(600.0f, 2.5f), 300.0f, 1e-4f); // a 300 script radius now fires at 600
    EXPECT_NEAR(ReaAggroRemap(600.0f, 1.0f), 600.0f, 1e-4f);
    EXPECT_NEAR(ReaAggroRemap(350.0f, 1.25f), 300.0f, 1e-4f); // 250% x Stealth Lv 10
}

TEST(ReaRoguelike, LimitBreakAndEngineering) {
    ReaModTestScope rea;
    ReaRoguelikeResetForTest();
    EXPECT_EQ(ReaLimitBreakDamageFor(200, 0), 1);
    EXPECT_EQ(ReaLimitBreakDamageFor(200, 1), 2);
    EXPECT_EQ(ReaLimitBreakDamageFor(200, 50), 100);
    EXPECT_EQ(ReaLimitBreakDamageFor(200, 80), 100);
    EXPECT_EQ(ReaLimitBreakDamageFor(30, 2), 1);
    EXPECT_EQ(std::string(ReaRoguelikePick(ReaChoice::LimitBreak)), "Limit Break Lv 1: +1% damage while broken");
    EXPECT_EQ(ReaLimitBreakDamage(500), 5);
    EXPECT_EQ(std::string(ReaRoguelikePick(ReaChoice::Engineering)), "Engineering Lv 1: +1% auto-repair chance");
    EXPECT_EQ(ReaRoguelikeMaxLevel(ReaChoice::LimitBreak), 50);
    EXPECT_EQ(ReaRoguelikeMaxLevel(ReaChoice::Engineering), 50);
    EXPECT_TRUE(ReaEngineeringRollFor(1, 0));
    EXPECT_FALSE(ReaEngineeringRollFor(1, 1));
    EXPECT_FALSE(ReaEngineeringRollFor(0, 0));
    EXPECT_FALSE(ReaEngineeringRollFor(99, 50));
    const ReaRoguelikeState saved = ReaRoguelikeExport();
    ReaRoguelikeResetForTest();
    ReaRoguelikeImport(saved);
    EXPECT_EQ(ReaRoguelikeLevel(ReaChoice::LimitBreak), 1);
    EXPECT_EQ(ReaRoguelikeLevel(ReaChoice::Engineering), 1);
    ReaRoguelikeResetForTest();
}
// 0.0.0.37: the rea-mods blessings are picks now (Rick chose "Fold into roguelike picks").
TEST(ReaRoguelike, BlessingPicksScaleAndCap) {
    ReaModTestScope rea;
    ReaRoguelikeResetForTest();
    EXPECT_NEAR(ReaRoguelikeLockOnScale(), 1.0f, 1e-5f);
    EXPECT_NEAR(ReaRoguelikePickupScale(), 1.0f, 1e-5f);
    EXPECT_NEAR(ReaRoguelikeMoveSpeedScale(), 1.0f, 1e-5f);
    EXPECT_NEAR(ReaRoguelikeJumpScale(), 1.0f, 1e-5f);
    EXPECT_EQ(std::string(ReaRoguelikePick(ReaChoice::LockOn)), "Lock-On Lv 1: +2% damage to the locked-on target");
    EXPECT_EQ(std::string(ReaRoguelikePick(ReaChoice::Pickup)), "Pickup Lv 1: +10% pickup range");
    EXPECT_EQ(std::string(ReaRoguelikePick(ReaChoice::MoveSpeed)), "Move Speed Lv 1: +3% run speed");
    EXPECT_EQ(std::string(ReaRoguelikePick(ReaChoice::Jump)), "Jump Lv 1: +5% jump height");
    EXPECT_NEAR(ReaRoguelikeLockOnScale(), 1.02f, 1e-5f);
    EXPECT_NEAR(ReaRoguelikePickupScale(), 1.1f, 1e-5f);
    EXPECT_NEAR(ReaRoguelikeMoveSpeedScale(), 1.03f, 1e-5f);
    EXPECT_NEAR(ReaRoguelikeJumpScale(), 1.05f, 1e-5f);
    for (int i = 0; i < 60; i++) {
        ReaRoguelikePick(ReaChoice::LockOn);
        ReaRoguelikePick(ReaChoice::Pickup);
        ReaRoguelikePick(ReaChoice::MoveSpeed);
        ReaRoguelikePick(ReaChoice::Jump);
    }
    EXPECT_EQ(ReaRoguelikeLevel(ReaChoice::LockOn), 40);
    EXPECT_EQ(ReaRoguelikeLevel(ReaChoice::Pickup), 40);
    EXPECT_EQ(ReaRoguelikeLevel(ReaChoice::MoveSpeed), 20);
    EXPECT_EQ(ReaRoguelikeLevel(ReaChoice::Jump), 10);
    EXPECT_NEAR(ReaRoguelikeLockOnScale(), 1.8f, 1e-5f);
    EXPECT_NEAR(ReaRoguelikePickupScale(), 5.0f, 1e-5f);
    EXPECT_NEAR(ReaRoguelikeMoveSpeedScale(), 1.6f, 1e-5f);
    EXPECT_NEAR(ReaRoguelikeJumpScale(), 1.5f, 1e-5f);
    // Lock-On never touches monster-on-monster hits.
    EXPECT_NEAR(ReaLockOnDamage(10.0f, 5, 24), 10.0f, 1e-5f);
    {
        g_rea_force_retail = true;
        EXPECT_NEAR(ReaRoguelikeMoveSpeedScale(), 1.0f, 1e-5f);
        EXPECT_NEAR(ReaRoguelikePickupScale(), 1.0f, 1e-5f);
        g_rea_force_retail = false;
    }
    ReaRoguelikeResetForTest();
}

TEST(ReaRoguelike, BlessedChestQueuesOnePickOnOpen) {
    ReaModTestScope rea;
    ReaRoguelikeResetForTest();
    EXPECT_TRUE(ReaBlessChestRoll(0));
    EXPECT_FALSE(ReaBlessChestRoll(1));
    EXPECT_FALSE(ReaBlessChestRoll(3));
    // An unblessed box changes nothing.
    EXPECT_EQ(ReaBlessedChestStatus(2, 1, 2), 2);
    EXPECT_EQ(ReaRoguelikePendingForTest(), 0);
    ReaBlessedChestMarkForTest(2);
    // A write that leaves it unopened does not count; opening queues one pick, once.
    EXPECT_EQ(ReaBlessedChestStatus(2, 1, 1), 1);
    EXPECT_EQ(ReaRoguelikePendingForTest(), 0);
    EXPECT_EQ(ReaBlessedChestStatus(2, 1, 3), 3);
    EXPECT_EQ(ReaRoguelikePendingForTest(), 1);
    EXPECT_EQ(ReaBlessedChestStatus(2, 1, 3), 3);
    EXPECT_EQ(ReaRoguelikePendingForTest(), 1);
    ReaRoguelikeResetForTest();

    const Config saved = ConfigGet();
    Config off = saved;
    off.rea_blessed_chests = false;
    ASSERT_TRUE(ConfigChange(off));
    ReaBlessedChestMarkForTest(4);
    EXPECT_EQ(ReaBlessedChestStatus(4, 1, 3), 3);
    EXPECT_EQ(ReaRoguelikePendingForTest(), 0);
    ConfigChange(saved);
    ReaRoguelikeResetForTest();
}

namespace {
unsigned card_seed = 1;
int CardRoll(int limit) {
    card_seed = card_seed * 1103515245u + 12345u;
    return static_cast<int>((card_seed >> 16) % static_cast<unsigned>(limit));
}
} // namespace

TEST(ReaRoguelike, CardsAreDistinctAndNeverPassTheMax) {
    int have[kReaChoiceCount] = {};
    for (int i = 0; i < kReaChoiceCount; i++) {
        have[i] = ReaRoguelikeMaxLevel(static_cast<ReaChoice>(i)) - i % 3;
    }
    for (int n = 0; n < 2000; n++) {
        ReaCard cards[kReaCardCount];
        ASSERT_EQ(ReaDealCards(cards, have, n % 2 != 0, CardRoll), kReaCardCount);
        for (int i = 0; i < kReaCardCount; i++) {
            EXPECT_GE(cards[i].levels, 1);
            EXPECT_LE(have[cards[i].choice] + cards[i].levels, ReaRoguelikeMaxLevel(static_cast<ReaChoice>(cards[i].choice)));
            for (int j = 0; j < i; j++) {
                EXPECT_NE(cards[i].choice, cards[j].choice);
            }
        }
    }
    for (int i = 0; i < kReaChoiceCount; i++) {
        have[i] = ReaRoguelikeMaxLevel(static_cast<ReaChoice>(i));
    }
    ReaCard cards[kReaCardCount];
    EXPECT_EQ(ReaDealCards(cards, have, false, CardRoll), 0);
    have[4]--;
    EXPECT_EQ(ReaDealCards(cards, have, true, CardRoll), 1);
    EXPECT_EQ(cards[0].choice, 4);
    EXPECT_EQ(cards[0].levels, 1);
    EXPECT_EQ(ReaCardLevels(69, false), 1);
    EXPECT_EQ(ReaCardLevels(93, false), 2);
    EXPECT_EQ(ReaCardLevels(94, false), 3);
    EXPECT_EQ(ReaCardLevels(0, true), 2);
    EXPECT_EQ(ReaCardLevels(70, true), 3);
}

// 0.0.0.38 kill picks.
TEST(ReaRoguelike, BloodlustStreakBuildsAndExpires) {
    ReaModTestScope rea;
    ReaRoguelikeResetForTest();
    EXPECT_NEAR(ReaStreakScaleFor(10, 10), 2.0f, 1e-5f);
    EXPECT_NEAR(ReaStreakScaleFor(3, 4), 1.12f, 1e-5f);
    EXPECT_NEAR(ReaStreakScaleFor(10, 99), 2.0f, 1e-5f);
    ReaRoguelikePick(ReaChoice::Bloodlust);
    ReaRoguelikePick(ReaChoice::Bloodlust);
    EXPECT_EQ(ReaRoguelikeStreak(), 0);
    ReaOnMonsterKilled(5); // a monster's kill does not count
    EXPECT_EQ(ReaRoguelikeStreak(), 0);
    ReaOnMonsterKilled(0);
    ReaRoguelikeStreakTickForTest(60);
    ReaOnMonsterKilled(1);
    ReaRoguelikeStreakTickForTest(60);
    ReaOnMonsterKilled(0);
    EXPECT_EQ(ReaRoguelikeStreak(), 3);
    EXPECT_NEAR(ReaRoguelikeDamageScale(), 1.06f, 1e-5f);
    ReaRoguelikeStreakTickForTest(kReaStreakFrames + 1);
    EXPECT_EQ(ReaRoguelikeStreak(), 0);
    EXPECT_NEAR(ReaRoguelikeDamageScale(), 1.0f, 1e-5f);
    ReaOnMonsterKilled(0);
    EXPECT_EQ(ReaRoguelikeStreak(), 1);
    ReaRoguelikeResetForTest();
}
