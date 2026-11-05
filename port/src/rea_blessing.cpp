#include "rea_blessing.hpp"

#include "common.h"

#include <cstdio>
#include <cstring>
#include <string>

#include "dng_effect.hpp"
#include "dng_event.hpp"
#include "dng_main.hpp"
#include "platform/config.hpp"
#include "rea_mod.hpp"
#include "scene.hpp"
#include "userdata.hpp"

namespace {

ReaBlessingLevels g_levels{};

int ClampLevel(int level) {
    if (level < 0) {
        return 0;
    }
    if (level > 40) {
        return 40;
    }
    return level;
}

int *LevelPtr(ReaBlessingKind kind) {
    switch (kind) {
        case ReaBlessingKind::MaxHp:
            return &g_levels.max_hp;
        case ReaBlessingKind::Defense:
            return &g_levels.defense;
        case ReaBlessingKind::LockOn:
            return &g_levels.lockon;
        case ReaBlessingKind::Jump:
            return &g_levels.jump;
        case ReaBlessingKind::Pickup:
            return &g_levels.pickup;
        case ReaBlessingKind::MoveSpeed:
            return &g_levels.move_speed;
        case ReaBlessingKind::AttackSpeed:
            return &g_levels.attack_speed;
        default:
            return nullptr;
    }
}

const char *KindKey(ReaBlessingKind kind) {
    switch (kind) {
        case ReaBlessingKind::MaxHp:
            return "max_hp";
        case ReaBlessingKind::Defense:
            return "defense";
        case ReaBlessingKind::LockOn:
            return "lockon";
        case ReaBlessingKind::Jump:
            return "jump";
        case ReaBlessingKind::Pickup:
            return "pickup";
        case ReaBlessingKind::MoveSpeed:
            return "move_speed";
        case ReaBlessingKind::AttackSpeed:
            return "attack_speed";
        default:
            return "unknown";
    }
}

bool ParseIntField(std::string_view text, std::string_view key, int &out) {
    std::string needle = "\"";
    needle.append(key);
    needle.append("\"");
    const auto pos = text.find(needle);
    if (pos == std::string_view::npos) {
        return false;
    }
    const auto colon = text.find(':', pos + needle.size());
    if (colon == std::string_view::npos) {
        return false;
    }
    std::size_t i = colon + 1;
    while (i < text.size() && (text[i] == ' ' || text[i] == '\t' || text[i] == '\n' || text[i] == '\r')) {
        ++i;
    }
    bool neg = false;
    if (i < text.size() && text[i] == '-') {
        neg = true;
        ++i;
    }
    if (i >= text.size() || text[i] < '0' || text[i] > '9') {
        return false;
    }
    int value = 0;
    while (i < text.size() && text[i] >= '0' && text[i] <= '9') {
        value = value * 10 + (text[i] - '0');
        ++i;
    }
    out = neg ? -value : value;
    return true;
}

CTreasureBoxManager *LiveTreasureBoxes() {
    if (DngMainScene == nullptr) {
        return nullptr;
    }
    return DngMainScene->battle_area.treasure_box;
}

void ApplyMaxHpBonus() {
    CUserDataManager *udm = GetUserDataMan();
    if (udm == nullptr) {
        return;
    }
    const int chr = udm->active_chr_no;
    CHARA_DATA *chara = udm->GetCharaDataPtr(chr);
    if (chara == nullptr) {
        return;
    }
    chara->hp.max += 10.0f;
    if (chara->hp.max > 255.0f) {
        chara->hp.max = 255.0f;
    }
    if (chara->hp.now > chara->hp.max) {
        chara->hp.now = chara->hp.max;
    }
}

void ApplyDefenseBonus() {
    CUserDataManager *udm = GetUserDataMan();
    if (udm == nullptr) {
        return;
    }
    const int chr = udm->active_chr_no;
    CHARA_DATA *chara = udm->GetCharaDataPtr(chr);
    if (chara == nullptr) {
        return;
    }
    const int next = static_cast<int>(chara->defence) + 2;
    chara->defence = static_cast<u16>(next > 65535 ? 65535 : next);
}

} // namespace

ReaBlessingLevels &ReaBlessingState() {
    return g_levels;
}

void ReaBlessingReset() {
    g_levels = {};
}

void ReaBlessingSet(const ReaBlessingLevels &levels) {
    g_levels = levels;
}

int ReaBlessingJumpLevel() {
    return ClampLevel(g_levels.jump);
}

int ReaBlessingPickupLevel() {
    return ClampLevel(g_levels.pickup);
}

int ReaBlessingLockOnLevel() {
    return ClampLevel(g_levels.lockon);
}

int ReaBlessingMoveSpeedLevel() {
    return ClampLevel(g_levels.move_speed);
}

int ReaBlessingAttackSpeedLevel() {
    return ClampLevel(g_levels.attack_speed);
}

float ReaBlessingMoveSpeedMul(int level) {
    level = ClampLevel(level);
    return 1.0f + 0.03f * static_cast<float>(level);
}

void ReaBlessingApplyChoice(ReaBlessingKind kind) {
    int *slot = LevelPtr(kind);
    if (slot == nullptr) {
        return;
    }
    if (*slot < 40) {
        *slot += 1;
    }
    if (kind == ReaBlessingKind::MaxHp) {
        ApplyMaxHpBonus();
    } else if (kind == ReaBlessingKind::Defense) {
        ApplyDefenseBonus();
    }
}

int ReaBlessingRollChoices(ReaBlessingKind out[3]) {
    if (out == nullptr) {
        return 0;
    }
    const int kind_count = static_cast<int>(ReaBlessingKind::Count);
    int written = 0;
    int guard = 0;
    while (written < 3 && guard < 64) {
        ++guard;
        const int roll = iRand(kind_count);
        if (roll < 0 || roll >= kind_count) {
            continue;
        }
        const auto kind = static_cast<ReaBlessingKind>(roll);
        bool dup = false;
        for (int i = 0; i < written; ++i) {
            if (out[i] == kind) {
                dup = true;
                break;
            }
        }
        if (dup) {
            continue;
        }
        out[written++] = kind;
    }
    return written;
}

void ReaBlessingMaybeFloorChest() {
    if (!ReaMod(&Config::rea_blessing)) {
        return;
    }
    CTreasureBoxManager *manager = LiveTreasureBoxes();
    if (manager == nullptr) {
        return;
    }
    for (int i = 0; i < TREASURE_BOX_MAX; ++i) {
        CTreasureBox *box = &manager->box[i];
        if (box->state != TREASURE_BOX_STATE_UNOPENED) {
            continue;
        }
        if (box->flags & TREASURE_BOX_FLAG_MIMIC) {
            continue;
        }
        if (box->flags & kReaTreasureBoxFlagBlessing) {
            continue;
        }
        // Keep guaranteed crystal / map chests.
        if (box->item[0] == ITEM_ID_MAGIC_CRYSTAL || box->item[0] == ITEM_ID_MAP) {
            continue;
        }
        // ~1/3 of remaining loot chests become blessing chests (Rick: trap-chest style upgrades).
        if (iRand(3) != 0) {
            continue;
        }
        box->flags |= kReaTreasureBoxFlagBlessing;
        box->item[0] = -1;
        box->item[1] = -1;
        box->num[0] = 0;
        box->num[1] = 0;
    }
}

void ReaBlessingSpawnAtPlayer() {
    if (!ReaMod(&Config::rea_blessing)) {
        return;
    }
    if (MainChara__2 == nullptr) {
        return;
    }
    CTreasureBoxManager *manager = LiveTreasureBoxes();
    if (manager == nullptr) {
        return;
    }
    float pos[4] = {};
    MainChara__2->GetPosition(pos);
    pos[0] += 48.0f;
    pos[3] = 1.0f;
    float rot[4] = {};
    MainChara__2->GetRotation(rot);
    manager->PutTreasureBox(-1, pos, rot[1], 0x41 | kReaTreasureBoxFlagBlessing, -1, 0, -1, 0);
}

void ReaBlessingOnTreasureOpened(int box_index) {
    if (!ReaMod(&Config::rea_blessing)) {
        return;
    }
    if (box_index < 0 || box_index >= TREASURE_BOX_MAX) {
        return;
    }
    CTreasureBoxManager *manager = LiveTreasureBoxes();
    if (manager == nullptr) {
        return;
    }
    CTreasureBox *box = &manager->box[box_index];
    if ((box->flags & kReaTreasureBoxFlagBlessing) == 0) {
        return;
    }
    // Clear the flag so a second status write does not re-apply.
    box->flags &= ~kReaTreasureBoxFlagBlessing;
    ReaBlessingKind choices[3] = {};
    const int n = ReaBlessingRollChoices(choices);
    if (n <= 0) {
        return;
    }
    // Full trap-chest 3-choice menu (msgs 2200/2213) deferred; apply one of the three at random.
    const int pick = iRand(n);
    if (pick < 0 || pick >= n) {
        ReaBlessingApplyChoice(choices[0]);
        return;
    }
    ReaBlessingApplyChoice(choices[pick]);
}

void ReaBlessingNotifyTbStatus(int box_index, int old_state, int new_state) {
    if (old_state == TREASURE_BOX_STATE_UNOPENED && new_state != TREASURE_BOX_STATE_UNOPENED) {
        ReaBlessingOnTreasureOpened(box_index);
    }
}

void PortReaApplyMoveSpeedBless(float *move_velocity) {
    if (move_velocity == nullptr) {
        return;
    }
    if (!ReaMod(&Config::rea_blessing)) {
        return;
    }
    const float mul = ReaBlessingMoveSpeedMul(ReaBlessingMoveSpeedLevel());
    if (mul == 1.0f) {
        return;
    }
    move_velocity[0] *= mul;
    move_velocity[2] *= mul;
    // TODO(step18+/R2): attack_speed blessing motion / _SET_MOVE_SPEED path still needs a single
    // safe override site; levels are stored and saved.
}

std::string ReaBlessingToJson(const ReaBlessingLevels &levels) {
    char buf[256];
    std::snprintf(buf, sizeof(buf),
                  "{\"max_hp\":%d,\"defense\":%d,\"lockon\":%d,\"jump\":%d,\"pickup\":%d,"
                  "\"move_speed\":%d,\"attack_speed\":%d}",
                  levels.max_hp, levels.defense, levels.lockon, levels.jump, levels.pickup,
                  levels.move_speed, levels.attack_speed);
    return std::string(buf);
}

bool ReaBlessingFromJson(std::string_view text, ReaBlessingLevels &levels) {
    ReaBlessingLevels next{};
    if (!ParseIntField(text, "max_hp", next.max_hp) || !ParseIntField(text, "defense", next.defense) ||
        !ParseIntField(text, "lockon", next.lockon) || !ParseIntField(text, "jump", next.jump) ||
        !ParseIntField(text, "pickup", next.pickup) || !ParseIntField(text, "move_speed", next.move_speed) ||
        !ParseIntField(text, "attack_speed", next.attack_speed)) {
        return false;
    }
    levels = next;
    return true;
}
