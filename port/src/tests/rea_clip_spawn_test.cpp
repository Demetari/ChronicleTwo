#include <gtest/gtest.h>

#include "platform/config.hpp"
#include "rea_mod.hpp"
#include "rea_respawn.hpp"

float PortMonsterClipScale();
float PortMonsterClipHysteresis();

TEST(ReaClip, ScaleTriplesWhenEnabled) {
    ReaModTestScope rea;
    ASSERT_TRUE(ConfigGet().rea_mod);
    ASSERT_TRUE(ConfigGet().rea_clip_range);
    // Default monster_clip_scale is 1 -> effective 3.
    EXPECT_FLOAT_EQ(PortMonsterClipScale(), 3.0f);
    EXPECT_FLOAT_EQ(PortMonsterClipHysteresis(), 400.0f);
    g_rea_force_retail = true;
    EXPECT_FLOAT_EQ(PortMonsterClipScale(), 1.0f);
    EXPECT_FLOAT_EQ(PortMonsterClipHysteresis(), 30.0f);
}
