#include "common.h"

#include "rea_respawn.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <vector>

#include "dng_event.hpp"
#include "dng_event_port.hpp"
#include "dng_main.hpp"
#include "effscript.hpp"
#include "log/log.hpp"
#include "mainloop_port.hpp"
#include "mg_math.hpp"
#include "monster.hpp"
#include "monster_memory.hpp"
#include "rea_mod.hpp"
#include "rea_lost_rescue.hpp"

namespace {

struct SlotState {
    const CActiveMonster *monster = nullptr;
    bool                  live = false;
    bool                  respawned = false;
    int                   refer = -1;
    int                   idle = 0; // frames left pinned in place (spawn grace mid-floor)
    float                 pos[4] = {};
};

std::array<SlotState, MONSTER_ACTIVE_MAX> g_slots;
std::vector<int>                          g_native_ids;
int  g_ticks_since_load = 0;
int  g_ticks_since_wave = 0;
int  g_floor_respawns = 0;
int  g_floor_kills = 0;
bool g_floor_ready = false;

bool Alive(const CActiveMonster *monster) { return monster != nullptr && monster->state == ACTIVE_MONSTER_LIVE; }

int Roll(int limit) { return limit <= 0 ? 0 : std::rand() % limit; }

bool Skippable(int id) {
    if (id < 0 || (id >= MONSTER_ID_MIMIC_FIRST && id <= MONSTER_ID_MIMIC_LAST)) {
        return true;
    }
    BASE_MONSTER_TBL *tbl = ActiveMonster ? ActiveMonster->GetReferPtr2(id) : nullptr;
    return tbl == nullptr || tbl->boss != 0;
}

int SlotOf(const CActiveMonster *monster) {
    for (int i = 0; i < PortMonsterActiveLimit() && i < MONSTER_ACTIVE_MAX; ++i) {
        if (ActiveMonster->active[i] == monster) {
            return i;
        }
    }
    return -1;
}

CActiveMonster *Place(int refer, float *pos) {
    float           dir[4] = {0.0f, static_cast<float>(Roll(628)) / 100.0f, 0.0f, 0.0f};
    CActiveMonster *monster = ActiveMonster->SetActiveMonster(refer, pos, dir, -1);
    if (monster == nullptr) {
        return nullptr;
    }
    const int slot = SlotOf(monster);
    if (slot >= 0) {
        auto &state = g_slots[slot];
        state = {};
        state.monster = monster;
        state.live = true;
        state.respawned = true;
        state.refer = refer;
    }
    // PORT_PLAN #17: wave respawns get the 1 s piyori daze (PS2 0.0.0.20 / 23b).
    if (ReaSpawnDaze() && (monster->attrib & MONSTER_ATTRIB_NO_DAMAGE) == 0) {
        monster->req_prog = MONSTER_PROG_PIYORI;
        monster->piyori_time = kReaSpawnDazeFrames;
    }
    return monster;
}

bool FindSpawnPoint(float *pos, const float *player) {
    // PORT_PLAN #43: never fall back to the player position (PS2 respawn-v4 magnetized bug).
    const bool reloc = ReaMod(&Config::rea_relocator);
    for (int attempt = 0; attempt < 24; ++attempt) {
        if (SearchMapFlatPosition(pos, &AutoMapGen) == 0) {
            continue;
        }
        pos[3] = 1.0f;
        float p[4] = {player[0], player[1], player[2], 1.0f};
        const float dist = mgDistVector(p, pos);
        const float dy = pos[1] - player[1];
        if (ReaRespawnPointOk(dist, dy, reloc) && CheckObjectPutArea(pos) != 0) {
            return true;
        }
    }
    return false;
}

void Wave() {
    if (MainChara__2 == nullptr || BattleAreaScene == nullptr || BattleAreaScene->boss_map != 0) {
        return;
    }
    if (g_native_ids.empty()) {
        return;
    }
    int alive = 0;
    for (int i = 0; i < PortMonsterActiveLimit() && i < MONSTER_ACTIVE_MAX; ++i) {
        alive += Alive(ActiveMonster->active[i]) ? 1 : 0;
    }
    const int cap = std::min(kReaRespawnSlotCap, PortMonsterActiveLimit());
    const bool no_cap = ReaMod(&Config::rea_no_kill_cap);
    int        count = ReaRespawnWaveSize(g_ticks_since_load, g_ticks_since_wave, alive, cap, g_floor_respawns, 1 + Roll(4),
                                   g_floor_kills, no_cap);
    if (count <= 0) {
        return;
    }
    g_ticks_since_wave = 0;
    float player[4];
    MainChara__2->GetPosition(player);
    int placed = 0;
    for (int n = 0; n < count; ++n) {
        const int id = g_native_ids[Roll(static_cast<int>(g_native_ids.size()))];
        const int refer = ActiveMonster->SearchBaseIndex(id);
        float     pos[4];
        if (refer < 0 || !FindSpawnPoint(pos, player)) {
            continue;
        }
        placed += Place(refer, pos) ? 1 : 0;
    }
    if (placed > 0) {
        DngMainScene->battle_area.battle_clear = false;
    }
    g_floor_respawns += placed;
    CT_LOG_INFO(Dungeon, "rea: respawn wave placed {} (native pool, floor total {}, kills {})", placed, g_floor_respawns,
                g_floor_kills);
}

} // namespace

bool ReaEffectBaseValid(const void *base, int base_no, const unsigned char *stack, int stack_used_qw, int def_count) {
    if (base == nullptr || stack == nullptr || base_no < 0 || base_no >= def_count) {
        return false;
    }
    const auto *p = static_cast<const unsigned char *>(base);
    return p >= stack && p < stack + static_cast<size_t>(stack_used_qw) * 16;
}

int ReaPurgeStaleEffectBases() {
    if (FxScriptMan == nullptr || DngMainScene == nullptr) {
        return 0;
    }
    mgCMemory *memory = DngMainScene->GetStack(3);
    if (memory == nullptr) {
        return 0;
    }
    int dropped = 0;
    for (int i = 0; i < EFF_SPT_BASE_MAX; ++i) {
        EFF_SPT_BASE *base = FxScriptMan->base[i];
        if (base == nullptr) {
            continue;
        }
        const bool inside = ReaEffectBaseValid(base, 0, memory->stack_bytes, memory->stack_used, 1);
        if (inside ? ReaEffectBaseValid(base, base->base_no, memory->stack_bytes, memory->stack_used,
                                        EFF_SPT_BASE_DEF_NUM)
                   : base->level != 3) {
            continue;
        }
        CT_LOG_WARN(Dungeon, "rea: dropped stale effect base slot {} (base_no {})", i, base->base_no);
        FxScriptMan->base[i] = nullptr;
        ++dropped;
    }
    return dropped;
}

void ReaRespawnFloorLoaded() {
    ReaLostRescueFloorReset();
    g_slots.fill({});
    g_native_ids.clear();
    g_ticks_since_load = 0;
    g_ticks_since_wave = 0;
    g_floor_respawns = 0;
    g_floor_kills = 0;
    g_floor_ready = true;
    if (ActiveMonster == nullptr) {
        return;
    }
    const auto &locate = ActiveMonster->locate;
    for (int i = 0; i < locate.num; ++i) {
        const int id = locate.monster_id[i];
        if (!Skippable(id) && ActiveMonster->SearchBaseIndex(id) >= 0) {
            g_native_ids.push_back(id);
        }
    }
}

void ReaRespawnTick() {
    if (!g_floor_ready || ActiveMonster == nullptr || !PortDungeonFieldControl()) {
        return;
    }
    ++g_ticks_since_load;
    ++g_ticks_since_wave;
    for (int i = 0; i < PortMonsterActiveLimit() && i < MONSTER_ACTIVE_MAX; ++i) {
        CActiveMonster *monster = ActiveMonster->active[i];
        auto           &state = g_slots[i];
        if (Alive(monster)) {
            if (!state.live || state.monster != monster) {
                state = {};
                state.monster = monster;
                state.live = true;
                state.refer = -1;
                if (ReaSpawnDaze()) {
                    if (g_ticks_since_load <= 2) {
                        // Floor's own population: 1 s spawn daze.
                        if ((monster->attrib & MONSTER_ATTRIB_NO_DAMAGE) == 0) {
                            monster->req_prog = MONSTER_PROG_PIYORI;
                            monster->piyori_time = kReaSpawnDazeFrames;
                        }
                    } else {
                        // Mid-floor spawn (mimic/chest/script): no stun, short idle pin.
                        monster->GetPosition(state.pos);
                        state.idle = kReaSpawnIdleFrames;
                    }
                }
            }
            if (state.idle > 0) {
                --state.idle;
                monster->SetPosition(state.pos);
            }
            continue;
        }
        if (state.live) {
            state = {};
            ++g_floor_kills;
        }
    }
    if (ReaMod(&Config::rea_respawns)) {
        Wave();
    }
    ReaLostRescueTick();
}

int ReaRespawnWaveSize(int ticks_since_load, int ticks_since_wave, int alive, int slot_cap, int floor_total, int want,
                       int floor_kills, bool no_kill_cap) {
    if (!no_kill_cap && floor_kills >= kReaRespawnKillCap) {
        return 0;
    }
    if (ticks_since_load < kReaRespawnGraceTicks || ticks_since_wave < kReaRespawnIntervalTicks) {
        return 0;
    }
    const int room = std::min(slot_cap - alive, kReaRespawnFloorTotal - floor_total);
    return room <= 0 ? 0 : std::min(room, want);
}

bool ReaRespawnPointOk(float dist, float dy, bool relocator) {
    const float min_d = relocator ? kReaRelocatorMinDistance : kReaRespawnMinDistance;
    if (dist < min_d) {
        return false;
    }
    if (relocator && std::fabs(dy) > kReaRelocatorFallGap) {
        return false;
    }
    return true;
}

float ReaDropGroundY(float enemy_y, float player_y) {
    return enemy_y < player_y - 150.0f ? player_y : enemy_y;
}

bool ReaDropNeedsRescue(float y, float ground_y, int fall_time) {
    return y < ground_y - 40.0f || fall_time <= 2;
}


bool ReaSpawnDaze() { return ReaMod(&Config::rea_spawn_daze); }
