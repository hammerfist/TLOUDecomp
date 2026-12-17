// projectile-throwable.cpp
//
// TU 682 (0x6ba550..0x6be45c, 20 functions).  Reconstruction by play-4.
// Original path (file argument of the particle spawner, unique-cpp-path-string):
//   c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/weapon/projectile-throwable.cpp
//
// ProjectileThrowable: the thrown objects with a physics body (bricks, bottles, molotovs, smoke
// bombs).  Until the first impact the base class integrates the flight, steered at a target process
// when one is set; the object rolls at a rate proportional to its speed.  The first impact (vf_670)
// explodes, or hurts the process hit, or hands the object over to its Havok body: from then on
// UpdateMovement follows the body with a rigid-body tracker (sub_06bac70) and either turns the
// object into a weapon pickup once the body sleeps, or explodes when a fuse runs out (vf_6c0).
//
// Names with image evidence: ProjectileThrowable (type registration 0x6be3c0), the debug text of
// 0x6bc380 ('penet', 'retroTT', 'tt').  The rest is by offset.
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/startup.h"         // g_156a488
#include "unk/memory.h"          // sub_0c6f700
#include "unk/simd-vec.h"
#include "unk/bound-frame.h"
#include "unk/game-object.h"
#include "unk/ndphys.h"
#include "unk/anim-layer.h"      // sub_0a05500
#include "unk/script.h"          // LookupPointer, sub_0bbdbf0
#include "unk/gamelib-script.h"  // sub_07e05f0
#include "unk/state-script.h"    // g_1642b90, sub_0777390, sub_0777740
#include "unk/ndlib-util.h"      // StringToStringId, sub_0becb40
#include "unk/joint-modifiers.h" // sub_0a74fc0
#include "unk/render.h"          // sub_0cd1360
#include "unk/sfx-process.h"     // sub_0702e10
#include "unk/particle-ngen.h"   // sub_08ce360
#include "unk/game-ai.h"         // sub_06778e0, sub_0095ba0, sub_00ae460, sub_01d0bb0
#include "unk/game-player.h"     // sub_04b6d70, sub_04b93b0
#include "unk/game-net.h"        // g_151dbf8, attack info
#include "unk/game-explosion.h"
#include "unk/game-weapon.h"

void* operator new(size_t size);
void  operator delete(void* p) noexcept;
inline void* operator new(size_t, void* p) noexcept { return p; }

#define PROJECTILE_THROWABLE_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/weapon/projectile-throwable.cpp"

// Call of a vtable slot by offset, where the class has no declaration (or another prototype) for it.
#define UNK_VCALL(R, obj, off, ...) \
    ((R (*)(void*, ##__VA_ARGS__))((*(void***)(obj))[(off) / 8]))

static const U32 SID_Player = 0xa5a63e9b;         // 'Player'
static const U32 SID_WeaponPickup = 0x262e333b;   // 'WeaponPickup'
static const U32 SID_molotov = 0xb2a7bceb;        // 'molotov'
static const float kTicksPerSecond = 300.0f;      // clock ticks [I]

U32  g_1610200;        // [V] 0      no reader in this TU
U32  g_1610204;        // [V] 0x96   likewise
U32  g_1610208;        // [V] 0x12c  likewise
U32  g_161020c;        // [V] 0x12c  likewise
bool g_1610210;        // [V] debug flag of 0x6bc380
Unk_TypeRecord g_1610218;   // type record "ProjectileThrowable"

// Spawn data of a WeaponPickup process [V 0x6bbeb8..0x6bbf05].  File-local overlay: the reader
// (TU of WeaponPickup) is not reconstructed.
struct Unk_WeaponPickupSpawn
{
    U64 m_00;       // +0x00 [V] 0
    U8  m_08[5];    // +0x08 [V] 0
    U8  pad_0d[3];
    U32 m_10;       // +0x10 [V] 0x8ab68ecb (string id not resolved)
    U32 m_14;       // +0x14 [V] weapon id
    U32 m_18;       // +0x18 [V] 0
    U32 pad_1c;
};

// ---------------------------------------------------------------------------
// Inline helpers
// ---------------------------------------------------------------------------

static inline __m128 UnitY() { return _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f); }
static inline __m128 UnitZ() { return _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f); }
static inline __m128 Neg(__m128 v) { return _mm_xor_ps(v, _mm_set1_ps(-0.0f)); }
static inline __m128 Normalize(__m128 v, __m128 fallback) { return UnkV_NormalizeOr(v, UnkV_Dot3(v, v), fallback); }
static inline float  Length(__m128 v) { return _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(v, v))); }
// v without its component along n when it points against n.
static inline __m128 RemoveInto(__m128 v, __m128 n)
{
    const __m128 zero = _mm_setzero_ps();
    return _mm_add_ps(v, _mm_mul_ps(n, _mm_max_ps(zero, _mm_sub_ps(zero, UnkV_Dot3(v, n)))));
}
// v scaled by min(1, limit / max(0.1, m)).
static inline __m128 ClampScale(__m128 v, __m128 m, float limit)
{
    const __m128 k = _mm_mul_ps(UnkV_RecipNR(_mm_max_ps(_mm_set1_ps(0.1f), m)), _mm_set1_ps(limit));
    return _mm_mul_ps(v, _mm_min_ps(_mm_set1_ps(1.0f), k));
}

static inline Unk_ProcessHandle HandleOf(const Process* p)
{
    Unk_ProcessHandle h;
    h.m_pRec = p ? p->m_pHandle : NULL;
    h.m_id = p ? p->field_8c : 0;
    return h;
}
// Members: the padding behind the id is not written.
static inline void SetHandle(Unk_ProcessHandle* pOut, const Process* p)
{
    Unk_ProcessHandle h;
    h.m_pRec = p ? p->m_pHandle : NULL;
    h.m_id = p ? p->field_8c : 0;
    *pOut = h;
}
static inline Process* FromHandle(const Unk_ProcessHandle& h) { return Unk_ProcessFromHandle(h.m_pRec, h.m_id); }

// Event parameters.  m_extra and the upper half of a 32-bit value are left as they are, like the
// original.
static inline void BoxEmpty(Unk_BoxedValue* v) { v->m_type = 0; v->m_value = 0; }
static inline void BoxU32(Unk_BoxedValue* v, U32 x, U32 type) { v->m_type = type; *(U32*)&v->m_value = x; }
static inline void BoxVector(Unk_BoxedValue* v, const Unk_Vec4* p)
{
    v->m_type = 0xa;
    sub_0becb40((void**)v, (void*)p);
}
// Event without a sender to the process of a handle; NULL parameters are empty.
static inline void SendTo(const Unk_ProcessHandle& to, StringId32 msg, const Unk_BoxedValue* p0, const Unk_BoxedValue* p1)
{
    Unk_BoxedValue ret, empty[4];
    for (int i = 0; i < 4; i++)
        BoxEmpty(&empty[i]);
    sub_0a71ca0(&ret, NULL, 0, msg, to.m_pRec, to.m_id, p0 ? p0 : &empty[0], p1 ? p1 : &empty[1], &empty[2], &empty[3]);
}
// Script event 0x1d1095ec with the owner's user id, two frames later.
static inline void BroadcastImpactLater(Process* pOwner)
{
    Unk_BoxedValue p0, empty[3];
    const I32 delay = 2;
    BoxU32(&p0, pOwner ? pOwner->field_a8 : 0, 3);
    for (int i = 0; i < 3; i++)
        BoxEmpty(&empty[i]);
    sub_0777740(&g_1642b90, &delay, 0x1d1095ec, &p0, &empty[0], &empty[1], &empty[2]);
}

// Sound process attached to nothing but the handle; a5, a6, a7 as in sub_0702e10.
static inline Process* SpawnSound(StringId32 sound, const Unk_ProcessHandle& hParent, U32 a5, StringId32 a6, U32 a7)
{
    alignas(16) U8 info[0x220];
    sub_0702e10((Unk_SfxSpawnInfo*)info, sound, hParent, a5, a6, a7);
    return sub_0a80bb0((Unk_ProcessSpawnInfo*)info, NULL);
}

static inline Unk_CompositeBodyData* Composite(const NdGameObject* p) { return (Unk_CompositeBodyData*)p->field_210; }
static inline Unk_HkRigidBody* HkBody(RigidBody* pBody) { return ((Unk_RigidBodyData*)pBody)->m_pHkBody; }
static inline void* PhysFx(RigidBody* pBody) { return *(void**)((U8*)pBody + 0x48); }   // sub_0933300's object [I]
static inline U32&  BodyFlags(RigidBody* pBody) { return *(U32*)((U8*)pBody + 0xac); }
static inline Unk_CastJob* TrackerJob() { return (Unk_CastJob*)&g_16d8eb0; }

static inline I32 ClockFrame(const Process* p) { return p->field_b0->m_frame; }

// Launch velocity that reaches `to` from `from`, keeping the slope of `vel` unless it is too flat
// for the height difference (then that slope plus 0.1): v^2 = L * (L * -g/2) / (dy - L * slope) with
// g = 9.8 and L the horizontal distance.
static inline __m128 LaunchVelocity(__m128 from, __m128 to, __m128 vel)
{
    const __m128 d = _mm_sub_ps(to, from);
    const __m128 dd = _mm_mul_ps(d, d);
    const __m128 len = UnkV_SafeSqrt(_mm_add_ps(UnkV_Splat0(dd), UnkV_Splat2(dd)));
    const __m128 dy = _mm_movehdup_ps(d);
    const __m128 dir = Normalize(_mm_blend_ps(d, _mm_setzero_ps(), 2), UnitZ());

    const __m128 vv = _mm_mul_ps(vel, vel);
    const __m128 speedXz = UnkV_SafeSqrt(_mm_add_ps(UnkV_Splat0(vv), UnkV_Splat2(vv)));
    const float slope = _mm_cvtss_f32(_mm_mul_ss(_mm_movehdup_ps(vel), UnkV_RecipNR(UnkV_Splat0(speedXz))));

    const float L = _mm_cvtss_f32(len);
    const float flat = _mm_cvtss_f32(dy) / L;
    const float s = !(slope < flat) ? slope : flat + 0.1f;
    const float v2 = L * (L * -4.9f) / (_mm_cvtss_f32(dy) - L * s);
    const __m128 v = UnkV_Splat0(_mm_sqrt_ss(_mm_set_ss(v2)));
    return _mm_add_ps(_mm_mul_ps(dir, v), _mm_mul_ps(_mm_mul_ps(v, UnitY()), _mm_set1_ps(s)));
}

// ---------------------------------------------------------------------------

// @func 0x006ba550
// Smoke / flash of a throwable at a frame: up to two particle effects and a smoke volume of radius
// 3.33 that lasts 26 seconds plus an upgrade bonus from a script table.
void sub_06ba550(const BoundFrame* pFrame, U32 a, U32 b, Process* pOwner, bool c)
{
    void* const pParticles = g_16970f0;
    if (g_15dee08[0x32] && !c)
        sub_0430e50(pFrame, a, b, pOwner);

    const I32 level = g_151dbf8.sub_038d710(0xec506f07, HandleOf(pOwner), 0, NULL);
    struct DurationTable { I32 m_count; U32 pad_04; const float* m_pValues; };   // [V 0x6ba5da]
    const DurationTable* pTable = (const DurationTable*)LookupPointer(g_15dee08[0x32] ? 0x4ba861b8 : 0xeab98a27);
    float duration = 26.0f;
    if (pTable && level < pTable->m_count)
        duration = pTable->m_pValues[level] + 26.0f;

    if (a)
    {
        const Unk_ParticleRef ref = sub_08cffe0(pParticles, pFrame, a, NULL, 0, PROJECTILE_THROWABLE_FILE, 0x40);
        if (ref.m_p && ref.m_gen)
        {
            Unk_PartEffectParam param;
            param.m_type = 2;
            param.m_id = 0x8dc65186;
            param.m_value = duration;
            sub_08ce360(pParticles, &ref, &param, 1);
            Unk_PartEffectParam radius;
            radius.m_type = 2;
            radius.m_id = 0x7a26d6dc;
            radius.m_value = 3.33f;
            sub_08ce360(pParticles, &ref, &radius, 1);
        }
    }
    if (b)
    {
        const Unk_ParticleRef ref = sub_08cffe0(pParticles, pFrame, b, NULL, 0, PROJECTILE_THROWABLE_FILE, 0x4c);
        if (ref.m_p && ref.m_gen)
        {
            Unk_PartEffectParam param;
            param.m_type = 2;
            param.m_id = 0x8dc65186;
            param.m_value = duration;
            sub_08ce360(pParticles, &ref, &param, 1);
            Unk_PartEffectParam radius;
            radius.m_type = 2;
            radius.m_id = 0x7a26d6dc;
            radius.m_value = 3.33f;
            sub_08ce360(pParticles, &ref, &radius, 1);
            Unk_PartEffectParam pos;
            pos.m_vec = ((BoundFrame*)pFrame)->GetLocatorWs().m_pos;
            pos.m_type = 1;
            pos.m_id = 0xdedf543b;
            sub_08ce360(pParticles, &ref, &pos, 1);
            sub_08cee40(pParticles, &ref, true, true);
        }
    }

    SmokeBombList* pSmoke = sub_07c4000();
    const Unk_Vec4 pos = ((BoundFrame*)pFrame)->GetLocatorWs().m_pos;
    pSmoke->sub_07c4070(pos, 3.33f, duration);
}

// @func 0x006ba820
void ProjectileThrowable::sub_06ba820(const Unk_Vec4* pFrom, const Unk_Vec4* pTo, Unk_Vec4* pVelocity)
{
    pVelocity->m = LaunchVelocity(pFrom->m, pTo->m, pVelocity->m);
}

// @func 0x006ba9c0 sym=_ZN19ProjectileThrowableC2Ev
ProjectileThrowable::ProjectileThrowable()
{
    m_d40.m_pRec = NULL;
    m_d40.m_id = 0;
    m_d54 = 0;
    m_d58 = 0;
    m_cf0 = 0;
    m_cf1 = 1;
    m_cf3 = 0;
    m_d10 = 0.05f;
    m_d14 = sub_0c6f700() * 0.3f + 0.4f;
    m_d20.m = _mm_setzero_ps();
}

// @func 0x006baa60
// Init: the base, then a composite body (kept out of the simulation while flying [I], state 8); the
// body's centre of mass becomes the sphere centre m_700.
I32 ProjectileThrowable::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    const I32 result = ProjectileProcess::vf_60(pInfo);
    if (result > 0)
        return result;

    Unk_CompositeBodyDesc desc;
    __builtin_memset(&desc, 0, 0x3c);   // field_3c is not written
    desc.m_pSrcA = NULL;
    desc.m_pSrcB = NULL;
    desc.field_50 = 1.0f;
    desc.field_54 = -1.0f;
    desc.field_58 = 0;
    desc.field_59 = 1;
    desc.field_5a = 0;
    desc.field_5b = 1;
    desc.field_5c = 0;
    desc.field_60.m = _mm_setzero_ps();
    desc.field_70 = 1;
    desc.field_74 = 0;
    desc.field_78 = 0;
    desc.field_10 = 2;
    const I32 bodyResult = (I32)vf_380((U64)(uintptr_t)&desc);
    if (bodyResult > 0)
        return bodyResult;

    if (field_210)
        sub_091dd60(field_210, 8);
    m_d30 = m_4b0;
    m_d40.m_pRec = NULL;
    m_d40.m_id = 0;
    m_d50 = 0;
    m_d54 = 0;
    m_cf2 = 0;
    m_dc0 = 0;
    m_720 = 0x17da5a;
    m_728 = 0x4000000;

    const Unk_CompositeBodyData* pComposite = Composite(this);
    if (pComposite && pComposite->m_numBodies)
    {
        RigidBody* pBody = pComposite->m_pBodies->AsBody();
        const Locator identity(_mm_setzero_ps(), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
        const Locator loc = sub_0907f10(pBody, &identity);
        const __m128 centre = _mm_loadu_ps((const float*)((const U8*)HkBody(pBody) + 0x1f0));   // local centre of mass [I]
        m_700.m = _mm_add_ps(UnkQ_Rotate(loc.m_rot.m, centre), loc.m_pos.m);
    }
    return result;
}

// @func 0x006bac70
// After the impact: resolve the tracker probe of the physics body.  First contact with static
// geometry: move the body back to the contact, take the velocity into the surface away.  When the
// contact was a floor (m_dc0), the next one either lays the object down on it (body asleep or
// destroyed [I]: sub_0947730 false) or only announces the impact.
void ProjectileThrowable::sub_06bac70()
{
    const Unk_CompositeBodyData* pComposite = Composite(this);
    if (!pComposite || !pComposite->m_numBodies)
        return;
    RigidBody* pBody = pComposite->m_pBodies->AsBody();
    Unk_RigidBodyTracker* pTracker = FindTracker(HkBody(pBody));
    if (!pTracker)
        return;
    const I32 probe = (I16)pTracker->m_castIndex;
    if (probe < 0)
        return;
    sub_0928b20();
    if (!sub_0936800(TrackerJob(), probe, 0))
        return;
    const Unk_HkRigidBody* pHit = sub_0936b60(TrackerJob(), probe, 0);
    if (pHit && (*((const U8*)pHit + 0x15c) | 1) != 5)   // motion type 4 or 5 [I: keyframed / fixed]
        return;

    const Unk_Vec4 normal = sub_0936ab0(TrackerJob(), probe, 0);
    if (m_dc0)
    {
        if (sub_0947730((const Unk_RigidBodyData*)pBody))
        {
            BroadcastImpactLater(sub_06778e0(this));
            Unk_Vec4 hitNormal = sub_0936ab0(TrackerJob(), probe, 0);
            sub_07e0260(this, 0.0f, &hitNormal, 50.0f, false, false);
        }
        else
        {
            const Unk_Vec4 point = sub_0936a50(TrackerJob(), probe, 0);
            const Unk_Vec4 hitNormal = sub_0936ab0(TrackerJob(), probe, 0);
            const __m128 centre = _mm_add_ps(_mm_mul_ps(hitNormal.m, _mm_set1_ps(0.04f)), point.m);
            Locator loc = sub_090b000(pBody);
            loc.m_pos.m = _mm_add_ps(_mm_sub_ps(centre, sub_0a6cc10(pBody).m), loc.m_pos.m);
            sub_090b4b0(pBody, &loc);
            sub_07cdd90(loc);
            sub_0908d70(pBody, 2);
        }
        sub_0928940(HkBody(pBody));
        return;
    }

    const __m128 zero = _mm_setzero_ps();
    Unk_Vec4 t = sub_0936870(TrackerJob(), probe, 0);
    const Unk_Vec4 delta = sub_0936780(TrackerJob(), probe);
    // Stop 0.02 in front of the surface.
    const __m128 back = _mm_mul_ps(UnkV_RecipNR(UnkV_Dot3(delta.m, normal.m)), _mm_set1_ps(-0.02f));
    t.m = _mm_max_ps(zero, _mm_sub_ps(t.m, back));
    const Unk_Vec4 start = sub_09366b0(TrackerJob(), probe);
    const __m128 centre = _mm_add_ps(_mm_mul_ps(t.m, delta.m), start.m);
    Locator loc = sub_090b000(pBody);
    const Unk_Vec4 bodyCentre = sub_0a6cc10(pBody);
    loc.m_pos.m = _mm_add_ps(_mm_sub_ps(centre, bodyCentre.m), loc.m_pos.m);
    sub_090b4b0(pBody, &loc);
    pTracker->m_sphere = _mm_blend_ps(centre, pTracker->m_sphere, 8);

    Unk_Vec4 velocity = sub_0909b20(pBody);
    velocity.m = RemoveInto(velocity.m, normal.m);
    // g_havok +0x5c0: gravity vector [I]; a step of 0.03 s of it against the surface.
    const __m128 gravity = _mm_loadu_ps((const float*)((const U8*)&g_16982c0 + 0x5c0));
    const __m128 push = _mm_mul_ps(_mm_sub_ps(zero, UnkV_Dot3(normal.m, gravity)), _mm_set1_ps(0.03f));
    velocity.m = _mm_add_ps(velocity.m, _mm_mul_ps(normal.m, _mm_max_ps(zero, push)));
    const Unk_Vec4 angular = sub_0909ab0(pBody);
    sub_0909b90(pBody, &velocity, &angular);
    m_dc0 = _mm_cvtss_f32(UnkV_Splat1(normal.m)) > 0.707f;
}

// @func 0x006bb0e0
// Launch.  `age`: seconds the flight has already lasted.  Tells the target (event 0x85a2b0cf with the
// start position) and starts the sounds of the weapon definition's +0x80 record.
void ProjectileThrowable::vf_6b8(Unk_Vec4 velocity, U32 a2, float age)
{
    (void)a2;
    m_4b0 = velocity;
    m_d30 = velocity;
    m_velocity = velocity;
    m_cf0 = 1;
    m_480 = sub_0a74fc0()->m_frame - (I32)(age * kTicksPerSecond);
    m_spawnFrame = m_boundFrame;
    const Unk_Vec4 rot = m_spawnFrame.GetLocatorWs().m_rot;
    const Unk_Vec4 offset = sub_06798b0(rot);
    const Unk_Vec4 start(_mm_add_ps(m_spawnFrame.GetLocatorWs().m_pos.m, offset.m));
    m_spawnFrame.sub_0a7c000(start);

    const Unk_ProcessHandle hTarget = HandleOf(FromHandle(m_d40));
    const Unk_Vec4 pos = m_spawnFrame.GetLocatorWs().m_pos;
    Unk_BoxedValue p0;
    BoxVector(&p0, &pos);
    SendTo(hTarget, 0x85a2b0cf, &p0, NULL);

    struct ThrowSounds { U8 pad_00[8]; U32 m_08, m_0c; };   // [V 0x6bb341, 0x6bb370]
    const U8* pWeapon = (const U8*)sub_0bbdbf0(sub_06bee00(), m_650);
    const ThrowSounds* pSounds = *(const ThrowSounds* const*)(pWeapon + 0x80);
    if (!pSounds)
        return;
    Unk_ProcessHandle hSelf;
    hSelf.m_pRec = m_pHandle;
    hSelf.m_id = field_8c;
    Process* pSoundA = SpawnSound(pSounds->m_08, hSelf, 0x20, 0, 1);
    Process* pSoundB = SpawnSound(pSounds->m_0c, hSelf, 0x20, 0x38bcbb1f, 1);
    const bool byPlayer = sub_06778e0(this) && sub_06778e0(this)->field_30 == SID_Player;
    if (pSoundA)
    {
        Unk_BoxedValue p0a, p1;
        BoxU32(&p0a, 4, 2);
        BoxU32(&p1, byPlayer, 2);
        SendTo(HandleOf(pSoundA), 0x2e0270f5, &p0a, &p1);
    }
    if (pSoundB)
    {
        Unk_BoxedValue p0a, p1;
        BoxU32(&p0a, 4, 2);
        BoxU32(&p1, byPlayer, 2);
        SendTo(HandleOf(pSoundB), 0x2e0270f5, &p0a, &p1);
    }
}

// @func 0x006bb540
// A hit reported from outside: the same steps as a sphere-cast hit of the base class.
void ProjectileThrowable::sub_06bb540(const Unk_Vec4* pPos, const Unk_Vec4* pNormal, U64 surface, void* pCollidable)
{
    m_640 = *pPos;
    m_550 = *pNormal;
    m_548 = surface;
    RigidBody* pHitBody = pCollidable ? sub_0a6c400(pCollidable) : NULL;
    RigidBody* pBody = pHitBody ? sub_0a6c270(pHitBody) : NULL;
    RigidBodyHandle hBody;
    sub_0a6dec0(&hBody, pBody);
    m_490.m_id = hBody.m_id;
    m_490.m_pBody = hBody.m_pBody;
    SetHandle(&m_4a0, pHitBody ? sub_0a6c2d0(pHitBody) : NULL);
    const Unk_Vec4 pos = *pPos;
    const Unk_Vec4 normal = *pNormal;
    ResolveSphereCollision(pos, normal, pBody, sub_0677e50(pNormal, surface));
    m_4c1 = 1;
    const Unk_Vec4 centre = sub_0677440();
    vf_670(&centre, pPos, pNormal, pBody);
}

// @func 0x006bb6b0
void ProjectileThrowable::sub_06bb6b0(Process* pTarget, U32 jointId, const I32* pTime, const Unk_Vec4* pOffset)
{
    SetHandle(&m_d40, pTarget);
    m_d50 = jointId;
    m_d00 = *pOffset;
    m_d54 = *pTime;
    m_cf2 = 0;
}

// @func 0x006bb700
// Empty; no callers and no table reference.  Role UNRESOLVED.
void sub_06bb700()
{
}

// @func 0x006bb710
void ProjectileThrowable::UpdateMovement(float dt)
{
    Character* pNpc = sub_0095ba0(sub_06778e0(this));
    Process* pTarget = FromHandle(m_d40);
    const Unk_Vec4 from = sub_0677440();

    if (m_cf0)
    {
        if (m_4c1)
        {
            // UNRESOLVED: class of *g_156a488 (no vtable in unk/startup.h); slot +0x50 returns a bool.
            if (UNK_VCALL(bool, g_156a488, 0x50)(g_156a488) && field_210 && sub_0920f60(field_210))
                sub_091dd60(field_210, 0xd);
            sub_06bac70();
        }
        else
        {
            m_cf1 = 0;
            if (pTarget)
            {
                // An NPC aims at the target point it chose; otherwise slot +0x258 gives the joint.
                const U32 joint = m_d50;
                const Unk_Vec4 aim = pNpc ? sub_00ae460(pNpc, pTarget, (I32)joint, true)
                                          : UNK_VCALL(Locator, pTarget, 0x258, U32)(pTarget, joint).m_pos;
                const Locator targetLoc = ((NdGameObject*)pTarget)->m_boundFrame.GetLocatorWs();
                const __m128 to = _mm_add_ps(UnkQ_Rotate(targetLoc.m_rot.m, m_d00.m), aim.m);
                const Locator spawnLoc = m_spawnFrame.GetLocatorWs();
                m_4b0.m = LaunchVelocity(spawnLoc.m_pos.m, to, m_4b0.m);
            }
            ProjectileProcess::UpdateMovement(dt);

            Unk_Vec4 pos;
            const Unk_Vec4* pPos = &m_d60;
            if (!m_4c1)
            {
                const Unk_Vec4 centre = sub_0677440();
                const float speed0 = Length(m_velocity.m);
                const float roll = GetProcessDeltaTime() * (m_d10 * speed0);
                const float speed1 = Length(m_velocity.m);
                const float yaw = GetProcessDeltaTime() * (m_d14 * speed1);
                const Unk_Vec4 spin = sub_0cd1360(roll, 0.0f, yaw, 0);
                const __m128 unitSpin = _mm_mul_ps(spin.m, UnkV_RsqrtNR(UnkV_Dot4(spin.m, spin.m)));
                const Locator loc = m_boundFrame.GetLocatorWs();
                const Unk_Vec4 rot(UnkQ_Mul(loc.m_rot.m, unitSpin));
                sub_07cded0(rot);
                const Unk_Vec4 offset = sub_06798b0(rot);
                pos.m = _mm_sub_ps(centre.m, offset.m);
                pPos = &pos;
            }
            sub_07cde20(*pPos);
            m_d20 = m_velocity;
        }
    }

    const Unk_BulletSettings* pSettings = sub_0677350();
    if (!(m_flags & 4) && m_4c1 && !pSettings->m_64)
    {
        // Every body at rest [I]: turn into a pickup.
        const Unk_CompositeBodyData* pComposite = Composite(this);
        const I64 numBodies = (I32)pComposite->m_numBodies;
        bool allDone = true;
        for (I64 i = 0; i < numBodies && allDone; i++)
        {
            Unk_RigidBodyData* pBody = &Composite(this)->m_pBodies[i];
            if (sub_0909540(pBody) == 7 || !sub_090b2e0(pBody->AsBody()))
                allDone = false;
            else
                allDone = !((BodyFlags(pBody->AsBody()) & 0xe000) == 0x6000 && pBody->m_pNode == NULL);
        }
        if (allDone)
        {
            Unk_WeaponPickupSpawn pickup;
            pickup.m_00 = 0;
            __builtin_memset(pickup.m_08, 0, sizeof(pickup.m_08));
            pickup.m_18 = 0;
            pickup.m_10 = 0x8ab68ecb;
            pickup.m_14 = m_650;
            Unk_SpawnInfo_14ed1f0 spawn(SID_WeaponPickup);
            Locator loc = m_boundFrame.GetLocatorWs();
            spawn.field_20 = &loc;
            spawn.field_28 = &pickup;
            spawn.field_60 = vf_260();
            spawn.field_10 = g_1769bb0.field_c0;
            Process* p = sub_0a80bb0(&spawn, NULL);
            if (p)
            {
                sub_0a7f3f0(p, m_pLevel);
                if (!g_15dee08[0x32] || sub_0418770(g_15dee08))
                {
                    Unk_ProcessHandle hPickup;
                    hPickup.m_pRec = p->m_pHandle;
                    hPickup.m_id = p->field_8c;
                    g_160e7d0.AddWeapon(hPickup);
                }
                if (g_15dee08[0x32])
                    sub_041ea00((NdGameObject*)sub_07dbfd0(p));
                Unk_BoxedValue p0, p1, empty[2];
                BoxU32(&p0, p->field_a8, 3);
                BoxU32(&p1, spawn.field_60, 3);
                BoxEmpty(&empty[0]);
                BoxEmpty(&empty[1]);
                sub_0777390(&g_1642b90, 0x8680ed4a, &p0, &p1, &empty[0], &empty[1]);
            }
            sub_0a7f5b0(this);
        }
    }

    if (pTarget && m_d54 > 0)
    {
        m_d54 -= (I32)(GetProcessDeltaTime() * kTicksPerSecond);
        if (m_d54 <= 0 && !m_cf2)
        {
            // Time is up without an impact on the target: report a hit on the body of its joint.
            m_cf2 = 1;
            Unk_CompositeBodyData* pComposite = Composite((NdGameObject*)pTarget);
            const Unk_AttachSystem* pAttach = (const Unk_AttachSystem*)sub_07e05f0(pTarget);
            if (pComposite && pAttach)
            {
                U32 point = 0x9c4fb3b0;
                if (m_d50 != 0 && m_d50 != 0x79676aed)
                    point = m_d50;
                const U8 index = FindAttachPoint((NdGameObject*)pTarget, point);
                const I32 body = sub_091c710(pComposite, sub_0a05500(pAttach, index));
                Unk_RigidBodyData* pBody = body != -1 ? pComposite->m_pBodies + (U32)body : NULL;
                if (!pBody)
                    pBody = pComposite->m_pBodies;
                if (pBody)
                {
                    const Unk_Vec4 hitPos = sub_0a6cc10(pBody->AsBody());
                    const __m128 n = UnkV_Dot3(m_velocity.m, m_velocity.m);
                    const __m128 back = Neg(_mm_mul_ps(m_velocity.m, UnkV_RsqrtNR(n)));
                    const Unk_Vec4 normal(_mm_blendv_ps(_mm_setzero_ps(), back, _mm_cmplt_ps(_mm_set1_ps(1e-30f), n)));
                    vf_670(&from, &hitPos, &normal, pBody->AsBody());
                }
            }
        }
    }

    if (pSettings->m_a0 > 0.0f &&
        (float)(ClockFrame(this) - (I32)field_300) / kTicksPerSecond > pSettings->m_a0)
    {
        vf_6c0();
        return;
    }
    if (m_4c1 && pSettings->m_64 && 0.0f >= pSettings->m_a4 && pSettings->m_ac > 0.0f)
    {
        const float fuse = pSettings->m_ac;
        const U32 buff = pSettings->m_94 ? 0x76b34472 : 0x1b9945f2;
        const float scale = g_151dbf8.sub_038d6a0(buff, 0, 1.0f, NULL);
        if ((float)(ClockFrame(this) - m_d58) / kTicksPerSecond >= fuse * scale)
            vf_6c0();
    }
}

// @func 0x006bc310
void ProjectileThrowable::vf_158()
{
    if (const Unk_CompositeBodyData* pComposite = Composite(this))
        sub_0928940(pComposite->m_pBodies->m_pHkBody);   // the number of bodies is not tested
    ProjectileProcess::vf_158();
    if (!m_cf3 && g_15dee08[0x32])
        SendNetEventKillProjectileThrowable(this);
}

// @func 0x006bc370
void ProjectileThrowable::sub_06bc370()
{
    m_cf3 = 1;
    sub_0a7f5b0(this);
}

// Attack of a throwable without explosion on the living process it hit: damage type 4 [I], one point,
// direction horizontal from the launch position.
static inline void AttackHitProcess(ProjectileThrowable* self, const Unk_Vec4* pPos, RigidBody* pBody, Process* pHit)
{
    const Locator start = self->m_spawnFrame.GetLocatorWs();
    const __m128 d = _mm_blend_ps(_mm_sub_ps(pPos->m, start.m_pos.m), _mm_setzero_ps(), 2);
    const __m128 dir = Normalize(d, _mm_setzero_ps());
    if (!(_mm_cvtss_f32(UnkV_Dot3(dir, dir)) > 0.0f))
        return;

    Unk_BulletAttack attack;
    Unk_BulletAttack_Open(&attack, 0);
    attack.m_damageType = 4;
    attack.m_weaponId = self->m_650;
    attack.m_frame = self->m_boundFrame;
    attack.m_flags &= ~9;
    attack.m_points.m_damage = 0;
    attack.m_points.m_790 = 0.0f;
    attack.m_points.m_numPoints = 1;
    Unk_AttackPoint& point = attack.m_points.m_points[0];
    RigidBodyHandle hBody;
    sub_0a6dec0(&hBody, pBody);
    point.m_hBody.m_id = hBody.m_id;
    point.m_hBody.m_pBody = hBody.m_pBody;
    point.m_pos = *pPos;
    point.m_dir.m = dir;
    point.m_damage = 0;
    point.m_normal.m = _mm_sub_ps(_mm_setzero_ps(), dir);
    // The image was patched here: 0x6bc859 calls a stub at 0xc21bd0 (over the start of another
    // function, followed by six nops) that stores rax to the point's +0x40 and only then loads the
    // body's +0x40 (its Havok body) into rax when pBody is not NULL.  Without the patch the pair was
    // presumably "load, then store", which crashes for a NULL body [I].  As shipped, +0x40 receives
    // the stale rax: the zero-extended body handle id.
    point.m_40 = hBody.m_id;
    attack.m_hAttacker = HandleOf(sub_06778e0(self));
    attack.m_878 = (attack.m_878 & 0xfe) | self->m_4c5;
    sub_003c800(attack.Get(), pHit->m_pHandle, pHit->field_8c);
    Unk_BulletAttack_Close(&attack);
}

// Explosion at an impact.  Two frames: `frame` looks along the flight direction in the surface, 0.3
// in front of the impact; `effectFrame` at the impact looks along the reflected direction (along the
// velocity on floors).
static inline void ExplodeOnImpact(ProjectileThrowable* self, const Unk_BulletSettings* pSettings, const Unk_Vec4* pStart,
                                   const Unk_Vec4* pPos, const Unk_Vec4* pNormal, RigidBody* pBody, Process* pHit)
{
    Unk_Vec4 dir(Normalize(self->m_d20.m, UnitZ()));
    BoundFrame frame(self->m_boundFrame);
    frame.sub_0a7c000(*pPos);
    const Unk_Vec4 tangent(_mm_sub_ps(dir.m, _mm_mul_ps(pNormal->m, UnkV_Dot3(dir.m, pNormal->m))));
    frame.sub_0a7c0a0(sub_0c6e230(tangent, *pNormal, false));
    const __m128 back = _mm_mul_ps(dir.m, _mm_set1_ps(-0.3f));
    const Unk_Vec4 backPos(_mm_add_ps(back, frame.GetLocatorWs().m_pos.m));
    frame.sub_0a7c000(backPos);

    BoundFrame effectFrame(frame);
    const __m128 into = _mm_mul_ps(pNormal->m, UnkV_Dot3(dir.m, pNormal->m));
    dir.m = _mm_sub_ps(dir.m, _mm_add_ps(into, into));
    Unk_Vec4 up(_mm_sub_ps(pNormal->m, _mm_mul_ps(dir.m, UnkV_Dot3(pNormal->m, dir.m))));
    effectFrame.sub_0a7c000(*pPos);
    effectFrame.sub_0a7c0a0(sub_0c6e230(up, dir, false));
    if (_mm_cvtss_f32(UnkV_Splat1(up.m)) > 0.5f)
    {
        up.m = UnitY();
        dir.m = Normalize(self->m_velocity.m, UnitZ());
        effectFrame.sub_0a7c0a0(sub_0c6e230(up, dir, false));
    }

    if (pSettings->m_94)
    {
        BoundFrame flash(self->m_boundFrame);
        flash.sub_0a7c0a0(sub_0c6e230(Unk_Vec4(UnitZ()), Unk_Vec4(UnitY()), true));
        const U32 effectA = pSettings->m_98;
        const U32 effectB = pSettings->m_9c;
        sub_06ba550(&flash, effectA, effectB, sub_06778e0(self), false);
    }

    BoundFrame victimFrame(frame);
    bool hitCharacter = false;
    if (pHit && Unk_TypeRecordIsA(pHit->field_38, &g_1645530))
    {
        BoundFrame& hitFrame = ((NdGameObject*)pHit)->m_boundFrame;
        const Unk_Vec4 pos(_mm_add_ps(hitFrame.GetLocatorWs().m_pos.m, _mm_setr_ps(0.0f, 0.1f, 0.0f, 0.1f)));
        victimFrame.sub_0a7c000(pos);
        const Unk_Vec4 rot = hitFrame.GetLocatorWs().m_rot;
        victimFrame.sub_0a7c0a0(rot);
        hitCharacter = true;
    }
    if (pBody && ((const Unk_RigidBodyData*)pBody)->m_layer == 3)
        frame.sub_0a7c150(Unk_Binding(pBody));

    Unk_ExplosionParams params;
    params.field_00 = pSettings->m_68;
    params.field_04 = self->m_650;
    params.field_10 = frame;
    params.field_e0 = 1;
    params.field_e8 = HandleOf(self);
    params.field_f8 = HandleOf(self);
    params.field_108 = HandleOf(sub_06778e0(self));
    params.field_128_4 = hitCharacter;
    params.field_70 = victimFrame;
    params.field_128_5 = self->m_4c5;
    params.field_128_6 = hitCharacter;
    params.field_d0 = *pNormal;
    params.field_128_3 = self->m_650 == SID_molotov ? 0 : self->m_4c7;
    Process* pExplosion = sub_00508d0(&params, &effectFrame, false);

    Process* pOwner = sub_06778e0(self);
    const Unk_Vec4 from = self->m_spawnFrame.GetLocatorWs().m_pos;
    sub_06b97f0((NdGameObject*)pOwner, NULL, &from, pStart, pPos, false);
    SendTo(HandleOf(pExplosion), 0x68a37889, NULL, NULL);
}

// @func 0x006bc380
// Impact [I]: at pPos with normal pNormal on pBody; pStart is the sphere centre before it.
void ProjectileThrowable::vf_670(const Unk_Vec4* pStart, const Unk_Vec4* pPos, const Unk_Vec4* pNormal, RigidBody* pBody)
{
    m_d60 = *pPos;
    m_db0 = *pPos;
    m_d70 = *pNormal;
    m_d80 = m_d20;
    m_d90 = m_velocity;
    m_da0.m = _mm_setzero_ps();

    Process* pHit = FromHandle(m_4a0);
    Process* pTarget = FromHandle(m_d40);
    bool alive = false;
    if (pHit)
    {
        alive = !sub_04b6d70(pHit);
        if (pHit == pTarget)
            m_cf2 = 1;
    }

    const Unk_BulletSettings* pSettings = sub_0677350();
    bool explode = false;
    if (pSettings)
    {
        if (!pSettings->m_64 && pSettings->m_31 &&
            !(pHit && Unk_TypeRecordIsA(pHit->field_38, &g_1645530) && alive))
        {
            // Noise of something thrown: for the NPCs and the scripts.
            sub_01d0bb0(0xc6fe7863, pPos, this, (U32)(U8)m_548, 1.0f);
            Unk_BoxedValue p0, empty[3];
            BoxU32(&p0, field_a8, 3);
            for (int i = 0; i < 3; i++)
                BoxEmpty(&empty[i]);
            sub_0777390(&g_1642b90, 0x8fa5df3b, &p0, &empty[0], &empty[1], &empty[2]);
        }
        explode = pSettings->m_64 && pSettings->m_65;
    }

    if (!explode)
    {
        if (pHit && alive)
            AttackHitProcess(this, pPos, pBody, pHit);
    }
    else if (m_650 != SID_molotov || !m_4c7 || 0.7f > ((const float*)&m_670)[1] - ((const float*)pPos)[1])   // not a molotov deep in water [I]
    {
        ExplodeOnImpact(this, pSettings, pStart, pPos, pNormal, pBody, pHit);
    }

    Unk_CompositeBodyData* pComposite = Composite(this);
    if (!pSettings || !pSettings->m_bc || !pComposite || !pComposite->m_numBodies)
    {
        sub_0a7f5b0(this);
        return;
    }

    // Hand over to the physics body (only while it is still keyframed [I]).
    RigidBody* pOwnBody = pComposite->m_pBodies->AsBody();
    if ((BodyFlags(pOwnBody) & 0x30000) != 0x20000)
    {
        m_d58 = ClockFrame(this);
        return;
    }

    const Unk_Vec4 rot = m_boundFrame.GetLocatorWs().m_rot;
    const Unk_Vec4 offset = sub_06798b0(rot);
    const __m128 start = _mm_sub_ps(pStart->m, offset.m);
    const __m128 step = _mm_sub_ps(pPos->m, start);
    const __m128 hitNormal = pNormal->m;
    const float  mass = sub_0a6ca20(pOwnBody);   // unk/ndphys.h: inverse mass [I]; used as a factor here

    if (const Unk_HkRigidBody* pHk = HkBody(pOwnBody))
    {
        sub_08e4320();
        const void* pShape = pHk->m_collidable.m_shape;
        if (pShape)
        {
            // How far the shape reaches against the normal (Havok shape slot +0x80 [I: maximum
            // projection]) gives the time of impact of the real shape along the step.
            const Locator bodyLoc = sub_090b000(pOwnBody);
            const Unk_Vec4 localDir(Neg(UnkQ_InvRotate(bodyLoc.m_rot.m, pNormal->m)));
            const float penet = UNK_VCALL(float, pShape, 0x80, const Unk_Vec4*)((void*)pShape, &localDir) + -0.02f;
            const __m128 n = pNormal->m;
            const float recip = _mm_cvtss_f32(UnkV_RecipNR(UnkV_Dot3(step, n)));
            const float retro = recip * -penet;
            float t = 1.0f - retro;
            t = t > 0.0f ? t : 0.0f;
            t = t < 1.0f ? t : 1.0f;
            const __m128 pos = _mm_add_ps(_mm_mul_ps(step, _mm_set1_ps(t)), start);
            m_d60.m = pos;
            m_db0.m = _mm_add_ps(_mm_mul_ps(n, _mm_set1_ps(-penet)), pos);
            if (g_1610210)
            {
                printf("D: penet = %f retroTT = %f tt = %f\n", penet, retro, t);
                m_boundFrame.GetLocatorWs();
                struct { Unk_Vec4 m_00; U16 m_10; } options;
                options.m_00.m = _mm_setzero_ps();
                options.m_10 = 1;
                const Locator shapeLoc(m_d60.m, m_boundFrame.GetLocatorWs().m_rot.m);
                const Unk_Vec4 color(_mm_setr_ps(1.0f, 0.5f, 0.5f, 1.0f));
                sub_0949f00(pShape, &shapeLoc, &color, &options, 1, 0);
            }
        }
        sub_08e43c0();
    }
    sub_07cde20(m_d60);

    const Locator bodyLoc = sub_090b000(pOwnBody);
    const Locator newLoc(m_d60.m, bodyLoc.m_rot.m);
    sub_090b4b0(pOwnBody, &newLoc);
    const Unk_Vec4 angular = sub_0909ab0(pOwnBody);
    sub_0909b90(pOwnBody, &m_d20, &angular);
    if (g_160e4f1)
        m_boundFrame.GetLocatorWs();   // debug drawing without a body in this build [I]
    sub_091dd60(field_210, 9);

    Unk_ProcessHandle hSelf;
    hSelf.m_pRec = m_pHandle;
    hSelf.m_id = field_8c;
    SendTo(hSelf, 0xa51f87ea, NULL, NULL);

    bool breakOnHit = pSettings->m_66 != 0;
    if (pHit)
    {
        const bool isCharacter = sub_04b93b0(pHit);
        breakOnHit = pSettings->m_66 && !(isCharacter && pSettings->m_67);
    }
    if (breakOnHit)
    {
        // Break the object (sub_07e0300 [I]), then push the body hit.
        Unk_Vec4 velocity = sub_0909b20(pOwnBody);
        velocity.m = RemoveInto(velocity.m, pNormal->m);
        velocity.m = ClampScale(velocity.m, UnkV_SafeSqrt(UnkV_Dot3(velocity.m, velocity.m)), 5.0f);
        const Unk_Vec4 spin = sub_0909ab0(pOwnBody);
        sub_0909b90(pOwnBody, &velocity, &spin);
        BroadcastImpactLater(sub_06778e0(this));
        sub_07e0300(this, mass, &m_db0);

        RigidBody* pHitBody = m_490.ToBody();
        if (pHitBody)
        {
            Unk_ImpulseRequest request;
            request.m_point = m_db0;
            request.field_10.m = Normalize(step, Neg(hitNormal));
            const __m128 impulse = _mm_mul_ps(_mm_set1_ps(mass),
                                              _mm_sub_ps(_mm_setzero_ps(), UnkV_Dot3(pNormal->m, m_d20.m)));
            request.field_20.m = _mm_min_ps(impulse, _mm_set1_ps(6.0f));
            request.field_30.m = impulse;
            request.field_40.m = _mm_set1_ps(m_484);
            request.field_50.m = _mm_setzero_ps();
            request.field_60.m = _mm_setzero_ps();
            request.field_70 = 0;
            request.field_78 = NULL;
            if (!pBody || !sub_09477b0((Unk_RigidBodyData*)pBody, &request))
            {
                const float x = mass * _mm_cvtss_f32(UnkV_Dot3(pNormal->m, m_velocity.m));
                const float limit = 6.0f / (x / sub_0a6ca20(pHitBody));
                const float f = (1.0f < limit ? 1.0f : limit) * x;
                if (pBody)
                {
                    const Unk_Vec4 push(_mm_mul_ps(_mm_set1_ps(-f), pNormal->m));
                    sub_090c2c0(pBody, &m_db0, &push);
                }
                else if (Unk_HkRigidBody* pHk = HkBody(pHitBody))
                {
                    if (Unk_ContactListener* pJointed = sub_08da690(pHk))
                    {
                        const Unk_Vec4 point = m_db0;
                        const Unk_Vec4 push(_mm_mul_ps(_mm_set1_ps(-f), pNormal->m));
                        sub_08d5100(pJointed, pHk, &point, &push);
                    }
                }
            }
        }
        m_d58 = ClockFrame(this);
        return;
    }

    // Keep flying as a physics body.
    if (pHit && pBody && sub_04b93b0(pHit))
    {
        // The limits here compare with the squared length; only the clamp above takes the root
        // [V 0x6bd5c2..0x6bd62d, 0x6bda9f..0x6bdb00].
        Unk_Vec4 velocity(ClampScale(m_velocity.m, UnkV_Dot3(m_velocity.m, m_velocity.m), 9.0f));
        const Unk_Vec4 spin = sub_0909ab0(pOwnBody);
        sub_0909b90(pOwnBody, &velocity, &spin);
    }
    else if (*(const U32*)((const U8*)sub_06be9d0(m_650) + 0x10) == 0x105e4415)   // weapon definition +0x10
    {
        Unk_Vec4 velocity = sub_0909b20(pOwnBody);
        velocity.m = ClampScale(velocity.m, UnkV_Dot3(velocity.m, velocity.m), 100.0f);
        const Unk_Vec4 spin = sub_0909ab0(pOwnBody);
        sub_0909b90(pOwnBody, &velocity, &spin);
    }

    if (Unk_RigidBodyTracker* pTracker = AllocateTracker(HkBody(pOwnBody)))
    {
        ((U64*)&pTracker->field_08)[0] = 0x10001a;    // layer mask
        ((U64*)&pTracker->field_08)[1] = 0x4000000;
        pTracker->m_flags |= 1;
        const Unk_Vec4 centre = sub_0a6cc10(pOwnBody);
        pTracker->m_sphere = _mm_blend_ps(centre.m, _mm_set1_ps(0.04f), 8);
    }
    sub_08e9780(pOwnBody);
    BodyFlags(pOwnBody) = (BodyFlags(pOwnBody) & 0xff83ffdf) | 0x100020;   // field_ac_18 = 4, push it (b5)
    sub_0909190(pOwnBody);
    sub_08e9790(pOwnBody);
    *((U8*)pOwnBody + 0x104) |= 0x80;

    if (m_650 == 0x31826fe5)   // weapon id (string id not resolved)
    {
        Process* pSound = SpawnSound(0x4706e9f1, hSelf, 0, 0, 3);
        Unk_BoxedValue p0;
        const Unk_ProcessHandle hSound = HandleOf(pSound);
        BoxVector(&p0, &m_db0);
        SendTo(hSound, 0xf4e74c83, &p0, NULL);
    }
    if (void* pFx = PhysFx(pOwnBody))
    {
        sub_08e4320();
        const float speed = Length(m_d80.m);
        const float impulse = sub_0a6ca20(pOwnBody) * speed;
        const Unk_Vec4 point = m_db0;
        const Unk_Vec4 normal = m_d70;
        sub_0933300(pFx, &point, &normal, m_548, NULL, false, impulse);
        sub_08e43c0();
    }
    m_d58 = ClockFrame(this);
}

// @func 0x006bde20
// Explode where the object is (fuse or lifetime over), then die.
void ProjectileThrowable::vf_6c0()
{
    const Unk_BulletSettings* pSettings = sub_0677350();
    if (pSettings->m_94)
    {
        BoundFrame frame(m_boundFrame);
        frame.sub_0a7c0a0(sub_0c6e230(Unk_Vec4(UnitZ()), Unk_Vec4(UnitY()), true));
        const U32 effectA = pSettings->m_98;
        const U32 effectB = pSettings->m_9c;
        sub_06ba550(&frame, effectA, effectB, sub_06778e0(this), false);
    }
    if (pSettings->m_64)
    {
        BoundFrame frame(m_boundFrame);
        frame.sub_0a7c0a0(sub_0c6e230(Unk_Vec4(UnitZ()), Unk_Vec4(UnitY()), true));
        Unk_ExplosionParams params;
        params.field_00 = pSettings->m_68;
        params.field_04 = m_650;
        params.field_10 = frame;
        params.field_e0 = 1;
        params.field_e8 = HandleOf(this);
        params.field_f8 = HandleOf(this);
        params.field_108 = HandleOf(sub_06778e0(this));
        params.field_128_5 = m_4c5;
        const Unk_Vec4 pos = frame.GetLocatorWs().m_pos;
        params.field_128_3 = sub_0930960(&pos);
        Process* pExplosion = sub_00508d0(&params, &frame, false);
        SendTo(HandleOf(pExplosion), 0x68a37889, NULL, NULL);
    }
    sub_0a7f5b0(this);
}

// @func 0x006be210 sym=_ZL27ProjectileThrowable_FactoryPvS_
// Name: DB 'ProjectileThrowable::$TypeFactory' [string-evidence: type record].
static void* ProjectileThrowable_Factory(void* a, void* b)
{
    (void)a;
    if (b == NULL)
        b = operator new(sizeof(ProjectileThrowable));
    return new (b) ProjectileThrowable();
}

// @func 0x006be2c0
ProjectileThrowable* sub_06be2c0(Process* p)
{
    return p && Unk_TypeRecordIsA(p->field_38, &g_1610218) ? (ProjectileThrowable*)p : NULL;
}

// @func 0x006be300
const ProjectileThrowable* sub_06be300(const Process* p)
{
    return p && Unk_TypeRecordIsA(p->field_38, &g_1610218) ? (const ProjectileThrowable*)p : NULL;
}

// @func 0x006be340 sym=_ZN19ProjectileThrowableD2Ev
// @func 0x006be380 sym=_ZN19ProjectileThrowableD0Ev
ProjectileThrowable::~ProjectileThrowable()
{
}

// @func 0x006be3c0 sym=_GLOBAL__sub_I_projectile_throwable.cpp
// Static initialiser: four tuning values, type "ProjectileThrowable" (parent "ProjectileProcess",
// 0x10000).
static void RegisterTypes()
{
    static const char kName[] = "ProjectileThrowable";
    g_1610200 = 0;
    g_1610204 = 0x96;
    g_1610208 = 0x12c;
    g_161020c = 0x12c;
    const StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0(&g_1610218, (void*)kName, id, ProjectileThrowable_Factory, 0x10000,
                StringToStringId("ProjectileProcess", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_1610218, g_1520448);
}
static struct Unk_Init682 { Unk_Init682() { RegisterTypes(); } } s_init682;
