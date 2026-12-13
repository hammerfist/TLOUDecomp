# Player strafe, sprint and knockdown

## Registration

The initializer at `0x4def70` (TU 505) registers `KnockedDownFalling` and
`KnockedDown` with priority 1, and `ReviveCharacter` with priority 6. The
initializer at `0x50d450` (TU 520) registers `T1Strafe` and `Sprint` with
priority 6. Both use the `Player` group. The four subordinate cover states
use a separate initializer with a final argument of 3.

| Registered name | Descriptor | ID in transition checks |
| --- | --- | --- |
| NoCoverState | 0x15f3c98 | 0xbd95d56b |
| EnteringCoverState | 0x15f3cb0 | 0x04ceb1c5 |
| InCoverState | 0x15f3cc8 | 0x53f9fb97 |
| ShareCoverState | 0x15f3ce0 | 0x3b2e5d43 |

## Strafe controller

The factory at `0x500180` allocates 0x1630 bytes. The base is a
`MoveActionController` with an owner at +0x118. The body embeds a
`Unk_CoverApTracker` at +0x220, cast jobs at +0xb60 and +0xc30 and 16
feature references at +0xd00. The latter have stride 0x90 and source
2 means uninitialized. The count, capacity and array pointer are at
+0x1600, +0x1604 and +0x1608. The factory leaves +0x1625 untouched.
At `0x50ca70` this byte can force a mode change, which then clears
the byte and records the frame number at +0x1618.

The feature test at `0x50c350` accepts a wall normal dot product above
0.85 or an absolute secondary normal dot product above 0.85. It then
requires a squared distance below 0.25 to the plane. Source 0 uses
rigid-body local coordinates. Other initialized references provide
world coordinates. The accessor names and source check come from
the assertion strings in `feature-db-ref.h`.

The assertion at `0x50c0b5` supplies the name `GetCoverAngle`. The
calculation transforms the camera's horizontal direction into the local
frame. Bit 3 at action offset +0x168 stores the previous centering test
for a 20/35 degree threshold. Bits 1 and 2 at the same offset track the
two end constraints in `0x504d80`. The turn and probe logic consults
the current mode settings and the `cover-type-low` overlay.

## Knockdown details

At `0x4dbed8` the floating-point denominator subtracts a value from
itself. The reconstruction retains this operation and the original
operand order of the following SIMD clamps. The probe routines at
`0x4de750`, `0x4deb00` and `0x4dec30` partially initialize the same
scratch layout. A negative fraction denotes a miss. The last routine
also excludes hits on processes with type ID 0x683456b5.

## Verification limits

The source and local declarations come from the image and existing
shared headers. Callback argument types, unused parameters and the
meanings of unnamed controller bytes remain inferred. A successful
compile and static ABI checks alone do not establish runtime equivalence.
The current environment lacks Unicorn for differential emulation.
