#include "common.h"

#include "gamedata.hpp"
#include "mainloop.hpp"
#include "rea_mod.hpp"
#include "userdata.hpp"

// game.rea_auto_equip (PC port 0.0.0.37, from rea-mods 777caa22; PS2 ISO mod 0.0.0.20): while the player walks,
// each empty slot of the active item bar takes the first bag item that can go on the bar and is not there already.
void ReaAutoEquipBar() {
    if (!ReaMod(&Config::rea_auto_equip)) {
        return;
    }
    CBattleCharaInfo *battle = GetBattleCharaInfo();
    CUserDataManager *udm = GetUserDataMan();
    if (battle == nullptr || battle->active_item == nullptr || udm == nullptr) {
        return;
    }
    for (int slot = 0; slot < 3; slot++) {
        CGameDataUsed *bar = &battle->active_item[slot];
        if (bar->item_no > 0) {
            continue;
        }
        for (int i = 0; i < 150; i++) {
            CGameDataUsed *inv = udm->GetUsedDataPtr(i);
            if (inv == nullptr || inv->item_no <= 0 || inv->IsActiveSet() == 0) {
                continue;
            }
            bool on_bar = false;
            for (int j = 0; j < 3; j++) {
                on_bar |= battle->active_item[j].item_no == inv->item_no;
            }
            if (!on_bar) {
                GameDataSwap(bar, inv, 0);
                break;
            }
        }
    }
}
