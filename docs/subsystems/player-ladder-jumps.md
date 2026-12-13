# Ladder jumps (TU 571)

The assertion strings in `DoJumpAction` at 0x596fed and `CanJump` at 0x59b632 identify the source path and these two function names. The labels assigned to individual jumps are data. Class and field roles in `unk/player-ladder-jumps.h` remain inferred.

## Object layout

The startup routine at 0x59bab0 registers eight factories. The first six save the primary pointer in globals 0x15f78b8 through 0x15f78e0 and return the jump interface at +8. The third interface at +0x28 addresses the edge probes. The primary table of the two lateral dismounts has three extra slots, moving the secondary address points within their vtable groups. Each destructor restores the tables of 0x14c21e0 before releasing the job at +0x40.

The last two factories place the jump interface at offset zero. The automatic mount stores a feature edge, two frames and a traversal pack handle. The bottom dismount stores a hand locator and a ground frame. Both use the move action controller's owner at +0x118.

## Selection and animation

The probe results feed a frame at +0x120 and cached edge records at +0x1a0 and +0x1d0. The search at 0x598a70 selects the highest qualifying edge before checking the strict vertical interval of 0.25 to 1.5 units. Its output can therefore change even when it returns false. The paired animation path uses the second edge to set the second action's target. The two action pack searches at 0x598240 and 0x59ae80 use different filters. The latter preserves the original partial write to the search flags at +0x40. Only the low three bits are cleared.

## Verification and open questions

All 148 functions compile and map under both compilers. Clang 23 reports 41 MATCH, 17 MATCH* and 90 MISMATCH. Clang 3.8.1 reports 41 MATCH, 37 MATCH* and 70 MISMATCH. The static ABI checker reports no contradictions. Its warning at 0x59a8e0 concerns the two non-trivial by-value vectors passed by hidden pointers in rdx and rcx, visible in the caller at 0x59a8a0.

An isolated native harness checked 6,400 two-edge combinations and 16 probe masks using synthetic data and mocked dependencies. It did not exercise game animation or navigation. The ownership and full layout of external controller interfaces remain uncertain. Common-action calls use their separately recovered symbols. The double-blend constructor call preserves the observed integer flag value 2 in r9 even though the existing declaration uses bool. The unresolved external tables and helpers require further work before linking.
