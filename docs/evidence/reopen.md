# Saved asset reopen verification

The three final captures each started a fresh game process from /Game/Maps/Mycelium on disk. Camera, material, actor, seeds and obstacle presets loaded without regenerating assets. The resulting nine PNG hashes match the prior reviewed capture exactly.

The full verification command additionally runs scripts/check_saved.py in a fresh UE Editor process. It loads the existing map read-only and asserts one MyceliumDemo, one CameraActor, the saved material binding, unlit shading, orthographic width 1140 and player-0 camera activation. It requires MYCELIUM_REOPEN_PASS and no Python/material errors. The final-verification report records the execution result; no regeneration command is part of this check.

Executed successfully in the full verification run: 2026-09-21T17:14:06.947Z to 2026-09-21T17:14:21.530Z, exit 0. MYCELIUM_REOPEN_PASS was present; no regeneration, Python error or material compilation failure. See final-verification.log and final-verification.json.
