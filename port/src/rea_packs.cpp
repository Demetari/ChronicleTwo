#include "rea_packs.hpp"
#include <algorithm>

#include <random>
#include <system_error>

#include "platform/config.hpp"
#include "rea_mod.hpp"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

namespace {

std::filesystem::path ExecutableDirectory() {
#ifdef _WIN32
    wchar_t     buffer[MAX_PATH];
    const DWORD length = GetModuleFileNameW(nullptr, buffer, MAX_PATH);
    if (length > 0 && length < MAX_PATH) {
        return std::filesystem::path(buffer).parent_path();
    }
#endif
    std::error_code error;
    return std::filesystem::current_path(error);
}

} // namespace

std::pair<int, int> ReaHatShoeShuffle() {
    static const std::pair<int, int> pick = [] {
        std::random_device               device;
        std::uniform_int_distribution<> three(0, 2);
        const int                        hat = three(device);
        return std::pair<int, int>{hat, three(device)};
    }();
    return pick;
}

std::vector<std::filesystem::path> ReaPackNames() {
    std::vector<std::filesystem::path> names;
    const Config &config = ConfigGet();
    // 0.0.0.28: the logo colours and Max's black-and-white outfit are fixed parts of the mod, not settings; the
    // game.rea_logo_colors / game.rea_max_outfit keys stay in the config for dev use but are ignored here.
    if (!g_rea_force_retail && config.rea_mod) {
        names.emplace_back("logo_colors");
        names.emplace_back("max_outfit_C");
        // 0.0.0.29: Max's hat and boots shuffle at each start-up. Hat: black (pack 0), white, or green/purple;
        // boots: black (pack 0), green or purple. The overlays only replace the hat or boot texture pages.
        const auto [hat, shoe] = ReaHatShoeShuffle();
        if (hat > 0) {
            names.emplace_back("max_hat_" + std::to_string(hat));
        }
        if (shoe > 0) {
            names.emplace_back("max_shoe_" + std::to_string(shoe));
        }
    }
    if (ReaMod(&Config::rea_sewer_nowalls)) {
        names.emplace_back("sewer_nowalls");
    }
    if (ReaMod(&Config::rea_sewer_photo_ideas)) {
        names.emplace_back("sewer_photo_ideas");
    }
    return names;
}

std::vector<std::filesystem::path> ReaPackDirectories() {
    std::vector<std::filesystem::path> directories;
    const auto                         root = ExecutableDirectory() / "rea_packs";
    for (const auto &name : ReaPackNames()) {
        std::error_code error;
        if (std::filesystem::is_directory(root / name, error)) {
            directories.push_back(root / name);
        }
    }
    // PL-0.0.0.1 (Plunder & Lightning DC-merge lane): optional overlay packs, highest priority last. pl_dc1 holds
    // converted Dark Cloud 1 content, pl_retheme the P&L re-theme (text, textures). Absent folders are skipped,
    // so DC2 lanes that ship without them are unaffected.
    if (!g_rea_force_retail && ConfigGet().rea_mod) {
        for (const char *name : {"pl_dc1", "pl_retheme", "pl_systems"}) {
            std::error_code error;
            if (std::filesystem::is_directory(root / name, error)) {
                directories.push_back(root / name);
            }
        }
        // Original replacement asset packs: every rea_packs/pl_orig_* folder, sorted by name, loaded last (highest).
        std::vector<std::filesystem::path> orig;
        std::error_code                    scan_error;
        for (const auto &entry : std::filesystem::directory_iterator(root, scan_error)) {
            std::error_code entry_error;
            if (entry.is_directory(entry_error) && entry.path().filename().string().rfind("pl_orig_", 0) == 0) {
                orig.push_back(entry.path());
            }
        }
        std::sort(orig.begin(), orig.end());
        directories.insert(directories.end(), orig.begin(), orig.end());
    }
    return directories;
}
