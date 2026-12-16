# REA patches to Kazarov

The REA PC port once pinned a Kazarov commit (`c7735230`, branch `rea-qol-input`) that only existed on the
REA build machine, so no one else could build it. These patches replace it on top of the public pin
(`076be4b`). `port/CMakeLists.txt` applies them to the submodule's working tree at configure time and skips
any that are already applied.

- `0001-rea-press-to-join-and-kbm-defaults.patch`: controllers join on their first input (`InputJoinSlot`),
  so an idle paired pad no longer takes Player 1 (PC port 0.0.0.28); middle mouse guards (R1), R3 drops
  Mouse3 and zoom reset ships unbound (0.0.0.28 keyboard/mouse defaults).

`input.gamepad_backend` from the same commit now lives in the port (`port/src/platform/config.hpp`).
If these move to a Kazarov fork, drop the patches and pin the fork's commit instead.
