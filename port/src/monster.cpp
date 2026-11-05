// nlohmann must precede the game headers, whose macros it would otherwise see.
// clang-format off
#include "platform/native_config.hpp"
// clang-format on

#include "common.h"

#include <algorithm>
#include <bitset>
#include <cstdio>
#include <cstring>
#include <limits>
#include <string>
#include <vector>

#include "character_motion.hpp"
#include "dataread.hpp"
#include "dng_main.hpp"
#include "gamedata.hpp"
#include "log/log.hpp"
#include "mainloop.hpp"
#include "maintex.hpp"
#include "menucommon.hpp"
#include "mg_memory.hpp"
#include "mg_texture.hpp"
#include "mglib.hpp"
#include "monster.hpp"
#include "monster_memory.hpp"
#include "platform/arena.hpp"
#include "platform/config.hpp"
#include "rea_mod.hpp"
#include <cmath>
#include "platform/model_assets.hpp"
#include "snd_mngr.hpp"
#include "sound_port.hpp"
#include "swordeffect.hpp"

namespace {

/**
 *
 * Identifies arena owners whose storage can be resized before a dungeon monster is copied.
 */
bool IsActiveMonsterSlot(const mgCMemory *memory) {
    if (ActiveMonster == nullptr) {
        return false;
    }
    for (const auto &slot : ActiveMonster->memory) {
        if (&slot == memory) {
            return true;
        }
    }
    return false;
}

} // namespace

PORT_OVERRIDE void CActiveMonster::Copy(CActiveMonster &dest, mgCMemory *memory) {
    if (memory != nullptr && memory->stack_used == 0 && IsActiveMonsterSlot(memory)) {
        const auto copy_quadwords = static_cast<std::size_t>(std::max(0, GetCopySize()));
        const auto capacity = copy_quadwords * kArenaHeadroom + kMonsterScriptQuadwords + 4;
        if (capacity > static_cast<std::size_t>(std::numeric_limits<int>::max())) {
            ArenaOverflow(memory->name, std::numeric_limits<int>::max(), memory->stack_size);
        }
        auto *buffer = reinterpret_cast<u_long128 *>(ArenaBlock(memory, capacity * sizeof(u_long128)));
        memory->stSetBuffer(buffer, static_cast<int>(capacity));
    }
    dest = *this;
    if (memory != nullptr) {
        CActionChara::Copy(dest, memory);
    }
}

PORT_OVERRIDE int CMonsterMan::LoadReferMonsterFile(int id, BASE_MONSTER_TBL *table, mgCMemory *memory) {
    const int slot = SearchReferBlock();
    if (slot < 0 || !table || !memory) {
        return false;
    }
    auto             &entry = refer[slot];
    const std::string model_path = "dungeon/monster/" + std::string(table->model) + ".gltf";
    const int         texture_block = slot + MONSTER_TEXB_REFER;
    model_assets::DeleteCharacterTextures(entry.chara, 0, CHARA_IMAGE_MAX - 1);
    mgTexManager.DeleteBlock(texture_block);
    std::strcpy(mgTexManager.name_suffix, "_m");
    // The new monster reuses the slot's storage; its predecessor's actions would point into it.
    for (auto &motion : entry.chara.motion) {
        character_motion::Forget(motion.motion_list);
    }
    entry.chara.Initialize();
    model_assets::CharacterLoadOptions options{.model_memory = memory, .motion_memory = memory, .image_memory = memory, .textures = &mgTexManager, .parent = nullptr, .texture_block = texture_block};
    options.outline = std::strcmp(table->model, "b11a") != 0 && std::strcmp(table->model, "b05a") != 0 && std::strcmp(table->model, "b07a") != 0 && std::strcmp(table->model, "b02a") != 0;
    std::string error;
    const bool  loaded = model_assets::LoadCharacter(entry.chara, model_path, table->model, options, error);
    mgTexManager.name_suffix[0] = 0;
    if (!loaded) {
        CT_LOG_ERROR(Data, "monster: {}", error);
        return false;
    }
    entry.chara.tbl = table;
    const int model_end = memory->stack_used;
    int       sound = -1;
    if (table->sound_no > 0) {
        char path[64];
        std::snprintf(path, sizeof(path), "snd2/mon/en_%03d.sound.json", table->sound_no);
        sound = static_cast<int>(SoundLoadBundlePath(SND_PORT_ENEMY, path, memory));
    }
    entry.chara.sound_info.se_bank = sound;
    for (int index = 0; index < table->sw_effect_num; ++index) {
        entry.chara.sword_effect[index] = new (memory->Alloc(0xC)) CSWordAfterEffect;
        entry.chara.sword_effect[index]->Initialize(memory, 0xC, 8);
        entry.chara.sword_effect[index]->SetTexture(0x4A, TEX_SystemEffectSw, 0, 0x20, 0x40, 0x20);
    }
    entry.chara.load_size += memory->stack_used - model_end;
    std::string script_path = "dungeon/monster/" + std::string(table->script) + ".stb";
    int         size = 0;
    if (!LoadFile2(script_path.data(), nullptr, &size, LOAD_FILE_SIZE) || size <= 0) {
        return false;
    }
    const int sectors = size / 2048 + (size % 2048 != 0);
    entry.script = reinterpret_cast<char *>(memory->stAlloc64(sectors * 128));
    if (!entry.script || !LoadFile2(script_path.data(), entry.script, nullptr, LOAD_FILE_READ)) {
        return false;
    }
    entry.id = id;
    return true;
}

namespace {

/**
 * One monster name of a monster_names document.
 */
struct MonsterName {
    int                        id;   /**< Monster kind the name belongs to. */
    std::optional<std::string> name; /**< CP932 name, or nothing for an unreadable operand. */
};

/**
 * Size of the buffer retail converts a monster name into.
 */
constexpr std::size_t kMonsterNameBuffer = 0x80;

/**
 * Parses a monster_names document.
 */
std::vector<MonsterName> ParseMonsterNames(const native_config::Json &document) {
    using namespace native_config;
    std::vector<MonsterName> names;
    for (const auto &entry : Array(document, "names")) {
        auto name = OptionalText(entry, "name");
        // Retail converts the name into a 0x80-byte buffer; a longer one would overrun it.
        if (name && name->size() >= kMonsterNameBuffer) {
            throw std::runtime_error("monster name is too long");
        }
        names.push_back({.id = Int(entry, "id"), .name = std::move(name)});
    }
    return names;
}

/**
 * Stores one monster name in its monster's table entry, as the NAME tag does.
 */
void ApplyMonsterName(const MonsterName &entry) {
    BASE_MONSTER_TBL *monster = GetMonsterTable(entry.id);
    // Retail reads through a missing string operand; the port skips the entry.
    if (monster == nullptr || !entry.name) {
        return;
    }

    std::string text = *entry.name;
    char        name[kMonsterNameBuffer] = {};
    if (LanguageCode >= LANG_FRENCH && LanguageCode <= LANG_SPANISH) {
        ConvertFontCode(text.data(), name);
    } else {
        std::strcpy(name, text.c_str());
    }

    if (std::strlen(name) > sizeof(monster->name) - 1) {
        return;
    }
    std::strcpy(monster->name, name);
}

} // namespace

namespace {

// Retail's active monster slots, and how many of the nearest monsters show and act.
constexpr int kRetailActiveMonsters = 24;
constexpr int kRetailPriorityLimit = 5;

int active_monsters = kRetailActiveMonsters;

} // namespace

static_assert(static_cast<int>(DNG_CHARA_SLOT_MONSTER_END) <= 128, "monster slots must fit the scene's 128 characters");
static_assert(sizeof(CMonsterLocateInfo) == 8 + sizeof(std::bitset<MONSTER_ACTIVE_MAX>) + 4 * MONSTER_LOCATE_MAX);

int PortMonsterCap() {
    const int cap = static_cast<int>(ConfigGet().monster_cap);
    return std::clamp(cap, kRetailActiveMonsters, static_cast<int>(MONSTER_ACTIVE_MAX));
}

int PortMonsterLatchLimits() {
    const bool more = ConfigGet().more_monsters;
    active_monsters = more ? PortMonsterCap() : kRetailActiveMonsters;
    return more ? active_monsters : kRetailPriorityLimit;
}

void PortMonsterLogPlaced(int requested) {
    int placed = 0;
    for (int slot = 0; slot < MONSTER_ACTIVE_MAX; ++slot) {
        const CActiveMonster *monster = ActiveMonster ? ActiveMonster->active[slot] : nullptr;
        placed += monster != nullptr && monster->state != ACTIVE_MONSTER_NONE;
    }
    CT_LOG_INFO(Data, "monsters: floor placed {} of {} requested, {} slots", placed, requested, active_monsters);
}

float PortMonsterClipScale() {
    float scale = ConfigGet().monster_clip_scale;
    // PS2 ISO mod 0.0.0.20: clip 800->2400 and script SET_CLIP x20->x60 (3x).
    if (ReaMod(&Config::rea_clip_range)) {
        scale *= 3.0f;
    }
    return scale;
}

float PortMonsterClipHysteresis() {
    return ReaMod(&Config::rea_clip_range) ? 400.0f : 30.0f;
}

// game.rea_enemy_stats_25: PS2 gen6 +25% at spawn — (v*5+2)/4, matching mods/v0006/gen6.py.
int PortReaEnemyStat25(int value) {
    if (!ReaMod(&Config::rea_enemy_stats_25)) {
        return value;
    }
    if (value <= 0) {
        return value;
    }
    const int scaled = (value * 5 + 2) / 4;
    return scaled > 0x7fff ? 0x7fff : scaled;
}



// PORT_PLAN #20 / PS2 0.0.0.15: max(ATK-DEF, ceil(ATK*100/(100+DEF))), min 1 unless skip_min1 (muteki).
float PortReaRescaleDamage(float atk, float defense, int skip_min1) {
    if (!ReaMod(&Config::rea_damage_rescale)) {
        return atk - defense;
    }
    const int atk_i = static_cast<int>(atk);
    const int def_i = static_cast<int>(defense);
    const int flat = atk_i - def_i;
    const int denom = def_i + 100;
    // (ATK*100 + denom - 1) / denom  == ceil(ATK*100/(100+DEF)) for positive denom
    int scaled = 0;
    if (denom != 0) {
        scaled = (atk_i * 100 + denom - 1) / denom;
    }
    int base = flat > scaled ? flat : scaled;
    if (skip_min1 <= 0 && base < 1) {
        base = 1;
    }
    return static_cast<float>(base);
}

// PORT_PLAN #31: lock-on damage blessing +2%/level while locked on to this monster.
// Blessing chest levels land in step 18; until then ReaBlessingLockOnLevel() is 0.
int ReaBlessingLockOnLevel();

float PortReaLockOnBlessDamage(float damage, int player_lock_on, int player_target_no, int monster_scene_no) {
    if (!ReaMod(&Config::rea_lockon_bless)) {
        return damage;
    }
    if (player_lock_on == 0 || player_target_no != monster_scene_no) {
        return damage;
    }
    const int level = ReaBlessingLockOnLevel();
    if (level <= 0) {
        return damage;
    }
    return damage * (1.0f + 0.02f * static_cast<float>(level));
}

// Stub until PORT_PLAN step 18 blessing chest system stores levels in save JSON.
int ReaBlessingLockOnLevel() {
    return 0;
}

// PORT_PLAN #21 / PS2 0.0.0.15: x1.2 in a 120deg rear arc, player hits only (attacker 0 or 1).
float PortReaBackstabDamage(float damage, float monster_x, float monster_z, float monster_ry,
                            float player_x, float player_z, int attacker) {
    if (!ReaMod(&Config::rea_backstab)) {
        return damage;
    }
    if (attacker < 0 || attacker > 1) {
        return damage;
    }
    int dmg = static_cast<int>(damage);
    if (dmg <= 0) {
        return damage;
    }
    const float dx = player_x - monster_x;
    const float dz = player_z - monster_z;
    const float fx = std::sin(monster_ry);
    const float fz = std::cos(monster_ry);
    const float dot = fx * dx + fz * dz;
    if (!(dot < 0.0f)) {
        return damage;
    }
    const float len2 = dx * dx + dz * dz;
    // |cos| > 0.5 in the rear hemisphere => 120deg rear arc (cos^2 60deg = 0.25).
    if (!(len2 * 0.25f < dot * dot)) {
        return damage;
    }
    dmg += dmg / 5;
    if (dmg < 0) {
        dmg = 0x7fffffff;
    }
    return static_cast<float>(dmg);
}

bool  PortDngFogOn() { return ConfigGet().dungeon_fog; }
float PortDngFogScale() { return ConfigGet().fog_scale; }
float PortMapFarScale() { return ConfigGet().map_far_scale; }
float PortMapFarPlaneScale() { return std::max(1.0f, ConfigGet().map_far_scale); }

int PortMonsterActiveLimit() { return active_monsters; }

PORT_OVERRIDE void LoadMonsterLanguage(int language) {
    const std::string path = "dungeon/cfg_file/mosdata" + std::to_string(language) + ".cfg.json";
    if (const auto names = native_config::Read<std::vector<MonsterName> >(path, "monster_names", ParseMonsterNames)) {
        for (const auto &entry : *names) {
            ApplyMonsterName(entry);
        }
    }
}
