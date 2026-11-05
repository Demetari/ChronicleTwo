#pragma once

#include <runscript_opcodes.hpp>

class CScene;

/**
 * Selects the scene used by the active monster's retail script callbacks.
 */
void PortSetMonsterScriptScene(CScene *scene);

// game.monster_clip_scale: multiplies every monster's draw distance.
float PortMonsterClipScale();

// game.rea_loot_x3
float PortReaLootMoneyRate();
bool  PortReaLootItemRoll(int roll);
bool  PortReaLootSecondRoll(int roll);
