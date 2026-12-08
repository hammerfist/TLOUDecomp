# Workstream: corelib cleanup

Leftovers of Phase 3a: corelib functions (TUs 1472-1530) that were not reconstructed. Done when every row is `reconstructed` or better, or carries a documented reason it cannot be (e.g. compiler-generated code with no source form).

Owner: `recon-mem`. Regenerate: `python tools/workstream_report.py corelib-cleanup`.

**31 / 31 done** (27052 bytes in total).

| addr | size | TU | status | verification | name | note |
|---|---|---|---|---|---|---|
| `0c695e0` | 2658 | 1480 | reconstructed | compiles |  | role: job system Init (sole caller SystemInit; name is a role, no string evidence). Local AllocatorHeap(NULL) over p->fi |
| `0c6a0f0` | 1073 | 1480 | reconstructed | compiles |  | role: job system Shutdown (sole caller GameClose; role only). js+0x58=1; Join workers (count = params field_30); if +0xa |
| `0c6b750` | 1856 | 1480 | reconstructed | compiles |  | role: Unk_JobSystem constructor (only call from sub_0c695e0; type name provisional). Member init in order: param default |
| `0c70590` | 972 | 1492 | reconstructed | compiles |  | role: snoise(vec2) on the 2-float struct (Ashima webgl-noise 2D simplex; C=(0.211324865,0.366025404,..), scalar code, re |
| `0c70960` | 831 | 1492 | reconstructed | compiles |  | role: snoise(vec2) on a Vec4 argument (Ashima 2D simplex, vectorised; uses the MXCSR/cvtt fract idiom of 0xc70410 inline |
| `0c70ca0` | 1906 | 1492 | reconstructed | compiles |  | role: snoise(vec3) with the 3-float struct passed by value in xmm0:xmm1 (Ashima 3D simplex: step/min/max ordering, mod28 |
| `0c71420` | 3256 | 1492 | reconstructed | compiles |  | role: snoise(vec4) (Ashima 4D simplex: rank ordering with isX/isYZ steps, grad4 inline, taylorInvSqrt); returns Vec4 via |
| `0c72e30` | 1586 | 1494 | reconstructed | compiles |  | role: sphere (centre xyz, radius w) vs plane set (count at +0, planes +0x10); special unrolled paths for 5 and 6 planes, |
| `0c74510` | 2132 | 1499 | reconstructed | compiles |  | role: sphere vs triangle test (sphere at rdi, triangle vertices rsi/rdx/rcx; plane distance test, then edge/vertex regio |
| `0c766d0` | 1112 | 1501 | reconstructed | compiles |  | AllocationTracker vtable +0x48 (vt_14f4360), recon-mem. role: per-call-site summary under lock + guard +0xa1: if context |
| `0c78e00` | 783 | 1504 | reconstructed | compiles |  | recon-mem: compiler-generated array destructor of static AllocatorHeap g_1aa4ee0[64] (unrolled ~AllocatorHeap last to fi |
| `0c79110` | 1069 | 1504 | reconstructed | compiles | ScopedTempAllocator::ScopedTempAllocator | recon-mem: key = job id or native thread handle / 1<<62; lookup in hashtable g_1aa9d08 under lock g_1aa9d50; else lowest |
| `0c79540` | 132 | 1504 | reconstructed | compiles |  | recon-mem: role: block of a job/thread key or NULL, no lock (callers TU 1130). build MISMATCH. |
| `0c795d0` | 606 | 1504 | reconstructed | compiles | ScopedTempAllocator::~ScopedTempAllocator | recon-mem: PopAllocator, slot +0x20(&m_pMark) rewinds; if created: erase key (no end check), asserts 'blockIndex < s_num |
| `0c79830` | 20 | 1504 | matched | byte-matched |  | recon-mem: role: free bytes of the scope's block (AllocatorHeap slot +0x98), 0 without one. build MATCH. |
| `0c79850` | 1980 | 1504 | reconstructed | compiles | InitializeScopedTempAllocSystem | recon-mem: name from assert func string. hash table (64 nodes, requiredHashTableBytes 0xa30) built at mem start via a st |
| `0c7a010` | 45 | 1504 | reconstructed | compiles |  | recon-mem: role (INFERRED): shutdown, no callers: memory/size/count = 0, usage mask = ~0. build MATCH*. |
| `0c7a040` | 404 | 1504 | reconstructed | compiles |  | recon-mem: hashtable.h Insert instantiation (assert m_pDeadList != NULL line 0x1b4) from src/include/unk/hashtable.h; ma |
| `0c7a1e0` | 1177 | 1504 | reconstructed | compiles |  | recon-mem: compiler-generated static initialiser of the TU's statics (64 AllocatorHeap(NULL) + __cxa_atexit array dtor,  |
| `0c7ea20` | 28 | 1510 | reconstructed | compiles |  | D0 deleting destructor of AllocatorHeap (vt 0x14f45c8), marker sym=_ZN13AllocatorHeapD0Ev on the destructor in allocator |
| `0c7f220` | 28 | 1510 | reconstructed | compiles |  | D0 deleting destructor (vt 0x14f46c0), marker sym=_ZN30Unk_AllocatorHeapStack_14f46c0D0Ev in allocator-heap.cpp (recon-m |
| `0c80b50` | 14 | 1514 | matched | byte-matched |  | recon-mem: role: allocator context name, g_14f48b0[context id] (relro string table, ids 0..0x42), no range check. Caller |
| `0c85340` | 5 | 1524 | reconstructed | compiles |  | D0 deleting destructor (vt 0x14f5020): the dtor's stores are dead before delete, so only the operator delete tail call r |
| `0c854e0` | 544 | 1524 | reconstructed | compiles |  | recon-mem: role: ring slot +0x68 body, copy contents (after skip) to dst in chunks of min(0x100, scope free bytes) via i |
| `0c85700` | 320 | 1524 | reconstructed | compiles |  | recon-mem: role: ring read, up to size bytes from offset after the oldest text, two pieces across the wrap; flag re-anch |
| `0c85ba0` | 5 | 1524 | reconstructed | compiles |  | D0 deleting destructor (vt 0x14f50b8), operator delete only. Marker sym=_ZN21Unk_MsgMemLog_14f50b8D0Ev (recon-mem). buil |
| `0c85bc0` | 297 | 1524 | reconstructed | compiles |  | recon-mem: log slot +0x20 write under lock: entries {u16 len, u64 tag=sub_0c84630(), text}; same tag as last entry (fiel |
| `0c85e10` | 219 | 1524 | reconstructed | compiles | ReplaceBuffer | recon-mem: name from assert ('ReplaceBuffer', 'bufSize <= m_bufLen' line 0x1b9). Under lock: force enabled, clear (slot  |
| `0c85f10` | 514 | 1524 | reconstructed | compiles | Dump | recon-mem: name from assert ('Dump', 'bufSize >= pEntries[ii].m_length + 1' line 0x201). Under lock + ScopedTempAllocato |
| `0c86120` | 468 | 1524 | reconstructed | compiles |  | recon-mem: log slot +0x70 read: same sorted entry list as Dump, concatenated into dst up to size, terminated at min(writ |
| `0c86420` | 1012 | 1524 | reconstructed | compiles | QuickSort | recon-mem: QuickSort (assert function name, '.\corelib/util/bigsort.h' line 0x4f 'jstack <= (I32)bufferSize'): Numerical |
