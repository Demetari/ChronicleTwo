#pragma once

#include <string>
#include <string_view>

#include "log/log_config.hpp"
#include "platform/settings.hpp"

// Native gameplay always runs at the NTSC field rate, independently of configuration.
inline constexpr double kConfigTickRateDefault = 60.0;

enum class ConfigAspect {
    Auto,
    FourThree,
};

// input.dualsense_haptics: what a DualSense's actuators play (see dualsense_haptics.hpp).
enum class ConfigHaptics {
    Off,       // Classic rumble only.
    Vibration, // The game's own vibration, played on the actuators.
    Full,      // Also camera quakes and the effects of the player, battles and monsters.
};

// video.render_thread: which thread runs device work. The environment (DC2_RENDER_THREAD, KZ_RENDER_THREAD)
// overrides it, and headless and screenshot runs always use off.
enum class ConfigRenderThread {
    Off,
    Lockstep,
    Async,
};

struct Config : HostSettings {
    bool               interpolation = true;
    ConfigRenderThread render_thread = ConfigRenderThread::Async;
    bool               debug_mode = false;
    bool               autosave = true;
    // game.quick_loadout_title "plate": the quick loadout's title on a plate like the EXP gauge's, not on a bar.
    bool quick_loadout_plate = false;
    // game.skip_intro: boots past the Sony Computer Entertainment text, the copyright notice and the Level-5 logo.
    bool skip_intro = false;
    // game.auto_use_event_item: an event that asks for one item the bag holds is handed it without the item picker.
    bool auto_use_event_item = false;
    // game.floor_info_monsters: Triangle on a dungeon floor's information lists its monsters and their drops.
    bool floor_info_monsters = false;
    // game.rea_mod: master switch for every game.rea_* change; off restores retail behaviour for all of them
    bool rea_mod = true;
    // game.rea_drops_60s: dropped ABS, coins and items stay 60 seconds (3600 ticks) before despawning instead of 3-5 seconds
    bool rea_drops_60s = true;
    // game.rea_minimap_opacity: REA mod: minimap backdrop alpha 0x18 and tile alpha 0x20 (retail 0x60/0x80).
    bool rea_minimap_opacity = true;
    // game.rea_abs_3x: REA mod: every ABS gain is multiplied by 3.
    bool rea_abs_3x = true;
    // game.rea_stack_255: REA mod: stackable items' stack, owned and bar caps rise to 255 when the item table loads (never lowered).
    bool rea_stack_255 = true;
    // game.rea_red_loadbar: REA quick-win: red loading bar (default ON)
    bool rea_red_loadbar = true;
    // game.rea_wider_tilt: REA mod: camera tilt reaches +/-85 deg (eye) / +/-85 height, and does not spring back to a rest angle.
    bool rea_wider_tilt = true;
    // game.rea_camcol: REA mod: CheckGround vertical probe covers +/-85 with margin 15 (PS2 22d/22e camcol; pairs with wider tilt).
    bool rea_camcol = true;
    // game.rea_shop_bar: REA mod: action-bar items move into the bag while a shop is open, restored on close (PS2 0.0.0.22c).
    bool rea_shop_bar = true;
    // game.rea_blessing: REA mod: blessing chest spawn/save + weapon level-up chest + move-speed levels (PORT_PLAN #30/R1/R2/R7).
    bool rea_blessing = true;
    // game.rea_guests: REA mod: ~2% foreign guest spawn + gate-key never on guest (PORT_PLAN #16).
    bool rea_guests = true;
    // game.rea_full_start: REA mod: pad short floor locate lists toward 22 (PORT_PLAN #11).
    bool rea_full_start = true;
    // game.rea_lost_rescue: REA mod: teleport OOB/fallen live monsters back onto the floor (PORT_PLAN #15).
    bool rea_lost_rescue = true;
    // game.rea_death_escape: REA mod: Escape Powder auto-use on fatal dungeon damage (PORT_PLAN #12; half-loot deferred).
    bool rea_death_escape = true;
    // game.rea_loot_x3: REA mod: x3 money + denser item drops on monster death (PORT_PLAN #1).
    bool rea_loot_x3 = true;
    // game.rea_enemy_stats_25: REA mod: enemies/bosses get +25% life, attack and defense at spawn (PS2 0.0.0.6).
    bool rea_enemy_stats_25 = true;
    // game.rea_respawns: REA mod: dungeon floors respawn monsters in waves (PS2 ISO mod 0.0.0.20 tuning: 30 s / 80 floor / 40 slots).
    bool rea_respawns = true;
    // game.rea_no_kill_cap: REA mod: do not stop respawn waves after 25 floor kills (PS2 0.0.0.15 no-25-kill; default on).
    bool rea_no_kill_cap = true;
    // game.rea_clip_range: REA mod: 3x monster draw/clip range + CheckView hysteresis 30->400 (PS2 0.0.0.20).
    bool rea_clip_range = true;
    // game.rea_relocator: REA mod: respawn/relocator fix - never warp onto player, min distance 2608, fall gap 2000 (PS2 0.0.0.20 relocator_fix).
    bool rea_relocator = true;
    // game.rea_spawn_daze: REA mod: new spawns start stunned ~1 s (piyori); script/mimic spawns idle 0.5 s (PS2 0.0.0.20 / 23b tune).
    bool rea_spawn_daze = true;
    // game.rea_guard_block: REA mod: CheckDamage full block + R1 (GamePad__2) zeros damage; IGNORE_GUARD keeps guard (PS2 0.0.0.20 / mods/guard).
    bool rea_guard_block = true;
    // game.rea_double_iframes: REA mod: double post-hit i-frames in CheckDamage (x2->x4, x7->x15, x3->x7; PS2 0.0.0.20).
    bool rea_double_iframes = true;
    // game.rea_no_oneshot: REA mod: lethal hits leave 1 HP when now_hp > 1 (PS2 0.0.0.20 no_oneshot).
    bool rea_no_oneshot = true;
    // game.rea_damage_rescale: REA mod: max(ATK-DEF, ceil(ATK*100/(100+DEF))), min 1 (PS2 0.0.0.15).
    bool rea_damage_rescale = true;
    // game.rea_backstab: REA mod: x1.2 damage in 120deg rear arc, player hits only (PS2 0.0.0.15).
    bool rea_backstab = true;
    // game.rea_lockon_bless: REA mod: +2%/level lock-on damage blessing while locked on (PS2 0.0.0.22; levels in step 18).
    bool rea_lockon_bless = true;
    // game.rea_jump: REA mod: HumanMoveIF jump (22d: vy=6.0 grounded+Square; blessing extras in step 18).
    bool rea_jump = true;
    // game.rea_land_momentum: REA mod: skip land pose/lock when jump horiz momentum is high (PS2 0.0.0.16).
    bool rea_land_momentum = true;
    // game.rea_air_attack: REA mod: keep air-attack arc; skip land cancel mid-attack (PS2 0.0.0.19/20).
    bool rea_air_attack = true;
    // game.rea_auto_equip: REA mod: fill empty item-bar slots from inventory each HumanMoveIF frame (PS2 0.0.0.20).
    bool rea_auto_equip = true;
    // game.rea_pickup_range: REA mod: IsGet radius x (20+2L)/20, L<=40 (PS2 0.0.0.22; levels in step 18).
    bool rea_pickup_range = true;
    // game.rea_logo_colors: REA mod (PC port): recoloured title logo pack (PS2 ISO mod 0.0.0.16); always-on when rea_mod.
    bool rea_logo_colors = true;
    // game.rea_max_outfit: REA mod (PC port): Max outfit recolour pack, 0 off, 1 purple/green, 2 blue/red, 3 black/white (dev; runtime uses black/white + hat/shoe shuffle).
    int rea_max_outfit = 1;
    // game.rea_sewer_nowalls: REA mod (PC port) 0.0.0.23b: loads rea_packs/sewer_nowalls (d01f01/d01f09 collision without invisible walls).
    bool rea_sewer_nowalls = true;
    // game.rea_sewer_photo_ideas: REA mod: Donny sewer photo invent points + neta2 251-255 (PORT_PLAN photo ideas; default off).
    bool rea_sewer_photo_ideas = false;
    // game.rea_drop_landing: REA mod: rescue coins/ABS/items that fall through sewer water channels (PS2 22i / 0.0.0.25a; PORT_PLAN drop-landing).
    bool rea_drop_landing = true;
    // game.rea_ridepod_storage: REA mod: force SAVE_FLAG_ITEM_BOARD_EXPANDED (0xFE) on new game + load so bag is 144/6 without Steve (PORT_PLAN #10).
    bool rea_ridepod_storage = true;
    // game.rea_bigfloors: REA mod: normal random dungeon grid 20x16 instead of 14x14 (PS2 0.0.0.20 / PORT_PLAN #36).
    bool rea_bigfloors = true;
    // game.rea_fog_view: REA mod: floor fog_scale + map_far_scale to >= 2.0 (PORT_PLAN R3 / sec4.24).
    bool rea_fog_view = true;
    // game.rea_climb: REA mod: dungeon climb state in HumanMoveIF (R2+Square; PORT_PLAN R5 / sec4.25).
    bool rea_climb = true;
    // game.rea_rope_ladder: REA mod: rope-ladder arm / L1+Square climb start (PORT_PLAN R6 / sec4.25).
    bool rea_rope_ladder = true;
    // game.rea_backfloors: REA mod (PORT_PLAN R8 / sec4.26): DC1-style back floors (+10% mob life/attack per depth).
    bool rea_backfloors = true;
    // game.rea_backfloor_pit: REA mod: falling off a floor also enters its back floor (same key).
    bool rea_backfloor_pit = true;
    // game.more_monsters: a dungeon floor holds up to game.monster_cap monsters instead of 24, and all of them in range show and act.
    bool         more_monsters = false;
    // game.monster_cap: how many monsters a floor holds with more_monsters on (24-104).
    float        monster_cap = 60.0f;
    // game.monster_clip_scale: multiplies monsters' draw distance.
    float        monster_clip_scale = 1.0f;
    // game.dungeon_fog: dungeon floors draw their fog; game.fog_scale pushes the fog's near/far distances out.
    bool         dungeon_fog = true;
    float        fog_scale = 1.0f;
    // game.map_far_scale: multiplies map parts' far clip distance (and the far plane when above 1).
    float        map_far_scale = 1.0f;
    bool         transformation_stats = false; /**< Applies faster badge attack growth and Monica's defence when higher. */
    bool         transformation_exp = false;   /**< Doubles absorption earned by the active transformation badge. */
    bool         shared_badge_exp = false;     /**< Shares a quarter of Monica's absorption with other unlocked badges. */
    ConfigAspect aspect = ConfigAspect::Auto;
    float        ui_scale = 1.0f;
    bool         font_sharp = false;
    bool         mouse_fixed_look = true;
    float        menu_pointer_speed = 1.5f;        /**< Captured menu hand travel per mouse count in window pixels. */
    bool         menu_pointer_acceleration = true; /**< Enables up to twice the menu hand gain for fast captured motion. */
    // audio.dualsense_speaker: the Ridepod's lines, the treasure chests' opening and the menus' effects
    // play on a DualSense speaker when one is found instead of the TV.
    bool dualsense_speaker = true;
    // audio.controller_volume: gain on the controller speaker, on top of the master volume.
    float         controller_volume = 1.0f;
    ConfigHaptics dualsense_haptics = ConfigHaptics::Full;
    // input.haptics_strength: gain on the DualSense actuators.
    float haptics_strength = 1.0f;
    // log.*: the logger's level, file, retention, console and per-category levels (docs/LOGGING.md).
    LogConfig log;

    bool operator==(const Config &) const = default;
};

// <save root>/../config.json. A missing file is written with the defaults. A file that exists but cannot
// be read leaves the defaults in memory and is never written this session. Returns whether it was read.
bool ConfigLoad();
bool ConfigSave();
bool ConfigSaved();
// Applies and saves both the host settings and the game's presentation fields.
bool ConfigChange(const Config &config);

// Called by SettingsChange once a changed value is stored, with the settings before and after it.
using ConfigChangeHook = void (*)(const HostSettings &before, const HostSettings &after);
void ConfigSetChangeHook(ConfigChangeHook hook);

const Config &ConfigGet();

// Unknown keys and values of the wrong type or range keep their defaults and are logged as warnings.
Config      ConfigParse(std::string_view text);
std::string ConfigSerialize(const Config &config);
