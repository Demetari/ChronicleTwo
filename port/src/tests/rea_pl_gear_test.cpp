#include <gtest/gtest.h>
#include "rea_pl_gear.hpp"

TEST(ReaPlGear, StartKitIsWornAndTiersGetSturdier) {
    EXPECT_EQ(ReaPlGearArmorOf(111), 1); // Worn Tricorne
    EXPECT_EQ(ReaPlGearArmorOf(117), 1); // Worn Sea Boots
    EXPECT_EQ(ReaPlGearArmorOf(258), 2); // Worn Deckhand Clothes
    EXPECT_EQ(ReaPlGearUnlockOf(111), 0);
    for (int no = 469; no < 478; ++no) EXPECT_LT(ReaPlGearArmorOf(no), ReaPlGearArmorOf(no + 1));
    EXPECT_GE(ReaPlGearCount(), 45);
    EXPECT_EQ(ReaPlGearUnlockOf(1), -1);
}

TEST(ReaPlGear, ArmorReducesDamageButNeverBelowOne) {
    EXPECT_FLOAT_EQ(ReaPlGearReduce(50.0f, 0), 50.0f);
    EXPECT_FLOAT_EQ(ReaPlGearReduce(60.0f, 10), 50.0f);
    EXPECT_FLOAT_EQ(ReaPlGearReduce(1.5f, 200), 1.0f);
    EXPECT_FLOAT_EQ(ReaPlGearReduce(0.0f, 50), 0.0f);
}

TEST(ReaPlGear, GrantedOnceFlagSticks) {
    unsigned char blk[12] = {};
    EXPECT_FALSE(ReaPlGearFlag(blk, 470, 0));
    EXPECT_EQ(blk[0], 0); // reading never stamps the block
    EXPECT_TRUE(ReaPlGearFlag(blk, 470, 1));
    EXPECT_TRUE(ReaPlGearFlag(blk, 470, 0));
    EXPECT_FALSE(ReaPlGearFlag(blk, 471, 0));
    EXPECT_TRUE(ReaPlGearFlag(blk, 498, 1));
    EXPECT_FALSE(ReaPlGearFlag(blk, 111, 1));
    EXPECT_FALSE(ReaPlGearFlag(blk, 533, 1));
}
