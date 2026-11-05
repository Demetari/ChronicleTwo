#include "common.h"

#include "rea_guests.hpp"

#include <cstdlib>
#include <cstring>

#include "dng_event.hpp"
#include "dng_main.hpp"
#include "log/log.hpp"
#include "mg_math.hpp"
#include "monster.hpp"
#include "monster_memory.hpp"
#include "platform/config.hpp"
#include "rea_mod.hpp"
#include "scene.hpp"

namespace {

struct GuestSpec {
    s16 id;
    s16 home_dungeon;
};

constexpr GuestSpec kGuestPool[] = {
    {0, 0},  // Sewer Rat
    {4, 0},  // Vanguard
    {8, 0},  // Froggy
    {24, 0},  // Baron Balloon
    {32, 0},  // Turtle
    {36, 0},  // Clown
    {60, 0},  // NightStalker
    {204, 0},  // Darkness
    {20, 1},  // Hunter Fox
    {28, 1},  // Tortoise
    {40, 1},  // Tigriff
    {44, 1},  // Pixie
    {45, 1},  // Sylph
    {52, 1},  // Himarra
    {56, 1},  // Gyumo
    {72, 1},  // Spider Lady
    {76, 1},  // Fire Element
    {80, 1},  // Ice Element
    {93, 1},  // Spirit Flyer
    {100, 1},  // Pumpkinhead
    {101, 1},  // Zucky
    {108, 1},  // Man-Eating Grass
    {109, 1},  // Cursed Rose
    {140, 1},  // Moler
    {144, 1},  // Killer Snake
    {176, 1},  // Skeleton Soldier
    {192, 1},  // Face of Prajna
    {49, 2},  // Elfas
    {53, 2},  // Balalla
    {57, 2},  // Blumo
    {64, 2},  // Dragon
    {85, 2},  // Thunder Spirit
    {89, 2},  // Water Spirit
    {92, 2},  // Wind Element
    {96, 2},  // Masked Tribesman
    {104, 2},  // Mummy
    {112, 2},  // Fire Gemron
    {116, 2},  // Ice Gemron
    {120, 2},  // Thunder Gemron
    {124, 2},  // Wind Gemron
    {128, 2},  // Holy Gemron
    {132, 2},  // Nikapous
    {133, 2},  // Iron Mask
    {136, 2},  // Ram
    {156, 2},  // Dog Statue
    {160, 2},  // Ivanoff
    {168, 2},  // Golem
    {196, 2},  // Smiling Fairy
    {197, 2},  // Heat Fairy
    {200, 2},  // Crescent Baron
    {208, 2},  // Priest of Rama
    {209, 2},  // Sleeber
    {1, 3},  // Beach Rat
    {5, 3},  // Neo Vanguard 
    {9, 3},  // Geron
    {29, 3},  // Sea Tortoise
    {30, 3},  // Star Tortoise
    {33, 3},  // Fintol
    {34, 3},  // Arkerath
    {61, 3},  // Ragstink
    {73, 3},  // Shiva
    {84, 3},  // Zappy
    {88, 3},  // Aqua Element
    {141, 3},  // Sand Moler
    {145, 3},  // Sea Serpent
    {148, 3},  // Goyone
    {152, 3},  // Auntie Medusa
    {153, 3},  // Fat Naga
    {157, 3},  // Coral Dog
    {164, 3},  // Statue
    {177, 3},  // Hornhead
    {180, 3},  // Master Jacket
    {184, 3},  // Captain
    {185, 3},  // Blackbeard
    {188, 3},  // Corsair
    {189, 3},  // Zombie Pirate
    {205, 3},  // Sooty
    {21, 4},  // Red Fox
    {22, 4},  // Rifle Wolf
    {37, 4},  // Griffon Soldier
    {41, 4},  // Chimera
    {65, 4},  // Red Dragon
    {69, 4},  // Burger
    {77, 4},  // Fire Spirit
    {81, 4},  // Ice Spirit
    {97, 4},  // Lava Runner
    {113, 4},  // Fire Gundron
    {117, 4},  // Ice Gundron
    {121, 4},  // Thunder Gundron
    {125, 4},  // Wind Gundron
    {129, 4},  // Holy Gundron
    {137, 4},  // Savage Ram
    {149, 4},  // Steam Goyone
    {161, 4},  // Magmanoff
    {165, 4},  // Living Armor
    {169, 4},  // Rave Golem
    {172, 4},  // Bone Lord
    {173, 4},  // Flaming Nail
    {181, 4},  // Heat Wear
    {193, 4},  // Alexander
    {201, 4},  // Stick Joe
    {212, 4},  // Arthur
    {220, 4},  // Bomber Head
    {221, 4},  // Triple Cracker
    {2, 5},  // Castle Eater
    {6, 5},  // Vanguard Mk 2
    {26, 5},  // Count Balloon
    {38, 5},  // Evil Performer
    {42, 5},  // Leogriff
    {50, 5},  // Moonflowephant
    {62, 5},  // Leach
    {66, 5},  // Earth Dragon
    {70, 5},  // Stormy
    {86, 5},  // Thunder Ghost
    {90, 5},  // Rain Ghost
    {94, 5},  // Storm Ghost
    {105, 5},  // Bundy
    {114, 5},  // Fire Drake
    {118, 5},  // Ice Drake
    {150, 5},  // Moon Goyone
    {154, 5},  // Miss Gourgon
    {158, 5},  // Toy Rock
    {166, 5},  // Guardia
    {170, 5},  // Rock Taster
    {174, 5},  // Evil Nail
    {178, 5},  // Silver Gear
    {182, 5},  // Skull Chief
    {202, 5},  // Moon Joe
    {210, 5},  // Crow Priest
    {213, 5},  // Lancer
    {224, 5},  // Club
    {225, 5},  // S. Club
    {228, 5},  // Heart
    {229, 5},  // S. Heart
    {232, 5},  // Spade
    {233, 5},  // S. Spade
    {236, 5},  // Diamond
    {237, 5},  // S. Diamond
    {240, 5},  // Joker
    {241, 5},  // S. Joker
    {3, 6},  // Death Mouse
    {10, 6},  // Gamal
    {11, 6},  // Putos
    {23, 6},  // Smiling Wolf
    {27, 6},  // Duke Balloon
    {31, 6},  // Ebony Tortoise
    {35, 6},  // Bolter
    {39, 6},  // Dark Alchemist
    {46, 6},  // Faerie
    {47, 6},  // Imp
    {51, 6},  // Behemoth
    {54, 6},  // Stormflower
    {58, 6},  // Cabuble
    {59, 6},  // Minotaurus
    {63, 6},  // Wraith
    {67, 6},  // Tiamat
    {71, 6},  // Ladha
    {74, 6},  // Spider Lady
    {75, 6},  // Bambamchoo
    {78, 6},  // Fire Ghost
    {79, 6},  // Magma Servant
    {82, 6},  // Snow Ghost
    {83, 6},  // Snow Servant
    {87, 6},  // Thunder Servant
    {91, 6},  // Tempest Servant
    {95, 6},  // Wind Servant
    {98, 6},  // Stone Guard
    {99, 6},  // Last Guardian
    {102, 6},  // Mallone
    {103, 6},  // Scarecrow
    {106, 6},  // Ghoul
    {107, 6},  // Revenant
    {110, 6},  // Dark Flower
    {111, 6},  // Mystery Plant
    {115, 6},  // Fire Wyrm
    {119, 6},  // Ice Wyrm
    {122, 6},  // Thunder Drake
    {123, 6},  // Thunder Wyrm
    {126, 6},  // Wind Drake
    {127, 6},  // Wind Wyrm
    {130, 6},  // Holy Drake
    {131, 6},  // Holy Wyrm
    {134, 6},  // Ummagumma
    {135, 6},  // Incuder
    {138, 6},  // Ram Z
    {139, 6},  // Bandou
    {142, 6},  // Mine Moler
    {143, 6},  // Busy Moler
    {146, 6},  // Sand Dragon
    {147, 6},  // Dead Rope
    {151, 6},  // Mariner
    {155, 6},  // Mrs. Gourgon
    {159, 6},  // Cerberus
    {162, 6},  // Rock Face
    {163, 6},  // Iwanosuke
    {167, 6},  // Dark Keeper
    {171, 6},  // Titan
    {175, 6},  // Bone King
    {179, 6},  // Platinum Gear
    {186, 6},  // Whitebeard
    {187, 6},  // Oyakata
    {190, 6},  // Ore Robber
    {191, 6},  // Elite Corsair
    {194, 6},  // Face of Yaksa
    {195, 6},  // Demon Puppet
    {198, 6},  // Fairy Helper
    {199, 6},  // Hell Fairy
    {203, 6},  // Moonlight Hulk
    {206, 6},  // Darker
    {207, 6},  // Shadow
    {211, 6},  // Garuda
    {214, 6},  // Iron Spear
    {215, 6},  // Flying Steel
    {222, 6},  // Danger Bomb
    {223, 6},  // Sweet Dynamite
    {226, 6},  // R. Club
    {227, 6},  // RSF Club
    {230, 6},  // R. Heart
    {231, 6},  // RSF Heart
    {234, 6},  // R. Spade
    {235, 6},  // RSF Spade
    {238, 6},  // R. Diamond
    {239, 6},  // RSF Diamond
    {242, 6},  // R. Joker
    {243, 6},  // RSF Joker
};
constexpr int kGuestPoolCount = sizeof(kGuestPool) / sizeof(kGuestPool[0]);

int g_guest_id = -1;
int g_guest_refer = -1;

int FreeReferSlots() {
    if (ActiveMonster == nullptr) {
        return 0;
    }
    int free = 0;
    for (int i = 0; i < MONSTER_REFER_MAX; ++i) {
        if (ActiveMonster->refer[i].id < 0) {
            ++free;
        }
    }
    return free;
}

bool AlreadyLoaded(int id) {
    return ActiveMonster != nullptr && ActiveMonster->SearchBaseIndex(id) >= 0;
}

void PadLocate() {
    if (!ReaMod(&Config::rea_full_start) || ActiveMonster == nullptr) {
        return;
    }
    auto &locate = ActiveMonster->locate;
    if (locate.num <= 0) {
        return;
    }
    const int target = kReaFullStartTarget;
    if (locate.num >= target) {
        return;
    }
    const int base = locate.num;
    while (locate.num < target && locate.num < MONSTER_LOCATE_MAX) {
        const int src = locate.num % base;
        locate.monster_id[locate.num] = locate.monster_id[src];
        locate.param[locate.num] = locate.param[src];
        locate.num++;
    }
}

void TryPreloadGuest() {
    g_guest_id = -1;
    g_guest_refer = -1;
    if (!ReaMod(&Config::rea_guests) || ActiveMonster == nullptr || DngMainScene == nullptr) {
        return;
    }
    auto &locate = ActiveMonster->locate;
    if (locate.num < kReaGuestMinLocate) {
        return;
    }
    if (FreeReferSlots() <= 0) {
        return;
    }
    const int dungeon = DngSaveDataDungeon ? DngSaveDataDungeon->stage_id : -1;
    mgCMemory *memory = DngMainScene->GetStack(3);
    if (memory == nullptr) {
        return;
    }
    for (int attempt = 0; attempt < 12; ++attempt) {
        const GuestSpec &spec = kGuestPool[std::rand() % kGuestPoolCount];
        if (spec.home_dungeon == dungeon) {
            continue;
        }
        if (AlreadyLoaded(spec.id)) {
            continue;
        }
        if (!ActiveMonster->EntryRefer(spec.id, memory)) {
            continue;
        }
        g_guest_id = spec.id;
        g_guest_refer = ActiveMonster->SearchBaseIndex(spec.id);
        CT_LOG_INFO(Dungeon, "rea: guest preload id {} (home {})", g_guest_id, spec.home_dungeon);
        return;
    }
}

void CopyHostCombatStats(CActiveMonster *monster, int host_id) {
    BASE_MONSTER_TBL *host = ActiveMonster->GetReferPtr2(host_id);
    if (host == nullptr || monster == nullptr) {
        return;
    }
    monster->max_life = monster->life = host->life;
    monster->attack = host->attack;
    monster->defense = host->defense;
}

bool RollGuest() {
    if (!ReaMod(&Config::rea_guests) || g_guest_refer < 0) {
        return false;
    }
    return ReaGuestsShouldSwap(std::rand() % kReaGuestRateDenom);
}

} // namespace

bool ReaGuestsShouldSwap(int roll, int rate) { return roll >= 0 && roll < rate; }

int ReaGuestsPadCount(int locate_num, int target, int locate_max) {
    if (locate_num <= 0) {
        return 0;
    }
    if (locate_num >= target) {
        return locate_num;
    }
    return target < locate_max ? target : locate_max;
}

void ReaGuestsAfterLoad() {
    PadLocate();
    TryPreloadGuest();
}

void ReaGuestsAutoSetMonster() {
    if (ActiveMonster == nullptr) {
        return;
    }

    DngMainScene->battle_area.battle_clear = false;
    const int dungeon = DngSaveDataDungeon->stage_id;
    const int floor_id = DngSaveDataDungeon->floor_id[DngSaveDataDungeon->stage_id];
    int       spawn_count = ActiveMonster->locate.num;
    if (spawn_count > PortMonsterActiveLimit()) {
        spawn_count = PortMonsterActiveLimit();
    }

    float event_point[4];
    float event_extra[4];
    GetDungeonEventPoint(event_point, &event_extra[3], DUNGEON_EVENT_POINT_WAY_32);
    event_point[3] = 1.0f;

    const int gate_key = GetGateKeyIndex(dungeon, floor_id);
    bool      key_pending = gate_key != -1;

    for (int i = 0; i < spawn_count; ++i) {
        bool placed = false;
        do {
            float position[4];
            float direction[4];
            if (SearchMapFlatPosition(position, &AutoMapGen) == 0) {
                continue;
            }
            std::rand();
            direction[0] = direction[1] = direction[2] = 0.0f;
            direction[3] = 0.0f;
            if (mgDistVector(event_point, position) <= 520.0f || CheckObjectPutArea(position) == 0) {
                continue;
            }

            const int base_id = ActiveMonster->locate.monster_id[i];
            if (base_id >= MONSTER_ID_MIMIC_FIRST && base_id <= MONSTER_ID_MIMIC_LAST) {
                placed = true;
                continue;
            }

            int  refer = ActiveMonster->SearchBaseIndex(base_id);
            bool as_guest = false;
            if (refer >= 0 && RollGuest()) {
                refer = g_guest_refer;
                as_guest = true;
            }
            if (refer < 0) {
                continue;
            }

            CActiveMonster *monster = ActiveMonster->SetActiveMonster(refer, position, direction, -1);
            if (monster == nullptr) {
                continue;
            }
            placed = true;
            monster->locate_param = ActiveMonster->locate.param[i];
            if (as_guest) {
                CopyHostCombatStats(monster, base_id);
            }
            // Key fix (v0016): guest must never carry the gate key.
            if (key_pending && !as_guest) {
                monster->gate_key = static_cast<s16>(gate_key);
                key_pending = false;
            }
        } while (!placed);
    }

    // If every placement was a guest (unlikely), drop the key on the first live non-guest; else first live.
    if (key_pending) {
        CActiveMonster *fallback = nullptr;
        for (int i = 0; i < PortMonsterActiveLimit() && i < MONSTER_ACTIVE_MAX; ++i) {
            CActiveMonster *m = ActiveMonster->active[i];
            if (m == nullptr || m->state != ACTIVE_MONSTER_LIVE) {
                continue;
            }
            if (fallback == nullptr) {
                fallback = m;
            }
            if (m->monster_id != g_guest_id) {
                m->gate_key = static_cast<s16>(gate_key);
                key_pending = false;
                break;
            }
        }
        if (key_pending && fallback != nullptr) {
            fallback->gate_key = static_cast<s16>(gate_key);
        }
    }

    PortMonsterLogPlaced(spawn_count);
}
