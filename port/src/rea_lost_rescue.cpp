#include "common.h"

#include "rea_lost_rescue.hpp"

#include <array>
#include <cmath>
#include <cstring>

#include "dng_event.hpp"
#include "dng_main.hpp"
#include "log/log.hpp"
#include "mainloop_port.hpp"
#include "mg_math.hpp"
#include "monster.hpp"
#include "monster_memory.hpp"
#include "rea_mod.hpp"

namespace {

std::array<u8, MONSTER_ACTIVE_MAX> g_strikes{};
int g_tick = 0;

bool Alive(const CActiveMonster *monster) {
    return monster != nullptr && monster->state == ACTIVE_MONSTER_LIVE;
}

bool IsNanPos(const float *pos) {
    return !std::isfinite(pos[0]) || !std::isfinite(pos[1]) || !std::isfinite(pos[2]);
}

bool CellEmpty(CAutoMapGen *gen, float x, float z) {
    if (gen == nullptr || gen->grid == nullptr || gen->grid_w <= 0 || gen->grid_h <= 0 || gen->cell_w <= 0.0f ||
        gen->cell_d <= 0.0f) {
        return false; // no grid to judge by: never call a monster lost on it
    }
    int cx = 0;
    int cz = 0;
    if (!ReaLostRescueCell(x, z, gen->cell_w, gen->cell_d, gen->grid_w, gen->grid_h, &cx, &cz)) {
        return true;
    }
    const CAutoMapParts &cell = gen->grid[cz * gen->grid_w + cx];
    // Empty / non-navi cell: parts_no -1 or navi -1 (UpdateNaviMap empty).
    return cell.parts_no < 0 || cell.navi < 0;
}

bool IsLost(CActiveMonster *monster, const float *player) {
    float pos[4];
    monster->GetPosition(pos);
    if (IsNanPos(pos)) {
        return true;
    }
    if (pos[1] < player[1] - kReaLostRescueBelow) {
        return true;
    }
    if (AutoMapGen.navi_enable == 0 || AutoMapGen.grid == nullptr) {
        return false;
    }
    return CellEmpty(&AutoMapGen, pos[0], pos[2]);
}

bool FindRescueSpot(float *out, const float *player) {
    for (int attempt = 0; attempt < 8; ++attempt) {
        if (SearchMapFlatPosition(out, &AutoMapGen) == 0) {
            continue;
        }
        out[3] = 1.0f;
        float p[4] = {player[0], player[1], player[2], 1.0f};
        if (mgDistVector(p, out) >= kReaLostRescueMinPlayerDist && CheckObjectPutArea(out) != 0 &&
            !CellEmpty(&AutoMapGen, out[0], out[2])) {
            return true;
        }
    }
    return false; // 0.0.0.37 TEST fix: no good spot this second; try again later rather than drop it on the player
}

} // namespace

bool ReaLostRescueCell(float x, float z, float cell_w, float cell_d, int grid_w, int grid_h, int *cx, int *cz) {
    if (!(cell_w > 0.0f) || !(cell_d > 0.0f) || !std::isfinite(x) || !std::isfinite(z)) {
        return false;
    }
    const float fx = std::floor((x + 0.5f * cell_w) / cell_w);
    const float fz = std::floor((z + 0.5f * cell_d) / cell_d);
    if (fx < 0.0f || fz < 0.0f || fx >= static_cast<float>(grid_w) || fz >= static_cast<float>(grid_h)) {
        return false;
    }
    *cx = static_cast<int>(fx);
    *cz = static_cast<int>(fz);
    return true;
}

void ReaLostRescueFloorReset() {
    g_strikes.fill(0);
    g_tick = 0;
}

void ReaLostRescueTick() {
    if (!ReaMod(&Config::rea_lost_rescue) || ActiveMonster == nullptr || MainChara__2 == nullptr) {
        return;
    }
    if (!PortDungeonFieldControl()) {
        return;
    }
    // Boss / non-navi floors: skip (matches PS2 draft).
    if (BattleAreaScene != nullptr && BattleAreaScene->boss_map != 0) {
        return;
    }
    if (AutoMapGen.navi_enable == 0 || AutoMapGen.grid == nullptr) {
        return;
    }

    ++g_tick;
    if (g_tick % kReaLostRescueInterval != 0) {
        return;
    }

    float player[4];
    MainChara__2->GetPosition(player);

    for (int i = 0; i < PortMonsterActiveLimit() && i < MONSTER_ACTIVE_MAX; ++i) {
        CActiveMonster *monster = ActiveMonster->active[i];
        if (!Alive(monster)) {
            g_strikes[i] = 0;
            continue;
        }
        if (monster->catch_state == ACTION_CATCH_HELD) {
            g_strikes[i] = 0;
            continue;
        }
        // Riding a moving map part: leave alone (PS2 +0x1200 / link_parts).
        if (monster->link_parts != nullptr) {
            g_strikes[i] = 0;
            continue;
        }
        if (!IsLost(monster, player)) {
            g_strikes[i] = 0;
            continue;
        }
        ++g_strikes[i];
        if (g_strikes[i] < kReaLostRescueStrikes) {
            continue;
        }
        float spot[4];
        if (!FindRescueSpot(spot, player)) {
            continue;
        }
        monster->SetPosition(spot);
        monster->UpdatePosition();
        std::memset(monster->velocity, 0, sizeof(monster->velocity));
        g_strikes[i] = 0;
        CT_LOG_INFO(Dungeon, "rea: lost-monster rescue slot {}", i);
    }
}
