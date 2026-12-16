#include "common.h"

#include "rea_death_escape.hpp"

#include "actionchara.hpp"
#include "dng_main.hpp"
#include "gamedata.hpp"
#include "mainloop.hpp"
#include "mapselect.hpp"
#include "menucommon.hpp"
#include "rea_mod.hpp"
#include "snd_mngr.hpp"
#include "userdata.hpp"

namespace {

bool g_pending = false;

CGameDataUsed *FindEscapePowder() {
    CBattleCharaInfo *info = GetBattleCharaInfo();
    if (info == nullptr || info->active_item == nullptr) {
        return nullptr;
    }
    for (int i = 0; i < 3; ++i) {
        CGameDataUsed *slot = &info->active_item[i];
        if (slot->item_no == ITEM_ID_ESCAPE_POWDER && slot->GetNum() > 0) {
            return slot;
        }
    }
    return nullptr;
}

void EscapeToTown() {
    static char *town_maps[7] = {"d01e01", "s02", "g02", "g03", "g04", "d06e01", "m05"};
    INIT_LOOP_ARG arg;
    const int      dno = DngStatus.dungeon_no;
    if (dno >= 0 && dno < 7) {
        arg.map_no = SearchMapNo(town_maps[dno]);
    }
    arg.event_no = 100;
    NextLoop(LOOP_EDIT, arg);
    DngStatus.mode = DNG_STATUS_EXIT;
}

} // namespace

void ReaDeathEscapeClear() { g_pending = false; }

bool ReaDeathEscapePending() { return g_pending; }

bool ReaDeathEscapeTry(CActionChara *chara) {
    if (!ReaMod(&Config::rea_death_escape) || chara == nullptr) {
        return false;
    }
    if (g_pending) {
        return true;
    }
    CGameDataUsed *powder = FindEscapePowder();
    if (powder == nullptr) {
        return false;
    }

    powder->DeleteNum(1);
    MenuSePlay(SYSTEM_SE_DECIDE);

    CBattleCharaInfo *info = GetBattleCharaInfo();
    if (info != nullptr) {
        const int hp = info->GetNowHp_i();
        if (hp < 1) {
            info->AddHp_Point(static_cast<float>(1 - hp), 0.0f);
        }
    }

    // Half-loot bag trim deferred (PS2 death_escape snapshot path); keys still stripped by EXIT cleanup.
    EscapeToTown();
    g_pending = true;
    return true;
}

PORT_OVERRIDE int IsRunDeadEvent(CActionChara *chara) {
    if (ReaDeathEscapePending()) {
        CBattleCharaInfo *info = GetBattleCharaInfo();
        if (info != nullptr && info->GetNowHp_i() < 1) {
            info->AddHp_Point(static_cast<float>(1 - info->GetNowHp_i()), 0.0f);
        }
        return false;
    }

    if (DngStatus.mode != DNG_STATUS_FIELD) {
        return false;
    }

    CBattleCharaInfo *info = GetBattleCharaInfo();
    bool dead = false;
    if (info != nullptr && info->chr_no == USER_CHARA_MONSTER) {
        if (info->GetWhpNowVol(0) <= 0) {
            dead = true;
        }
    }
    if (info != nullptr && info->GetNowHp_i() <= 0) {
        dead = true;
    }
    if (!dead) {
        return false;
    }

    if (ReaDeathEscapeTry(chara)) {
        return false;
    }

    chara->damage_req = ACTION_DAMAGE_REQ_DEAD;
    return true;
}
