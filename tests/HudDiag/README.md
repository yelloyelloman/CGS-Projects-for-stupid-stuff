# Phase 3 | Single-player HUD diagnostic

CGSHudDiag.asi records HUD activity. It draws nothing, sends no orders and never adds a sixth row. Use only in single-player. No game executable edits. Close the game fully before installing or removing this ASI.

## Run a short test

1. Stay on the main menu for 10 seconds. Enter a five-soldier single-player mission and stand still with the HUD visible for 15 seconds.
2. Switch leaders twice, waiting 5 seconds between changes. Give Go Here and Follow Me to verify the existing mods still work.
3. Pause for 10 seconds and resume. If HUD hiding is available, hide it for 10 seconds and restore it. Return to the menu and exit normally.
4. Keep scripts/CGSHudDiag.asi.log and note the times, resolution and what was visible. A screenshot of the five rows helps calibrate coordinates. Exit and remove only CGSHudDiag.asi when finished. If startup fails, remove the diagnostic before retrying.

## Interpret the log

The worker appends local start time and PID followed by roughly one line per second for up to 3,600 intervals. A pre-existing log over 8 MiB prevents activation. SKIP means no active observation. ACTIVE confirms installation only. Elapsed ms gives interval duration. Counters are window totals.

- presents is the change in [008DE724]+43848h. In the tested image, 0053B618 calls device slot +44h and branches to 00539876, which increments this field. All ten direct calls found pass [008DE724] as ECX. This is a presentation-attempt proxy. It cannot confirm delivery to the display. 4294967295 means unavailable. Disregard counter resets and intervals spanning transitions.
- owner and alt count owner +4C and +50 entries. list counts list +50 calls. via splits list calls by enclosing owner path and matching owner+88, with unmatched calls under other. distinct counts changes of presentation counter observed at list entry, including the first sample. repeat counts consecutive equal samples across window boundaries. Compare over several stable intervals.
- rows counts native +78 calls and ok counts nonzero returns for indices 0–4. mask is the union of successful indices in hex. 1f means all five participated at least once in that interval. This measures preparation, not pixel visibility. A zero-list interval can be a menu, a hidden HUD or an unobserved path.
- sample=1 gives the first list invocation in the interval. count, flags, mode and bits come from +81, +20, +3C and +3D. pass is the low byte of argument five. return is the caller continuation address. local shows four floats from +24. args shows the first four stack words interpreted as floats. xy shows the first accepted +BC/+C0 pair for each row after preparation, valid only for bits set in geomask. These are logical values, possibly from different passes. They require screen calibration. -999999 is an invalid float.
- tid and switches describe list thread activity. lost counts dropped lock attempts. bad includes unreadable data or unexpected indices. Treat intervals with errors as inconclusive.

## Build and safety

Zig 0.14.1, x86-windows-gnu. Set ZIG to the compiler path and run build.cmd with an empty staging destination. The test uses local mocks and reads the reference executable for identity. The ASI requires the configured primary path, SHA-256, image base, signatures and original slots. It pins itself until exit. Four aligned dispatch pointers on one data page are exchanged conditionally, with rollback on installation failure. No instruction bytes change. After logging ends the wrappers pass through until process exit. No hot unloading.

The harness checks nested calls, forwarding, masks, coordinates, duplicate intervals, disabled mode, invalid indices and a rejected table on private memory. In a five-soldier mission, a stable 52-second sample recorded 4,604 presentation attempts, 4,604 list calls and 23,020 accepted row preparations. This supports one list call per presentation in that sample. Screen alignment still needs visual confirmation.
