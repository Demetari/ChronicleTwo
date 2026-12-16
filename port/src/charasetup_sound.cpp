#include "common.h"

#include <array>
#include <cstdlib>
#include <format>
#include <span>
#include <string>

#include "bounded_text.hpp"
#include "charasetup.hpp"
#include "userdata.hpp"
#include "rea_packs.hpp"

#include <filesystem>

namespace {

/**
 * Bytes of the smallest sound path a caller passes (the event script's character sound lookup).
 */
constexpr std::size_t kSoundPathCapacity = 0x28;

} // namespace

// Retail formats the ridepod's sound through "%s" from a name GetRoboSoundFileName leaves unwritten when
// the arm has no part record, and writes every path without a bound.
PORT_OVERRIDE void GetCharacterSnd(CUserDataManager *user_data, int unit, char *path) {
    if (path == nullptr) {
        return;
    }
    path[0] = '\0';
    if (user_data == nullptr) {
        return;
    }
    std::string sound;
    if (unit == USER_CHARA_MAX) {
        const CHARA_DATA *chara = user_data->GetCharaDataPtr(unit);
        if (chara == nullptr) {
            return;
        }
        const int item_no = chara->equip[CHARA_EQUIP_SUB].item_no;
        if (item_no < 0x16 || item_no > 0x28) {
            sound = "snd2/chara/CH_000.sound.json";
        } else {
            sound = std::format("snd2/chara/CH_{:03}.sound.json", item_no - 0x16);
        }
    }
    if (unit == USER_CHARA_MONICA) {
        sound = "snd2/chara/CH_020.sound.json";
    }
    if (unit == USER_CHARA_ROBO) {
        std::array<char, 0x40> name{};
        user_data->robo_data.parts[ROBO_PART_ARM].GetRoboSoundFileName(name.data());
        if (name[0] != '\0') {
            sound = std::format("snd2/chara/{}.sound.json", bounded_text::View(name.data(), name.size()));
        }
    }
    // PL-0.0.0.18: P&L voice slot. A pack may ship snd2/chara/PL_<bank> (recorded Plunder / Wren lines); when one
    // exists it replaces the stock bank, else the stock DC2 bank plays. PL_VOICE=0 keeps stock. No bank ships yet.
    if (!sound.empty() && unit != USER_CHARA_ROBO) {
        static const bool off = [] { const char *e = std::getenv("PL_VOICE"); return e && e[0] == '0'; }();
        const std::string base = sound.substr(sound.rfind('/') + 1);
        const std::string pl = "snd2/chara/PL_" + base;
        if (!off && pl.size() < kSoundPathCapacity) {
            for (const auto &dir : ReaPackDirectories()) {
                std::error_code ec;
                if (std::filesystem::exists(dir / "snd2" / "chara" / ("PL_" + base), ec)) { sound = pl; break; }
            }
        }
    }
    if (!sound.empty()) {
        bounded_text::Copy(std::span(path, kSoundPathCapacity), sound);
    }
}
