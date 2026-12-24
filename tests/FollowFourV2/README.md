# CGS Follow Four v2 — experimental reverse-link test

Close the game, move CGSFollowFour.asi outside loader directories and add only `CGSFollowFourV2.asi` beside CGSAdvanceFour.asi. Keep Cap3 disabled. Use a five-person single-player mission with four healthy teammates. Save first. Test Go Here, Follow, walking away, Halt, Follow again, then switch leaders and repeat. Test the group menu and shortcut separately. Exit fully before removing v2 or restoring v1. No hot unloading.

V1 logged mask=F missing=0 retry=0 with leaders 364, 3 and 0. That is per-unit status, not proof of movement. 0049870B stores the leader at unit+0x6C8 before 0049871F calls 004CC660. This routine checks only three normal slots at leader+0x6E8 through +0x6F0. Flagged units (+0xF9A mask 4) can occupy +0x6F4. Counting at 004CC620 and removal at 004CC6D0 include all four. 004D05DF has a four-entry switch with the four-unit case at 004D0D10. At 004D11EB that path reads the fourth pointer. Compatibility with ordinary teammates is experimental.

V2 runs after the two group Follow calls. It requires five visible soldiers, four eligible teammates with matching leader pointers and movement state 2, and three distinct teammates already registered. Only then can it atomically fill the empty fourth slot with the missing pointer. No unit flags are altered. Native removal handles unlinking. No persistent pointers are kept by the ASI. A later special follower could need the slot. Watch for incorrect spacing, failure to stop, leader changes or crashes.

Read CGSFollowFourV2.asi.log beside the ASI. APPLIED confirms startup. REGISTERED identifies the candidate by ID. SKIP fourth occupied indicates no write. follow and owner are masks in team order. first3 marks members found in the ordinary slots. An F means all four. Only the first 96 checks are logged. A successful registration does not demonstrate physical movement.

Zig 0.14.1 built the staged Win32 ASI. Set ZIG to the compiler path for build.cmd. The harness passed 1,000 mock registrations, both input paths and rejection cases. The ASI declined a separate Win32 host. A later single-player test confirmed that all four teammates followed.
SHA-256 236fe4fb91ce903ea8291a6734bf5f6d55a3c45bfaf79348fb04eb181bd161f8
