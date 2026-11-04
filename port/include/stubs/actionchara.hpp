#pragma once

// PORT_PLAN sec4 step 12: CActionChara::CheckDamage helpers (guard / i-frames / no one-shot).
// Injected ahead of the fixed-up ps2 actionchara.cpp unit.
int PortReaGuarded(int guard_flag);
float PortReaGuardDamage(float damage, float critical_rate);
int PortReaGuardBreakClears();
float PortReaNoOneshot(float damage, int now_hp);
int PortReaIFrameMul(int retail_mul);