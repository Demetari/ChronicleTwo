#pragma once

// PORT_PLAN #R3 / sec4.24: REA fog/view-distance preset.
// Base knobs game.fog_scale / game.map_far_scale already exist; this floors the
// effective scales to kReaFogViewMinScale when game.rea_fog_view is on under
// game.rea_mod. ps2/src stays untouched.
#include "rea_mod.hpp"

#include <algorithm>

constexpr float kReaFogViewMinScale = 2.0f;

inline float PortReaFogViewScale(float base) {
    if (!ReaMod(&Config::rea_fog_view)) {
        return base;
    }
    return std::max(base, kReaFogViewMinScale);
}
