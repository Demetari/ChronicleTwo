#include "common.h"
#include "rea_pl.hpp"
#include <algorithm>
#include <cstdlib>
#include "dng_event.hpp"
#include "dng_main.hpp"
#include "log/log.hpp"
#include "mainloop.hpp"
#include "mainloop_port.hpp"
#include "mapselect.hpp"
#include "platform/config.hpp"
#include "rea_backfloor.hpp"
#include "rea_mod.hpp"
#include "rea_roguelike.hpp"
#include "savedata.hpp"
#include "userdata.hpp"
#include "editctrl.hpp"
#include "editmap.hpp"
#include "editparts.hpp"
#include "stubs/editmap.hpp"
#include <cstring>
#include <cmath>
#include <cstdio>
#include "character.hpp"
#include "dataread.hpp"
#include "mglib.hpp"
#include "scene.hpp"
#include "scenesnd.hpp"
#include "scenevillager.hpp"
#include "mapjump.hpp"
#include "rea_pl_gear.hpp"

namespace {
constexpr int kEscapePowder = 0x125; // ITEM_ID_ESCAPE_POWDER
constexpr int kTwoItemChest = 0x80;  // the jester chest flag (ReaBackFloorAdjustChest)

bool g_in_run = false;
bool g_escape_pending = false;
int g_ledger_money = -1;
ReaItemCounts g_ledger_items;
CTreasureBoxManager *g_jester_manager = nullptr;
int g_jester_index = -1;

ReaItemCounts Counts() {
    ReaItemCounts counts;
    auto *save = GetSaveData();
    if (save == nullptr) return counts;
    for (const auto &used : save->user_data.used_data) {
        if (used.used_type != USED_ITEM_TYPE_ITEM || used.item_no <= 0 || used.item_type == ITEM_DATA_KEY_ITEM) continue;
        auto it = std::lower_bound(counts.begin(), counts.end(), std::pair<int, int>{used.item_no, 0},
                                   [](const auto &a, const auto &b) { return a.first < b.first; });
        if (it == counts.end() || it->first != used.item_no) it = counts.insert(it, {used.item_no, 0});
        it->second += std::max<int>(1, used.data.item.num);
    }
    return counts;
}

int Take(int item_no, int lose) {
    int taken = 0;
    auto *save = GetSaveData();
    if (save == nullptr) return 0;
    for (auto &used : save->user_data.used_data) {
        if (lose <= 0) break;
        if (used.used_type != USED_ITEM_TYPE_ITEM || used.item_no != item_no || used.item_type == ITEM_DATA_KEY_ITEM) continue;
        const int have = std::max<int>(1, used.data.item.num);
        const int take = std::min(have, lose);
        lose -= take;
        taken += take;
        if (take >= have) used.Init(); else used.data.item.num = static_cast<s16>(have - take);
    }
    return taken;
}

int Owned(int item_no) {
    for (auto [no, n] : Counts()) if (no == item_no) return n;
    return 0;
}
} // namespace

// ---- PL-0.0.0.11: Lightning follower (DRAFT - pending Rick/Lorekeeper) ----
// DC2 has no pet slot, so Lightning is our own follower: five expression models (pl_orig_lightning pack,
// chara/lightning_<expr>) load into spare scene slots on the town/dungeon main scene, one is shown at a time,
// and the code trails it behind Plunder with a float bob and squash (clip curves from lightning.gltf, sampled here).
namespace {
int kLtSlotTop = 0x68; // town: spare slot past EDIT_CHARA_SLOT_OTHER_END; dungeon: top DNG event slots (drawn by DngMain)
constexpr int kLtTexBlock = 0xA9;
constexpr const char *kLtExpr[] = {"neutral", "happy", "hurt", "sleepy", "charged"};
constexpr int kLtCount = 5;
enum { LT_NEUTRAL, LT_HAPPY, LT_HURT, LT_SLEEPY, LT_CHARGED };
alignas(64) u_long128 g_lt_buf[0x30000];
mgCMemory g_lt_mem;
bool g_lt_ready = false, g_lt_failed = false;
int g_lt_wait = 0, g_lt_shown = -1, g_lt_still = 0, g_lt_hurt = 0, g_lt_last_hp = -1, g_lt_frame = 0;
float g_lt_pos[4] = {0, 0, 0, 1};
CScene *g_lt_scene = nullptr;

float LtEnvF(const char *name, float def) { const char *v = std::getenv(name); return v ? static_cast<float>(std::atof(v)) : def; }
bool LtOn() { static const bool off = [] { const char *v = std::getenv("PL_LIGHTNING"); return v && v[0] == '0'; }(); return !off; }

void LtLoad(CScene *scene) {
    g_lt_ready = false;
    g_lt_scene = scene;
    kLtSlotTop = PortLoopNo == LOOP_DUNGEON ? DNG_CHARA_SLOT_EVENT + DNG_CHARA_EVENT_NUM - kLtCount : 0x68;
    for (int i = 0; i < kLtCount; i++) if (scene->IsActive(SCENE_DATA_CHARA, kLtSlotTop + i)) { g_lt_failed = true; CT_LOG_INFO(Gfx, "pl: lightning: slot {} busy, follower off on this map", kLtSlotTop + i); return; }
    if (scene->chara_num < kLtSlotTop + kLtCount || scene->read_buff == nullptr) { g_lt_failed = true; return; }
    g_lt_mem.stSetBuffer(g_lt_buf, static_cast<int>(sizeof(g_lt_buf) / sizeof(g_lt_buf[0])));
    mgTexManager.DeleteBlock(kLtTexBlock);
    int loaded = 0;
    for (int i = 0; i < kLtCount; i++) {
        char path[64];
        std::snprintf(path, sizeof(path), "chara/lightning_%s.gltf", kLtExpr[i]);
        if (const char *tp = std::getenv("PL_LT_TESTPATH")) std::snprintf(path, sizeof(path), "%s", tp);
        scene->DeleteChara(kLtSlotTop + i);
        if (LoadFile2(path, scene->read_buff, nullptr, 0) == 0) { CT_LOG_INFO(Gfx, "pl: lightning: {} missing", path); continue; }
        if (scene->LoadChara(kLtSlotTop + i, reinterpret_cast<unsigned int *>(scene->read_buff), nullptr, &g_lt_mem, &g_lt_mem, &g_lt_mem, kLtTexBlock, 0) < 0) continue;
        scene->SetActive(SCENE_DATA_CHARA, kLtSlotTop + i);
        scene->SetStatus(SCENE_DATA_CHARA, kLtSlotTop + i, SCENE_CHARA_HIDE);
        loaded++;
    }
    g_lt_ready = loaded > 0;
    g_lt_failed = !g_lt_ready;
    g_lt_shown = -1;
    g_lt_pos[3] = 0; // re-seed the position from the player
    CT_LOG_INFO(Gfx, "pl: lightning follower loaded {} expressions (used {} KB)", loaded, g_lt_mem.stGetUsed() * 16 / 1024);
}

void LtShow(CScene *scene, int expr) {
    if (expr == g_lt_shown) return;
    if (scene->GetCharacter(kLtSlotTop + expr) == nullptr) expr = LT_NEUTRAL;
    for (int i = 0; i < kLtCount; i++) {
        if (i == expr) scene->ResetStatus(SCENE_DATA_CHARA, kLtSlotTop + i, SCENE_CHARA_HIDE);
        else scene->SetStatus(SCENE_DATA_CHARA, kLtSlotTop + i, SCENE_CHARA_HIDE);
    }
    g_lt_shown = expr;
}

void LtTick() {
    if (!LtOn() || (PortLoopNo != LOOP_EDIT && PortLoopNo != LOOP_DUNGEON)) return;
    CScene *scene = GetMainScene();
    if (scene == nullptr || scene->player_chara < 0) return;
    CCharacter2 *player = scene->GetCharacter(scene->player_chara);
    if (player == nullptr) return;
    if (scene != g_lt_scene) { g_lt_ready = false; g_lt_failed = false; g_lt_scene = scene; g_lt_wait = 0; }
    if (!g_lt_ready) {
        if (g_lt_failed || ++g_lt_wait < 20) return;
        LtLoad(scene);
        if (!g_lt_ready) return;
    }
    g_lt_frame++;
    float p[4];
    player->GetPosition(p);
    const float dist_back = LtEnvF("PL_LT_BACK", 4.0f), side = LtEnvF("PL_LT_SIDE", 16.0f), dy = LtEnvF("PL_LT_DY", 8.0f);
    float prot[4] = {0, 0, 0, 0};
    player->GetRotation(prot);
    const float fx = std::sin(prot[1]), fz = std::cos(prot[1]);
    const float tx = p[0] - fx * dist_back + fz * side, tz = p[2] - fz * dist_back - fx * side;
    if (g_lt_pos[3] == 0) { g_lt_pos[0] = tx; g_lt_pos[1] = p[1]; g_lt_pos[2] = tz; g_lt_pos[3] = 1; }
    float dx = tx - g_lt_pos[0], dz = tz - g_lt_pos[2];
    float d = std::sqrt(dx * dx + dz * dz);
    bool moving = false;
    if (d > 200.0f) { g_lt_pos[0] = tx; g_lt_pos[2] = tz; d = 0; }
    if (d > 1.0f) {
        const float k = d > 60.0f ? 0.25f : 0.12f; // catchup dash when far
        g_lt_pos[0] += dx * k;
        g_lt_pos[2] += dz * k;
        moving = d * k > 0.3f;
    }
    if (!moving) { dx = fx; dz = fz; }    g_lt_pos[1] += (p[1] - g_lt_pos[1]) * 0.2f;
    // hurt / idle expressions
    CBattleCharaInfo *info = PortLoopNo == LOOP_DUNGEON ? GetBattleCharaInfo() : nullptr;
    const int hp = info ? info->GetNowHp_i() : -1;
    if (hp >= 0 && g_lt_last_hp >= 0 && hp < g_lt_last_hp) g_lt_hurt = 40;
    g_lt_last_hp = hp;
    g_lt_still = moving ? 0 : g_lt_still + 1;
    int expr = LT_NEUTRAL;
    if (g_lt_hurt > 0) { g_lt_hurt--; expr = LT_HURT; }
    else if (!moving && g_lt_still > 30 * 60) expr = LT_SLEEPY;
    else if (!moving && g_lt_still > 30) expr = LT_HAPPY;
    LtShow(scene, expr);
    // clip curves: idle = 2 s float bob, follow = 0.67 s trot bounce, hurt = 0.33 s shake
    const float t = static_cast<float>(g_lt_frame) / 30.0f;
    float bob, sq;
    if (expr == LT_HURT) { bob = 0.6f * std::sin(t * 19.0f); sq = 0.9f; }
    else if (moving) { bob = 2.2f * std::fabs(std::sin(t * 3.14159f / 0.67f)); sq = 1.0f + 0.08f * std::cos(t * 6.2832f / 0.67f); }
    else { bob = 1.5f * std::sin(t * 3.14159f); sq = 1.0f + 0.03f * std::sin(t * 3.14159f); }
    CCharacter2 *lt = scene->GetCharacter(kLtSlotTop + g_lt_shown);
    if (lt == nullptr) return;
    float pos[4] = {g_lt_pos[0], g_lt_pos[1] + dy - bob * (dy < 0 ? 1.0f : -1.0f), g_lt_pos[2], 1.0f};
    lt->SetPosition(pos);
    float rot[4] = {0, std::atan2(dx, dz), 0, 0};
    lt->SetRotation(rot);
    const float bs = LtEnvF("PL_LT_SCALE", 5.0f);
    float scl[4] = {bs / sq, bs * sq, bs / sq, 1};
    lt->SetScale(scl);
    if (g_lt_frame % 120 == 60) CT_LOG_INFO(Gfx, "pl: lightning at {:.1f},{:.1f},{:.1f} player {:.1f},{:.1f},{:.1f} slot {} draw {} texb {} status {:x} cd {}", pos[0], pos[1], pos[2], p[0], p[1], p[2], kLtSlotTop + g_lt_shown, scene->CheckDrawChara(kLtSlotTop + g_lt_shown), scene->GetCharaTexb(kLtSlotTop + g_lt_shown), scene->GetStatus(SCENE_DATA_CHARA, kLtSlotTop + g_lt_shown), lt->CheckDraw());
}
} // namespace

bool ReaPlEscapeAllowed(bool gate_on, bool in_run, bool on_field, int escape_powders) {
    return gate_on && in_run && on_field && escape_powders > 0;
}

bool ReaPlIsJesterChest(int flags, int back_floor_depth) { return back_floor_depth > 0 && (flags & kTwoItemChest) != 0; }

bool ReaPlDodge() { return ReaMod(&Config::rea_pl_dodge); }

float ReaPlDodgeFacing(float yaw, float stick_x, float stick_y, float camera_angle, bool locked_on) {
    if (locked_on || stick_x * stick_x + stick_y * stick_y < kReaPlDodgeDeadzone * kReaPlDodgeDeadzone) return yaw;
    // Camera-relative stick direction, the same conversion as HumanMoveIF.
    const float move_x = stick_x * std::cos(camera_angle) + stick_y * std::sin(camera_angle);
    const float move_z = -stick_x * std::sin(camera_angle) + stick_y * std::cos(camera_angle);
    const float pi = 3.14159265358979f;
    return std::remainder(std::atan2(move_x, move_z) + pi, 2.0f * pi); // face away: the backflip carries him along it
}

void ReaPlBeforeLoopInit(int loop_no) {
    if (loop_no == LOOP_DUNGEON && !g_in_run) {
        g_in_run = true;
        g_escape_pending = false;
        if (auto *save = GetSaveData(); save != nullptr) {
            g_ledger_money = save->user_data.money;
            g_ledger_items = Counts();
        }
    } else if (loop_no != LOOP_DUNGEON && loop_no != LOOP_MENU) {
        g_in_run = false;
        g_escape_pending = false;
        g_jester_index = -1;
    }
}

bool ReaPlDeathEscape(CBattleCharaInfo *) {
    if (g_escape_pending) return true;
    if (!ReaPlEscapeAllowed(ReaMod(&Config::rea_pl_death_escape), g_in_run, DngStatus.mode == DNG_STATUS_FIELD, Owned(kEscapePowder))) {
        return false;
    }
    Take(kEscapePowder, 1);
    auto *save = GetSaveData();
    int money_loss = 0, lost = 0;
    if (save != nullptr && g_ledger_money >= 0) {
        money_loss = ReaBackFloorMoneyLoss(g_ledger_money, save->user_data.money);
        save->user_data.money -= money_loss;
        for (auto [item_no, lose] : ReaBackFloorDeathLoss(g_ledger_items, Counts())) lost += Take(item_no, lose);
    }
    g_escape_pending = true;
    CT_LOG_INFO(Dungeon, "pl: fatal hit, Escape Powder used: -{} Gilda, -{} items (half the run's loot)", money_loss, lost);
    return true;
}

void ReaPlChestPlaced(CTreasureBoxManager *manager, int index, int flags) {
    if (ReaPlIsJesterChest(flags, ReaBackFloorDepth())) {
        g_jester_manager = manager;
        g_jester_index = index;
    }
}

// PL_TEST_GEORAMA=N (test hook, env only): once per town scene, builds and places up to N Georama parts in an arc
// behind the player, gives each house part a villager (PL_TEST_GEORAMA_NPC = first villager id, default 1), unlocks
// all parts and joins Monica so the story companion is in the party. Use with --jump georama:0 (town 0).
static void PlTestGeorama() {
    static const int n = [] { const char *v = std::getenv("PL_TEST_GEORAMA"); return v ? std::atoi(v) : 0; }();
    static const int npc0 = [] { const char *v = std::getenv("PL_TEST_GEORAMA_NPC"); return v ? std::atoi(v) : 1; }();
    static CScene *done = nullptr;
    static int wait = 0;
    if (n <= 0 || PortLoopNo != LOOP_EDIT) return;
    CScene *scene = GetMainScene();
    if (scene == nullptr || scene == done || scene->player_chara < 0) return;
    if (++wait < 30) return;
    done = scene;
    wait = 0;
    CMap *map = scene->GetMap(scene->active_map);
    if (map == nullptr || std::strcmp(map->Iam(), "CEditMap") != 0) { CT_LOG_INFO(Gfx, "pl: PL_TEST_GEORAMA: not an edit map"); return; }
    auto *em = static_cast<CEditMap *>(map);
    if (auto *man = GetUserDataMan()) { man->JoinPartyMember(USER_CHARA_MONICA); man->EnableCharaChange(USER_CHARA_MONICA); }
    for (int index = 0; index < 999; ++index) GetSaveData()->SetBuildPartsNum(index, 30);
    CCharacter2 *player = scene->GetCharacter(scene->player_chara);
    float p[4] = {0, 0, 0, 1}, prot[4] = {0, 0, 0, 0};
    if (player) { player->GetPosition(p); player->GetRotation(prot); }
    static const float dist = LtEnvF("PL_TEST_GEORAMA_DIST", 220.0f);
    int placed = 0, houses = 0;
    CT_LOG_INFO(Gfx, "pl: PL_TEST_GEORAMA: {} part infos, player {:.0f},{:.0f},{:.0f} rot {:.2f}", em->info_mngr.parts_info_num, p[0], p[1], p[2], prot[1]);
    for (int i = 0; i < em->info_mngr.parts_info_num && placed < n; ++i) {
        CEditPartsInfo *info = em->info_mngr.GetePartsInfo(i);
        if (info == nullptr || info->edit_name == nullptr || info->parts_name == nullptr || info->id <= 0) continue;
        if ((info->attr & EDIT_PARTS_ATR_GROUND) == EDIT_PARTS_ATR_GROUND) continue;
        if ((info->attr & (EDIT_PARTS_ATR_RIVER | EDIT_PARTS_ATR_WALL | EDIT_PARTS_ATR_NO_PREVIEW)) != 0) continue;
        const int type = info->GetPartsType();
        if (type == EDIT_PARTS_TYPE_FENCE || type == EDIT_PARTS_TYPE_RIVER) continue;
        const int no = em->BuildEditParts(info->edit_name);
        if (no < 0) { CT_LOG_INFO(Gfx, "pl: PL_TEST_GEORAMA: build failed id {}", info->id); continue; }
        static const bool front = [] { const char *v = std::getenv("PL_TEST_GEORAMA_FRONT"); return v && v[0] == '1'; }();
        const float ang = prot[1] + (front ? 0.0f : 3.14159f) + (static_cast<float>(placed) - static_cast<float>(n - 1) * 0.5f) * 0.5f;
        float pos[4] = {p[0] + std::sin(ang) * dist, p[1], p[2] + std::cos(ang) * dist, 1.0f};
        float rot[4] = {0.0f, ang + 3.14159f, 0.0f, 0.0f};
        CEditParts *part = em->PlaceEditParts(no, nullptr, pos, rot, nullptr);
        if (part == nullptr) { CT_LOG_INFO(Gfx, "pl: PL_TEST_GEORAMA: place failed id {}", info->id); continue; }
        part->state = EDIT_PARTS_STATE_PLACED;
        const bool house = type == 1 || info->cpoint[0] == EDIT_CULTURE_KIND_MAIN;
        if (house) {
            if (part->house == nullptr) part->house = PortEditHouse(*em, houses);
            if (part->house != nullptr) { part->house->active = 1; part->house->npc_no[0] = npc0 + houses; ++houses; }
        }
        ++placed;
        CT_LOG_INFO(Gfx, "pl: PL_TEST_GEORAMA placed id {} type {} house {} at {:.0f},{:.0f},{:.0f}", info->id, type, house ? npc0 + houses - 1 : 0, pos[0], pos[1], pos[2]);
    }
    CT_LOG_INFO(Gfx, "pl: PL_TEST_GEORAMA: placed {} parts, {} houses", placed, houses);
    if (houses > 0) scene->LoadVillager(GetMainMapNo(), 0x4E); // villagers loaded at edit init, before these houses
}

void ReaPlResidentSpot(const float house[4], float yaw, int k, float dist, float out[4]) {
    const float a = yaw + (static_cast<float>(k) - 0.5f) * 0.6f;
    out[0] = house[0] + std::sin(a) * dist;
    out[1] = house[1];
    out[2] = house[2] + std::cos(a) * dist;
    out[3] = a + 3.14159f; // face back toward the house
}

int ReaPlHouseResidents(int *ids, float (*pos)[4], int max) {
    static const bool off = [] { const char *v = std::getenv("PL_HOUSE_VILLAGERS"); return v && v[0] == '0'; }();
    static const float dist = LtEnvF("PL_HOUSE_VILLAGER_DIST", 70.0f);
    if (off) return 0;
    CScene *scene = GetMainScene();
    if (scene == nullptr) return 0;
    CMap *map = scene->GetMap(scene->active_map);
    if (map == nullptr || std::strcmp(map->Iam(), "CEditMap") != 0) return 0;
    auto *em = static_cast<CEditMap *>(map);
    if (em->edit_parts == nullptr) return 0;
    int n = 0;
    for (int i = 0; i < em->edit_parts_max && n < max; ++i) {
        CEditParts &part = em->edit_parts[i];
        if (part.state != EDIT_PARTS_STATE_PLACED || part.house == nullptr || part.house->active == 0) continue;
        float hp[4] = {0, 0, 0, 1};
        part.GetPosition(hp);
        float m[4][4] = {};
        part.GetMatrix(m);
        const float yaw = (m[2][0] == 0.0f && m[2][2] == 0.0f) ? 0.0f : std::atan2(m[2][0], m[2][2]); // part's local +Z (front)
        for (int k = 0; k < EDIT_HOUSE_NPC_MAX && n < max; ++k) {
            if (part.house->npc_no[k] <= 0) continue;
            ids[n] = part.house->npc_no[k];
            ReaPlResidentSpot(hp, yaw, k, dist, pos[n]);
            ++n;
        }
    }
    if (n > 0) CT_LOG_INFO(Gfx, "pl: house villagers: {} residents", n);
    return n;
}

void ReaPlTick() {
    PlTestGeorama();
    ReaPlGearTick();
    LtTick();
    if (g_jester_index >= 0 && g_jester_manager != nullptr && g_jester_index < TREASURE_BOX_MAX) {
        static const bool pl_test_open = [] { const char *v = std::getenv("PL_TEST_OPEN_JESTER"); return v != nullptr && v[0] == '1'; }();
        const bool forced = pl_test_open && DngStatus.mode == DNG_STATUS_FIELD;
        if (forced) {
            CT_LOG_INFO(Dungeon, "pl: PL_TEST_OPEN_JESTER: treating jester chest {} as opened (test hook)", g_jester_index);
        }
        if (forced || g_jester_manager->box[g_jester_index].state != TREASURE_BOX_STATE_UNOPENED) {
            g_jester_index = -1;
            if (ReaMod(&Config::rea_pl_jester_boost)) {
                CT_LOG_INFO(Dungeon, "pl: jester chest opened: boost pick");
                ReaRoguelikeOnLevelUp("jester chest");
            }
        }
    }
    if (g_escape_pending && PortLoopNo == LOOP_DUNGEON && DngStatus.mode == DNG_STATUS_FIELD) {
        g_escape_pending = false;
        static char names[7][8] = {"d01e01", "s02", "g02", "g03", "g04", "d06e01", "m05"};
        const int dungeon = std::clamp<int>(DngStatus.dungeon_no, 0, 6);
        INIT_LOOP_ARG arg;
        arg.map_no = SearchMapNo(names[dungeon]);
        arg.event_no = 100;
        NextLoop(LOOP_EDIT, arg);
        DngStatus.mode = DNG_STATUS_EXIT;
    }
}
// Town draws only the player and EDIT_CHARA_SLOT_OTHER..END, so Lightning's slots are stepped and drawn here as well.
namespace {
bool LtTownSlots(CScene *scene) { return g_lt_ready && scene == g_lt_scene && PortLoopNo == LOOP_EDIT && g_lt_shown >= 0; }
}

PORT_OVERRIDE void EditStepChara(CScene *scene) {
    scene->StepChara(scene->player_chara);
    for (int slot = EDIT_CHARA_SLOT_OTHER; slot < EDIT_CHARA_SLOT_OTHER_END; slot++) scene->StepChara(slot);
    scene->StepChara(EDIT_CHARA_SLOT_EXTRA);
    scene->StepChara(EDIT_CHARA_SLOT_EXTRA + 1);
    scene->StepChara(EDIT_CHARA_SLOT_EXTRA + 2);
    scene->StepChara(EDIT_CHARA_SLOT_EXTRA + 3);
    if (LtTownSlots(scene)) scene->StepChara(kLtSlotTop + g_lt_shown);
}

PORT_OVERRIDE void EditDrawShadowChara(CScene *scene) {
    scene->DrawCharaShadow(scene->player_chara);
    for (int slot = EDIT_CHARA_SLOT_OTHER; slot < EDIT_CHARA_SLOT_OTHER_END; slot++) scene->DrawCharaShadow(slot);
    if (LtTownSlots(scene)) scene->DrawCharaShadow(kLtSlotTop + g_lt_shown);
}

PORT_OVERRIDE void EditDrawChara(CScene *scene) {
    scene->DrawChara(scene->player_chara, 0);
    for (int slot = EDIT_CHARA_SLOT_OTHER; slot < EDIT_CHARA_SLOT_OTHER_END; slot++) {
        if (scene->GetType(SCENE_DATA_CHARA, slot) != SCENE_CHARA_TYPE_EFFECT) scene->DrawChara(slot, 1);
    }
    if (LtTownSlots(scene)) scene->DrawChara(kLtSlotTop + g_lt_shown, 1);
}