#pragma once

// PORT_PLAN #36 / sec4.23: bigger random dungeon grids (PS2 0.0.0.20 20x16).
// Gated by game.rea_bigfloors under game.rea_mod. ps2/src stays untouched.
#include "rea_mod.hpp"

constexpr int kReaBigfloorsGridW = 20;
constexpr int kReaBigfloorsGridH = 16;
constexpr int kRetailRandomGridW = 14;
constexpr int kRetailRandomGridH = 14;

inline int PortReaBigfloorsGridW() {
    return ReaMod(&Config::rea_bigfloors) ? kReaBigfloorsGridW : kRetailRandomGridW;
}

inline int PortReaBigfloorsGridH() {
    return ReaMod(&Config::rea_bigfloors) ? kReaBigfloorsGridH : kRetailRandomGridH;
}

inline int PortReaBigfloorsRoomGoalBase() {
    return ReaMod(&Config::rea_bigfloors) ? 6 : 4;
}

inline int PortReaBigfloorsExtraLinkBase() {
    return ReaMod(&Config::rea_bigfloors) ? 3 : 1;
}

inline int PortReaBigfloorsDummyRootBase() {
    return ReaMod(&Config::rea_bigfloors) ? 2 : 1;
}
