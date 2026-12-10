# src/shared/ndlib/: engine library

Original `shared/src/ndlib/` (TUs 1010-1471, about 2.9 MB). The engine layer between corelib and gamelib:
the process (game object) system, file I/O and package loading, the script runtime, text and string ids,
utilities, animation, camera, rendering, physics wrappers, networking and debug tools.

## Areas, write-ups and headers

| Directory | Content | Read | Header |
|---|---|---|---|
| `process/` | `Process`, process manager/tree/heap, spawn, events, clock, `BoundFrame` | `docs/subsystems/ndlib-process.md` | `unk/process.h`, `unk/process-handle.h`, `unk/bound-frame.h` |
| `io/` | FIOS2 file system, packages, loading heap, prefetch, streaming, pad input | `ndlib-io.md`, `ndlib-io-package-mgr.md` | `unk/ndlib-io.h`, `unk/sce-fios2.h`, `unk/sce-pad.h` |
| `script/` | DC modules, script manager, natives registration, interpreters | `ndlib-script.md` | `unk/script.h` |
| `text/` | language manager, parser, string-id selection | `ndlib-script.md` (text section) | `unk/text.h` |
| `util/` | bitstream, boxed values, FSM, type factory, string cache, ... | `ndlib-util.md` | `unk/ndlib-util.h`, `unk/hash.h` |
| `memory/` | `smalloc`, level memory, relocatable heap | `ndlib-memory.md` | `unk/ndlib-memory.h` |
| `anim/` | anim layers, snapshots, IK, joint modifiers, plugins | (none yet) | `unk/anim-layer.h` |
| `render/` | `ndgi` device layer, `ngen`, lighting, particle, interface | `ndlib-render.md` | `unk/render.h` |
| `net/`, `netbridge/` | NP/session/HTTP wrappers; mail and SQL proxy (dev tooling, inferred from names) | (none yet) | `unk/sce-net.h` (netbridge) |
| `ndphys/` | Havok glue: cast filter, rigid-body handles, wind, group filter | `ndlib-ndphys.md` | `unk/ndphys.h`, `unk/bound-frame.h` |
| `camera/`, `debug/`, `profiling/` | small areas | (none yet) | |

All write-ups are in `docs/subsystems/`. Module order and call graph: `docs/subsystems/overview.md`
sections 5-7. Process is the root of the type hierarchy: `docs/structures/type-system.md`.

## The per-TU helper pair (every ndlib file)

Every ndlib object begins with two byte-identical, uncalled internal functions (a bounded `vsnprintf`,
191 bytes, and an "An assertion fired in" printer, 285 bytes). Emit them with
`ND_TU_STATIC_HELPERS(sub_A, sub_B)` from `unk/nd-tu-statics.h`, with markers
`// @func 0x... sym=_ZL11sub_XXXXXXXPcmPKcz` and `sym=_ZL11sub_YYYYYYYPKcibS0_z`. `check` reports those two
markers as `W-MARKER-DANGLING`; that warning is expected. The external copy all calls go to is
`SafeSnprintf` at 0x704d30 (in a gamelib TU).

## Dependencies

* Down: corelib (memory, job, msg, hashing). Calls up into gamelib/game go through vtables and registered
  callbacks; direct ndlib -> gamelib edges in the call graph are mostly inline code emitted in another
  object (`overview.md` sections 1 and 6). Verify such an edge before declaring a dependency. Keep virtual calls virtual.
* `CheckProcessAccessConflict` guards parallel process access (2,203 callers): keep every call.
* `ndgi` is the only heavy user of Gnm/Gnmx; `io` the only FIOS2 user. Declare those SDK and library
  interfaces; never reconstruct them.

## Common mistakes

* Widening `Process` or a process subclass from one function's view: layouts and slot tables live in
  `unk/process.h` with evidence tags; check the constructor and the type-registration record first.
* Treating `-win` file names under `render/` as non-PS4 code: they are in this build.
* Using a script native's registered name as its C++ function name without the `string-evidence` class and
  the registration address in `notes`.
