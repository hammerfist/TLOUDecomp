# src/shared/corelib/: the leaf library

Original `shared/src/corelib/` (TUs 1472-1535, about 147 KB). Everything else calls it and it calls nothing
above it: memory and allocators, the job system and threading wrappers, containers, CRC/string-id hashing,
channelled text output (`msg`), and maths. Highest fan-in in the image (`corelib/memory`: 7,475 incoming
call edges), so its signatures propagate everywhere.

Read: `docs/subsystems/corelib.md` (per-TU map, allocator contexts, job system, quirks),
`docs/subsystems/corelib-pilot.md` (asserts, allocation and spin-lock idioms), and
`docs/workstreams/corelib-cleanup.md` (31/31 done).

## Areas and headers

| Directory | Content | Header |
|---|---|---|
| `memory/` | heap, pool, tagged-heap, heap-arena, bigmalloc, scoped temp allocator, memory map, global `new`/`delete` | `unk/corelib-memory.h`, `unk/memory.h`, local `allocator-*.h` |
| `job/` | job system, scheduling, job mutex, spawner job, job trace | `unk/job.h`, `job/job-system.h` |
| `system/platform/` | thread, mutex, semaphore, condition variable, socket wrappers | `unk/job.h` and file-local |
| `containers/` | fixed-size heap, tagged heap | `containers/fixedsizeheap.h` |
| `util/` | `msg.cpp`, `msg-mem.cpp` (text output channels) | `unk/msg.h` |
| `tree/` | kd-tree | file-local |

`corelib/math` (TUs 1483-1500) is a directory *guess* from position and `acosf`/`asinf`/`atan2f` use; no
path string supports it. Such TUs stay in `src/unsorted/` (about half of the corelib TUs are there, as
`tu_1472.cpp`..`tu_1530.cpp`); this file applies to them as well.

## Conventions

* corelib TUs do **not** carry the ndlib per-TU helper pair (no `ND_TU_STATIC_HELPERS`).
* Allocator virtuals take `(size, align, file, line, func)` / `(ptr, file, line, func)`; global `new`/
  `delete` are thunks that pass `"UNKNOWN"`. Keep those exact argument lists.
* Spin locks, bit sets and struct clears have fixed instruction shapes (`corelib-pilot.md`): write them so
  they compile to the same shape instead of using a modern atomic helper that changes the code.
* Keep original quirks (self-deadlock path in `msg-mem`, compiled-out prints in the allocation tracker) and
  document them; listed under "Quirks kept" in `corelib.md`.
* `corelib-pilot-externs.h` is legacy: move a declaration to `include/unk/` when you touch it.

## Common mistakes

* Changing an allocator or job signature without rebuilding every includer: it breaks dozens of TUs.
* Assuming jobs run on fibers: only suggested by libSceFiber use, not verified.
