# Orders Six | Phase 9B candidate 2

Experimental single-player six-soldier Mission 01 only. The combined ASI retains the deployed CGSAdvanceFour.asi filename and log. Do not load the older AdvanceFour or Cap3 alongside it. Keep FollowFourV2 and the Phase 9A observer installed. No changes to cycling, the HUD or mission assets. Only the supported game and mission hashes and absolute paths are accepted. This build does not carry the prior four-recipient workaround into other missions.

## Player test

All five teammates followed in the six-soldier Mission 01 test. Stairs still caused occasional pathfinding delays. Go Here logs also recorded dispatch to five distinct recipients with Sherman leading. Dispatch alone cannot verify arrival.

## Mechanism

- Both extensions verify a single local player, Mission01 DLL, leader linkage and the six known friendly IDs (0,1,2,3,364,365), class and roles from the side list. Exclude the controlled soldier, other owners, dead or downed units, vehicles, special flags and soldiers outside the roster. Unsupported contexts use native behavior.
- At 0x004224B0, for action 10 with four collected units, recover the remaining ID, apply the same 0x0041C700 eligibility check as the native loop, dispatch eligible individuals through 0x00421BB0 and leave three in the original group. The fifth order is conditional on the fourth leaving context and action intact. No fifth array write.
- At 0x004D28D0, run the original formation calculation first. Keep its slots. For eligible unregistered units still following the current player (state 2, owner matches), try recent leader locations then spaced points towards nearby native targets. Coordinates are estimates. There is no navigation mesh test. Submit the position and zero direction to 0x004CC5A0. Verify the copied target before clearing only bit 0x80000 at +0x5E0. Skip if no spaced target is available. Never write +0x6F8. No separate movement loop or repeated Go Here commands.
- Both changes are runtime-only. The worker validates both sites and installs aligned 8-byte changes with rollback on failure. The extension activates only after both succeed. Both x86 bridges preserve registers and floating-point state. The module is pinned until exit.

## Offline verification

Run build.cmd using Zig 0.14.1. The output staging/Phase9B/candidate2/CGSAdvanceFour.asi must not exist. The earlier staging/Phase9B/CGSAdvanceFour.asi is superseded. The tests check a no-execute mapping of the host and use mock calls, with all six leaders and 90 three/four-slot configurations. Optional replay.c takes the private Phase 9A diagnostic log on stdin, compiled with the same x86 flags and bcrypt. It replays recorded slot membership, owner/state, leader position and native targets against simulated objects. It does not replay actual AI, eligibility, timing of native callbacks or collision detection.

Replay found 222 of 241 possible assignments over 157 snapshots. All missing followers had at least one candidate by 313 ms in each recorded Follow interval. Skipping a snapshot leaves any earlier target intact. This is not an in-game movement result.

## Test and rollback

Use a separate test save. Start with Jones and all five teammates on foot and healthy. Test Go Here to a distinct open area, Follow Me, walk for ten seconds, turn, Halt and walk away. Repeat with Sherman and Conners. Watch for clustering, stuck teammates, unexpected movement after Halt and leader changes. Review CGSAdvanceFour.asi.log for APPLIED Phase9B, GO dispatched and FOLLOW updated masks in the ID order above. Compare CGSFollowDiag.asi.log. Its missing mask can remain nonzero because registration is intentionally unchanged. Compare bit, v298 and actual displacement instead.

Fully exit before restoring the original CGSAdvanceFour.asi from your pre-install backup. Do not hot unload. No other module needs replacement.
