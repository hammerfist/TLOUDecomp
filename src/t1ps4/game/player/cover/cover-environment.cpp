// t1ps4/src/game/player/cover/cover-environment.cpp (TU 600, 0x606aa0..0x608f23, 20 functions).
// Path: assert file string
// 'c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/cover/cover-environment.cpp'
// (GatherLinkedCovers, 0x607c60).
// Reconstruction by o55-gply-2 (partial).
//
// What it is (from the reconstructed part): handle checks on a player-snapshot process
// (sub_0608640: snapshot of the player-snapshot type, its flag +0x1ac and id +0x104 against the
// other object's slot 0x270 through t1-player-strafe-state.cpp's sub_04ff5c0), the relocation of
// an owner's three pointers at +0xa28/+0xa38/+0xa48, and a 16-pointer list with inline storage
// ('linkedCovers' [N assert in GatherLinkedCovers]).  Declarations: unk/game-cover.h.
//
// Reconstructed: 7 of 20.  Not reconstructed (left out; their roles stay UNRESOLVED): 0x606aa0,
// 0x606dd0, 0x606ff0, 0x607160, 0x6072d0, 0x607370, 0x607530, 0x607930, 0x607c60
// GatherLinkedCovers [N], 0x608030, 0x6082c0, 0x608720 and 0x6089e0 (the last two are slots of
// the vtable at 0x14c7800, used as a query callback object by 0x606ff0 / 0x6072d0).  They call
// into unreconstructed collision-query (0x935fa0, 0x43a8a0) and cover (0x43bc60, 0x43d560)
// code whose interfaces are not established.
#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"       // Process, ProcessSnapshot, Unk_ProcessHandleRec, sub_0a73a90
#include "unk/game-object.h"   // NdGameObject::vf_270
#include "unk/game-net.h"      // sub_04d6c80
#include "unk/game-player.h"   // sub_04ff5c0
#include "unk/game-cover.h"

template <class T>
static inline void Unk_RelocPtr(T*& p, int64_t delta, uintptr_t lo, uintptr_t hi)
{
    char* q = (char*)p;
    if (q < (char*)hi && q >= (char*)lo && q)
        p = (T*)(q + delta);
}

// @func 0x00606d60
// No callers.
void sub_0606d60(Unk_CoverEnvOwner* self, int64_t delta, uintptr_t lo, uintptr_t hi)
{
    Unk_RelocPtr(self->field_a28, delta, lo, hi);
    Unk_RelocPtr(self->field_a38, delta, lo, hi);
    Unk_RelocPtr(self->field_a48, delta, lo, hi);
}

// @func 0x006078a0
void sub_06078a0()
{
}

// @func 0x006078b0
// No callers.
void sub_06078b0(Unk_CoverEnvOwner* self, Unk_ProcessHandle h, void* p)
{
    sub_0606ff0(self, h, p);
    sub_0606dd0(self, h, p);
}

// @func 0x006078f0
// The handle and pointer checks of sub_0608640 are repeated (inlined) before the call,
// together with the requirement pC +0xc4 >= 2 (signed).
bool sub_06078f0(Unk_ProcessHandle h, NdGameObject* pObj, const void* pC)
{
    if (h.m_pRec == NULL || h.m_id == 0)
        return false;
    Process* p = h.m_pRec->m_pProcess;
    if (p == NULL || pC == NULL || pObj == NULL || p->field_8c != h.m_id)
        return false;
    if (*(const int32_t*)((const uint8_t*)pC + 0xc4) < 2)
        return false;
    return sub_0608640(h, pObj);
}

// @func 0x00608010
// No callers.  The qword store of 0 covering size and capacity precedes the capacity store.
void Unk_CoverPtrList16::sub_0608010()
{
    m_list.m_size = 0;
    m_list.m_allocSize = 0;
    m_list.m_allocSize = 0x10;
    m_list.m_pData = m_buffer;
}

// @func 0x00608290
// No callers.
void Unk_CoverPtrList16::sub_0608290(int64_t delta, uintptr_t lo, uintptr_t hi)
{
    Unk_RelocPtr(m_list.m_pData, delta, lo, hi);
}

// @func 0x00608640
// True when the handle resolves (no access hooks) to a process whose snapshot (+0x80) is valid,
// of the player-snapshot type (bit sub_04d6c80()+0x14 of the type record's mask at +0x20), with
// byte +0x1ac set and a non-zero id at +0x104, pObj->vf_270() is non-zero and
// sub_04ff5c0(id, that value) is non-zero.
bool sub_0608640(Unk_ProcessHandle h, NdGameObject* pObj)
{
    if (h.m_pRec == NULL || h.m_id == 0)
        return false;
    Process* p = h.m_pRec->m_pProcess;
    if (p == NULL)
        return false;
    if (p->field_8c != h.m_id)
        return false;
    if (p->field_80 == NULL || !sub_0a73a90((const ProcessSnapshot*)p->field_80))
        return false;
    const U64 index = *(const U32*)((const U8*)sub_04d6c80() + 0x14);
    const ProcessSnapshot* pSnap = (const ProcessSnapshot*)p->field_80;
    if (pSnap == NULL ||
        !(((const U64*)((const U8*)pSnap->m_pTypeRecord + 0x20))[index >> 6] & (1ull << (index & 63))))
        return false;
    if (*((const U8*)pSnap + 0x1ac) == 0)
        return false;
    U32 id = *(const U32*)((const U8*)pSnap + 0x104);
    if (id == 0)
        return false;
    U32 other = pObj->vf_270();
    if (other == 0)
        return false;
    return sub_04ff5c0(id, other) != 0;
}
