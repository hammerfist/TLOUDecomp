# ndlib/ndphys (shared/src/ndlib/ndphys)

Small area of the engine's own Havok glue. TUs 1196 (`wind.cpp`), 1197 (`havok-cast-filter.cpp`), 1198 (rigid body helpers),
1199 (no path string; the group filter) and 1200 (`gamephys.cpp`). Shared declarations are in
`src/include/unk/ndphys.h` (owned by the gamelib Havok bridge) and `unk/bound-frame.h`.

| TU | File | Status |
|---|---|---|
| 1197 | `src/shared/ndlib/ndphys/havok-cast-filter.cpp` | 29/29 `reconstructed` / `compiles` (seralliser) |
| 1200 | `src/shared/ndlib/ndphys/gamephys.cpp` | 7/7 (claude-opus) |
| 1196 | `src/shared/ndlib/ndphys/wind.cpp` | 27/29, two inline library virtuals excluded |
| 1198 | `src/unsorted/tu_1198.cpp` | 26/26 compiled |
| 1199 | `src/unsorted/tu_1199.cpp` | 35/35 compiled |

## Body queries and motion (TU 1198)

The two low bits of the entity owner at +0x18 distinguish a direct body (1) from a jointed
body (2). The jointed path uses the process handle at +0x30 and arrays with strides 0x60
and 0x50. The type of the second record and the input type of `sub_0a6c4c0` remain unresolved.
The file also covers centre of mass, inertia and conversion of motion to game coordinates.

## Group filter (TU 1199)

The constructor calls the same base constructor as the cast filter. Each of the 64 layer
masks is 64 bits. Updates affect both sides of a layer pair. The group number occupies
the top 12 bits. Zero is reserved. The lower fields select a layer and two seven-bit
values for same-group rejection. A child can replace each of those three fields separately.
The concrete dispatcher type remains uncertain. See `tu_1199.cpp` for the different rules
used to read the original and the merged filter values.


## Cast filter (TU 1197)

`Unk_CastCollisionFilter`: vt 0x14ecfb8 (no RTTI, five address points), 0x68 bytes, always built on
the stack by the cast code in gamelib (TUs 958, 1003, 1006, 1008) and destroyed with the complete
destructor. It derives from the library's base collision filter (`Unk_HkCollisionFilter`, vt
0x1504220, constructor `sub_0f381e0`, data size 0x48), sets `m_type` (+0x38) to 4 and adds one
0x20-byte parameter block at +0x48 (`Unk_CastFilterParams`):

| Offset | Default | Use |
|---|---|---|
| +0x48 | -1 | layer mask: bit (filter info mod 64) must be set; bit 0 always passes |
| +0x50 | 0 | a shape whose user data shares a bit with it is rejected |
| +0x58 | 0 | rejected group (filter info >> 20); 0 disables the test (collidables only) |
| +0x60 | 0 | bit set indexed by user data (mod 64) of rejected shapes |

Child shapes of a container are tested with the container's slot +0x28 (filter info, layer test only)
and, when either user-data mask is non-zero, the child's user data: per-key values from the shape
itself for type-0x11 shapes with byte +0x2e set (index from library `sub_0fa5500`), the shape's own
user data for other type-0x11 shapes, otherwise the child built by container slot +0x30 in a
0x200-byte stack buffer. Collidables whose shape is type 0x11 with +0x2e set always pass. Slot 7 is
unsupported: it asserts (`isCollisionEnabled`, line 150) and returns true.

Build (upstream clang): 7 MATCH (complete destructor and its four thunks, two helpers), 2 MATCH*
(slot 7 and its thunk; assert handler reference), 20 MISMATCH. The differences are codegen only:
the group test compiled branch-free, frame setup and TLS access in the deleting destructors, vtable
addresses loaded through relocations instead of from one base, and jump thunks where the original
has full copies.

### Evidence about the library base classes

* The complete destructor is a bare `ret` and the deleting destructor frees without a call
  (0xa6b880, 0xa6b8d0): every base destructor (`Unk_HkReferencedObject`, the four filter
  interfaces, the base filter) is empty and inline. `unk/ndphys.h` now declares them so.
* Slot 4 of the base vtable, of the group filter's vtable (0x14e7590) and of the cast filter's
  vtable is the same function, 0x8dc130 (empty, in TU 916). It is an inline member of the
  library base, emitted once, not an override.
* The base implements slot 8 itself (0xf38230, thunk 0xf38240: returns its 8th argument); slots 5-7,
  9 and 10 are pure (`0x1086010`).

## Proposals for other owners

* `collision-filter.cpp` (TU 916, o55-gphys-1): 0x8dc130 is attributed there as
  `Unk_NdCollisionFilter::vf_20`. Per the evidence above it is the library base's inline slot 4
  (it fills the same slot in vt 0x1504220), so the marker belongs to `Unk_HkCollisionFilter::vf_20`.
* `Unk_CastFilterParams` and `Unk_CastFilter` (per-probe block stored by `sub_0936670`) have the same
  0x20-byte shape; whether they are one type is UNRESOLVED.

## Shared-header changes (TUs 1197 and 1199)

* Destructors of `Unk_HkReferencedObject` and `Unk_HkFilterIface1-4` are now inline and empty.
* Interface slots `vf_30`, `vf_38`, `vf_48`, `vf_50` (and the matching `Unk_HkGroupFilter`
  overriders) return `Unk_HkBool` and take the parameters the cast filter reads; unread parameters
  are `const void*` (types UNRESOLVED), `vf_38` takes the seven arguments established by TU 1199.
* New: `Unk_HkShape`, `Unk_HkShapeContainer`, `sub_0fa5500`, `Unk_HkCollisionFilter`,
  `Unk_CastFilterParams`, `Unk_CastCollisionFilter`.
* Every other includer (`collision-filter.cpp`, `havok-contact-callback-queue-util.cpp`,
  `havok-world-space.cpp`, `rigid-body-tracker.cpp`) builds with the same MATCH / MATCH* / MISMATCH
  counts before and after the change.

### Shared-header changes for the internal link audit

The declaration of `sub_09f6e60` in `unk/ndphys.h` now returns bool. TU 1113
sets AL to 1 after the pose lookup and the caller at 0xa1aef0 tests AL before
using the output rows. The output pointer is the second argument and the joint
index is third. The other callers discard the return value.
