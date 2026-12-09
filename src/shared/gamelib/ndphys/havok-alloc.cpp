// havok-alloc.cpp
//
// TU 944 (0x926a30..0x926f15, 3 functions).  Reconstruction by claude-opus.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/ndphys/havok-alloc.cpp
//
// Background rigid bodies come from a fixed pool in the Havok memory block (HavokMem [N],
// g_16982c0): m_aBgRigidBodyBlock [N] holds kMaxBgRigidBodies [N] = 64 bodies of 0x120
// bytes, tracked by a 64-bit occupancy mask.  The third function is an unreferenced
// (callback) predicate on two collidables gated by the Havok heap budget; its role is
// UNRESOLVED.
#include <stdint.h>

#include "unk/assert.h"        // RECON_ASSERT
#include "unk/game-object.h"   // sub_09040f0 / sub_0904430 (RigidBody constructor / destructor)
#include "unk/process.h"       // Process, Unk_ProcessFromHandle
#include "unk/startup.h"       // Unk_AllocContext, Unk_Allocator, sub_0c7d170

#define UNK_AT(T, p, off) (*(T*)((U8*)(p) + (off)))

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/ndphys/havok-alloc.cpp";

enum { kMaxBgRigidBodies = 64 };   // HavokMem::kMaxBgRigidBodies [N]
enum { kRigidBodySize = 0x120 };   // sizeof(RigidBody) [V]

// HavokMem [N] (only the members used here).
struct Unk_HavokMem
{
    U8    pad_00[0x40];
    I32   field_40;                // +0x40 [V] memory context compared with 0x1d
    U32   pad_44;
    U32   field_48;                // +0x48 [V] heap size
    U8    pad_4c[0x10];
    float field_5c;                // +0x5c [V] budget fraction of field_48
    U8    pad_60[0x31];
    bool  field_91;                // +0x91 [V] budget check enabled
    U8    pad_92[0x35e];
    U8*   m_aBgRigidBodyBlock;     // +0x3f0 [V][N]
    U64   m_bgRigidBodyUsed[1];    // +0x3f8 [V] occupancy bits
};
extern Unk_HavokMem g_16982c0;

void* sub_0904fa0(void* pCollidable);   // gamephys: body of a collidable [I]
void  sub_0927050(void* p);             // havok-phantom.cpp: empty; UNRESOLVED parameters
bool  sub_0bebb00(const void* pRecord, U32 typeId);   // type-record is-a test (unk/gamelib-script.h)

// @func 0x00926a30
void* HavokAllocBackgroundRigidBody()
{
    Unk_HavokMem& mem = g_16982c0;
    const U64 used = mem.m_bgRigidBodyUsed[0];
    const U64 freeBit = ~used & (used + 1);   // lowest clear bit
    const U64 iBlock = freeBit ? 63 - (U64)__builtin_clzll(freeBit) : (U64)-1;
    RECON_ASSERT(iBlock < kMaxBgRigidBodies,
                 "iBlock < HavokMem::kMaxBgRigidBodies && \"Please increase HavokMem::kMaxBgRigidBodies\"",
                 s_file, "HavokAllocBackgroundRigidBody", 0x17);
    RECON_ASSERT(mem.m_aBgRigidBodyBlock != NULL, "mem.m_aBgRigidBodyBlock != NULL", s_file,
                 "HavokAllocBackgroundRigidBody", 0x18);
    mem.m_bgRigidBodyUsed[iBlock / 64] |= 1ull << (iBlock & 63);
    U8* pBlock = mem.m_aBgRigidBodyBlock + iBlock * kRigidBodySize;
    sub_09040f0(pBlock);
    return pBlock;
}

// @func 0x00926b20
void HavokFreeBackgroundRigidBody(void* pBody)
{
    if (!pBody)
        return;
    Unk_HavokMem& mem = g_16982c0;
    RECON_ASSERT(mem.m_aBgRigidBodyBlock != NULL, "mem.m_aBgRigidBodyBlock != NULL", s_file,
                 "HavokFreeBackgroundRigidBody", 0x28);
    U8* pBlock = (U8*)pBody;
    RECON_ASSERT(pBlock >= &mem.m_aBgRigidBodyBlock[0] &&
                     pBlock < &mem.m_aBgRigidBodyBlock[kMaxBgRigidBodies * kRigidBodySize],
                 "pBlock >= &mem.m_aBgRigidBodyBlock[0] && pBlock < "
                 "&mem.m_aBgRigidBodyBlock[HavokMem::kMaxBgRigidBodies*sizeof(RigidBody)]",
                 s_file, "HavokFreeBackgroundRigidBody", 0x29);
    if (void* p = UNK_AT(void*, pBlock, 0x40))
        sub_0927050((U8*)p + 0x20);
    sub_0904430(pBlock);
    const U64 iBlock = (U64)(pBlock - mem.m_aBgRigidBodyBlock) / kRigidBodySize;
    mem.m_bgRigidBodyUsed[iBlock / 64] &= ~(1ull << (iBlock & 63));
}

// Collidable kinds 0, 1 and 9 (signed byte +0x2a).
static inline bool Unk_IsKind(I32 kind)
{
    return (U32)kind <= 9 && ((0x203u >> kind) & 1);
}

// The owner game object of a collidable's body passes when its type is one of three
// (type-record test), or the third with no +0xe8 object.
static inline __attribute__((always_inline)) bool Unk_OwnerPasses(U8* pCollidable)
{
    U8* pOwner = pCollidable + (signed char)pCollidable[0x20];
    void* pBody = sub_0904fa0(pOwner);
    if (!pBody)
        return false;
    Process* p = Unk_ProcessFromHandle(UNK_AT(Unk_ProcessHandleRec*, pBody, 0x88),
                                       UNK_AT(U32, pBody, 0x90));
    if (!p)
        return false;
    if (sub_0bebb00(p->field_38, 0x9df97f47))
        return true;
    if (sub_0bebb00(p->field_38, 0x5904944a))
        return true;
    return sub_0bebb00(p->field_38, 0x7d517dd5) && UNK_AT(void*, pOwner, 0xe8) == NULL;
}

// @func 0x00926c20
// INFERRED: pair predicate for two collidables (byte +0x28 == 1 on both), consulted only
// while the Havok heap (context 0x1d) is within 0x4b000 bytes of its budget.
bool sub_0926c20(U8* pA, U8* pB)
{
    if (pA[0x28] != 1)
        return true;
    Unk_HavokMem& mem = g_16982c0;
    if (!mem.field_91)
        return true;
    if (pB[0x28] != 1)
        return true;
    if (mem.field_40 != 0x1d)
        return true;
    const I64 budget = (I64)((float)mem.field_48 * mem.field_5c);
    Unk_AllocContext ctx;
    ctx.field_00 = 0x1d;
    const U32 used = UNK_AT(U32, sub_0c7d170(&ctx), 0x80);
    if (used < (U32)budget - 0x4b000)
        return true;
    const I32 kindA = (signed char)pA[0x2a];
    if (used <= (U32)budget) {
        if (Unk_IsKind(kindA))
            return true;
        const U8 kindB = pB[0x2a];
        return kindB < 2 || kindB == 9;
    }
    if (Unk_IsKind(kindA))
        return Unk_OwnerPasses(pB);
    if (!Unk_IsKind((signed char)pB[0x2a]))
        return false;
    return Unk_OwnerPasses(pA);
}
