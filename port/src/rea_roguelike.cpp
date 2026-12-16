#include "common.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <string>

#include "gamepad.hpp"
#include "gfx/gfx.hpp"
#include "log/log.hpp"
#include "mainloop.hpp"
#include "mglib_port.hpp"
#include "platform/config.hpp"
#include "quick_loadout.hpp"
#include "platform/overlay.hpp"
#include "rea_mod.hpp"
#include "rea_roguelike.hpp"
#include "actionchara.hpp"
#include "dng_effect.hpp"
#include "dng_event.hpp"
#include "dng_main.hpp"
#include "menumain.hpp"
#include "mglib.hpp"
#include "userdata.hpp"

namespace {

struct ChoiceInfo {
    const char *name;
    int         max_level;
    int         percent_per_level;
};

constexpr ChoiceInfo kChoices[static_cast<int>(ReaChoice::Count)] = {
    {"Throw Speed",  17, 5}, // -5% delay between throws per level, capped at -85%
    {"Attack Range", 20, 5}, // +5% projectile travel per level, capped at +100%
    {"Attack Power", 20, 5}, // +5% damage to monsters per level, capped at +100%
    {"Stealth",      10, 5}, // 0.0.0.32: -5% monster aggro range per level, capped at -50%
    {"Stack Size",   24, 10}, // 0.0.0.34: +25 stack cap, then +10 per level, ceiling 250
    {"Limit Break",  50, 1},  // 0.0.0.35a: broken weapons deal +1% of their unbroken damage per level (min 1)
    {"Engineering",  50, 1},  // 0.0.0.35a: +1% chance per level to auto-repair a weapon as it breaks
    // 0.0.0.37: the rea-mods blessings (35a38800, da553d01, 677d6a15) as picks.
    {"Max HP",       20, 10}, // +10 max HP to the active character per level (cap 999)
    {"Defense",      20, 2},  // +2 defence to the active character per level
    {"Lock-On",      40, 2},  // +2% damage per level to the locked-on monster
    {"Pickup",       40, 10}, // +10% pickup radius per level ((20 + 2L) / 20)
    {"Move Speed",   20, 3},  // +3% run speed per level (rea-mods allowed 40; 20 keeps it at +60%)
    {"Jump",         10, 5},  // +5% jump height per level (game.rea_jump)
    // 0.0.0.38 kill picks.
    {"Bloodlust",    10, 1},  // each kill-streak stack (kills under 4 s apart, max 10) adds +1% damage per level
    {"Vampire",      10, 1},  // heal 1 HP per level on every kill
};
constexpr int kChoiceCount = static_cast<int>(ReaChoice::Count);
} // namespace

// 0.0.0.38 kill streak state (Bloodlust).
namespace {
int streak = 0;
int streak_frame = -1000000;
int streak_offset = 0; // test clock offset
int Now() { return mgPortFrameCount() + streak_offset; }
} // namespace

namespace {
constexpr int kToastFrames = 300;
constexpr int kPickGuardFrames = 15; // 0.5 s at the 30 Hz game rate; a fresh pick screen takes no pick until Cross rests this long: it may still be opening the chest

int  levels[kChoiceCount] = {};
int  banked = 0; // 0.0.0.28: level-up points put off with "Decide later"
bool menu_open = false;
int  pending = 0;
int  blessed_pending = 0; // 0.0.0.37: how many of the queued picks came from blessed chests (shown first)
int  cursor = 0;
int  scroll = 0; // 0.0.0.37: first pick-screen row shown (13 picks + Decide later no longer fit on screen)
int  opened_at = 0; // when the pick screen opened, or the last early press
bool guard_over = false;
int  toast_until = -1;
char toast[128] = {};
bool toast_plain = false; // 0.0.0.35a: a notice (Engineering repair), not a pick: no "PICKED: " prefix
std::string open_reason;
int  pad_previous = 0;
int  swallowed = 0;
bool key_previous[SDL_SCANCODE_COUNT] = {};

// 0.0.0.32: game.rea_roguelike is the one switch for the menu, its triggers and every pick's effect.
bool Enabled() { return ReaMod(&Config::rea_roguelike); }

// Rows: the choices, then "Decide later" (row kChoiceCount).
constexpr int kRowCount = kChoiceCount + 1;
constexpr int kVisibleRows = 8;

// 0.0.0.37 upgrade cards (game.rea_pick_cards): the cards on offer. They stay until one is picked, so "Decide later"
// is not a free reroll; a blessed chest replaces a plain offer with a better one.
bool    Cards() { return ReaMod(&Config::rea_pick_cards); }
ReaCard offer[kReaCardCount] = {};
int     offer_count = 0; // 0: nothing dealt
bool    offer_blessed = false;
bool    offer_rerolled = false;

void ClearOffer() {
    offer_count = 0;
    offer_blessed = false;
    offer_rerolled = false;
}

void Deal(bool from_blessed) {
    offer_count = ReaDealCards(offer, levels, from_blessed, iRand);
    offer_blessed = from_blessed;
    for (int i = 0; i < offer_count; i++) {
        CT_LOG_INFO(Dungeon, "rea roguelike: card {} {} +{}", i + 1, kChoices[offer[i].choice].name, offer[i].levels);
    }
}

// Rows on screen: the cards, "Reroll", "Decide later"; or with cards off every choice, "Decide later".
int RowCount() { return Cards() ? offer_count + 2 : kRowCount; }

void KeepCursorVisible() {
    if (Cards()) {
        scroll = 0;
        return;
    }
    if (cursor < scroll) {
        scroll = cursor;
    } else if (cursor >= scroll + kVisibleRows) {
        scroll = cursor - kVisibleRows + 1;
    }
    scroll = std::clamp(scroll, 0, kRowCount - kVisibleRows);
}

// 0.0.0.37: Max HP and Defense picks change the active character once, when picked.
void ApplyCharacterPick(int choice) {
    if (choice != static_cast<int>(ReaChoice::MaxHp) && choice != static_cast<int>(ReaChoice::Defense)) {
        return;
    }
    CUserDataManager *udm = GetUserDataMan();
    CHARA_DATA       *chara = udm != nullptr ? udm->GetCharaDataPtr(udm->active_chr_no) : nullptr;
    if (chara == nullptr) {
        return;
    }
    if (choice == static_cast<int>(ReaChoice::MaxHp)) {
        chara->hp.max = std::min(999.0f, chara->hp.max + 10.0f);
        chara->hp.now = std::min(chara->hp.max, chara->hp.now + 10.0f);
    } else {
        chara->defence = static_cast<u16>(std::min(0xFFFF, chara->defence + 2));
    }
}

// 0.0.0.37 blessed chests: box slots blessed on this floor (reset each time the floor's boxes are placed).
bool blessed[TREASURE_BOX_MAX] = {};
bool BlessedChestsOn() { return Enabled() && ReaMod(&Config::rea_blessed_chests); }

bool KeyPressed(const bool *keys, SDL_Scancode code) {
    return keys != nullptr && keys[code] && !key_previous[code];
}

std::string EffectText(int choice, int level) {
    char text[96];
    const int pct = level * kChoices[choice].percent_per_level;
    if (choice == static_cast<int>(ReaChoice::ThrowSpeed)) {
        std::snprintf(text, sizeof text, "-%d%% throw delay", pct);
    } else if (choice == static_cast<int>(ReaChoice::AttackRange)) {
        if (level >= kChoices[choice].max_level) {
            std::snprintf(text, sizeof text, "+%d%% range, no falloff", pct);
        } else {
            std::snprintf(text, sizeof text, "+%d%% range, falloff %d%% further", pct, level * 10);
        }
    } else if (choice == static_cast<int>(ReaChoice::StackSize)) {
        if (level >= kChoices[choice].max_level) {
            std::snprintf(text, sizeof text, "stacks up to %d", kReaStackCeiling);
        } else {
            std::snprintf(text, sizeof text, "+%d stack cap (max %d)", level <= 0 ? 0 : 25 + 10 * (level - 1), kReaStackCeiling);
        }
    } else if (choice == static_cast<int>(ReaChoice::Stealth)) {
        std::snprintf(text, sizeof text, "-%d%% monster aggro range", pct);
    } else if (choice == static_cast<int>(ReaChoice::LimitBreak)) {
        std::snprintf(text, sizeof text, "+%d%% damage while broken", pct);
    } else if (choice == static_cast<int>(ReaChoice::Engineering)) {
        std::snprintf(text, sizeof text, "+%d%% auto-repair chance", pct);
    } else if (choice == static_cast<int>(ReaChoice::MaxHp)) {
        std::snprintf(text, sizeof text, "+%d max HP", pct);
    } else if (choice == static_cast<int>(ReaChoice::Defense)) {
        std::snprintf(text, sizeof text, "+%d defence", pct);
    } else if (choice == static_cast<int>(ReaChoice::LockOn)) {
        std::snprintf(text, sizeof text, "+%d%% damage to the locked-on target", pct);
    } else if (choice == static_cast<int>(ReaChoice::Pickup)) {
        std::snprintf(text, sizeof text, "+%d%% pickup range", pct);
    } else if (choice == static_cast<int>(ReaChoice::MoveSpeed)) {
        std::snprintf(text, sizeof text, "+%d%% run speed", pct);
    } else if (choice == static_cast<int>(ReaChoice::Jump)) {
        std::snprintf(text, sizeof text, "+%d%% jump height", pct);
    } else if (choice == static_cast<int>(ReaChoice::Bloodlust)) {
        std::snprintf(text, sizeof text, "+%d%% dmg/kill", pct);
    } else if (choice == static_cast<int>(ReaChoice::Vampire)) {
        std::snprintf(text, sizeof text, "+%d HP a kill", pct);
    } else {
        std::snprintf(text, sizeof text, "+%d%% damage", pct);
    }
    return text;
}

void Open(const char *reason) {
    menu_open = true;
    cursor = 0;
    scroll = 0;
    open_reason = reason;
    opened_at = mgPortFrameCount();
    guard_over = false;
    CT_LOG_INFO(Dungeon, "rea roguelike: menu opened ({})", reason);
}

// Opens the next queued pick; false (and the queue dropped) when every upgrade is at its max.
bool OpenNext() {
    bool left = false;
    for (int i = 0; i < kChoiceCount; i++) {
        left |= levels[i] < kChoices[i].max_level;
    }
    if (!left) {
        pending = 0;
        blessed_pending = 0;
        return false;
    }
    pending--;
    const bool from_blessed = blessed_pending > 0;
    if (from_blessed) {
        blessed_pending--;
    }
    if (Cards() && (offer_count == 0 || (from_blessed && !offer_blessed))) {
        ClearOffer();
        Deal(from_blessed);
    }
    Open(from_blessed ? "blessed chest" : "level-up");
    return true;
}

void Close(const char *why) {
    menu_open = false;
    CT_LOG_INFO(Dungeon, "rea roguelike: menu closed ({})", why);
}

void DecideLater() {
    banked++;
    toast_until = mgPortFrameCount() + kToastFrames;
    toast_plain = true;
    std::snprintf(toast, sizeof toast, "Decided later: %d unspent point%s (spend from the Character menu, Triangle)", banked, banked == 1 ? "" : "s");
    CT_LOG_INFO(Dungeon, "rea roguelike: decide later, {} banked", banked);
    Close("decide later");
}

void PickChoice(int choice, int count) {
    const bool spending = open_reason == "unspent point";
    const char *text = ReaRoguelikePick(static_cast<ReaChoice>(choice));
    if (text[0] == '\0') {
        return; // maxed: stay open
    }
    for (int i = 1; i < count; i++) {
        ReaRoguelikePick(static_cast<ReaChoice>(choice));
    }
    ClearOffer();
    if (spending && banked > 0) {
        banked--;
    }
    toast_until = mgPortFrameCount() + kToastFrames;
    Close("picked");
}

void TryPick(int row) {
    if (row == RowCount() - 1) {
        DecideLater();
    } else if (!Cards()) {
        PickChoice(row, 1);
    } else if (row < offer_count) {
        PickChoice(offer[row].choice, offer[row].levels);
    } else if (!offer_rerolled) {
        offer_rerolled = true;
        Deal(offer_blessed);
        cursor = 0;
        CT_LOG_INFO(Dungeon, "rea roguelike: cards rerolled");
    }
}

void DrawLine(const std::string &text, const gfx::LogicalMapping &mapping, int pixel, float lx, float ly) {
    const int x = static_cast<int>(mapping.offset_x + lx * mapping.scale_x);
    const int y = static_cast<int>(mapping.offset_y + ly * mapping.scale_y);
    OverlayDrawText(text, mapping, pixel, x, y);
}

} // namespace

int ReaCardLevels(int roll_0_99, bool from_blessed) {
    if (from_blessed) {
        return roll_0_99 < 70 ? 2 : 3;
    }
    return roll_0_99 < 70 ? 1 : roll_0_99 < 94 ? 2 : 3;
}

int ReaDealCards(ReaCard *out, const int *have, bool from_blessed, int (*roll)(int)) {
    bool dealt[kChoiceCount] = {};
    int  count = 0;
    while (count < kReaCardCount) {
        int weight[kChoiceCount] = {};
        int total = 0;
        for (int i = 0; i < kChoiceCount; i++) {
            if (!dealt[i] && have[i] < kChoices[i].max_level) {
                weight[i] = have[i] > 0 ? 3 : 2; // upgrades you own come up a little more, so a build can grow
                total += weight[i];
            }
        }
        if (total == 0) {
            break;
        }
        int at = roll(total);
        int choice = 0;
        while (at >= weight[choice]) {
            at -= weight[choice++];
        }
        dealt[choice] = true;
        out[count].choice = choice;
        out[count].levels = std::min(ReaCardLevels(roll(100), from_blessed), kChoices[choice].max_level - have[choice]);
        count++;
    }
    return count;
}

const char *ReaRoguelikePick(ReaChoice choice) {
    const int c = static_cast<int>(choice);
    if (c < 0 || c >= kChoiceCount || levels[c] >= kChoices[c].max_level) {
        CT_LOG_INFO(Dungeon, "rea roguelike: pick refused, {} already at max", c >= 0 && c < kChoiceCount ? kChoices[c].name : "?");
        return "";
    }
    levels[c]++;
    ApplyCharacterPick(c);
    toast_plain = false;
    std::snprintf(toast, sizeof toast, "%s Lv %d: %s%s", kChoices[c].name, levels[c], EffectText(c, levels[c]).c_str(),
                  levels[c] >= kChoices[c].max_level ? " (MAX)" : "");
    CT_LOG_INFO(Dungeon, "rea roguelike: PICK {} -> Lv {} ({})", kChoices[c].name, levels[c], toast);
    return toast;
}

void ReaRoguelikeResetForTest() {
    std::fill(std::begin(levels), std::end(levels), 0);
    banked = 0;
    menu_open = false;
    pending = 0;
    blessed_pending = 0;
    ClearOffer();
    toast_until = -1;
    std::fill(std::begin(blessed), std::end(blessed), false);
    streak = 0;
    streak_frame = -1000000;
}


void ReaRoguelikeDecideLaterForTest() { DecideLater(); }

bool ReaRoguelikeSpendBankedForTest(ReaChoice choice) {
    if (banked <= 0) {
        return false;
    }
    open_reason = "unspent point";
    menu_open = true;
    const int before = banked;
    PickChoice(static_cast<int>(choice), 1);
    return banked == before - 1;
}


float ReaRoguelikeThrowDelayScale() {
    if (!Enabled()) {
        return 1.0f;
    }
    return 1.0f - 0.05f * static_cast<float>(levels[static_cast<int>(ReaChoice::ThrowSpeed)]);
}

float ReaRoguelikeDamageScale() {
    if (!Enabled()) {
        return 1.0f;
    }
    return (1.0f + 0.05f * static_cast<float>(levels[static_cast<int>(ReaChoice::AttackPower)])) *
           ReaStreakScaleFor(levels[static_cast<int>(ReaChoice::Bloodlust)], ReaRoguelikeStreak());
}

float ReaRoguelikeRangeScale() {
    if (!Enabled()) {
        return 1.0f;
    }
    return 1.0f + 0.05f * static_cast<float>(levels[static_cast<int>(ReaChoice::AttackRange)]);
}

float ReaRoguelikeFalloffScale() {
    const int c = static_cast<int>(ReaChoice::AttackRange);
    if (!Enabled() || levels[c] <= 0) {
        return 1.0f;
    }
    if (levels[c] >= kChoices[c].max_level) {
        return kReaNoFalloffScale;
    }
    return 1.0f + 0.10f * static_cast<float>(levels[c]);
}

float ReaRoguelikeStealthScale() {
    if (!Enabled()) {
        return 1.0f;
    }
    return 1.0f - 0.05f * static_cast<float>(levels[static_cast<int>(ReaChoice::Stealth)]);
}

float ReaAggroRemap(float distance, float scale) {
    if (!(scale > 0.0f) || distance <= kReaAggroKeepDistance) {
        return distance;
    }
    return kReaAggroKeepDistance + (distance - kReaAggroKeepDistance) / scale;
}

int ReaRoguelikeStackBonus() {
    if (!Enabled()) {
        return 0;
    }
    const int level = levels[static_cast<int>(ReaChoice::StackSize)];
    return level <= 0 ? 0 : 25 + 10 * (level - 1);
}

int ReaStackCapFor(int base, int stack_level) {
    if (base <= 1) {
        return base; // single items stay single
    }
    const int bonus = stack_level <= 0 ? 0 : 25 + 10 * (stack_level - 1);
    return std::max(base, std::min(kReaStackCeiling, base + bonus));
}

int ReaStackCap(int base) {
    if (base <= 1) {
        return base;
    }
    if (Enabled()) {
        return ReaStackCapFor(base, levels[static_cast<int>(ReaChoice::StackSize)]);
    }
    if (ReaMod(&Config::rea_stack_255)) {
        return std::max(base, 255);
    }
    return base;
}

ReaRoguelikeState ReaRoguelikeExport() {
    ReaRoguelikeState state;
    std::copy(std::begin(levels), std::end(levels), state.levels);
    state.banked = banked;
    return state;
}

void ReaRoguelikeImport(const ReaRoguelikeState &state) {
    for (int i = 0; i < kChoiceCount; i++) {
        levels[i] = std::clamp(state.levels[i], 0, kChoices[i].max_level);
    }
    banked = std::clamp(state.banked, 0, 999);
    ClearOffer();
    CT_LOG_INFO(Dungeon, "rea roguelike: levels loaded from save (stack {}, banked {})",
                levels[static_cast<int>(ReaChoice::StackSize)], banked);
}

bool ReaRoguelikeMenuOpen() { return menu_open; }

int ReaRoguelikeBanked() { return Enabled() ? banked : 0; }

bool ReaRoguelikeSpendBanked() {
    if (!Enabled() || banked <= 0) {
        return false;
    }
    banked--;
    pending++; // the pick screen opens once the player is back on the floor
    CT_LOG_INFO(Dungeon, "rea roguelike: saved point queued from the Character menu, {} left", banked);
    return true;
}

int ReaRoguelikeLevel(ReaChoice choice) {
    const int c = static_cast<int>(choice);
    return c >= 0 && c < kChoiceCount ? levels[c] : 0;
}

int ReaRoguelikeMaxLevel(ReaChoice choice) {
    const int c = static_cast<int>(choice);
    return c >= 0 && c < kChoiceCount ? kChoices[c].max_level : 0;
}

const char *ReaRoguelikeName(ReaChoice choice) {
    const int c = static_cast<int>(choice);
    return c >= 0 && c < kChoiceCount ? kChoices[c].name : "";
}

std::string ReaRoguelikeEffect(ReaChoice choice) {
    const int c = static_cast<int>(choice);
    return c >= 0 && c < kChoiceCount ? EffectText(c, levels[c]) : std::string();
}

void ReaRoguelikeOnLevelUp(const char *source) {
    if (!Enabled()) {
        return;
    }
    pending++;
    CT_LOG_INFO(Dungeon, "rea roguelike: level-up ({}), {} menu(s) queued", source, pending);
}

bool paused_menu = false;

// 0.0.0.35a: the Character menu's evolution list. Triangle (Y) in the Character menu opens it; Cross spends a saved
// "Decide later" point (ReaRoguelikeSpendBanked: the pick screen opens back on the floor); Triangle or Circle closes.
namespace {
bool evo_open = false;
bool InCharacterMenu() { return MenuCommonInfo != nullptr && MenuCommonInfo->now_mode == MENU_MODE_CHARA_CHANGE; }

// True while the list owns the pad.
bool EvolutionListPad(int pressed, const bool *keys) {
    if (!InCharacterMenu()) {
        evo_open = false;
        return false;
    }
    if (!evo_open) {
        if (pressed & PAD_TRIANGLE) {
            evo_open = true;
            CT_LOG_INFO(Dungeon, "rea roguelike: evolution list opened ({} saved)", banked);
            return true;
        }
        return false;
    }
    if ((pressed & (PAD_TRIANGLE | PAD_CIRCLE)) || KeyPressed(keys, SDL_SCANCODE_ESCAPE)) {
        evo_open = false;
        CT_LOG_INFO(Dungeon, "rea roguelike: evolution list closed");
    } else if (((pressed & PAD_CROSS) || KeyPressed(keys, SDL_SCANCODE_RETURN)) && banked > 0) {
        ReaRoguelikeSpendBanked();
        toast_plain = true;
        toast_until = mgPortFrameCount() + kToastFrames;
        std::snprintf(toast, sizeof toast, "Saved point spent: choose an upgrade back in the dungeon (%d left)", banked);
    }
    return true;
}

void EvolutionListDraw(const gfx::LogicalMapping &mapping, int pixel) {
    if (!evo_open) {
        DrawLine("TRIANGLE/Y: EVOLUTIONS", mapping, pixel, 40.0f, 420.0f);
        return;
    }
    DrawLine("Evolutions", mapping, pixel, 40.0f, 118.0f);
    for (int i = 0; i < kChoiceCount; i++) {
        char line[128];
        std::snprintf(line, sizeof line, "%s Lv %d/%d: %s", kChoices[i].name, levels[i], kChoices[i].max_level,
                      levels[i] <= 0 ? "-" : EffectText(i, levels[i]).c_str());
        DrawLine(line, mapping, pixel, 40.0f, 140.0f + 18.0f * static_cast<float>(i));
    }
    const float y = 140.0f + 18.0f * static_cast<float>(kChoiceCount) + 6.0f; // 15 rows end at 416
    DrawLine(banked > 0 ? "CROSS/ENTER: SPEND A SAVED POINT (" + std::to_string(banked) + " saved)" : std::string("No saved points"),
             mapping, pixel, 40.0f, y);
    DrawLine("TRIANGLE/CIRCLE: CLOSE", mapping, pixel, 40.0f, y + 18.0f);
}
} // namespace

bool ReaRoguelikeWantsPause() {
    if (!Enabled() || menu_open || pending <= 0) {
        return false;
    }
    paused_menu = OpenNext();
    return paused_menu;
}

bool ReaRoguelikePauseActive() { return paused_menu; }

void ReaRoguelikePauseDraw() {
    if (paused_menu) {
        ReaRoguelikeDraw();
    }
}

bool ReaRoguelikePausePad() {
    if (!paused_menu) {
        return false;
    }
    ReaRoguelikePad();
    if (!menu_open && pending > 0) {
        OpenNext();
    }
    if (!menu_open) {
        paused_menu = false;
        return true;
    }
    return false;
}

void ReaRoguelikePad() {
    if (!Enabled()) {
        return;
    }
    const bool *keys = SDL_GetKeyboardState(nullptr);
    const int   raw = GamePad__2.pad[0].button;
    const int   pressed = raw & ~pad_previous;
    pad_previous = raw;

    // 0.0.0.35a: no hotkey; never over death, game over, cutscenes or menus. A queued
    // level-up (or a saved point spent from the Character menu's evolution list) waits until play resumes.
    const bool playable = PortFieldPlayable();
    if (!menu_open && EvolutionListPad(pressed, keys)) {
        swallowed |= raw;
    } else if (!menu_open) {
        if (playable && pending > 0) {
            OpenNext();
        }
    } else {
        if ((pressed & PAD_UP) || KeyPressed(keys, SDL_SCANCODE_UP)) {
            cursor = (cursor + RowCount() - 1) % RowCount();
        }
        if ((pressed & PAD_DOWN) || KeyPressed(keys, SDL_SCANCODE_DOWN)) {
            cursor = (cursor + 1) % RowCount();
        }
        KeepCursorVisible();
        int number = -1; // 0.0.0.37: 1..8 pick the row shown at that place
        for (int i = 0; i < kVisibleRows && scroll + i < RowCount(); i++) {
            if (KeyPressed(keys, static_cast<SDL_Scancode>(SDL_SCANCODE_1 + i))) {
                number = scroll + i;
            }
        }
        guard_over |= mgPortFrameCount() - opened_at >= kPickGuardFrames;
        if (!guard_over) {
            if (raw & PAD_CROSS) {
                opened_at = mgPortFrameCount();
            }
        } else if (number >= 0) {
            cursor = number;
            TryPick(number);
        } else if ((pressed & PAD_CROSS) || KeyPressed(keys, SDL_SCANCODE_RETURN) ||
                   KeyPressed(keys, SDL_SCANCODE_KP_ENTER)) {
            TryPick(cursor);
        }
        swallowed |= raw;
    }
    if (keys != nullptr) {
        std::copy(keys, keys + SDL_SCANCODE_COUNT, key_previous);
    }
    // Buttons the menu took stay away from the game until let go.
    swallowed &= raw;
    GamePad__2.pad[0].button &= ~swallowed;
}

void ReaRoguelikeDraw() {
    if (!Enabled()) {
        return;
    }
    const bool toast_on = toast_until >= 0 && mgPortFrameCount() < toast_until;
    const bool evo_on = !menu_open && InCharacterMenu();
    if (!menu_open && !toast_on && !evo_on) {
        return;
    }
    const gfx::LogicalMapping mapping = gfx::GetUiMapping(gfx::kMainTarget);
    const int pixel = std::max(1, OverlayPixelSize(gfx::GetLogicalMapping(gfx::kMainTarget)));
    if (menu_open) {
        DrawLine(open_reason == "blessed chest" ? "BLESSED CHEST" : "LEVEL UP", mapping, pixel, 40.0f, 130.0f);
        DrawLine("Choose an upgrade.", mapping, pixel, 40.0f, 150.0f);
        KeepCursorVisible();
    }
    if (menu_open && Cards()) {
        static constexpr const char *kRarity[] = {"", "Common", "Rare", "Epic"};
        float y = 190.0f;
        for (int i = 0; i < offer_count; i++, y += 50.0f) {
            const ReaCard &card = offer[i];
            const int      have = levels[card.choice];
            char           line[160];
            std::snprintf(line, sizeof line, "%s %d. %s: %s +%d", i == cursor ? "-" : " ", i + 1, kRarity[card.levels],
                          kChoices[card.choice].name, card.levels);
            DrawLine(line, mapping, pixel, 40.0f, y);
            std::snprintf(line, sizeof line, "Lv %d to %d of %d: %s", have, have + card.levels, kChoices[card.choice].max_level,
                          EffectText(card.choice, have + card.levels).c_str());
            DrawLine(line, mapping, pixel, 72.0f, y + 20.0f);
        }
        DrawLine(std::string(cursor == offer_count ? "- " : "  ") + std::to_string(offer_count + 1) +
                     (offer_rerolled ? ". Reroll (used)" : ". Reroll (once)"),
                 mapping, pixel, 40.0f, y + 8.0f);
        DrawLine(std::string(cursor == offer_count + 1 ? "- " : "  ") + std::to_string(offer_count + 2) + ". Decide later, keep these cards" +
                     (banked > 0 ? " (" + std::to_string(banked) + " unspent)" : std::string()),
                 mapping, pixel, 40.0f, y + 32.0f);
        DrawLine("UP/DOWN MOVE  CROSS/ENTER PICK", mapping, pixel, 40.0f, y + 64.0f);
    } else if (menu_open) {
        if (scroll > 0) {
            DrawLine("   ...more above", mapping, pixel, 40.0f, 166.0f);
        }
        for (int i = scroll; i < kChoiceCount && i < scroll + kVisibleRows; i++) {
            const int  next = std::min(levels[i] + 1, kChoices[i].max_level);
            const bool maxed = levels[i] >= kChoices[i].max_level;
            char line[128];
            std::snprintf(line, sizeof line, "%s %d. %s Lv %d/%d: %s", i == cursor ? "-" : " ", i - scroll + 1, kChoices[i].name,
                          levels[i], kChoices[i].max_level,
                          maxed ? "MAX" : (levels[i] <= 0 ? EffectText(i, 1) : EffectText(i, levels[i]) + " to " + EffectText(i, next)).c_str());
            DrawLine(line, mapping, pixel, 40.0f, 190.0f + 28.0f * static_cast<float>(i - scroll));
        }
        if (kChoiceCount < scroll + kVisibleRows) {
            DrawLine(std::string(cursor == kChoiceCount ? "-" : " ") + " " + std::to_string(kChoiceCount - scroll + 1) + ". Decide later" +
                         (banked > 0 ? " (" + std::to_string(banked) + " unspent)" : std::string()),
                     mapping, pixel, 40.0f, 190.0f + 28.0f * static_cast<float>(kChoiceCount - scroll));
        }
        if (scroll + kVisibleRows < kRowCount) {
            DrawLine("   ...more below", mapping, pixel, 40.0f, 190.0f + 28.0f * static_cast<float>(kVisibleRows) - 8.0f);
        }
        DrawLine("UP/DOWN MOVE  CROSS/ENTER PICK", mapping, pixel, 40.0f, 190.0f + 28.0f * static_cast<float>(kVisibleRows) + 14.0f);
    }
    if (evo_on) {
        EvolutionListDraw(mapping, pixel);
    }
    if (toast_on) {
        DrawLine(std::string(toast_plain ? "" : "PICKED: ") + toast, mapping, pixel, 40.0f, 120.0f);
    }
}

int ReaLimitBreakDamageFor(int unbroken_damage, int level) {
    level = std::clamp(level, 0, 50);
    return std::max(1, static_cast<int>(static_cast<long long>(unbroken_damage) * level / 100));
}

int ReaLimitBreakDamage(int unbroken_damage) {
    return ReaLimitBreakDamageFor(unbroken_damage, Enabled() ? levels[static_cast<int>(ReaChoice::LimitBreak)] : 0);
}

bool ReaEngineeringRollFor(int level, int roll_0_99) { return roll_0_99 < std::clamp(level, 0, 50); }

float ReaEngineeringWear(CBattleCharaInfo *battle, int slot, float amount, float old_whp) {
    const float rate = battle->AddWhp(slot, amount);
    const int   level = Enabled() ? levels[static_cast<int>(ReaChoice::Engineering)] : 0;
    if (rate > 0.0f || old_whp <= 0.0f || level <= 0) {
        return rate;
    }
    const int roll = iRand(100);
    if (!ReaEngineeringRollFor(level, roll)) {
        CT_LOG_INFO(Dungeon, "rea engineering: weapon slot {} broke (roll {} vs {}%)", slot, roll, level);
        return rate;
    }
    COMMON_GAGE *gage = battle->GetNowAccessWHp(slot);
    if (gage == nullptr) {
        return rate;
    }
    gage->now = gage->max;
    toast_plain = true;
    toast_until = mgPortFrameCount() + kToastFrames;
    std::snprintf(toast, sizeof toast, "Engineering: weapon auto-repaired");
    CT_LOG_INFO(Dungeon, "rea engineering: weapon slot {} auto-repaired (roll {} vs {}%)", slot, roll, level);
    return gage->max != 0.0f ? gage->GetRate() : 0.0f;
}
// 0.0.0.37 blessing picks.
namespace {
int LevelOf(ReaChoice choice) { return Enabled() ? levels[static_cast<int>(choice)] : 0; }
} // namespace

float ReaRoguelikeLockOnScale() { return 1.0f + 0.02f * static_cast<float>(LevelOf(ReaChoice::LockOn)); }

float ReaLockOnDamage(float damage, int attacker, int monster_scene_no) {
    if ((attacker != 0 && attacker != 1) || damage <= 0.0f || MainChara__2 == nullptr || MainChara__2->lock_on == 0 ||
        MainChara__2->target_no != monster_scene_no) {
        return damage;
    }
    return damage * ReaRoguelikeLockOnScale();
}

float ReaRoguelikePickupScale() { return (20.0f + 2.0f * static_cast<float>(LevelOf(ReaChoice::Pickup))) / 20.0f; }

float ReaRoguelikeMoveSpeedScale() { return 1.0f + 0.03f * static_cast<float>(LevelOf(ReaChoice::MoveSpeed)); }

float ReaRoguelikeJumpScale() { return 1.0f + 0.05f * static_cast<float>(LevelOf(ReaChoice::Jump)); }

bool ReaBlessChestRoll(int roll_0_3) { return roll_0_3 == 0; }

void ReaBlessChests() {
    std::fill(std::begin(blessed), std::end(blessed), false);
    if (!BlessedChestsOn() || DngMainScene == nullptr || DngMainScene->battle_area.treasure_box == nullptr) {
        return;
    }
    CTreasureBoxManager *manager = DngMainScene->battle_area.treasure_box;
    int count = 0;
    for (int i = 0; i < TREASURE_BOX_MAX; i++) {
        const CTreasureBox &box = manager->box[i];
        if (box.state != TREASURE_BOX_STATE_UNOPENED || (box.flags & TREASURE_BOX_FLAG_MIMIC) != 0 ||
            box.item[0] == ITEM_ID_MAGIC_CRYSTAL || box.item[0] == ITEM_ID_MAP) {
            continue;
        }
        if (ReaBlessChestRoll(iRand(4))) {
            blessed[i] = true;
            count++;
        }
    }
    CT_LOG_INFO(Dungeon, "rea roguelike: {} blessed chest(s) on this floor", count);
    if (count > 0) {
        toast_plain = true;
        toast_until = mgPortFrameCount() + 2 * kToastFrames;
        std::snprintf(toast, sizeof toast, "%d blessed chest%s on this floor: look for the golden glow", count, count == 1 ? "" : "s");
    }
}

bool ReaChestGlowStart(const CTreasureBox *box, float *ambient) {
    if (!BlessedChestsOn() || DngMainScene == nullptr || DngMainScene->battle_area.treasure_box == nullptr) {
        return false;
    }
    const std::ptrdiff_t slot = box - DngMainScene->battle_area.treasure_box->box;
    if (slot < 0 || slot >= TREASURE_BOX_MAX || !blessed[slot]) {
        return false;
    }
    mgGetAmbient(ambient);
    const float   pulse = 0.75f + 0.25f * std::sin(static_cast<float>(mgPortFrameCount()) * 0.08f);
    sceVu0FVECTOR gold = {ambient[0] + 160.0f * pulse, ambient[1] + 110.0f * pulse, ambient[2], ambient[3]};
    mgSetAmbient(gold);
    return true;
}

int ReaBlessedChestStatus(int box_no, int old_state, int new_state) {
    if (box_no < 0 || box_no >= TREASURE_BOX_MAX || !blessed[box_no] || old_state != TREASURE_BOX_STATE_UNOPENED ||
        new_state == TREASURE_BOX_STATE_UNOPENED) {
        return new_state;
    }
    blessed[box_no] = false;
    if (!BlessedChestsOn()) {
        return new_state;
    }
    pending++;
    blessed_pending++;
    CT_LOG_INFO(Dungeon, "rea roguelike: blessed chest {} opened, pick queued ({} queued)", box_no, pending);
    return new_state;
}

void ReaBlessedChestMarkForTest(int box_no) {
    if (box_no >= 0 && box_no < TREASURE_BOX_MAX) {
        blessed[box_no] = true;
    }
}

int ReaRoguelikePendingForTest() { return pending; }

// 0.0.0.38 kill picks.

float ReaStreakScaleFor(int level, int stacks) {
    return 1.0f + 0.01f * static_cast<float>(std::clamp(level, 0, 10) * std::clamp(stacks, 0, kReaStreakMax));
}

int ReaRoguelikeStreak() {
    if (!Enabled() || Now() - streak_frame > kReaStreakFrames) {
        return 0;
    }
    return streak;
}

void ReaRoguelikeStreakTickForTest(int frames) { streak_offset += frames; }

void ReaOnMonsterKilled(int attacker) {
    if (!Enabled() || (attacker != 0 && attacker != 1)) {
        return;
    }
    const int now = Now();
    streak = now - streak_frame <= kReaStreakFrames ? std::min(kReaStreakMax, streak + 1) : 1;
    streak_frame = now;
    const int bloodlust = levels[static_cast<int>(ReaChoice::Bloodlust)];
    if (bloodlust > 0 && streak >= 2) {
        toast_plain = true;
        toast_until = now - streak_offset + 45; // 1.5 s at 30 Hz
        std::snprintf(toast, sizeof toast, "Streak x%d: +%d%% damage", streak, bloodlust * streak);
    }
    const int vampire = levels[static_cast<int>(ReaChoice::Vampire)];
    if (vampire > 0) {
        if (CBattleCharaInfo *battle = GetBattleCharaInfo()) {
            battle->AddHp_Point(static_cast<float>(vampire), 0.0f);
        }
    }
    CT_LOG_INFO(Dungeon, "rea roguelike: kill, streak {} (bloodlust {}, vampire {})", streak, bloodlust, vampire);
}
