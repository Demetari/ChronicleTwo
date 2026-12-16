#include <gtest/gtest.h>

#include <array>
#include <cstdlib>
#include <filesystem>
#include <format>

#include "menucommon.hpp"
#include "platform/config.hpp"
#include "platform/paths.hpp"
#include "platform_fixture.hpp"

namespace {
/**
 * Gives each case its own settings folder and restores the defaults after it.
 */
class FairRolls : public testing::Test {
protected:
    std::filesystem::path root = std::filesystem::temp_directory_path() / std::format("dc2_fair_rolls_{}", dc::test::ProcessId()); /**< Isolated configuration directory. */

    void SetUp() override {
        PathsSetSaveRoot(root / "save");
    }

    void TearDown() override {
        ConfigChange(Config{});
        srand(1);
        std::filesystem::remove_all(root);
    }

    static void Set(bool on) {
        Config config;
        config.fair_rolls = on;
        ASSERT_TRUE(ConfigChange(config));
    }
};

// Retail's rand() % 4 just counts, so a synth's +4 (a roll of 3) lands on exactly every fourth call.
TEST_F(FairRolls, RetailRollsOfFourRepeatEveryFourCalls) {
    Set(false);
    srand(1);
    std::array<int, 8> rolls{};
    for (int &roll : rolls) {
        roll = GetRandI(4);
    }
    for (int i = 4; i < 8; ++i) {
        EXPECT_EQ(rolls[i], rolls[i - 4]) << i;
    }
}

// With fair rolls, a roll of 3 can follow a roll of 3, and every value turns up about a quarter of the time.
TEST_F(FairRolls, FairRollsAreSpreadAndCanRepeat) {
    Set(true);
    srand(1);
    std::array<int, 4> counts{};
    int                previous = -1;
    int                repeats = 0;
    for (int i = 0; i < 4000; ++i) {
        const int roll = GetRandI(4);
        ASSERT_GE(roll, 0);
        ASSERT_LT(roll, 4);
        ++counts[roll];
        repeats += roll == previous;
        previous = roll;
    }
    for (const int count : counts) {
        EXPECT_GT(count, 850);
        EXPECT_LT(count, 1150);
    }
    EXPECT_GT(repeats, 700);
}
} // namespace
