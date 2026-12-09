# src/shared/ailib/: shared AI library

Original `shared/src/ailib/` (TUs 690-708, 259 functions, about 67 KB). Post (cover point) generation and
scoring (`posts/`), agent snapshots (`agent/`), small AI utilities (`util/`, e.g. the spatial black list),
and a `simple/` directory known from the module map. No write-up yet; module map in
`docs/subsystems/overview.md` section 4.

## Dependencies

Uses ndlib (process, script, util) and corelib; used by `t1ps4/game/ai` (the main consumer) and gamelib
gameplay AI. Shared headers in use: `unk/process.h`, `unk/script.h`, `unk/ndlib-util.h`, `unk/simd-vec.h`.
There is no `unk/` header for ailib types yet: create `unk/ailib.h` (following `src/include/AGENTS.md`)
when a type is needed by a second TU, instead of a file-local copy in each TU.

## Notes

* Like gamelib, ailib TUs do not carry the ndlib per-TU helper pair.
* Maths-heavy code (post scoring) is SIMD: use the vector types in `unk/simd-vec.h` and keep the operation
  order from the disassembly; reassociating float operations changes results.
* Only 9 of the 19 TUs have a path string; the others are in `src/unsorted/` and follow this file.
