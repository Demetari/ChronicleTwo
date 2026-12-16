# 0.0.0.22i (TEST) - Drop Landing Fix, Sewer Wading Water (fixes-only on 22h)

Bug (Rick, 22f, sewer d01): an enemy killed inside a water channel (opened by the 22f wall removal) dropped ABS coins and an item that fell below the map.

Root cause analysis (CPullItem::Step falling state, 0x1B8270):
- Drops only gather 128 collision polys in a +/-60 box (dense wall-stripped sewer collision can overflow this, so the floor poly is never tested).
- The drop ground ray uses CheckHit mask 4 (skips polys with attr bit 4), while monsters stand on polys with mask 2. A channel bed flagged bit 4 is solid for monsters but not for drops.
- There was no fallback: a missed ground ray let the drop fall forever.

Fixes, ELF (34 words):
- 0x1B8360 / 0x1B83D4: poly gather scratch 0x281 -> 0xA01 qwords, cap 128 -> 512 polys.
- Drop ground ray mask stays 4 (passes through water-zone polys like the player, so drops land on the pool bed).
- SetItem 0x1B91E4 -> hook 0x10657C: remember spawn height (enemy position) in CPullItem+0x78.
- Step 0x1B8580 -> hook 0x10658C: if a falling drop goes more than 40 units below min(spawn height, player feet), snap it to spawn height, zero velocity, mark landed (state 3).
- Hooks live in the dead sceDevFont body (0x10657C-0x1065EF, no callers).

Fix 2 (Rick 7:44 PM): Max stood on top of the water in the larger sewer pools opened by 22f (no wading, no splash/water footsteps).
- Cause: d01 channels/pools have a hidden flat "lid" floor (surface type 5, local y=-2) above the water zone (type 1, y=-10, attr 12 = the same water-zone poly the Butterfly Forest spring water uses) and the bed (y=-20). The player stood on the lid, above the water zone, so the game never saw him in water. Butterfly Forest water has no lid. In the larger "pa" pools there was no bed under the lid at all.
- Fix (DATA.DAT d01f01 + d01f09, 526 bytes each, sizes unchanged): the 86 lid tris per floor (each lid is its own mesh with its own vertices) are lowered to the bed (y=-20) and retyped as stone floor (type 6, like the bed). Water-zone polys untouched, so wading/splash/water footsteps come from the game's own water code (GetCPolyAttr type 1/7).
- Depth: sewer water zone is 10 units above the bed (Butterfly Forest spring: 20). Kept at the visual water level, so wading looks shallower than the spring.
- Monsters (mask 2) still stand on the water-zone surface, same as in the base game spring areas.
- d01f01 mpk MD5 35695de2269a0f87f587f9038b242658, d01f09 4d8c04871f95ad19d5723456eb16427c.

ELF: 3dff76f0b58a614fdfbdd40e42167a4b, CRC 9DEA8983. Source ISO must be 22h (ELF b9a361d895c6a375621b73d2091532fe).
Status: UNTESTED in game. Drop root cause (no bed under pool lids / poly cap) not confirmed in-game; wading not confirmed in-game.
