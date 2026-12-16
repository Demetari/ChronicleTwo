# Dark Cloud 2 PC Port 0.0.0.38 (TEST)

Lane: **PC port**. Builds on 0.0.0.37 (upgrade cards, blessed chests, QA fixes). No PS2 ISO mod build.

## New
- **Two upgrades that change how a fight plays**, dealt as upgrade cards like the others (Rick: "do what makes most sense and best for gameplay loop or replayability"):
  - **Bloodlust** (10 levels): kills less than 4 seconds apart build a streak, up to 10. Each streak kill adds +1% damage per Bloodlust level, so Lv 10 on a 10-kill streak doubles your damage. The streak ends 4 seconds after your last kill. A "Streak x3: +6% damage" line shows as it grows.
  - **Vampire** (10 levels): every kill heals 1 HP per level.
  Both count only kills by Max or Monica, not monsters hurting each other.
- The Character menu's upgrade list (Triangle / Y) is tighter so all 15 fit on screen.

## QA fixes
- The streak now really lasts 4 seconds (it lasted 8: the game logic runs 30 times a second, not 60). The pick screen's anti-mash pause is now the intended half second (it was 1 s).
- Monster waves stay at their current pace, about one a minute in play (the code says 30 s but counts at the same 30 Hz rate). Now that every monster on a floor is awake, doubling them would make floors much harder.
- The Bloodlust line in the Character menu's upgrade list is shorter, so it no longer runs over the character description.

## Test status
- Built on Linux (clang 20). Unit tests pass apart from four older suites that fail only in this container. Played on Xenomecca by scripted runs: Bloodlust reached "Streak x8: +24% damage" at Lv 3 and took a hit from 8 to 14 by the fifth kill at Lv 10; Vampire healed exactly 1 HP per level per kill; no crashes.
