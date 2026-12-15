// t1ps4/src/game/ai/component/noise.cpp (TU 227, 0x1d02c0..0x1d1b21, 17 functions).
// Reconstruction by o55-gaic-1.  Path from the assert strings ('pKnow', 'pRayCastJob').
//
// Noises heard by NPCs.  A noise is queued in the NPC manager (sub_01d0bb0 -> sub_00d5780,
// npc-manager.cpp) as a 0x60-byte record (Unk_Noise); each frame the manager copies the
// queue, prepares every record (sub_01d0380), offers it to every NPC (sub_01d0520) with
// the NPC's own settings when its archetype overrides them (sub_01d02c0), and destroys it
// (sub_01d0ba0, empty).  An NPC that hears a noise receives a stimulus record
// (Unk_AiNoiseEvent, unk/game-ai.h) through its knowledge (sub_021d810).
//
// Noise settings are DC records looked up by noise id in the map 0xbe18e5bc (or in the map
// named by the archetype info +0x88).  The audible range (+0x04) is scaled by the NPC
// (vf_cf0, vf_cf8) and the record's own scale; the intensity is 1 - distance / range.
//
// A second object (Unk_NoiseRays, embedded in the NPC: set up by sub_00969d0, reset by
// OnKillProcess) adds two rays per heard noise entity to the NPC's raycast job:
// GetRayCount / SetupRaycastJob / ProcessRaycastJobResults (assert function names).
//
// sub_01d18a0 (a callback installed by GameInitInternal) drops a noise when one of the
// last four lies within 2 m and 10 s, else records it and queues it.
//
// Names with image evidence: GetRayCount, SetupRaycastJob, ProcessRaycastJobResults
// (assert function names); pKnow, pRayCastJob (assert expressions); m_pInfo / GetInfo
// (archetype.h assert, inlined).  Class names (Unk_Noise, Unk_NoiseSettings,
// Unk_NoiseRays) are placeholders.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/game-object.h"   // NdGameObject, Character
#include "unk/bound-frame.h"   // BoundFrame, Locator, UnkQ_Rotate / UnkQ_InvRotate
#include "unk/simd-vec.h"
#include "unk/script.h"        // LookupPointerOrDefault, sub_0bc4820, Unk_DcMap
#include "unk/ndlib-util.h"    // StringToStringId
#include "unk/gamelib-script.h"   // sub_0bebb00
#include "unk/startup.h"       // g_156a480, g_156a488
#include "unk/sfx-process.h"   // g_1622210, sub_07232f0
#include "unk/ndphys.h"        // Unk_CastJob, sub_0935fd0, sub_0936310, sub_0936800
#include "unk/game-ai.h"

#define NOISE_FILE  "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/component/noise.cpp"
#define ARCHETYPE_H ".\\game/ai/skill/archetype.h"

#define UNK_VCALL(R, obj, off, ...) \
    ((R(*)(void*, ##__VA_ARGS__))((*(void***)(obj))[(off) / 8]))

static const StringId32 kNoiseSettingsMap = 0xbe18e5bc;   // [V] default settings map id

// DC noise settings record. [V offsets in 0x1d0520 / 0x1d1560]
struct Unk_NoiseSettings
{
    StringId32 m_id;           // +0x00 [V] compared with 0x30e208bf
    float      m_range;        // +0x04 [V] audible range
    float      m_maxHeight;    // +0x08 [V] used when m_heightMode == 1
    I32        m_heightMode;   // +0x0c [V]
    I32        m_kind;         // +0x10 [V] 0, 9, 0xb, bit set 0x203 tested
    U32        field_14[3];    // +0x14 [V] copied with +0x10 into the stimulus
    U8         field_20;       // +0x20 [V] tested before sub_0428eb0
    U8         m_fixedRange;   // +0x21 [V] range not scaled by the NPC
    U8         field_22;       // +0x22 [V] copied into the stimulus
};

// Noise record queued in the NPC manager (0x60 bytes, array of them in sub_00ce070). [V]
struct Unk_Noise
{
    StringId32               m_id;          // +0x00 [V] settings id
    U32                      pad_04[3];
    Unk_Vec4                 m_pos;         // +0x10 [V]
    Unk_ProcessHandle        field_20;      // +0x20 [V] required process
    Unk_ProcessHandle        field_30;      // +0x30 [V] optional process
    U8                       field_40;      // +0x40 [V] flag (whole byte tested)
    U8                       pad_41[3];
    float                    field_44;      // +0x44 [V] scale
    const Unk_NoiseSettings* m_pSettings;   // +0x48 [V]
    U8                       m_valid;       // +0x50 [V] (whole byte tested)
    U8                       m_numHeard;    // +0x51 [V] NPCs that received it
    U8                       pad_52[0xe];

    void sub_01d0380();
    void sub_01d0520(Character* pNpc, const Unk_NoiseSettings* pSettings);
    void sub_01d0ba0();
};

// Node of the knowledge's entity list as read here (layout of the nodes UNRESOLVED;
// file-local view). [V offsets]
struct Unk_AiEntityNode
{
    void*             m_vtbl;     // +0x00 [V] slots +0x18 / +0x20 return the stimulus object
    Unk_AiEntityNode* m_pNext;    // +0x08 [V]
    U8                pad_10[0x94];
    I32               m_rayA;     // +0xa4 [V] job index of the first ray, -1 when none
    I32               m_rayB;     // +0xa8 [V] job index of the second ray
    I32               m_rayState; // +0xac [V] 0 pending, 1 too close, 1..3 from the hits
};

// The stimulus object of an entity (slot 0 returns its type id; +0x10 a local position). [V]
struct Unk_AiStimulus
{
    void*    m_vtbl;    // +0x00
    U8       pad_08[8];
    Unk_Vec4 m_posLs;   // +0x10 [V] position in the owner's parent space
};
static const StringId32 kNoiseStimulusType = 0x438e9ef3;   // [V]

// Per-NPC ray helper (0x18 bytes [I]). [V 0x1d0e20]
struct Unk_NoiseRays
{
    Unk_ProcessHandle m_owner;      // +0x00 [V]
    U8                m_disabled;   // +0x10 [V] (whole byte or-ed with g_15761d0[2])

    bool sub_01d0e20(Process* pOwner);
    void sub_01d0e50();
    I32  GetRayCount();
    I32  SetupRaycastJob(Unk_CastJob* pRayCastJob, I32 index);
    void ProcessRaycastJobResults(Unk_CastJob* pRayCastJob);
};

// The archetype info's settings map id (archetype.h GetInfo, inlined with its assert).
static inline StringId32 Unk_ArchetypeNoiseMap(Character* pNpc)
{
    void* pInfo = *(void**)((U8*)pNpc + 0x1040);
    RECON_ASSERT(pInfo, "m_pInfo", ARCHETYPE_H, "GetInfo", 0x24);
    pInfo = *(void**)((U8*)pNpc + 0x1040);
    return *(StringId32*)((U8*)pInfo + 0x88);
}

static inline Unk_Vec4 Unk_NpcPosition(Character* pNpc)
{
    // Slot 0x7f0 returns a vector through sret: rdi = result, rsi = this. [V 0x1d0563]
    typedef void (*PosFn)(Unk_Vec4* pOut, void* pThis);
    Unk_Vec4 pos;
    ((PosFn)(*(void***)pNpc)[0x7f0 / 8])(&pos, pNpc);
    return pos;
}

// Intensity (0..1) of a noise at pNoisePos for the NPC; inlined twice in sub_01d0520 and
// once in sub_01d1560.  Returns the offset to the NPC through pDelta.
static inline float Unk_NoiseIntensity(Character* pNpc, const Unk_NoiseSettings* pSettings,
                                       const Unk_Vec4& noisePos, I32 arg, float scale, __m128* pDelta)
{
    __m128 d = _mm_sub_ps(Unk_NpcPosition(pNpc).m, noisePos.m);
    *pDelta = d;
    if (pSettings->m_heightMode == 1) {
        // INFERRED: a three-way compare whose -1 result is dead (seta / cmovbe / cmova).
        float dy = _mm_cvtss_f32(_mm_movehdup_ps(d));
        if (dy > pSettings->m_maxHeight)
            return 0.0f;
    }
    float range = pSettings->m_range;
    if (!pSettings->m_fixedRange)
        range = range * (UNK_VCALL(float, pNpc, 0xcf0, I32)(pNpc, arg) * scale);
    if (UNK_VCALL(bool, g_156a488, 0x50)(g_156a488) && pSettings->m_kind == 0)
        range = range * UNK_VCALL(float, pNpc, 0xcf8)(pNpc);
    if (pSettings->m_id == 0x30e208bf && sub_0649970() == 3 &&
        !sub_0bebb00(pNpc->field_38, 0x72294e11)) {
        range = GetCombatParams(pNpc)->field_17 ? 10.0f : 5.0f;
    } else if (!(range > 0.0f)) {
        return 0.0f;
    }
    float dist = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d, d)));
    float f = (range - dist) / range;
    return f < 0.0f ? 0.0f : f;   // vmaxss(0, f)
}

// ===========================================================================

// Settings record of a noise id for an NPC: from the map named by its archetype info
// (+0x88), or the default map without an NPC.  NULL when the archetype names no map
// (0 or the default id itself) or the id is not in it.  Caller sub_00ce070.
static inline const Unk_NoiseSettings* Unk_NpcNoiseSettings(StringId32 noiseId, Character* pNpc)
{
    StringId32 mapId = kNoiseSettingsMap;
    if (pNpc != NULL) {
        mapId = Unk_ArchetypeNoiseMap(pNpc);
        if (mapId == kNoiseSettingsMap || mapId == 0)
            return NULL;
    }
    const Unk_DcMap* pMap = (const Unk_DcMap*)LookupPointerOrDefault(mapId, NULL);
    if (pMap == NULL)
        return NULL;
    return (const Unk_NoiseSettings*)sub_0bc4820(pMap, noiseId);
}
// @func 0x001d02c0
// Out-of-line copy of the lookup above (inlined into sub_01d1560).
const Unk_NoiseSettings* sub_01d02c0(StringId32 noiseId, Character* pNpc)
{
    return Unk_NpcNoiseSettings(noiseId, pNpc);
}

// @func 0x001d0360
// Empty; no callers or table references found.  Arguments UNRESOLVED.
void sub_01d0360()
{
}

// @func 0x001d0370
// Empty; no callers or table references found.  Arguments UNRESOLVED.
void sub_01d0370()
{
}

// @func 0x001d0380
// Prepares a queued noise: looks its settings up in the default map, then (when the
// required process field_20 still exists) reports it to sub_0428eb0 (net) if field_40 and
// settings +0x20 are set, and marks it valid unless that process has flag 0x2 in +0x144.
// Caller sub_00ce070.
void Unk_Noise::sub_01d0380()
{
    StringId32 id = m_id;
    const Unk_DcMap* pMap = (const Unk_DcMap*)LookupPointerOrDefault(kNoiseSettingsMap, NULL);
    if (pMap == NULL) {
        m_pSettings = NULL;
        m_valid = 0;
        return;
    }
    m_pSettings = (const Unk_NoiseSettings*)sub_0bc4820(pMap, id);
    m_valid = 0;
    if (m_pSettings == NULL)
        return;

    Process* pOther = Unk_ProcessFromHandle(field_30.m_pRec, field_30.m_id);
    NdGameObject* pSource = (NdGameObject*)Unk_ProcessFromHandle(field_20.m_pRec, field_20.m_id);
    if (pSource == NULL)
        return;
    if (field_40 && m_pSettings->field_20)
        sub_0428eb0(m_id, &m_pos, pSource, pOther, field_44);
    if (!(pSource->field_144 & 2)) {
        m_valid = 1;
        m_numHeard = 0;
    }
}

// @func 0x001d0520
// Offers a valid noise to one NPC.  Nothing when it is inaudible (intensity 0), or when the
// two are friends (faction table) unless the kind is 0xb.  The position is the source
// character's locator unless the kind is 0, 1 or 9; position and the source's +0x230
// vector go to the NPC's parent space.  Caller sub_00ce070.
void Unk_Noise::sub_01d0520(Character* pNpc, const Unk_NoiseSettings* pSettings)
{
    if (!m_valid)
        return;

    __m128 d;
    if (Unk_NoiseIntensity(pNpc, pSettings, m_pos, 1, field_44, &d) == 0.0f)
        return;

    NdGameObject* pSource = (NdGameObject*)Unk_ProcessFromHandle(field_20.m_pRec, field_20.m_id);
    // The source is dereferenced without a NULL test (original code).
    if (g_1645f10.sub_07ce520(pNpc->field_178, pSource->field_178) && pSettings->m_kind != 0xb)
        return;

    Unk_Vec4 pos = m_pos;
    const Unk_ProcessHandle* pHandle = &field_20;
    if (pSource != NULL && Unk_TypeRecordIsA(pSource->field_38, &g_1645530)) {
        U32 kind = (U32)pSettings->m_kind;
        if (!(kind <= 9 && ((0x203u >> kind) & 1)))
            pos = pSource->m_boundFrame.GetLocatorWs().m_pos;
    }

    Unk_AiNoiseEvent ev;
    const Locator* pPs = pNpc->m_boundFrame.GetParentSpace();
    ev.field_10 = UnkQ_InvRotate(pPs->m_rot.m, _mm_sub_ps(pos.m, pPs->m_pos.m));
    pPs = pNpc->m_boundFrame.GetParentSpace();
    // pSource is dereferenced here without a NULL test as well (original code).
    ev.field_20 = UnkQ_InvRotate(pPs->m_rot.m, pSource->field_230.m);
    ev.field_30.m_id = pHandle->m_id;
    ev.field_30.m_pRec = pHandle->m_pRec;
    ev.field_40.m_id = field_30.m_id;
    ev.field_40.m_pRec = field_30.m_pRec;
    float scale = field_44;
    ev.field_54 = scale;
    ev.field_50 = Unk_NoiseIntensity(pNpc, pSettings, m_pos, 1, scale, &d);
    ev.field_58 = pSettings->m_id;
    ev.field_5c[0] = (U32)pSettings->m_kind;
    ev.field_5c[1] = pSettings->field_14[0];
    ev.field_5c[2] = pSettings->field_14[1];
    ev.field_5c[3] = pSettings->field_14[2];
    ev.field_6c = pSettings->field_22;
    sub_021d810(Unk_NpcKnowledge(pNpc), &ev);
    ++m_numHeard;
}

// @func 0x001d0ba0
// Destructor of the record (empty).  Caller sub_00ce070.
void Unk_Noise::sub_01d0ba0()
{
}

// @func 0x001d0bb0
// Queues a noise.  The owner reported with it is the source's own source for a projectile
// type (g_160e510, sub_06778e0) or the process of the handle +0x610 for type g_158b818,
// else the source.  The scale is multiplied by a per-type factor: the type's name
// (g_1519620, 'invalid-data' above 0x48) -> map 0x15535842 -> map 0x6c33692b (1 by default).
// 27 callers (make-noise, spawn-distraction-audio-event, npc-audio-gameplay-event, ...).
void sub_01d0bb0(StringId32 noiseId, const Unk_Vec4* pPos, Process* pSource, I32 type, float scale)
{
    Process* pOwner = NULL;
    if (pSource != NULL) {
        if (Unk_TypeRecordIsA(pSource->field_38, g_160e510)) {
            pOwner = sub_06778e0(pSource);
        } else {
            pOwner = pSource;
            if (Unk_TypeRecordIsA(pSource->field_38, g_158b818)) {
                const Unk_ProcessHandle* pH = (const Unk_ProcessHandle*)((U8*)pSource + 0x610);
                pOwner = Unk_ProcessFromHandle(pH->m_pRec, pH->m_id);
            }
        }
    }
    if (pOwner == NULL)
        pOwner = pSource;

    bool flag = false;
    if (g_15dee08[0x32])
        flag = !sub_0418770(g_15dee08);

    Unk_NpcManager* pMgr = sub_00d5900();
    float factor = 1.0f;
    if (type != 0) {
        const Unk_DcMap* pNames = (const Unk_DcMap*)LookupPointerOrDefault(0x15535842, NULL);
        if (pNames != NULL) {
            const Unk_DcMap* pFactors = (const Unk_DcMap*)LookupPointerOrDefault(0x6c33692b, NULL);
            if (pFactors != NULL) {
                const char* name = type > 0x48 ? "invalid-data" : g_1519620[(U32)type];
                const U32* pKey = (const U32*)sub_0bc4820(pNames, StringToStringId(name, true));
                if (pKey != NULL) {
                    const float* pFactor = (const float*)sub_0bc4820(pFactors, *pKey);
                    factor = 1.0f;
                    if (pFactor != NULL)
                        factor = *pFactor;
                }
            }
        }
    }
    sub_00d5780(pMgr, noiseId, pPos, pSource, pOwner, flag, factor * scale);
}

// @func 0x001d0dd0
// Queues a noise with an explicit owner and no flag.  Caller sub_0428e50 (net).
void sub_01d0dd0(StringId32 noiseId, const Unk_Vec4* pPos, Process* pSource, Process* pOwner, float scale)
{
    sub_00d5780(sub_00d5900(), noiseId, pPos, pSource, pOwner, false, scale);
}

// @func 0x001d0e20
// Binds the owner (handle of pOwner, or none) and leaves the helper disabled.  Returns
// true (al = 1).  Caller sub_00969d0 (npc.cpp).
bool Unk_NoiseRays::sub_01d0e20(Process* pOwner)
{
    Unk_ProcessHandleRec* pRec = NULL;
    U32 id = 0;
    if (pOwner != NULL) {
        pRec = pOwner->m_pHandle;
        id = pOwner->field_8c;
    }
    m_owner.m_pRec = pRec;
    m_owner.m_id = id;
    m_disabled = 1;
    return true;
}

// @func 0x001d0e50
// Clears the owner and disables the helper.  Caller OnKillProcess (npc.cpp).
void Unk_NoiseRays::sub_01d0e50()
{
    m_owner.m_pRec = NULL;
    m_owner.m_id = 0;
    m_disabled = 1;
}

// @func 0x001d0e70
// Empty; no callers or table references found.  Arguments UNRESOLVED.
void sub_01d0e70()
{
}

// @func 0x001d0e80
// Two rays per pending noise entity of the owner's knowledge; 0 without an owner or when
// disabled.  (Walks the list with sub_021db50/60 and slot +0x20, where the two other
// functions use sub_021b810/820 and slot +0x18.)  Caller sub_00cb080.
I32 Unk_NoiseRays::GetRayCount()
{
    I32 count = 0;
    Process* pOwner = Unk_ProcessFromHandle(m_owner.m_pRec, m_owner.m_id);
    if (pOwner == NULL)
        return count;
    if (g_15761d0[2] | m_disabled)
        return count;
    void* pKnow = Unk_NpcKnowledge((Character*)pOwner);
    RECON_ASSERT(pKnow, "pKnow", NOISE_FILE, "GetRayCount", 0x232);
    Unk_AiEntityNode* pEnd = sub_021db60(pKnow);
    for (Unk_AiEntityNode* p = sub_021db50(pKnow); p != pEnd; p = p->m_pNext) {
        void* pStim = UNK_VCALL(void*, p, 0x20)(p);
        if (UNK_VCALL(StringId32, pStim, 0x0)(pStim) == kNoiseStimulusType && p->m_rayState == 0)
            count += 2;
    }
    return count;
}

// @func 0x001d0fd0
// Adds two rays from the owner (vf_7f0) to each pending noise entity, ending 0.1 and 1.5
// above it (filter 0x10001a); an entity closer than 0.1 is marked state 1 instead.
// Returns the next free job index.  Caller sub_00cb080.
I32 Unk_NoiseRays::SetupRaycastJob(Unk_CastJob* pRayCastJob, I32 index)
{
    RECON_ASSERT(pRayCastJob, "pRayCastJob", NOISE_FILE, "SetupRaycastJob", 0x24e);
    Character* pOwner = (Character*)Unk_ProcessFromHandle(m_owner.m_pRec, m_owner.m_id);
    if (pOwner == NULL)
        return index;
    if (g_15761d0[2] | m_disabled)
        return index;
    void* pKnow = Unk_NpcKnowledge(pOwner);
    RECON_ASSERT(pKnow, "pKnow", NOISE_FILE, "SetupRaycastJob", 0x25c);
    Unk_AiEntityNode* pEnd = sub_021b820(pKnow);
    for (Unk_AiEntityNode* p = sub_021b810(pKnow); p != pEnd; p = p->m_pNext) {
        void* pStim = UNK_VCALL(void*, p, 0x18)(p);
        if (UNK_VCALL(StringId32, pStim, 0x0)(pStim) != kNoiseStimulusType)
            continue;
        Unk_AiStimulus* pNoise = UNK_VCALL(Unk_AiStimulus*, p, 0x18)(p);
        if (p->m_rayState != 0)
            continue;
        Unk_Vec4 from = Unk_NpcPosition(pOwner);
        const Locator* pPs = pOwner->m_boundFrame.GetParentSpace();
        __m128 pos = _mm_add_ps(UnkQ_Rotate(pPs->m_rot.m, pNoise->m_posLs.m), pPs->m_pos.m);
        __m128 d = _mm_sub_ps(pos, from.m);
        if (0.1f > _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d, d)))) {
            p->m_rayState = 1;
            continue;
        }
        p->m_rayA = index;
        Unk_Vec4 to(_mm_add_ps(pos, _mm_setr_ps(0.0f, 0.1f, 0.0f, 0.1f)));
        sub_0935fd0(pRayCastJob, index, &from, &to);
        {
            RigidBodyHandle none;
            sub_0936310(pRayCastJob, index, 0x10001a, 0, &none);
        }
        p->m_rayB = index + 1;
        to = Unk_Vec4(_mm_add_ps(pos, _mm_setr_ps(0.0f, 1.5f, 0.0f, 1.5f)));
        sub_0935fd0(pRayCastJob, index + 1, &from, &to);
        {
            RigidBodyHandle none;
            sub_0936310(pRayCastJob, index + 1, 0x10001a, 0, &none);
        }
        index += 2;
    }
    return index;
}

// @func 0x001d1380
// Reads both rays of each pending entity back: state 3 when both hit, 2 when one did,
// 1 when none; the job indices are reset to -1.  Caller sub_00cbb50.
void Unk_NoiseRays::ProcessRaycastJobResults(Unk_CastJob* pRayCastJob)
{
    RECON_ASSERT(pRayCastJob, "pRayCastJob", NOISE_FILE, "ProcessRaycastJobResults", 0x298);
    Process* pOwner = Unk_ProcessFromHandle(m_owner.m_pRec, m_owner.m_id);
    if (pOwner == NULL)
        return;
    if (g_15761d0[2] | m_disabled)
        return;
    void* pKnow = Unk_NpcKnowledge((Character*)pOwner);
    RECON_ASSERT(pKnow, "pKnow", NOISE_FILE, "ProcessRaycastJobResults", 0x2a6);
    Unk_AiEntityNode* pEnd = sub_021b820(pKnow);
    for (Unk_AiEntityNode* p = sub_021b810(pKnow); p != pEnd; p = p->m_pNext) {
        void* pStim = UNK_VCALL(void*, p, 0x18)(p);
        if (UNK_VCALL(StringId32, pStim, 0x0)(pStim) != kNoiseStimulusType)
            continue;
        if (p->m_rayState != 0 || p->m_rayA == -1)
            continue;
        bool hitA = sub_0936800(pRayCastJob, p->m_rayA, 0);
        bool hitB = sub_0936800(pRayCastJob, p->m_rayB, 0);
        I32 state;
        if (hitA && hitB)
            state = 3;
        else
            state = (I32)(hitA != hitB) + 1;
        p->m_rayState = state;
        p->m_rayA = -1;
        p->m_rayB = -1;
    }
}

// @func 0x001d1560
// Whether the NPC hears noise noiseId made at *pPos (intensity above 0; the NPC's
// archetype settings override the default ones).  For arg 3 it also asks the audio
// system (sub_07232f0) and fails when that reports more than 0 with both out values
// below 0.1.  Caller sub_0136530.
bool sub_01d1560(Character* pNpc, const Unk_Vec4* pPos, StringId32 noiseId, I32 arg, float scale)
{
    const Unk_DcMap* pMap = (const Unk_DcMap*)LookupPointerOrDefault(kNoiseSettingsMap, NULL);
    if (pMap == NULL)
        return false;
    const Unk_NoiseSettings* pSettings = (const Unk_NoiseSettings*)sub_0bc4820(pMap, noiseId);
    if (pSettings == NULL)
        return false;
    const Unk_NoiseSettings* pOwn = Unk_NpcNoiseSettings(noiseId, pNpc);
    if (pOwn != NULL)
        pSettings = pOwn;

    __m128 d;
    if (Unk_NoiseIntensity(pNpc, pSettings, *pPos, arg, scale, &d) == 0.0f)
        return false;
    if (arg != 3)
        return true;

    float a, b;
    if (sub_07232f0(&g_1622210, &a, &b, Unk_NpcPosition(pNpc), *pPos) > 0.0f) {
        float m = a > b ? a : b;
        if (0.1f > m)
            return false;
    }
    return true;
}

// Static data of this TU (0x157dfd0..0x157e03f).
// Four integers (0, 150, 300, 300) with no readers in this TU; close-in-skill.cpp has the
// same values at its own address (a header static [I]).
struct Unk_NoiseTimes
{
    I32 a, b, c, d;
};
Unk_NoiseTimes g_157dfd0;
Unk_Vec4 g_157dfe0;
Unk_Vec4 g_157dff0;
Unk_Vec4 g_157e000[4];

static inline bool Unk_AllLess(__m128 a, __m128 b)
{
    return _mm_movemask_ps(_mm_cmplt_ps(a, b)) == 0xf;
}

// @func 0x001d18a0
// Callback installed by GameInitInternal (stored at 0x16d8fa8).  Drops the noise when one
// of the last four was made within 2 m and 10 s; otherwise replaces the oldest entry and
// queues the noise with scale 1.
bool sub_01d18a0(StringId32 noiseId, const Unk_Vec4* pPos, Process* pSource, U8 type)
{
    __m128 cur = _mm_blend_ps(pPos->m, _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8);
    float t = (float)*(const I32*)((const U8*)g_156a480 + 0x58) / 300.0f;
    cur = _mm_blend_ps(cur, _mm_set1_ps(t), 8);

    for (int i = 0; i < 4; i++) {
        __m128 d = _mm_sub_ps(cur, g_157e000[i].m);
        if (Unk_AllLess(UnkV_Splat3(d), g_157dff0.m) && Unk_AllLess(UnkV_Dot3(d, d), g_157dfe0.m))
            return false;
    }

    U64 oldest = 0;
    __m128 minT = UnkV_Splat3(g_157e000[0].m);
    for (U64 i = 1; i < 4; i++) {
        __m128 ti = UnkV_Splat3(g_157e000[i].m);
        if (Unk_AllLess(ti, minT)) {
            oldest = i;
            minT = ti;
        }
    }
    g_157e000[oldest] = Unk_Vec4(cur);
    sub_01d0bb0(noiseId, pPos, pSource, type, 1.0f);
    return true;
}

// @func 0x001d1ab0 sym=_GLOBAL__sub_I_noise.cpp
// Static initialiser of the objects above (pointer slot 0x15547a0).

static struct Unk_Init1d1ab0
{
    Unk_Init1d1ab0()
    {
        // Keep startup writes in this function on compilers that would
        // otherwise fold the entire initializer into static storage.
        __atomic_signal_fence(__ATOMIC_RELEASE);
        g_157dfd0 = {0, 150, 300, 300};
        // Positions start far away with a timestamp of zero.
        for (auto& entry : g_157e000)
            entry = Unk_Vec4(_mm_setr_ps(3.4028235e38f, 3.4028235e38f, 3.4028235e38f, 0.0f));
        g_157dfe0 = Unk_Vec4(_mm_set1_ps(4.0f));   // squared distance (2 m)
        g_157dff0 = Unk_Vec4(_mm_set1_ps(10.0f));  // age in seconds
    }
} s_init1d1ab0;
