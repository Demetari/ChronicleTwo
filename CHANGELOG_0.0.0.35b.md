# Dark Cloud 2 PC Port 0.0.0.35b (TEST)

Lane: **PC port**. Written after the fact from Tornel's commit (3d50d86b); the build was never released with a changelog.

## Fixed
- **DC1-style attack steering** (`game.rea_attack_turn`, on): while a swing plays you can turn Max or Monica 12 degrees a tick, and for 20 ticks after it. Steering is off while locked on, so lock-on still aims for you.
