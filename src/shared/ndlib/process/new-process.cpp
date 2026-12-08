// new-process.cpp
//
// TU 1221, 3 functions, 0x00a809d0 .. 0x00a815db.
// File-name evidence: the __FILE__ string
//   'c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/process/new-process.cpp'
//
// Only the two per-TU header helpers are reconstructed.  The TU's one real
// function, SpawnProcess (0xa80bb0, 2603 bytes, 274 callers; declared in
// unk/process.h as sub_0a80bb0(Unk_ProcessSpawnInfo*, void* pMem)), is left
// unreconstructed (status 'named'); analysis notes:
//   * bails out (returns NULL) when g_17152a0 is set, when sub_0a77c30(info)
//     fails, or when info+0x50 (type id / record) is NULL;
//   * parent = info+0x10, else the context process (GetContextProcess), with
//     g_processMgr consulted for the default tree;
//   * size via sub_0987c60 on the process heap (second heap when sub_0a7aff0());
//     on failure prints the process list (sub_0a72cb0 to channel output) and
//     'NewProcess: Not enough memory ...';
//   * under the manager lock: allocates a heap block, builds a temporary
//     AllocatorHeap over it (PushAllocator), creates the object through the type
//     factory (sub_0bebbc0), asserts 'pProcess == (Process*)pBlock->m_pMem',
//     'strName != NULL'; copies the name (sub_0a6ef30), calls vslots +0x80,
//     +0xc8 (ChangeParentProcess), +0x170, +0x60 (Init with the spawn info),
//     +0x178, +0x68; on Init failure tears down (sub_0a7de90, sub_0a7f2f0
//     'Missing go' path);
//   * g_newProcessReentrantDepth bookkeeping (assert 'g_newProcessReentrantDepth > 0');
//   * shrinks the block (sub_09882c0), ~AllocatorHeap, PopAllocator, then
//     g_processMgr.OnProcessSpawned(p); on factory failure frees the record
//     (sub_09881a0) and prints 'NewProcess: g_typeFactory.Create() failed ...'.
//
// Reconstructed by recon-proc.
#include "unk/nd-tu-statics.h"

// @func 0x00a809d0 sym=_ZL11sub_0a809d0PcmPKcz
// @func 0x00a80a90 sym=_ZL11sub_0a80a90PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a809d0, sub_0a80a90)
