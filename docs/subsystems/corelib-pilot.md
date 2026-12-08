# corelib pilot reconstruction (recon-b)

Pilot pass over four small, self-contained translation units of the engine's
foundation library (`shared/src/corelib`).  48 functions, all recorded as
`decompiled` / `asm-reviewed`.  Nothing has been compiled: there is no compiler
in the project yet, so no function here is `reconstructed` or better.

## What was reconstructed and why

| TU | Range | Funcs | Original path (evidence: unique `__FILE__` string) | Reconstructed source |
|---|---|---|---|---|
| 1474 | 0xc648c0..0xc64dd0 | 13 | shared/src/corelib/containers/fixedsizeheap.cpp | src/shared/corelib/containers/fixedsizeheap.cpp, .h |
| 1511 | 0xc7f330..0xc7f815 | 20 | shared/src/corelib/memory/allocator-pool.cpp | src/shared/corelib/memory/allocator-pool.cpp, .h |
| 1516 | 0xc81730..0xc81bb6 | 8 | shared/src/corelib/system/platform/mutex-ps4.cpp | src/shared/corelib/system/platform/mutex-ps4.cpp, .h |
| 1519 | 0xc82d10..0xc82fd7 | 7 | shared/src/corelib/system/platform/semaphore-ps4.cpp | src/shared/corelib/system/platform/semaphore-ps4.cpp, .h |

Shared provisional headers (not original files):
`src/shared/corelib/corelib-pilot-externs.h` (integer aliases, assert plumbing,
new/delete thunks) and `src/shared/corelib/system/platform/sce-kernel-pilot.h`
(libkernel imports and error codes).

Selection criteria: `tus.source_path` under corelib, at most 20 functions, few
outgoing calls, and assert strings present so that names can be evidenced.
Mutex and semaphore were taken because they have 85+ callers each (naming them
pays off everywhere); the fixed-size heap and the pool allocator because they
show the container and allocator idioms.

### fixedsizeheap.cpp (TU 1474)

A pool of `m_numElements` equally sized elements in one block (`m_pData`) with
one "in use" bit per element (`m_usage`).  Object is 0x50 bytes.

* `Init(numElements, elemSize, alignment)` rounds the element size up to the
  alignment, allocates the block and the bit storage, clears the bits.
* `sub_0c648e0` allocates: first clear bit via `andn` + `lzcnt`.
* `Free(dataIn)` asserts the pointer is an element start and its bit is set.
* `GetHeapBlockPointer` maps any address to the start of its element.
* Remaining functions: clear-all, address range test, release, index-of, visit.

Evidenced names: `Free`, `Init`, `GetHeapBlockPointer`, `ValidElementAlignment`,
`m_pData`, `m_usage`, `IsBitSet`, `m_numElements`, `dataIn`, `entryIndex`,
`elemSize`, `alignment`, `U8`.  The class name `FixedSizeHeap` is inferred from
the file name only.

### allocator-pool.cpp (TU 1511)

A class with vtable `vt_14f47b0` (30 slots) derived from the allocator base of
memory.cpp (`vt_14f44d8`).  It embeds the heap object of bigmalloc.cpp at +0x50
and forwards allocate / free / queries to it, taking the base-class spin lock
around mutating calls.  Only `Init(mem, size)` (slot +0xe0) is named by a
string; the class name is unknown, so the source uses `Unk_AllocatorPool_14f47b0`
and `vf_XX` slot names.  Two more vtables (slots at 0x1474058 and 0x14ea6e8)
reuse this TU's functions, so at least two classes derive from it.

### mutex-ps4.cpp (TU 1516) and semaphore-ps4.cpp (TU 1519)

Wrappers over `scePthreadMutex*` and `sceKernel*Sema`.  Both objects are 32
bytes with the native handle first; both have a small descriptor struct
(mutex: kind + 32-char name; semaphore: initial count, max count, name).
`Lock` / `Wait` take an unsigned millisecond timeout where 0xFFFFFFFF means
"forever" and 0 asserts.  Evidenced names: `Lock`, `TryLock`, `Unlock`,
`CreateMutex`, `DestroyMutex`, `Wait`, `TryWait`, `Post`, `CreateSemaphore`,
`DestroySemaphore`, `timeoutMs`, `err`.

## Conventions worth copying

### Asserts in machine code

```
call sub_0c86ae0          ; handler = g_1b76790, may be NULL
test rax, rax / je skip
lea  rdi, "<expression>"  ; original source text of the condition
lea  rsi, "<__FILE__>"    ; full build path, identifies the TU
lea  rdx, "<function>"    ; unqualified function name
lea  rcx, ""              ; always empty in these TUs (meaning unknown)
mov  r8d, <line>
xor  r9d, r9d             ; or r9 = formatted message
call rax
skip:
int  0x41                 ; always executed; execution continues afterwards
```

With a message, `sub_0c86ad0` (formatter getter, `g_1b76788`) is called between
the handler test and the argument setup; the message is `formatter(fmt, ...)`,
or `""` when no formatter is installed.

What the strings give you:

* the expression names members, parameters, locals and inlined callees
  (`m_usage.IsBitSet(entryIndex)` names a member, a method and a local);
* the function string is unqualified: it names the method, not the class;
* the line numbers order functions inside the file and separate two asserts in
  one function;
* a file string that differs from the TU's own path marks inlined header code
  (`'.\corelib/memory/memory.h'`, `PostAllocate`, line 0xdc inside the pool
  allocator's allocate slot).

Code after `int 0x41` usually reloads members from memory, because the handler
call clobbers registers.  Do not model the assert as noreturn.

The source uses `RECON_ASSERT` / `RECON_ASSERTF` with the literal expression
text, file, function and line passed explicitly.  The original macro names are
unknown.

### Unsigned parameters disguised by assert text

`'timeoutMs > 0'` compiles to `test ebx, ebx ; jne`, and -1 is a valid value.
That is only consistent with an unsigned parameter.  Use the comparison
instruction, not the text, to decide signedness.

### Error-code sets become bit masks

`err == A || err == B || err == C` compiles to
`lea eax,[err - lowest] ; cmp eax, span ; bt mask, eax`.  Decode the mask back
into constants and compare with the names in the assert text: here the masks
0x2000000000801 and 0x821 over `err - 0x8002000B` give exactly 0x8002000B,
0x80020010, 0x80020016, 0x8002003C.

### Allocation

* Global new/delete are thunks in TU 1515 that tail-call
  `sub_0c7d290(size, align, "UNKNOWN", 0, "UNKNOWN")` /
  `sub_0c7d370(ptr, "UNKNOWN", 0, "UNKNOWN")`.  Those look up the current
  allocator and call its vtable slot +0x48 (allocate) or the matching free.
* `cmp rax,-2 ; cmovg rdi,rax` with rdi preset to -1 in front of such a thunk
  is clang's size clamp for an array `new` with a signed count.
* `test rdi,rdi ; je` in front of a delete thunk is the null check of a
  `delete` / `delete[]` expression.
* Allocator virtuals take `(size, align, file, line, func)` and
  `(ptr, file, line, func)`.

### Other recurring idioms

* Spin lock: `lock cmpxchg [p], -1` in a `pause` loop that yields through
  `sub_0c823f0(1)` after 0x2711 spins, `lfence` after acquire,
  `sfence ; xchg [p], 0` to release.  Inlined in every bigmalloc function and
  in the allocator base (`sub_0c7e520` / `sub_0c7e5e0`).
* Bit set: block index `shr 6`, test with `bt`, clear with `andn`, first clear
  bit with `andn x, x+1` + `lzcnt`.
* Struct clears are single 16/32-byte `vmovups` stores; they reveal object
  sizes (32 bytes for the mutex and semaphore objects).
* Vtables have no RTTI pointer (both header words are zero), so class names
  never come from type metadata.  Document a class by vtable address and list
  slots with `relptrs`.
* A vtable slot may point into an unrelated TU (the pool vtable uses one-byte
  `ret` functions from common-allocator.cpp and frame-params.cpp).  These are
  inline virtuals emitted once and shared; do not attribute them to the TU
  they happen to sit in.
* A deleting destructor has no source of its own.  It is recorded as a stub
  with its own `// @func` marker next to the destructor.

## Callee proposals for the lead

None of these were claimed or edited by recon-b.

| addr | proposed name | name_source | confidence | evidence |
|---|---|---|---|---|
| 0xc86ae0 | (assert handler getter) | inferred | high | returns `g_1b76790`; result called with (expr, file, func, "", line, msg) at every assert |
| 0xc86ad0 | (assert message formatter getter) | inferred | high | returns `g_1b76788`; result called printf-style, its return passed as the handler's 6th argument |
| 0xc86bc0 | (strip source path to static buffer) | inferred | medium | `strstr(path, "src")`, copies the tail into `g_1b767a0` (0x104 bytes); its result feeds `%s:%d` in the allocation-failure message |
| 0xc81010 | operator new(size_t) | inferred | medium | first thunk of the group, default alignment 0x10, 1556 callers |
| 0xc81030 | operator new[](size_t) | inferred | medium | second thunk, same body, 470 callers |
| 0xc81050 | operator delete(void*) | inferred | high | called with `this` by the deleting destructor 0xc7f3a0; 1675 callers |
| 0xc81070 | operator delete[](void*) | inferred | medium | follows 0xc81050; called behind a null check on `m_pData` in 0xc64cf0 |
| 0xc810b0 | operator new[](size_t, alignment) | inferred | medium | (size, align) thunk; used for an array in `FixedSizeHeap::Init` |
| 0xc81130 | operator new[](size_t, alignment), second overload | inferred | low | same body as 0xc810b0; call site has the array-new size clamp |
| 0xc7d290 | (global allocate: size, align, file, line, func) | inferred | medium | forwards all five to the current allocator's slot +0x48 |
| 0xc7d370 | (global free: ptr, file, line, func) | inferred | medium | target of the delete thunks |
| 0xc7e4c0 | MakeThreadSafe | string-evidence | high | assert function string `'MakeThreadSafe'`, expression `'!m_isThreadSafe'`, memory.cpp; names the base field at +0x30 |
| 0xc7e2a0 | (allocator base constructor, takes name) | inferred | high | stores `vt_14f44d8+0x10`, stores its argument at +0x48; called first by the pool constructor |
| 0xc7e2e0 | (allocator base destructor) | inferred | high | base vtable slot +0x00; tail-called by the pool destructor |
| 0xc7e520 / 0xc7e5e0 | (lock / unlock when `m_isThreadSafe`) | inferred | high | spin-lock idiom on +0x10 guarded by the byte at +0x30 |
| 0xc7d630 | (allocator name getter) | inferred | medium | returns +0x48, else a virtual call on +0x38, else `'Unnamed'`; printed with `%s` in the failure message |
| 0xa6f0 | IsPtrInDoubleFrameRange | string-evidence | medium | assert function string, file memory.h, line 0x8e; allocator base vtable slot +0x78 |
| 0xc778d0 | Init (bigmalloc heap) | string-evidence | high | assert function string `'Init'` with bigmalloc.cpp path; `'size < 0x7FFFFFFF'` |
| 0xc77aa0 | IsValidPtr (bigmalloc heap) | string-evidence | high | assert function string, bigmalloc.cpp |
| 0xc78a90 | VisitAllNodes (bigmalloc heap) | string-evidence | high | assert function string, expression `'pCallback'`, bigmalloc.cpp |
| 0xc77780 / 0xc77890 | (bigmalloc heap constructor / destructor) | inferred | medium | called on `this+0x50` from the pool constructor / destructor |
| 0xc77cd0 / 0xc78470 | (bigmalloc heap allocate / free) | inferred | medium | called from the pool's slots +0x48 / +0x58 |
| 0xc789c0 | (bigmalloc heap: size of allocated block) | inferred | medium | checks range and a tag at `p-8`, returns the negated size word at `p-0xc` |
| 0xc823f0 | (thread yield / sleep) | inferred | low | called with 1 inside every spin-lock back-off |

The class qualifier of the bigmalloc functions is unknown (the strings name
only the methods; `m_freeList.m_pNext`, `m_memSize`, `Node` and `kSentinel`
appear in its assert expressions; the sentinel value is 0x4ababeef).

Imports used here are all `nid-hash` verified (list in `sce-kernel-pilot.h`).

## Unresolved items

* `sub_0c64960`, `sub_0c64ac0` (fixedsizeheap) and `vf_d8` (pool): single `ret`,
  identity and signature unknown.
* `FixedSizeHeap::Init` requests the usage-bit storage with a byte count equal
  to the bit count rounded to 64 (eight times what it uses).  Recorded as is.
* Original names of the pool allocator class, its base, the bigmalloc heap, the
  mutex / semaphore object and descriptor types, and the assert macros.
* Whether `Lock`, `Wait` and friends are free functions or members.
* SDK names for mutex type values 2 / 3 / 4, protocol values 0 / 2 and
  semaphore attribute 1; length of the semaphore descriptor's name array.
* Meaning of the constants 0x20 / 0x10 passed to the heap node visitor, of the
  base field at +0x08 and of slot +0x48 of the object at base +0x38.
* The fourth assert-handler argument (always `""`).

## Workflow and tool problems

1. **`tlou.py nids` writes.**  It is listed as a query tool but inserts into
   `nid_names` and re-exports the curated CSV.  recon-b ran it once to look and
   it added 110 rows (all hash-verified).  Add a read-only mode or document it.
2. **No `@func` consistency checker exists yet** (WORKFLOW.md refers to one), so
   the marker format is untested.  It should also define how compiler-generated
   functions (deleting destructors) are marked.
3. **`tus.source_path` holds the full build path**, while WORKFLOW.md and the
   assignment speak of `shared/src/...`.  A `LIKE 'shared/src/corelib/%'` query
   returns nothing; use `LIKE '%/shared/src/corelib/%'` or add a relative column.
4. **`func` truncates long strings** in the disassembly view (the full text is
   only in the strings list), and `lea_ro` targets that are empty strings are
   not shown as `""`.  Both matter for asserts.
5. **No raw data reader.**  A `tlou.py bytes ADDR N` and a vtable dump
   (`vtable ADDR`: slots, targets, owning TU) would replace ad-hoc scripts.
6. **`func` does not show the callee's TU or source path** in the callee list;
   that is the first thing needed to judge an unknown callee.
7. **No shared place for provisional cross-TU declarations.**  recon-a and
   recon-b each wrote their own placeholder headers; the same callee will get
   declared several times with different guessed prototypes.  A single
   lead-owned header per library, or prototypes generated from the database
   `signature` field, would prevent that.
8. **Names for placeholder functions.**  The database has no field for an
   inferred role separate from `name`; recon-b left `name` empty and put the
   role in `notes` rather than record a descriptive name that could later be
   mistaken for an original one.  A `role` column would make these searchable.
9. **Type and field naming is not specified** beyond `Unk_XXXXXXX`.  This pilot
   used `Unk_<Tag>` or `Unk_<Tag>_<vtable addr>` for types, `field_XX` /
   `pad_XX` for members and `vf_XX` for virtual slots.
