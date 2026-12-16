#include <gtest/gtest.h>
#include "rea_pl.hpp"
#include <cmath>

TEST(ReaPl, EscapeNeedsGateRunFieldAndPowder) {
    EXPECT_TRUE(ReaPlEscapeAllowed(true, true, true, 1));
    EXPECT_FALSE(ReaPlEscapeAllowed(false, true, true, 1));
    EXPECT_FALSE(ReaPlEscapeAllowed(true, false, true, 1));
    EXPECT_FALSE(ReaPlEscapeAllowed(true, true, false, 1));
    EXPECT_FALSE(ReaPlEscapeAllowed(true, true, true, 0));
}

TEST(ReaPl, DodgeFacingTurnsAwayFromStick) {
    const float pi = 3.14159265358979f;
    // Idle stick or locked on: stock backflip, facing unchanged.
    EXPECT_FLOAT_EQ(ReaPlDodgeFacing(0.7f, 0.1f, 0.1f, 0.0f, false), 0.7f);
    EXPECT_FLOAT_EQ(ReaPlDodgeFacing(0.7f, 1.0f, 0.0f, 0.0f, true), 0.7f);
    // Camera 0, stick +Z: move along +Z, so face -Z (yaw pi); the backflip velocity -sin/-cos(yaw) is then +Z.
    for (float cam : {0.0f, 1.0f, -2.5f}) {
        for (float sx : {-1.0f, 0.0f, 0.6f}) {
            const float sy = sx == 0.0f ? 1.0f : 0.5f;
            const float yaw = ReaPlDodgeFacing(0.0f, sx, sy, cam, false);
            const float mx = sx * std::cos(cam) + sy * std::sin(cam), mz = -sx * std::sin(cam) + sy * std::cos(cam);
            const float vx = -std::sin(yaw), vz = -std::cos(yaw); // ReaJumpLaunch backflip direction
            EXPECT_GT(vx * mx + vz * mz, 0.99f * std::hypot(mx, mz)) << cam << " " << sx;
            EXPECT_LE(std::fabs(yaw), pi + 1e-4f);
        }
    }
}

TEST(ReaPl, JesterChestOnlyOnBackFloors) {
    EXPECT_TRUE(ReaPlIsJesterChest(0x80, 2));
    EXPECT_FALSE(ReaPlIsJesterChest(0x80, 0));
    EXPECT_FALSE(ReaPlIsJesterChest(0x00, 2));
}
TEST(ReaPl, ResidentSpotsFanInFrontOfHouse) {
    const float house[4] = {100.0f, 5.0f, -50.0f, 1.0f};
    float a[4], b[4];
    ReaPlResidentSpot(house, 0.0f, 0, 70.0f, a);
    ReaPlResidentSpot(house, 0.0f, 1, 70.0f, b);
    EXPECT_FLOAT_EQ(a[1], 5.0f);
    EXPECT_NEAR(std::hypot(a[0] - 100.0f, a[2] + 50.0f), 70.0f, 1e-3f);
    EXPECT_NEAR(std::hypot(b[0] - 100.0f, b[2] + 50.0f), 70.0f, 1e-3f);
    EXPECT_GT(std::hypot(a[0] - b[0], a[2] - b[2]), 20.0f); // two residents never share a spot
    EXPECT_GT(a[2], -50.0f);                                // in front (+Z) of a yaw-0 house
}
