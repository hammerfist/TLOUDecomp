// t1ps4/src/game/ai/knowledge/target-appraiser.cpp (TU 250, 0x214b20..0x217d7e, 18 functions;
// 17 reconstructed here).  Reconstruction by o55-gkn-1.  Path from the assert strings ('pOwner'
// in Init, the three 'ComputeRatingFactors' count checks, 'pEntity' in RateTarget).
//
// The target appraiser of an NPC (0x38 bytes, allocated by the NPC set-up sub_00969d0 and
// stored at Npc +0xf48).  It holds the owner handle, the guid of the chosen target entity
// and the targets named by script (npc-shoot-and-kill-target, npc-prefer-target,
// npc-nonprefer-target), and a settings record from the DC map at LookupPointer(0x5bfca00e)
// (key: the spawn info's id, else the archetype's, else the NPC's vf_c10).
//
// sub_0214fa0 rates every known entity that passes the filters (RateTarget, from the factors
// of ComputeRatingFactors) and returns the best one's guid; an entity with flag 0x08000000
// wins outright.  ComputeRatingFactors counts the potential targets (ailib
// s_pAiPotentialTargets) that target the same contact and are closer to it, the friendly ones
// within the settings radius, and a normalised distance; with the debug switch g_1586a80 it
// recounts over the NPC manager and asserts that both counts agree.
//
// Names with image evidence: Init, ComputeRatingFactors, RateTarget (assert function names);
// Self (target-appraiser.h assert function name, out-of-line copy); m_pSpawnInfo /
// GetSpawnInfo (npc.h assert), m_pInfo / GetInfo (archetype.h assert), s_pAiPotentialTargets /
// Get (potential-targets.h assert).  The class name Unk_TargetAppraiser is a placeholder
// (the file name is the only evidence).
//
// Not reconstructed: RateTarget (0x215f80, 6536 bytes; not claimed by this agent).
#include <stddef.h>
#include <stdint.h>
#include <float.h>

#include "unk/assert.h"
#include "unk/process.h"       // Process, Unk_ProcessFromHandle, Unk_ProcessSpawnInfo, sub_0a73e90, sub_0a75a60
#include "unk/game-object.h"   // Character, g_1645f10, sub_07e0050, sub_0acf4e0, sub_0062a70
#include "unk/bound-frame.h"   // BoundFrame::GetLocatorWs, Locator
#include "unk/simd-vec.h"
#include "unk/script.h"        // LookupPointer, sub_0bc4820, Unk_DcMap
#include "unk/startup.h"       // g_156a488
#include "unk/ailib.h"         // g_161f5c0, Unk_PotentialTarget, Unk_AiProcessHandle
#include "unk/game-ai.h"

#define TARGET_APPRAISER_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/knowledge/target-appraiser.cpp"
#define TARGET_APPRAISER_H    ".\\game/ai/knowledge/target-appraiser.h"
#define NPC_H                 ".\\game/ai/agent/npc.h"
#define ARCHETYPE_H           ".\\game/ai/skill/archetype.h"
#define POTENTIAL_TARGETS_H   "../../shared/src\\ailib/util/potential-targets.h"

#define UNK_VCALL(R, obj, off, ...) \
    ((R(*)(void*, ##__VA_ARGS__))((*(void***)(obj))[(off) / 8]))

static const StringId32 kTargetAppraiserSettings = 0x5bfca00e;   // [V] DC symbol of the settings table
static const StringId32 kSpawnKey26b33bd2        = 0x26b33bd2;   // [V] bool spawn property -> +0x30

// DC settings record (value of the map below). [V offsets]
struct Unk_TaSettings
{
    U8    pad_00[0x5c];
    float m_radius;            // +0x5c [V] friend / relative radius (compared squared)
};

// DC object at LookupPointer(0x5bfca00e). [V 0x214cee]
struct Unk_TaSettingsTable
{
    U8               pad_00[0x18];
    const Unk_DcMap* m_map;    // +0x18 [V] id -> Unk_TaSettings*
};

// NPC spawn info as read here (npc-spawn-info.cpp keeps its own file-local layout). [V]
struct Unk_TaNpcSpawnInfo
{
    U8         pad_00[0x24];
    StringId32 field_24;       // +0x24 [V] first settings key
    U8         pad_28[0x1c];
    U32        field_44;       // +0x44 [V] -> appraiser +0x18
};

struct Unk_TaArchetypeInfo
{
    U8         pad_00[0xa8];
    StringId32 field_a8;       // +0xa8 [V] second settings key
};

class Unk_TargetAppraiser;

// File-local view of the NPC (npc.cpp not reconstructed). [V offsets]
struct Unk_TaNpc
{
    U8                         pad_0000[0xec8];
    const Unk_TaNpcSpawnInfo*  m_pSpawnInfo;        // +0xec8 [N 'm_pSpawnInfo']
    U8                         pad_0ed0[0xf48 - 0xed0];
    Unk_TargetAppraiser*       m_pTargetAppraiser;  // +0xf48 [V] set by sub_00969d0
    U8                         pad_0f50[0x1040 - 0xf50];
    const Unk_TaArchetypeInfo* m_pInfo;             // +0x1040 [N 'm_pInfo'] (archetype)

    // npc.h GetSpawnInfo (assert line 0x300), inlined.
    const Unk_TaNpcSpawnInfo* GetSpawnInfo() const
    {
        RECON_ASSERT(m_pSpawnInfo, "m_pSpawnInfo", NPC_H, "GetSpawnInfo", 0x300);
        return m_pSpawnInfo;
    }
    // archetype.h GetInfo (assert line 0x24), inlined.
    const Unk_TaArchetypeInfo* GetInfo() const
    {
        RECON_ASSERT(m_pInfo, "m_pInfo", ARCHETYPE_H, "GetInfo", 0x24);
        return m_pInfo;
    }
};
static inline Unk_TaNpc* Unk_TaNpcOf(Process* p) { return (Unk_TaNpc*)p; }

// potential-targets.h Get (assert line 0x17), inlined.
static inline Unk_PotentialTargets* Unk_TaPotentialTargets()
{
    RECON_ASSERT(g_161f5c0, "s_pAiPotentialTargets", POTENTIAL_TARGETS_H, "Get", 0x17);
    return g_161f5c0;
}

// Entity members read here (entity.cpp, TU 248). [V]
static inline Unk_AiEntity* Unk_TaEntityNext(const Unk_AiEntity* e) { return *(Unk_AiEntity* const*)e; }  // +0x00
static inline U32 Unk_TaEntityGuid(const Unk_AiEntity* e) { return *(const U32*)((const U8*)e + 0x20); }   // +0x20
static inline Process* Unk_TaEntityProcess(const Unk_AiEntity* e)                                         // +0x38
{
    return Unk_ProcessFromHandle(e->field_38.m_pRec, e->field_38.m_id);
}

// |posWs(b) - posWs(a)|^2 <= radius^2, the radius read after both locators.
static inline bool Unk_TaWithinRadius(Character* a, Character* b, const Unk_TaSettings* pSettings)
{
    __m128 pa = a->m_boundFrame.GetLocatorWs().m_pos.m;
    __m128 pb = b->m_boundFrame.GetLocatorWs().m_pos.m;
    __m128 d = _mm_sub_ps(pb, pa);
    float distSq = _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(d, d)));
    return !(distSq > pSettings->m_radius * pSettings->m_radius);
}

// Distance from a to b as a splatted vector (0 below FLT_MIN squared).
static inline __m128 Unk_TaDistance(__m128 a, __m128 b)
{
    __m128 d = _mm_sub_ps(a, b);
    return UnkV_SafeSqrt(UnkV_Dot3(d, d));
}

// Z axis of a rotation quaternion (x, y, z, w); w lane = 2(yz - wx).  Same sequence as
// npc-accuracy.cpp's Unk_QuatLocalZ.
static inline __m128 Unk_TaQuatLocalZ(__m128 q)
{
    __m128 x = UnkV_Splat0(q), z = UnkV_Splat2(q), y = UnkV_Splat1(q), w = UnkV_Splat3(q);
    __m128 qq = _mm_mul_ps(q, q);
    __m128 a = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    __m128 c = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    __m128 b = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat0(qq), UnkV_Splat1(qq)));
    __m128 fwd = _mm_unpackhi_ps(_mm_unpackhi_ps(a, b), c);
    return _mm_add_ps(_mm_add_ps(fwd, fwd), _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
}

// 0x38 bytes (operator new(0x38) in sub_00969d0). [V]
class Unk_TargetAppraiser
{
public:
    void       Init(Unk_ProcessSpawnInfo* pSpawn, Character* pOwner);
    void       sub_0214c90();
    void       sub_0214cc0(StringId32 key);
    void       sub_0214da0();
    Character* Self();
    U32        sub_0214fa0();
    Unk_AiEntity* sub_02151b0();
    void       sub_02151f0();
    void       sub_0215200();
    void       sub_0215210(Process* p);
    void       sub_0215230(Process* p);
    void       sub_0215250(Process* p);
    void       ComputeRatingFactors(Character* pSelf, const Unk_TaSettings* pSettings, Unk_AiEntity* pEntity,
                                    float* pNumTargeting, float* pDistFactor, float* pFlag);
    // 0x215f80, not reconstructed.  The rating is lane 0 of the result; the last argument is a
    // debug text buffer (sub_01e2580 prints '+ %0.3f (knocked down)' and others into it) [I].
    Unk_Vec4   RateTarget(Unk_AiEntity* pEntity, const Unk_TaSettings* pSettings, float distFactor,
                          float numTargeting, float flag, void* pDebugText);
    bool       sub_02179e0(Character* pOther);
    bool       sub_0217ad0();
    bool       sub_0217c90(Character* pOther);

    Unk_AiProcessHandle   m_hOwner;          // +0x00 [V] the NPC
    U32                   m_targetGuid;      // +0x10 [V] guid of the chosen entity (0 none)
    StringId32            m_shootTarget;     // +0x14 [V] user id; npc-shoot-and-kill-target [I]
    StringId32            m_preferTarget;    // +0x18 [V] user id; npc-prefer-target [I]
    StringId32            m_nonPreferTarget; // +0x1c [V] user id; npc-nonprefer-target [I]
    StringId32            m_settingsKey;     // +0x20 [V] key of m_pSettings
    I32                   m_frame;           // +0x24 [V] clock frame of the last target change
    const Unk_TaSettings* m_pSettings;       // +0x28 [V]
    char                  field_30;          // +0x30 [V] spawn property 0x26b33bd2 (stored unconverted)
    U8                    pad_31[7];
};

// @func 0x00214b20
void Unk_TargetAppraiser::Init(Unk_ProcessSpawnInfo* pSpawn, Character* pOwner)
{
    sub_0214c90();
    RECON_ASSERT(pOwner, "pOwner", TARGET_APPRAISER_FILE, "Init", 0x37);
    m_hOwner = Unk_AiProcessHandle(pOwner);
    sub_0214cc0(Unk_TaNpcOf(pOwner)->GetSpawnInfo()->field_24);
    char def = 0;
    field_30 = pSpawn->vf_08(kSpawnKey26b33bd2, &def);
    m_preferTarget = Unk_TaNpcOf(pOwner)->GetSpawnInfo()->field_44;
    m_shootTarget = 0;
}

// @func 0x00214c90
// Reset (no callers; inlined at the top of Init).
void Unk_TargetAppraiser::sub_0214c90()
{
    m_hOwner.m_pRec = NULL;
    m_hOwner.m_id = 0;
    m_targetGuid = 0;
    m_frame = 0;
    m_pSettings = NULL;
}

// @func 0x00214cc0
// Settings record for key, else for the archetype's id, else for the NPC's vf_c10 id.
void Unk_TargetAppraiser::sub_0214cc0(StringId32 key)
{
    const Unk_TaSettingsTable* pTable = (const Unk_TaSettingsTable*)LookupPointer(kTargetAppraiserSettings);
    if (pTable == NULL)
        return;
    Character* pSelf = Self();
    const Unk_TaSettings* pSettings = (const Unk_TaSettings*)sub_0bc4820(pTable->m_map, key);
    if (key == 0 || pSettings == NULL) {
        key = Unk_TaNpcOf(pSelf)->GetInfo()->field_a8;
        pSettings = (const Unk_TaSettings*)sub_0bc4820(pTable->m_map, key);
    }
    if (key == 0 || pSettings == NULL) {
        key = UNK_VCALL(StringId32, pSelf, 0xc10)(pSelf);
        pSettings = (const Unk_TaSettings*)sub_0bc4820(pTable->m_map, key);
    }
    if (pSettings) {
        m_pSettings = pSettings;
        m_settingsKey = key;
    }
}

// @func 0x00214da0
// Re-choose the target unless the NPC has one and the NPC manager's once-flag (sub_00c9f30)
// is spent; on a change notify the NPC (vf_cd8(old, new)) and stamp the frame.
void Unk_TargetAppraiser::sub_0214da0()
{
    Character* pSelf = Self();
    {
        Unk_NpcManagerAccessB access;
        if (!sub_00c9f30(access.m_pMgr) && sub_009c740(pSelf) != NULL)
            return;
    }
    U32 oldGuid = m_targetGuid;
    U32 newGuid = sub_0214fa0();
    m_targetGuid = newGuid;
    if (oldGuid == newGuid)
        return;
    Unk_AiEntity* pOld = oldGuid ? GetEntityByGuid(Unk_NpcKnowledge(pSelf), oldGuid) : NULL;
    UNK_VCALL(void, pSelf, 0xcd8, Unk_AiEntity*, Unk_AiEntity*)(pSelf, pOld, sub_02151b0());
    m_frame = pSelf->field_b0->m_frame;
}

// @func 0x00214ef0
// target-appraiser.h Self (assert line 0x42): the owner NPC.
Character* Unk_TargetAppraiser::Self()
{
    Character* pSelf = static_cast<Character*>(m_hOwner.ToProcess());
    RECON_ASSERT(pSelf, "pSelf", TARGET_APPRAISER_H, "Self", 0x42);
    return pSelf;
}

// @func 0x00214fa0
// Guid of the best-rated entity (0 without settings or candidates); an entity with flag
// 0x08000000 is returned first.
U32 Unk_TargetAppraiser::sub_0214fa0()
{
    Character* pSelf = Self();
    const Unk_TaSettings* pSettings = m_pSettings;
    if (pSettings == NULL) {
        sub_0acf4e0(sub_07e0050(pSelf));   // UNRESOLVED: result unused
        return 0;
    }
    void* pKnow = Unk_NpcKnowledge(pSelf);
    sub_021ce40(pKnow);                    // UNRESOLVED: result unused
    Unk_AiEntity* pEntity = sub_021ac60(pKnow);
    Unk_AiEntity* pEnd = sub_021ac70(pKnow);
    U32 bestGuid = 0;
    float bestRating = -FLT_MAX;
    for (; pEntity != pEnd; pEntity = Unk_TaEntityNext(pEntity)) {
        Process* p = pEntity ? Unk_TaEntityProcess(pEntity) : NULL;
        if (p == NULL)
            continue;
        if (sub_020c870(pEntity) != 3)
            continue;
        if (!(Unk_AiEntityFlags(pEntity) & 0x100))
            continue;
        float numTargeting = 0.0f;
        float distFactor = 0.0f;
        float flag = 0.0f;
        ComputeRatingFactors(pSelf, pSettings, pEntity, &numTargeting, &distFactor, &flag);
        Unk_Vec4 rating = RateTarget(pEntity, pSettings, distFactor, numTargeting, flag, NULL);
        float r = _mm_cvtss_f32(rating.m);
        if (r > bestRating) {
            bestRating = r;
            bestGuid = Unk_TaEntityGuid(pEntity);
            sub_020b3c0(pEntity, -1);      // UNRESOLVED: result unused
        }
    }
    for (pEntity = sub_021ac60(pKnow); pEntity != pEnd; pEntity = Unk_TaEntityNext(pEntity)) {
        if (Unk_AiEntityFlags(pEntity) & 0x08000000)
            return Unk_TaEntityGuid(pEntity);
    }
    return bestGuid;
}

// @func 0x002151b0
// The chosen target entity, or NULL.
Unk_AiEntity* Unk_TargetAppraiser::sub_02151b0()
{
    if (m_targetGuid == 0)
        return NULL;
    return GetEntityByGuid(Unk_NpcKnowledge(Self()), m_targetGuid);
}

// @func 0x002151f0
// Reload the settings record for the current key.
void Unk_TargetAppraiser::sub_02151f0()
{
    sub_0214cc0(m_settingsKey);
}

// @func 0x00215200
// Empty (no callers).  UNRESOLVED: parameters.
void Unk_TargetAppraiser::sub_0215200()
{
}

// @func 0x00215210
// Caller $script::npc-shoot-and-kill-target.
void Unk_TargetAppraiser::sub_0215210(Process* p)
{
    m_shootTarget = p ? p->field_a8 : 0;
}

// @func 0x00215230
// Caller $script::npc-prefer-target; clears the non-preferred target when it is the same.
void Unk_TargetAppraiser::sub_0215230(Process* p)
{
    m_preferTarget = p ? p->field_a8 : 0;
    if (m_preferTarget == m_nonPreferTarget)
        m_nonPreferTarget = 0;
}

// @func 0x00215250
// Caller $script::npc-nonprefer-target; clears the preferred target when it is the same.
void Unk_TargetAppraiser::sub_0215250(Process* p)
{
    m_nonPreferTarget = p ? p->field_a8 : 0;
    if (m_preferTarget == m_nonPreferTarget)
        m_preferTarget = 0;
}

// @func 0x00215270
// *pNumTargeting: potential targets that target the same contact and are closer to it than
// this NPC (or, with debug byte g_15761d0[0x76], those of them that are friendly and within the
// settings radius).  *pFlag: 1 when one of the closer ones has faction 4 and g_156a488's
// vf_50 answers.  *pDistFactor (only written when there are near friends): 1 - this NPC's
// distance to the contact normalised to the [min, max] distance of the near friends.
void Unk_TargetAppraiser::ComputeRatingFactors(Character* pSelf, const Unk_TaSettings* pSettings,
                                               Unk_AiEntity* pEntity, float* pNumTargeting,
                                               float* pDistFactor, float* pFlag)
{
    Unk_Vec4 entityPos = sub_020cc60(pEntity);
    Unk_Vec4 contactPos = sub_020b6c0(pEntity, entityPos);
    __m128 selfPos = pSelf->m_boundFrame.GetLocatorWs().m_pos.m;
    Unk_AiProcessHandle hContact(Unk_TaEntityProcess(pEntity));
    float radius = pSettings ? pSettings->m_radius : 0.0f;

    U32 numNearNpcs = 0;
    U32 numTargetingThisContact = 0;
    U32 numRelativesTargetingThisContact = 0;
    bool flag = false;
    __m128 minDist = _mm_set1_ps(FLT_MAX);
    __m128 maxDist = _mm_set1_ps(-1.0f);

    U32 numTargets = Unk_TaPotentialTargets()->m_numTargets;
    if (numTargets != 0) {
        __m128 selfDist = Unk_TaDistance(contactPos.m, selfPos);
        __m128 r = _mm_set1_ps(radius);
        __m128 radiusSq = _mm_mul_ps(r, r);
        U32 selfId = pSelf->field_8c;
        U8 selfFaction = pSelf->field_178;
        for (U32 i = 0; i < numTargets; i++) {
            const Unk_PotentialTarget& t = Unk_TaPotentialTargets()->m_pTargets[i];
            if ((t.m_flags & 0x13) != 0x11)
                continue;
            if (t.m_processId == selfId)
                continue;
            __m128 targetPos = t.m_sphere.Get();
            __m128 dist = Unk_TaDistance(contactPos.m, targetPos);
            U32 targeting = 0;
            if (t.m_hTarget == hContact && UnkV_AllTrue(_mm_cmplt_ps(dist, selfDist))) {
                numTargetingThisContact++;
                targeting = 1;
                if (UNK_VCALL(bool, g_156a488, 0x50)(g_156a488) && t.m_faction == sub_0062a70())
                    flag = true;
            }
            if (g_1645f10.sub_07ce520(selfFaction, t.m_faction)) {
                __m128 d = _mm_sub_ps(targetPos, selfPos);
                if (UnkV_AllTrue(_mm_cmple_ps(UnkV_Dot3(d, d), radiusSq))) {
                    numRelativesTargetingThisContact += targeting;
                    maxDist = _mm_max_ps(maxDist, dist);
                    numNearNpcs++;
                    minDist = _mm_min_ps(minDist, dist);
                }
            }
        }
    }
    *pFlag = flag ? 1.0f : 0.0f;

    if (g_1586a80) {
        Unk_NpcManagerAccess access;
        U32 numNpc = access.m_pMgr->m_numNpc;
        U32 numNearNpcs2 = 0;
        U32 numTargetingThisContact2 = 0;
        U32 numRelativesTargetingThisContact2 = 0;
        for (U32 i = 0; i < numNpc; i++) {
            Character* pNpc = static_cast<Character*>(sub_00c9250(access.m_pMgr, i));
            if (pNpc == pSelf)
                continue;
            Unk_AiEntity* pTarget = sub_009c740(pNpc);
            if (pTarget)
                numTargetingThisContact2 += Unk_TaEntityProcess(pTarget) == Unk_TaEntityProcess(pEntity);
            if (!sub_02179e0(pNpc))
                continue;
            __m128 dist = Unk_TaDistance(contactPos.m, pNpc->m_boundFrame.GetLocatorWs().m_pos.m);
            numNearNpcs2++;
            maxDist = _mm_max_ps(maxDist, dist);
            minDist = _mm_min_ps(minDist, dist);
            if (pTarget)
                numRelativesTargetingThisContact2 += Unk_TaEntityProcess(pTarget) == Unk_TaEntityProcess(pEntity);
        }
        RECON_ASSERT(numNearNpcs2 == numNearNpcs, "numNearNpcs2 == numNearNpcs",
                     TARGET_APPRAISER_FILE, "ComputeRatingFactors", 0x357);
        RECON_ASSERT(numTargetingThisContact2 == numTargetingThisContact,
                     "numTargetingThisContact2 == numTargetingThisContact",
                     TARGET_APPRAISER_FILE, "ComputeRatingFactors", 0x358);
        RECON_ASSERT(numRelativesTargetingThisContact2 == numRelativesTargetingThisContact,
                     "numRelativesTargetingThisContact2 == numRelativesTargetingThisContact",
                     TARGET_APPRAISER_FILE, "ComputeRatingFactors", 0x359);
    }

    U32 count = g_15761d0[0x76] ? numRelativesTargetingThisContact : numTargetingThisContact;
    *pNumTargeting = (float)count;
    __m128 pos = pSelf->m_boundFrame.GetLocatorWs().m_pos.m;
    if (numNearNpcs != 0) {
        __m128 dist = Unk_TaDistance(contactPos.m, pos);
        __m128 range = _mm_sub_ps(maxDist, minDist);
        float minD = _mm_cvtss_f32(minDist);
        if (_mm_cvtss_f32(range) > 0.0f) {
            float t = _mm_cvtss_f32(_mm_sub_ps(UnkV_Splat0(dist), minDist)) *
                      _mm_cvtss_f32(UnkV_RecipNR(UnkV_Splat0(range)));
            float clamped = (0.0f <= t) ? t : 0.0f;
            *pDistFactor = (t <= 1.0f) ? 1.0f - clamped : 0.0f;
        } else if (_mm_cvtss_f32(dist) > minD) {
            *pDistFactor = 0.0f;
        } else {
            *pDistFactor = 1.0f;
        }
    }
}

// @func 0x00217910
// The player's forward direction (Z axis of its world rotation); field_590 when bit 0 of
// field_578 is set; (1, 0, 0, 0) without a player.  No callers in the code.
Unk_Vec4 sub_0217910()
{
    Character* pPlayer = GetPlayer(0);
    if (pPlayer == NULL)
        return Unk_Vec4(_mm_set_ss(1.0f));
    if (pPlayer->field_578 & 1)
        return pPlayer->field_590;
    return Unk_Vec4(Unk_TaQuatLocalZ(pPlayer->m_boundFrame.GetLocatorWs().m_rot.m));
}

// @func 0x002179e0
// pOther is another live NPC friendly to this one within this appraiser's radius.
bool Unk_TargetAppraiser::sub_02179e0(Character* pOther)
{
    Character* pSelf = Self();
    if (pSelf == pOther || pOther == NULL)
        return false;
    const Unk_TaSettings* pSettings = m_pSettings;
    if (pSettings == NULL)
        return false;
    if (!g_1645f10.sub_07ce520(pSelf->field_178, pOther->field_178))
        return false;
    if (UNK_VCALL(bool, pOther, 0x6c0)(pOther))
        return false;
    return Unk_TaWithinRadius(pSelf, pOther, pSettings);
}

// @func 0x00217ad0
// Debug filter: no settings, or debug faction g_15761d0[0x70] not this NPC's -> false; no
// debug-selected process (or this NPC) -> true; else the selected NPC must have settings and
// either be a near friend (g_15761d0[0x74]) or share the settings key (g_15761d0[0x75]).
bool Unk_TargetAppraiser::sub_0217ad0()
{
    Character* pSelf = Self();
    if (m_pSettings == NULL)
        return false;
    if (g_1645f10.sub_07ce750(g_15761d0[0x70]) && g_15761d0[0x70] != pSelf->field_178)
        return false;
    Process* pSel = sub_0a75a60(sub_0a73e90());
    if (pSel == NULL || pSel == pSelf)
        return true;
    if (!Unk_TypeRecordIsA(pSel->field_38, g_156feb0))
        return false;
    Unk_TargetAppraiser* pOther = Unk_TaNpcOf(pSel)->m_pTargetAppraiser;
    if (pOther == NULL || pOther->m_pSettings == NULL)
        return false;
    if (g_15761d0[0x74])
        return sub_0217c90(static_cast<Character*>(pSel));
    if (g_15761d0[0x75] && pOther->m_settingsKey == m_settingsKey)
        return true;
    return false;
}

// @func 0x00217c90
// pOther is a live NPC friendly to this one within pOther's own appraiser radius.
bool Unk_TargetAppraiser::sub_0217c90(Character* pOther)
{
    Character* pSelf = Self();
    if (pOther == NULL)
        return false;
    Unk_TargetAppraiser* pOtherTa = Unk_TaNpcOf(pOther)->m_pTargetAppraiser;
    if (pOtherTa == NULL || pSelf == pOther)
        return false;
    const Unk_TaSettings* pSettings = pOtherTa->m_pSettings;
    if (pSettings == NULL)
        return false;
    if (!g_1645f10.sub_07ce520(pSelf->field_178, pOther->field_178))
        return false;
    if (UNK_VCALL(bool, pOther, 0x6c0)(pOther))
        return false;
    return Unk_TaWithinRadius(pSelf, pOther, pSettings);
}
