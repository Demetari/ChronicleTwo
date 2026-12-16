# PL_RETHEME.md - rename / remap table (slot structure)
All entries are **DRAFT - pending Rick/Lorekeeper** unless marked FINAL. Applied only through the overlay pack `rea_packs/pl_retheme/` (highest priority, loaded by `ReaPackDirectories()` in PL-0.0.0.1). Original data in data.zip is never edited.

| # | DC source (DC1 / DC2) | Kind | P&L draft | Pack file(s) | Status |
|---|---|---|---|---|---|
| 1 | Game title "Dark Cloud 2 / Dark Chronicle" logo | texture | PLUNDER & LIGHTNING logo | textures/title/title1_0.png | slot made, art TODO |
| 2 | Max / Toan | hero | Rook Halyard | menu/cfg text, mainchr textures | PLACEHOLDER |
| 3 | Monica / (Xiao) | hero | Vela Marrow | " | PLACEHOLDER |
| 4 | Xiao, Goro, Ruby, Ungaga, Osmond (DC1) | ally | Bramble, Oddny Thrane, +3 open slots | | PLACEHOLDER |
| 5 | Ridepod / Steve | mech | The Tinpot | | PLACEHOLDER |
| 6 | Cedric / Macho / Dran | mentor | Old Gaff | | PLACEHOLDER |
| 7 | Griffon / Dark Genie / Emperor | villain | The Tempest Regent | | PLACEHOLDER |
| 8 | Palm Brinks / Norune | town | Gullhaven | | PLACEHOLDER |
| 9 | Underground Water Channel / Divine Beast Cave | dungeon 1 | Brine Cellars | | PLACEHOLDER |
| 10 | Rainbow Butterfly Wood / Wise Owl Forest | dungeon 2 | Rustwood Hollow | | PLACEHOLDER |
| 11 | Starlight Canyon / Shipwreck | dungeon 3 | Coral Furnace | | PLACEHOLDER |
| 12 | Ocean's Roar Cave / Sun & Moon Temple | dungeon 4 | Sunken Bell Tower | | PLACEHOLDER |
| 13 | Gundorada / Demon Shaft | dungeon 5+ | Eye of the Storm | | PLACEHOLDER |
| 14 | Georama / Atla | system | Raising (islands pulled up from the Undercloud) | | PLACEHOLDER |
| 15 | Geostone / Atla orb | item | Crown Shard | | PLACEHOLDER |
| 16 | Escape Powder | item | Bail-Out Flare | | PLACEHOLDER (open Q1) |
| 17 | Back floor | system | Undervault | | PLACEHOLDER (open Q1) |
| 18 | Jester chest | object | Fool's Coffer | | PLACEHOLDER |
| 19 | King Mimic / Mimic | enemy | King Mimic / Mimic | | keep (mechanic name) |
| 20 | Gilda / Gilda (money) | currency | Doubloons | | PLACEHOLDER |
| 21 | ABS | stat | Spark | | PLACEHOLDER |
| 22 | Window/crash text "Dark Chronicle" | exe string | Plunder & Lightning | code (crash_dialog.cpp) | TODO (code, not data) |

Next chunk: decode menu/cfg text format (comdat.cfg etc.) to ship text overrides; then title logo PNG (512x448 page) in PS2 style.

## PL-0.0.0.2 additions (DRAFT - pending Rick/Lorekeeper)
- **Item and weapon names now ship** in the overlay: `rea_packs/pl_retheme/gameplay/menu/cfg{5,6,7}/comdatmes1.cfg.json` (English text, 89 renames in cfg7). Edit `rea_packs/pl_retheme/pl_names_DRAFT.json` (item_no -> name) then run `python C:\REA\plmerge\tools\gen_retheme.py`. Highlights: Battle Wrench -> Storm Wrench, Classic Gun -> Flintlock, Long Sword -> Long Cutlass, Bread -> Hardtack, Stamina Drink -> Grog, Bomb -> Powder Keg, Escape Powder -> Bail-Out Flare (row 16), Resurrection Powder -> Second-Wind Powder, Map -> Sea Chart, Atlamillia Sword -> Lightning Sword.
- Japanese and other-language tables (comdatmes0, 2-6) are untouched.
- **Still not wired (text lives in event/map scripts .stb, not decoded yet):** hero names (rows 2-7), town/dungeon names (rows 8-13), NPC dialogue. Draft NPC placeholder lines for when the .stb text path is decoded:
  - Gullhaven dockhand (DRAFT): "Storm's rolling in off the Undercloud again. Mind your powder."
  - Old Gaff (DRAFT): "A Bail-Out Flare'll pull you home, lad - but the sea keeps half your haul."
  - Fool's Coffer jester (DRAFT): "Every second Undervault, a gift from the fool! Choose your blessing."
  - King Mimic warning sign (DRAFT): "Below the tenth Undervault the chests bite back."