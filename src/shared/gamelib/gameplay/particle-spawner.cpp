// particle-spawner.cpp
//
// TU 785, 13 functions, 0x007aaeb0 .. 0x007ab9ca.
// Original path (string passed as the spawn-site file by this TU):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/particle-spawner.cpp
//
// What it is: ParticleSpawner, an NdLocatableObject that keeps one particle effect of the
// particle manager (g_16970f0) alive at its bound frame, and the alias "PartSpawner".
// Events change its colour / alpha / time scale / named parameters, stop and restart it.
//
// Names with image evidence: ParticleSpawner and its parent NdLocatableObject (type
// registration strings in the static initialiser 0x7ab910), "PartSpawner" (alias string).
// Everything else is sub_/vf_/INFERRED.  Class declaration: src/include/unk/game-object.h.
#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"
#include "unk/ndlib-util.h"     // StringToStringId, Unk_TypeAlias
#include "unk/game-object.h"

void* operator new(size_t size);
inline void* operator new(size_t, void* p) noexcept { return p; }

// type-factory.cpp alias record (same prototypes as ss-instance.cpp)
void  sub_0bebcd0(Unk_TypeAlias* a, uint32_t id, uint32_t field14, uint64_t field18);
void  sub_0bebdf0(Unk_TypeAlias* a);

static const char kFile[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/particle-spawner.cpp";

// Spawn-info getters (vtable slots +0x08 bool, +0x18 float, +0x20 U32, +0x30 vector; all
// take (key, const T* default) and return the value) [V call sites in Init].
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
static inline Unk_Vec4 Unk_InfoGetVec(Unk_ProcessSpawnInfo* p, StringId32 key, const Unk_Vec4* pDef)
{
    typedef Unk_Vec4 (*Fn)(Unk_ProcessSpawnInfo*, StringId32, const Unk_Vec4*);
    return ((Fn)(*(void***)p)[6])(p, key, pDef);
}

// Event parameter i, or the empty value g_17697c0 when the event has fewer [V].
static inline const Unk_BoxedValue* Unk_EventParam(const Unk_Event* e, I32 i)
{
    return e->m_numParams > i ? &e->m_params[i] : &g_17697c0;
}

extern const Unk_Vec4 g_111cd80;   // default colour (rodata constant) [V]

Unk_TypeRecord g_1644488;
Unk_TypeAlias  g_1644518;

static inline bool Unk_ParticleValid(const Unk_ParticleRef& r)
{
    return r.m_p && r.m_gen;
}

// @func 0x007aaeb0 sym=_ZL23ParticleSpawner_FactoryPvS_
// Name: DB 'ParticleSpawner::$TypeFactory' [string-evidence: type record].
static void* ParticleSpawner_Factory(void* a, void* b)
{
    (void)a;
    if (b == NULL)
        b = operator new(sizeof(ParticleSpawner));
    return new (b) ParticleSpawner();
}

// @func 0x007aaf00
// INFERRED: checked downcast to ParticleSpawner.
ParticleSpawner* sub_07aaf00(Process* p)
{
    if (p == NULL)
        return NULL;
    if (Unk_TypeRecordIsA(p->field_38, &g_1644488)) return (ParticleSpawner*)p; // Q14: Return the downcast directly on success.
    return NULL;
}

// @func 0x007aaf40
const ParticleSpawner* sub_07aaf40(const Process* p)
{
    if (p == NULL)
        return NULL;
    if (Unk_TypeRecordIsA(p->field_38, &g_1644488)) return (const ParticleSpawner*)p; // Q14: Return the downcast directly on success.
    return NULL;
}

// @func 0x007aaf80
// Init: reparent under the effect tree, then read the effect id (required), three flags,
// colour and alpha from the spawn info.
I32 ParticleSpawner::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    m_flags &= ~1;
    m_levelStamp = 0xffff;
    m_particle.m_p = NULL;
    m_particle.m_gen = 0;
    m_effectId = 0;
    ChangeParentProcess(g_1769bb0.field_110);
    const I32 rc = NdLocatableObject::vf_60(pInfo);
    if (rc > 0)
        return rc;
    sub_0a802f0(this, pInfo->GetNameId(field_a8));
    U32 defId = 0;
    m_effectId = Unk_InfoGetU32(pInfo, 0xe57536b9, &defId);
    if (!m_effectId)
        return 0xcf10002;
    bool def1 = false;
    m_flags = (m_flags & ~2) | (Unk_InfoGetBool(pInfo, 0x392f5b59, &def1) << 1);
    bool def2 = false;
    m_flags = (m_flags & ~4) | (Unk_InfoGetBool(pInfo, 0xae00db4d, &def2) << 2);
    bool def3 = false;
    m_flags = (m_flags & ~8) | (Unk_InfoGetBool(pInfo, 0xe6427fe1, &def3) << 3);
    Unk_Vec4 defColor = g_111cd80;
    m_color = Unk_InfoGetVec(pInfo, 0x71e73c6c, &defColor);
    float defAlpha = 1.0f;
    m_alpha = Unk_InfoGetFloat(pInfo, 0xe13adc9f, &defAlpha);
    m_timeScale = 1.0f;
    return 0;
}

// @func 0x007ab120
// @func 0x007ab180 sym=_ZN15ParticleSpawnerD0Ev
ParticleSpawner::~ParticleSpawner()
{
    sub_08ce0a0(g_16970f0, &m_particle, (m_flags >> 3) & 1);
    m_particle.m_p = NULL;
    m_particle.m_gen = 0;
}

// @func 0x007ab1f0
void ParticleSpawner::vf_10(I64 delta, uintptr_t lo, uintptr_t hi)
{
    NdLocatableObject::vf_10(delta, lo, hi);
}

// Apply the stored colour / alpha / time scale / flags to a freshly spawned effect.
static inline void Unk_ApplySettings(ParticleSpawner* s)
{
    sub_08cf490(g_16970f0, &s->m_particle, &s->m_color);
    sub_08cf520(g_16970f0, &s->m_particle, s->m_alpha);
    sub_08cf5a0(g_16970f0, &s->m_particle, s->m_timeScale);
    sub_08cee40(g_16970f0, &s->m_particle, (s->m_flags >> 1) & 1, (s->m_flags >> 2) & 1);
}

// @func 0x007ab200
// Per frame: (re)spawn the effect when it is missing or the manager's stamp changed (unless
// stopped by an event), then move it to the frame; kill this process once the effect died.
void ParticleSpawner::ProcessUpdate()
{
    const StringId32 effect = m_effectId;
    if (!effect)
        return;
    void* p = m_particle.m_p;
    if (m_flags & 1) {
        if (!p)
            return;
    } else if (!p || !m_particle.m_gen || m_levelStamp != *(U16*)(g_16970f0 + 0xf0c)) {
        m_levelStamp = *(U16*)(g_16970f0 + 0xf0c);
        m_particle = sub_08cffe0(g_16970f0, &m_boundFrame, effect, m_pHandle, field_8c, kFile, 0x5b);
        if (!m_particle.m_p)
            return;
        if (m_particle.m_gen) {
            Unk_ApplySettings(this);
            p = m_particle.m_p;
            if (!p)
                return;
        }
        if (!m_particle.m_gen && g_16970f0[0xf88])
            return;
        p = m_particle.m_p;
    }
    const U32 gen = m_particle.m_gen;
    if (!gen)
        return;
    const U32* rec = *(U32**)p;
    if (!rec || *rec != gen) {
        sub_0a7f5b0(this);
        return;
    }
    sub_08cf040(g_16970f0, &m_particle, m_boundFrame.m_loc.m_pos, m_boundFrame.m_loc.m_rot);
}

// @func 0x007ab3b0
// Event handler.  Messages (SIDs, names unknown): 0x6fba720e flags 2/4, 0xbbe6f223 float
// parameter, 0x271af020 start, 0xf57ba7ff stop, 0x51c96c5c vector parameter, 0x55c4007f
// alpha, 0x80ffb1c4 time scale, 0x188467cc kill, 0xc519e08c colour.  Others: Process.
void ParticleSpawner::vf_78(Unk_Event* pEvent)
{
    switch (pEvent->m_message) {
    case 0x6fba720e: {
        const U8 a = *(const U8*)&Unk_EventParam(pEvent, 0)->m_value;
        m_flags = (m_flags & ~2) | (a << 1);
        const U8 b = *(const U8*)&Unk_EventParam(pEvent, 1)->m_value;
        m_flags = (m_flags & ~4) | (b << 2);
        if (Unk_ParticleValid(m_particle))
            sub_08cee40(g_16970f0, &m_particle, a, b);
        return;
    }
    case 0xbbe6f223: {
        const Unk_BoxedValue* v0 = Unk_EventParam(pEvent, 0);
        const Unk_BoxedValue* v1 = Unk_EventParam(pEvent, 1);
        if (Unk_ParticleValid(m_particle))
            sub_08ce1a0(g_16970f0, &m_particle, *(const U32*)&v0->m_value, *(const float*)&v1->m_value);
        return;
    }
    case 0x271af020:
        if (Unk_ParticleValid(m_particle))
            return;
        if (!m_effectId)
            return;
        m_particle = sub_08cffe0(g_16970f0, &m_boundFrame, m_effectId, m_pHandle, field_8c, kFile, 0x86);
        m_flags &= ~1;
        if (Unk_ParticleValid(m_particle))
            Unk_ApplySettings(this);
        return;
    case 0xf57ba7ff:
        if (Unk_ParticleValid(m_particle)) {
            sub_08ce0a0(g_16970f0, &m_particle, false);
            m_particle.m_p = NULL;
            m_particle.m_gen = 0;
            m_flags |= 1;
        }
        return;
    case 0x51c96c5c: {
        const U32 id = *(const U32*)&Unk_EventParam(pEvent, 0)->m_value;
        Unk_Vec4 v = **(const Unk_Vec4* const*)&Unk_EventParam(pEvent, 1)->m_value;
        if (Unk_ParticleValid(m_particle))
            sub_08ce270(g_16970f0, &m_particle, id, &v);
        return;
    }
    case 0x55c4007f:
        m_alpha = *(const float*)&Unk_EventParam(pEvent, 0)->m_value;
        if (Unk_ParticleValid(m_particle))
            sub_08cf520(g_16970f0, &m_particle, m_alpha);
        return;
    case 0x80ffb1c4:
        m_timeScale = *(const float*)&Unk_EventParam(pEvent, 0)->m_value;
        if (Unk_ParticleValid(m_particle))
            sub_08cf5a0(g_16970f0, &m_particle, m_timeScale);
        return;
    case 0x188467cc:
        if (Unk_ParticleValid(m_particle))
            sub_08ce0a0(g_16970f0, &m_particle, *(const U8*)&Unk_EventParam(pEvent, 0)->m_value);
        return;
    case 0xc519e08c:
        m_color = **(const Unk_Vec4* const*)&Unk_EventParam(pEvent, 0)->m_value;
        if (Unk_ParticleValid(m_particle))
            sub_08cf490(g_16970f0, &m_particle, &m_color);
        return;
    default:
        NdLocatableObject::vf_78(pEvent);
        return;
    }
}

// @func 0x007ab890
void ParticleSpawner::vf_128()
{
}

// @func 0x007ab8a0
// After a rebind (NdLocatableObject::vf_1c0) move the effect to the new frame.
// UNRESOLVED: a2 is a Locator passed by value (the callee gets a copy); the frozen
// declaration has U64 parameters.
void ParticleSpawner::vf_1c0(U64 a1, U64 a2, U64 a3)
{
    Locator loc = *(const Locator*)a2;
    NdLocatableObject::vf_1c0(a1, (U64)&loc, a3);
    if (Unk_ParticleValid(m_particle))
        sub_08cf1b0(g_16970f0, &m_particle, &m_boundFrame);
}

// @func 0x007ab900
U32 ParticleSpawner::vf_80()
{
    return 0;
}

// @func 0x007ab910 sym=_GLOBAL__sub_I_particle_spawner.cpp
// Static initialiser: type "ParticleSpawner" (parent NdLocatableObject, 0x10000) and the
// alias "PartSpawner" -> "ParticleSpawner".
static void RegisterTypes()
{
    static const char kName[] = "ParticleSpawner";
    const StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0(&g_1644488, (void*)kName, id, ParticleSpawner_Factory, 0x10000,
                StringToStringId("NdLocatableObject", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_1644488, g_1520448);
    const StringId32 alias = StringToStringId("PartSpawner", true);
    sub_0bebcd0(&g_1644518, alias, StringToStringId(kName, true), 0);
    __cxa_atexit((void (*)(void*))sub_0bebdf0, &g_1644518, g_1520448);
}
// Q14: internal linkage, so the constructor is inlined into the static initialiser.
namespace {
struct Unk_Init785 { Unk_Init785() { RegisterTypes(); } } s_init785;
}  // namespace
