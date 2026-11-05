#pragma once

// PORT_PLAN R5/R6 / sec4.25: climb + rope-ladder helpers (impl in actionchara.cpp).
#include "rea_mod.hpp"

// Pure helper for tests: map stick/D-pad to climb vertical speed.
inline float PortReaClimbVertical(float stick_y, int pad_up, int pad_down) {
    if (pad_up != 0 || stick_y < -0.35f) {
        return 1.0f;
    }
    if (pad_down != 0 || stick_y > 0.35f) {
        return -1.0f;
    }
    return 0.0f;
}

int PortReaClimbStep(float *move_velocity, int landed);
int PortReaClimbSuppressJump();
void PortReaRopeLadderArm(int charges);
