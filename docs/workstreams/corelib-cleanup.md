# Workstream: corelib cleanup

Leftovers of Phase 3a: corelib functions (TUs 1472-1530) that were not reconstructed. Done when every row is `reconstructed` or better, or carries a documented reason it cannot be (e.g. compiler-generated code with no source form).

Owner: `recon-mem`. Regenerate: `python tools/workstream_report.py corelib-cleanup`.

**0 / 31 done** (27052 bytes in total).

| addr | size | TU | status | verification | name | note |
|---|---|---|---|---|---|---|
| `0c695e0` | 2658 | 1480 | unanalyzed | none |  | Init (2658 bytes) NOT reconstructed by recon-c. Analysis: allocator push, js = new(0x4f80,0x80) + ctor sub_0c6b750, rdts |
| `0c6a0f0` | 1073 | 1480 | unanalyzed | none |  | Shutdown (1073 bytes) NOT reconstructed by recon-c. Analysis: +0x58=1, Join workers, free +0xab8, reset threads (sub_0c8 |
| `0c6b750` | 1856 | 1480 | unanalyzed | none |  | JobSystem ctor (1856 bytes) NOT reconstructed by recon-c. Analysis: param defaults (+0x30=6, +0x48/+0x50 0x10000/0x80000 |
| `0c70590` | 972 | 1492 | named | none |  | role: snoise(vec2) on the 2-float struct (Ashima webgl-noise 2D simplex; C=(0.211324865,0.366025404,..), scalar code, re |
| `0c70960` | 831 | 1492 | named | none |  | role: snoise(vec2) on a Vec4 argument (Ashima 2D simplex, vectorised; uses the MXCSR/cvtt fract idiom of 0xc70410 inline |
| `0c70ca0` | 1906 | 1492 | named | none |  | role: snoise(vec3) with the 3-float struct passed by value in xmm0:xmm1 (Ashima 3D simplex: step/min/max ordering, mod28 |
| `0c71420` | 3256 | 1492 | named | none |  | role: snoise(vec4) (Ashima 4D simplex: rank ordering with isX/isYZ steps, grad4 inline, taylorInvSqrt); returns Vec4 via |
| `0c72e30` | 1586 | 1494 | named | none |  | role: sphere (centre xyz, radius w) vs plane set (count at +0, planes +0x10); special unrolled paths for 5 and 6 planes, |
| `0c74510` | 2132 | 1499 | named | none |  | role: sphere vs triangle test (sphere at rdi, triangle vertices rsi/rdx/rcx; plane distance test, then edge/vertex regio |
| `0c766d0` | 1112 | 1501 | named | none |  | AllocationTracker vtable +0x48 (vt_14f4360). role: report: guarded by byte +0xa1, under lock; popcounts used records, ge |
| `0c78e00` | 783 | 1504 | unanalyzed | none |  | recon-d (not reconstructed): static destructor; calls sub_0c7ea10 (allocator dtor) on 65 objects 0x1aa4ee0..0x1aa8de0 st |
| `0c79110` | 1069 | 1504 | named | none | ScopedTempAllocator::ScopedTempAllocator | recon-d (not reconstructed): key = GetActiveJobId() or (sub_0c823a0(GetCurrent()) / 1<<62); lock g_1aa9d50; FNV-1a (sub_ |
| `0c79540` | 132 | 1504 | unanalyzed | none |  | recon-d (not reconstructed): hash-map lookup (same map as the ctor), returns node+0x18 value or NULL. |
| `0c795d0` | 606 | 1504 | named | none | ScopedTempAllocator::~ScopedTempAllocator | recon-d (not reconstructed): see ctor notes; 606 bytes, not analysed in detail. |
| `0c79830` | 20 | 1504 | unanalyzed | none |  | recon-d (not reconstructed): 20 bytes, not analysed. |
| `0c79850` | 1980 | 1504 | named | none | InitializeScopedTempAllocSystem | recon-d (not reconstructed): startup.h declares it sub_0c79850(void* mem, uint64_t size, uint32_t a2); 1980 bytes, not a |
| `0c7a010` | 45 | 1504 | unanalyzed | none |  | recon-d (not reconstructed): 45 bytes, not analysed. |
| `0c7a040` | 404 | 1504 | unanalyzed | none |  | recon-d (not reconstructed): hash-map insert used by the ScopedTempAllocator ctor (key -> value). |
| `0c7a1e0` | 1177 | 1504 | unanalyzed | none |  | recon-d (not reconstructed): 1177 bytes, not analysed. |
| `0c7ea20` | 28 | 1510 | unanalyzed | none |  | Deleting destructor (D0): destructor body then operator delete (tail). Compiler-generated from the virtual destructor re |
| `0c7f220` | 28 | 1510 | unanalyzed | none |  | Deleting destructor (D0): destructor body then operator delete (tail). Compiler-generated from the virtual destructor re |
| `0c80b50` | 14 | 1514 | unanalyzed | none |  |  |
| `0c85340` | 5 | 1524 | unanalyzed | none |  | Deleting destructor (D0): destructor body then operator delete (tail). Compiler-generated from the virtual destructor re |
| `0c854e0` | 544 | 1524 | unanalyzed | none |  | TU 1524 msg-mem.cpp: NOT reconstructed by recon-e (left for a later pass); declared in src/shared/corelib/util/msg-mem.c |
| `0c85700` | 320 | 1524 | unanalyzed | none |  | TU 1524 msg-mem.cpp: NOT reconstructed by recon-e (left for a later pass); declared in src/shared/corelib/util/msg-mem.c |
| `0c85ba0` | 5 | 1524 | unanalyzed | none |  | Deleting destructor (D0): destructor body then operator delete (tail). Compiler-generated from the virtual destructor re |
| `0c85bc0` | 297 | 1524 | unanalyzed | none |  | TU 1524 msg-mem.cpp: NOT reconstructed by recon-e (left for a later pass); declared in src/shared/corelib/util/msg-mem.c |
| `0c85e10` | 219 | 1524 | named | none | ReplaceBuffer | TU 1524 msg-mem.cpp: NOT reconstructed by recon-e (left for a later pass); declared in src/shared/corelib/util/msg-mem.c |
| `0c85f10` | 514 | 1524 | named | none | Dump | TU 1524 msg-mem.cpp: NOT reconstructed by recon-e (left for a later pass); declared in src/shared/corelib/util/msg-mem.c |
| `0c86120` | 468 | 1524 | unanalyzed | none |  | TU 1524 msg-mem.cpp: NOT reconstructed by recon-e (left for a later pass); declared in src/shared/corelib/util/msg-mem.c |
| `0c86420` | 1012 | 1524 | unanalyzed | none |  | TU 1524 msg-mem.cpp: NOT reconstructed by recon-e (left for a later pass); declared in src/shared/corelib/util/msg-mem.c |
