// t1ps4/src/game/ai/agent/npc-follow.cpp (TU 112, 0xdb950..0xe4f2e, 24 functions; 15 here).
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
// Not reconstructed (left out, claims released): EvaluateFollowPosition 0xdc500 (2672 bytes),
// StartNewFollow 0xdcf70, 0xdd800, TryCreateCover 0xdeb70, TryFollowCover 0xdf590 (12 KB),
// UpdateNextFollowPos 0xe27f0, 0xe3d60, 0xe48f0 (size; see the report).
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
// element types are file-local overlays: only the flag byte / word and the floats compared are
// known.  Negative: a sorts first.  [V]
struct Unk_FollowPosCandidate
{
    U8    pad_00[0x10];
    float field_10;   // +0x10 [V]
    float field_14;   // +0x14 [V]
    U8    pad_18[4];
    float field_1c;   // +0x1c [V]
    float field_20;   // +0x20 [V]
    U8    m_flags;    // +0x24 [V] bits 0..3
};
struct Unk_FollowCoverCandidate
{
    U16   m_flags;    // +0x00 [V] bits 0..4, 8
    U8    pad_02[0x12];
    float field_14;   // +0x14 [V]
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
    *Unk_NpcCurFollowEval(pNpc) = *Unk_NpcNextFollowEval(pNpc);
}
