# CGS Squad Expansion

Single-player experiments for **Conflict: Global Storm / Conflict: Global Terror** on the 32-bit Windows game. The current [Phase 10B test build](tests/SquadSize/README.md) offers **4, 5 or 6 soldiers** between New Game and difficulty. It uses local Mission 01 variants and records squad size separately for each save. Later missions still use their existing spawn definitions.

**Test status.** The player confirmed six controllable soldiers in Phase 8B, five teammates following in Phase 9B, and the menu appearance in Phase 10A. Stair navigation can be uneven. Phase 10B has passed offline tests. Its combined in-game behavior and save restoration still need verification.

## Start here

For the current build, follow the [Phase 10B setup, test and rollback guide](tests/SquadSize/README.md). You need a privately supplied, verified six-soldier Mission 01 archive to generate all three rosters. The stock game alone is insufficient. Keep saves, their `CGSSquadSize` metadata folder and mission backups together.

Phase 10B builds its own compatible versions of Cycle Six, Dog Tag and Orders Six. Use one copy of each ASI. Advance Four and Orders Six share a filename and dispatch site. The Phase 10A preview and Phase 10B menu also share a filename. Keep older versions outside the loader path.

## Experiments and test guides

| Module | Output | Purpose |
|---|---|---|
| [Phase 10B Squad Size](tests/SquadSize/README.md) | `CGSSquadMenu.asi` | Select the Mission 01 roster and associate its size with each save. |
| [Phase 10A preview](tests/SquadMenu/README.md) | `CGSSquadMenu.asi` | Historical menu prototype. Only six could continue. |
| [Phase 9B Orders Six](tests/OrdersSix/README.md) | `CGSAdvanceFour.asi` | Five teammate orders, with a separate five-soldier route in the Phase 10B build. |
| [Phase 9A Follow diagnostic](tests/FollowDiag/README.md) | `CGSFollowDiag.asi` | Observe six-soldier follow ownership, registration and movement. |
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

## Historical standalone builds

Use Windows with Zig 0.14.1 on PATH, or set the environment variable `ZIG` to the full path to `zig.exe`. Run the desired commands from the repository root in PowerShell.

```powershell
.\tests\AdvanceFour\build.cmd
.\tests\FollowFourV2\build.cmd
.\tests\HudDiag\build.cmd
.\tests\HudMarker\build.cmd
.\tests\CycleSix\build.cmd
.\tests\DogTag\build.cmd
.\tests\FollowDiag\build.cmd
.\tests\OrdersSix\build.cmd
.\tests\SquadMenu\build.cmd
```

Each script targets `x86-windows-gnu`, runs its standalone test and writes the ASI to `staging\` on success. Tests read the reference executable without starting the game. The scripts refuse to overwrite an existing ASI. Preserve earlier builds separately before rebuilding.

## Standalone installation and rollback

1. Exit the game and back up your saves and existing mods. Use a working ASI loader configured to load the game's `scripts\` directory.
2. Keep older Cap3 and Follow Four v1 builds outside loader search paths. Copy only the desired staged `.asi` files into `scripts\`. Use only the command builds that match your roster.
3. Start a fresh single-player session. Check the matching `.asi.log` files beside the modules. Startup messages show initialization. Confirm movement and HUD placement visually.
4. To roll back, exit fully and remove only the modules you added. Restore your saved versions if needed. Never hot-unload an ASI.

This repository contains source, test harnesses, build scripts and documentation. Supply your own game and loader. Game assets, compiled binaries, local logs, backups, reverse-engineering databases and private research exports are excluded.
