# CGS Advance Four v1 — five-soldier single-player experiment

Goal: four eligible teammates move on a group Advance. This is a 3+1 experiment. The fourth gets a separate order toward the same destination. It may arrive at the center, overlap another unit or fail to move. No four-person formation geometry is added.

## Test

1. Exit completely. Use a test copy with the matching executable and existing ASI loader. Move CGSAdvanceCap3.asi out of all loader search folders and keep it for rollback. Other mods changing the collector should also be disabled. Keep paging settings the same between runs.
2. Copy only `CGSAdvanceFour.asi` to the writable scripts folder. Do not copy the .lib. Start a fresh game process. No hot loading or unloading.
3. Check CGSAdvanceFour.asi.log next to the ASI for a new APPLIED line with the current PID. Missing log, SKIPPED, FAILED or ERROR means the trial is invalid. Exit if there is an error.
4. Use one controlled soldier and four healthy eligible teammates. Select the group. Try a distant Go Here on open ground first, then a nearby point. Keep the leader fixed initially, then switch leader and repeat. Record who moves and who arrives. Compare with Cap3 separately if needed.
5. Check the same PID for SPLIT. The three group IDs and individual ID are the intended recipients. A returned call does not prove movement. APPLIED with no SPLIT means no confirmed split. Inspect any SKIPPED or WARNING lines. Only the first 64 diagnostic events per launch are logged.
6. Exit fully to discard the runtime change. Remove AdvanceFour from the test copy and restore the previous Cap3 file only if desired. Never use both together.

## Design and uncertainty

The only altered site is the aligned decision at 004224B0 after collection. The original four-entry cap and storage are unchanged. The ASI checks the host name, SHA-256, PE metadata, fixed base, cap bytes, individual entry and decision bytes. It pins itself for process lifetime, installs a single atomic eight-byte replacement at startup and flushes the instruction cache. Installation is deferred outside loader lock. Startup only, before gameplay.

The x86 bridge preserves registers and floating-point state around the split. Count one reproduces the displaced load before 004224BA. Other counts resume at 004224CC. The original null-head jump bypasses this site. For four distinct non-controlled pointers and active action 10 only, it calls 00421BB0 with ECX=player and the last pointer on the stack. The native one-unit path at 004224BD and alternate path at 00424786 support this convention. Its indirect implementation and side effects remain unverified. If count and pointers still match on return, it reduces the working count to three for the remainder of that call. The next collection resets the globals. The fourth pointer remains stored outside the current count. No fifth slot is used.

Risks include a shared action or target changing during the individual call, collision at the destination, incompatible mods and crashes. The roster guard assumes the game supplies live unit pointers. Stale pointers or reentry are not validated in game. If the game crashes or orders regress, stop testing and preserve the log.

## Build and evidence

Zig 0.14.1, x86-windows-gnu, Pentium 4 baseline. Set ZIG to zig.exe's full path or put zig on PATH. Run build.cmd from this folder. It refuses to overwrite an existing staged ASI. The standalone test uses a simulated roster and mock thiscall routine with an executable scratch page. It does not start the game.

- Target SHA-256 b231c91b87be145160d9e06bf8c889329c2a1f6ad3ca35234df89a454b28b8bd
- Staged ASI SHA-256 443f9071528659d699bf6a13bea2010a2e87c928476d955ae13a418b7cd0bef3
- Passed automated synthetic routes 0 through 4, signature mismatches, permission restoration, host hash validation, invalid action and roster cases, and 1,000 repeat dispatches. A separate 32-bit PowerShell process loaded a copy of the ASI and correctly logged SKIPPED. A later single-player test confirmed that all four teammates moved.
