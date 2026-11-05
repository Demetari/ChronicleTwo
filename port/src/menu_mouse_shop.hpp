#pragma once

class CMenuKeyFunc;

// Called before the shop reads its retail navigation and action buttons.
void MenuMouseShopTick(CMenuKeyFunc &keys);

// PORT_PLAN sec4 step 17 / #38: PS2 22c shop action-bar unload/restore.
void ReaShopBarUnload();
void ReaShopBarRestore();
