#pragma once

// PORT_PLAN sec4 step 12: CActionChara::CheckDamage helpers (guard / i-frames / no one-shot).
// Injected ahead of the fixed-up ps2 actionchara.cpp unit.
int PortReaGuarded(int guard_flag);
float PortReaGuardDamage(float damage, float critical_rate);
int PortReaGuardBreakClears();
float PortReaNoOneshot(float damage, int now_hp);
int PortReaIFrameMul(int retail_mul);

// PORT_PLAN sec4 step 14 / #26 #27 #28 #29: HumanMoveIF / RunScript helpers.
void PortReaMaybeJump(float *move_velocity, int landed);
int PortReaClimbStep(float *move_velocity, int landed);
int PortReaClimbSuppressJump();
void PortReaRopeLadderArm(int charges);
int PortReaShouldLandCancel(int prog_no, float old_vx, float old_vy, float old_vz);
void PortReaNoteMoveProg(int landed, int prog_no);
int PortReaAirKeepArc(int landed, int prog_no);
void PortReaAutoEquipBar(class CBattleCharaInfo *battle);

// PORT_PLAN sec4 step 18 / R2: move-speed blessing multiplier on HumanMoveIF velocity.
void PortReaApplyMoveSpeedBless(float *move_velocity);
