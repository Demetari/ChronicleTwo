#include <gtest/gtest.h>

#include <algorithm>

#include "platform/config.hpp"
#include "rea_mod.hpp"
#include "rea_packs.hpp"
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
    EXPECT_FLOAT_EQ(kReaRelocatorMinDistance, 2608.0f);
    EXPECT_FLOAT_EQ(kReaRelocatorFallGap, 2000.0f);
    EXPECT_EQ(kReaRespawnKillCap, 25);
}

TEST(ReaRespawn, DropRescueFallsBackToGround) {
    EXPECT_FLOAT_EQ(ReaDropGroundY(10.0f, 0.0f), 10.0f);
    EXPECT_FLOAT_EQ(ReaDropGroundY(-400.0f, 0.0f), 0.0f);
    EXPECT_FALSE(ReaDropNeedsRescue(-30.0f, 0.0f, 200));
    EXPECT_TRUE(ReaDropNeedsRescue(-41.0f, 0.0f, 200));
    EXPECT_TRUE(ReaDropNeedsRescue(500.0f, 0.0f, 1));
}

TEST(ReaRespawn, RelocatorPointGate) {
    // Baseline (relocator off): 800 min, no fall-gap check.
    EXPECT_FALSE(ReaRespawnPointOk(799.0f, 0.0f, false));
    EXPECT_TRUE(ReaRespawnPointOk(800.0f, 5000.0f, false));
    // Relocator on: 2608 min + |dy| <= 2000.
    EXPECT_FALSE(ReaRespawnPointOk(2607.0f, 0.0f, true));
    EXPECT_TRUE(ReaRespawnPointOk(2608.0f, 0.0f, true));
    EXPECT_TRUE(ReaRespawnPointOk(2608.0f, 2000.0f, true));
    EXPECT_FALSE(ReaRespawnPointOk(2608.0f, 2000.1f, true));
    EXPECT_FALSE(ReaRespawnPointOk(3000.0f, -2000.1f, true));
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

TEST(ReaPacks, RetailHasNoPacks) {
    // The test binary forces retail behaviour outside ReaModTestScope.
    EXPECT_TRUE(ReaPackNames().empty());
}

TEST(ReaPacks, LogoAndBlackWhiteOutfitAreAlwaysOn) {
    ReaModTestScope scope;
    ASSERT_TRUE(ConfigGet().rea_mod);
    const auto names = ReaPackNames();
    const auto [hat, shoe] = ReaHatShoeShuffle();
    const std::size_t overlays = (hat > 0 ? 1u : 0u) + (shoe > 0 ? 1u : 0u);
    const std::size_t optional =
        (ConfigGet().rea_sewer_nowalls ? 1u : 0u) + (ConfigGet().rea_sewer_photo_ideas ? 1u : 0u);
    ASSERT_EQ(names.size(), 2u + optional + overlays);
    EXPECT_EQ(names[0], "logo_colors");
    EXPECT_EQ(names[1], "max_outfit_C");
    std::size_t at = 2;
    if (hat > 0) { EXPECT_EQ(names[at++], "max_hat_" + std::to_string(hat)); }
    if (shoe > 0) { EXPECT_EQ(names[at++], "max_shoe_" + std::to_string(shoe)); }
    if (ConfigGet().rea_sewer_nowalls) { EXPECT_EQ(names[at++], "sewer_nowalls"); }
    if (ConfigGet().rea_sewer_photo_ideas) { EXPECT_EQ(names[at++], "sewer_photo_ideas"); }
    // The shuffle is fixed for the whole run.
    EXPECT_EQ(ReaHatShoeShuffle(), std::make_pair(hat, shoe));
    EXPECT_GE(hat, 0); EXPECT_LE(hat, 2); EXPECT_GE(shoe, 0); EXPECT_LE(shoe, 2);
}

TEST(ReaPacks, SewerPhotoIdeasPackWhenEnabled) {
    ReaModTestScope scope;
    ASSERT_TRUE(ConfigGet().rea_mod);
    const bool previous = ConfigGet().rea_sewer_photo_ideas;
    const_cast<Config &>(ConfigGet()).rea_sewer_photo_ideas = true;
    const auto names = ReaPackNames();
    EXPECT_NE(std::find(names.begin(), names.end(), "sewer_photo_ideas"), names.end());
    const auto dirs = ReaPackDirectories();
    bool found = false;
    for (const auto &dir : dirs) {
        if (dir.filename() == "sewer_photo_ideas") {
            found = true;
            break;
        }
    }
    EXPECT_TRUE(found);
    const_cast<Config &>(ConfigGet()).rea_sewer_photo_ideas = previous;
}

TEST(ReaMod, ClipAndSpawnDazeGates) {
    ReaModTestScope rea;
    ASSERT_TRUE(ConfigGet().rea_mod);
    ASSERT_TRUE(ConfigGet().rea_clip_range);
    ASSERT_TRUE(ConfigGet().rea_relocator);
    ASSERT_TRUE(ConfigGet().rea_spawn_daze);
    EXPECT_TRUE(ReaMod(&Config::rea_clip_range));
    EXPECT_TRUE(ReaMod(&Config::rea_relocator));
    EXPECT_TRUE(ReaSpawnDaze());
    g_rea_force_retail = true;
    EXPECT_FALSE(ReaMod(&Config::rea_clip_range));
    EXPECT_FALSE(ReaMod(&Config::rea_relocator));
    EXPECT_FALSE(ReaSpawnDaze());
}
