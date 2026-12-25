# Phase 10B | Squad Size for Mission 01

**Single-player test build.** Open Single Player → New Game → Squad Size. Use Left and Right or click a number, choose Continue, release the key, then select a difficulty. The initial value matches the installed Mission 01. Escape cancels a pending choice. Only 4, 5 and 6 have verified mission definitions. A later mission can carry the preference in its save metadata, but only Mission 01 changes its spawn roster.

## Test with new slots

1. Pick 4. Confirm the four original soldiers appear, then save in a fresh slot.
2. Pick 5 and 6 in separate new games and make separate saves. Check the extra soldiers near Bradley and Jones. Test Next and Previous, Go Here, Follow Me and Halt.
3. Fully exit and restart. Load the slots out of order. Check the count each time, especially 6 → 4 → 5. Check that opening Load Game and backing out leaves the active selection alone.
4. Check `scripts/CGSSquadMenu.asi.log` for `ACTIVE Phase10B`, `NEW GAME confirmed squad`, `MISSION 01 opened`, `SAVE verified sidecar` and `LOAD matched save metadata`. A load should resolve the size before the next archive open. If this sequence differs, preserve the logs and avoid overwriting any existing saves.

## Local build

The reference installation, executable digest and 32-bit Zig 0.14.1 toolchain are described in the [project README](../../README.md). Python 3 is also needed. Supply your own verified Phase 6 six-soldier archive. Its SHA-256 starts with `6d9c274e`. A stock four-soldier archive alone cannot reproduce the two expanded rosters. The full accepted digests are in [variants.py](variants.py).

1. Close the game. Back up the scripts directory, original archives and saves. Keep the backups outside the loader search path.
2. Run `python -B tests/SquadSize/variants.py "path-to-private-six-soldier-archive"`. It verifies the input and reconstructs the earlier revisions by restoring directory entry 518 and the correct archive length. It checks every output digest, key and roster. It refuses mismatched existing outputs.
3. Run `tests\SquadSize\build.cmd` to run offline tests and produce `staging/Phase10B/candidate2/CGSSquadMenu.asi`.
4. Install the staged `CGSSquadSize` directory under the game's `Mods` directory. Verify three subdirectories named `4`, `5` and `6`, each containing its own `mission01.dat`. Leave the root archive in place. The root must match one of the three reference hashes.
5. Run `python -B tests/SquadSize/build_support.py` to test and build compatible versions of Cycle Six, Dog Tag and Orders Six in `staging/Phase10B/companions`. It verifies all three installed variants. Older six-only builds skip startup on the four-soldier root archive. The historical build scripts retain their original digest requirements.
6. Install the menu and the three companion ASIs together in `scripts`. Replace the old copies instead of renaming and loading duplicates. Keep Follow Four v2. The Phase 9A observer is optional and still requires a six-soldier root archive. No ASI or game data is distributed here.

To roll back, exit fully and restore your previous `CGSSquadMenu.asi`, `CGSControlSix.asi`, `CGSHudAtlas.asi` and `CGSAdvanceFour.asi` from backup. The private variants and metadata are inert without the menu. Retain the metadata with any new saves. Earlier builds may require the matching original mission setup. Never hot unload.

## How it works

The Phase 10A modal and release guard continue to run over the difficulty screen. Event 4 is accepted only for one of the four difficulty controls recognized by the native handler at `0x005172D9`. A pending selection becomes active just before the original handler runs.

The game uses binary file opens for the mission archive and campaign saves. The runtime wrappers change the call operands at `0x006A7F1A` and `0x006A7EBA` inside the executable's own C runtime. The worker checks the executable, Mission 01 DLL, archives, catalog and live signatures, restores page protections, flushes the instruction cache and rolls back if the menu callbacks cannot be installed. It leaves other modules' file imports alone. Only read-only opens of the exact root Mission 01 archive in the single-player mode are routed. An unavailable variant falls back to the installed copy and clears the choice.

The game still writes its own saves. After a matching binary stream closes at the expected end of file, the module reopens the same file read-only and checks file identity, 340,520-byte size, version 83 and the mission name at byte 433. It stores a 40-byte record under `Documents/Eidos/ConflictGlobalStorm/CGSSquadSize/<SHA-256 of save>.squad`. The record contains a format version, mission, size, complement and digest. Identical save contents share a record. Existing records are never overwritten. Back up or transfer this folder with the saves. Renaming a save preserves the association. Reusing a slot with different bytes gets a different record. Old records are retained.

When a valid record is missing, Mission 01 alone has a conservative legacy estimate based on consecutive 812-byte records with unique IDs 0–3 and optionally 364 and 365. It recognized a prior five-soldier save. The estimate is provisional. Unknown data falls back to the installed roster. Header-only reads are ignored. A full-file preview or a seek to EOF could still be mistaken for a load. Other save paths, in-memory restarts and cross-mission transitions require live testing.

Cycle Six and Dog Tag retain their six-unit runtime checks. The command extension sends the fourth Go Here recipient separately with five soldiers and keeps the Phase 9B fifth-recipient path with six. Four-person squads use native commands. The six-person formation extension requires the complete six-unit list.

## Evidence

Offline checks passed for the actual selected DAT entries, all difficulty buttons, Back, held keys, wrong hosts, installation rollback, state restoration on D3D9, and disposable save round trips for all three sizes. Tests cover renames, reused slots, incomplete reads, malformed metadata and unexpected rosters. Companion tests cover all five leaders with four recipients, 90 six-soldier slot combinations, cycling and HUD failure paths. These tests use simulated game calls. In-game spawn counts, save/load order, collision handling and compatibility of the combined Phase 10B build still need a playtest.
