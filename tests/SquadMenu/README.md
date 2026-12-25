# Phase 10A | New Game squad-size preview

The player confirmed Phase 9B Follow Me for all five teammates. Stair navigation can still be uneven. Preserve that command build, cycling, HUD and Mission 01. This experiment adds only CGSSquadMenu.asi.

The player confirmed the appearance of the preview. The live log captured navigation, Continue, the release guard and Back. For selectable sizes, see [Phase 10B](../SquadSize/README.md). Only load one menu build.

## Test

Open Single Player, New Game. Expect a Squad Size screen before the difficulty choices. Release the key used to open New Game. Use Left and Right or click the size strip to preview 4 through 10. Only 6 is installed. Select 6, press Enter or click Continue, then release the key before selecting difficulty. Escape uses the native Back handling. Also check that Load Game does not show the picker.

The picker resets on entry. It never changes the mission archive, campaign or save data. Starting a game using the original difficulty menu can still have normal game effects. For a menu-only test, back out at difficulty. Controller navigation, campaign persistence and other squad sizes are future work. Native hover and navigation underneath the overlay may still move the difficulty highlight. Check which difficulty is selected before confirming.

Check scripts/CGSSquadMenu.asi.log for ACTIVE, Difficulty entry, Picker visible and Continue. The decimal previous screen vtable value expected for Select Game is 7138056. If the picker is absent, keep the log. No activation is attempted on a digest mismatch. Exit the game fully before moving only CGSSquadMenu.asi outside scripts to roll back. Do not hot unload.

## Technical notes

MAIN.GSC maps BN_NEW_GAME to SCR_DIFFICULTY (0x44827504). The selector is a modal overlay on the initialized difficulty screen. It does not inject another native screen into the stack. At 0x0059923E the screen manager passes the previous object to the entering handler (event 0x15). Only transitions from the Select Game class (0x006CEB08) arm the picker. Difficulty class 0x006CEAA8 has event slot +0x1C (0x00517240) and render slot +0x4C (0x0059DAA0). The original setup and rendering still run. Difficulty event 4 is consumed while the modal or release guard is active. Selection is preview-only. The intended behavior depends on the live event path and Direct3D backbuffer.

Zig 0.14.1, build.cmd, x86 Windows. The worker verifies the executable, catalog, six-person Mission 01 and signatures. Both vtable slots are changed together with rollback on conflict. The renderer reads C04_INT_OPT and FONT_L_HR_OPT from the local catalog. D3D9 state is captured and restored. Drawing failure falls back to native difficulty. The worker logs up to 128 messages per process. The separate host test and simulated callbacks do not prove the actual game will take this route.
