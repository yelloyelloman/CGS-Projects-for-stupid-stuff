# Sixth dog tag (Phase 8B)

Run `tests\DogTag\build.cmd` from the repository root. Output is `staging\Phase8B\CGSHudAtlas.asi`. Use the matching six-soldier Mission 01 and catalog. Back up the previous atlas ASI and keep marker and earlier preview builds out of the loader path.

The overlay matches the five widget pointers against six known unit IDs and draws the omitted unit separately. It reads the local texture atlas, tag corners and layout from the verified catalog. No artwork is distributed. Geometry, tint and selected radio animation approximate the native appearance. The radio indicates control, not voice activity. Follow requires both a matching owner and state. Other orders can leave the cell empty.

## Test

Check portrait, name, health and selection while cycling in both directions. Verify the five original cards remain visible and the extra card hides with the squad list. Compare `CGSHudAtlas.asi.log` leader and extra IDs with what you see. Exit fully to restore the previous module.

The build tests roster validation, duplicate suppression and graphics failure paths. Optional `test_device.c` uses native D3D9 (same Zig target, link d3d9, user32 and bcrypt). Run it in a separate empty directory with a role argument 0 through 3. It writes `card.bgra` in the working directory. Four offline renders stayed within bounds and restored the tested device state. In-game appearance remains unverified.

## Phase 8B in-game checkpoint

The HUD log recorded 17 samples with Sherman as both leader and the extra soldier (ID 0). The five native slots contained IDs 1, 2, 365, 364 and 3. At 1920 × 1080 the overlay reported a 237 × 125 rectangle at (1277, 687). No logged interval reported a draw failure. Visual alignment, highlighting and resemblance to the native cards still need a player check.
