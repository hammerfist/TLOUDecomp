// t1ps4/src/game/ai/coordinator/npc-group.cpp (TU 234, 0x1d4f40..0x1d6d81, 28 functions).
// Reconstruction by o55-gaico-1.  Path from the assert strings (unique-cpp-path-string).
//
// AiNpcGroup: up to kNpcCapacity (8) NPCs kept as process handles {record, id} after a vtable
// (0x88 bytes, vtable 0x14952e0 with 4 slots).  A slot is live when its handle still resolves
// (record, id, record->process and process id all match).  Members are added into the first
// dead slot (virtual vf_10 notified) and removed by index or by process (virtual vf_18
// notified before the slot is cleared); both hooks are empty in this class.  An iterator
// {group, index} walks the live slots; queries over the members compute their mean position,
// a bounding Y cylinder, and two predicates over NPC state.
//
// Names with image evidence ([N], assert texts): AiNpcGroup, kNpcCapacity, AddMember,
// RemoveMember, GetMemberHandle, and the message 'AiNpcGroup::GetMember(): invalid member
// index' (GetMember is therefore an inline caller of GetMemberHandle: the two out-of-line
// GetMember variants are named from it, [I]).  Everything else is a placeholder.
//
// Two handle-resolution forms besides Unk_ProcessFromHandle (unk/process.h) occur here:
//   - GetMember const (0x1d65b0) resolves with the access hooks but without the
//     lfence / +0x46 store / sfence;
//   - 0x1d66b0 dereferences the slot's record without any validity or bounds check.
// Both are written out below as they appear.
//
// FLOAT CAVEAT: vrcpps / vrsqrtps (unk/simd-vec.h).
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/process-handle.h"
#include "unk/game-object.h"   // Character, NdLocatableObject::m_boundFrame
#include "unk/game-ai.h"       // sub_00a07a0, sub_009c740, sub_020d100
#include "unk/simd-vec.h"
#include "unk/cylinder.h"
#include "unk/ai-coordinator.h"

#define NPC_GROUP_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/coordinator/npc-group.cpp"

// Live-slot test without the access hooks (inlined everywhere in this TU).  [V 0x1d4ff0]
static inline bool Unk_NpcGroupSlotLive(const Unk_ProcessHandle& h)
{
    if (h.m_pRec == NULL || h.m_id == 0)
        return false;
    Process* p = h.m_pRec->m_pProcess;
    return p != NULL && p->field_8c == h.m_id;
}

// Checked dereference: NULL outside 0..7 or on a dead slot.  [V 0x1d51c7..0x1d528d]
inline Character* Unk_NpcGroupIterator::operator*() const
{
    if ((U32)m_index < (U32)AiNpcGroup::kNpcCapacity) {
        const Unk_ProcessHandle& h = m_pGroup->m_members[m_index];
        return static_cast<Character*>(Unk_ProcessFromHandle(h.m_pRec, h.m_id));
    }
    return NULL;
}

// &pNpc->m_boundFrame (NdLocatableObject +0xd0).  The loops below call it on the iterator's
// result without a NULL test, so an out-of-range or dead position reads the frame at address
// 0xd0 (original behaviour).  Written as integer arithmetic so that a modern compiler cannot
// assume the result non-NULL and drop the iterator's checks (clang 3.8 did not).
static inline BoundFrame* Unk_NpcGroupFrame(Character* pNpc)
{
    return (BoundFrame*)((uintptr_t)pNpc + 0xd0);
}

// @func 0x001d4f40
AiNpcGroup::AiNpcGroup()
{
    for (I32 i = 0; i < kNpcCapacity; i++) {
        m_members[i].m_pRec = NULL;
        m_members[i].m_id   = 0;
    }
}

// @func 0x001d4fe0 sym=_ZN10AiNpcGroupD0Ev

// @func 0x001d4fd0
AiNpcGroup::~AiNpcGroup()
{
}

// @func 0x001d4ff0
// Number of live members.
I32 AiNpcGroup::sub_01d4ff0() const
{
    I32 n = 0;
    for (I32 i = 0; i < kNpcCapacity; i++)
        n += Unk_NpcGroupSlotLive(m_members[i]);
    return n;
}

// @func 0x001d5130
// Y-axis cylinder around the members, anchored at its bottom on their mean position
// (sub_0c6efb0 anchor 1): radius = 0.5 + the largest horizontal-and-vertical distance of a
// member from the mean (at least 0.5); half height = max(maxY - minY, 1.7) * 0.5, or 0.85 when
// the group is empty.
Unk_Cylinder AiNpcGroup::sub_01d5130()
{
    __m128 sum   = _mm_setzero_ps();
    __m128 count = _mm_setzero_ps();
    __m128 maxY  = _mm_set1_ps(-3.40282347e+38f);
    __m128 minY  = _mm_set1_ps(3.40282347e+38f);
    for (Unk_NpcGroupIterator it = sub_01d57d0(); it != sub_01d5920(); ++it) {
        Character* pNpc = *it;
        __m128 pos = Unk_NpcGroupFrame(pNpc)->GetLocatorWs().m_pos.m;
        __m128 y = UnkV_Splat1(pos);
        sum   = _mm_add_ps(sum, pos);
        maxY  = _mm_max_ps(y, maxY);
        minY  = _mm_min_ps(y, minY);
        count = _mm_add_ps(count, _mm_set1_ps(1.0f));
    }

    __m128 inv = _mm_and_ps(UnkV_RecipNR(count),
                            _mm_cmplt_ps(_mm_set1_ps(1e-6f), UnkV_Abs(count)));
    Unk_Vec4 centre(_mm_mul_ps(sum, inv));

    __m128 radius = _mm_set1_ps(0.5f);
    for (Unk_NpcGroupIterator it = sub_01d57d0(); it != sub_01d5920(); ++it) {
        Character* pNpc = *it;
        __m128 d = _mm_sub_ps(Unk_NpcGroupFrame(pNpc)->GetLocatorWs().m_pos.m, centre.m);
        __m128 dist = _mm_add_ps(UnkV_SafeSqrt(UnkV_Dot3(d, d)), _mm_set1_ps(0.5f));
        radius = _mm_max_ps(dist, radius);
    }

    __m128 halfHeight;
    if (UnkV_AllTrue(_mm_cmpeq_ps(_mm_setzero_ps(), count)))
        halfHeight = _mm_set1_ps(0.85f);
    else
        halfHeight = _mm_mul_ps(_mm_max_ps(_mm_sub_ps(maxY, minY), _mm_set1_ps(1.7f)),
                                _mm_set1_ps(0.5f));

    Unk_Cylinder result;
    sub_0c6efb0(&result, centre, 1, _mm_cvtss_f32(radius), _mm_cvtss_f32(halfHeight));
    return result;
}

// @func 0x001d57d0
// First live member (begin).  Called, never inlined, by every loop of this TU (noinline
// on the declaration reproduces that).
Unk_NpcGroupIterator AiNpcGroup::sub_01d57d0()
{
    return Unk_NpcGroupIterator(this, 0);
}

// @func 0x001d5920
// End position {this, kNpcCapacity}.
Unk_NpcGroupIterator AiNpcGroup::sub_01d5920()
{
    Unk_NpcGroupIterator it;
    it.m_pGroup = this;
    it.m_index  = kNpcCapacity;
    return it;
}

// @func 0x001d5930 sym=_ZN20Unk_NpcGroupIteratorppEv
Unk_NpcGroupIterator& Unk_NpcGroupIterator::operator++()
{
    if (m_index < AiNpcGroup::kNpcCapacity) {
        ++m_index;
        sub_01d6c50();
    }
    return *this;
}

// @func 0x001d59a0
// Mean position of the live members (0 when the group is empty: the reciprocal is masked
// unless |count| > 1e-6).
Unk_Vec4 AiNpcGroup::sub_01d59a0()
{
    __m128 sum   = _mm_setzero_ps();
    __m128 count = _mm_setzero_ps();
    for (Unk_NpcGroupIterator it = sub_01d57d0(); it != sub_01d5920(); ++it) {
        Character* pNpc = *it;
        sum   = _mm_add_ps(sum, Unk_NpcGroupFrame(pNpc)->GetLocatorWs().m_pos.m);
        count = _mm_add_ps(count, _mm_set1_ps(1.0f));
    }
    __m128 inv = _mm_and_ps(UnkV_RecipNR(count),
                            _mm_cmplt_ps(_mm_set1_ps(1e-6f), UnkV_Abs(count)));
    return Unk_Vec4(_mm_mul_ps(sum, inv));
}

// @func 0x001d5c20
// Index of pNpc among the members, or -1.  With pFreeSlot, also reports the first dead slot
// seen before pNpc was found (-1 if none).
I32 AiNpcGroup::sub_01d5c20(Process* pNpc, I32* pFreeSlot)
{
    if (pFreeSlot)
        *pFreeSlot = -1;
    if (pNpc == NULL)
        return -1;
    for (I64 i = 0; i < kNpcCapacity; i++) {
        Process* p = Unk_ProcessFromHandle(m_members[i].m_pRec, m_members[i].m_id);
        if (p == pNpc)
            return (I32)i;
        if (pFreeSlot && p == NULL && *pFreeSlot < 0)
            *pFreeSlot = (I32)i;
    }
    return -1;
}

// @func 0x001d5df0
// Returns the member index of pNpc (existing or new), or -1 (NULL, or the group is full:
// asserts).
I32 AiNpcGroup::AddMember(Process* pNpc)
{
    if (pNpc == NULL)
        return -1;
    I32 freeSlot;
    I32 i = sub_01d5c20(pNpc, &freeSlot);
    if (i >= 0)
        return i;
    if (freeSlot >= 0) {
        m_members[freeSlot].m_pRec = pNpc->m_pHandle;
        m_members[freeSlot].m_id   = pNpc->field_8c;
        vf_10(freeSlot);
        return freeSlot;
    }
    RECON_ASSERT_FAIL("!\"AiNpcGroup::AddMember(): Too many NPCs in group -- increase kNpcCapacity\"",
                      NPC_GROUP_FILE, "AddMember", "", 0x9b);
    return -1;
}

// @func 0x001d5f60 sym=_ZN10AiNpcGroup12RemoveMemberEi
// Negative indices are ignored; an index >= kNpcCapacity asserts and is still used.
void AiNpcGroup::RemoveMember(I32 i)
{
    if (i < 0)
        return;
    RECON_ASSERTF(i < kNpcCapacity, "i < kNpcCapacity", NPC_GROUP_FILE, "RemoveMember", 0xa3,
                  "AiNpcGroup::RemoveMember(): invalid member index");
    vf_18(i);
    m_members[i].m_pRec = NULL;
    m_members[i].m_id   = 0;
}

// @func 0x001d6010 sym=_ZN10AiNpcGroup12RemoveMemberEP7Process
void AiNpcGroup::RemoveMember(Process* pNpc)
{
    if (pNpc == NULL)
        return;
    RemoveMember(sub_01d5c20(pNpc, NULL));
}

// @func 0x001d6170
// Removes every live member (vf_18 first, then the slot is cleared); dead slots are left.
void AiNpcGroup::sub_01d6170()
{
    for (I64 i = 0; i < kNpcCapacity; i++) {
        if (Unk_ProcessFromHandle(m_members[i].m_pRec, m_members[i].m_id)) {
            vf_18((I32)i);
            m_members[i].m_pRec = NULL;
            m_members[i].m_id   = 0;
        }
    }
}

// @func 0x001d6230
// Position of pNpc, or the end position when it is NULL or not a member.
Unk_NpcGroupIterator AiNpcGroup::sub_01d6230(Process* pNpc)
{
    I32 index = kNpcCapacity;
    if (pNpc != NULL) {
        I32 i = sub_01d5c20(pNpc, NULL);
        if (i >= 0)
            index = i;
    }
    return Unk_NpcGroupIterator(this, index);
}

// @func 0x001d6370
// First live member, or NULL.
Character* AiNpcGroup::sub_01d6370()
{
    return *sub_01d57d0();
}

// @func 0x001d6410 sym=_ZN10AiNpcGroup9GetMemberEi
Process* AiNpcGroup::GetMember(I32 iMember)
{
    Unk_ProcessHandle h = GetMemberHandle(iMember);
    return Unk_ProcessFromHandle(h.m_pRec, h.m_id);
}

// @func 0x001d6510
// {NULL, 0} for a negative index; an index >= kNpcCapacity asserts and is still read.
Unk_ProcessHandle AiNpcGroup::GetMemberHandle(I32 iMember) const
{
    Unk_ProcessHandle h;
    if (iMember < 0) {
        h.m_pRec = NULL;
        h.m_id   = 0;
        return h;
    }
    RECON_ASSERTF(iMember < kNpcCapacity, "iMember < kNpcCapacity", NPC_GROUP_FILE,
                  "GetMemberHandle", 0xe8, "AiNpcGroup::GetMember(): invalid member index");
    h.m_pRec = m_members[iMember].m_pRec;
    h.m_id   = m_members[iMember].m_id;
    return h;
}

// @func 0x001d65b0 sym=_ZNK10AiNpcGroup9GetMemberEi
// As GetMember, but the resolved process is not marked (no lfence / +0x46 / sfence).
Process* AiNpcGroup::GetMember(I32 iMember) const
{
    Unk_ProcessHandle h = GetMemberHandle(iMember);
    if (h.m_pRec == NULL || h.m_id == 0)
        return NULL;
    Process* p = h.m_pRec->m_pProcess;
    if (p == NULL || p->field_8c != h.m_id)
        return NULL;
    if (g_177157b | g_177157c)
        CheckProcessAccessConflict(p);
    if (g_177157d)
        RecordProcessAccess(p, "", 0, "");
    return p;
}

// @func 0x001d66b0
// True when Character::vf_740 holds for some member.  The loop ends on index kNpcCapacity
// only (the group pointer is not compared), and the slot is dereferenced without the
// validity or bounds checks of the iterator's operator*: an index above kNpcCapacity
// would spin on the same slot (original behaviour, kept).
bool AiNpcGroup::sub_01d66b0()
{
    for (Unk_NpcGroupIterator it = sub_01d57d0(); it.m_index != kNpcCapacity; ++it) {
        Process* p = it.m_pGroup->m_members[it.m_index].m_pRec->m_pProcess;
        if (g_177157b | g_177157c)
            CheckProcessAccessConflict(p);
        if (g_177157d)
            RecordProcessAccess(p, "", 0, "");
        __builtin_ia32_lfence();
        p->field_46 = 1;
        __builtin_ia32_sfence();
        if (static_cast<Character*>(p)->vf_740())
            return true;
    }
    return false;
}

// @func 0x001d6820
// True when sub_00a07a0 (NPC state/mode [I]) is 0x16 for every member (also for an empty
// group).
bool AiNpcGroup::sub_01d6820()
{
    for (Unk_NpcGroupIterator it = sub_01d57d0(); it != sub_01d5920(); ++it) {
        if (sub_00a07a0(*it) != 0x16)
            return false;
    }
    return true;
}

// @func 0x001d69e0
// Number of members that have a current target entity (sub_009c740) passing sub_020d100.
I32 AiNpcGroup::sub_01d69e0()
{
    I32 n = 0;
    for (Unk_NpcGroupIterator it = sub_01d57d0(); it != sub_01d5920(); ++it) {
        Unk_AiEntity* pEntity = sub_009c740(*it);
        if (pEntity)
            n += sub_020d100(pEntity);
    }
    return n;
}

// @func 0x001d6bd0 sym=_ZN20Unk_NpcGroupIteratorC2Ev
Unk_NpcGroupIterator::Unk_NpcGroupIterator()
    : m_pGroup(NULL), m_index(-1)
{
}

// @func 0x001d6be0 sym=_ZN20Unk_NpcGroupIteratorC2EP10AiNpcGroupi
// Index >= kNpcCapacity becomes the end (8), a negative index becomes -1, otherwise the
// position moves forward to the first live slot.
Unk_NpcGroupIterator::Unk_NpcGroupIterator(AiNpcGroup* pGroup, I32 index)
    : m_pGroup(pGroup), m_index(index)
{
    if (m_index >= AiNpcGroup::kNpcCapacity)
        m_index = AiNpcGroup::kNpcCapacity;
    else if (m_index < 0)
        m_index = -1;
    else
        sub_01d6c50();
}

// @func 0x001d6c50
void Unk_NpcGroupIterator::sub_01d6c50()
{
    while ((U32)m_index < (U32)AiNpcGroup::kNpcCapacity
           && !Unk_NpcGroupSlotLive(m_pGroup->m_members[m_index]))
        ++m_index;
}

// @func 0x001d6ca0 sym=_ZN20Unk_NpcGroupIteratorppEi
// Post-increment.  For an index below kNpcCapacity the returned position is rebuilt with the
// constructor (so it is normalised the same way); otherwise the position is returned as is.
Unk_NpcGroupIterator Unk_NpcGroupIterator::operator++(int)
{
    I32 old = m_index;
    if (old < AiNpcGroup::kNpcCapacity) {
        ++m_index;
        sub_01d6c50();
        return Unk_NpcGroupIterator(m_pGroup, old);
    }
    Unk_NpcGroupIterator it;
    it.m_pGroup = m_pGroup;
    it.m_index  = old;
    return it;
}

// @func 0x001d6d70
void AiNpcGroup::vf_10(I32 iMember)
{
}

// @func 0x001d6d80
void AiNpcGroup::vf_18(I32 iMember)
{
}
