# PL_MERGE_PLAN.md - Plunder & Lightning (DC merge), lane PL
Branch `rea-pl-merge` (off `rea-0035` @ c2c525e7), worktree `C:\REA\build\CT-plmerge` on FrankenPuter. Local only: never pushed to origin/jeff/xeno.
Written Nov 4, 2026 ~12:10 AM ET. DRAFT - pending Rick/Lorekeeper review.

## 1. What the merge is
One PC game on the ChronicleTwo (DC2 PC port) engine. The DC1 half comes from **TheMoonPeople/Chronicle** (same team, same Kazarov build system, native SDL3/Vulkan Windows port), already cloned on FrankenPuter at `C:\REA\dc1-decomp` (HEAD e719e2d). Plan: Chronicle stays a sibling tree; DC1 *data* is converted into a `rea_packs/pl_dc1` overlay and DC1 *systems* are re-implemented inside the ChronicleTwo tree, reading Chronicle's decompiled code as reference.

## 2. Local DC1 material found (no downloads)
| What | Where |
|---|---|
| Chronicle (DC1 PC port / decomp) clone | `C:\REA\dc1-decomp` (origin TheMoonPeople/Chronicle) |
| DC1 NTSC extracted disc files (DATA.DAT 1.73 GB, DATA.HD2/HED, DUN.BIN, SCUS_971.11) | `C:\REA\dc1\extracted` |
| DC1 unpacked/exe/file list | `C:\REA\dc1\unpacked`, `C:\REA\dc1\exe`, `C:\REA\dc1\filelist.txt` |
| DC1 PS2 mod work (v0002 scripts, ELF patcher, disassembler) | `C:\REA\dc1\modding\mods\v0002`, `C:\REA\dc1\DC1_FUTURE_IDEAS.md` |
| DC1 PS2 mod ISOs (MODDED, not clean) | `C:\REA\pcsx2\iso\DC1_mod_PS2-0.0.0.4 .. 0.0.0.7.iso` |
| Xenomecca | offline during this session - not searched |

**Blocker:** Chronicle's build needs a *clean* disc image matching `rom/pal/checksum.sha256` (PAL, c4b3b2d4...) or `rom/ntsc/checksum.sha256` (NTSC, 9b440cdb...). Only modded DC1 ISOs exist on FrankenPuter. A clean one is most likely on Xenomecca (DC1 PS2 lane source). Until then Chronicle cannot extract its data and the DC1 PC build cannot be booted.

## 3. Engine-level comparison (from the DC2 RE notes and Chronicle layout)
Both games are Level-5 PS2 engines with shared lineage: same archive style (DATA.DAT + HD2/HED), chr/mds models, STB scripts, similar dungeon floor generators. Differences that matter: DC1 rigs (Toan 77 bones) vs DC2 (Max 124, Monica 154); DC1 floor layout tables live in DUN.BIN overlay; DC1 Georama is atla-based (collected parts placed on a free grid) vs DC2's Georama with geostones/blueprint conditions; DC1 has thirst + weapon break (P&L drops thirst).

## 4. Feature-by-feature feasibility
| Feature | How | When |
|---|---|---|
| Overlay pack layer for merged + re-themed data (`pl_dc1`, `pl_retheme`) | `ReaPackDirectories()` appends them, highest priority | **NOW - done in PL-0.0.0.1** |
| P&L placeholder title/text swaps | files dropped in `rea_packs/pl_retheme` (textures as PNG, same names as data) | NOW (slot structure done; art/text files next) |
| DC1 monsters as DC2 spawns (roadmap 0.0.0.18) | convert DC1 mds/skeleton/motion -> DC2 chr; needs format converter | LATER (months, accepted) |
| DC1 dungeons (Divine Beast Cave, Wise Owl Forest, ...) | DC1 floor parts are room-tile sets like DC2; convert map pieces + build a DC2 dungeon table entry; reuse DC2 floor generator | LATER - needs converter + clean DC1 data via Chronicle |
| DC1 back floors | already re-implemented in DC2 port (`rea_backfloor.cpp`, game.rea_backfloors) | DONE upstream (rea-0035) |
| DC1 Georama (atla) | new town mode on DC2 Georama editor: free placement grid, part inventory from atla pickups | LATER - large |
| DC1 weapons | DC1 weapon stats/synthesis map onto DC2 weapon tables (attributes overlap: Fire/Ice/Thunder/Wind/Holy, ABS, WHp). Data-only part feasible soon; models need converter | stats SOON, models LATER |
| DC1 characters (Toan etc., roadmap 0.0.1.0) | new main-char slot next to c01/c02 with own rig + SB2 script | LATER |
| P&L mechanics: back-floor chain, jester chest, King Mimic, Escape-Powder death with half-loot loss, near-infinite stats | mostly already in rea_* systems (backfloor, roguelike, respawn); tune behind PL config | SOON - iterate in this lane |
| 4-player co-op, mixed dual wield, dodge roll, Diablo loot, job classes | engine work in port/src | LATER |

## 5. Hard rules kept
Friendly fire on (`rea_monster_friendly_fire`), monster cap never lowered (`rea_monsters_40`, monster_cap 104 inherited), no git push, no Xenomecca deletes, other lanes untouched, C:\REA\dc2\STOP_RUNNER left in place.

## 6. Build / test
`C:\REA\plmerge\build.ps1` (idle priority, ninja -j3, release). `C:\REA\plmerge\autotest.ps1` = build + ctest + offscreen boot `--offscreen --frames N` with timeout, appends `C:\REA\plmerge\results.csv`. Scheduled task "REA PL Merge Autotest" every 30 min.

## Update 2026-11-04 00:20 ET: Chronicle (DC1 PC port) is the DC1 half
- Local clone: C:\REA\Chronicle (cloned from the local C:\REA\dc1-decomp, origin TheMoonPeople/Chronicle @ e719e2d; nothing was pulled from the network).
- Build: `build.bat windows-x64-release` at idle priority (same Kazarov system). **BLOCKED:** it needs a clean rom/pal/Dark Cloud (PAL).iso matching rom/pal/checksum.sha256. FrankenPuter has only the modded DC1_mod_PS2-0.0.0.4..7 images, and the clean disc is probably on Xenomecca, which is offline. Nothing will be downloaded.
- Merge path: Chronicle stays a sibling tree. Its extracted DC1 assets go into rea_packs\pl_dc1, and its DC1 systems (georama, weapon build-up, Atla) get ported into CT-plmerge behind ReaMod gates.
- First merged build PL-0.0.0.1 boots offscreen to frame 1800 and reaches the language menu. ctest: 31/38 pass. The 7 failures are the darkchronicle_tests exe, which doesn't link because CNameRegiMenu::CNameRegiMenu() is undefined (inherited from rea-0035).

## DC1 merge feasibility - findings 2026-11-04 (DRAFT - pending Rick/Lorekeeper)

- DC1 source: local G: Dark Cloud.iso copied (not moved) to C:\REA\Chronicle\rom\ntsc\. SHA-256 9B440CDB...BB875 = Chronicle's NTSC 1.02 checksum (not PAL).
- Chronicle (DC1 decomp) builds on FrankenPuter with a PS5.1 wrapper (tools\chron_build.ps1, CT-025 deps, idle priority). darkcloud.exe boots headless to the title, a dungeon (Divine Beast Cave floor select) and the town (Norune edit map).
- Format gap: DC2/PL loads converted assets (glTF + .game.json + json + .stb). DC1 data is raw PS2 (.mds/.chr/.img/.mes/.cfg/.pac). dc2data cannot read a DC1 disc ("holds no MOVIE directory").
- FEASIBLE NOW (done): DC1 dungeon layout .cfg files are plain text. All 35 have been parsed to JSON in rea_packs/pl_dc1/dc1_import/dun/ (d01main_a = 60 parts). The namespace is dc1_import/, so nothing in DC2 is overridden. Each part holds PT_BASE/PT_COLS/PT_CAM meshes, PT_FIRE/PT_MARKER points and URA_* back-side lighting.
- FEASIBLE NEXT: DC1 text via darkcloud --export-text; DC1 .stb dialogue is the same family of format.
- NEEDS WORK: a DC1 .mds/.chr/.img -> glTF/texture converter. The best path is to adapt kazarov src/rust/models.rs (retail mesh/skeleton/anim -> glTF, currently CT-only). Until then, DC1 geometry stays PLACEHOLDER and nothing renders from pl_dc1.
- NEEDS WORK: a PL dungeon loader that builds a floor from dc1_import parts (DC1 floors are part-grid layouts; DC2 uses its own generator).

## Name re-theme via .stb (DRAFT - pending Rick/Lorekeeper)
- Same-length in-place swaps in 115 .stb overrides (333 hits), plus map1-5.cfg.json titles in pl_retheme: Palm Brinks->Gale Harbor, Underground Channel->Smuggler's Undertow, Maximilian->Maxim Volt. Tool: C:\REA\plmerge\tools\pl_names_stb.py.
- The dungeon floor-select title is a texture, not text, so it still reads "Underground Channel". It needs a new placeholder texture.
## Plunder & Lightning hero plan (2026-11-04 ~1:45 AM ET)
Plunder and Lightning are CANON (Rick). Everything else in this section is DRAFT - pending Rick/Lorekeeper.

### Plunder (hero re-theme)
- **Text, done in PL-0.0.0.4:**
  - 343 .stb files were rewritten by appending the new string and repointing the script's push (4,071 pushes).
  - 274 event .txt files were rewritten (858 replacements).
  - 26 gameplay json files were rewritten.
  - Verified in-game: event 11000 reads "Plunder come in! How's everything?"
  - Tools: tools\pl_names_stb2.py and tools\pl_names_evtxt.py.
- **Visuals:**
  - Placeholder now: a recolour of the Max outfit and hat packs into the pirate palette.
  - Later: a new pirate-boy mesh on the Max (c01) rig, keeping the 124-bone skeleton so all of Max's motions still work.
  - Later: weapon re-skins (wrench becomes a hook-wrench, gun becomes a flintlock).
  - Later: the title texture.

### Lightning (REON blob pet) - role plan
1. **Follower (first step, soonest):** spawn a small actor that trails Plunder in dungeons and town, using the follow logic of the DC2 partner/NPC follower. It needs a placeholder blob mesh (an icosphere with a storm texture). It has no collision with monsters; friendly fire is unchanged.
2. **Combat helper:** on a cooldown, Lightning zaps the nearest monster within range for a small Thunder-attribute hit, using the existing Thunder element and damage path. This counts toward friendly-fire rules like any attack, and the monster cap is unchanged.
3. **Pickup helper:** Lightning collects dropped gilda and items near Plunder.
4. **Transform:** this takes the Monica monster-transform slot (or Ridepod). Lightning wraps Plunder in a "storm form", a short-lived power state. Built later on top of the existing transform system.
5. **Growth:** Lightning levels up from fed items, like DC1's pet ideas. DRAFT.
- Engine notes: this is a new rea_pl_pet module behind a PL ReaMod gate. It has no save-format change until the role is approved, and it is not in DC2 PC, DC2 PS2 or DC1 PS2.