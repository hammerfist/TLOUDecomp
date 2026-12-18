// t1ps4/src/game/ai/agent/npc-action-pack-util.cpp (TU 108, 0xc6e00..0xc858e, 26 functions).
// Reconstruction by o55-gagt-2.  Path from the assert file string (GetCinematicApFromSpawner
// 0xc6e8f, IsTraversalActionPackValid 0xc7ac5).  Function names with evidence: the assert function
// names 'GetCinematicApFromSpawner' and 'IsTraversalActionPackValid' [string-evidence]; every other
// name is a placeholder.
//
// Helpers that decide whether an NPC can use an action pack of each type and what it would cost,
// plus a few small action-pack utilities:
//   0xc7c50       dispatch on Unk_ActionPack::m_type (cover, traversal, cinematic, turret, perch,
//                 investigate; exit packs fail) to the per-type tests 0xc7560, 0xc7ab0, 0xc7100,
//                 0xc7af0, 0xc7910, 0xc7c40.  All take (pack, npc, float* pScore) and return
//                 whether the pack is usable; the score is written only on success (the
//                 investigate test writes FLT_MAX and fails).  [V]
//   0xc7320       both side points of a cover pack lie on the NPC's nav map and the segment between
//                 them is clear.
//   0xc7e40       the corner point of a cover pack picked by its kind is free on the nav map.
//   0xc8220/0xc8470  probe a cover pack against its nav mesh; rebuild a cover pack in place.
//   0xc81a0..0xc8200 checked downcasts by m_type (cover / cinematic, const and non-const).
//   0xc8130..0xc8190 seven empty functions without references (UNRESOLVED roles).
//
// The NPC (class Npc, TU 105, no shared declaration) is passed as a Character; its NPC-only
// members are read by offset (UNK_AT) and its virtual slots beyond the declared Character
// vtable called by offset (UNK_VCALL), as in npc-snapshot.cpp.  Roles of those members are
// INFERRED unless noted.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"           // Process, StringId32
#include "unk/bound-frame.h"       // BoundFrame, Locator, UnkQ_*
#include "unk/simd-vec.h"          // Unk_Vec4, UnkV_*
#include "unk/startup.h"           // g_1524a70, g_156a480
#include "unk/level.h"             // EntitySpawner, sub_07a0730, Unk_GetPropStringId
#include "unk/game-object.h"       // Character, sub_07dcc00
#include "unk/game-ai.h"           // sub_009c740 and the TU 108 callees
#include "unk/ai-controller.h"     // Unk_NavCharacter, sub_08693c0, sub_08682a0, sub_08671d0
#include "unk/nav.h"               // Unk_ActionPack, TraversalActionPack, Unk_CoverActionPack, NavMap
#include "unk/anim-layer.h"        // sub_09f99e0, sub_09f2960
#include "unk/state-script.h"      // g_1642b90, sub_0776d40

inline void* operator new(size_t, void* p) noexcept { return p; }

#define NPC_ACTION_PACK_UTIL_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/agent/npc-action-pack-util.cpp"

#define UNK_VCALL(R, obj, off, ...) \
    ((R(*)(void*, ##__VA_ARGS__))((*(void***)(obj))[(off) / 8]))
#define UNK_AT(T, p, off) (*(T*)((U8*)(p) + (off)))

static inline Unk_NavCharacter* Unk_AsNavChar(Character* p) { return (Unk_NavCharacter*)(void*)p; }

// npc.h: Npc::GetConfiguration() (inlined; assert in npc.h line 0x304, reload after the assert).
// Only byte +0x02 of the configuration is read here (bits 0x08 / 0x10, 0xc75e1).
static inline const U8* Unk_NpcGetConfiguration(Character* pNpc)
{
    const U8* pConfig = UNK_AT(const U8*, pNpc, 0xf30);
    RECON_ASSERT(pConfig, "m_pConfiguration", ".\\game/ai/agent/npc.h", "GetConfiguration", 0x304);
    return UNK_AT(const U8*, pNpc, 0xf30);
}

// Npc +0x1028: a parameter record (DC [I]) with floats at +0x28, +0x38, +0x3c.  [V]
static inline float Unk_NpcParamFloat(Character* pNpc, U32 offset)
{
    return UNK_AT(float, UNK_AT(U8*, pNpc, 0x1028), offset);
}

// Npc slot +0x858: the NPC already holds / is bound to the pack [I]; slot +0x868 no argument.  [V]
static inline bool Unk_NpcVf858(Character* pNpc, Unk_ActionPack* pAp)
{
    return UNK_VCALL(bool, pNpc, 0x858, Unk_ActionPack*)(pNpc, pAp);
}
static inline bool Unk_NpcVf868(Character* pNpc)
{
    return UNK_VCALL(bool, pNpc, 0x868)(pNpc);
}

// Axes of a rotation quaternion, operation for operation as inlined here: X = (1 - 2(y^2+z^2),
// 2(xy+wz), 2(xz-wy)), Z = (2(xz+wy), 2(yz-wx), 1 - 2(x^2+y^2)).  The w lanes are leftovers.
static inline __m128 Unk_QuatXAxis(__m128 q)
{
    const __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    const __m128 qq = _mm_mul_ps(q, q);
    const __m128 a = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat1(qq), UnkV_Splat2(qq)));
    const __m128 b = _mm_sub_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    const __m128 c = _mm_add_ps(_mm_mul_ps(x, y), _mm_mul_ps(w, z));
    __m128 v = _mm_unpackhi_ps(_mm_unpackhi_ps(a, b), c);
    return _mm_add_ps(_mm_add_ps(v, v), _mm_set_ss(1.0f));
}
static inline __m128 Unk_QuatZAxis(__m128 q)
{
    const __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    const __m128 qq = _mm_mul_ps(q, q);
    const __m128 a = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    const __m128 b = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat0(qq), UnkV_Splat1(qq)));
    const __m128 c = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    __m128 v = _mm_unpackhi_ps(_mm_unpackhi_ps(a, b), c);
    return _mm_add_ps(_mm_add_ps(v, v), _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
}

// Traversal pack flag bits 3..11 of +0x1a4 (kind bits 3..5 and bits 6..11), tested as one group
// by 0xc6f00 and 0xc6f50.  [V]
static inline bool Unk_TapHasBits3To11(const TraversalActionPack* pTap)
{
    return pTap->m_bit3 || pTap->m_bit4 || pTap->m_bit5 || pTap->m_bit6 || pTap->m_bit7 ||
           pTap->m_bit8 || pTap->m_bit9 || pTap->m_bit10 || pTap->m_bit11;
}

Unk_ActionPack* GetCinematicApFromSpawner(const EntitySpawner* pSpawner);
bool sub_00c7320(Unk_ActionPack* pAp, Character* pNpc, const void* pUnused);

// ---------------------------------------------------------------------------

// The cinematic pack of the spawner with this id (GetCinematicApFromSpawner inlined, its assert
// folded away), NULL when there is no such spawner.  No callers in the image.
// @func 0x00c6e00
Unk_ActionPack* sub_00c6e00(StringId32 spawnerId)
{
    const EntitySpawner* pSpawner = sub_07a0730(g_1524a70.field_48, spawnerId);
    if (!pSpawner)
        return NULL;
    return GetCinematicApFromSpawner(pSpawner);
}

// The spawner's login data when its property 0x7dbc3381 is the string id 0xb2574254 (a cinematic
// action pack spawner [I]), else NULL.
// @func 0x00c6e70
Unk_ActionPack* GetCinematicApFromSpawner(const EntitySpawner* pSpawner)
{
    RECON_ASSERT(pSpawner, "pSpawner", NPC_ACTION_PACK_UTIL_FILE, "GetCinematicApFromSpawner", 0x55);
    if (Unk_GetPropStringId(pSpawner->m_pProps, 0x7dbc3381) == 0xb2574254)
        return (Unk_ActionPack*)pSpawner->m_pLoginData;
    return NULL;
}

// Name of the DC animation set of a traversal pack ("" when any of the flag bits 3..11 is set,
// "<unknown>" when the lookup fails).
// @func 0x00c6f00
const char* sub_00c6f00(const TraversalActionPack* pTap)
{
    if (Unk_TapHasBits3To11(pTap))
        return "";
    const Unk_TapAnimName* pName = sub_0090c20(pTap->field_190);
    return pName ? pName->m_name : "<unknown>";
}

// Next entry (from *pIndex on) of the traversal pack's DC animation set that matches the
// character: entry id == the character's +0xa78 record +0x2c, one of its first ids ==
// sub_08682a0(character), and one of its second ids == the movement mode.  *pIndex is advanced
// past every examined entry.  NULL when none (or when flag bits 3..11 are all clear).
// @func 0x00c6f50
const Unk_TapAnimSetEntry* sub_00c6f50(const TraversalActionPack* pTap, Unk_NavCharacter* pChar, I32* pIndex)
{
    if (!Unk_TapHasBits3To11(pTap))
        return NULL;

    // Controller from the character's +0x610 object, slot +0x38 (locomotion controller [I]).
    void* pCtrlHolder = UNK_AT(void*, pChar, 0x610);
    void* pCtrl = UNK_VCALL(void*, pCtrlHolder, 0x38)(pCtrlHolder);
    const Unk_TapAnimSet* pSet = sub_0090c50(pTap->field_190);
    const U8* pRecord = UNK_VCALL(const U8*, pChar, 0xa78)(pChar);
    U32 id = *(const U32*)(pRecord + 0x2c);
    U32 value = sub_08682a0(pChar);
    U32 mode;
    if (sub_08671d0(pChar) == 3)
        mode = UNK_VCALL(U32, pCtrl, 0x1b0, U32, U64, U64, U64, U64, float)(
            pCtrl, UNK_AT(U32, pChar, 0x668), 0, 0, 0, 0, -1.0f);
    else
        mode = sub_08671d0(pChar);

    if (!pSet)
        return NULL;
    while (*pIndex < pSet->m_count) {
        const Unk_TapAnimSetEntry* pEntry = &pSet->m_pEntries[*pIndex];
        const Unk_TapAnimSetEntry* pMatch = NULL;
        if (pEntry->m_id == id) {
            for (U32 i = 0; i < pEntry->m_numIdsA; ++i) {
                if (pEntry->m_pIdsA[i] == value) {
                    for (U32 j = 0; j < pEntry->m_numIdsB; ++j) {
                        if (pEntry->m_pIdsB[j] == mode) {
                            pMatch = pEntry;
                            break;
                        }
                    }
                }
            }
        }
        ++*pIndex;
        if (pMatch)
            return pMatch;
    }
    return NULL;
}

// Cinematic pack: usable when one of the controller's animations exists in the NPC's anim
// control (and, for apRef-type packs, has the apReference channel 0xeb87513f), the NPC holds the
// pack or the pack's slot +0x100 allows it, and the pack's tick +0x178 is in [0, current tick].
// Packs without the first DC record only need their single animation.  Score 0.
// @func 0x00c7100
bool sub_00c7100(Unk_ActionPack* pAp, Character* pNpc, float* pScore)
{
    if (!pNpc)
        return false;
    if (pAp->m_disabled)
        return false;

    UNK_VCALL(const void*, pNpc, 0xa78)(pNpc);   // UNRESOLVED: result unused
    const Unk_CapAnimDef* pDef = sub_008fec0(pAp, pNpc);
    const Unk_CapAnimSimple* pSimple = sub_008ff90(pAp, pNpc);
    const Unk_156a480_target* pClock = g_156a480;
    I32 readyTick = UNK_AT(I32, pAp, 0x178);
    void* pAnimCtrl = sub_07dcc00(pNpc);

    bool valid;
    if (pDef) {
        const Unk_CapAnimList* pList = sub_018b6d0(pAp, pNpc);
        if (!pList)
            return false;
        U32 count = pList->m_count;
        if (count == 0)
            return false;
        bool found = false;
        for (U32 i = 0; i < count; ++i) {
            const Unk_9f99e0_Entry* pAnim = sub_09f99e0(pAnimCtrl, pList->m_pEntries[i].m_animId);
            if (pAnim) {
                found = true;
                if (pDef->field_08 == 0 && !sub_09f2960(pAnim, 0xeb87513f)) {
                    sub_0776d40(&g_1642b90,
                                "CAP Animation %s is set to be of type 'apRef' but does not have an "
                                "apReference channel... ABORTING CAP\n",
                                pAnim->field_00);
                    return false;
                }
            }
        }
        if (!found)
            return false;
        if (!Unk_NpcVf858(pNpc, pAp) && !UNK_VCALL(bool, pAp, 0x100)(pAp))
            return false;
        if (readyTick < 0 || readyTick > UNK_AT(I32, pClock, 0x58))
            return false;
        valid = true;
    } else {
        if (!pSimple)
            return false;
        valid = sub_09f99e0(sub_07dcc00(pNpc), pSimple->m_animId) != NULL;
    }
    if (pScore && valid)
        *pScore = 0.0f;
    return valid;
}

// Both points 0.45 to either side (pack X axis) of the pack position (sub_0878610 with the nav
// control's radius) are cells of the NPC's nav map and the segment between them is clear
// (Unk_NavControl::sub_089f710).  True when either point is off the map.  The third argument is
// never read (both callers pass NULL).
// @func 0x00c7320
bool sub_00c7320(Unk_ActionPack* pAp, Character* pNpc, const void* pUnused)
{
    (void)pUnused;
    if (!pAp || !pNpc)
        return false;
    const Unk_NavControl* pNav = sub_08693c0(Unk_AsNavChar(pNpc));
    if (!pNav)
        return false;
    const NavMap* pMap = pNav->m_pNavMap;
    if (!pMap)
        return false;

    const Locator* pParent = pNpc->m_boundFrame.GetParentSpace();
    Unk_Vec4 pos = sub_0878610(pAp, Unk_Vec4(_mm_set1_ps(pNav->field_24)));
    Locator loc = pAp->m_frame.GetLocatorWs();
    const __m128 side = _mm_mul_ps(Unk_QuatXAxis(loc.m_rot.m), _mm_set1_ps(0.45f));
    Unk_Vec4 a(UnkQ_InvRotate(pParent->m_rot.m, _mm_sub_ps(_mm_add_ps(pos.m, side), pParent->m_pos.m)));
    Unk_Vec4 b(UnkQ_InvRotate(pParent->m_rot.m, _mm_sub_ps(_mm_sub_ps(pos.m, side), pParent->m_pos.m)));
    I32 cell = 0;
    if (!pMap->sub_08ab8a0(a, &cell))
        return true;
    if (!pMap->sub_08ab8a0(b, &cell))
        return true;
    return pNav->sub_089f710(a, b);
}

// Cover pack: the NPC configuration allows the cover kind (kinds 2..4: bit 0x08 of byte +2
// clear; kinds 0..1: bit 0x10 clear), the direction from the pack to the NPC's +0x1100 point lies
// inside the four planes of sub_08a6f10 (pack space), the pack accepts the NPC (slot +0xa0) and
// 0xc7320 holds.  Score -(max(0, dir . weights)^4 * params +0x3c) - (params +0x38 when the NPC
// holds the pack and its slot +0x868 says so).
// @func 0x00c7560
bool sub_00c7560(Unk_CoverActionPack* pAp, Character* pNpc, float* pScore)
{
    if (!pNpc)
        return false;
    if (pAp->m_disabled)
        return false;

    const U8* pConfig = Unk_NpcGetConfiguration(pNpc);
    U32 kind = pAp->m_kind;
    if (kind - 2 < 3) {
        if (pConfig[2] & 0x08)
            return false;
    } else if (kind <= 1) {
        if (pConfig[2] & 0x10)
            return false;
    }

    Locator loc = pAp->m_frame.GetLocatorWs();
    Unk_CoverPlanes planes;
    sub_08a6f10(pAp, &planes, (const U8*)pNpc + 0x3bc);
    const __m128 p = _mm_loadu_ps((const float*)((const U8*)pNpc + 0x1100));
    const Locator* pParent = pNpc->m_boundFrame.GetParentSpace();
    const __m128 posWs = _mm_add_ps(UnkQ_Rotate(pParent->m_rot.m, p), pParent->m_pos.m);
    const __m128 zero = _mm_setzero_ps();
    const __m128 d = _mm_sub_ps(posWs, loc.m_pos.m);
    const __m128 dir = UnkQ_InvRotate(loc.m_rot.m, UnkV_NormalizeOr(d, UnkV_Dot3(d, d), zero));

    const __m128 sides = _mm_setr_ps(_mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(dir, planes.m_planes[0].m))),
                                     _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(dir, planes.m_planes[1].m))),
                                     _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(dir, planes.m_planes[2].m))),
                                     _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(dir, planes.m_planes[3].m))));
    if (!UnkV_AllTrue(_mm_cmplt_ps(zero, sides)))
        return false;
    const __m128 weighted = _mm_mul_ps(dir, planes.field_40.m);

    if (!pAp->vf_a0(pNpc))
        return false;
    if (!sub_00c7320(pAp, pNpc, NULL))
        return false;

    float scale = Unk_NpcParamFloat(pNpc, 0x3c);
    float bias = 0.0f;
    if (Unk_NpcVf858(pNpc, pAp) && Unk_NpcVf868(pNpc))
        bias = Unk_NpcParamFloat(pNpc, 0x38);
    if (pScore) {
        float s = _mm_cvtss_f32(_mm_max_ps(_mm_setzero_ps(), UnkV_Splat0(UnkV_HSum3(weighted))));
        s = s * s;
        s = s * s;
        *pScore = -(s * scale) - bias;
    }
    return true;
}

// Perch pack [I: m_type kind 4]: the NPC's +0x610 -> +8 object has +0x50, the NPC holds the pack
// or the pack is available (slot +0x98), the NPC has a target, and sub_0092b00 of the target
// point (sub_00baca0, to world space) is <= 0.3.  Score = that value.
// @func 0x00c7910
bool sub_00c7910(Unk_ActionPack* pAp, Character* pNpc, float* pScore)
{
    if (!pNpc)
        return false;
    if (!UNK_AT(void*, UNK_AT(U8*, UNK_AT(U8*, pNpc, 0x610), 8), 0x50))
        return false;
    if (pAp->m_disabled)
        return false;

    Unk_NpcGetConfiguration(pNpc);   // result unused
    bool held = Unk_NpcVf858(pNpc, pAp);
    bool available = pAp->vf_98(true);
    if (!held && !available)
        return false;
    if (!sub_009c740(pNpc))
        return false;

    const Locator* pParent = pNpc->m_boundFrame.GetParentSpace();
    Unk_Vec4 v = sub_00baca0(pNpc);
    Unk_Vec4 posWs(_mm_add_ps(UnkQ_Rotate(pParent->m_rot.m, v.m), pParent->m_pos.m));
    float score = sub_0092b00(pAp, posWs);
    if (!(score <= 0.3f))
        return false;
    if (pScore)
        *pScore = score;
    return true;
}

// Traversal packs are never tested through this path.
// @func 0x00c7ab0
bool IsTraversalActionPackValid(Unk_ActionPack* pAp, Character* pNpc, float* pScore)
{
    (void)pAp;
    (void)pNpc;
    (void)pScore;
    RECON_ASSERT(false, "false", NPC_ACTION_PACK_UTIL_FILE, "IsTraversalActionPackValid", 0x1bd);
    return false;
}

// Turret pack: accepted by the pack (slot +0xa0), the NPC has a target at least 2 m (squared
// distance 4) from the pack, and the pack's process exists.  Score 0 when the turret test
// sub_06b1a00 passes for the target, else 2 * max(params +0x28, 10).
// @func 0x00c7af0
bool sub_00c7af0(Unk_ActionPack* pAp, Character* pNpc, float* pScore)
{
    if (!pNpc)
        return false;
    if (pAp->m_disabled)
        return false;
    if (!pAp->vf_a0(pNpc))
        return false;

    Unk_NpcGetConfiguration(pNpc);   // result unused
    if (!sub_009c740(pNpc))
        return false;
    Unk_Vec4 target = sub_00bad00(pNpc);
    Locator loc = pAp->m_frame.GetLocatorWs();
    const __m128 d = _mm_sub_ps(target.m, loc.m_pos.m);
    if (4.0f > _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(d, d))))
        return false;
    Process* pTurret = sub_008f480(pAp);
    if (!pTurret)
        return false;
    if (pScore) {
        if (sub_06b1a00(pTurret, target)) {
            *pScore = 0.0f;
        } else {
            float f = Unk_NpcParamFloat(pNpc, 0x28);
            float m = f > 10.0f ? f : 10.0f;
            *pScore = m + m;
        }
    }
    return true;
}

// Investigate packs: never usable; score FLT_MAX.
// @func 0x00c7c40
bool sub_00c7c40(Unk_ActionPack* pAp, Character* pNpc, float* pScore)
{
    (void)pAp;
    (void)pNpc;
    if (pScore)
        *pScore = 3.40282347e+38f;
    return false;
}

// Per-type dispatch (jump table on m_type - 0xac710200, kinds 0..5).
// @func 0x00c7c50
bool sub_00c7c50(Unk_ActionPack* pAp, Character* pNpc, float* pScore)
{
    switch (pAp->m_type) {
    case Unk_ActionPack::kCoverActionPack:
        return sub_00c7560(static_cast<Unk_CoverActionPack*>(pAp), pNpc, pScore);
    case Unk_ActionPack::kTraversalActionPack:
        return IsTraversalActionPackValid(pAp, pNpc, pScore);
    case Unk_ActionPack::kCinematicActionPack:
        return sub_00c7100(pAp, pNpc, pScore);
    case Unk_ActionPack::kTurretActionPack:
        return sub_00c7af0(pAp, pNpc, pScore);
    case Unk_ActionPack::kPerchActionPack:
        return sub_00c7910(pAp, pNpc, pScore);
    case Unk_ActionPack::kInvestigateActionPack:
        return sub_00c7c40(pAp, pNpc, pScore);
    default:
        return false;
    }
}

// The corner point of a cover pack picked by its kind (parent-space pack locator, half-unit X / Z
// axis offsets) is not blocked on the NPC's nav control (Unk_NavControl::sub_089f900).  False
// when bit 0 of the NPC's +0x494 is clear, without a nav control, or for kinds above 3.  No callers
// in the image.
// @func 0x00c7e40
bool sub_00c7e40(const Unk_CoverActionPack* pAp, Character* pNpc)
{
    if (!(UNK_AT(U8, pNpc, 0x494) & 1))
        return false;
    const Unk_NavControl* pNav = sub_08693c0(Unk_AsNavChar(pNpc));
    if (!pNav)
        return false;

    const __m128 pos = pAp->m_frame.m_loc.m_pos.m;
    const __m128 rot = pAp->m_frame.m_loc.m_rot.m;
    const __m128 half = _mm_setr_ps(0.5f, 0.5f, 0.5f, 0.0f);
    switch (pAp->m_kind) {
    case 0: {
        Unk_Vec4 p(_mm_sub_ps(_mm_add_ps(pos, _mm_mul_ps(Unk_QuatXAxis(rot), half)),
                              _mm_mul_ps(Unk_QuatZAxis(rot), half)));
        return !pNav->sub_089f900(p);
    }
    case 1: {
        Unk_Vec4 p(_mm_sub_ps(_mm_sub_ps(pos, _mm_mul_ps(Unk_QuatXAxis(rot), half)),
                              _mm_mul_ps(Unk_QuatZAxis(rot), half)));
        return !pNav->sub_089f900(p);
    }
    case 2: {
        Unk_Vec4 p(_mm_add_ps(pos, _mm_mul_ps(Unk_QuatXAxis(rot), half)));
        return !pNav->sub_089f900(p);
    }
    case 3: {
        Unk_Vec4 p(_mm_sub_ps(pos, _mm_mul_ps(Unk_QuatXAxis(rot), half)));
        return !pNav->sub_089f900(p);
    }
    default:
        return false;
    }
}

// Seven empty functions without callers or data references.  UNRESOLVED: roles and parameters.
// @func 0x00c8130
void sub_00c8130() {}
// @func 0x00c8140
void sub_00c8140() {}
// @func 0x00c8150
void sub_00c8150() {}
// @func 0x00c8160
void sub_00c8160() {}
// @func 0x00c8170
void sub_00c8170() {}
// @func 0x00c8180
void sub_00c8180() {}
// @func 0x00c8190
void sub_00c8190() {}

// Checked downcasts by m_type (NULL-safe).  The two bodies of each pair are identical; which one
// is the const overload is INFERRED.
// @func 0x00c81a0
Unk_CoverActionPack* sub_00c81a0(Unk_ActionPack* pAp)
{
    Unk_CoverActionPack* pResult = NULL;
    if (pAp && pAp->m_type == Unk_ActionPack::kCoverActionPack)
        pResult = static_cast<Unk_CoverActionPack*>(pAp);
    return pResult;
}

// @func 0x00c81c0
const Unk_CoverActionPack* sub_00c81c0(const Unk_ActionPack* pAp)
{
    const Unk_CoverActionPack* pResult = NULL;
    if (pAp && pAp->m_type == Unk_ActionPack::kCoverActionPack)
        pResult = static_cast<const Unk_CoverActionPack*>(pAp);
    return pResult;
}

// Cinematic packs have no declared class: the result keeps the base type.
// @func 0x00c81e0
Unk_ActionPack* sub_00c81e0(Unk_ActionPack* pAp)
{
    Unk_ActionPack* pResult = NULL;
    if (pAp && pAp->m_type == Unk_ActionPack::kCinematicActionPack)
        pResult = pAp;
    return pResult;
}

// @func 0x00c8200
const Unk_ActionPack* sub_00c8200(const Unk_ActionPack* pAp)
{
    const Unk_ActionPack* pResult = NULL;
    if (pAp && pAp->m_type == Unk_ActionPack::kCinematicActionPack)
        pResult = pAp;
    return pResult;
}

// Looks the cover pack's poly up (y threshold 1.0, no level) and moves along the pack's forward
// (Z) axis from its position on that mesh; returns whether the move hit an edge (false when no
// poly was found).  The poly is stored through ppPoly in every case.
// @func 0x00c8220
bool sub_00c8220(Unk_CoverActionPack* pAp, Unk_Vec4* pPos, Unk_NavPoly** ppPoly)
{
    Unk_ApRegisterParams params;
    params.pLevel = NULL;
    params.m_bindSpawnerId = 0;
    params.m_yThreshold = 1.0f;
    Unk_NavMesh* pMesh = NULL;
    Unk_NavPoly* pPoly = NULL;

    bool hit = false;
    if (sub_08a3650(pAp, params, pPos, &pMesh, &pPoly) && pMesh && pPoly) {
        const __m128 zero = _mm_setzero_ps();
        Unk_NavMeshMove move;
        move.m_start = zero;
        move.m_move = zero;
        Unk_Vec4 posWs = sub_0899d50(pAp);
        Locator loc = pAp->m_frame.GetLocatorWs();
        const __m128 fwd = Unk_QuatZAxis(loc.m_rot.m);
        const __m128 meshRot = pMesh->m_locator.m_rot.m;
        move.m_start = _mm_sub_ps(UnkQ_InvRotate(meshRot, _mm_sub_ps(posWs.m, pMesh->m_locator.m_pos.m)),
                                  pMesh->m_50.m);
        move.m_move = UnkQ_InvRotate(meshRot, fwd);
        move.m_pStartPoly = pPoly;
        sub_089d1b0(pMesh, &move);
        hit = move.m_hit != 0;
    }
    if (ppPoly)
        *ppPoly = pPoly;
    return hit;
}

// Rebuilds a cover pack in place: a temporary pack of the given kind at locWs (frame's binding,
// constructor with the float) is probed with 0xc8220; when that hits, pAp is logged out of the
// action-pack manager (if registered), destroyed, constructed again with the same frame and info
// (constructor without the float), flagged as a pooled cover pack (+0xb4 bit 2), given a and b,
// and logged in again.  Returns pAp, or NULL when the probe did not hit.
// @func 0x00c8470
Unk_CoverActionPack* sub_00c8470(Unk_CoverActionPack* pAp, U32 kind, const BoundFrame& frame, const Locator& locWs,
                                 const Unk_Vec4& a, const Unk_Vec4& b, float f)
{
    Unk_CoverApInfo info;
    info.m_kind = kind;
    info.field_08 = 1.0f;
    info.field_00 = 0;
    info.field_04 = 0;
    BoundFrame apFrame(frame);
    apFrame.SetLocatorWs(locWs);
    Unk_CoverActionPack probe(apFrame, NULL, info, 0xffffffffu, f);

    Unk_CoverActionPack* pResult = NULL;
    if (sub_00c8220(&probe, NULL, NULL)) {
        if (pAp->m_mgrId != 0xffffffffu)
            sub_0896190(&g_167b580, pAp);
        pAp->~Unk_CoverActionPack();
        new (pAp) Unk_CoverActionPack(apFrame, NULL, info, 0xffffffffu);
        pAp->field_b4_2 = 1;
        sub_08a4530(pAp, a, b);
        sub_08960d0(&g_167b580, pAp);
        pResult = pAp;
    }
    return pResult;
}
