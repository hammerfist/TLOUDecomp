// particle-multi-spawner.cpp
//
// TU 816, 12 functions, 0x007da7c0 .. 0x007dbf8a.
// Original path (assert file string of the TU):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/particle-multi-spawner.cpp
//
// What it is: ParticleMultiSpawner, an NdLocatableObject that runs one particle effect per
// entity spawner listed in its spawn info (each spawner supplies colour / alpha from its
// properties).  Optionally it queries a surface height at every spawner (g_1a999a0, async)
// to move the effects with it and to fire one-shot "rise" / "fall" effects when the surface
// changes direction.  Event handling mirrors ParticleSpawner (TU 785) over all effects.
//
// Names with image evidence: ParticleMultiSpawner, NdLocatableObject, alias
// "PartMultiSpawner" (registration strings, 0x7dbed0); ProcessUpdate (assert function name
// in 0x7daf90, with 'LengthSqr( spawnerPos) < Sqr(1e10f)').  Everything else is
// sub_/INFERRED.  Class declaration: src/include/unk/game-object.h.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/ndlib-util.h"     // StringToStringId, Unk_TypeAlias
#include "unk/startup.h"        // g_1524a70
#include "unk/msg.h"            // ScopedTempAllocator
#include "unk/level.h"          // EntitySpawner, sub_07a0730, entity-db getters
#include "unk/simd-vec.h"
#include "unk/game-object.h"

void* operator new(size_t size);
void* operator new[](unsigned long size);
inline void* operator new(size_t, void* p) noexcept { return p; }

void  sub_0bebcd0(Unk_TypeAlias* a, uint32_t id, uint32_t field14, uint64_t field18);
void  sub_0bebdf0(Unk_TypeAlias* a);

// Particle manager / surface query (outside the batch; roles [I]).
Unk_ParticleRef sub_08cfeb0(void* pMgr, StringId32 effect, Unk_ProcessHandleRec* rec, U32 pid, const char* file, int line);
bool  sub_08ceed0(void* pMgr, const Unk_ParticleRef* pRef, const Unk_Vec4* pPos);   // set effect position
extern U8 g_1a999a0[];                                                     // surface query system
bool  sub_0c12d30(void* pSys, const I32* pHandle, void** ppResults);       // results of a finished query
bool  sub_0c129d0(void* pSys, U32 count, const Unk_Float3* pPositions, I32* pHandle, U32 mask);   // start a query

static const char kFile[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/particle-multi-spawner.cpp";

Unk_TypeRecord g_16460d8;
Unk_TypeAlias  g_1646168;

extern const Unk_Vec4 g_1120b90;   // default colour multiplier (rodata) [V]
extern const Unk_Vec4 g_1120ba0;   // default spawner colour [V]
extern const Unk_Vec4 g_1120bc0;   // same value, second copy [V]

// Spawn-info getters by vtable slot [V call sites].
static inline bool Unk_InfoGetBool(Unk_ProcessSpawnInfo* p, StringId32 key, const bool* pDef)
{
    typedef bool (*Fn)(Unk_ProcessSpawnInfo*, StringId32, const bool*);
    return ((Fn)(*(void***)p)[1])(p, key, pDef);
}
static inline float Unk_InfoGetFloat(Unk_ProcessSpawnInfo* p, StringId32 key, const float* pDef)
{
    typedef float (*Fn)(Unk_ProcessSpawnInfo*, StringId32, const float*);
    return ((Fn)(*(void***)p)[3])(p, key, pDef);
}
static inline U32 Unk_InfoGetU32(Unk_ProcessSpawnInfo* p, StringId32 key, const U32* pDef)
{
    typedef U32 (*Fn)(Unk_ProcessSpawnInfo*, StringId32, const U32*);
    return ((Fn)(*(void***)p)[4])(p, key, pDef);
}
static inline I32 Unk_InfoGetCount(Unk_ProcessSpawnInfo* p, StringId32 key)
{
    typedef I32 (*Fn)(Unk_ProcessSpawnInfo*, StringId32);
    return ((Fn)(*(void***)p)[7])(p, key);
}
static inline U32 Unk_InfoGetU32Array(Unk_ProcessSpawnInfo* p, StringId32 key, U32* pOut, I32 max, const U32* pDef)
{
    typedef U32 (*Fn)(Unk_ProcessSpawnInfo*, StringId32, U32*, I32, const U32*);
    return ((Fn)(*(void***)p)[8])(p, key, pOut, max, pDef);
}

static inline const Unk_BoxedValue* Unk_EventParam(const Unk_Event* e, I32 i)
{
    return e->m_numParams > i ? &e->m_params[i] : &g_17697c0;
}

// Reference still names a live effect (record generation matches).
static inline bool Unk_ParticleAlive(const Unk_ParticleRef& r)
{
    return r.m_p && r.m_gen && *(U32**)r.m_p && **(U32**)r.m_p == r.m_gen;
}

static inline Unk_Vec4 Unk_PropVec(const EntitySpawner* sp, StringId32 key, const Unk_Vec4& def)
{
    const Unk_EntityDbValue* v = sub_079ea80(sp->m_pProps, key);
    return v ? sub_079ec10(v, &def) : def;
}
static inline float Unk_PropFloat(const EntitySpawner* sp, StringId32 key, float def)
{
    const Unk_EntityDbValue* v = sub_079ea80(sp->m_pProps, key);
    return v ? sub_079ebe0(v, &def) : def;
}

// @func 0x007da7c0 sym=_ZL28ParticleMultiSpawner_FactoryPvS_
// Name: DB 'ParticleMultiSpawner::$TypeFactory' [string-evidence: type record].
static void* ParticleMultiSpawner_Factory(void* a, void* b)
{
    (void)a;
    if (b == NULL)
        b = operator new(sizeof(ParticleMultiSpawner));
    return new (b) ParticleMultiSpawner();
}

// @func 0x007da830
// INFERRED: checked downcast to ParticleMultiSpawner.
ParticleMultiSpawner* sub_07da830(Process* p)
{
    if (p == NULL)
        return NULL;
    if (Unk_TypeRecordIsA(p->field_38, &g_16460d8)) return (ParticleMultiSpawner*)p; // Q14: Return the downcast directly on success.
    return NULL;
}

// @func 0x007da870
const ParticleMultiSpawner* sub_07da870(const Process* p)
{
    if (p == NULL)
        return NULL;
    if (Unk_TypeRecordIsA(p->field_38, &g_16460d8)) return (const ParticleMultiSpawner*)p; // Q14: Return the downcast directly on success.
    return NULL;
}

// @func 0x007da8b0
// Init: read the spawner id list (key 0x1cf04f9e, required), flags, rise/fall effects;
// allocate the per-spawner arrays and look the spawners up.
I32 ParticleMultiSpawner::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    I32 rc = NdLocatableObject::vf_60(pInfo);
    if (rc > 0)
        return rc;
    m_flags &= ~1;
    m_levelStamp = 0xffff;
    m_particles = NULL;
    sub_0a802f0(this, pInfo->GetNameId(field_a8));
    const I32 n = Unk_InfoGetCount(pInfo, 0x1cf04f9e);
    if (!n)
        return 0xcf10002;
    bool d1 = false;
    m_flags = (m_flags & ~0x02) | (Unk_InfoGetBool(pInfo, 0x392f5b59, &d1) << 1);
    bool d2 = false;
    m_flags = (m_flags & ~0x04) | (Unk_InfoGetBool(pInfo, 0xae00db4d, &d2) << 2);
    bool d3 = false;
    m_flags = (m_flags & ~0x08) | (Unk_InfoGetBool(pInfo, 0xe6427fe1, &d3) << 3);
    bool d4 = false;
    m_flags = (m_flags & ~0x10) | (Unk_InfoGetBool(pInfo, 0x07f2d60d, &d4) << 4);
    U32 z1 = 0;
    m_riseEffect = Unk_InfoGetU32(pInfo, 0x9374b24d, &z1);
    U32 z2 = 0;
    m_fallEffect = Unk_InfoGetU32(pInfo, 0x4aa6f234, &z2);
    float f1 = 0.0f;
    m_riseSpeed = Unk_InfoGetFloat(pInfo, 0xa164b413, &f1);
    float f2 = 0.0f;
    m_fallSpeed = Unk_InfoGetFloat(pInfo, 0xe0fa0b53, &f2);
    m_color = g_1120b90;
    m_alpha = 1.0f;
    m_timeScale = 1.0f;
    const bool riseFall = m_riseEffect || m_fallEffect;

    m_particles = new Unk_ParticleRef[n];
    m_spawners = new EntitySpawner*[n];
    m_states = new U8[n];
    __builtin_memset(m_particles, 0, (U64)n * sizeof(Unk_ParticleRef));
    __builtin_memset(m_states, 0, n);
    {
        ScopedTempAllocator temp("", 0, "");
        U32* ids = new U32[n];
        U32 def = 0;
        m_count = Unk_InfoGetU32Array(pInfo, 0x1cf04f9e, ids, n, &def);
        for (U32 i = 0; i < m_count; i++)
            m_spawners[i] = sub_07a0730(g_1524a70.field_48, ids[i]);
    }
    if ((m_flags & 0x10) || riseFall)
        m_positions = new Unk_Float3[n];
    if (riseFall)
        m_prevHeights = new float[n];
    for (U32 i = 0; i < m_count; i++) {
        EntitySpawner* sp = m_spawners[i];
        if (!sp) {
            m_states[i] = 8;
            continue;
        }
        StringId32 def = 0;
        const Unk_EntityDbValue* v = sub_079ea80(sp->m_pProps, 0xe57536b9);
        if (v ? sub_079eba0(v, &def) : def)
            m_states[i] = 4;
        if (riseFall || (m_flags & 0x10)) {
            const Unk_Vec4 pos = sub_0795d20(sp).m_pos;
            Unk_Float3& p = m_positions[i];
            p.x = _mm_cvtss_f32(pos.m);
            p.y = _mm_cvtss_f32(_mm_permute_ps(pos.m, 0x55));
            p.z = _mm_cvtss_f32(_mm_permute_ps(pos.m, 0xaa));
            if (riseFall)
                m_prevHeights[i] = p.y;
        }
    }
    return 0;
}

// @func 0x007dae40
// @func 0x007daee0 sym=_ZN20ParticleMultiSpawnerD0Ev
ParticleMultiSpawner::~ParticleMultiSpawner()
{
    for (U32 i = 0; i < m_count; i++) {
        sub_08ce0a0(g_16970f0, &m_particles[i], (m_flags >> 3) & 1);
        m_particles[i].m_p = NULL;
        m_particles[i].m_gen = 0;
    }
}

// @func 0x007daf90
// ProcessUpdate [N: assert function name].  Respawns missing effects (state 0x4) when the
// manager's stamp changed, follows the queried surface (flag 0x10), fires the rise / fall
// effects, restarts the surface query, and kills itself when nothing is alive and no
// rise/fall effect is configured.
void ParticleMultiSpawner::ProcessUpdate()
{
    const U16 lastStamp = m_levelStamp;
    const float dt = *(const float*)((const U8*)g_1524a70.field_18 + 0xa8);
    const U16 mgrStamp = *(const U16*)(g_16970f0 + 0xf0c);
    const bool riseFall = m_riseEffect || m_fallEffect;
    bool killSelf = !riseFall;
    if (!(m_flags & 1)) {
        void* pResults = NULL;
        bool haveResults = false;
        if (((m_flags & 0x10) || riseFall) && m_queryHandle >= 0)
            haveResults = sub_0c12d30(g_1a999a0, &m_queryHandle, &pResults);
        for (U32 i = 0; i < m_count; i++) {
            if (m_states[i] & 8)
                continue;
            EntitySpawner* sp = m_spawners[i];
            Unk_ParticleRef* ref = &m_particles[i];
            const bool valid = ref->m_p && ref->m_gen;
            if ((m_states[i] & 4) && !(lastStamp == mgrStamp && valid)) {
                *ref = sub_08cfeb0(g_16970f0, sp->m_nameId, m_pHandle, field_8c, kFile, 0x9b);
                if (!ref->m_p) {
                    if (g_16970f0[0xf88])
                        return;
                    killSelf = false;
                } else {
                    if (ref->m_gen) {
                        const Unk_Vec4 color = Unk_PropVec(sp, 0x71e73c6c, g_1120ba0);
                        const float alpha = Unk_PropFloat(sp, 0xe13adc9f, 1.0f);
                        Unk_Vec4 c = _mm_mul_ps(color.m, m_color.m);
                        sub_08cf490(g_16970f0, ref, &c);
                        sub_08cf520(g_16970f0, ref, alpha * m_alpha);
                        sub_08cf5a0(g_16970f0, ref, m_timeScale);
                        sub_08cee40(g_16970f0, ref, (m_flags >> 1) & 1, (m_flags >> 2) & 1);
                    }
                    if (ref->m_p) {
                        killSelf = false;
                        if (!ref->m_gen && g_16970f0[0xf88])
                            return;
                    } else {
                        if (g_16970f0[0xf88])
                            return;
                        killSelf = false;
                    }
                }
            }
            if (Unk_ParticleAlive(*ref))
                killSelf = false;
            if (!haveResults)
                continue;
            if (!(m_flags & 0x10) && !riseFall)
                continue;

            const float* res = (const float*)((const U8*)pResults + i * 0x24);
            const __m128 spPos = sub_0795d20(sp).m_pos.m;
            const float height = res[1];
            __m128 resPos = _mm_set_ps(res[2], res[2], res[1], res[0]);
            Unk_Vec4 spawnerPos = _mm_permute_ps(_mm_blend_ps(spPos, resPos, 2), 0x64);
            const Locator loc = sub_0795d20(sp);
            const Unk_Binding bind = sub_07962e0(sp);
            BoundFrame frame(loc, bind);
            if (ref->m_p && ref->m_gen && (m_flags & 0x10)) {
                if (!(_mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(spawnerPos.m, spawnerPos.m))) < 1e20f))
                    RECON_ASSERT_FAIL("LengthSqr( spawnerPos) < Sqr(1e10f)", kFile, "ProcessUpdate", "", 0xc2);
                frame.sub_0a7c000(spawnerPos);
                sub_08ceed0(g_16970f0, &m_particles[i], &spawnerPos);
            }
            if (riseFall) {
                const float prev = m_prevHeights[i];
                const U8 state = m_states[i];
                const float speed = (height - prev) / dt;
                const bool up = speed > 0.0f;
                bool fired = (up == ((state >> 1) & 1)) ? (state & 1) : false;
                if (!fired) {
                    const StringId32 effect = up ? m_riseEffect : m_fallEffect;
                    if (effect) {
                        const float minSpeed = up ? m_riseSpeed : m_fallSpeed;
                        if (UnkV_Abs(_mm_set_ss(speed))[0] > minSpeed) {
                            const float base = _mm_cvtss_f32(_mm_movehdup_ps(spPos));
                            if ((height - base) * (prev - base) <= 0.0f || (m_flags & 0x10)) {
                                sub_08cffe0(g_16970f0, &frame, effect, NULL, 0, kFile, 0xde);
                                fired = true;
                            }
                        }
                    }
                }
                m_prevHeights[i] = height;
                m_states[i] = (fired & 1) | (up << 1);   // NOTE: drops bit 0x4 (original behaviour)
            }
            const __m128 d = _mm_sub_ps(resPos, spPos);
            Unk_Float3& p = m_positions[i];
            p.x -= _mm_cvtss_f32(d);
            p.y -= _mm_cvtss_f32(_mm_movehdup_ps(d));
            p.z -= _mm_cvtss_f32(_mm_permute_ps(d, 0xaa));
        }
        if ((m_flags & 0x10) || riseFall)
            sub_0c129d0(g_1a999a0, m_count, m_positions, &m_queryHandle, 0xfff);
    }
    if (killSelf)
        sub_0a7f5b0(this);
    m_levelStamp = *(const U16*)(g_16970f0 + 0xf0c);
}

// @func 0x007db760
// Event handler: the ParticleSpawner messages applied to every live effect.  0x271af020
// only clears the stopped flag; 0x188467cc kills every effect without the alive test.
void ParticleMultiSpawner::vf_78(Unk_Event* pEvent)
{
    switch (pEvent->m_message) {
    case 0x6fba720e: {
        m_flags = (m_flags & ~2) | (*(const U8*)&Unk_EventParam(pEvent, 0)->m_value << 1);
        m_flags = (m_flags & ~4) | (*(const U8*)&Unk_EventParam(pEvent, 1)->m_value << 2);
        for (U32 i = 0; i < m_count; i++)
            if (Unk_ParticleAlive(m_particles[i]))
                sub_08cee40(g_16970f0, &m_particles[i], (m_flags >> 1) & 1, (m_flags >> 2) & 1);
        return;
    }
    case 0xbbe6f223: {
        const Unk_BoxedValue* v0 = Unk_EventParam(pEvent, 0);
        const Unk_BoxedValue* v1 = Unk_EventParam(pEvent, 1);
        if (!m_count)
            return;
        const float f = *(const float*)&v1->m_value;
        const U32 id = *(const U32*)&v0->m_value;
        for (U32 i = 0; i < m_count; i++)
            if (Unk_ParticleAlive(m_particles[i]))
                sub_08ce1a0(g_16970f0, &m_particles[i], id, f);
        return;
    }
    case 0x271af020:
        m_flags &= ~1;
        return;
    case 0xf57ba7ff:
        for (U32 i = 0; i < m_count; i++) {
            Unk_ParticleRef* r = &m_particles[i];
            sub_08ce0a0(g_16970f0, r, false);
            r->m_p = NULL;
            r->m_gen = 0;
        }
        m_flags |= 1;
        return;
    case 0x51c96c5c: {
        const U32 id = *(const U32*)&Unk_EventParam(pEvent, 0)->m_value;
        Unk_Vec4 v = **(const Unk_Vec4* const*)&Unk_EventParam(pEvent, 1)->m_value;
        for (U32 i = 0; i < m_count; i++)
            if (Unk_ParticleAlive(m_particles[i]))
                sub_08ce270(g_16970f0, &m_particles[i], id, &v);
        return;
    }
    case 0x55c4007f:
        m_alpha = *(const float*)&Unk_EventParam(pEvent, 0)->m_value;
        for (U32 i = 0; i < m_count; i++)
            if (Unk_ParticleAlive(m_particles[i]))
                sub_08cf520(g_16970f0, &m_particles[i],
                            Unk_PropFloat(m_spawners[i], 0xe13adc9f, 1.0f) * m_alpha);
        return;
    case 0x80ffb1c4:
        m_timeScale = *(const float*)&Unk_EventParam(pEvent, 0)->m_value;
        for (U32 i = 0; i < m_count; i++)
            if (Unk_ParticleAlive(m_particles[i]))
                sub_08cf5a0(g_16970f0, &m_particles[i], m_timeScale);
        return;
    case 0x188467cc:
        for (U32 i = 0; i < m_count; i++)
            sub_08ce0a0(g_16970f0, &m_particles[i], *(const U8*)&Unk_EventParam(pEvent, 0)->m_value);
        return;
    case 0xc519e08c:
        m_color = **(const Unk_Vec4* const*)&Unk_EventParam(pEvent, 0)->m_value;
        for (U32 i = 0; i < m_count; i++) {
            if (Unk_ParticleAlive(m_particles[i])) {
                Unk_Vec4 c = _mm_mul_ps(Unk_PropVec(m_spawners[i], 0x71e73c6c, g_1120bc0).m, m_color.m);
                sub_08cf490(g_16970f0, &m_particles[i], &c);
            }
        }
        return;
    default:
        NdLocatableObject::vf_78(pEvent);
        return;
    }
}

static inline void Unk_Relocate(void*& p, I64 delta, uintptr_t lo, uintptr_t hi)
{
    if ((uintptr_t)p < hi && (uintptr_t)p >= lo && p)
        p = (U8*)p + delta;
}

// @func 0x007dbdd0
void ParticleMultiSpawner::vf_10(I64 delta, uintptr_t lo, uintptr_t hi)
{
    const bool riseFall = m_riseEffect || m_fallEffect;
    Unk_Relocate((void*&)m_particles, delta, lo, hi);
    Unk_Relocate((void*&)m_spawners, delta, lo, hi);
    Unk_Relocate((void*&)m_states, delta, lo, hi);
    if ((m_flags & 0x10) || riseFall)
        Unk_Relocate((void*&)m_positions, delta, lo, hi);
    if (riseFall)
        Unk_Relocate((void*&)m_prevHeights, delta, lo, hi);
    NdLocatableObject::vf_10(delta, lo, hi);
}

// @func 0x007dbeb0
void ParticleMultiSpawner::vf_128()
{
}

// @func 0x007dbec0
U32 ParticleMultiSpawner::vf_80()
{
    return 0;
}

// @func 0x007dbed0 sym=_GLOBAL__sub_I_particle_multi_spawner.cpp
// Static initialiser: type "ParticleMultiSpawner" (parent NdLocatableObject, 0x10000) and
// the alias "PartMultiSpawner".
static void RegisterTypes()
{
    static const char kName[] = "ParticleMultiSpawner";
    const StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0(&g_16460d8, (void*)kName, id, ParticleMultiSpawner_Factory, 0x10000,
                StringToStringId("NdLocatableObject", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_16460d8, g_1520448);
    const StringId32 alias = StringToStringId("PartMultiSpawner", true);
    sub_0bebcd0(&g_1646168, alias, StringToStringId(kName, true), 0);
    __cxa_atexit((void (*)(void*))sub_0bebdf0, &g_1646168, g_1520448);
}
// Q14: internal linkage, so the constructor is inlined into the static initialiser.
namespace {
struct Unk_Init816 { Unk_Init816() { RegisterTypes(); } } s_init816;
}  // namespace
