# Dark Cloud 2 PC Port 0.0.0.38 (TEST)

Lane: **PC port**. Builds on 0.0.0.37 (upgrade cards, blessed chests, QA fixes). No PS2 ISO mod build.

## New
- **Two upgrades that change how a fight plays**, dealt as upgrade cards like the others (Rick: "do what makes most sense and best for gameplay loop or replayability"):
  - **Bloodlust** (10 levels): kills less than 4 seconds apart build a streak, up to 10. Each streak kill adds +1% damage per Bloodlust level, so Lv 10 on a 10-kill streak doubles your damage. The streak ends 4 seconds after your last kill. A "Streak x3: +6% damage" line shows as it grows.
  - **Vampire** (10 levels): every kill heals 1 HP per level.
  Both count only kills by Max or Monica, not monsters hurting each other.
- The Character menu's upgrade list (Triangle / Y) is tighter so all 15 fit on screen.

## Test status
- Built on Linux (clang 20). Unit tests pass apart from four older suites that fail only in this container. Not yet played.
