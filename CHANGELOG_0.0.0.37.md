# Dark Cloud 2 PC Port 0.0.0.37 (TEST)

Lane: **PC port**. The PS2 ISO mod has no matching build: surround and the fish race fix are PC-only, and the PS2 ISO mod still waits on the v35 crash hunt.

## New
- **5.1 surround** (Options > Audio > Sound output: Stereo / Surround, `audio.sound`). Surround upmixes the stereo mix to 5.1 and applies live. A device with fewer speakers folds it back down. From Tornel's rea-mods work.
- **Fish race underwater wobble** now draws. The race already ran, but its full-screen water raster drew nothing on PC. It now builds retail's 48-row strip natively. From Tornel's rea-mods work.

- **Shop bar unload** (`game.rea_shop_bar`, on; PS2 ISO mod 0.0.0.22c): opening a shop moves your six action-bar items into the bag, so you can sell or sort them; closing the shop puts them back. From Tornel's rea-mods work.
- **Ridepod storage early** (`game.rea_ridepod_storage`, on): the bag has its expanded Ridepod size (144) from the start, without waiting for Steve. Applies to new games and to saves when they load. From Tornel's rea-mods work.
- **Big floors** (`game.rea_bigfloors`, on; PS2 ISO mod 0.0.0.20): random dungeon floors are laid out on a 20x16 grid instead of 14x14, the size retail already uses for its fixed starting floors. The number of rooms is unchanged for now, so floors are more spread out. Needs a playtest, back floors included; turn it off in Options if a floor misbehaves. From Tornel's rea-mods work.
- **Escape Powder saves you** (`game.rea_death_escape`, on): if a hit would kill you in a dungeon and an Escape Powder is on the active item bar, it is used and you return to town with 1 HP instead of dying. The PS2 mod's "lose half your loot" part is not in yet. From Tornel's rea-mods work.
- **x3 loot** (`game.rea_loot_x3`, on; PS2 ISO mod): monsters drop 3x money, their first item about 3x as often (1 in 2 instead of 1 in 6), and always their second item. From Tornel's rea-mods work.
- **Auto-equip item bar** (`game.rea_auto_equip`, on; PS2 ISO mod 0.0.0.20): while you walk, an empty slot on the active item bar takes the first item from your bag that can go there and isn't on the bar already. From Tornel's rea-mods work.
- **Lost monster rescue** (`game.rea_lost_rescue`, on): once a second, a monster that is outside the floor or has fallen 300+ units below you (two checks in a row) is moved back to a free spot on the floor, at least 300 units from you. Boss floors are skipped. From Tornel's rea-mods work. (TEST fix: the first build read the floor grid wrongly and kept moving healthy monsters, 130 times in one short run; it now reads the grid the way the game does, and skips a rescue rather than dropping a monster on you when no spot is free.)
- **Respawn spacing** (`game.rea_relocator`, on; PS2 ISO mod 0.0.0.20 relocator fix): respawns appear at least 2608 units from you (was 800) and within 2000 units of your height, so they never land on top of you or on a far-off ledge. On small floors this can mean fewer respawns; check during the playtest. From Tornel's rea-mods work.
- **Sewer photo ideas** (`game.rea_sewer_photo_ideas`, **off** by default, restart to apply): a datapack that adds Donny photo targets in the Underground Water Channel and five new idea names (Memo, Spring Water, Iron Door, Treasure Chest, Pump). Off because photographing chests and random objects still needs a code hook. From Tornel's rea-mods work.
- **Blessings are now roguelike picks** (Rick chose "Fold into roguelike picks"; one system, one save). The level-up pick screen gains six picks from Tornel's rea-mods blessings:
  - **Max HP**: +10 max HP for the character you're playing (20 levels, never above 999).
  - **Defense**: +2 defence for the character you're playing (20 levels).
  - **Lock-On**: +2% damage per level to the monster you're locked on to (40 levels).
  - **Pickup**: +10% pickup range per level for coins, items and orbs (40 levels).
  - **Move Speed**: +3% run speed per level (20 levels; rea-mods allowed 40, which is +120%).
  - **Jump**: +5% jump height per level (10 levels).
  The pick screen now scrolls (8 rows shown) and number keys 1-8 pick the row at that place. The Character menu list (Triangle / Y) shows all 13.
- **Blessed chests** (`game.rea_blessed_chests`, on; needs the roguelike system): about 1 in 4 floor chests is blessed (never mimics, the Map or the Magic Crystal). Opening one still gives its loot and also opens the pick screen ("Blessed chest! Choose an upgrade."). Blessed chests glow gold, and each floor starts with a note saying how many it has.
- **Upgrade cards** (`game.rea_pick_cards`, on): a level-up now offers 3 random upgrades instead of the whole list, so every run builds differently. Common is +1 level (70%), Rare +2 (24%) and Epic +3 (6%). Blessed chests give only Rare (70%) or Epic (30%). You get one reroll a pick, and "Decide later" keeps the same cards. Upgrades you already own come up a little more often. Off brings back the full list, +1 level a pick.

## QA fixes from Rick's first playtest
- **Jump is Square (Space on keyboard), and items moved to L2 (Q or E)** in dungeons. Before, one Square press could jump and eat a bread at the same time. Space still confirms in menus, and towns are unchanged. To swap the two buttons: PC SETTINGS > "Jump / item buttons" (`game.rea_jump_on_square`). L2 no longer swings the camera behind Max in dungeons; Cross still does.
- **Backflip (R1 + Square) travels backwards and works while guarding.** Before, it went straight up, and holding R1 first stopped it completely.
- **Monsters no longer pop in and out as you walk** (`game.rea_wide_view`, on). The original game only shows and moves monsters within 4 map cells' walk of you, so on a floor of 21-28 monsters only 2-5 were ever shown (0.0.0.36 did this too). That reach is now 40 cells: 20-25 monsters shown instead of 2-5, frame time about 8 ms instead of 4 ms (60 FPS needs under 16.7). Max dies about 20% sooner standing still, since more monsters are awake.
- **Auto-equipped items show their icon** on the item bar (they showed only a count).
- **The pick screen no longer leaves ghost text behind the list** when you scroll.
- **Every level-up said "Blessed chest"**: fixed. The pick screen title no longer shows "?" for "!".
- **Monsters no longer teleport around the map.** The lost monster rescue misread the floor grid and moved monsters up to 160 times a floor; now 0 in the same runs.

## Fixed
- **The PC port builds again outside Tornel's machine.** It pointed at an engine (Kazarov) commit that only existed there. The build now uses the public engine plus two small REA patches in `tools/kazarov-patches`, applied automatically:
  - press-to-join (from 0.0.0.28): a controller becomes a player on its first button or stick input, so an idle paired pad (the 8BitDo) can't take Player 1 from the pad in your hand;
  - the 0.0.0.28 keyboard/mouse defaults: middle mouse guards (R1), R3 stays on B, zoom reset unbound.
- `input.gamepad_backend` (auto / hidapi / xinput / rawinput) is kept as a port setting; it needs a restart.
- Two tests still expected retail defaults (save schema 1, More monsters off) and now follow the REA defaults.

## Not in this build
- The rea-mods Attack Speed blessing: rea-mods never hooked it up, so there is nothing to port yet.
- The remaining rea-mods features (guests, climb and rope ladder, big floors, Ridepod storage and more) were written in parallel with 0.0.0.23-0.0.0.36 and often duplicate them. They are being ported one at a time; see docs/rea/REA_MODS_PORT_STATUS.md.

## Test status
- Built on Linux (clang 20, Debug). 2,017 unit tests pass. Four older suites fail here (town eye camera, texture keys, present, memory card seek); none touch this build's changes. Not yet played.
