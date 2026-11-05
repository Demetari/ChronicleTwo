#include "common.h"

#include "rea_loot.hpp"

#include "platform/config.hpp"
#include "rea_mod.hpp"

float PortReaLootMoneyRate() {
    return ReaMod(&Config::rea_loot_x3) ? 3.0f : 1.0f;
}

bool PortReaLootItemRoll(int roll) {
    if (ReaMod(&Config::rea_loot_x3)) {
        return (roll % 2) == 0;
    }
    return (roll % 6) == 0;
}

bool PortReaLootSecondRoll(int roll) {
    if (ReaMod(&Config::rea_loot_x3)) {
        return true;
    }
    return (roll % 4) == 0;
}
