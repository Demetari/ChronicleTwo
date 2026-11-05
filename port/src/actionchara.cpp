#include "common.h"

#include "actionchara.hpp"
#include "mainloop.hpp"
#include "menu_world.hpp"
#include "platform/config.hpp"
#include "rea_mod.hpp"
#include "rea_blessing.hpp"
#include "rea_climb.hpp"

// The player's effects are tagged while the dungeon pause frame is recorded, so the playerless picture drops them.
PORT_OVERRIDE void CActionChara::DrawEffect() {
    const menuworld::PlayerEffectScope scope(this == menuworld::PausingPlayer());
    PortRetailDrawEffect();
}

// PORT_PLAN #24: treat scripted guard_flag or held R1 (GamePad__2, not a raw pad address) as guarding.
int PortReaGuarded(int guard_flag) {
    if (guard_flag != 0) {
        return 1;
    }
    if (ReaMod(&Config::rea_guard_block) && GamePad__2.On(PAD_R1) != 0) {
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

#include "userdata.hpp"

// PORT_PLAN sec4 step 14 / #26 #27 #28 #29: HumanMoveIF jump, land momentum, air-attack, auto-equip.

static float s_rea_jump_hx = 0.0f;
static float s_rea_jump_hz = 0.0f;
static int s_rea_jump_boost = 0;
static int s_rea_ground_prog = 200; // ACTION_PROG_MAIN
static int s_rea_air_jumps_used = 0;

void PortReaMaybeJump(float *move_velocity, int landed) {
    if (move_velocity == nullptr) {
        return;
    }
    if (!ReaMod(&Config::rea_jump)) {
        return;
    }
    // Climb owns R2+Square / rope-ladder arm; do not also jump.
    if (PortReaClimbSuppressJump() != 0) {
        return;
    }
    // 22d: base jump when setting on; Jump blessing level adds air jumps / height in step 18.
    const int level = ReaBlessingJumpLevel();
    if (landed != 0) {
        s_rea_air_jumps_used = 0;
        if (GamePad__2.Down(PAD_SQUARE) != 0) {
            float vy = 6.0f;
            if (level % 3 >= 1) {
                vy *= 1.2247449f; // sqrt(1.5)
            }
            float hx = move_velocity[0];
            float hz = move_velocity[2];
            if (level % 3 == 2) {
                hx *= 1.5f;
                hz *= 1.5f;
                move_velocity[0] = hx;
                move_velocity[2] = hz;
            }
            move_velocity[1] = vy;
            s_rea_jump_hx = hx;
            s_rea_jump_hz = hz;
            s_rea_jump_boost = 1;
        }
        return;
    }
    // Mid-air re-launch: level L grants L/3 extra air jumps (22b AIR).
    const int air_max = level / 3;
    if (air_max <= 0 || s_rea_air_jumps_used >= air_max) {
        return;
    }
    if (GamePad__2.Down(PAD_SQUARE) == 0) {
        return;
    }
    move_velocity[1] = 6.0f;
    s_rea_air_jumps_used++;
    s_rea_jump_hx = move_velocity[0];
    s_rea_jump_hz = move_velocity[2];
    s_rea_jump_boost = 1;
}

void PortReaNoteMoveProg(int landed, int prog_no) {
    if (landed != 0) {
        s_rea_ground_prog = prog_no;
    }
}

// 1 = keep stock land cancel; 0 = skip (momentum / air-attack).
int PortReaShouldLandCancel(int prog_no, float old_vx, float old_vy, float old_vz) {
    (void)old_vy;
    const int boost = s_rea_jump_boost;
    const float hx = s_rea_jump_hx;
    const float hz = s_rea_jump_hz;
    s_rea_jump_boost = 0;
    s_rea_jump_hx = 0.0f;
    s_rea_jump_hz = 0.0f;
    s_rea_air_jumps_used = 0;

    // #28: mid-air attack program vs grounded MAIN -> skip land cancel.
    if (ReaMod(&Config::rea_air_attack)) {
        if (prog_no == -1 && s_rea_ground_prog == 200) {
            return 0;
        }
        if (prog_no != s_rea_ground_prog && prog_no != 200 && prog_no != 1500) {
            if (s_rea_ground_prog == 200 || s_rea_ground_prog == -1) {
                return 0;
            }
        }
    }

    // #26: jump-boost + horiz^2 > 1.0 -> skip land pose/lock.
    if (ReaMod(&Config::rea_land_momentum) && boost != 0) {
        if (hx * hx + hz * hz > 1.0f) {
            return 0;
        }
        if (old_vx * old_vx + old_vz * old_vz > 1.0f) {
            return 0;
        }
    }
    return 1;
}

int PortReaAirKeepArc(int landed, int prog_no) {
    if (!ReaMod(&Config::rea_air_attack)) {
        return 0;
    }
    if (landed != 0) {
        return 0;
    }
    if (prog_no == 200) {
        return 0;
    }
    return 1;
}

void PortReaAutoEquipBar(CBattleCharaInfo *battle) {
    if (!ReaMod(&Config::rea_auto_equip) || battle == nullptr || battle->active_item == nullptr) {
        return;
    }
    CUserDataManager *udm = GetUserDataMan();
    if (udm == nullptr) {
        return;
    }
    for (int slot = 0; slot < 3; slot++) {
        CGameDataUsed *bar = &battle->active_item[slot];
        if (bar->item_no > 0) {
            continue;
        }
        for (int i = 0; i < 150; i++) {
            CGameDataUsed *inv = udm->GetUsedDataPtr(i);
            if (inv == nullptr || inv->item_no <= 0) {
                continue;
            }
            int on_bar = 0;
            for (int j = 0; j < 3; j++) {
                if (battle->active_item[j].item_no == inv->item_no) {
                    on_bar = 1;
                    break;
                }
            }
            if (on_bar || inv->IsActiveSet() == 0) {
                continue;
            }
            GameDataSwap(bar, inv, 0);
            break;
        }
    }
}

// PORT_PLAN sec4.25 / R5 R6: dungeon climb state + rope-ladder arm.
static int s_rea_climb_state = 0; // 0 idle, 1 climbing
static int s_rea_climb_wallkick_used = 0;
static int s_rea_rope_ladder_armed = 0;

void PortReaRopeLadderArm(int charges) {
    if (!ReaMod(&Config::rea_rope_ladder) || charges <= 0) {
        return;
    }
    s_rea_rope_ladder_armed += charges;
}

static int PortReaClimbCanStart() {
    if (!ReaMod(&Config::rea_climb)) {
        return 0;
    }
    if (GamePad__2.On(PAD_R2) != 0) {
        return 1;
    }
    if (ReaMod(&Config::rea_rope_ladder)) {
        if (s_rea_rope_ladder_armed > 0) {
            return 1;
        }
        if (GamePad__2.On(PAD_L1) != 0) {
            return 1;
        }
    }
    return 0;
}

int PortReaClimbSuppressJump() {
    if (!ReaMod(&Config::rea_climb)) {
        return 0;
    }
    if (s_rea_climb_state == 1) {
        return 1;
    }
    return PortReaClimbCanStart();
}

int PortReaClimbStep(float *move_velocity, int landed) {
    if (move_velocity == nullptr) {
        return 0;
    }
    if (!ReaMod(&Config::rea_climb)) {
        s_rea_climb_state = 0;
        return 0;
    }
    if (landed != 0) {
        s_rea_climb_wallkick_used = 0;
    }

    if (s_rea_climb_state == 1) {
        if (GamePad__2.Down(PAD_SQUARE) != 0 || GamePad__2.Down(PAD_CROSS) != 0) {
            s_rea_climb_state = 0;
            return 1;
        }
        const float vy = PortReaClimbVertical(GamePad__2.GetLYf(), GamePad__2.On(PAD_UP), GamePad__2.On(PAD_DOWN));
        move_velocity[0] = 0.0f;
        move_velocity[2] = 0.0f;
        move_velocity[1] = vy;
        if (landed != 0 && vy <= 0.0f) {
            s_rea_climb_state = 0;
        }
        return 1;
    }

    if (landed != 0 && PortReaClimbCanStart() != 0 && GamePad__2.Down(PAD_SQUARE) != 0) {
        s_rea_climb_state = 1;
        if (s_rea_rope_ladder_armed > 0) {
            s_rea_rope_ladder_armed -= 1;
        }
        move_velocity[0] = 0.0f;
        move_velocity[2] = 0.0f;
        move_velocity[1] = 1.0f;
        return 1;
    }

    if (landed == 0 && s_rea_climb_wallkick_used == 0 && PortReaClimbCanStart() != 0 &&
        GamePad__2.Down(PAD_SQUARE) != 0) {
        move_velocity[1] = 6.0f;
        s_rea_climb_wallkick_used = 1;
        return 1;
    }
    return 0;
}
