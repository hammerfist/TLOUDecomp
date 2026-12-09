// tu_0815.cpp
//
// TU 815 (no source path in the image), 6 functions, 0x007da380 .. 0x007da7ba.
//
// What it is: WaterfallEffectSpawner, a ParticleSpawner (TU 785) that, while the player
// is within 30 m, casts a ray straight down from m_rayHeight above itself and moves its
// effect to the hit point (to the spawner's own position when nothing is hit).  The alias
// "ProcessWaterfallEffect" maps to it.
//
// Names with image evidence: WaterfallEffectSpawner, its parent ParticleSpawner and the
// alias ProcessWaterfallEffect (registration strings in 0x7da700).  Everything else is
// sub_/INFERRED.  Class declaration: src/include/unk/game-object.h.
#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"
#include "unk/ndlib-util.h"     // StringToStringId, Unk_TypeAlias
#include "unk/startup.h"        // g_1524a70
#include "unk/simd-vec.h"
#include "unk/game-object.h"

void* operator new(size_t size);
inline void* operator new(size_t, void* p) noexcept { return p; }

void  sub_0bebcd0(Unk_TypeAlias* a, uint32_t id, uint32_t field14, uint64_t field18);
void  sub_0bebdf0(Unk_TypeAlias* a);

// Ray-cast job (TU 948; prototypes as in nd-phys-script-funcs.cpp; roles [I]).
void     sub_0927f80(Unk_CastJob* job);                                        // wait for completion
void     sub_0935c70(Unk_CastJob* job, I32 a1, I32 a2, I32 a3, I32 a4, I32 a5, I32 a6);
void     sub_0935e50(Unk_CastJob* job, const char* file, I32 line, const char* func, I32 a4);   // kick
bool     sub_0935fa0(Unk_CastJob* job);                                        // IsValid [N assert text]
void     sub_0935fc0(Unk_CastJob* job);                                        // close the finished query [I]
void     sub_0935fd0(Unk_CastJob* job, I32 i, const Unk_Vec4* pFrom, const Unk_Vec4* pTo);
void     sub_0936160(Unk_CastJob* job, U32 layers, I32 a2, const void* pIgnore);   // collision filter [I]
I32      sub_09367e0(Unk_CastJob* job, I32 i);                                 // number of hits [I]
Unk_Vec4 sub_0936a50(Unk_CastJob* job, I32 i, I32 j);                          // hit point
bool     sub_08ceed0(void* pMgr, const Unk_ParticleRef* pRef, const Unk_Vec4* pPos);   // set effect position [I]

Unk_TypeRecord g_1646028;
Unk_TypeAlias  g_16460b8;

// Game interface slot +0x60: player process by index [I].
static inline Process* Unk_GetPlayer(I32 index)
{
    void* gi = g_1524a70.field_00;
    typedef Process* (*Fn)(void*, I32);
    return ((Fn)(*(void***)gi)[0x60 / 8])(gi, index);
}

// @func 0x007da380
// Init: ParticleSpawner Init with the spawner's level, ray height from the spawn info,
// then reparent under the effect tree.
I32 WaterfallEffectSpawner::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    sub_0a7f3f0(this, ((Unk_SpawnInfo_14ed1f0*)pInfo)->sub_0a6ed30());   // level of the entity spawner
    const I32 rc = ParticleSpawner::vf_60(pInfo);
    if (rc == 0) {
        float def = 0.0f;
        typedef float (*Fn)(Unk_ProcessSpawnInfo*, StringId32, const float*);
        m_rayHeight = ((Fn)(*(void***)pInfo)[3])(pInfo, 0x438447fb, &def);
        ChangeParentProcess(g_1769bb0.field_110);
    }
    return rc;
}

// @func 0x007da400
void WaterfallEffectSpawner::ProcessUpdate()
{
    ParticleSpawner::ProcessUpdate();
    NdLocatableObject* pPlayer = (NdLocatableObject*)Unk_GetPlayer(0);
    if (!pPlayer)
        return;
    const __m128 playerPos = pPlayer->m_boundFrame.GetLocatorWs().m_pos.m;
    const __m128 d = _mm_sub_ps(m_boundFrame.GetLocatorWs().m_pos.m, playerPos);
    if (_mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d, d))) > 30.0f)
        return;

    Unk_CastJob* job = (Unk_CastJob*)m_rayJob;
    Unk_Vec4 target = m_boundFrame.GetLocatorWs().m_pos;
    if (sub_0935fa0(job)) {
        sub_0927f80(job);
        if (sub_09367e0(job, 0))
            target = sub_0936a50(job, 0, 0);
        sub_0935fc0(job);
    }
    sub_08ceed0(g_16970f0, &m_particle, &target);

    sub_0935c70(job, 1, 1, 0, 0, 0, 0);
    struct { U64 a; U32 b; } ignore = { 0, 0 };   // INFERRED: empty ignore handle
    sub_0936160(job, 0x1000fa, 0, &ignore);
    Unk_Vec4 from = _mm_add_ps(_mm_permute_ps(_mm_set_ss(m_rayHeight), 0x11),
                               m_boundFrame.GetLocatorWs().m_pos.m);
    Unk_Vec4 to = m_boundFrame.GetLocatorWs().m_pos;
    sub_0935fd0(job, 0, &from, &to);
    sub_0935e50(job, "", 0, "", 1);
}

// @func 0x007da620 sym=_ZL30WaterfallEffectSpawner_FactoryPvS_
// Name: DB 'WaterfallEffectSpawner::$TypeFactory' [string-evidence: type record].
static void* WaterfallEffectSpawner_Factory(void* a, void* b)
{
    (void)a;
    if (b == NULL)
        b = operator new(sizeof(WaterfallEffectSpawner));
    return new (b) WaterfallEffectSpawner();
}

// @func 0x007da680
// @func 0x007da6c0 sym=_ZN22WaterfallEffectSpawnerD0Ev
WaterfallEffectSpawner::~WaterfallEffectSpawner()
{
    sub_0927c10((Unk_CastJob*)m_rayJob);
}

// @func 0x007da700 sym=_GLOBAL__sub_I_tu_0815.cpp
// Static initialiser: type "WaterfallEffectSpawner" (parent ParticleSpawner, 0x10000) and
// the alias "ProcessWaterfallEffect".
static void RegisterTypes()
{
    static const char kName[] = "WaterfallEffectSpawner";
    const StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0(&g_1646028, (void*)kName, id, WaterfallEffectSpawner_Factory, 0x10000,
                StringToStringId("ParticleSpawner", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_1646028, g_1520448);
    const StringId32 alias = StringToStringId("ProcessWaterfallEffect", true);
    sub_0bebcd0(&g_16460b8, alias, StringToStringId(kName, true), 0);
    __cxa_atexit((void (*)(void*))sub_0bebdf0, &g_16460b8, g_1520448);
}
static struct Unk_Init815 { Unk_Init815() { RegisterTypes(); } } s_init815;
