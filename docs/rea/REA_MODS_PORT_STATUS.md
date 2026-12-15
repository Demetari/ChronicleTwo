# rea-mods features: port status (PC port)

Tornel kept two PC port lines on Xenomecca:
- `rea-0035` (pushed as `claude/project-thread-puyxyx`): the released line, 0.0.0.23 to 0.0.0.36. This is the main line.
- `rea-mods` (pushed as `claude/project-thread-puyxyx-rea-mods`): 30 "PORT_PLAN sec4" commits from Nov 3-5, written from
  the same upstream base and in parallel. Many redo main-line features under other names.

A straight merge gives 56 conflicts and two copies of the same systems, so each rea-mods feature is either
marked as already covered, or ported onto the main line on its own. Main line wins wherever both exist.

| rea-mods setting / commit | Status | Main-line equivalent or note |
|---|---|---|
| `audio.sound` 5.1 surround (3bedd702) | ported, 0.0.0.37 | |
| fish race raster (c9905321, 03f3010c) | ported, 0.0.0.37 | |
| `game.rea_red_loadbar` | covered | same name |
| `game.rea_wider_tilt` | covered | `game.rea_camera_pitch_85` |
| `game.rea_enemy_stats_25` | covered | `game.rea_mob_stats_125` |
| `game.rea_respawns`, `game.rea_no_kill_cap` | covered | main respawns (0.0.0.23) have no 25-kill stop |
| `game.rea_clip_range` | covered | `game.rea_monster_clip_x3` |
| `game.rea_guard_block` | covered | `game.rea_guard_all_block` (0.0.0.35a) |
| `game.rea_no_oneshot`, `game.rea_backstab`, `game.rea_damage_rescale` | covered | same names |
| `game.rea_camcol` | covered | `game.rea_camera_collide_all` |
| datapacks: logo colours, Max outfit, sewer no walls | covered | main has newer pack data (22f half walls) |
| `game.rea_backfloors` (+ pit) | covered | main is further along (0.0.0.30-0.0.0.35a) |
| `game.rea_drop_landing` | covered | 0.0.0.25a drop rescue |
| `game.rea_double_iframes` | covered | `game.rea_long_stun` (same x4 / x15 / x7) |
| `game.rea_lockon_bless` | ported, 0.0.0.37 | the Lock-On roguelike pick (+2% a level while locked on) |
| `game.rea_land_momentum`, `game.rea_air_attack` | to port | jump feel; main has `game.rea_jump` |
| `game.rea_auto_equip` | ported, 0.0.0.37 | by hand; hooked at the end of HumanMoveIF under `#ifdef PORT` |
| `game.rea_pickup_range` | ported, 0.0.0.37 | the Pickup roguelike pick (CPullItem::IsGet override in dng_pickup.cpp) |
| `game.rea_shop_bar` | ported, 0.0.0.37 | pairs with 0.0.0.36 shop sort |
| `game.rea_blessing` (35a38800) | ported, 0.0.0.37, reshaped | Rick chose to fold blessings into the roguelike picks: Max HP, Defense, Lock-On, Pickup, Move Speed and Jump are picks 7-12 (saved in `pc.rea_roguelike`, no `pc.blessings`). Chests: `game.rea_blessed_chests` blesses ~1 in 4 loot boxes; opening one keeps its loot and queues a pick (rea-mods emptied the box and applied a random blessing). Not ported: Attack Speed (never hooked in rea-mods) and the blessing chest on weapon level-up (a weapon level-up already opens the pick screen). |
| `game.rea_death_escape`, `game.rea_loot_x3` | ported, 0.0.0.37 | by hand from 7950a027 |
| `game.rea_guests`, `game.rea_full_start` | to port | replaces retail AutoSetMonster; must be rebuilt on the main line's respawn and mob-class code |
| `game.rea_lost_rescue` | ported, 0.0.0.37 | runs from the main line's ReaRespawnTick |
| `game.rea_ridepod_storage` (431ee0cafa1a; the commit message names a wrong hash) | ported, 0.0.0.37 | |
| `game.rea_relocator` | ported, 0.0.0.37 | tightens main's 800-unit respawn distance |
| `game.rea_bigfloors` | ported, 0.0.0.37 | 20x16 random floors; room count unchanged (rea-mods deferred it) |
| `game.rea_fog_view` | probably covered | 0.0.0.28 defaults set fog and map distance to 400% |
| `game.rea_climb`, `game.rea_rope_ladder` | to port | biggest one; catwalk collision still missing |
| `game.rea_sewer_photo_ideas` | ported, 0.0.0.37 (off) | pack only touches map.json and neta2.lst, so it stacks with sewer_nowalls; rndobj/chest photo hook still deferred |
| pool wading pack tweak (4a567e1e) | to check | main 0.0.0.26 already wades sewer water |
