// t1ps4/src/game/particle-spawner-water.cpp (TU 28, 0x360e0..0x3671e, 13 functions).
// Reconstruction by o55-gphy-1.  Path from the spawn-site file string (0x364e6).
//
// ParticleSpawnerWater: a ParticleSpawner (particle-spawner.cpp, TU 785) that follows the water
// surface.  Every frame it reads the result of an asynchronous water-surface query of g_1a999a0
// (TU 1416) at its position; with flag 0x1 (spawn key 0x66cc89e3) the effect is moved onto the
// surface, and when the surface rises / falls faster than a threshold through the spawner (or
// always with flag 0x1) a rise / fall effect is spawned once per direction change.  Same logic as
// the rise/fall part of ParticleMultiSpawner::ProcessUpdate (TU 816) for a single position.
//
// Names with image evidence: ParticleSpawnerWater, its parent ParticleSpawner and the alias
// "PartSpawnerWater" (type registration in the static initialiser 0x36660).  Members and roles
// are INFERRED.  The class is only used by this TU (file-local declaration).
//
// The TU also holds six inline NdLocatableObject virtuals (0x36600..0x36650) that the linker kept
// from this, the first TU using them (unk/game-object.h), and 0x36620 (vf_188, a bare ret; its
// declaration was corrected to void by o55-gdecl-2).
#include <stddef.h>
#include <stdint.h>
#include <x86intrin.h>

#include "unk/process.h"
#include "unk/ndlib-util.h"    // StringToStringId, Unk_TypeAlias, sub_0bebcd0, sub_0bebdf0
#include "unk/startup.h"       // g_1524a70
#include "unk/simd-vec.h"
#include "unk/bound-frame.h"
#include "unk/game-object.h"   // ParticleSpawner, NdLocatableObject, g_16970f0, sub_08cffe0, Unk_Float3
#include "unk/ndphys.h"        // g_1a999a0, sub_0c12d30, sub_0c129d0

void* operator new(size_t size);
inline void* operator new(size_t, void* p) noexcept { return p; }

#define PARTICLE_SPAWNER_WATER_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/particle-spawner-water.cpp"

// ParticleSpawnerWater: vtable vt_1474e28 (58 slots), parent ParticleSpawner, 0x1c0 bytes
// (factory 0x360e0).  Overrides +0x60, +0x80, +0x90.  File-local: no other TU touches it.
class ParticleSpawnerWater : public ParticleSpawner
{
public:
    ParticleSpawnerWater() : m_queryHandle(-1), field_190(0) {}   // inlined into the factory [V]
    virtual ~ParticleSpawnerWater();                               // +0x000 D1 0x365c0, +0x008 D0 0x365d0
    virtual I32  vf_60(Unk_ProcessSpawnInfo* pInfo);               // +0x060 0x36140
    virtual U32  vf_80();                                          // +0x080 0x365f0
    virtual void ProcessUpdate();                                  // +0x090 0x36270

    U8         m_waterFlags;   // +0x178 [V] 0x1 follow the surface (key 0x66cc89e3); 0x2 rise/fall
                               //        effect played for the current direction; 0x4 rising
    U8         pad_179[3];
    StringId32 m_riseEffect;   // +0x17c [V] key 0x9374b24d
    StringId32 m_fallEffect;   // +0x180 [V] key 0x4aa6f234
    float      m_riseSpeed;    // +0x184 [V] key 0xa164b413
    float      m_fallSpeed;    // +0x188 [V] key 0xe0fa0b53
    I32        m_queryHandle;  // +0x18c [V] -1; water query handle
    U32        field_190;      // +0x190 [V] 0 (factory only)
    Unk_Float3 m_queryPos;     // +0x194 [V] query position
    float      m_prevHeight;   // +0x1a0 [V] surface height of the last result
    U8         pad_1a4[0x1c];  // up to the factory size 0x1c0
};

// Spawn-info getters by vtable slot (as particle-spawner.cpp) [V call sites].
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

Unk_TypeRecord g_15688c0;
Unk_TypeAlias  g_1568950;

// @func 0x000360e0 sym=_ZL28ParticleSpawnerWater_FactoryPvS_
// Name: DB 'ParticleSpawnerWater::$TypeFactory' [string-evidence: type record].
static void* ParticleSpawnerWater_Factory(void* a, void* b)
{
    (void)a;
    if (b == NULL)
        b = operator new(sizeof(ParticleSpawnerWater));
    return new (b) ParticleSpawnerWater();
}

// @func 0x00036140
// Init: the ParticleSpawner init (a missing effect id, 0xcf10002, is accepted), then the flag,
// the rise / fall effects and speeds, and the query position from the world locator.
I32 ParticleSpawnerWater::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    const I32 rc = ParticleSpawner::vf_60(pInfo);
    if (rc > 0 && rc != 0xcf10002)
        return rc;
    bool def = false;
    const bool follow = Unk_InfoGetBool(pInfo, 0x66cc89e3, &def);
    m_waterFlags = (m_waterFlags & ~1) | follow;
    U32 defRise = 0;
    m_riseEffect = Unk_InfoGetU32(pInfo, 0x9374b24d, &defRise);
    U32 defFall = 0;
    m_fallEffect = Unk_InfoGetU32(pInfo, 0x4aa6f234, &defFall);
    float defRiseSpeed = 0.0f;
    m_riseSpeed = Unk_InfoGetFloat(pInfo, 0xa164b413, &defRiseSpeed);
    float defFallSpeed = 0.0f;
    m_fallSpeed = Unk_InfoGetFloat(pInfo, 0xe0fa0b53, &defFallSpeed);
    const Locator loc = m_boundFrame.GetLocatorWs();
    const __m128 pos = loc.m_pos.m;
    m_queryPos.x = _mm_cvtss_f32(pos);
    m_queryPos.y = _mm_cvtss_f32(_mm_movehdup_ps(pos));
    m_queryPos.z = _mm_cvtss_f32(_mm_permute_ps(pos, 0xaa));
    m_prevHeight = _mm_cvtss_f32(_mm_movehdup_ps(pos));
    m_waterFlags &= ~6;
    return 0;
}

// @func 0x00036270
// Per frame: the ParticleSpawner update, then the water query result (when one is ready and
// the spawner follows the surface or has a rise / fall effect): move the effect onto the
// surface (flag 0x1), play the rise / fall effect, shift the query position by the surface
// offset; finally restart the query.
void ParticleSpawnerWater::ProcessUpdate()
{
    const float dt = *(const float*)((const U8*)g_1524a70.field_18 + 0xa8);
    const bool riseFall = m_riseEffect || m_fallEffect;
    bool noResult = true;
    void* pResults = NULL;
    ParticleSpawner::ProcessUpdate();
    const __m128 pos = m_boundFrame.GetLocatorWs().m_pos.m;
    if (m_queryHandle >= 0)
        noResult = !sub_0c12d30(g_1a999a0, &m_queryHandle, &pResults);
    const bool follow = m_waterFlags & 1;
    if (!noResult && (riseFall || follow)) {
        BoundFrame frame(m_boundFrame);
        const float* res = (const float*)pResults;
        const float height = res[1];
        const __m128 resPos = _mm_set_ps(res[2], res[2], res[1], res[0]);
        Unk_Vec4 spawnerPos = _mm_permute_ps(_mm_blend_ps(pos, resPos, 2), 0x64);
        const float rise = height - m_prevHeight;
        if (m_particle.m_p && m_particle.m_gen && (m_waterFlags & 1)) {
            frame.sub_0a7c000(spawnerPos);
            sub_08cf1b0(g_16970f0, &m_particle, &frame);
        }
        if (riseFall) {
            const float speed = rise / dt;
            const bool up = speed > 0.0f;
            U8 f = m_waterFlags;
            if (up != ((f >> 2) & 1)) {
                f &= ~2;
                m_waterFlags = f;
            }
            m_waterFlags = (f & ~4) | (up << 2);
            if (!(f & 2)) {
                const StringId32 effect = up ? m_riseEffect : m_fallEffect;
                if (effect) {
                    const float minSpeed = up ? m_riseSpeed : m_fallSpeed;
                    if (_mm_cvtss_f32(UnkV_Abs(_mm_set_ss(speed))) > minSpeed) {
                        const float base = _mm_cvtss_f32(_mm_movehdup_ps(pos));
                        if ((f & 1) || (height - base) * (m_prevHeight - base) <= 0.0f) {
                            sub_08cffe0(g_16970f0, &frame, effect, NULL, 0, PARTICLE_SPAWNER_WATER_FILE, 0x6f);
                            m_waterFlags |= 2;
                        }
                    }
                }
            }
            m_prevHeight = height;
        }
        const __m128 d = _mm_sub_ps(resPos, pos);
        m_queryPos.x -= _mm_cvtss_f32(d);
        m_queryPos.y -= _mm_cvtss_f32(_mm_movehdup_ps(d));
        m_queryPos.z -= _mm_cvtss_f32(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(d), 1)));
    }
    sub_0c129d0(g_1a999a0, 1, &m_queryPos, &m_queryHandle, 0xfff);
}

// @func 0x000365c0 sym=_ZN20ParticleSpawnerWaterD1Ev
// @func 0x000365d0 sym=_ZN20ParticleSpawnerWaterD0Ev
ParticleSpawnerWater::~ParticleSpawnerWater()
{
}

// @func 0x000365f0
U32 ParticleSpawnerWater::vf_80()
{
    return 0;
}

// @func 0x00036600
// Inline NdLocatableObject virtual (shared header) emitted here: the entity spawner.
U64 NdLocatableObject::vf_138()
{
    return (U64)m_pSpawner;
}

// @func 0x00036610
// Inline NdLocatableObject virtual: set the entity spawner.
void NdLocatableObject::vf_140(EntitySpawner* pSpawner)
{
    m_pSpawner = pSpawner;
}

// @func 0x00036620
// Inline NdLocatableObject virtual: empty.
void NdLocatableObject::vf_188()
{
}

// @func 0x00036630
// Inline NdLocatableObject virtual: empty.
void NdLocatableObject::vf_198(float f1)
{
    (void)f1;
}

// @func 0x00036640
// Inline NdLocatableObject virtual: 1.0.
float NdLocatableObject::vf_1a0()
{
    return 1.0f;
}

// @func 0x00036650
// Inline NdLocatableObject virtual: empty.
void NdLocatableObject::vf_1c8()
{
}

// @func 0x00036660 sym=_GLOBAL__sub_I_particle_spawner_water.cpp
// Static initialiser: type "ParticleSpawnerWater" (parent ParticleSpawner, 0x10000) and the
// alias "PartSpawnerWater" -> "ParticleSpawnerWater".
static void RegisterTypes()
{
    static const char kName[] = "ParticleSpawnerWater";
    const StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0(&g_15688c0, (void*)kName, id, ParticleSpawnerWater_Factory, 0x10000,
                StringToStringId("ParticleSpawner", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_15688c0, g_1520448);
    const StringId32 alias = StringToStringId("PartSpawnerWater", true);
    sub_0bebcd0(&g_1568950, alias, StringToStringId(kName, true), 0);
    __cxa_atexit((void (*)(void*))sub_0bebdf0, &g_1568950, g_1520448);
}
// Q14: internal linkage, so the constructor is inlined into the static initialiser.
namespace {
struct Unk_Init28 { Unk_Init28() { RegisterTypes(); } } s_init28;
}  // namespace
