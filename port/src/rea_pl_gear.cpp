#include "common.h"

#include "rea_pl_gear.hpp"

#include <algorithm>
#include <cstdlib>

#include "log/log.hpp"
#include "mainloop.hpp"
#include "mainloop_port.hpp"
#include "savedata.hpp"
#include "userdata.hpp"
#include "vlgr_info.hpp"

// PL-0.0.0.18 gear tiers (DRAFT - pending Rick/Lorekeeper). Plunder starts in worn kit; sturdier and more colourful
// hats, boots and coats (stock DC2 models, new names/armor) unlock with story progress. Armor cuts damage taken.
namespace {
struct GearRow { int item_no, armor, unlock; };
constexpr GearRow kGear[] = {
#include "rea_pl_gear_table.inc"
};
bool GearOn() { static const bool off = [] { const char *v = std::getenv("PL_GEAR"); return v && v[0] == '0'; }(); return !off; }
} // namespace

int ReaPlGearArmorOf(int item_no) {
    for (const auto &g : kGear) if (g.item_no == item_no) return g.armor;
    return 0;
}

int ReaPlGearUnlockOf(int item_no) {
    for (const auto &g : kGear) if (g.item_no == item_no) return g.unlock;
    return -1;
}

int ReaPlGearCount() { return static_cast<int>(sizeof(kGear) / sizeof(kGear[0])); }

float ReaPlGearReduce(float damage, int armor) {
    if (damage <= 0.0f || armor <= 0) return damage;
    return std::max(1.0f, damage * 100.0f / (100.0f + 2.0f * static_cast<float>(armor)));
}

int ReaPlGearArmor(const CBattleCharaInfo *battle) {
    if (battle == nullptr || !GearOn()) return 0;
    int armor = 0;
    for (int slot = CHARA_EQUIP_HEAD; slot <= CHARA_EQUIP_CLOTHES; ++slot) armor += ReaPlGearArmorOf(battle->equip[slot].item_no);
    return armor;
}

bool ReaPlGearUnlocked(int unlock, int progress) {
    if (unlock <= 0) return true;
    const GAME_PROGRESS_INFO *have = GetGameProgressInfo(progress), *need = GetGameProgressInfo(unlock);
    if (have == nullptr || need == nullptr) return progress >= unlock;
    return have->order >= need->order;
}

// Granted-once flags: last 12 bytes of CSaveData::unk_643EC (tail padding): 'PLG1' + 64 bits by item_no - 469.
bool ReaPlGearFlag(unsigned char *blk, int item_no, int set) {
    const int b = item_no - 469;
    if (blk == nullptr || b < 0 || b >= 64) return false;
    if (!(blk[0] == 'P' && blk[1] == 'L' && blk[2] == 'G' && blk[3] == '1')) {
        if (set <= 0) return false;
        blk[0] = 'P'; blk[1] = 'L'; blk[2] = 'G'; blk[3] = '1';
        for (int i = 4; i < 12; ++i) blk[i] = 0;
    }
    unsigned char &byte = blk[4 + b / 8];
    const unsigned char bit = static_cast<unsigned char>(1u << (b % 8));
    if (set > 0) byte |= bit;
    return (byte & bit) != 0;
}

void ReaPlGearTick() {
    static int last_loop = -1;
    const int loop = PortLoopNo;
    if (loop == last_loop) return;
    last_loop = loop;
    if (!GearOn() || loop != LOOP_EDIT) return;
    CSaveData        *save = GetSaveData();
    CUserDataManager *user = GetUserDataMan();
    if (save == nullptr || user == nullptr) return;
    static const bool all = [] { const char *v = std::getenv("PL_TEST_GEAR"); return v && v[0] == '1'; }();
    int granted = 0, best[3] = {0, 0, 0}, best_armor[3] = {0, 0, 0};
    for (const auto &g : kGear) {
        if (g.unlock <= 0 || !(all || ReaPlGearUnlocked(g.unlock, save->game_progress))) continue;
        int slot = -1;
        if (IsItemtypeWhoisEquip(g.item_no, &slot) >= 0 && slot >= CHARA_EQUIP_HEAD && slot <= CHARA_EQUIP_CLOTHES &&
            g.armor > best_armor[slot - CHARA_EQUIP_HEAD]) { best_armor[slot - CHARA_EQUIP_HEAD] = g.armor; best[slot - CHARA_EQUIP_HEAD] = g.item_no; }
        unsigned char *flags = save->unk_643EC + sizeof(save->unk_643EC) - 12;
        if (g.item_no >= 469 && ReaPlGearFlag(flags, g.item_no, 0)) continue; // granted once already (sold stays sold)
        if (GetUserItemHaveNum(g.item_no) > 0 || user->SearchEquip(USER_CHARA_MAX, g.item_no) != nullptr) {
            if (g.item_no >= 469) ReaPlGearFlag(flags, g.item_no, 1);
            continue;
        }
        if (user->GetItem(g.item_no, 1) > 0) { ++granted; if (g.item_no >= 469) ReaPlGearFlag(flags, g.item_no, 1); }
    }
    if (granted > 0) CT_LOG_INFO(Dungeon, "pl: gear: {} new pieces unlocked (progress {})", granted, save->game_progress);
    if (all) for (int b : best) if (b > 0) user->SetChrEquip(USER_CHARA_MAX, b); // PL_TEST_GEAR=1: wear the top tier
}
