# Phase 4 | Cyan placement marker

Single-player visual test. With a five-entry soldier list, watch for one solid cyan rectangle just left of the first native slot. The code draws no soldier data, accepts no input and issues no orders. No sixth unit is needed.

## Test
Enter a five-soldier mission. Observe for 10 seconds, take a screenshot with resolution noted, switch leaders twice, try Go Here and Follow Me, pause and resume, then exit to the menu. Note flickering, overlap, displacement or a marker remaining after the HUD disappears. For rollback, exit fully and remove only scripts/CGSHudMarker.asi. Never hot-unload.

## Implementation
Zig 0.14.1, Win32 x86. Run build.cmd with ZIG set and no previous staging/CGSHudMarker.asi. The harness uses the reference executable for identity and mock graphics calls. The worker checks the exact host, file hash, base, code and original slots. Only aligned dispatch pointers in the loaded process change. No instructions are edited. The module remains pinned until exit.

CGSHudDiag keeps +4C on the owner and +50 on the list. This separate experiment wraps the owner's +54 at 006CCCBC (0059EBA0) and the dog tag's +50 at 006CC978 (005A6640). Both original methods run. The tag callback forwards five stack arguments and samples list+C0 only for the current owner's cached list and matching tag. The marker runs after the owner's own child traversal, before the outer +4C method completes. Later layers may cover it. This differs from the Phase 2 outer-return proposal to avoid replacing diagnostic callbacks.

The greatest observed local row Y anchors the marker. Phase 3 geometry predicts x=1320, y=713, width=205, height=104. This assumes logical coordinates map to the active viewport. The game may use a different origin. There is no draw if geometry fails checks. The marker requests one color-only D3D9 Clear rectangle, with no depth or stencil clear, no device state setters and no persistent graphics resources. It requires matching current target and back buffer pointers and no additional active targets. A wrapper or offscreen render path may cause a skip. The presentation counter suppresses duplicate draws.

## Log
scripts/CGSHudMarker.asi.log records PID and activation, then counters every two seconds for up to one hour. Drawing continues after the logging limit. A pre-existing log over 4 MiB prevents activation. ACTIVE only confirms the callbacks installed. drawn counts successful API calls, not visible pixels. Last geometry may be stale when skipped.

| last | Meaning |
|---|---|
| 0 | Graphics call succeeded |
| 1 | Device or frame counter unavailable |
| 2 | Same presentation interval |
| 3 | Viewport unavailable |
| 4 | Geometry outside accepted bounds |
| 5 | Render target or back buffer unavailable or different |
| 6 | Surface and viewport mismatch |
| 7 | Additional targets or unresolved target state |
| 8 | Graphics call failed |
| 9 | List identity, eligibility or context unavailable |
| 10 | No matching tag visit with valid Y |

The standalone tests verify forwarding, mocked duplicate suppression, placement, rejected conditions and reference release. Actual visibility, alignment, later overlays and coexistence with game mods require in-game verification.
