// t1ps4/src/game/ai/agent/npc-follow.cpp (TU 112, 0xdb950..0xe4f2e, 24 functions).
// Reconstruction by o55-gagt-3.  Path from the assert file string (GetDirectionWs 0xdb9e8,
// CalculateThreats 0xdc257, ProcessCoverTracker 0xde87b, CreateFollowCoverAp 0xe3ae7).
// Function names with evidence: the assert function names GetDirectionWs, CalculateThreats,
// ProcessCoverTracker, CreateFollowCoverAp, UpdateCurrentFollowEval, UseNextFollowEval
// [string-evidence]; every other name is a placeholder.
//
// How an NPC follows a leader (roles [I] from the code):
//   * The follow settings (Unk_FollowSettings, unk/game-ai.h, 0x60 bytes) come from the NPC's
//     behaviour tree (Npc +0xf00, Behavior::vf_38), else from the object at Npc +0xf58 (its slot
//     +0x68), else from the NPC's follow request (Npc +0xf88, sub_02387d0): 0xde9f0 / 0xe38c0.
//     They name the leader (m_hLeader) and a DC settings record (m_pDcSettings).
//   * GetDirectionWs, 0xdbbe0, CalculateThreats and 0xdc2c0 fill the settings from the leader's
//     snapshot and the NPC's threat group.
//   * Two 0xa0-byte follow evaluations live in the Npc (+0x2bb0 next, +0x2c50 current);
//     UseNextFollowEval / UpdateCurrentFollowEval move the next one into the current one, and
//     CreateFollowCoverAp builds a cover action pack at the current one in one of three cover
//     packs embedded in the Npc (+0x2cf0, +0x2e70, +0x2ff0, 0x180 bytes apart).
//   * ProcessCoverTracker keeps eight tracked cover records (Npc +0x3190, 0x70 bytes each, stamped
//     with the clock frame) in step with the NPC's cover list (Npc +0x3e10).
//
// The NPC (class Npc, TU 105, no shared declaration) is passed as a Character; its NPC-only
// members are read by offset (UNK_AT) and its virtual slots beyond the declared Character
// vtable called by offset (UNK_VCALL), as in npc-snapshot.cpp.  Roles of those members are
// INFERRED unless noted.
#include <stddef.h>
#include <stdint.h>
#include <math.h>

#include "unk/assert.h"
#include "unk/process.h"           // Process, ProcessSnapshot, Unk_ProcessFromHandle, Unk_TypeRecordIsA
#include "unk/bound-frame.h"       // BoundFrame, Locator, RigidBodyHandle, UnkQ_*
#include "unk/simd-vec.h"          // Unk_Vec4, UnkV_*
#include "unk/game-object.h"       // Character, NdLocatableObject, NdGameObjectSnapshot, sub_07dc960
#include "unk/game-ai.h"           // Unk_FollowSettings, Unk_NpcFollowEval, TU 112 declarations
#include "unk/ai-controller.h"     // Unk_NavCharacter, sub_08693c0, sub_087c510, sub_0868840
#include "unk/ai-coordinator.h"    // AiThreatGroup
#include "unk/behavior.h"          // Behavior (Npc +0xf00), Unk_Npc
#include "unk/nav.h"               // Unk_ActionPack, Unk_CoverActionPack, Unk_PathWaypoints, NavPolyHandle
#include "unk/feature.h"           // Unk_FeatureCover, Unk_FeatureCoverRef, sub_06e2ec0
#include "unk/game-player.h"       // Unk_CoverApRef, sub_043bc60, sub_043d560
#include "unk/region.h"            // Unk_Zone, sub_0860500
#include "unk/script.h"            // LookupPointer

#define NPC_FOLLOW_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/agent/npc-follow.cpp"

#define UNK_VCALL(R, obj, off, ...) \
    ((R(*)(void*, ##__VA_ARGS__))((*(void***)(obj))[(off) / 8]))
#define UNK_AT(T, p, off) (*(T*)((U8*)(p) + (off)))
// Same, through integer arithmetic: for pointers the original dereferences without a NULL check
// although they can be NULL (pointer arithmetic would let the compiler drop the NULL checks that
// produced them).
#define UNK_AT_RAW(T, p, off) (*(T*)((uintptr_t)(p) + (off)))

// ---------------------------------------------------------------------------
// Npc members used here (offsets [V]).
// ---------------------------------------------------------------------------

// One tracked cover record, 0x70 bytes; eight of them at Npc +0x3190.  File-local: only this TU's
// functions touch the array.  m_frame 0xc0000000 marks a free slot. [V 0xde2e0, 0xde5fa]
struct Unk_NpcTrackedCover
{
    I32            m_frame;      // +0x00 [V] clock frame (Process +0xb0 -> +0x10) of the last update
    Unk_CoverApRef m_cover;      // +0x10 [V]
    U8             field_60;     // +0x60 [V] bool argument of the update
};
static const I32 kTrackedCoverFree = (I32)0xc0000000;
static const int kNumTrackedCovers = 8;

static inline Unk_NpcTrackedCover* Unk_NpcTrackedCovers(Character* pNpc)    // +0x3190 [V]
{
    return (Unk_NpcTrackedCover*)((U8*)pNpc + 0x3190);
}

// The NPC's cover list ('coverList' [N assert text in ProcessCoverTracker]): ListArray-like
// count +0x3e10, capacity +0x3e14, elements +0x3e18. [V]
struct Unk_NpcCoverList
{
    U32             m_count;      // +0x00 [V]
    U32             m_capacity;   // +0x04 [V] 'coverList.Capacity() <= 32'
    Unk_CoverApRef* m_pData;      // +0x08 [V]
};
static inline Unk_NpcCoverList* Unk_NpcCovers(Character* pNpc)              // +0x3e10 [V]
{
    return (Unk_NpcCoverList*)((U8*)pNpc + 0x3e10);
}

static inline Unk_NpcFollowEval* Unk_NpcNextFollowEval(Character* pNpc)    // +0x2bb0 [V]
{
    return (Unk_NpcFollowEval*)((U8*)pNpc + 0x2bb0);
}
static inline Unk_NpcFollowEval* Unk_NpcCurFollowEval(Character* pNpc)     // +0x2c50 [V]
{
    return (Unk_NpcFollowEval*)((U8*)pNpc + 0x2c50);
}

// Npc +0xcd8 (16 bits of a bitfield block starting at +0xcd0): bit 6 'm_bHasFollowEval', bit 7
// 'm_bHasNextFollowEval' [N asserts].  The image stores the block as 8 + 2 bytes.
static inline U16& Unk_NpcFollowBits(Character* pNpc)
{
    return UNK_AT(U16, pNpc, 0xcd8);
}

// Per-poly threat values of the follow area: Npc +0x2b88 (a pointer).  Up to 0x400 polys; used
// only while +0x6014 is set.  Layout [V 0xdbdb8, 0xdbf13, 0xdbf63]; roles [I].
struct Unk_FollowThreatPolys
{
    U32           m_count;            // +0x0000 [V] compared unsigned
    U32           pad_04;
    NavPolyHandle m_polys[0x400];     // +0x0008 [V] 8 bytes each
    U8            pad_2008[8];
    struct Entry {
        U8    pad_00[0xc];
        float m_value;                // +0x0c [V] broadcast at +0x201c + 16 j
    } m_entries[0x400];               // +0x2010
    U8            pad_6010[4];
    U8            m_active;           // +0x6014 [V]
};

static inline BoundFrame& Unk_FrameOf(Process* p)   // NdLocatableObject::m_boundFrame (+0xd0); p may be NULL
{
    return UNK_AT_RAW(BoundFrame, p, 0xd0);
}
static inline BoundFrame& Unk_SnapFrame(NdGameObjectSnapshot* p)   // NdLocatableSnapshot::m_boundFrame (+0x60); p may be NULL
{
    return UNK_AT_RAW(BoundFrame, p, 0x60);
}

// The leader's snapshot: the process of m_hLeader (no access hooks), its snapshot (+0x80) when
// valid (sub_0a73a90) and an NdGameObjectSnapshot, else NULL.  Inlined five times. [V 0xdb96d]
static inline NdGameObjectSnapshot* Unk_LeaderSnapshot(const Unk_FollowSettings* pSettings)
{
    Unk_ProcessHandleRec* pRec = pSettings->m_hLeader.m_pRec;
    U32 id = pSettings->m_hLeader.m_id;
    if (pRec == NULL || id == 0)
        return NULL;
    Process* p = pRec->m_pProcess;
    if (p == NULL || p->field_8c != id)
        return NULL;
    if (p->field_80 == NULL || !sub_0a73a90((const ProcessSnapshot*)p->field_80))
        return NULL;
    const U64 index = *(const U32*)((const U8*)sub_07dc960() + 0x14);
    ProcessSnapshot* pSnap = (ProcessSnapshot*)p->field_80;
    if (pSnap && (((const U64*)((const U8*)pSnap->m_pTypeRecord + 0x20))[index >> 6] & (1ull << (index & 63))))
        return (NdGameObjectSnapshot*)pSnap;
    return NULL;
}

// Leader handle alive and a DC settings record: the result of the three settings sources.
static inline bool Unk_SettingsValid(const Unk_FollowSettings* pSettings)
{
    if (pSettings->m_pDcSettings == NULL)
        return false;
    Unk_ProcessHandleRec* pRec = pSettings->m_hLeader.m_pRec;
    if (pRec == NULL)
        return false;
    U32 id = pSettings->m_hLeader.m_id;
    if (id == 0)
        return false;
    Process* p = pRec->m_pProcess;
    if (p == NULL)
        return false;
    return p->field_8c == id;
}

static inline void Unk_ClearLeader(Unk_FollowSettings* pSettings)
{
    pSettings->m_pDcSettings = NULL;
    pSettings->m_hLeader.m_pRec = NULL;
    pSettings->m_hLeader.m_id = 0;
}

// Z axis of a rotation quaternion (x, y, z, w), operation for operation as inlined.
static inline __m128 Unk_FollowQuatLocalZ(__m128 q)
{
    __m128 x = UnkV_Splat0(q), z = UnkV_Splat2(q), y = UnkV_Splat1(q), w = UnkV_Splat3(q);
    __m128 qq = _mm_mul_ps(q, q);
    __m128 a = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    __m128 c = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    __m128 b = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat0(qq), UnkV_Splat1(qq)));
    __m128 fwd = _mm_unpackhi_ps(_mm_unpackhi_ps(a, b), c);
    return _mm_add_ps(_mm_add_ps(fwd, fwd), _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
}

// path-waypoints.h (inlined): the count, asserted to lie in [0, kMaxCount], 0 otherwise.
static inline int Unk_FollowWaypointCount(const Unk_PathWaypoints* pPath)
{
    RECON_ASSERT(pPath->m_count >= 0 && pPath->m_count <= Unk_PathWaypoints::kMaxCount,
                 "m_count >= 0 && m_count <= kMaxCount", "../../shared/src\\gamelib/gameplay/nav/path-waypoints.h",
                 "GetWaypointCount", 0x26);
    return (pPath->m_count >= 0 && pPath->m_count <= Unk_PathWaypoints::kMaxCount) ? pPath->m_count : 0;
}

// Relative float comparison of the sort callbacks: |a - b| < max(|a|, |b|) * eps.
static inline bool Unk_FollowNearlyEqual(float a, float b, float eps)
{
    float fa = fabsf(a), fb = fabsf(b);
    float m = fa > fb ? fa : fb;
    return m * eps > fabsf(a - b);
}

// ===========================================================================

// @func 0x000db950
// Direction to follow in: m_dir when field_20 bit 2 is set, else the leader's forward axis (Z of
// its parent-space rotation, taken through the parent space with the UnkQ_InvRotate sequence).
// With bFromLeader and the DC record's first byte set, the XZ direction from m_leaderPos to the
// NPC replaces it when that is not degenerate.
Unk_Vec4 Unk_FollowSettings::GetDirectionWs(Character* pNpc, bool bFromLeader) const
{
    NdGameObjectSnapshot* pLeaderSnapshot = Unk_LeaderSnapshot(this);
    RECON_ASSERT(pLeaderSnapshot, "pLeaderSnapshot", NPC_FOLLOW_FILE, "GetDirectionWs", 0x2f);
    RECON_ASSERT(m_pDcSettings, "m_pDcSettings", NPC_FOLLOW_FILE, "GetDirectionWs", 0x30);

    const Locator* pParent = Unk_SnapFrame(pLeaderSnapshot).GetParentSpace();
    __m128 dir;
    if (field_20 & 4)
        dir = m_dir.m;
    else
        dir = UnkQ_InvRotate(pParent->m_rot.m, Unk_FollowQuatLocalZ(Unk_SnapFrame(pLeaderSnapshot).m_loc.m_rot.m));

    if (bFromLeader && *(const U8*)m_pDcSettings) {
        Locator loc = pNpc->m_boundFrame.GetLocatorWs();
        __m128 d = _mm_blend_ps(_mm_sub_ps(loc.m_pos.m, m_leaderPos.m), _mm_setzero_ps(), 0xa);
        dir = UnkV_NormalizeOr(d, UnkV_Dot3(d, d), dir);
    }
    return dir;
}

// @func 0x000dbbe0
// m_leaderPos: the leader's position; for an NPC leader that is moving along a copied path, the
// point 1.0 along that path.  Then the NPC's zone (sub_0860500) may replace it.
void Unk_FollowSettings::sub_00dbbe0(Character* pNpc)
{
    NdGameObjectSnapshot* pSnap = Unk_LeaderSnapshot(this);   // UNRESOLVED: not checked for NULL in the image
    Locator loc = Unk_SnapFrame(pSnap).GetLocatorWs();
    m_leaderPos = loc.m_pos;
    if (Unk_TypeRecordIsA(UNK_AT_RAW(void*, pSnap, 0x10), g_156feb0)) {   // ProcessSnapshot::field_10
        const NpcSnapshot* pNpcSnap = sub_00c6a40(pSnap);   // UNRESOLVED: not checked for NULL in the image
        const Unk_PathWaypoints* pPath =
            UNK_AT_RAW(bool, pNpcSnap, 0xc20) ? (const Unk_PathWaypoints*)((uintptr_t)pNpcSnap + 0x810) : NULL;
        if (pPath && UNK_AT_RAW(bool, pNpcSnap, 0x7ca)) {   // NpcSnapshot +0xc20 path copied, +0x7ca moving [V]
            if (Unk_FollowWaypointCount(pPath) > 0)
                m_leaderPos = pPath->sub_0897b70(1.0f);
        }
    }
    Unk_Vec4 pos;
    if (!sub_0860500(sub_00b8630(pNpc), &m_leaderPos, &pos, 0.5f))
        m_leaderPos = pos;
}

// @func 0x000dbd80
// m_threats: the threats (NPCs) whose nav poly has a value in the follow-area table; m_nearThreats:
// those whose value is within 5.0 of the smallest.  Without such threats both are the threats
// closer than 40.0 to the NPC.  field_28 bit 0: some near threat.
void Unk_FollowSettings::CalculateThreats(Character* pNpc)
{
    m_threats[0] = 0;
    m_nearThreats[0] = 0;
    const Unk_FollowThreatPolys* pPolys = UNK_AT(const Unk_FollowThreatPolys*, pNpc, 0x2b88);
    if (pPolys == NULL || !pPolys->m_active)
        return;

    AiThreatGroup* pGroup = sub_021de90(Unk_NpcKnowledge(pNpc));
    U64 closeMask = 0;
    float minValue = 3.4028235e38f;
    for (int i = 0; i < pGroup->sub_01ffbd0(); i++) {
        Unk_AiEntity* pThreat = pGroup->GetThreat(i);
        if (pThreat == NULL)
            continue;
        Process* pProc = Unk_ProcessFromHandle(pThreat->field_38.m_pRec, pThreat->field_38.m_id);
        if (pProc == NULL)
            continue;
        if (!Unk_TypeRecordIsA(pProc->field_38, g_156feb0))
            continue;
        Unk_NavPoly* pPoly = sub_08991d0((const NavPolyHandle*)((U8*)sub_08693c0((Unk_NavCharacter*)(void*)pProc) + 8));
        if (pPoly == NULL)
            continue;
        float value = 3.4028235e38f;
        for (U32 j = 0; j < pPolys->m_count; j++) {
            if (sub_08991d0(&pPolys->m_polys[j]) == pPoly) {
                value = pPolys->m_entries[j].m_value;
                break;
            }
        }
        Locator locNpc = pNpc->m_boundFrame.GetLocatorWs();
        __m128 posNpc = locNpc.m_pos.m;
        Locator locThreat = Unk_FrameOf(pProc).GetLocatorWs();
        __m128 d = _mm_sub_ps(locThreat.m_pos.m, posNpc);
        __m128 dist = UnkV_SafeSqrt(UnkV_Dot3(d, d));
        if (value != 3.4028235e38f)
            m_threats[i >> 6] |= 1ull << (i & 63);
        minValue = minValue < value ? minValue : value;
        if (_mm_cvtss_f32(dist) < 40.0f)
            closeMask |= 1ull << (i & 63);
    }

    if (m_threats[0] != 0) {
        float limit = minValue + 5.0f;
        for (int i = 0; i < pGroup->sub_01ffbd0(); i++) {
            if (!((m_threats[i >> 6] >> (i & 63)) & 1))
                continue;
            Unk_AiEntity* pThreat = pGroup->GetThreat(i);
            Process* pProc = Unk_ProcessFromHandle(pThreat->field_38.m_pRec, pThreat->field_38.m_id);
            Unk_NavPoly* pPoly = sub_08991d0((const NavPolyHandle*)((U8*)sub_08693c0((Unk_NavCharacter*)(void*)pProc) + 8));
            float value = 3.4028235e38f;
            for (U32 j = 0; j < pPolys->m_count; j++) {
                if (sub_08991d0(&pPolys->m_polys[j]) == pPoly) {
                    value = pPolys->m_entries[j].m_value;
                    break;
                }
            }
            if (limit >= value)
                m_nearThreats[i >> 6] |= 1ull << (i & 63);
        }
        RECON_ASSERT(__builtin_popcountll(m_nearThreats[0]) > 0, "m_nearThreats.CountSetBits()>0", NPC_FOLLOW_FILE,
                     "CalculateThreats", 0xcd);
        field_28 |= 1;
    } else {
        m_threats[0] = closeMask;
        m_nearThreats[0] = closeMask;
        field_28 = (field_28 & ~1) | (closeMask != 0);
    }
}

// @func 0x000dc2c0
// Only while field_20 bit 2 is set (cleared here) and field_28 bit 0: m_dir becomes the XZ
// direction from m_leaderPos to the centre of the near threats, and bit 2 is set again when that
// direction is not degenerate.
void Unk_FollowSettings::sub_00dc2c0(Character* pNpc)
{
    if (!(field_20 & 4))
        return;
    field_20 &= ~4;
    if (!(field_28 & 1))
        return;

    AiThreatGroup* pGroup = sub_021de90(Unk_NpcKnowledge(pNpc));
    Unk_Vec4 sum(_mm_setzero_ps());
    Unk_Vec4 count(_mm_setzero_ps());
    for (int i = 0; i < pGroup->sub_01ffbd0(); i++) {
        if (!((m_nearThreats[i >> 6] >> (i & 63)) & 1))
            continue;
        Unk_AiEntity* pThreat = pGroup->GetThreat(i);
        Process* pProc = Unk_ProcessFromHandle(pThreat->field_38.m_pRec, pThreat->field_38.m_id);
        Locator loc = Unk_FrameOf(pProc).GetLocatorWs();   // UNRESOLVED: pProc is not checked for NULL
        sum.m = _mm_add_ps(sum.m, loc.m_pos.m);
        count.m = _mm_add_ps(count.m, _mm_set1_ps(1.0f));
    }
    if (!UnkV_AllTrue(_mm_cmplt_ps(_mm_setzero_ps(), count.m)))
        return;

    const __m128 zero = _mm_setzero_ps();
    __m128 centre = _mm_add_ps(_mm_mul_ps(UnkV_RecipNR(count.m), sum.m), zero);
    __m128 d = _mm_blend_ps(_mm_sub_ps(centre, m_leaderPos.m), zero, 0xa);
    __m128 n = UnkV_Dot3(d, d);
    __m128 r = UnkV_RsqrtNR(n);
    __m128 len = _mm_and_ps(_mm_mul_ps(n, r), _mm_cmple_ps(_mm_set1_ps(1.17549435e-38f), n));
    if (_mm_cvtss_f32(len) > 0.0f) {
        m_dir = _mm_mul_ps(d, r);
        field_20 |= 4;
    }
}

// Sort callbacks of UpdateNextFollowPos (0xdd4e0, 0xdd680) and TryFollowCover (0xde180).  The
// element types are file-local overlays. Negative: a sorts first.  [V]
struct Unk_FollowPosCandidate
{
    Unk_Vec4 position;
    float field_10;   // +0x10 [V]
    float field_14;   // +0x14 [V]
    float field_18;
    float field_1c;   // +0x1c [V]
    float field_20;   // +0x20 [V]
    U8    m_flags;    // +0x24 [V] bits 0..3
};
struct Unk_FollowCoverCandidate
{
    U16   m_flags;    // +0x00 [V] bits 0..4, 8
    U16   reserved;
    float npcDistance, facing, leaderDistance, exposure;
    float field_14;   // +0x14 [V]
    Unk_CoverApRef cover;
};

// @func 0x000dd4e0
// Bit 3 set first, bit 2 set first, larger field_1c, larger field_10, bit 1 set first, smaller
// field_14, smaller field_20.
int sub_00dd4e0(const Unk_FollowPosCandidate* pA, const Unk_FollowPosCandidate* pB)
{
    if (pA->m_flags & 8) {
        if (!(pB->m_flags & 8))
            return -1;
    } else if (pB->m_flags & 8) {
        return 1;
    }
    if (pA->m_flags & 4) {
        if (!(pB->m_flags & 4))
            return -1;
    } else if (pB->m_flags & 4) {
        return 1;
    }
    if (!Unk_FollowNearlyEqual(pA->field_1c, pB->field_1c, 1e-4f)) {
        if (pA->field_1c > pB->field_1c)
            return -1;
        if (pB->field_1c > pA->field_1c)
            return 1;
    }
    if (!Unk_FollowNearlyEqual(pA->field_10, pB->field_10, 1e-4f)) {
        if (pA->field_10 > pB->field_10)
            return -1;
        if (pB->field_10 > pA->field_10)
            return 1;
    }
    if (pA->m_flags & 2) {
        if (!(pB->m_flags & 2))
            return -1;
    } else if (pB->m_flags & 2) {
        return 1;
    }
    if (!Unk_FollowNearlyEqual(pA->field_14, pB->field_14, 1e-4f)) {
        if (pB->field_14 > pA->field_14)
            return -1;
        if (pA->field_14 > pB->field_14)
            return 1;
    }
    if (!Unk_FollowNearlyEqual(pA->field_20, pB->field_20, 1e-4f)) {
        if (pB->field_20 > pA->field_20)
            return -1;
        if (pA->field_20 > pB->field_20)
            return 1;
    }
    return 0;
}

// @func 0x000dd680
// Bit 3 set first, bit 2 set first, bit 1 set first, bit 0 clear first, smaller field_14,
// larger field_10, smaller field_20.
int sub_00dd680(const Unk_FollowPosCandidate* pA, const Unk_FollowPosCandidate* pB)
{
    if (pA->m_flags & 8) {
        if (!(pB->m_flags & 8))
            return -1;
    } else if (pB->m_flags & 8) {
        return 1;
    }
    if (pA->m_flags & 4) {
        if (!(pB->m_flags & 4))
            return -1;
    } else if (pB->m_flags & 4) {
        return 1;
    }
    if (pA->m_flags & 2) {
        if (!(pB->m_flags & 2))
            return -1;
    } else if (pB->m_flags & 2) {
        return 1;
    }
    if (pA->m_flags & 1) {
        if (!(pB->m_flags & 1))
            return 1;
    } else if (pB->m_flags & 1) {
        return -1;
    }
    if (!Unk_FollowNearlyEqual(pA->field_14, pB->field_14, 1e-4f)) {
        if (pB->field_14 > pA->field_14)
            return -1;
        if (pA->field_14 > pB->field_14)
            return 1;
    }
    if (!Unk_FollowNearlyEqual(pA->field_10, pB->field_10, 1e-4f)) {
        if (pA->field_10 > pB->field_10)
            return -1;
        if (pB->field_10 > pA->field_10)
            return 1;
    }
    if (!Unk_FollowNearlyEqual(pA->field_20, pB->field_20, 1e-4f)) {
        if (pB->field_20 > pA->field_20)
            return -1;
        if (pA->field_20 > pB->field_20)
            return 1;
    }
    return 0;
}

// @func 0x000de180
// Bit 8 clear first, bit 2 clear first, bit 0 set first, bit 3 set first, bit 1 set first,
// smaller field_14, bit 4 set first.
int sub_00de180(const Unk_FollowCoverCandidate* pA, const Unk_FollowCoverCandidate* pB)
{
    if (pA->m_flags & 0x100) {
        if (!(pB->m_flags & 0x100))
            return 1;
    } else if (pB->m_flags & 0x100) {
        return -1;
    }
    if (pA->m_flags & 4) {
        if (!(pB->m_flags & 4))
            return 1;
    } else if (pB->m_flags & 4) {
        return -1;
    }
    if (pA->m_flags & 1) {
        if (!(pB->m_flags & 1))
            return -1;
    } else if (pB->m_flags & 1) {
        return 1;
    }
    if (pA->m_flags & 8) {
        if (!(pB->m_flags & 8))
            return -1;
    } else if (pB->m_flags & 8) {
        return 1;
    }
    if (pA->m_flags & 2) {
        if (!(pB->m_flags & 2))
            return -1;
    } else if (pB->m_flags & 2) {
        return 1;
    }
    if (!Unk_FollowNearlyEqual(pA->field_14, pB->field_14, 1e-4f)) {
        if (pB->field_14 > pA->field_14)
            return -1;
        if (pA->field_14 > pB->field_14)
            return 1;
    }
    if (pA->m_flags & 0x10) {
        if (!(pB->m_flags & 0x10))
            return -1;
    } else if (pB->m_flags & 0x10) {
        return 1;
    }
    return 0;
}

// @func 0x000de2c0
// Updates the first used tracked cover that matches pCover (sub_043bc60): merged with pCover
// towards pLeaderPos, stamped with the current frame.  False when none matches.
bool sub_00de2c0(Character* pNpc, const Unk_CoverApRef* pCover, const Unk_Vec4* pLeaderPos, bool b)
{
    Unk_NpcTrackedCover* pTracked = Unk_NpcTrackedCovers(pNpc);
    for (int i = 0; i < kNumTrackedCovers; i++) {
        if (pTracked[i].m_frame != kTrackedCoverFree &&
            sub_043bc60(pCover, &pTracked[i].m_cover, false, 0.9848f, 0.5f)) {
            pTracked[i].m_cover = sub_043d560(&pTracked[i].m_cover, pCover, pLeaderPos, false, 0.9848f, -1.0f);
            pTracked[i].m_frame = pNpc->field_b0->m_frame;
            pTracked[i].field_60 = b;
            return true;
        }
    }
    return false;
}

// @func 0x000de5f0
// Stores pCover in the first free tracked cover, else in the one with the oldest frame (frames
// below 0x70000000 only).
void sub_00de5f0(Character* pNpc, const Unk_CoverApRef* pCover, bool b)
{
    Unk_NpcTrackedCover* pTracked = Unk_NpcTrackedCovers(pNpc);
    int best = -1;
    I32 bestFrame = 0x70000000;
    for (int i = 0; i < kNumTrackedCovers; i++) {
        I32 frame = pTracked[i].m_frame;
        if (frame == kTrackedCoverFree) {
            best = i;
            break;
        }
        if (frame < bestFrame) {
            bestFrame = frame;
            best = i;
        }
    }
    if (best < 0)
        return;
    pTracked[best].m_frame = pNpc->field_b0->m_frame;
    pTracked[best].m_cover = *pCover;
    pTracked[best].field_60 = b;
}

// @func 0x000de800
// Updates the tracked covers from the cover list (relative to the leader's position); entries
// that match no tracked cover are stored as new ones.
void ProcessCoverTracker(Character* pNpc)
{
    Unk_FollowSettings settings;
    sub_00de9f0(pNpc, &settings);
    Unk_NpcCoverList* pList = Unk_NpcCovers(pNpc);
    RECON_ASSERT(pList->m_capacity <= 32, "coverList.Capacity() <= 32", NPC_FOLLOW_FILE, "ProcessCoverTracker", 0x3b0);

    NdGameObjectSnapshot* pSnap = Unk_LeaderSnapshot(&settings);   // UNRESOLVED: not checked for NULL
    Locator loc = Unk_SnapFrame(pSnap).GetLocatorWs();
    Unk_Vec4 leaderPos = loc.m_pos;

    U32 untracked = 0;
    for (U32 i = 0; i < pList->m_count; i++) {
        if (!sub_00de2c0(pNpc, &pList->m_pData[i], &leaderPos, false))
            untracked |= 1u << i;
    }
    for (U32 i = 0; i < pList->m_count; i++) {
        if (untracked & (1u << i))
            sub_00de5f0(pNpc, &pList->m_pData[i], false);
    }
}

// @func 0x000de9f0
// Follow settings: from the behaviour tree (Npc +0xf00 slot +0x38), else from the object at
// Npc +0xf58 (slot +0x68), else from the follow request (0xe38c0).  True when the leader is
// alive and the DC record exists.
bool sub_00de9f0(Character* pNpc, Unk_FollowSettings* pOut)
{
    Unk_ClearLeader(pOut);
    Behavior* pRoot = UNK_AT(Behavior*, pNpc, 0xf00);
    if (pRoot->vf_38((Unk_Npc*)(void*)pNpc, pOut))
        return Unk_SettingsValid(pOut);
    if (sub_00a07b0(pNpc)) {
        void* pObj = sub_00a07b0(pNpc);
        if (UNK_VCALL(bool, pObj, 0x68, Character*, Unk_FollowSettings*)(pObj, pNpc, pOut))
            return Unk_SettingsValid(pOut);
    }
    return sub_00e38c0(pNpc, pOut);
}

// Cover normal of a record in its own space: (vert1 - vert0) x dir18, normalised (left as is
// when the length is at most 2^-63), negated unless flag bit 3 is set.  The w lane is not set.
static inline __m128 Unk_FollowCoverNormal(const Unk_FeatureCover* pCover)
{
    float dx = pCover->m_vert1.x - pCover->m_vert0.x;
    float dy = pCover->m_vert1.y - pCover->m_vert0.y;
    float dz = pCover->m_vert1.z - pCover->m_vert0.z;
    const Unk_Vec3& n = pCover->m_dir18;
    float cx = dy * n.z - dz * n.y;
    float cy = dz * n.x - dx * n.z;
    float cz = dx * n.y - dy * n.x;
    float len = sqrtf((cx * cx + cy * cy) + cz * cz);
    float inv = len <= 1.0842022e-19f ? 1.0f : 1.0f / len;
    cx *= inv;
    cy *= inv;
    cz *= inv;
    if (!(pCover->field_24 & 8)) {
        cx = -cx;
        cy = -cy;
        cz = -cz;
    }
    __m128 xy = _mm_unpacklo_ps(_mm_set_ss(cx), _mm_set_ss(cy));
    return __builtin_shufflevector(xy, _mm_set_ss(cz), 0, 1, 4, -1);
}

// @func 0x000e2590
// World normal of a cover record: the local normal, rotated by the locator of the body the
// record moves with when there is one.
Unk_Vec4 sub_00e2590(const Unk_FeatureCoverRef* pRef)
{
    if (pRef->m_hBody.ToBody()) {
        Locator loc = sub_06e2ec0(pRef->m_hBody.ToBody());
        return UnkQ_Rotate(loc.m_rot.m, Unk_FollowCoverNormal(pRef->m_pCover));
    }
    return Unk_FollowCoverNormal(pRef->m_pCover);
}

// @func 0x000e38c0
// Follow settings from the NPC's follow request (Npc +0xf88): leader handle and DC record.
bool sub_00e38c0(Character* pNpc, Unk_FollowSettings* pOut)
{
    Unk_ClearLeader(pOut);
    const Unk_02387d0* pReq = sub_02387d0(UNK_AT(const void*, pNpc, 0xf88));
    if (pReq == NULL)
        return false;
    pOut->m_hLeader.m_id = pReq->field_48;
    pOut->m_hLeader.m_pRec = pReq->field_40;
    pOut->m_pDcSettings = LookupPointer(pReq->field_08);
    return Unk_SettingsValid(pOut);
}

// @func 0x000e3950
// Rebuilds one of the NPC's three embedded cover packs (the first one not in use by the nav state
// machine, slot +0x850 or the nav character) at the current follow evaluation's locator, bound
// to the leader's frame.
Unk_CoverActionPack* CreateFollowCoverAp(Character* pNpc, const Unk_FollowSettings* pSettings)
{
    NdGameObjectSnapshot* pLeaderSnapshot = Unk_LeaderSnapshot(pSettings);
    const Unk_NpcFollowEval* pEval = Unk_NpcCurFollowEval(pNpc);
    Locator loc(pEval->m_pos.m, pEval->m_rot.m);
    const Unk_Vec4 pos = pEval->m_pos;

    Unk_CoverActionPack* pUsed0 = sub_00c81a0(sub_087c510(UNK_AT(void*, pNpc, 0x600)));
    const Unk_CoverActionPack* pUsed1 = sub_00c81c0(UNK_VCALL(const Unk_ActionPack*, pNpc, 0x850)(pNpc));
    const Unk_CoverActionPack* pUsed2 = sub_00c81c0(sub_0868840((const Unk_NavCharacter*)(void*)pNpc));

    Unk_CoverActionPack* pUseCoverAp = NULL;
    for (int i = 0; i < 3; i++) {
        Unk_CoverActionPack* pAp = (Unk_CoverActionPack*)((U8*)pNpc + 0x2cf0 + i * 0x180);
        if (pAp != pUsed0 && pAp != pUsed1 && pAp != pUsed2) {
            pUseCoverAp = pAp;
            break;
        }
    }
    RECON_ASSERTF(pUseCoverAp, "pUseCoverAp", NPC_FOLLOW_FILE, "CreateFollowCoverAp", 0x8c7,
                  "Unable to find free cover AP for dynamic generation");
    if (pUseCoverAp == NULL)
        return NULL;

    const Unk_Vec4 a = pos;
    const Unk_Vec4 b = pos;
    Unk_CoverActionPack* pCoverAp = sub_00c8470(pUseCoverAp, 4, Unk_SnapFrame(pLeaderSnapshot), loc, a, b, 0.5f);
    if (pCoverAp == NULL)
        return NULL;
    RECON_ASSERT(pCoverAp == pUseCoverAp, "pCoverAp==pUseCoverAp", NPC_FOLLOW_FILE, "CreateFollowCoverAp", 0x8d7);
    return pCoverAp == pUseCoverAp ? pCoverAp : NULL;
}

// @func 0x000e3b80
// Takes the next evaluation's +0x90 value and flag bit 3 into the current evaluation.
void UpdateCurrentFollowEval(Character* pNpc)
{
    RECON_ASSERT(Unk_NpcFollowBits(pNpc) & 0x80, "m_bHasNextFollowEval", NPC_FOLLOW_FILE, "UpdateCurrentFollowEval",
                 0x8e4);
    RECON_ASSERT(Unk_NpcFollowBits(pNpc) & 0x40, "m_bHasFollowEval", NPC_FOLLOW_FILE, "UpdateCurrentFollowEval", 0x8e5);
    Unk_NpcFollowEval* pCur = Unk_NpcCurFollowEval(pNpc);
    const Unk_NpcFollowEval* pNext = Unk_NpcNextFollowEval(pNpc);
    pCur->field_90 = pNext->field_90;
    pCur->m_flags = (pCur->m_flags & ~8) | (pNext->m_flags & 8);
}

// @func 0x000e3c40
// The next evaluation becomes the current one (m_bHasFollowEval set).
void UseNextFollowEval(Character* pNpc)
{
    RECON_ASSERT(Unk_NpcFollowBits(pNpc) & 0x80, "m_bHasNextFollowEval", NPC_FOLLOW_FILE, "UseNextFollowEval", 0x8ef);
    Unk_NpcFollowBits(pNpc) |= 0x40;
    Unk_NpcFollowEval& dst = *Unk_NpcCurFollowEval(pNpc);
    const Unk_NpcFollowEval& src = *Unk_NpcNextFollowEval(pNpc);
    dst.m_flags = src.m_flags;
    dst.field_10 = src.field_10;
    dst.m_pos = src.m_pos;
    dst.m_rot = src.m_rot;
    dst.field_40 = src.field_40;
    dst.field_50 = src.field_50;
    dst.field_60 = src.field_60;
    dst.field_70 = src.field_70;
    dst.field_80.m_hi = src.field_80.m_hi;
    dst.field_80.m_lo = src.field_80.m_lo;
    dst.field_90 = src.field_90;
}

static_assert(sizeof(Unk_FollowPosCandidate)==0x30,"position candidate stride");
static_assert(sizeof(Unk_FollowCoverCandidate)==0x70,"cover candidate stride");

template<class T> static inline void SortFollowCandidates(T* data,I32 count,int (*cmp)(const T*,const T*),I32* stack,U32 capacity)
{
    auto swap=[](T& a,T& b){T saved=a; a=b; b=saved;};
    I32 top=0,lo=0,hi=count-1;
    for (;;) {
        if (hi-lo<7) {
            for (I32 i=lo+1;i<=hi;++i) {
                T value=data[i];
                I32 j=i;
                while (j>0 && cmp(&data[j-1],&value)>0) {
                    data[j]=data[j-1];
                    --j;
                }
                data[j]=value;
            }
            if (!top) return;
            hi=stack[top--];
            lo=stack[top--];
            continue;
        }
        swap(data[(lo+hi)/2],data[lo+1]);
        if (cmp(data+lo,data+hi)>0) swap(data[lo],data[hi]);
        if (cmp(data+lo+1,data+hi)>0) swap(data[lo+1],data[hi]);
        if (cmp(data+lo,data+lo+1)>0) swap(data[lo],data[lo+1]);
        I32 i=lo+1,j=hi;
        T pivot=data[i];
        for (;;) {
            do {++i;} while (i<=j && cmp(data+i,&pivot)<0);
            do {--j;} while (j>=i && cmp(data+j,&pivot)>0);
            if (j<i) break;
            swap(data[i],data[j]);
        }
        data[lo+1]=data[j];
        data[j]=pivot;
        RECON_ASSERT(top+2<=I32(capacity),"jstack <= (I32)bufferSize","../../shared/src\\corelib/util/bigsort.h","QuickSort",79);
        if (hi-i+1>=j-lo) {
            stack[++top]=i;
            stack[++top]=hi;
            hi=j-1;
        } else {
            stack[++top]=lo;
            stack[++top]=j-1;
            lo=i;
        }
    }
}

// @func 0x000e3d60
void sub_00e3d60(Unk_FollowCoverCandidate* data,I32 count,
                 int (*cmp)(const Unk_FollowCoverCandidate*,const Unk_FollowCoverCandidate*),I32* stack,U32 capacity)
{
    SortFollowCandidates(data,count,cmp,stack,capacity);
}

// @func 0x000e48f0
void sub_00e48f0(Unk_FollowPosCandidate* data,I32 count,
                 int (*cmp)(const Unk_FollowPosCandidate*,const Unk_FollowPosCandidate*),I32* stack,U32 capacity)
{
    SortFollowCandidates(data,count,cmp,stack,capacity);
}

bool sub_08a8740(Unk_CoverActionPack*,Unk_Vec4*,Unk_Vec4*);

static float FollowAngle112(__m128 v)
{
    float angle=fmodf(atan2f(v[0],v[2])*57.29578f,360.f);
    if (angle < -180.f) angle+=360.f;
    if (angle > 180.f) angle-=360.f;
    return angle;
}

static Unk_Vec4 FollowLocal112(Character* npc,Unk_Vec4 p)
{
    auto parent=Unk_FrameOf((Process*)npc).GetParentSpace();
    return UnkQ_InvRotate(parent->m_rot.m,p.m-parent->m_pos.m);
}

// @func 0x000dcf70
void StartNewFollow(Character* npc,const Unk_FollowSettings* settings)
{
    auto leader=Unk_LeaderSnapshot(settings);
    RECON_ASSERT(leader,"pLeaderSnapshot",NPC_FOLLOW_FILE,"StartNewFollow",0x1cc);
    RECON_ASSERT(settings->m_pDcSettings,"settings.m_pDcSettings",NPC_FOLLOW_FILE,"StartNewFollow",0x1cd);
    auto pos=Unk_SnapFrame(leader).GetLocatorWs().m_pos;
    auto rot=sub_0c6e0b0(settings->GetDirectionWs(npc,true));
    auto d=Unk_FrameOf((Process*)npc).GetLocatorWs().m_pos.m-pos.m;
    UNK_AT(float,npc,0x2ba8)=FollowAngle112(UnkQ_InvRotate(rot.m,d));
    UNK_AT(float,npc,0x2bac)=__builtin_fminf(UnkV_SafeSqrt(UnkV_Dot3(d,d))[0],UNK_AT(float,settings->m_pDcSettings,0x1c));
    Unk_NpcFollowBits(npc)&=~0xc0;
    auto pack=(Unk_CoverActionPack*)sub_00c81c0(UNK_VCALL(const Unk_ActionPack*,npc,0x850)(npc));
    if (!pack) return;
    auto local=FollowLocal112(npc,sub_0878610(pack,Unk_Vec4(_mm_set1_ps(.5f))));
    auto loc=UNK_AT(BoundFrame,pack,0x20).GetLocatorWs();
    Unk_Vec4 axis=UnkQ_Rotate(loc.m_rot.m,_mm_setr_ps(1,0,0,0));
    Unk_Vec4 normal=_mm_setzero_ps()-Unk_FollowQuatLocalZ(loc.m_rot.m);
    Unk_Vec4 a=_mm_setzero_ps(), b=_mm_setzero_ps();
    sub_08a8740(pack,&a,&b);
    Unk_CoverApRef cover(loc.m_pos.m+axis.m*a.m,loc.m_pos.m+axis.m*b.m,normal,loc.m_pos,nullptr);
    auto out=Unk_NpcCurFollowEval(npc);
    out->m_flags=2;
    out->field_10=local;
    out->m_pos=loc.m_pos;
    out->m_rot=loc.m_rot;
    __builtin_memcpy(&out->field_40,&cover,0x4c);
    Unk_NpcFollowBits(npc)|=0x40;
}

bool sub_01b3c00(void*,Character*);
static __m128 FollowHorizontal112(__m128 v)
{
    return _mm_blend_ps(v,_mm_setzero_ps(),10);
}
static __m128 FollowUnit112(__m128 v)
{
    return UnkV_NormalizeOr(v,UnkV_Dot3(v,v),_mm_setr_ps(0,1,0,0));
}
static float FollowLength112(__m128 v)
{
    return UnkV_SafeSqrt(UnkV_Dot3(v,v))[0];
}

// @func 0x000dc500
void EvaluateFollowPosition(Character* npc,const Unk_FollowSettings* input,void* eval,Unk_FollowEval* out)
{
    auto settings=const_cast<Unk_FollowSettings*>(input);
    auto leader=Unk_LeaderSnapshot(settings);
    RECON_ASSERT(leader,"pLeaderSnapshot",NPC_FOLLOW_FILE,"EvaluateFollowPosition",0x103);
    RECON_ASSERT(settings->m_pDcSettings,"settings.m_pDcSettings",NPC_FOLLOW_FILE,"EvaluateFollowPosition",0x104);
    settings->sub_00dbbe0(npc);
    settings->CalculateThreats(npc);
    settings->sub_00dc2c0(npc);
    auto nav=(Unk_NavCharacter*)npc;
    auto position=UNK_AT(Unk_Vec4,eval,0x10).m;
    Unk_Vec4 delta=FollowHorizontal112(position-UNK_AT(Unk_Vec4,npc,0x110).m);
    float distance=UNK_AT(float,eval,0x90);
    float leaderDistance=UNK_AT(float,eval,0x94);
    auto dc=[&](I32 off){return UNK_AT(float,settings->m_pDcSettings,off);};
    float radius=dc(0x1c);
    auto origin=Unk_SnapFrame(leader).GetLocatorWs().m_pos.m;
    auto anim=UNK_AT(void*,npc,0x610);
    auto controller=UNK_VCALL(void*,anim,0x38)(anim);
    float near=dc(4);
    auto cover=sub_00c81c0(UNK_VCALL(const Unk_ActionPack*,npc,0x850)(npc));
    out->m_result=0;
    auto& scale=UNK_AT(float,out,8);
    scale=1.f;
    auto target=sub_009c740(npc);
    auto parts=UNK_AT(void*,npc,0xf78);
    auto buddy=parts ? UNK_AT(void*,parts,0) : nullptr;
    bool wantCover=UNK_AT(U8,eval,0)&2;
    bool changed=wantCover && (!cover || FollowLength112(FollowHorizontal112(
        UNK_AT(BoundFrame,cover,0x20).GetLocatorWs().m_pos.m-UNK_AT(Unk_Vec4,eval,0x20).m))>.3f);
    bool urgent=false;
    if (target) {
        Unk_AiFrame age;
        age.m_value=600;
        urgent=buddy && !sub_020d0c0(target,-1,age) && sub_01b3c00(buddy,npc);
        if (!urgent) {
            auto dir=settings->GetDirectionWs(npc,false);
            auto v=Unk_FrameOf((Process*)npc).GetLocatorWs().m_pos.m-origin;
            urgent=UnkV_Dot3(FollowUnit112(FollowHorizontal112(v)),dir.m)[0]>.8f;
        }
    }
    if (urgent) {
        if ((distance<.2f && !wantCover) || (cover && wantCover && !changed)) {
            out->m_result=1;
            return;
        }
    } else if (!cover && !wantCover) {
        if (!(settings->field_20&1) && UnkV_Dot3(UNK_AT(Unk_Vec4,npc,0x230).m,UNK_AT(Unk_Vec4,leader,0xf0).m)[0]<=.3f) {
            if (sub_0867170(nav) && near>leaderDistance) {out->m_result=1;return;}
            if (radius>leaderDistance) {out->m_result=2;return;}
            if (radius+near>leaderDistance) {
                auto parent=Unk_FrameOf((Process*)npc).GetParentSpace();
                auto world=parent->m_pos.m+UnkQ_Rotate(parent->m_rot.m,position);
                auto dir=FollowUnit112(FollowHorizontal112(world-origin));
                auto travel=UnkQ_Rotate(parent->m_rot.m,FollowUnit112(delta.m));
                if (UnkV_Dot3(dir,travel)[0]>.5f) {out->m_result=2;return;}
            }
        }
        if (!sub_0867170(nav) && distance<.5f) {out->m_result=3;return;}
        if (!sub_0867170(nav) && UNK_VCALL(bool,controller,0x1e8,Unk_Vec4*,I32)(controller,&delta,0)) {
            out->m_result=5;
            return;
        }
        if (sub_0867170(nav) && distance<.5f) {out->m_result=1;return;}
    }
    if (distance<=near && !sub_0867170(nav) && !(settings->field_20&2) && !changed && !(cover && !wantCover) && !urgent)
        return;
    float mid=dc(8),far=dc(12);
    float first=mid-near,second=far-mid;
    if (sub_08671d0(nav)==1) mid=near+first*.5f;
    if (sub_08671d0(nav)==2) far=mid+second*.5f;
    out->m_result=6;
    float adjusted=__builtin_fminf(distance,leaderDistance-radius);
    if (adjusted>far) {out->pad_04[0]=2;return;}
    bool useMid=adjusted>mid;
    float base=useMid ? mid : near;
    float width=useMid ? second : first;
    out->pad_04[0]=useMid ? 1 : 0;
    if (width>0) {
        static const float limits[]={.75f,.6f,.5f,.35f,.25f};
        static const float speeds[]={1.2f,1.1f,1.05f,.95f,.9f};
        scale=.8f;
        for (I32 i=0;i<5;++i) {
            if (distance>base+limits[i]*width) {
                scale=speeds[i];
                break;
            }
        }
    }
}

#include "unk/ndlib-util.h"
struct FollowSearch112 {
    Unk_Vec4 forward;
    Unk_Vec4 direction;
    Unk_Vec4 origin;
    Unk_Vec4 edgeStart;
    Unk_Vec4 edgeEnd;
    float angle;
    U8 flags;
    AiThreatGroup* group;
};

static __m128 FollowWorld112(Character* npc,__m128 pos)
{
    auto parent=Unk_FrameOf((Process*)npc).GetParentSpace();
    return parent->m_pos.m+UnkQ_Rotate(parent->m_rot.m,pos);
}

static bool FollowPoly112(Unk_FollowThreatPolys* polys,__m128 world,float limit=8.f,float height=2.f)
{
    if (!polys) return true;
    for (U32 i=0;i<polys->m_count;++i) {
        auto poly=sub_08991d0(&polys->m_polys[i]);
        auto mesh=sub_08990d0((const Unk_NavMeshHandle*)&poly->m_meshId);
        auto& loc=mesh->m_locator;
        Unk_Vec4 pos=UnkQ_InvRotate(loc.m_rot.m,world-loc.m_pos.m)-mesh->m_50.m;
        if (polys->m_entries[i].m_value>limit || (poly->m_flags61&16) || !sub_089bef0(poly,pos)) continue;
        auto low=sub_089b4e0(poly);
        auto high=sub_089b570(poly);
        if (pos.m[1]-high.m[1]<height && low.m[1]-pos.m[1]<height) return true;
    }
    return false;
}

// @func 0x000dd800
bool sub_00dd800(Character* npc,const FollowSearch112* search,const Unk_FollowSettings* settings,Unk_FollowPosCandidate* out,float angle)
{
    float probe=UNK_AT(float,settings->m_pDcSettings,0x20);
    Unk_Vec4 axis=_mm_setr_ps(0,1,0,0);
    auto direction=sub_0c6ff60(search->forward,axis,angle*.0174532925f);
    auto nav=[&]{return sub_08693c0((Unk_NavCharacter*)npc);};
    Unk_Bitmap2dRay ray={};
    _mm_storeu_ps(ray.origin,search->origin.m);
    _mm_storeu_ps(ray.dir,direction.m*_mm_set1_ps(UNK_AT(float,settings->m_pDcSettings,0x1c)));
    nav()->sub_089fab0(&ray);
    float gap=(ray.result&128) ? FollowLength112(_mm_loadu_ps(ray.field_20)-search->origin.m) : 0;
    U8 code=ray.result&127;
    if ((code<=3 && code!=2) || gap>1.5f || gap>FollowLength112(_mm_loadu_ps(ray.dir))*.5f) return false;
    auto position=_mm_loadu_ps(ray.hitPos);
    Unk_Vec4 world=FollowWorld112(npc,position);
    if (!FollowPoly112(UNK_AT(Unk_FollowThreatPolys*,npc,0x2b88),world.m)) return false;
    auto extension=search->forward.m*_mm_set1_ps(probe);
    _mm_storeu_ps(ray.origin,position);
    _mm_storeu_ps(ray.dir,extension);
    nav()->sub_089fa90(&ray);
    bool clear=false;
    if ((ray.result&127)==4) {
        _mm_storeu_ps(ray.origin,search->origin.m);
        _mm_storeu_ps(ray.dir,position-search->origin.m+extension);
        nav()->sub_089fa90(&ray);
        clear=(ray.result&127)==4;
    }
    auto d=FollowHorizontal112(position-search->origin.m);
    float length=FollowLength112(d);
    if (length<1.f) return false;
    float nearest=search->group->sub_0201360(world,nullptr).m[0];
    if ((search->group->sub_01ffbd0()<=0 || length*.8f<=nearest)
        && UnkV_Dot3(FollowUnit112(d),search->direction.m)[0]>.8f) return false;
    Unk_Vec4 delta=FollowHorizontal112(position-UNK_AT(Unk_Vec4,npc,0x110).m);
    out->m_flags=0;
    if (search->flags&2) {
        auto anim=UNK_AT(void*,npc,0x610);
        auto control=UNK_VCALL(void*,anim,0x38)(anim);
        if (sub_00ba700(npc,world)) out->m_flags|=8;
        if (!sub_0867170((Unk_NavCharacter*)npc) && UNK_VCALL(bool,control,0x1e8,Unk_Vec4*,I32)(control,&delta,0))
            out->m_flags|=16;
    }
    out->field_1c=0;
    if (search->flags&1) {
        auto edge=FollowHorizontal112(search->edgeEnd.m-search->edgeStart.m);
        auto point=FollowHorizontal112(out->position.m-search->edgeStart.m);
        auto length2=_mm_max_ps(UnkV_Dot3(edge,edge),_mm_set1_ps(__FLT_MIN__));
        float t=(UnkV_Dot3(edge,point)*UnkV_RecipNR(length2))[0];
        t=__builtin_fminf(1.f,__builtin_fmaxf(0.f,t));
        out->field_1c=t<.5f ? t : 1.f-t;
    }
    auto rot=sub_0c6e0b0(search->direction);
    float side=FollowAngle112(UnkQ_InvRotate(rot.m,direction.m));
    if (fabsf(side)>10.f && fabsf(side)<170.f && (search->flags&(side>0 ? 4 : 8)))
        out->m_flags|=4;
    if (clear) out->m_flags|=2;
    out->position=world;
    out->field_10=length;
    out->field_18=angle;
    out->field_14=fabsf(UNK_AT(U8,settings->m_pDcSettings,0) ? angle : angle-fabsf(search->angle));
    out->field_20=nearest;
    if (nearest<4.f) out->m_flags|=1;
    return true;
}

#include "unk/msg.h"
#include "unk/game-net.h"
#include "unk/game-cover.h"
bool sub_00c8220(Unk_CoverActionPack*,Unk_Vec4*,Unk_NavPoly**);
bool sub_0108c00(Unk_NavMesh*);
U32 sub_0924e50(const Unk_Vec4*,U32*,void*,float);
struct PlayerSnapshot;
PlayerSnapshot* sub_04d6cd0(ProcessSnapshot*);
void* sub_0898540(void*);

struct FollowCoverEdge112 {
    Unk_Vec4 leader;
    Unk_NavMesh* mesh;
    Unk_Vec4 point,a,b;
};
struct FollowCoverResult112 {
    Unk_CoverApRef cover;
    Unk_Vec4 position,rotation,local;
};
static __m128 FollowSide112(__m128 v)
{
    return _mm_setr_ps(v[2],v[1],-v[0],v[1]);
}
static float FollowDistXZ112(__m128 d)
{
    return FollowLength112(FollowHorizontal112(d));
}

// @func 0x000deb70
bool TryCreateCover(Character* npc,const Unk_FollowSettings* settings,const Unk_FollowCoverCandidate* candidate,
                    const FollowCoverEdge112* edge,bool positive,FollowCoverResult112* out)
{
    auto normal=candidate->cover.field_30;
    auto delta=edge->a.m-edge->b.m;
    auto axis=UnkV_NormalizeOr(delta,UnkV_Dot3(delta,delta),FollowSide112(normal.m));
    float limit=__builtin_fminf(FollowLength112(delta),2.f);
    auto step=positive ? axis : _mm_setzero_ps()-axis;
    auto offset=normal.m*_mm_set1_ps(.5f);
    auto polys=UNK_AT(Unk_FollowThreatPolys*,npc,0x2b88);
    Unk_Vec4 point;
    float along=0;
    for (;along<=limit;along+=.6f) {
        point.m=edge->point.m+step*_mm_set1_ps(along);
        if (FollowPoly112(polys,point.m+offset,settings->field_24+2.f,1.f)) break;
    }
    if (along>limit) return false;
    auto probe=[&](float length) {
        Unk_NavMeshMove move={};
        move.m_start.m=point.m+offset;
        move.m_move.m=axis*_mm_set1_ps(length);
        sub_089d550(edge->mesh,&move);
        return move.m_hit ? FollowDistXZ112(move.m_start.m-move.m_end.m) : 1.1f;
    };
    float left=probe(1.1f);
    float right=probe(-1.1f);
    if (left+right<=1.1f) return false;
    if (left<.55f) {
        float shift=.55f-left;
        RECON_ASSERT(right-shift>.55f,"rightDist - offsetDist > kEdgeDist",NPC_FOLLOW_FILE,"TryCreateCover",0x427);
        if (positive ? along<shift : along+shift>limit) return false;
        point.m-=axis*_mm_set1_ps(shift);
    } else if (right<.55f) {
        float shift=.55f-right;
        RECON_ASSERT(left-shift>.55f,"leftDist - offsetDist > kEdgeDist",NPC_FOLLOW_FILE,"TryCreateCover",0x439);
        if (positive ? along+shift>limit : along<shift) return false;
        point.m+=axis*_mm_set1_ps(shift);
    }
    Locator loc;
    loc.m_pos=point;
    loc.m_rot=sub_0c6e0b0(_mm_setzero_ps()-normal.m);
    BoundFrame frame(loc,Unk_FrameOf((Process*)npc));
    Unk_CoverApInfo info={0,0,1.f,4};
    Unk_CoverActionPack pack(frame,nullptr,info,0xffffffff,.5f);
    Unk_CoverApRef cover(edge->a,edge->b,normal,point,nullptr);
    Unk_Vec4 snapped;
    Unk_NavPoly* poly=nullptr;
    if (!polys || !polys->m_active || !sub_00c8220(&pack,&snapped,&poly) || !poly ||
        sub_0108c00(sub_08990d0((const Unk_NavMeshHandle*)&poly->m_meshId))) return false;
    auto destination=sub_0878610(&pack,Unk_Vec4(_mm_set1_ps(.5f)));
    destination.m=_mm_blend_ps(destination.m,snapped.m,2);
    out->cover=cover;
    out->position.m=_mm_blend_ps(point.m,snapped.m,2);
    out->rotation=loc.m_rot;
    out->local=FollowLocal112(npc,destination);
    return true;
}

static float FollowProjection112(__m128 a,__m128 b,__m128 p)
{
    auto edge=FollowHorizontal112(b-a);
    auto d=FollowHorizontal112(p-a);
    auto length2=_mm_max_ps(UnkV_Dot3(edge,edge),_mm_set1_ps(__FLT_MIN__));
    return (UnkV_Dot3(d,edge)*UnkV_RecipNR(length2))[0];
}
static float ClampFollow112(float t)
{
    return __builtin_fminf(1.f,__builtin_fmaxf(t,0.f));
}
static __m128 ClosestFollow112(__m128 a,__m128 b,__m128 p)
{
    return a+(b-a)*_mm_set1_ps(ClampFollow112(FollowProjection112(a,b,p)));
}
static const Unk_CoverApRef* FollowCover112(Unk_NpcFollowEval* eval)
{
    return (const Unk_CoverApRef*)&eval->field_40;
}
static void CollectCover112(Character* npc,const Unk_FollowSettings* settings,const Unk_Vec4* leader,
                            PlayerSnapshot* player,Unk_FollowCoverCandidate* items,U32 capacity,U32& count)
{
    count=0;
    auto tracked=Unk_NpcTrackedCovers(npc);
    for (I32 i=0;i<8;++i)
        if (tracked[i].m_frame!=kTrackedCoverFree) items[count++].cover=tracked[i].m_cover;
    ScopedTempAllocator temp("",0,"");
    struct Query { U32 count,capacity; U8* refs; };
    Query found={0,capacity,capacity ? new U8[capacity*0x30] : nullptr};
    sub_0924e50(leader,&found.count,player ? UNK_AT(void*,player,0x250) : nullptr,settings->field_24+3.f);
    for (U32 i=0;i<found.count && count<capacity;++i) {
        auto ref=(Unk_FeatureCoverRef*)(found.refs+0x30*i);
        auto world=[&](const Unk_Vec3& v){
            auto pos=_mm_setr_ps(v.x,v.y,v.z,v.y);
            if (auto body=ref->m_hBody.ToBody()) {
                auto loc=sub_06e2ec0(body);
                pos=loc.m_pos.m+UnkQ_Rotate(loc.m_rot.m,pos);
            }
            return pos;
        };
        auto a=world(ref->m_pCover->m_vert0);
        auto b=world(ref->m_pCover->m_vert1);
        auto edge=FollowHorizontal112(a-b);
        if (UnkV_Dot3(edge,edge)[0]<.25f) continue;
        float y=Unk_FrameOf((Process*)npc).GetLocatorWs().m_pos.m[1];
        if (fabsf(a[1]-y)>2.f || fabsf(b[1]-y)>2.f) continue;
        auto normal=sub_00e2590(ref);
        auto offset=_mm_setr_ps(0,.8f,0,0)-normal.m*_mm_set1_ps(.1f);
        Unk_CoverApRef cover(a+offset,b+offset,normal,*leader,nullptr);
        U32 j=0;
        while (j<count && !sub_043bc60(&cover,&items[j].cover,false,.9848f,.5f)) ++j;
        if (j==count) items[count++].cover=cover;
        else items[j].cover=sub_043d560(&cover,&items[j].cover,leader,false,.9848f,.5f);
    }
}

static void SplitCover112(Character* npc,const Unk_FollowSettings* settings,const Unk_Vec4* leader,
                          Unk_FollowCoverCandidate* items,U32 capacity,U32& count)
{
    Unk_ScopedProcessWriteLock lock("",0,"");
    Process* nearby[4];
    I32 num=sub_07c1f30(npc,4,nearby);
    U32 original=count;
    for (U32 i=0;i<original && count<capacity;++i) {
        auto& item=items[i];
        item.m_flags&=0xfeef;
        auto cur=Unk_NpcCurFollowEval(npc);
        if ((Unk_NpcFollowBits(npc)&0x40) && (cur->m_flags&2) &&
            sub_043bc60(FollowCover112(cur),&item.cover,true,.9848f,-1.f)) item.m_flags|=16;
        for (I32 j=0;j<num && count<capacity;++j) {
            auto other=nearby[j];
            if (!other) continue;
            auto h=settings->m_hLeader;
            if (other->field_8c==(Unk_ProcessFromHandleNoMark(h.m_pRec,h.m_id) ? h.m_id : 0) ||
                !Unk_TypeRecordIsA(other->field_38,g_156feb0)) continue;
            auto flags=Unk_NpcFollowBits((Character*)other);
            if (!(flags&0xc0)) continue;
            auto eval=(flags&0x80) ? Unk_NpcNextFollowEval((Character*)other) : Unk_NpcCurFollowEval((Character*)other);
            if (!(eval->m_flags&2) || !sub_043bc60(FollowCover112(eval),&item.cover,false,.9848f,.5f)) continue;
            auto a=item.cover.field_00.m,b=item.cover.field_10.m;
            auto normal=item.cover.field_30;
            auto point=ClosestFollow112(a,b,eval->m_pos.m);
            auto segment=b-a;
            float t=(sub_0870f40(other,false)+.15f)/FollowDistXZ112(segment);
            auto left=point-segment*_mm_set1_ps(t);
            auto right=point+segment*_mm_set1_ps(t);
            item.m_flags|=32;
            bool first=UnkV_Dot3(segment,left-a)[0]>0;
            if (first) item.cover=Unk_CoverApRef(a,left,normal,*leader,nullptr);
            if (UnkV_Dot3(segment,b-right)[0]>0) {
                auto& slot=first ? items[count++] : item;
                slot=item;
                slot.cover=Unk_CoverApRef(right,b,normal,*leader,nullptr);
            } else if (!first) item.m_flags|=256;
        }
    }
}

static void RankFollowCover112(Character* npc,const Unk_FollowSettings* settings,const Unk_Vec4& leader,
                               const Unk_CoverApRef* playerCover,Unk_Vec4 direction,Unk_FollowCoverCandidate& c,
                               float radius,AiThreatGroup* group)
{
    auto a=c.cover.field_00.m,b=c.cover.field_10.m,normal=c.cover.field_30.m;
    auto& flags=c.m_flags;
    bool same=flags&16;
    bool shared=playerCover && sub_043bc60(&c.cover,playerCover,true,.9848f,-1.f);
    flags=(flags&~0x40)|(shared ? 64 : 0);
    bool nearSafe=true,farSafe=true;
    float exposure=-1.f;
    for (I32 i=0;i<group->sub_01ffbd0();++i) {
        U64 bit=1ull<<(i&63);
        if (!(settings->m_threats[i>>6]&bit)) continue;
        auto h=group->GetThreat(i)->field_38;
        auto threat=Unk_ProcessFromHandle(h.m_pRec,h.m_id);
        auto pos=Unk_FrameOf(threat).GetLocatorWs().m_pos.m;
        float t=FollowProjection112(a,b,pos);
        auto point=a+(b-a)*_mm_set1_ps(ClampFollow112(t));
        float facing=UnkV_Dot3(FollowHorizontal112(pos-point),normal)[0];
        bool outside=t<0 || t>1;
        if (settings->m_nearThreats[i>>6]&bit) {
            if (facing>=0 || outside) {
                if (facing> -1.f) nearSafe=false;
                exposure=__builtin_fmaxf(exposure,facing);
            }
        } else if (facing>=0 || (outside && facing> -1.f)) farSafe=false;
    }
    if (shared && same) nearSafe=true;
    auto toLeader=FollowHorizontal112(leader.m-ClosestFollow112(a,b,leader.m));
    auto dir=FollowUnit112(toLeader);
    float facing=UnkV_Dot3(dir,normal)[0];
    float distance=FollowLength112(toLeader);
    if (FollowDistXZ112(b-a)<radius*1.9f || (exposure>.5f && facing<.5f)) flags|=256;
    float nearLimit=settings->field_24+(same ? 1.f : 0.f);
    float farLimit=nearLimit;
    if (!same && exposure<0 && facing>0) farLimit+=1.f;
    flags=(flags&~12)|(distance>farLimit ? 4 : 0)|(nearLimit>distance ? 8 : 0);
    float alignment=-UnkV_Dot3(dir,direction.m)[0];
    if (same || alignment<=0 || alignment>.7071f) flags|=128;
    else flags&=~128;
    auto here=Unk_FrameOf((Process*)npc).GetLocatorWs().m_pos.m;
    c.npcDistance=FollowDistXZ112(ClosestFollow112(a,b,here)-here);
    c.leaderDistance=distance;
    c.facing=facing;
    c.exposure=exposure;
    flags=(flags&~3)|(nearSafe ? 1 : 0)|(nearSafe && farSafe ? 2 : 0);
    float score=same ? -6.f : 0.f;
    score+=exposure*facing;
    score+=UnkV_Dot3(normal,direction.m)[0]*facing;
    score+=alignment*facing;
    c.field_14=distance+score+c.npcDistance*3.f;
}

static bool FollowPolyActive112(Character* npc,const Unk_CoverActionPack* pack,float limit)
{
    if (!pack) return Unk_NpcCurFollowEval(npc)->m_flags&2;
    auto poly=sub_08991d0((const NavPolyHandle*)((const U8*)pack+0x90));
    if (!poly) {
        Unk_ApRegisterParams params;
        params.pLevel=nullptr;
        params.m_bindSpawnerId=0;
        params.m_yThreshold=1.f;
        if (!sub_08a3650(pack,params,nullptr,nullptr,&poly) || !poly) return false;
    }
    auto polys=UNK_AT(Unk_FollowThreatPolys*,npc,0x2b88);
    for (U32 j=0;j<polys->m_count;++j)
        if (sub_08991d0(polys->m_polys+j)==poly && polys->m_entries[j].m_value<=limit) return true;
    return false;
}

// @func 0x000df590
bool TryFollowCover(Character* npc,const Unk_FollowSettings* settings,const Unk_Vec4* leader,Unk_NavMesh* mesh,
                    Unk_NpcFollowEval* out,bool* keep,Unk_FollowCoverCandidate* items,U32 capacity,U32* count)
{
    auto snapshot=Unk_LeaderSnapshot(settings);
    auto player=sub_04d6cd0(snapshot);
    auto other=sub_00c6a40(snapshot);
    Unk_FrameOf((Process*)npc).GetLocatorWs();
    auto direction=settings->GetDirectionWs(npc,false);
    *keep=false;
    CollectCover112(npc,settings,leader,player,items,capacity,*count);
    auto playerCover=player && UNK_AT(U32,player,0x24)==0xf60bc7de &&
        UNK_AT(U8,player,0x240) && UNK_AT(U8,player,0x210) ? (const Unk_CoverApRef*)((U8*)player+0x1c0) : nullptr;
    SplitCover112(npc,settings,leader,items,capacity,*count);
    float radius=sub_0870f40((Process*)npc,false);
    auto group=sub_021de90(UNK_AT(void*,npc,0xf40));
    for (U32 i=0;i<*count;++i)
        RankFollowCover112(npc,settings,*leader,playerCover,direction,items[i],radius,group);
    if (*count>=2) {
        ScopedTempAllocator temp("",0,"");
        U32 bytes=*count*0x70;
        sub_00e3d60(items,*count,sub_00de180,(I32*)new U8[bytes],bytes);
    }
    float leaderRadius=player ? UNK_AT(float,player,0x1a8) : other ? UNK_AT(float,other,0x7fc) : .5f;
    auto request=sub_02387d0(UNK_AT(const void*,npc,0xf88));
    bool requireSafe=request && (UNK_AT(U8,request,0x50)&8);
    auto pack=sub_00c81c0(UNK_VCALL(const Unk_ActionPack*,npc,0x850)(npc));
    for (U32 i=0;i<*count;++i) {
        auto& candidate=items[i];
        auto flags=candidate.m_flags;
        if (flags&256) continue;
        if (flags&4) break;
        if (requireSafe && !(flags&1)) continue;
        auto start=candidate.cover.field_00.m;
        auto end=candidate.cover.field_10.m;
        float length=FollowDistXZ112(start-end);
        RECON_ASSERT(length>=1.9f*radius,"preEdgeLengthXZ >= 1.9f * myRadius",NPC_FOLLOW_FILE,"TryFollowCover",0x63b);
        auto trim=(start-end)*_mm_set1_ps(radius/length);
        auto a=start-trim,b=end+trim;
        auto h=settings->m_hLeader;
        bool canShare=player && Unk_ProcessFromHandleNoMark(h.m_pRec,h.m_id) && sub_0608640(h,(NdGameObject*)npc);
        float t=FollowProjection112(a,b,leader->m);
        float left=ClampFollow112(t),right=left;
        bool allowLeft=t>=0,allowRight=t<=1;
        if ((flags&64) || candidate.leaderDistance<1.5f) {
            float margin=(radius+leaderRadius)/FollowLength112(b-a);
            if (t<0) right=ClampFollow112(t+margin);
            else if (t>1) left=ClampFollow112(t-margin);
            else {
                left=t-margin;
                right=t+margin;
                allowLeft=left>=0;
                allowRight=right<=1;
                if (!allowLeft && !allowRight && !canShare) continue;
            }
        }
        auto l=a+(b-a)*_mm_set1_ps(left);
        auto r=a+(b-a)*_mm_set1_ps(right);
        if ((flags&16) && FollowPolyActive112(npc,pack,settings->field_24+2.f)) {
            auto current=Unk_NpcCurFollowEval(npc)->m_pos.m;
            float along=FollowProjection112(start,end,current)*length;
            if (along>=-.25f && along-length<=.25f && FollowDistXZ112(current-leader->m)<settings->field_24+1.f) {
                *keep=true;
                return true;
            }
        }
        auto& leaderFrame=Unk_SnapFrame(snapshot);
        auto facing=UnkQ_InvRotate(leaderFrame.GetParentSpace()->m_rot.m,Unk_FollowQuatLocalZ(leaderFrame.m_loc.m_rot.m));
        float side=UnkV_Dot3(FollowUnit112(start-end),facing)[0];
        bool preferRight=allowRight && side>.4f;
        bool preferLeft=allowLeft && side<-.4f;
        auto test=[&](__m128 a,__m128 b,Unk_Vec4& p,float& distance) {
            p.m=ClosestFollow112(a,b,leader->m);
            distance=FollowDistXZ112(p.m-Unk_FrameOf((Process*)npc).GetLocatorWs().m_pos.m);
            return sub_0860500(sub_00b8630(npc),&p,nullptr,.5f);
        };
        float dl=__FLT_MAX__,dr=__FLT_MAX__;
        Unk_Vec4 pl,pr;
        allowLeft=allowLeft && test(a,l,pl,dl);
        allowRight=allowRight && test(b,r,pr,dr);
        if (!allowLeft && !allowRight && !canShare) continue;
        FollowCoverResult112 result;
        auto attempt=[&](Unk_Vec4 point,Unk_Vec4 a,Unk_Vec4 b,bool positive) {
            FollowCoverEdge112 edge={*leader,mesh,point,a,b};
            return TryCreateCover(npc,settings,&candidate,&edge,positive,&result);
        };
        auto tryLeft=[&]{return allowLeft && attempt(pl,a,l,true);};
        auto tryRight=[&]{return allowRight && attempt(pr,r,b,false);};
        bool useRight=preferRight || (!preferLeft && dr<dl);
        bool success=useRight ? (tryRight() || tryLeft()) : (tryLeft() || tryRight());
        if (!success && canShare) success=attempt(ClosestFollow112(a,b,leader->m),a,b,false);
        if (!success) continue;
        out->field_10=result.local;
        __builtin_memcpy(&out->field_40,&result.cover,0x4c);
        out->m_pos=result.position;
        out->m_rot=result.rotation;
        out->m_flags=(out->m_flags&~3)|2;
        return true;
    }
    return false;
}

static float WrapFollow112(float angle)
{
    angle=fmodf(angle,360.f);
    if (angle< -180.f) angle+=360.f;
    if (angle>180.f) angle-=360.f;
    return angle;
}

// @func 0x000e27f0
void UpdateNextFollowPos(Character* npc,Unk_FollowSettings* settings)
{
    auto leader=Unk_LeaderSnapshot(settings);
    RECON_ASSERT(leader,"pLeaderSnapshot",NPC_FOLLOW_FILE,"UpdateNextFollowPos",0x745);
    RECON_ASSERT(settings->m_pDcSettings,"settings.m_pDcSettings",NPC_FOLLOW_FILE,"UpdateNextFollowPos",0x746);
    Unk_NpcFollowEval result={};
    auto publish=[&] {
        *Unk_NpcNextFollowEval(npc)=result;
        Unk_NpcFollowBits(npc)|=128;
    };
    if (Unk_TypeRecordIsA(UNK_AT(void*,leader,0x10),g_156feb0)) {
        auto other=sub_00c6a40(leader);
        if (UNK_AT(U8,other,0x7cb)) {
            auto traversal=(TraversalActionPack*)sub_0898540((U8*)other+0x7f8);
            result.m_flags|=1;
            result.field_10=FollowLocal112(npc,traversal->sub_0891040());
            publish();
            return;
        }
    }
    settings->sub_00dbbe0(npc);
    settings->CalculateThreats(npc);
    settings->sub_00dc2c0(npc);
    auto origin=settings->m_leaderPos;
    Unk_FollowCoverCandidate covers[128]={};
    U32 coverCount=0;
    auto nav=leader ? UNK_AT(void*,leader,0x108) : nullptr;
    auto mesh=nav ? sub_08990d0((const Unk_NavMeshHandle*)((U8*)nav+0x10)) : nullptr;
    if (!mesh) {
        Unk_FindNavMeshParams query={};
        query.m_pos=origin;
        query.m_radius=1.f;
        query.m_yThreshold=3.f;
        sub_089a6e0(g_1520860,&query);
        mesh=query.m_pMesh;
    }
    bool checkEdges=false;
    auto polys=UNK_AT(Unk_FollowThreatPolys*,npc,0x2b88);
    if (mesh && (settings->field_20&8) && polys && polys->m_active) {
        bool keep=false;
        if (TryFollowCover(npc,settings,&origin,mesh,&result,&keep,covers,128,&coverCount)) {
            settings->GetDirectionWs(npc,false);
            if (keep) {
                auto current=Unk_NpcCurFollowEval(npc);
                RECON_ASSERT(current->m_flags&2,"m_currentFollowEval.m_isCover",NPC_FOLLOW_FILE,"UpdateNextFollowPos",0x79c);
                result=*current;
                result.m_flags&=~4;
            }
            publish();
            return;
        }
        checkEdges=sub_0649970()==2 || sub_0649970()==4;
    }
    auto forward=settings->GetDirectionWs(npc,true);
    auto direction=settings->GetDirectionWs(npc,false);
    auto& frame=Unk_FrameOf((Process*)npc);
    auto rot=sub_0c6e0b0(direction);
    FollowSearch112 search={};
    search.angle=FollowAngle112(UnkQ_InvRotate(rot.m,frame.GetLocatorWs().m_pos.m-origin.m));
    if (checkEdges) {
        for (U32 i=0;i<coverCount;++i) {
            auto& candidate=covers[i];
            if ((candidate.m_flags&4) || !(candidate.m_flags&9)) break;
            if (candidate.exposure<0.f) {
                auto side=FollowSide112(forward.m);
                auto delta=FollowHorizontal112(candidate.cover.field_10.m-candidate.cover.field_00.m);
                search.edgeStart=candidate.cover.field_00;
                search.edgeEnd.m=search.edgeStart.m+side*UnkV_Dot3(delta,side);
                search.flags|=1;
                break;
            }
        }
    } else if (fabsf(search.angle)>10.f && fabsf(search.angle)<170.f) {
        search.flags|=search.angle>0 ? 4 : 8;
    }
    auto dc=settings->m_pDcSettings;
    I32 attempts=UNK_AT(I32,dc,0x18);
    RECON_ASSERT(attempts<16,"settings.m_pDcSettings->m_followAngleAttempts < kMaxFollowAngleAttempts",
                 NPC_FOLLOW_FILE,"UpdateNextFollowPos",0x7f0);
    search.origin=FollowLocal112(npc,origin);
    search.group=sub_021de90(UNK_AT(void*,npc,0xf40));
    search.forward.m=UnkQ_InvRotate(frame.GetParentSpace()->m_rot.m,forward.m);
    attempts=attempts>16 ? 16 : attempts;
    float angle=UNK_AT(float,dc,0x10);
    float maxAngle=UNK_AT(float,dc,0x14);
    auto anim=UNK_AT(void*,npc,0x610);
    UNK_VCALL(void*,anim,0x38)(anim);
    auto target=sub_009c740(npc);
    auto parts=UNK_AT(void*,npc,0xf78);
    auto buddy=parts ? UNK_AT(void*,parts,0) : nullptr;
    search.direction.m=UnkQ_InvRotate(frame.GetParentSpace()->m_rot.m,direction.m);
    Unk_AiFrame age;
    age.m_value=600;
    if (target && buddy && !sub_020d0c0(target,-1,age) && sub_01b3c00(buddy,npc)) search.flags|=2;
    Unk_FollowPosCandidate candidates[32]={};
    I32 count=0;
    if (attempts>0) {
        float step=(maxAngle-angle)/float(attempts-1);
        for (I32 i=0;i<attempts;++i,angle+=step) {
            RECON_ASSERT(count<32,"attemptCount < kMaxFollowAngleAttempts*2",NPC_FOLLOW_FILE,"UpdateNextFollowPos",0x821);
            if (sub_00dd800(npc,&search,settings,candidates+count,angle)) ++count;
            RECON_ASSERT(count<32,"attemptCount < kMaxFollowAngleAttempts*2",NPC_FOLLOW_FILE,"UpdateNextFollowPos",0x82a);
            if (sub_00dd800(npc,&search,settings,candidates+count,-angle)) ++count;
        }
    }
    auto& lastAngle=UNK_AT(float,npc,0x2ba8);
    auto& lastRadius=UNK_AT(float,npc,0x2bac);
    Unk_Vec4 point=origin;
    if (count==0) {
        lastAngle=0;
        result.m_flags|=1;
    } else {
        if (count>1) {
            ScopedTempAllocator temp("",0,"");
            U32 bytes=count*0x30;
            auto compare=UNK_AT(U8,settings->m_pDcSettings,0) ? sub_00dd680 : sub_00dd4e0;
            sub_00e48f0(candidates,count,compare,(I32*)new U8[bytes],bytes);
        }
        auto& best=candidates[0];
        float prior=WrapFollow112(lastAngle);
        float change=prior-WrapFollow112(best.field_18);
        if (change>=180.f) change-=360.f;
        else if (change<=-180.f) change+=360.f;
        lastAngle=WrapFollow112(.95f*prior+.05f*(prior-change));
        lastRadius=.95f*lastRadius+.05f*best.field_10;
        auto at=[&](float a,float r){
            auto d=sub_0c6ff60(forward,Unk_Vec4(_mm_setr_ps(0,1,0,0)),a*.0174532925f);
            return origin.m+d.m*_mm_set1_ps(r);
        };
        auto filtered=at(lastAngle,lastRadius);
        point.m=at(best.field_18,best.field_10);
        auto d=FollowHorizontal112(frame.GetLocatorWs().m_pos.m-point.m);
        auto f=FollowHorizontal112(frame.GetLocatorWs().m_pos.m-filtered);
        if (UnkV_Dot3(d,d)[0]<1.05f*UnkV_Dot3(f,f)[0]) {
            lastRadius=best.field_10;
            lastAngle=best.field_18;
        }
        // Both paths overwrite the interpolated angle and radius in the executable.
        lastRadius=best.field_10;
        lastAngle=best.field_18;
    }
    result.field_10=FollowLocal112(npc,point);
    publish();
}
