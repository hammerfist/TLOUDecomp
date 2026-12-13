# Climb and drop probes

The image identifies TU 568 as `game/player/jumps/player-climb-jumps-new.cpp`
in the assertion at 0x589b53. TU 574 has no known source path. Its constructor
at 0x5a7d50 is called by 0x58e360 for the embedded probe controller at +0x20.
The interface and the 0xa0-byte entry are in `unk/player-climb-jumps.h`.
Names for the specific jumps and probe purposes are inferred.

## Object layout

* The four height variants and swim variant share construction through the
  vtable group at 0x14c07e0. They have vptrs at +0, +8 and +0x28. The
  factory hands out the +8 interface. Calls through the last vptr use the
  probe interface. The automatic jumps use the primary interface for
  `Unk_PlayerJump`.
* The list header at the start of the storage passed to 0x58aa30 contains an
  entry pointer, current count and capacity. The job starts at +0x10,
  the probe count at +0xe0 and the frame stamp at +0xe4.
* The entry copy at 0x58e260 rebinds the feature edge and copies a vector,
  a bound frame, a rating at +0x90 and a byte at +0x94. An assertion
  at 0x58e2d4 identifies the rating. 0x58b910 checks job readiness and
  rejects a stamp older than one frame. It keeps the lowest accepted rating.
  Its optional previous entry is the *previous winner*, which can differ
  from the second lowest rating.

## Drop checks

The TU 574 vtable group starts at 0x14c43b0, with its address point at
0x14c43c0. Slots +0 and +0x10 dispatch through 0x58a760 and 0x58a7d0.
0x5a8570 returns six probes per edge. 0x5a7de0 writes them in this order.

| Index | Query | Use at 0x5a8580 |
| --- | --- | --- |
| 0, 1 | Clearance around an offset point | Reject short drops if either hits |
| 2, 3 | Same downward span, layer bit 4 added for the second | Compare depths and consult 0x59e4d0 for surface bit 0x4000 |
| 4 | Short upward segment offset from the wall | Reject a hit on the ordinary path |
| 5 | Across the edge along its top normal | For edge flag 8 only, test hit object slots +0x3e8 and +0x3f0 |

The base thresholds are 1.5 and 0.6 at +0x100 and +0x104. The controller
stores the player record and unique id at +0x108 and +0x110 before calling
0x58b910. 0x5a8580 resolves that handle only on the surface-specific path.

## Verification limits

Both translation units compile and map all 179 markers. The build figures
below are from the local reconstruction. No runtime comparison was performed.

| TU | Compiler | MATCH | MATCH* | MISMATCH |
| --- | --- | ---: | ---: | ---: |
| 568 | Project default | 44 | 15 | 108 |
| 568 | Clang 3.8.1 | 47 | 56 | 64 |
| 574 | Project default | 5 | 1 | 6 |
| 574 | Clang 3.8.1 | 5 | 3 | 4 |

The prototype checker sees an extra return buffer at 0x588dc0
(`Unk_AnimTrack`) and indirect input copies at 0x58a200, 0x58b4a0, 0x58f740
and 0x58fa00 (nontrivial `Unk_Vec4`). The signatures of 0x588ea0 and
0x588f20 lack direct caller evidence. 0x589040 passes the values 2 and 1
to 0x6fa6c0. The declaration here preserves the register values, although
the prior reconstruction of that constructor types both arguments as
booleans. This discrepancy and checks of the provisional external
signatures remain open.
