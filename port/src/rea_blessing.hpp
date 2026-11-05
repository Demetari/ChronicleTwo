#pragma once

// PORT_PLAN sec4 step 18 / #30 R1 R2 R7: blessing chest levels (port-side JSON, not UDM bytes).
// Gated by game.rea_blessing (master) plus per-effect keys (rea_jump / rea_pickup_range / rea_lockon_bless).

#include <string>
#include <string_view>

// CTreasureBox::flags bit marking a REA blessing chest (unused by retail).
constexpr int kReaTreasureBoxFlagBlessing = 0x400;

enum class ReaBlessingKind : int {
    MaxHp = 0,       // Max HP +10 (applied to CHARA_DATA::hp.max)
    Defense = 1,     // Defence +2
    LockOn = 2,      // Lock-on damage level +1 (+2%/lvl while locked on)
    Jump = 3,        // Jump blessing level +1 (air jumps / height bands)
    Pickup = 4,      // Pickup range level +1
    MoveSpeed = 5,   // Move speed level +1
    AttackSpeed = 6, // Attack speed level +1 (stored; motion apply TODO)
    Count = 7,
};

struct ReaBlessingLevels {
    int max_hp = 0;
    int defense = 0;
    int lockon = 0;
    int jump = 0;
    int pickup = 0;
    int move_speed = 0;
    int attack_speed = 0;
};

ReaBlessingLevels &ReaBlessingState();
void ReaBlessingReset();
void ReaBlessingSet(const ReaBlessingLevels &levels);

int ReaBlessingJumpLevel();
int ReaBlessingPickupLevel();
int ReaBlessingLockOnLevel();
int ReaBlessingMoveSpeedLevel();
int ReaBlessingAttackSpeedLevel();

// Move speed multiplier from blessing level: 1 + 0.03*L, L capped at 40.
float ReaBlessingMoveSpeedMul(int level);

// Applies one upgrade: bumps the level and, for MaxHp/Defense, mutates live CHARA_DATA when available.
void ReaBlessingApplyChoice(ReaBlessingKind kind);

// Rolls three distinct random kinds into out[3]; returns how many were written (0-3).
int ReaBlessingRollChoices(ReaBlessingKind out[3]);

// After retail AutoSetTreasureBox placed floor boxes: convert ~1/3 of non-mimic loot boxes.
void ReaBlessingMaybeFloorChest();

// R1: spawn a blessing chest beside the player (weapon level-up).
void ReaBlessingSpawnAtPlayer();

// When a blessing-flagged box is opened (state cleared), roll 3 and apply one at random.
// Full trap-chest 3-choice menu (msgs 2200/2213) is deferred; this lands the upgrade.
void ReaBlessingOnTreasureOpened(int box_index);

// Injected from event_func _SET_TB_STATUS: apply blessing when an unopened blessing box changes state.
void ReaBlessingNotifyTbStatus(int box_index, int old_state, int new_state);

// Multiply horizontal move_velocity by move-speed blessing (HumanMoveIF inject).
void PortReaApplyMoveSpeedBless(float *move_velocity);

// Port-side JSON (SaveDocument pc.blessings / unit tests).
std::string ReaBlessingToJson(const ReaBlessingLevels &levels);
bool ReaBlessingFromJson(std::string_view text, ReaBlessingLevels &levels);
