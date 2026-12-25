# Phase 9A | Follow diagnostic for Mission 01

The standalone observer reads the six-soldier roster from the local side list. It never requests orders, alters game data, installs callbacks or calls game methods. No other ASI needs replacing. The worker validates the configured host path, load base and executable, mission DAT and DLL digests. Only a matching loaded Mission01.dll and single player context are sampled. It uses ReadProcessMemory on its own process and rechecks the leader, head, slot array and context. This reduces torn samples but cannot make asynchronous reads atomic.

## Run

1. Use the existing six-soldier Mission 01. Get all six healthy, available, on foot and together in a clear area. Stay still for three seconds.
2. As Conners (1), issue group Follow Me, walk straight for ten seconds, turn and walk another ten. Stop, issue Halt, move away for five seconds and issue Follow again.
3. Switch to Sherman (0), allow the group to settle, and repeat. Use the same command method for both leaders first. If possible repeat with the other command method (menu or shortcut). Note any soldier who stays behind. A brief pause between orders helps separate the samples.
4. Exit normally. Keep scripts/CGSFollowDiag.asi.log private alongside the other local logs. No hot unloading. To disable, close the game and move only CGSFollowDiag.asi outside loader paths.

## Reading the log

The log appends an ACTIVE line per matching launch. WAIT is normal outside the mission or before all six units are available. Sampling is at most 10 Hz. The observer records discrete changes and snapshots at about 0.5 s while following or 2 s when idle. The file stops growing at 16 MiB. Archive it outside scripts with the game closed before another run if full. Time is GetTickCount in milliseconds. Input events are not captured.

- Masks use bits 0–5 for IDs 0, 1, 2, 3, 364, 365 respectively. Slots and owner on individual rows are IDs. -1 is null and -2 is outside the roster.
- follow means state +0x360 equals 2. owner means +0x6C8 equals the leader. registered reflects four actual pointers at leader+0x6E8. missing is a nonleader following and owned but absent from those pointers.
- pending and bit indicate +0x5E0 mask 0x80000. The waiting interpretation is a hypothesis. Compare sub (+0x364), bit and displacement for registered versus missing teammates. Verify Halt resets ownership and a new leader changes it.
- pos is the candidate position from unit+0x30, object+0x104 when xf (object+0xC8 masked by 0x3C0) is zero, otherwise object+0x60. This mirrors 0x004C3B36–0x004C3B88. Check displacement against visible movement before assuming coordinate semantics. v28c and v298 are the raw three-component formation candidates. Nonfinite or implausibly large values print as nan. No raw process addresses are recorded.
- The earlier HUD flags were from +0xD7C. They cannot replace this measurement. A missing bit transition lasting under a poll interval may be invisible. Compare multiple consecutive rows. Do not infer the cause from one sample.

## Build

Zig 0.14.1 in PATH or ZIG. Run build.cmd to check hashes and synthetic rosters, then build staging/Phase9A/CGSFollowDiag.asi. Existing output is refused. Optional test_host.c builds with the same x86 target and -municode. Pass an absolute path to a disposable copy and check no adjacent log was created. This test exercises loading and host rejection only.
