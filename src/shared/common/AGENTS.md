# src/shared/common/: start-up and main loop

Original `shared/src/common/` (TUs 0-22 region, interleaved with game glue). Holds `main` and the boot
stages, the allocator setup, game init and draw-script init. Boot order, stage addresses and what each stage
calls: **`docs/subsystems/startup.md`** (read it first; its verified/inferred labels are reliable).

## Files

`common-main-ps4.cpp` (TU 5: `main`, `SystemConfig`, `SystemInit`), `common-game-init.cpp`,
`common-allocator.cpp`, `common-drawscript-init.cpp`. Declarations: `include/unk/startup.h`.

## Dependencies

Calls into almost every library during init: corelib memory/job, ndlib process/io/script, gamelib level,
and game code. `common` is the only module that calls libSceSystemService and libSceRemoteplay. The
dialogue/vox audio code is also labelled `common/audio` in the module map (no source here yet).

## Notes

* A boot stage fails when it returns a value greater than 0; keep each stage's exact failure path
  (`puts` + return 1, or continue to `GameClose`), as documented in `startup.md`.
* Several stage functions are large and touch many subsystems. Reconstruct callees as declarations in their
  owners' headers; do not pull another subsystem's code into these files.
* `common-allocator.cpp` contains one-byte `ret` functions that other vtables reuse (inline virtuals
  emitted once): they are not evidence that those classes belong to `common`.
