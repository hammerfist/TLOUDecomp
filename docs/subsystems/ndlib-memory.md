# ndlib/memory (TUs 1012-1016)

Small-object pools, a level-memory allocator and the relocatable heap that the
process system lives in. Reconstructed by recon-mem. All 91 functions are
recorded: 17 byte-matched (matched / byte-matched), 74 reconstructed (compiles).
Nothing is left unanalyzed.

Evidence tags as in the headers: [V] seen in code, [N] name from a string in the
image, [I] inferred.

## Files

| TU | File | Functions | Content |
|---|---|---|---|
| 1012 | src/shared/ndlib/memory/smalloc.cpp | 13 (1 MATCH) | free-element list, pool allocator, pool hooks |
| 1013 | src/unsorted/tu_1013.cpp | 3 | address range of an allocator context (no path string) |
| 1014 | src/shared/ndlib/memory/allocator-levelmem.cpp | 23 (11 MATCH) | level-login allocator, stack wrapper, 5 base-class inline virtuals |
| 1015 | src/shared/ndlib/memory/relocatable-heap.cpp | 42 (5 MATCH) | RelocatableHeap |
| 1016 | src/shared/ndlib/memory/relocatable-heap-rec.cpp | 10 | RelocatableHeapRecord |

Declarations: `src/include/unk/ndlib-memory.h` (TUs 1012-1014, new) and
`src/shared/ndlib/memory/relocatable-heap.h` (TUs 1015-1016, new). Every TU starts
with the two per-TU header helpers (`ND_TU_STATIC_HELPERS`).

## smalloc.cpp (TU 1012)
- Free-element list (`Init` 0x986190, asserts pBlock, elemCapacity <= 0xFFFF,
  elemBytes >= sizeof(FreeElem), 16-byte element size): links every element, the
  list starts at the last one.
- Pool allocator (`Init` 0x986300): a singly linked list of pools of
  poolSizeBytes, each followed by a 0x78-byte header (use count, element count,
  512 free bits, magic 0x8a41c408 [I]). Pool memory comes from the hook
  `g_1520b08` (default 0x986170: aligned new[]) and goes back through `g_1520b10`
  (default 0x986180: delete[]). Element alloc/free are inlined in the callers
  (TU ~1003), not in this TU.
- Quirks kept: 0x9865f0 only searches when there are at least two pools; its
  "previous" pointer starts as the head, so when the head stays the best pool the
  move-to-front makes head->next point to itself (UNRESOLVED whether reachable);
  0x9864f0 writes 0xaf1caf1c into the header after freeing it.

## TU 1013
`sub_0986950(range, context)`: base (allocator slot +0x88), base + size (slot
+0x90) and context id of an allocator context; NULL base without allocator.

## allocator-levelmem.cpp (TU 1014)
Allocator (vtable 0x14e97c8, base vt_14f44d8) for "level login" memory: slot +0x48
(`Allocate`) asserts `numBytes < LoadingHeap::s_PageSize` and allocates for one
package through package-mgr.cpp (0xa58530) under the allocator lock; failure
fires the memory.h `PostAllocate` assert and "Level login allocation has failed".
Frees are ignored. Base / size / ownership come from the loading heap
(`g_1754c10`) and package manager (`g_1754d68`). 0x986f20 / 0x986fb0 are a stack
wrapper that builds one named "LevelMemAlloc" and pushes / pops it on the
allocator stack. The TU also carries the first copies of five inline virtuals of
the allocator base class (slots +0x80 `vf_60()`, +0x98 0, +0xb8 0, +0xd0 clear
+0x08, +0xd8 empty), defined here as `Unk_Allocator_14f44d8::` members.

## relocatable-heap.cpp / relocatable-heap-rec.cpp (TUs 1015, 1016)
- `RelocatableHeap` [N] (vtable 0x14e98b8, one slot: vf_00 0x987560) and
  `RelocatableHeapRecord` [N] (0x28 bytes: mem, object, next, prev,
  allocatedSize, flag). `Init` [N] puts the record array at the start of the
  memory and the heap (128-aligned) after it. Records live on two circular lists
  with sentinels inside the heap object: active (head +0x10, tail +0x38, address
  order) and dead (+0x60). `m_pFirstGap` [N] caches the first record followed by
  free space.
- `AllocBlock(size, bLargest)` [N] places a block at the end of the first gap
  that fits, or of the largest gap (taking at least half of it). Freeing returns
  the record to the dead list.
- Relocation: the object at the start of each block is polymorphic: slot +0x20
  says whether it may move, slot +0x10 receives (delta, old start, old end). An
  optional callback at +0x08 sees each move. vf_00 runs `field_b8` (10) moves per
  update; when `field_bc` bytes are free but not in one gap it prints "Failed to
  find a %dk gap ..." and relocates twice as much, then the whole heap.
  Other strategies: single shifts (`ShiftRecordDown` / `ShiftRecordUp` /
  `CollapseGap` [N]), moving up from the tail (0x988c90), alternating (0x988f20)
  and moving one block (0x988fd0).
- Free memory can be filled with 0x7fbbeeee (`sub_09889a0`), which
  ProcessHeap::ScanForProcessDroppings checks. Block alignment is 0x80 (`sub_0988990`).
- `ValidateInternal` [N] runs only when the global `g_16e45b2` is set (or forced).
- 0x9891a0 is a debug draw of the heap as a coloured bar (window-context.cpp
  rectangle / line calls, pad-button scrolling in zoom mode); 0x987220 builds its
  placement from the screen description `g_179f820`.
- Quirks kept: `NewRecord` returns the dead-list sentinel (not NULL) when it runs
  out of records; 0x988c90 ends the whole pass when a block finds no gap and does
  not refresh its remembered gap address after a move.
- Other agents' files (process-heap.cpp, process-mgr.cpp, process.cpp, tu_1206.cpp)
  keep their own local views of these types and call members as free `sub_` functions.

## Unresolved
- Class names of the smalloc structures, the level-memory allocator and the
  relocatable object interface; roles of record +0x24, heap +0xb4, +0xed, and the
  three empty functions 0x989190 / 0x9899c0 / 0x9899d0 (debug output compiled out).
- Owners of the globals `g_16e45b2`, `g_17699fc` (declared extern here).
