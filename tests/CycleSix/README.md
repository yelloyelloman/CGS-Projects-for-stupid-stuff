# Cycle Six (Phase 8B)

Build with `tests\CycleSix\build.cmd` from the repository root. Output is `staging\Phase8B\CGSControlSix.asi`. Back up the prior Ctrl+F7 build before replacing it. Use only one copy. Requires the matching executable, six-soldier Mission 01 DAT and mission DLL at the configured paths.

The five native widget rows stay intact. The event handler checks Next and Previous after native selection. On a wrap between eligible ends, it requests the omitted soldier through the existing game control routine. The next event should rejoin the native rows in the chosen direction. Ctrl+F7 remains a fallback. The widget may highlight a native row while the extra soldier is controlled.

## Test

1. Start Mission 01 on foot with six healthy soldiers. Check `CGSControlSix.asi.log` for `cycle=1`.
2. Tap Next six times, then Previous six times. Expect six distinct controlled soldiers per circuit and a return to the starting soldier. Reverse immediately upon reaching Sherman and check movement.
3. Compare CYCLE, EXTRA, REJOIN and NATIVE entries with actual control. Report skipped soldiers, double switches or stuck highlights. Exit fully before restoring the previous ASI.

Offline tests passed for the mapped signatures, simulated handoffs and routing masks. The optional `test_queue.c` exercises a dummy Windows message queue (same Zig target, link user32 and bcrypt). The prior Ctrl+F7 build worked in game.

## Phase 8B in-game checkpoint

The player confirmed control of Sherman (ID 0) in single-player Mission 01. The control log recorded five successful transfers to ID 0 with reciprocal player ownership. Three earlier attempts passed through to native handling when the checks reported disabled control or a downed soldier.

| Input | Eligible native rows | Observed leader IDs |
|---|---|---|
| Next | All five (mask 0x1F) | 1 → 2 → 365 → 364 → 3 → 0 → 1 |
| Previous | Rows 0, 2 and 3 (mask 0x0D) | 1 → 0 → 364 |

The reverse sequence shows entry and exit with fewer eligible soldiers. A full reverse circuit with all six available remains to be checked. This test establishes player control only. Whether all five teammates respond to Follow Me remains open.
