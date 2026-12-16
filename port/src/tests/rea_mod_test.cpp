#include "common.h"
#include <gtest/gtest.h>

#include "dng_object.hpp"
#include "platform/config.hpp"
#include "rea_bigfloors.hpp"
#include "rea_loot.hpp"
#include "rea_lost_rescue.hpp"
#include "gamepad.hpp"
#include "rea_difficulty.hpp"
#include "rea_mod.hpp"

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

// 0.0.0.37 (from rea-mods): the shop action-bar unload follows game.rea_mod and its own key.
TEST(ReaMod, ShopBarGateFollowsMasterAndFeature) {
    ReaModTestScope rea;
    ASSERT_TRUE(ConfigGet().rea_mod);
    ASSERT_TRUE(ConfigGet().rea_shop_bar);
    EXPECT_TRUE(ReaMod(&Config::rea_shop_bar));
    g_rea_force_retail = true;
    EXPECT_FALSE(ReaMod(&Config::rea_shop_bar));
}

// 0.0.0.37 (from rea-mods): the early Ridepod bag follows game.rea_mod and its own key.
TEST(ReaMod, RidepodStorageGateFollowsMasterAndFeature) {
    ReaModTestScope rea;
    ASSERT_TRUE(ConfigGet().rea_ridepod_storage);
    EXPECT_TRUE(ReaMod(&Config::rea_ridepod_storage));
    g_rea_force_retail = true;
    EXPECT_FALSE(ReaMod(&Config::rea_ridepod_storage));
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


// 0.0.0.37 (from rea-mods): x3 loot helpers and the death escape gate.
TEST(ReaMod, LootX3Helpers) {
    ReaModTestScope rea;
    ASSERT_TRUE(ConfigGet().rea_loot_x3);
    EXPECT_FLOAT_EQ(PortReaLootMoneyRate(), 3.0f);
    EXPECT_TRUE(PortReaLootItemRoll(0));
    EXPECT_FALSE(PortReaLootItemRoll(1));
    EXPECT_TRUE(PortReaLootSecondRoll(1));
    g_rea_force_retail = true;
    EXPECT_FLOAT_EQ(PortReaLootMoneyRate(), 1.0f);
    EXPECT_TRUE(PortReaLootItemRoll(6));
    EXPECT_FALSE(PortReaLootItemRoll(2));
    EXPECT_TRUE(PortReaLootSecondRoll(0));
    EXPECT_FALSE(PortReaLootSecondRoll(1));
}

TEST(ReaMod, DeathEscapeGateFollowsMasterAndFeature) {
    ReaModTestScope rea;
    ASSERT_TRUE(ConfigGet().rea_death_escape);
    EXPECT_TRUE(ReaMod(&Config::rea_death_escape));
    g_rea_force_retail = true;
    EXPECT_FALSE(ReaMod(&Config::rea_death_escape));
}

TEST(ReaMod, AutoEquipGateFollowsMasterAndFeature) {
    ReaModTestScope rea;
    ASSERT_TRUE(ConfigGet().rea_auto_equip);
    EXPECT_TRUE(ReaMod(&Config::rea_auto_equip));
    g_rea_force_retail = true;
    EXPECT_FALSE(ReaMod(&Config::rea_auto_equip));
}

TEST(ReaMod, LostRescueGateFollowsMasterAndFeature) {
    ReaModTestScope rea;
    ASSERT_TRUE(ConfigGet().rea_lost_rescue);
    EXPECT_TRUE(ReaMod(&Config::rea_lost_rescue));
    g_rea_force_retail = true;
    EXPECT_FALSE(ReaMod(&Config::rea_lost_rescue));
}

// 0.0.0.37 TEST fix: lost-monster rescue reads the grid the way retail does (cell n centred on n * size).
TEST(ReaMod, LostRescueCellMatchesRetailGrid) {
    int cx = -1;
    int cz = -1;
    ASSERT_TRUE(ReaLostRescueCell(0.0f, 0.0f, 400.0f, 400.0f, 20, 16, &cx, &cz));
    EXPECT_EQ(cx, 0);
    EXPECT_EQ(cz, 0);
    ASSERT_TRUE(ReaLostRescueCell(7500.0f, 5900.0f, 400.0f, 400.0f, 20, 16, &cx, &cz));
    EXPECT_EQ(cx, 19);
    EXPECT_EQ(cz, 15);
    ASSERT_TRUE(ReaLostRescueCell(199.0f, 201.0f, 400.0f, 400.0f, 20, 16, &cx, &cz));
    EXPECT_EQ(cx, 0);
    EXPECT_EQ(cz, 1);
    EXPECT_FALSE(ReaLostRescueCell(-201.0f, 0.0f, 400.0f, 400.0f, 20, 16, &cx, &cz));
    EXPECT_FALSE(ReaLostRescueCell(7999.0f, 0.0f, 400.0f, 400.0f, 20, 16, &cx, &cz));
    EXPECT_FALSE(ReaLostRescueCell(0.0f, 0.0f, 0.0f, 400.0f, 20, 16, &cx, &cz));
}

// 0.0.0.37 QA: jump is Square and items are L2, swappable, and never share a button; wide view widens the monster navigation map.
TEST(ReaMod, JumpButtonAndWideView) {
    ReaModTestScope rea;
    const Config saved = ConfigGet();
    EXPECT_EQ(ReaJumpButton(), PAD_SQUARE);
    EXPECT_EQ(ReaItemButton(), PAD_L2);
    EXPECT_EQ(ReaNaviDepth(4), 40);
    EXPECT_EQ(ReaNaviDepth(40), 40);
    Config c = saved;
    c.rea_jump_on_square = false;
    c.rea_wide_view = false;
    ASSERT_TRUE(ConfigChange(c));
    EXPECT_EQ(ReaJumpButton(), PAD_L2);
    EXPECT_EQ(ReaItemButton(), PAD_SQUARE);
    EXPECT_EQ(ReaNaviDepth(4), 4);
    c.rea_jump = false; // no jump: items stay on the retail button
    c.rea_jump_on_square = true;
    ASSERT_TRUE(ConfigChange(c));
    EXPECT_EQ(ReaItemButton(), PAD_SQUARE);
    ConfigChange(saved);
}
