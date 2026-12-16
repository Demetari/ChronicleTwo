#include "common.h"

#include <vector>

#include "dataread.hpp"
#include "dng_main.hpp"
#include "menumain.hpp"
#include "mglib.hpp"

#include "gamedata.hpp"
#include "mainloop.hpp"
#include "rea_mod.hpp"
#include "userdata.hpp"

namespace {
// 0.0.0.37 QA: the bar's icons are copied from textures/img/allitem.json only when a floor loads (dng_main), so items that
// auto-equip put on the bar showed a count but no picture. Load the sheet into the same transient block the floor
// load uses and copy the bar's icons again, as CopyActiveItemAndWeapon does when the menu closes.
void RefreshBarIcons() {
    char path[] = "textures/img/allitem.json";
    int  size = 0;
    if (DngUserData == nullptr || !LoadFile2(path, nullptr, &size, LOAD_FILE_SIZE) || size <= 0) {
        return;
    }
    // LoadFile2 zeroes the rest of the last 2048-byte sector, so the buffer holds whole sectors.
    constexpr std::size_t         kSector = 2048;
    static std::vector<u_long128> buffer;
    buffer.assign((static_cast<std::size_t>(size) + kSector - 1) / kSector * kSector / sizeof(u_long128), u_long128{});
    if (!LoadFile2(path, buffer.data(), &size, LOAD_FILE_READ)) {
        return;
    }
    mgTexManager.EnterIMGFile(reinterpret_cast<u8 *>(buffer.data()), 0x50, nullptr, nullptr);
    CopyActiveItemAndWeapon(DngUserData->active_chr_no, -1);
    mgTexManager.DeleteBlock(0x50);
}
} // namespace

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
    bool changed = false;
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
                changed = true;
                break;
            }
        }
    }
    if (changed) {
        RefreshBarIcons();
    }
}
