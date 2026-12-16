## 0.0.0.22h (2026-10-24), PS2 ISO mod, built on 22g (fixes only)
ISO: DC2_mod_0.0.0.22h_fairsynth_guestvariety.iso. ELF MD5 b9a361d895c6a375621b73d2091532fe, PCSX2 CRC 4D507295 (per-game 110% ini copied from 22g). DATA.DAT same as 22g. 41 ELF words changed vs 22g.
- Fix: synth +2 -> +4 roll is now a fair, independent 25% per stat. Cause: GetRandI(4) = rand()%4, and rand() is the ANSI LCG, whose low 2 bits just step +1 each call. So +4 fell on exactly every 4th rand() call (frame/timing dependent), and two stats could never both hit. Now ((rand()>>16)&3)==0 via helper 0x10652C, called from 0x245D50.
- Change: the synth and spectrumize preview no longer blinks 2/4. It shows a steady, highlighted 2 (the highlight means it may roll +4). The two preview counters (0x245DC4, 0x245EE0) are frozen. A literal "(+4?)" text label would need new text drawing (not done).
- Fix: blue (rare) respawns no longer always pick the same foreign species. Cause: only 1 guest species was loaded per floor (MAX_GUEST=1), and it was picked with the plain LCG at load time. Now:
  - up to 6 guest species per floor (the id list moved to STATE+0x28; readers 0x20A938, 0x20AA20 and 0x2477BC updated).
  - the guest pick and each blue spawn's choice among the loaded guests use rand() XOR the EE Count register (helper 0x106550).
  - Limit: each guest still has to pass the game's own memory check (scene stack 3 fit plus 128 KB margin, plus a free monster refer slot). A floor with less room loads fewer (as few as 0), and the hard cap is 6. The pool is 225 non-boss species from other dungeons.
- Fix: guest stats are no longer copied from whichever floor species the spawn happened to replace (a random "host", so HP and DEF varied by host species). Guests now copy HP/ATK/DEF from the floor's first monster species (refer 0) at 0x20AA70. Spawn variants still apply.
- Change: the enemy 'RSF Joker' (id 0xF3) is renamed 'Jester Reaper' in the ELF name table at 0x34888C. If some screen reads its name from DATA.DAT text instead, that screen will still say RSF Joker.
- Not done: the 0.5 s idle for mimic/chest/summon spawns. The spawn cave sets the stun action id 0x578 at +0x1158 plus a timer at +0x133A. No idle/wait action id is known yet, so script spawns still get no stun and no idle.
- Untested in-game.
