#include "common.h"

#include "actionchara.hpp"
#include "menu_world.hpp"
#include "padcontrol.hpp"
#include "platform/config.hpp"
#include "rea_mod.hpp"

// The player's effects are tagged while the dungeon pause frame is recorded, so the playerless picture drops them.
PORT_OVERRIDE void CActionChara::DrawEffect() {
    const menuworld::PlayerEffectScope scope(this == menuworld::PausingPlayer());
    PortRetailDrawEffect();
}

// PORT_PLAN #24: treat scripted guard_flag or held R1 (PadCtrl, not a raw pad address) as guarding.
int PortReaGuarded(int guard_flag) {
    if (guard_flag != 0) {
        return 1;
    }
    if (ReaMod(&Config::rea_guard_block) && PadCtrl.Btn(PAD_BTN_R1_HELD) != 0) {
        return 1;
    }
    return 0;
}

// PORT_PLAN #24 / mods/guard: while guarding, damage is 0 (retail: damage * critical_rate%).
float PortReaGuardDamage(float damage, float critical_rate) {
    if (ReaMod(&Config::rea_guard_block)) {
        return 0.0f;
    }
    return damage * 0.01f * critical_rate;
}

// PORT_PLAN #24 / mods/guard: guard-break hits do not cancel a full block (retail clears guard_flag).
int PortReaGuardBreakClears() {
    return ReaMod(&Config::rea_guard_block) ? 0 : 1;
}

// PORT_PLAN #22: at HP>1, a lethal hit leaves 1 HP (PS2 0.0.0.20 no_oneshot).
float PortReaNoOneshot(float damage, int now_hp) {
    if (!ReaMod(&Config::rea_no_oneshot)) {
        return damage;
    }
    if (now_hp > 1 && damage >= static_cast<float>(now_hp)) {
        return static_cast<float>(now_hp - 1);
    }
    return damage;
}

// PORT_PLAN #25: double i-frames (PS2 0.0.0.20): x2->x4, x7->x15, x3->x7.
int PortReaIFrameMul(int retail_mul) {
    if (!ReaMod(&Config::rea_double_iframes)) {
        return retail_mul;
    }
    switch (retail_mul) {
        case 2:
            return 4;
        case 7:
            return 15;
        case 3:
            return 7;
        default:
            return retail_mul;
    }
}