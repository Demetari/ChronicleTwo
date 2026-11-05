#include "common.h"
#include <gtest/gtest.h>

#include "dng_object.hpp"
#include "camera_control_port.hpp"
#include "menu_mouse_shop.hpp"
#include "dng_pickup_port.hpp"
#include "platform/config.hpp"
#include "rea_mod.hpp"
#include "rea_bigfloors.hpp"
#include "rea_fog_view.hpp"
#include "rea_climb.hpp"
#include "rea_blessing.hpp"
#include "rea_guests.hpp"
#include "rea_loot.hpp"

int PortReaEnemyStat25(int value);

// REA mod features (C:/REA/build/PORT_PLAN_REA.md). Each test opts into the REA settings for its own scope.

TEST(ReaMod, DropsWaitSixtySecondsOnlyWhileEnabled) {
    ReaModTestScope rea;
    ASSERT_TRUE(ConfigGet().rea_mod);
    ASSERT_TRUE(ConfigGet().rea_drops_60s);
    float     position[4] = {0, 0, 0, 1};
    float     velocity[4] = {0, 0, 0, 0};
    CPullItem pickup{};
    for (int kind : {PULL_ITEM_MONEY, PULL_ITEM_MONEY_LARGE, PULL_ITEM_ITEM, PULL_ITEM_ITEM2, PULL_ITEM_BADGE}) {
        pickup.SetItem(position, velocity, kind);
        EXPECT_EQ(pickup.wait_time, 3600) << kind;
    }
    g_rea_force_retail = true;
    pickup.SetItem(position, velocity, PULL_ITEM_MONEY);
    EXPECT_EQ(pickup.wait_time, 180);
    pickup.SetItem(position, velocity, PULL_ITEM_ITEM);
    EXPECT_EQ(pickup.wait_time, 300);
}

TEST(ReaMod, PickupRangeMulFollowsBlessingFormula) {
    EXPECT_FLOAT_EQ(PortReaPickupRangeMul(0), 1.0f);
    EXPECT_FLOAT_EQ(PortReaPickupRangeMul(10), 2.0f);   // (20+20)/20
    EXPECT_FLOAT_EQ(PortReaPickupRangeMul(40), 5.0f);   // (20+80)/20
    EXPECT_FLOAT_EQ(PortReaPickupRangeMul(100), 5.0f);  // capped
    EXPECT_FLOAT_EQ(PortReaPickupRangeMul(-3), 1.0f);
}

TEST(ReaMod, PickupRangeGateFollowsMasterAndFeature) {
    ReaModTestScope rea;
    ASSERT_TRUE(ConfigGet().rea_mod);
    ASSERT_TRUE(ConfigGet().rea_pickup_range);
    EXPECT_TRUE(ReaMod(&Config::rea_pickup_range));
    g_rea_force_retail = true;
    EXPECT_FALSE(ReaMod(&Config::rea_pickup_range));
}

TEST(ReaMod, CamcolProbeExtentsCoverWiderTilt) {
    EXPECT_FLOAT_EQ(PortReaCamcolMargin(), 15.0f);
    EXPECT_FLOAT_EQ(PortReaCamcolProbeHi(37.0f), 85.0f);
    EXPECT_FLOAT_EQ(PortReaCamcolProbeHi(90.0f), 90.0f);
    EXPECT_FLOAT_EQ(PortReaCamcolProbeLo(-57.0f), -85.0f);
    EXPECT_FLOAT_EQ(PortReaCamcolProbeLo(-90.0f), -90.0f);
}

TEST(ReaMod, CamcolGateFollowsMasterAndFeature) {
    ReaModTestScope rea;
    ASSERT_TRUE(ConfigGet().rea_mod);
    ASSERT_TRUE(ConfigGet().rea_camcol);
    EXPECT_TRUE(ReaMod(&Config::rea_camcol));
    g_rea_force_retail = true;
    EXPECT_FALSE(ReaMod(&Config::rea_camcol));
}

TEST(ReaMod, WiderTiltGateFollowsMasterAndFeature) {
    ReaModTestScope rea;
    ASSERT_TRUE(ConfigGet().rea_mod);
    ASSERT_TRUE(ConfigGet().rea_wider_tilt);
    EXPECT_TRUE(ReaMod(&Config::rea_wider_tilt));
    g_rea_force_retail = true;
    EXPECT_FALSE(ReaMod(&Config::rea_wider_tilt));
}

TEST(ReaMod, EnemyStat25ScalesOnlyWhileEnabled) {
    ReaModTestScope rea;
    ASSERT_TRUE(ConfigGet().rea_mod);
    ASSERT_TRUE(ConfigGet().rea_enemy_stats_25);
    EXPECT_EQ(PortReaEnemyStat25(100), 125); // (100*5+2)/4 integer
    EXPECT_EQ(PortReaEnemyStat25(4), 5);     // (4*5+2)/4
    EXPECT_EQ(PortReaEnemyStat25(0), 0);
    g_rea_force_retail = true;
    EXPECT_EQ(PortReaEnemyStat25(100), 100);
}


TEST(ReaMod, ShopBarGateFollowsMasterAndFeature) {
    ReaModTestScope rea;
    ASSERT_TRUE(ConfigGet().rea_mod);
    ASSERT_TRUE(ConfigGet().rea_shop_bar);
    EXPECT_TRUE(ReaMod(&Config::rea_shop_bar));
    g_rea_force_retail = true;
    EXPECT_FALSE(ReaMod(&Config::rea_shop_bar));
}

TEST(ReaMod, BlessingGateFollowsMasterAndFeature) {
    ReaModTestScope rea;
    ASSERT_TRUE(ConfigGet().rea_mod);
    ASSERT_TRUE(ConfigGet().rea_blessing);
    EXPECT_TRUE(ReaMod(&Config::rea_blessing));
    g_rea_force_retail = true;
    EXPECT_FALSE(ReaMod(&Config::rea_blessing));
}

TEST(ReaMod, BlessingLevelsApplyAndRoundtripJson) {
    ReaBlessingReset();
    EXPECT_EQ(ReaBlessingJumpLevel(), 0);
    EXPECT_EQ(ReaBlessingPickupLevel(), 0);
    EXPECT_EQ(ReaBlessingLockOnLevel(), 0);
    EXPECT_FLOAT_EQ(ReaBlessingMoveSpeedMul(0), 1.0f);
    EXPECT_FLOAT_EQ(ReaBlessingMoveSpeedMul(10), 1.3f);
    EXPECT_FLOAT_EQ(ReaBlessingMoveSpeedMul(40), 2.2f);
    EXPECT_FLOAT_EQ(ReaBlessingMoveSpeedMul(100), 2.2f);

    ReaBlessingApplyChoice(ReaBlessingKind::Jump);
    ReaBlessingApplyChoice(ReaBlessingKind::Jump);
    ReaBlessingApplyChoice(ReaBlessingKind::Pickup);
    ReaBlessingApplyChoice(ReaBlessingKind::LockOn);
    ReaBlessingApplyChoice(ReaBlessingKind::MoveSpeed);
    EXPECT_EQ(ReaBlessingJumpLevel(), 2);
    EXPECT_EQ(ReaBlessingPickupLevel(), 1);
    EXPECT_EQ(ReaBlessingLockOnLevel(), 1);
    EXPECT_EQ(ReaBlessingMoveSpeedLevel(), 1);

    const std::string json = ReaBlessingToJson(ReaBlessingState());
    ReaBlessingLevels loaded{};
    ASSERT_TRUE(ReaBlessingFromJson(json, loaded));
    EXPECT_EQ(loaded.jump, 2);
    EXPECT_EQ(loaded.pickup, 1);
    EXPECT_EQ(loaded.lockon, 1);
    EXPECT_EQ(loaded.move_speed, 1);
    ReaBlessingReset();
}

TEST(ReaMod, GuestsLootGatesFollowMaster) {
    ReaModTestScope rea;
    ASSERT_TRUE(ConfigGet().rea_mod);
    ASSERT_TRUE(ConfigGet().rea_guests);
    ASSERT_TRUE(ConfigGet().rea_full_start);
    ASSERT_TRUE(ConfigGet().rea_lost_rescue);
    ASSERT_TRUE(ConfigGet().rea_death_escape);
    ASSERT_TRUE(ConfigGet().rea_loot_x3);
    ASSERT_TRUE(ConfigGet().rea_ridepod_storage);
    ASSERT_TRUE(ConfigGet().rea_bigfloors);
    ASSERT_TRUE(ConfigGet().rea_fog_view);
    ASSERT_TRUE(ConfigGet().rea_climb);
    ASSERT_TRUE(ConfigGet().rea_rope_ladder);
    ASSERT_TRUE(ConfigGet().rea_backfloors);
    ASSERT_TRUE(ConfigGet().rea_backfloor_pit);
    EXPECT_TRUE(ReaMod(&Config::rea_guests));
    EXPECT_TRUE(ReaMod(&Config::rea_loot_x3));
    EXPECT_TRUE(ReaMod(&Config::rea_ridepod_storage));
    EXPECT_TRUE(ReaMod(&Config::rea_bigfloors));
    EXPECT_TRUE(ReaMod(&Config::rea_fog_view));
    EXPECT_TRUE(ReaMod(&Config::rea_climb));
    EXPECT_TRUE(ReaMod(&Config::rea_rope_ladder));
    EXPECT_TRUE(ReaMod(&Config::rea_backfloors));
    EXPECT_TRUE(ReaMod(&Config::rea_backfloor_pit));
    g_rea_force_retail = true;
    EXPECT_FALSE(ReaMod(&Config::rea_guests));
    EXPECT_FALSE(ReaMod(&Config::rea_loot_x3));
    EXPECT_FALSE(ReaMod(&Config::rea_ridepod_storage));
    EXPECT_FALSE(ReaMod(&Config::rea_bigfloors));
    EXPECT_FALSE(ReaMod(&Config::rea_fog_view));
    EXPECT_FALSE(ReaMod(&Config::rea_climb));
    EXPECT_FALSE(ReaMod(&Config::rea_rope_ladder));
    EXPECT_FALSE(ReaMod(&Config::rea_backfloors));
    EXPECT_FALSE(ReaMod(&Config::rea_backfloor_pit));
}

TEST(ReaMod, BigfloorsGridHelpers) {
    ReaModTestScope rea;
    ASSERT_TRUE(ConfigGet().rea_mod);
    ASSERT_TRUE(ConfigGet().rea_bigfloors);
    EXPECT_EQ(PortReaBigfloorsGridW(), 20);
    EXPECT_EQ(PortReaBigfloorsGridH(), 16);
    EXPECT_EQ(PortReaBigfloorsRoomGoalBase(), 6);
    EXPECT_EQ(PortReaBigfloorsExtraLinkBase(), 3);
    EXPECT_EQ(PortReaBigfloorsDummyRootBase(), 2);
    g_rea_force_retail = true;
    EXPECT_EQ(PortReaBigfloorsGridW(), 14);
    EXPECT_EQ(PortReaBigfloorsGridH(), 14);
    EXPECT_EQ(PortReaBigfloorsRoomGoalBase(), 4);
    EXPECT_EQ(PortReaBigfloorsExtraLinkBase(), 1);
    EXPECT_EQ(PortReaBigfloorsDummyRootBase(), 1);
}

TEST(ReaMod, ClimbVerticalFromStickAndPad) {
    EXPECT_FLOAT_EQ(PortReaClimbVertical(-0.5f, 0, 0), 1.0f);
    EXPECT_FLOAT_EQ(PortReaClimbVertical(0.5f, 0, 0), -1.0f);
    EXPECT_FLOAT_EQ(PortReaClimbVertical(0.0f, 1, 0), 1.0f);
    EXPECT_FLOAT_EQ(PortReaClimbVertical(0.0f, 0, 1), -1.0f);
    EXPECT_FLOAT_EQ(PortReaClimbVertical(0.0f, 0, 0), 0.0f);
}

TEST(ReaMod, FogViewScaleFloorsToTwo) {
    ReaModTestScope rea;
    ASSERT_TRUE(ConfigGet().rea_mod);
    ASSERT_TRUE(ConfigGet().rea_fog_view);
    EXPECT_FLOAT_EQ(PortReaFogViewScale(1.0f), 2.0f);
    EXPECT_FLOAT_EQ(PortReaFogViewScale(1.5f), 2.0f);
    EXPECT_FLOAT_EQ(PortReaFogViewScale(2.0f), 2.0f);
    EXPECT_FLOAT_EQ(PortReaFogViewScale(3.0f), 3.0f);
    g_rea_force_retail = true;
    EXPECT_FLOAT_EQ(PortReaFogViewScale(1.0f), 1.0f);
    EXPECT_FLOAT_EQ(PortReaFogViewScale(3.0f), 3.0f);
}

TEST(ReaMod, GuestSwapRateAndPadHelpers) {
    EXPECT_TRUE(ReaGuestsShouldSwap(0));
    EXPECT_TRUE(ReaGuestsShouldSwap(199));
    EXPECT_FALSE(ReaGuestsShouldSwap(200));
    EXPECT_FALSE(ReaGuestsShouldSwap(9999));
    EXPECT_EQ(ReaGuestsPadCount(0), 0);
    EXPECT_EQ(ReaGuestsPadCount(12), 22);
    EXPECT_EQ(ReaGuestsPadCount(22), 22);
    EXPECT_EQ(ReaGuestsPadCount(30), 30);
}

TEST(ReaMod, LootX3Helpers) {
    ReaModTestScope rea;
    EXPECT_FLOAT_EQ(PortReaLootMoneyRate(), 3.0f);
    EXPECT_TRUE(PortReaLootItemRoll(0));
    EXPECT_FALSE(PortReaLootItemRoll(1));
    EXPECT_TRUE(PortReaLootSecondRoll(1));
    g_rea_force_retail = true;
    EXPECT_FLOAT_EQ(PortReaLootMoneyRate(), 1.0f);
    EXPECT_TRUE(PortReaLootItemRoll(0));
    EXPECT_FALSE(PortReaLootItemRoll(1));
    EXPECT_TRUE(PortReaLootSecondRoll(0));
    EXPECT_FALSE(PortReaLootSecondRoll(1));
}
