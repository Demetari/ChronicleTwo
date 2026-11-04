#include <gtest/gtest.h>

#include "platform/config.hpp"
#include "rea_mod.hpp"
#include "rea_respawn.hpp"

TEST(ReaRespawn, WaveWaitsForGraceAndInterval) {
    EXPECT_EQ(ReaRespawnWaveSize(kReaRespawnGraceTicks - 1, kReaRespawnIntervalTicks, 0, 40, 0, 3, 0, true), 0);
    EXPECT_EQ(ReaRespawnWaveSize(kReaRespawnGraceTicks, kReaRespawnIntervalTicks - 1, 0, 40, 0, 3, 0, true), 0);
    EXPECT_EQ(ReaRespawnWaveSize(kReaRespawnIntervalTicks, kReaRespawnIntervalTicks, 0, 40, 0, 3, 0, true), 3);
}

TEST(ReaRespawn, WaveRespectsCaps) {
    EXPECT_EQ(ReaRespawnWaveSize(4000, 4000, 39, 40, 0, 4, 0, true), 1);
    EXPECT_EQ(ReaRespawnWaveSize(4000, 4000, 40, 40, 0, 4, 0, true), 0);
    EXPECT_EQ(ReaRespawnWaveSize(4000, 4000, 0, 40, kReaRespawnFloorTotal - 2, 4, 0, true), 2);
    EXPECT_EQ(ReaRespawnWaveSize(4000, 4000, 0, 40, kReaRespawnFloorTotal, 4, 0, true), 0);
}

TEST(ReaRespawn, KillCapStopsWavesUnlessDisabled) {
    // PS2 respawn_v2: after 25 kills, waves stop unless the no-kill-cap mod is on.
    EXPECT_EQ(ReaRespawnWaveSize(4000, 4000, 0, 40, 0, 4, kReaRespawnKillCap, false), 0);
    EXPECT_EQ(ReaRespawnWaveSize(4000, 4000, 0, 40, 0, 4, kReaRespawnKillCap - 1, false), 4);
    EXPECT_EQ(ReaRespawnWaveSize(4000, 4000, 0, 40, 0, 4, kReaRespawnKillCap, true), 4);
    EXPECT_EQ(ReaRespawnWaveSize(4000, 4000, 0, 40, 0, 4, 1000, true), 4);
}

TEST(ReaRespawn, TuneMatchesPs2V20) {
    EXPECT_EQ(kReaRespawnIntervalTicks, 30 * 60);
    EXPECT_EQ(kReaRespawnFloorTotal, 80);
    EXPECT_EQ(kReaRespawnSlotCap, 40);
    EXPECT_EQ(kReaRespawnGraceTicks, 3 * 60);
    EXPECT_FLOAT_EQ(kReaRespawnMinDistance, 800.0f);
    EXPECT_EQ(kReaRespawnKillCap, 25);
}

TEST(ReaMod, RespawnGatesFollowMasterAndFeatures) {
    ReaModTestScope rea;
    ASSERT_TRUE(ConfigGet().rea_mod);
    ASSERT_TRUE(ConfigGet().rea_respawns);
    ASSERT_TRUE(ConfigGet().rea_no_kill_cap);
    EXPECT_TRUE(ReaMod(&Config::rea_respawns));
    EXPECT_TRUE(ReaMod(&Config::rea_no_kill_cap));
    g_rea_force_retail = true;
    EXPECT_FALSE(ReaMod(&Config::rea_respawns));
    EXPECT_FALSE(ReaMod(&Config::rea_no_kill_cap));
}

TEST(ReaRespawn, SpawnDazeTuneMatches23b) {
    EXPECT_EQ(kReaSpawnDazeFrames, 60);
    EXPECT_EQ(kReaSpawnIdleFrames, 30);
}

TEST(ReaMod, ClipAndSpawnDazeGates) {
    ReaModTestScope rea;
    ASSERT_TRUE(ConfigGet().rea_mod);
    ASSERT_TRUE(ConfigGet().rea_clip_range);
    ASSERT_TRUE(ConfigGet().rea_spawn_daze);
    EXPECT_TRUE(ReaMod(&Config::rea_clip_range));
    EXPECT_TRUE(ReaSpawnDaze());
    g_rea_force_retail = true;
    EXPECT_FALSE(ReaMod(&Config::rea_clip_range));
    EXPECT_FALSE(ReaSpawnDaze());
}
