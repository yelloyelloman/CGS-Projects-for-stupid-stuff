# CGS Squad Expansion

Single-player experiments for **Conflict: Global Storm / Conflict: Global Terror** on 32-bit Windows game builds. The five-soldier command builds remain available. Six soldiers spawned in the experimental Mission 01 and Sherman was controllable with Ctrl+F7. These modules do not spawn soldiers.

**Phase 8B checkpoint — sixth soldier playable.** The player confirmed control of Sherman in Mission 01. The game logged a complete forward cycle through all six soldiers and a reverse switch into and out of Sherman with a reduced roster. The sixth dog tag rendered during testing. Visual matching and a full reverse circuit remain unverified. Development is paused at this checkpoint. Both need a separately supplied six-soldier mission matching the embedded hashes. No changes to squad orders are included.

## Choose a module

| Module and test guide | Output | Evidence |
|---|---|---|
| [Advance Four](tests/AdvanceFour/README.md) | `CGSAdvanceFour.asi` | Four teammates moved on Go Here in single-player testing. Three receive a group order and the fourth receives an individual order. |
| [Follow Four v2](tests/FollowFourV2/README.md) | `CGSFollowFourV2.asi` | Four teammates followed in testing. Repeat after changing leaders to check for regressions. |
| [Phase 3 HUD diagnostic](tests/HudDiag/README.md) | `CGSHudDiag.asi` | Measures list activity and logical row positions. One stable sample recorded five accepted rows per presentation attempt. |
| [Phase 4 HUD marker](tests/HudMarker/README.md) | `CGSHudMarker.asi` | The cyan marker appeared in game. Disable it before using Dog Tag. |
| [Cycle Six](tests/CycleSix/README.md) | CGSControlSix.asi | Next and Previous both reached Sherman in game. |
| [Dog Tag](tests/DogTag/README.md) | CGSHudAtlas.asi | Reported Sherman as leader while the five native slots stayed populated. |

## Compatibility

Use single-player only. The reference `ConflictGlobal.exe` has SHA-256

```text
b231c91b87be145160d9e06bf8c889329c2a1f6ad3ca35234df89a454b28b8bd
```

Check your copy in PowerShell with `Get-FileHash -Algorithm SHA256 -LiteralPath 'D:\Games\CGSMPS\Conflict Global Terror\ConflictGlobal.exe'`. A different executable build needs its own address validation. Keep the identity checks enabled.

The scripts use the reference installation. Review paths in build scripts, C sources and headers if your matching installation is elsewhere. Keep all digest checks enabled.

## Build and test

Use Windows with Zig 0.14.1 on PATH, or set the environment variable `ZIG` to the full path to `zig.exe`. Run the desired commands from the repository root in PowerShell.

```powershell
.\tests\AdvanceFour\build.cmd
.\tests\FollowFourV2\build.cmd
.\tests\HudDiag\build.cmd
.\tests\HudMarker\build.cmd
.\tests\CycleSix\build.cmd
.\tests\DogTag\build.cmd
```

Each script targets `x86-windows-gnu`, runs its standalone test and writes the ASI to `staging\` on success. Tests read the reference executable without starting the game. The scripts refuse to overwrite an existing ASI. Preserve earlier builds separately before rebuilding.

## Install and roll back

1. Exit the game and back up your saves and existing mods. Use a working ASI loader configured to load the game's `scripts\` directory.
2. Keep older Cap3 and Follow Four v1 builds outside loader search paths. Copy only the desired staged `.asi` files into `scripts\`. The two command modules are enough to test squad orders.
3. Start a fresh single-player session. Check the matching `.asi.log` files beside the modules. Startup messages show initialization. Confirm movement and HUD placement visually.
4. To roll back, exit fully and remove only the modules you added. Restore your saved versions if needed. Never hot-unload an ASI.

This repository contains source, test harnesses, build scripts and documentation. Supply your own game and loader. Game assets, compiled binaries, local logs, backups, reverse-engineering databases and private research exports are excluded.
