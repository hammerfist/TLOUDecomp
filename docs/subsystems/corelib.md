# corelib (shared/src/corelib)

Per-agent sections. Each agent adds only its own section.

## recon-f: unlabelled corelib TUs, sockets (TUs 1472-1478, 1483-1501, 1520-1522, 1525-1526, 1529-1530)

None of the unlabelled TUs below has a `__FILE__` or other source-path string, so all
of them live in `src/unsorted/tu_NNNN.cpp`; only TU 1520 has a proven path. No function
name below has evidence unless it is stated; every other function keeps its `sub_` name,
and its role is recorded in `notes`. TUs 1523 (msg.cpp) and 1524 (msg-mem.cpp) belong
to recon-e. `0xc85e10` and `0xc85f10` (TU 1524, `named` by the lead) are unclaimed.

### What each TU is

| TU | Range | File | Identity (evidence) |
|---|---|---|---|
| 1472 | 0xc648a0 | tu_1472.cpp | `return false` predicate stub; only caller sub_0004070 (frame stats) |
| 1473 | 0xc648b0 | tu_1473.cpp | `return true` predicate stub; same caller |
| 1476 | 0xc68570 | tu_1476.cpp | `sub_0cdf100(data, size, out16) == 0`. The callee is SDK code (TU 1592) producing a 16-byte digest, so MD5 is suspected but not proven |
| 1477 | 0xc68580..0xc6873b | tu_1477.cpp | FNV-1 / FNV-1a, 32- and 64-bit, buffer and C-string variants; the basis is a parameter (prime constants) |
| 1478 | 0xc68740..0xc687ec | tu_1478.cpp | CRC-32: reflected (table 0x11967f0) for buffers and strings, plus MSB-first 0x04C11DB7 = StringId32 (table 0x1196bf0). Both tables were compared with generated tables |
| 1483 | 0xc6d560.. | tu_1483.cpp | AABB `{min,max}`: validity test, clamp, slab parameters, segment clip, ray cast, SAT segment overlap, split along an axis |
| 1484 | 0xc6ddd0.. | tu_1484.cpp | 4x4 matrix NaN check; orthonormal basis from two directions |
| 1485 | 0xc6e0b0.. | tu_1485.cpp | Quaternion (x,y,z,w; Hamilton product): yaw from direction, from basis, log/exp/pow, rotate-towards with an angle limit, Catmull-Rom, to Euler |
| 1486 | 0xc6ecd0.. | tu_1486.cpp | Gauss-Legendre quadrature (2/3/4/5/6/10/15-point tables), smoothstep, cosine ramp |
| 1487 | 0xc6efb0.. | tu_1487.cpp | Y-axis cylinder (centre, radius +0x10, half-height +0x14) queries |
| 1488 | 0xc6f390.. | tu_1488.cpp | 3x4 transform: from pos+quat, identity, rotate/transform (two identical copies) |
| 1489 | 0xc6f650 | tu_1489.cpp | `{pos, quat}` from a 4x4 matrix |
| 1490 | 0xc6f700..0xc6fccd | tu_1490.cpp | **RNG**, not math: Marsaglia "Mother-of-All" in Agner Fog's CRandomMother form (constants 2111111111/1492/1776/5115, seed multiplier 29943829), float in [0,1), polar Gaussian, observer hook `g_153d918(uint32)` |
| 1491 | 0xc6fcd0.. | tu_1491.cpp | Vector helpers: unit test, signed angle about an axis (degrees), axis-angle rotate, length clamp |
| 1492 | 0xc70180..0xc722a6 | tu_1492.cpp | Ashima/Gustavson webgl-noise simplex noise 2D/3D/4D (constant set), plus 1-, 2- and 3-channel wrappers |
| 1493 | 0xc722b0.. | tu_1493.cpp | 2D value noise (Hugo Elias style) and 64-entry gradient noise with fBm (used by `$script::perlin-noise`) |
| 1494 | 0xc72c20.. | tu_1494.cpp | Plane-set culling of boxes and spheres (0 outside / 1 inside / -1 intersecting) |
| 1495 | 0xc73470.. | tu_1495.cpp | 3x3 matrix: identity, inverse, from quaternion; Shoemake `Eul_FromHMatrix` |
| 1496 | 0xc73930.. | tu_1496.cpp | Next float up/down by bit manipulation (denormals skipped) |
| 1497 | 0xc73ab0.. | tu_1497.cpp | Shoemake `Eul_ToQuat`, quaternion to Euler |
| 1498 | 0xc73f30.. | tu_1498.cpp | Local box plus 4x4 transform: world AABB, 8 corners |
| 1499 | 0xc741f0.. | tu_1499.cpp | Bounding spheres: grow, from 2 points, Ritter, sphere/segment, line/sphere roots |
| 1500 | 0xc754c0.. | tu_1500.cpp | Yaw/pitch pairs in degrees, direction conversions |
| 1501 | 0xc758d0..0xc76cf4 | tu_1501.cpp | **AllocationTracker**: the class name is in the TU's own messages (0x1198fe1, 0x1199040). vt_14f4360 (15 slots), 0x38-byte records, used-record bit array, hashtable.h `Insert` (assert `m_pDeadList != NULL`), spin lock |
| 1520 | 0xc82fe0..0xc84077 | shared/corelib/system/platform/socket-ps4.cpp | Socket wrapper over libSceNet/ScePosix (proven path). Assert-evidenced names: `SetSocketOption`, `GetSocketOption`, `Receive`, `ReceiveFrom`, `Select`, `CreateSocket`, `ShutdownNetwork`; `ResolveAddressByName` is medium (pool/resolver name string) |
| 1521 | 0xc84080.. | tu_1521.cpp | Bounded strncpy that always terminates; static-buffer variant (g_1b764b0) |
| 1522 | 0xc84100.. | tu_1522.cpp | Abstract base of the msg output objects (vt_14f4f00) and ANSI colour tables |
| 1525 | 0xc86820.. | tu_1525.cpp | Result-code to message lookup by facility (0x4f1..0x4f6, 0x701 Linux errno; 0 goes to `strerror`) and an errno-to-result table |
| 1526 | 0xc869a0.. | tu_1526.cpp | "npid" name override with a fallback to the `realuser` name g_1b76710 |
| 1529 | 0xc86bc0 | tu_1529.cpp | Path shortener into the static buffer g_1b767a0 |
| 1530 | 6 functions | tu_1530.cpp | Create / destroy / get / set for the TLS slots `tls_m098` and `tls_m090` |

Shared provisional headers added: `unk/hash.h` (TUs 1477/1478), `unk/simd-vec.h`
(`Unk_Vec4`, dot/rcp/rsqrt-NR helpers), `unk/mat33.h`, `unk/sce-net.h`; small additions to
`unk/startup.h`, `compat/math.h`, `compat/stdlib.h`, `compat/string.h`.

### Status (recon-f, 203 functions)

* **matched / byte-matched: 21.** 0xc648a0, 0xc648b0, 0xc6f9d0, 0xc6fa20, 0xc6fc60,
  0xc754c0, 0xc766c0, 0xc76b30, 0xc76b40, 0xc76b50 (AllocationTracker slots), 0xc82fe0, 0xc83010, 0xc83070, 0xc83080, 0xc83090, 0xc833a0, 0xc834f0, 0xc84150,
  0xc843b0, 0xc869a0, 0xc86a20.
* **reconstructed / compiles: 175.** A few more are MATCH\* (match apart from unverified
  relocation targets). The rest differ mainly in register allocation and block order,
  which is expected from clang 23 compiling SIMD intrinsics.
* **named: 7.** 0xc70590, 0xc70960, 0xc70ca0, 0xc71420 (simplex noise kernels, 0.8-3 KB),
  0xc72e30 (sphere vs planes), 0xc74510 (sphere vs triangle, no callers), 0xc766d0
  (AllocationTracker report). Each has a role note in the DB.

### Caveats and unresolved items

* **Float precision.** `vrcpps` / `vrsqrtps` with one Newton step are reproduced with
  the same intrinsics. Their results differ between CPU vendors, so the outputs are
  bit-exact only on Jaguar-class (AMD) hardware.
* **Alignment.** `Unk_Vec4` is declared 16-aligned, so the rebuild uses `vmovaps` where
  the original uses `vmovups`.
* **`_FSin`.** Every call site in the image also sets `esi = 0`, which suggests a
  third argument that `compat/math.h` does not declare. Needs a decision by the lead.
* **Original bugs kept as found:**
  * 0xc6d7c0: clipped end is relative to the already-moved start.
  * 0xc72540 / 0xc72650: swapped interpolation weights.
  * 0xc72940 / 0xc72a80: far-corner offsets use (1-f).
  * 0xc70410: truncating fract.
  * `SetSocketOption` / `GetSocketOption`: map options 6/7 to opposite levels.
  * `CreateSocket`: treats only 0 as failure.
* **Open questions:**
  * The `g_153d918` hook type: startup.h declares it `void(void)`, but the code passes a uint32.
  * Meaning of `g_1aa4930` / `g_1aa4940`.
  * Socket option values 0x1200 / 0x20000 / 0x40000.
  * Whether sub_0cdf100 is MD5.
  * The bss buffer sizes.
* **Header conflict.** `PushAllocator` is declared differently in `unk/startup.h`
  (context pointer) and `unk/corelib-memory.h` (allocator pointer). Both compile as
  overloads, but they should be reconciled.
* **Tables kept extern.** The CRC tables and the TU 1525 message tables are declared
  `extern`, not reproduced.

### Corrections for db/curated/tu_modules.csv

| TU | Current label | Proposed | Reason |
|---|---|---|---|
| 1472, 1473 | corelib (low) | corelib (low), constant predicate stubs | content only |
| 1476 | corelib (low) | corelib/hash (low) | digest wrapper |
| 1477 | corelib (low) | corelib/hash (high) | FNV family |
| 1478 | corelib (low) | corelib/hash (high) | CRC-32, StringId32 |
| 1490 | corelib/math (low) | **corelib/random** (medium) | Mother-of-All RNG, not math |
| 1492, 1493 | corelib/math (low) | corelib/math/noise (medium) | simplex / value / gradient noise |
| 1494 | corelib/math (low) | corelib/math/culling (medium) | plane-set tests |
| 1483-1489, 1491, 1495-1500 | corelib/math (low) | corelib/math (medium) | confirmed by content |
| 1501 | corelib/memory (medium) | corelib/memory (high) | AllocationTracker strings |
| 1521 | corelib (low) | corelib/util (low) | string copy |
| 1522 | corelib (low) | corelib/util (low) | msg-output base class |
| 1525 | corelib (low) | corelib (low), result-code strings | content |

## recon-d: corelib memory TUs (1475, 1502-1508)

All files compile (`tlou.py build --only <file>`); every function carries a `// @func` marker
and is recorded `reconstructed` / `compiles`. Shared layouts are in `src/include/unk/memory.h`
(per-field confidence tags `[V]` verified access, `[I]` inferred role, `[N]` name evidenced).

| TU | File | Functions | Objdiff |
|---|---|---|---|
| 1475 | `src/shared/corelib/containers/tagged-heap.cpp` | 17 | 2 MATCH |
| 1502 | `src/shared/corelib/memory/memory-util.cpp` | 6 | 0 |
| 1503 | `src/shared/corelib/memory/bigmalloc.cpp` | 27 | 1 MATCH |
| 1504 | `src/shared/corelib/memory/scoped-temp-allocator.cpp` | 9 | not reconstructed (see below) |
| 1505 | `src/shared/corelib/memory/memory-map.cpp` | 3 | 0 |
| 1506 | `src/shared/corelib/memory/allocator-tagged-heap.cpp` | 23 | 8 MATCH, 3 MATCH* |
| 1507 | `src/shared/corelib/memory/memory-area-ps4.cpp` | 12 | 5 MATCH, 1 MATCH* |
| 1508 | `src/shared/corelib/memory/heaparena.cpp` | 18 | 3 MATCH |

Structures recovered (unk/memory.h):

* **Unk_SpinLock** (0x20): word at +0 (0 free / -1 held, CAS + pause, `Thread::SleepMs(1)` after
  0x2710 spins, lfence; release sfence + xchg 0), +0x10 cleared by owners.
* **Unk_BigMallocHeap** (0x70) and its boundary-tag nodes: 16-byte header {prevSize, size
  (>0 free, <0 used), magic 0x4ababeef, userData} plus free-list links; first fit, split from
  the end, validation on demand (g_1aa4ed8).
* **HeapArena**: top / stack pointer / base, 2 flag bits + 62-bit size at +0x18, high-water,
  lock at +0x30; temp-stack frames headed by `Unk_HeapArenaStackHeader` (magic 0xfeedfeed).
* **Unk_MemoryArea_8018**: 4 GB virtual range per area (s_nextVirtualMemoryAddress), size in MB,
  kind (direct / flexible), name, per-MB direct-memory ids.
* **TaggedHeap** (`Unk_TaggedHeap`, 0x4360): fixed-size blocks, 4096-bit in-use set, 32 tag
  slots each with its own 4096-bit block set, tag values (-1 free), slot mask, peak bytes;
  optional "search after the last allocated block first" mode.
* **TaggedHeapAllocator** (vtable vt_14f43e8, in the .cpp): 7 cursors of 0x80 bytes (6 job
  workers lock-free, the 7th shared and locked), tag base / sub-tag rotation, maxSize, peak.

Notes and open points:

* `allocator-pool.h` (base allocator view, shared with recon-e) now declares slots +0xa0 / +0xa8 /
  +0xb0 as `U32()`, `bool(void*, U32)`, `U64()` from the tagged-heap overrides.
* `corelib-memory.h` tagged-heap and memory-area declarations were moved to `unk/memory.h`;
  `sub_0c67790` returns `bool` (false when the tag is already registered).
* Faithful quirks kept: memory-util pattern fill skips a tail < 128 bytes; HeapArena realloc
  continues unlocked after its error path and free's message selection looks inverted;
  TaggedHeap::Allocate never reads `align` and handles the "no free bit" candidate (-1) with
  wrapped arithmetic exactly like the image.
* UNRESOLVED: TaggedHeap fields +0x4350 / +0x4358; TaggedHeapAllocator vtable slot +0 (0x80f0);
  memory-area SDK constant names (prot 0x33, flags 0x90, memory type 3).

## recon-c: job system and threading (TUs 1479-1482, 1517, 1518)

Files: `src/shared/corelib/job/{spawner-job,job-system,job-trace,job-mutex}.cpp`,
`src/shared/corelib/job/job-system.h` (types), `src/include/unk/job.h` (externs of the
unreconstructed scheduler TUs 1533/1534, msg.cpp, bit-array helpers),
`src/shared/corelib/system/platform/{condition-variable-ps4,thread-ps4}.{cpp,h}`;
small edits to `unk/startup.h` (Unk_JobHandle is the 0x80-byte job counter;
`sub_0c6b090` a1 is 64-bit), `sce-kernel-pilot.h` (pthread/cond/fiber imports) and
`corelib-pilot-externs.h` (`sub_0c81090`).

Status: 113 of 116 assigned functions reconstructed/compiles. Byte matches: TU 1518 (whole file) 20 MATCH +
4 MATCH*, TU 1517 2, TU 1480 4 + 2 MATCH*, TU 1481 1 + 1 MATCH*, TU 1482 1, TU 1479 0.
Not reconstructed (notes in DB): `sub_0c695e0` (init), `sub_0c6a0f0` (shutdown),
`sub_0c6b750` (JobSystem constructor).

Design (from the code):
* One `Unk_JobSystem` (g_1aa4780, 0x4f80 bytes) with six workers pinned to cores
  (affinity 1 << i, priority 0x2ff, 0x2bd in power-save mode). Each worker thread runs the
  scheduler (sub_0c87c10) on a sceFiber; jobs run on pooled small (64 KiB) / large
  (512 KiB) fibers, named "NdJob Fiber (%u KiB)".
* Synchronisation is by **counters** (Unk_JobHandle, value at +0x20) from a 2048-entry
  pool. RunJobs (sub_0c6ad30) puts `count` jobs into a **job array** (ring of 64-byte
  declarations in a bigmalloc heap inside the job system) and optionally a counter
  starting at `count`; WaitForCounter (sub_0c6b160) runs other jobs when called on a
  worker and sleeps 1 ms otherwise, printing a deadlock warning every 1000 polls.
* Declaration flags at +0x38: bits 6-7 are inherited from the job that spawns them.
* Job-local storage: 256 slots x 3 (id, value) pairs, a slot claimed per job on first use;
  used by Increment/Decrement/GetLockCount (key 0x23aab14d23aab14d).
* Job mutexes (TU 1482) are built on counters too: a contention counter mutex and a
  reader/writer lock (read and write counters plus a small spin word; owner = job id or
  native thread handle | 1 << 62).
* Job trace: six per-worker rings of 0x30-byte rdtsc-stamped events, 22 event types.

Findings / unresolved:
* Globals of this TU are read as `lea reg,[rip+g]; mov reg,[reg]` (linker-relaxed GOT
  loads) even in the defining TU; the project flags emit a direct load, so most
  job-system.cpp functions MISMATCH on that alone.
* GetCurrent (thread-ps4) sets the "joinable" bit when the detach state is non-zero,
  the inverse of CreateThread; reproduced as compiled.
* sub_0c6c750 computes the newest trace entry as `writeIdx ? writeIdx - 1 : count`, one
  past the end when a full ring has wrapped to 0; reproduced as compiled.
* Discarded `sub_0c89bd0()` / `GetActiveJobId()` calls in the fiber/thread entries and
  DecrementLockCount are kept as calls; their source form is unknown.
* `Wait` (condition variable, 0xc81c40) has no DB name: the name is taken by 0xc82d30.

## recon-e: memory system, allocators and messages (TUs 1509, 1510, 1512, 1513, 1515, 1523, 1524)

Files: `src/shared/corelib/memory/{memory,allocator-heap,memory-ps4,memory-linearizer,memory-new-malloc-ps4}.cpp`,
`src/shared/corelib/util/{msg,msg-mem}.cpp`; shared declarations in `src/include/unk/corelib-memory.h`
and `src/include/unk/msg.h` (new), allocator base class in `src/shared/corelib/memory/allocator-pool.h`.

### Allocator contexts and the memory map (memory.cpp)
- `g_1ae6150[0x43]` is the allocator table, indexed by an **allocator context id** (kMaxAllocators 0x43,
  custom context 0x2a). Ids 0x44 and 0x45 are virtual: they resolve via the job system
  (sub_0c6acc0) to slots 0x34/0x0b and 0x32/0x31. Context 9 serves libc malloc/free.
- The context object is not trivially copyable (passed by pointer to a copy; sub_0c7d090 returns it by sret).
- The **memory map** (`g_pMemoryMap`, set by SetMemoryMap) is an array of 0x20-byte entries:
  +0 map id, +4 allocator context, +8 `m_size`, +0x10 alignment (u32). Allocation "by id"
  (e.g. operator new (memory-map id overload), 0xc81430/0xc814f0) looks the id up and allocates from the
  entry's context; ModifyMemoryMap / ReallocMemoryMap edit entries.
- **Per-thread allocator stack** (TLS slots in TU 1535: 0x15132c0 stack, 0x15132c8 free-context id,
  0x15132d0/d8/e0 file/func/line): `Unk_AllocStack` is 0x780 bytes, 46 entries of 0x28
  (allocator, file, line, func, context), depth at +0x730. Stacks come from a pool `g_1b5e380`
  (256-bit bitmap at +0x20, 256 elements = `g_1ae6380`). PushAllocator has two overloads (context / allocator).
- **Allocator base class** (vtable vt_14f44d8, 28 slots +0x00..+0xd8): +0x10 lock, +0x30 m_isThreadSafe,
  +0x38 m_pTracker (SetTracker), +0x40 assert-on-failure flag, +0x48 name. Slots: +0x20 notify with a
  current pointer (heap: SetHeapCurrent), +0x30 current top, +0x38 Reset(bool), +0x48 alloc(size, align, file,
  line, func), +0x58 free(p, file, line, func), +0x68 valid pointer, +0x70 owns, +0x78 IsPtrInDoubleFrameRange,
  +0x80 can-allocate, +0x88 base, +0x90 size, +0x98 free bytes. Slots +0xe0/+0xe8 are introduced by derived classes.

### allocator-heap.cpp
`AllocatorHeap` (vtable 0x14f45c8, name INFERRED) wraps a HeapArena at +0x50 over 1-3 caller buffers;
Reset (slot +0x38) re-inits per mode (+0xf4): 0 none, 1 rewind, 2 rewind unless arg, 3 rotate buffers,
4 rotate unless arg. A second class (vtable 0x14f46c0) exposes another heap's top-down temp stack as an allocator.

### memory-ps4.cpp / memory-linearizer.cpp / memory-new-malloc-ps4.cpp
- Init (memory-ps4.cpp, 0xc7ff10): memtest / nodebugmem / emuletestkit arguments, memory areas, prints the
  system memory figures (`g_1aaa028`); sys-module config stack (Push/Switch/PopSysModuleConfig).
- Memory linearizer (`g_1ae2100`): maps up to 0x400 tagged-heap blocks of direct memory back to back into
  one reserved range (Activate / Deactivate).
- libc replacement: SceLibcMallocReplace 0x14d66d0, ...ForTls 0x14d67b0, SceLibcNewReplace 0x14d6740;
  `user_*` names are the SDK slot names (sdk-known, by table position).

### msg.cpp / msg-mem.cpp
27 channels; `g_1b76540[ch]` registered output, `g_1b76620[ch]` active output (or null output `g_153d948`,
vtable 0x14f4f90); optional remap hook `g_1b766f8`. The thread's channel is a TLS value (sub_0c86c80/ca0).
Output slots: +0x20 raw write, +0x30 vprint(fmt, va_list, prefix), +0x38 indent, +0x40 colour (4 floats),
+0x48 kind (1 "ERROR: ", 3 "WARNING: "), +0x50 enabled, +0x70 read, +0x80 clear. msg-mem.cpp has a ring
buffer output (0x14f5020) and a spin-locked log output (0x14f50b8; SetBuffer/ReplaceBuffer/Dump).

### Status and open items
- Reconstructed (compiles): 1509 all 66 (55 new), 1510 44 of 46 (2 D0 left unanalyzed), 1512 11, 1513 7,
  1515 all, 1523 all 38, 1524 29 of 38.
- Not done in 1524: 0xc854e0, 0xc85700, 0xc85bc0, ReplaceBuffer, Dump, 0xc86120, QuickSort 0xc86420
  (notes in the DB). Deleting destructors 0xc7ea20, 0xc7f220, 0xc85340, 0xc85ba0 cannot carry markers.
- UNRESOLVED: HeapArena::Allocate receives file/line/func in the image (shared decl takes 2 args);
  sub_0c844c0's declared parameter is unused; meaning of the TLS value set by the "value" print variants.

## recon-mem: corelib cleanup workstream (31 functions)

Tracker: `docs/workstreams/corelib-cleanup.md` (31/31 done, refreshed with `tools/workstream_report.py`).

Files touched: `src/shared/corelib/memory/{allocator-heap.h (new), allocator-heap.cpp, scoped-temp-allocator.cpp (new, TU 1504)}`,
`src/shared/corelib/util/msg-mem.cpp`, `src/shared/corelib/job/job-system.cpp` (helper agent), `src/unsorted/{tu_1501,tu_1514 (new),tu_1492,tu_1494,tu_1499}.cpp`,
`src/shared/common/common-main-ps4.cpp` (call rename).
Shared header edits: `unk/msg.h` (ScopedTempAllocator real members `m_pAllocator`/`m_pMark`/`m_created`,
`sub_0c79830`, `sub_0c79540`), `unk/startup.h` (`sub_0c79850` -> `InitializeScopedTempAllocSystem(mem, size, numBlocks)`,
`sub_0c84080`, `sub_0c840c0`, `int sub_0c695e0`), `unk/corelib-memory.h` (`sub_0c811e0`), `unk/job-system.h`
(`Unk_JobSystem()` constructor, `pad_4de0` -> `field_4de0`), `compat/math.h` (`fmodf`, `expf`).
`AllocatorHeap` moved to `allocator-heap.h`; its constructor now has `name = NULL` as default argument.

### Results
- Deleting destructors (0xc7ea20, 0xc7f220, 0xc85340, 0xc85ba0) are mapped with `// @func ADDR sym=_ZN<Class>D0Ev`
  markers placed above the D1 marker; all MATCH*.
- scoped-temp-allocator.cpp (TU 1504, 9 functions incl. static init `_GLOBAL__sub_I_scoped_temp_allocator.cpp`,
  `__cxx_global_array_dtor`, and the `Unk_HashTable<int64_t, AllocatorHeap*>::Insert` instantiation): 64 `AllocatorHeap`
  blocks, 64 guarded 0x38-byte records (guard words 0x12348888 / 0x56789999 / 0xc0dec0de / 0xaabbaabb), a guarded
  block-usage mask and a hash table keyed by job id, or `thread key | 1 << 62` outside jobs.
- Byte matches promoted to matched: 0xc79830 (ScopedTempAllocator free bytes), 0xc80b50 (allocator context name).
- Job system (helper agent): Init 0xc695e0 returns int; constructor 0xc6b750 defaults are +0x48 = 0x4000 and
  +0x50 = 0x10000 (corrects the earlier note).
- Math (helper agent, tu_1492/1494/1499): six functions; native side-by-side runs are bit-identical except the
  NaN sign / payload for non-finite input in 0xc70960 / 0xc70ca0.

### Quirks kept (faithful)
- msg-mem log output ReplaceBuffer (0xc85e10) takes the output's spin lock and then calls a path that takes it
  again: a self-deadlock if reached.
- AllocationTracker::vf_48 (0xc766d0) groups allocations by per-site CRC, but its print calls are compiled out.
- QuickSort 0xc86420 (Numerical Recipes style) has a 5th argument `uint32_t bufferSize`; 0xc863c0 passes count << 4.

### Per-TU header helpers
Every ndlib object (and others with the "An assertion fired in" literal) carries its own copies of the
191-byte / 285-byte helpers (`ND_TU_STATIC_HELPERS`, `unk/nd-tu-statics.h`). Finding: .data pointers
`g_1520b00 = 0x986050` and `g_1520b18 = 0x986830` refer to per-TU copies (smalloc.cpp and TU 1013), which is
one plausible reason the otherwise uncalled copies are emitted.
