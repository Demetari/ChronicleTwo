#pragma once

// REA mod (PC port 0.0.0.37, from rea-mods 7950a027; PORT_PLAN #12): Escape Powder auto-use on fatal dungeon damage.
// Gated by game.rea_death_escape under game.rea_mod. Half-loot bag trim deferred (see READY).

class CActionChara;

void ReaDeathEscapeClear();
bool ReaDeathEscapePending();
// Returns true when death was converted into a town escape (caller must not run death).
bool ReaDeathEscapeTry(CActionChara *chara);
