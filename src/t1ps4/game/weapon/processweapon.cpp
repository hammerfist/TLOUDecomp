// processweapon.cpp
//
// TU 662 (0x67b840..0x685ccc, 77 functions), reconstructed by play-2 (0x67b840..0x6800c0)
// and gp5 (0x680620..0x685bb0).
// Original path (file string of the asserts and particle spawns, unique-cpp-path-string):
//   c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/weapon/processweapon.cpp
//
// ProcessWeapon: the firearms (vtable 0x14cc9e8, 244 slots, sizeof 0x9c0, parent ProcessWeaponBase of
// process-weapon-base.cpp).  One shot: slot +0x6d0 (0x682680) stores the fire info and the muzzle
// relative to the holder; the next vf_350 (after the animation), or the same call when vf_350 has run
// already, emits it with 0x6800c0: muzzle effects, light, sound (0x67e130), then ProjectileEmission
// (bullet, pellets, arrow or thrown projectile) and the noise of the shot.  Continuous-fire weapons
// keep a chain of flame balls instead (Unk_FlameBalls: sphere casts along the flame, rays to what
// they touched, then attack events).  The rest: clip, pump count and reload; the magazine that
// follows the hand; ejected shells and magazines; ammo of dropped weapons (table by difficulty).
//
// Names with image evidence: ProcessWeapon, Active, Dropped (registrations in 0x685bb0); assert
// functions Init, GetShellEjectLoc, HandleEjectRequests, GetAmmoName, UpdateContinuousFire,
// StopContinuousFire, StartContinuousFire, ProjectileEmission, RollAmmoDropTable, ApplyTargetDamage;
// members m_magazineJoint, m_pFlameBalls.  Everything else is a placeholder; roles [I].
//
// Layouts: unk/game-weapon.h (play-2 block).  The inline slots of the class (0x51e0e0 .. 0x51e1e0)
// are emitted in TU 528.
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <math.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/simd-vec.h"
#include "unk/bound-frame.h"
#include "unk/startup.h"             // g_1524a70, g_156a480, g_156a488
#include "unk/memory.h"              // sub_0c6f700
#include "unk/corelib-memory.h"      // operator new[] with a context
#include "unk/msg.h"                 // ScopedTempAllocator
#include "unk/script.h"              // LookupPointer
#include "unk/game-object.h"
#include "unk/game-weapon.h"
#include "unk/anim-layer.h"
#include "unk/ndphys.h"
#include "unk/particle-ngen.h"
#include "unk/joint-modifiers.h"     // sub_0a74fc0, Unk_JointModAnimControl
#include "unk/sfx-process.h"
#include "unk/state-script.h"        // g_1642b90
#include "unk/render.h"
#include "unk/ndlib-fx.h"
#include "unk/ndlib-io.h"
#include "unk/ndlib-util.h"          // BoxedValue
#include "unk/ai-coordinator.h"
#include "unk/gamelib-script.h"
#include "unk/gamelib-player.h"
#include "unk/game-ai.h"
#include "unk/game-player.h"
#include "unk/game-interactable.h"   // g_15198f8
#include "unk/camera.h"

void* operator new(size_t size);
void* operator new[](size_t size);
void  operator delete(void* p) noexcept;
inline void* operator new(size_t, void* p) noexcept { return p; }

#define PROCESSWEAPON_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/weapon/processweapon.cpp"

// Globals of this TU.  INFERRED: referenced only from its code, or set by 0x685bb0.  Roles [I].
U8    g_15203cc = 1;                 // shells are ejected at all
float g_15203d0 = 0.2f;              // first radius of a flame ball
float g_15203d8 = 0.0642857105f;     // growth of the radius per unit of speed
float g_15203dc = 1.42857146f;       // flame balls per unit of length
float g_15203e0 = 0.05f;             // the ball at the start of the fire: radius
float g_15203e4 = 0.8f;              //   growth of the radius
float g_15203e8 = 0.3f;              //   life
U32   g_160e5e0;                     // set by 0x685bb0, not read in this TU
U32   g_160e5e4;
U32   g_160e5e8;
U32   g_160e5ec;
float g_160e6e0[4];                  // set there to 0, 3, 50, 3
U8    g_160e6f0;                     // debug: eject shells also when the player is not the shooter
U8    g_160e6f1;                     // debug switch without visible effect
Unk_TypeRecord  g_160e650;
Unk_StateRecord g_160e6f8;
Unk_StateRecord g_160e718;

// ---------------------------------------------------------------------------
// INFERRED helpers (inlined in the original).
// ---------------------------------------------------------------------------
template <class T>
static inline T& Unk_At(const void* p, size_t offset) { return *(T*)((U8*)p + offset); }

// Virtual slot whose declaration in ProcessWeaponBase still lacks the parameters this class proves
// (see the play-2 block of unk/game-weapon.h).
template <class Fn>
static inline Fn Unk_Slot(const void* pObj, size_t offset) { return *(Fn*)(*(U8* const*)pObj + offset); }

static inline __m128 Unk_Identity() { return _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f); }

static inline Locator Unk_Compose(const Locator& a, const Locator& b)          // a * b
{
    return Locator(_mm_add_ps(UnkQ_Rotate(a.m_rot.m, b.m_pos.m), a.m_pos.m), UnkQ_Mul(a.m_rot.m, b.m_rot.m));
}

static inline Locator Unk_InverseCompose(const Locator& a, const Locator& b)   // inverse(a) * b
{
    return Locator(UnkQ_InvRotate(a.m_rot.m, _mm_sub_ps(b.m_pos.m, a.m_pos.m)),
                   UnkQ_Mul(UnkQ_Conj(a.m_rot.m), b.m_rot.m));
}

// y and z axis of a rotation.
static inline __m128 Unk_AxisY(__m128 q)
{
    const __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    const __m128 sq = _mm_mul_ps(q, q);
    const __m128 a = _mm_sub_ps(_mm_mul_ps(x, y), _mm_mul_ps(w, z));
    const __m128 b = _mm_add_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    const __m128 s = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat0(sq), UnkV_Splat2(sq)));
    const __m128 r = _mm_unpackhi_ps(_mm_unpackhi_ps(a, b), s);
    return _mm_add_ps(_mm_add_ps(r, r), _mm_set_ps(0.0f, 0.0f, 1.0f, 0.0f));
}

static inline __m128 Unk_AxisZ(__m128 q)
{
    const __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    const __m128 sq = _mm_mul_ps(q, q);
    const __m128 a = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    const __m128 b = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    const __m128 s = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat0(sq), UnkV_Splat1(sq)));
    const __m128 r = _mm_unpackhi_ps(_mm_unpackhi_ps(a, s), b);
    return _mm_add_ps(_mm_add_ps(r, r), _mm_set_ps(0.0f, 1.0f, 0.0f, 0.0f));
}

static inline Unk_Vec4 Unk_UpY() { return Unk_Vec4(_mm_set_ps(0.0f, 0.0f, 1.0f, 0.0f)); }

// Vector of three DC floats; the w lane repeats y [V].
static inline __m128 Unk_Float3(const float* p) { return _mm_set_ps(p[1], p[2], p[1], p[0]); }

static inline Process* Unk_Resolve(const Unk_ProcessHandle& h) { return Unk_ProcessFromHandle(h.m_pRec, h.m_id); }
static inline Process* Unk_HolderOf(const ProcessWeapon* w) { return Unk_ProcessFromHandle(w->field_3e0, w->field_3e8); }
static inline void Unk_ClearHandle(Unk_ProcessHandle& h) { h.m_pRec = NULL; h.m_id = 0; }
static inline Unk_ProcessHandle Unk_HandleOf(const Process* p)                 // NULL-safe
{
    Unk_ProcessHandle h;
    h.m_pRec = p ? p->m_pHandle : NULL;
    h.m_id = p ? p->field_8c : 0;
    return h;
}

static inline void Unk_KillParticle(Unk_ParticleRef& ref, bool now)
{
    sub_08ce0a0(g_16970f0, &ref, now);
    ref.m_p = NULL;
    ref.m_gen = 0;
}
static inline bool Unk_ParticleAlive(const Unk_ParticleRef& ref)
{
    return ref.m_p && ref.m_gen && *(U32**)ref.m_p && **(U32**)ref.m_p == ref.m_gen;
}

static inline bool Unk_NetGame() { return g_15dee08[0x32] != 0; }

static inline Unk_BoxedValue Unk_BoxNone()
{
    Unk_BoxedValue v;
    v.m_value = 0;
    v.m_type = 0;
    return v;
}
static inline Unk_BoxedValue Unk_BoxU32(U32 x, U32 type)
{
    Unk_BoxedValue v;
    *(U32*)&v.m_value = x;
    v.m_type = type;
    return v;
}
static inline void Unk_SendTo(StringId32 msg, const Unk_ProcessHandle& target, const Unk_BoxedValue& p0,
                              const Unk_BoxedValue& p1)
{
    Unk_BoxedValue ret;
    const Unk_BoxedValue p2 = Unk_BoxNone();
    const Unk_BoxedValue p3 = Unk_BoxNone();
    sub_0a71ca0(&ret, NULL, 0, msg, target.m_pRec, target.m_id, &p0, &p1, &p2, &p3);
}
static inline void Unk_Broadcast(StringId32 msg, U32 id)
{
    const Unk_BoxedValue p0 = Unk_BoxU32(id, 3);
    const Unk_BoxedValue p1 = Unk_BoxNone();
    const Unk_BoxedValue p2 = Unk_BoxNone();
    const Unk_BoxedValue p3 = Unk_BoxNone();
    sub_0777390(&g_1642b90, msg, &p0, &p1, &p2, &p3);
}

// Storage of the sound spawn infos, built in place by the 0x702e10 family.
struct Unk_SoundInfo
{
    alignas(16) U8 m_data[0x220];
    Unk_SfxSpawnInfo* Get() { return (Unk_SfxSpawnInfo*)m_data; }
    Process* Spawn() { return sub_0a80bb0((Unk_ProcessSpawnInfo*)m_data, NULL); }
};

// Spawn data of the empty magazine (empty-magazine.cpp has the same local view).
struct Unk_MagazineSpawn
{
    Unk_Vec4   m_velocity;   // +0x00 [V]
    Process*   m_pWeapon;    // +0x10 [V]
    U32        m_18;         // +0x18 [V] sub_06c11b0 of the weapon
    StringId32 m_artId;      // +0x1c [V]
};

// Net colour table (DC 0xe77d8fba / 0xa94f33c0): entries of 0x28 bytes.  [V 0x67d27c, 0x67f82b]
struct Unk_WeaponColor
{
    U8          pad_00[0x18];
    const char* m_pMaterialA;   // +0x18 [V]
    const char* m_pMaterialB;   // +0x20 [V]
};
struct Unk_WeaponColorTable
{
    U32                    m_count;    // +0x00 [V]
    U32                    pad_04;
    const Unk_WeaponColor* m_pColors;  // +0x08 [V]
};

// World locator of a joint of the weapon.
static inline const Locator* Unk_JointLocator(ProcessWeapon* w, I32 joint)
{
    return sub_09f6a80(sub_09f88d0(sub_07dcc00(w)), joint);
}

Locator ProcessWeapon::GetHolderLocator()
{
    Process* pHolder = Unk_HolderOf(this);
    return (pHolder ? (NdGameObject*)pHolder : this)->m_boundFrame.GetLocatorWs();
}

// Shell-eject locator in the world: relative to the joint field_548, or to the weapon.
Locator ProcessWeapon::GetShellEjectLocWs()
{
    const Locator base = field_548 != -1 ? *Unk_JointLocator(this, field_548) : vf_798();
    return Unk_Compose(base, GetShellEjectLoc());
}

void ProcessWeapon::SetAmmo(I32 count, I32 clipSize)
{
    const I32 n = count >= 0 ? count : 0;
    Ammo() = (I16)(n < clipSize ? n : clipSize);
}

// @func 0x0067b840
// Checked downcast to ProcessWeapon, NULL-safe.
Process* sub_067b840(Process* p)
{
    return p && Unk_TypeRecordIsA(p->field_38, &g_160e650) ? p : NULL;
}

// @func 0x0067b880
const Process* sub_067b880(const Process* p)
{
    return p && Unk_TypeRecordIsA(p->field_38, &g_160e650) ? p : NULL;
}

// @func 0x0067b8c0
// Timers, the grip attach point (its offset is set every frame) and the flame balls.
void ProcessWeapon::Active::Update()
{
    ProcessWeapon* w = (ProcessWeapon*)m_pOwner;
    ProcessWeaponBase::Active::Update();

    const float dt = GetProcessDeltaTime();
    w->m_sinceShot += dt;
    w->m_framesSinceShot++;
    w->m_sinceSound += dt;

    U8 index = 0xff;
    sub_0a053b0(sub_07e05f0(w), &index, 0x38bcbb1f);
    if (index != g_115ae20.m_value)
    {
        Unk_AttachSystem* pAttach = (Unk_AttachSystem*)sub_07e05f0(w);
        const U8 point = index;
        SetPointOffset(pAttach, point, w->sub_067bad0());
    }

    if ((w->m_748 & 1) && w->m_pFlameBalls)
    {
        Unk_FlameBalls* pBalls = w->m_pFlameBalls;
        const float step = GetProcessDeltaTime();
        pBalls->sub_067bc30(step, w->sub_06c65f0());
    }
}

// @func 0x0067bad0
// Grip offset of the art definition scaled by the skeleton; identity without definition or while the
// word +0xe of the joint data is 0.
Locator ProcessWeapon::sub_067bad0()
{
    const Unk_FaArtDef* pArt = ArtDef();
    if (pArt)
    {
        const void* pAnimData = sub_07dcab0(this);
        if (Unk_At<const U16>(Unk_At<const void* const>(pAnimData, 0x28), 0xe) != 0)
        {
            const __m128 scale = Unk_At<const Unk_Vec4* const>(pAnimData, 0x30)->m;
            const __m128 pos = _mm_add_ps(_mm_mul_ps(Unk_Float3(pArt->m_e8), scale), _mm_setzero_ps());
            if (pArt->m_fc)
            {
                // Half a turn around y.
                const __m128 s = _mm_mul_ps(_mm_set1_ps(_FSin(1.57079637f, 0)), Unk_UpY().m);
                const __m128 c = _mm_set1_ps(_FSin(1.57079637f, 1));
                const __m128 q = _mm_blend_ps(c, s, 7);
                return Locator(pos, _mm_mul_ps(q, UnkV_RsqrtNR(UnkV_Dot4(q, q))));
            }
            return Locator(pos, Unk_Identity());
        }
    }
    return Locator(_mm_setzero_ps(), Unk_Identity());
}

// Attack infos (the vtables belong to TU 36).  INFERRED helpers (inlined).
template <class T>
struct Unk_AttackStorage
{
    alignas(16) U8 m_data[sizeof(Unk_BulletAttack)];
    T* operator->() { return (T*)m_data; }
    Unk_NetAttack* Get() { return (Unk_NetAttack*)m_data; }
};
static_assert(sizeof(Unk_BulletAttack) == 0x9c0, "Unk_BulletAttack size");
static_assert(sizeof(Unk_BlastAttack) <= 0x9c0, "Unk_BlastAttack size");

static inline void Unk_InitBlastAttack(Unk_AttackStorage<Unk_BlastAttack>& a)
{
    sub_003c350(a.Get(), 2);
    a->m_vptr = (void*)(g_147a168 + 2);
    a->m_87c = 0;
    a->m_880.m = _mm_setzero_ps();
    sub_0a7b8e0(&a->m_frame);
    a->m_8f0 = 1;
    a->m_8f4 = 0;
    a->m_radius = 1.0f;
    a->m_8fc = -1;
    a->m_900 = 0;
}

static inline void Unk_InitBulletAttack(Unk_AttackStorage<Unk_BulletAttack>& a)
{
    sub_003c350(a.Get(), 0);
    a->m_vptr = (void*)(g_1476240 + 2);
    sub_0a7b8e0(&a->m_frame);
    a->m_damageType = 1;
    __builtin_memset(a->m_bloodEffects, 0, sizeof(a->m_bloodEffects));
    a->m_numBloodEffects = 0;
    a->m_flags &= 0xfc00;
}

// @func 0x0067bc30
// 1. The rays of the last update: every process they ended on gets its damage (net games: at most
//    every 0.1 s).  A character is hurt through ApplyTargetDamage, anything else gets the damage of a
//    normal hit.
// 2. The spheres of the last update: one ray for each ball that touched something, from the ball's
//    origin to the contact.
// 3. Dead balls (the oldest ones) are dropped, the others move, and those with a flag are swept.
void Unk_FlameBalls::sub_067bc30(float dt, Process* pShooter)
{
    Unk_CastJob* pRays = m_rays.Get();
    if (sub_0935fa0(pRays))
    {
        sub_0927f80(pRays);
        bool wait;
        if (Unk_NetGame() && !sub_0a750e0(&m_stamp))
            wait = true;
        else
        {
            sub_0a75080(&m_stamp, 0.1f);
            wait = false;
        }
        m_elapsed += GetProcessDeltaTime();

        if (pShooter && !wait)
        {
            for (U32 i = 0; i < Unk_At<const U32>(pRays, 0x50); i++)
            {
                if (sub_0936800(pRays, i, 0))
                {
                    // UNRESOLVED: the whole ray (end - start) is tested, not the part after the hit.
                    const Unk_Vec4 d = sub_0936780(pRays, i);
                    if (!(0.5f > _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(d.m, d.m)))))
                        continue;
                }

                Process* pTarget = Unk_Resolve(m_pProbes[i].m_hTarget);
                RigidBody* pBody = m_pProbes[i].m_hBody.ToBody();
                const Unk_Vec4 start = m_pProbes[i].m_start;
                const Unk_Vec4 point = m_pProbes[i].m_point;
                if (!pTarget)
                    continue;

                if (Unk_TypeRecordIsA(pTarget->field_38, &g_1645530))     // Character
                {
                    Unk_AttackStorage<Unk_BlastAttack> attack;
                    Unk_InitBlastAttack(attack);
                    const U32 kind = ((NdGameObject*)pTarget)->vf_478((U64)(uintptr_t)pBody);
                    const U32 percent = sub_069f740(m_weaponId, kind);
                    const float damage = (30.0f * m_elapsed) * ((float)percent * m_damage / 100.0f);
                    if (ApplyTargetDamage(pTarget, attack.Get(), damage))
                    {
                        attack->m_hAttacker.m_pRec = pShooter->m_pHandle;
                        attack->m_hAttacker.m_id = pShooter->field_8c;
                        attack->m_880 = sub_09366b0(pRays, i);
                        attack->m_frame.sub_0a7c000(point);
                        attack->m_radius = ((const float*)&start)[3] * m_1bc;
                        attack->m_87c = 0x5154ca0f;
                        attack->m_weaponId = m_weaponId;
                        attack->m_upgrades = m_upgrades;
                        attack->m_8f0 = 4;
                        attack->m_8f4 = 3;
                        attack->m_numPoints = 0;
                        attack->m_frame.GetLocatorWs();      // result unused in the original
                        sub_003c800(attack.Get(), pTarget->m_pHandle, pTarget->field_8c);
                        if (Unk_NetGame() && Unk_TypeRecordIsA(pTarget->field_38, g_15c2338))
                            SendNetEventAttackExplosion(attack.Get(), NULL, pTarget);
                    }
                    sub_003c7e0(attack.Get());
                }
                else
                {
                    const Unk_Vec4 normal = m_pProbes[i].m_normal;
                    const U32 kind = ((NdGameObject*)pTarget)->vf_478((U64)(uintptr_t)pBody);
                    const U32 damage = sub_069f740(m_weaponId, kind);
                    Unk_AttackStorage<Unk_BulletAttack> attack;
                    Unk_InitBulletAttack(attack);
                    attack->m_hAttacker.m_pRec = pShooter->m_pHandle;
                    attack->m_hAttacker.m_id = pShooter->field_8c;
                    attack->m_frame = BoundFrame(sub_09366b0(pRays, i), Unk_Binding());
                    attack->m_weaponId = m_weaponId;
                    *(Unk_WeaponUpgrades*)&attack->m_tag = m_upgrades;
                    attack->m_points.m_damage = damage;
                    attack->m_points.m_numPoints = 1;
                    Unk_AttackPoint& hit = attack->m_points.m_points[0];
                    hit.m_damage = damage;
                    hit.m_40 = pBody ? Unk_At<const U64>(pBody, 0x40) : 0;
                    RigidBodyHandle hBody;
                    sub_0a6dec0(&hBody, pBody);
                    hit.m_hBody = hBody;
                    hit.m_pos = point;
                    const Locator from = attack->m_frame.GetLocatorWs();
                    const __m128 d = _mm_sub_ps(point.m, from.m_pos.m);
                    hit.m_dir.m = UnkV_NormalizeOr(d, UnkV_Dot3(d, d), _mm_setzero_ps());
                    hit.m_normal = normal;
                    sub_003c800(attack.Get(), pTarget->m_pHandle, pTarget->field_8c);
                    sub_003c7e0(attack.Get());
                }
            }
            m_elapsed = 0.0f;
        }
        sub_0935fc0(pRays);
    }

    Unk_CastJob* pSpheres = m_spheres.Get();
    if (sub_0937210(pSpheres))
    {
        sub_0927f80(pSpheres);
        if (Unk_At<const U32>(pSpheres, 0x50) != 0)
        {
            U32 hits = 0;
            for (U32 i = 0; i < Unk_At<const U32>(pSpheres, 0x50); i++)
                hits += sub_0937810(pSpheres, i, 0);
            if (hits != 0)
            {
                Unk_AllocContext context = { 0x21 };
                m_pProbes = new (&context, 0x10) Unk_FlameProbe[hits];
                if (m_pProbes == NULL)
                {
                    Unk_AllocContext fallback = { 0xc };
                    m_pProbes = new (&fallback, 0x10) Unk_FlameProbe[hits];
                }
                if (m_pProbes)
                {
                    sub_0935c70(pRays, hits, 1, 0, 0, 0, 0);
                    Unk_ProcessHandle ignore;
                    Unk_ClearHandle(ignore);
                    sub_0936160(pRays, 0x10001e, 0x200, &ignore);

                    U32 k = 0;
                    for (U32 i = 0; i < m_count; i++)
                    {
                        Unk_FlameBall& ball = m_pBalls[i];
                        const I32 probe = ball.m_probe;
                        if (probe < 0 || !sub_0937810(pSpheres, probe, 0))
                            continue;
                        const Unk_Vec4 point = sub_0937e10(pSpheres, probe, 0);
                        Unk_Vec4 end;
                        if (Unk_NetGame())
                        {
                            // The contact projected on the line of the sweep.
                            const Unk_Vec4 centre = sub_0937a60(pSpheres, probe, 0);
                            const __m128 o = ball.m_origin.m;
                            const __m128 d = _mm_sub_ps(centre.m, o);
                            const __m128 dir = UnkV_NormalizeOr(d, UnkV_Dot3(d, d), _mm_setzero_ps());
                            end.m = _mm_add_ps(o, _mm_mul_ps(dir, UnkV_Dot3(dir, _mm_sub_ps(point.m, o))));
                        }
                        else
                            end = point;
                        sub_0935fd0(pRays, k, &ball.m_origin, &end);

                        const Unk_ProbeHitObject hit = sub_0937b40(pSpheres, probe, 0);
                        m_pProbes[k].m_start = ball.m_pos;
                        m_pProbes[k].m_hTarget =
                            Unk_HandleOf(Unk_ProcessFromHandle((Unk_ProcessHandleRec*)hit.m_rec, hit.m_pid));
                        RigidBodyHandle hBody;
                        sub_0a6dec0(&hBody, hit.m_hBody.m_pBody);
                        m_pProbes[k].m_hBody = hBody;
                        m_pProbes[k].m_point = point;
                        m_pProbes[k].m_normal = sub_0937ab0(pSpheres, probe, 0);
                        k++;
                    }
                    sub_0935e50(pRays, "", 0, "", k);
                }
            }
        }
        sub_0937230(pSpheres);
    }

    if (m_count == 0)
    {
        if (m_numTargets >= 6)
            m_numTargets = 0;
        return;
    }

    U32 dead = 0;
    while (dead < m_count && 0.0f > m_pBalls[dead].m_life)
        dead++;
    if (dead)
    {
        for (U32 i = 0; i < m_count - dead; i++)
            m_pBalls[i] = m_pBalls[dead + i];
        m_count -= dead;
    }
    if (m_count == 0)
        return;

    sub_0936fc0(pSpheres, m_count, 1, 0, 0, NULL, 0);
    Unk_ProcessHandle ignore;
    Unk_ClearHandle(ignore);
    sub_09372e0(pSpheres, Unk_NetGame() ? 0x10085a : 0x850, 0x200, &ignore);

    I32 numProbes = 0;
    for (I32 i = (I32)m_count - 1; i >= 0; i--)
    {
        Unk_FlameBall& ball = m_pBalls[i];
        ball.m_probe = -1;
        if (!(ball.m_life >= 0.0f))
            continue;
        ball.m_life -= dt;
        const Unk_Vec4 end(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(dt), ball.m_vel.m), ball.m_pos.m));
        ball.m_pos = end;
        if (!(ball.m_flags & 3))
            continue;
        const Unk_Vec4 start = (ball.m_flags & 2) ? m_pBalls[i + 1].m_pos : ball.m_origin;
        sub_0937240(pSpheres, numProbes, &start, &end);
        sub_09372b0(pSpheres, numProbes, ((const float*)&ball.m_pos)[3]);
        ball.m_probe = numProbes++;
    }
    if (numProbes)
        sub_09370e0(pSpheres, "", 0, "", numProbes);
    else
        sub_0937230(pSpheres);
}

// @func 0x0067cac0
// UNRESOLVED: no callers; the type of p is not known.
void sub_067cac0(void* p)
{
    *(U16*)p = 10;
}

// @func 0x0067cad0
// In state 0xff44a856.
bool ProcessWeapon::vf_498()
{
    return sub_0a7f180(this, 0xff44a856);
}

// Spawn data of a weapon (Unk_ProcessSpawnInfo::field_28) as read by the Init below: file-local view
// of the record of process-weapon-base.cpp.  [V 0x67cbe4 .. 0x67cf7a]
struct Unk_WeaponSpawnView
{
    U8  pad_00[0x7c];
    I32 m_7c;         // +0x7c [V] ammo, < 0: roll the drop table
    U8  pad_80[8];
    U8  m_88;         // +0x88 [V] -> m_748 bit 1
    U8  pad_89;
    U8  m_8a;         // +0x8a [V] -> flag 4
    U8  pad_8b[0x25];
    I32 m_b0;         // +0xb0 [V] special ammo
};

// @func 0x0067cae0
// Init: 0xcf60002 without anim control, 0xcf10002 without one of the four definitions.
I32 ProcessWeapon::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    m_gripOffset = Locator(_mm_setzero_ps(), Unk_Identity());
    m_prevMagazine = Locator(_mm_setzero_ps(), Unk_Identity());
    m_magazineVel.m = _mm_setzero_ps();
    m_altFireRate = -1.0f;
    Unk_ClearHandle(m_hSound);
    m_pumpCount = 0;
    m_pumpFrame = 0;
    m_sinceShot = 10000.0f;
    m_framesSinceShot = 10000;
    m_sinceSound = 10000.0f;
    m_attachIndex = 0xff;
    m_shotPending = 0;
    m_magazineJoint = 0;
    m_748 &= ~2;
    m_specialAmmo = 0;
    m_fuel = 1.0f;
    m_nextBallFrame = 0;
    m_fireStart = 0;
    Field758() = 0;
    m_flags &= 0xf900;
    m_flameKill = 0.0f;
    m_shells = 0;

    const I32 result = ProcessWeaponBase::vf_60(pInfo);
    if (result > 0)
        return result;

    void* pAnimControl = sub_07dcc00(this);
    if (pAnimControl == NULL)
        return 0xcf60002;

    const Unk_WeaponDef* pDef = sub_06bfbf0(this);
    const Unk_WeaponGameplayDef* pGameplay = sub_06c1040();
    const Unk_FaArtDef* pArt = ArtDef();
    const Unk_FaGameplayDef* pFaDef = GameplayDef();
    if (!pDef)
    {
        MsgSetThreadChannel(6);
        sub_0c84a70("ProcessWeapon-can't find weapon art def %s\n", "");
        return 0xcf10002;
    }
    if (!pGameplay)
    {
        MsgSetThreadChannel(6);
        sub_0c84a70("ProcessWeapon-can't find weapon gameplay def %s\n", "");
        return 0xcf10002;
    }
    if (!pArt)
    {
        MsgSetThreadChannel(6);
        sub_0c84a70("ProcessWeapon-can't find firearm art def %s\n", "");
        return 0xcf10002;
    }
    if (!pFaDef)
    {
        MsgSetThreadChannel(6);
        sub_0c84a70("ProcessWeapon-can't find firearm gameplay def %s\n", "");
        return 0xcf10002;
    }

    const Unk_WeaponSpawnView* pSpawn = (const Unk_WeaponSpawnView*)pInfo->field_28;
    m_specialAmmo = pSpawn->m_b0;

    m_magazineJoint = sub_09c78a0(((Unk_JointModAnimControl*)pAnimControl)->m_pAnimData, pArt->m_58);
    if (pArt->m_18 && m_magazineJoint < 0 && *pArt->m_18)
        RECON_ASSERT_FAIL("m_magazineJoint >= 0", PROCESSWEAPON_FILE, "Init", "", 0x104);

    m_muzzle = BoundFrame(vf_728(), Unk_Binding());
    for (int i = 0; i < 4; i++)
    {
        m_particles[i].m_p = NULL;
        m_particles[i].m_gen = 0;
    }
    m_nextParticle = 0;
    m_flame.m_p = NULL;
    m_flame.m_gen = 0;
    if (pSpawn->m_88)
        m_748 |= 2;

    const U32 idle = pArt->m_04;
    if (sub_09f99e0(pAnimControl, idle))
    {
        Unk_AnimSimpleLayer* pLayer = sub_09f9d20(pAnimControl, 0x7339d08c);
        Unk_AnimSimplePlayParams params;
        sub_09e1050(pLayer, idle, &params);
    }
    if (RigidBody* pBody = (RigidBody*)(uintptr_t)vf_658())
        sub_090bcc0(pBody);

    switch (pDef->m_kind)
    {
    case 1: case 4: case 5:
        sub_07d4ba0(0x2a0e38a5, 0xcb7e8459, 20.0f, 0.2f);
        break;
    case 2: case 3: case 11:
        sub_07d4ba0(0x2bafee5c, 0xcadf52a0, 20.0f, 0.2f);
        break;
    }

    Ammo() = 10;
    Unk_Slot<I32 (*)(ProcessWeapon*, I32, float)>(this, 0x6a8)(this, pSpawn->m_7c, 1.0f);
    m_flags = (m_flags & ~4) | (pSpawn->m_8a << 2);

    if (sub_06c17c0(this))
    {
        m_pFlameBalls = new Unk_FlameBalls;
        m_pFlameBalls->sub_067d0e0(0x1e);
        m_pFlameBalls->m_weaponId = m_weaponId;
    }
    else
        m_pFlameBalls = NULL;
    return 0;
}

// @func 0x0067d0e0
void Unk_FlameBalls::sub_067d0e0(U32 max)
{
    m_max = max;
    m_pBalls = new Unk_FlameBall[max];
    m_count = 0;
    m_pProbes = NULL;
    m_elapsed = 0.0f;
    m_numTargets = 0;
}

// INFERRED helper (inlined): move a pointer into [lo, hi).
template <class T>
static inline void Unk_RelocatePtr(T*& p, I64 delta, uintptr_t lo, uintptr_t hi)
{
    const uintptr_t v = (uintptr_t)p;
    if (v < hi && v >= lo && v)
        p = (T*)(v + delta);
}

// @func 0x0067d130
void ProcessWeapon::vf_10(I64 delta, uintptr_t lo, uintptr_t hi)
{
    ProcessWeaponBase::vf_10(delta, lo, hi);
    if (m_pFlameBalls) {
        m_pFlameBalls->sub_067d1a0(delta, lo, hi);
        Unk_RelocatePtr(m_pFlameBalls, delta, lo, hi);
    }
}

// @func 0x0067d1a0
void Unk_FlameBalls::sub_067d1a0(I64 delta, uintptr_t lo, uintptr_t hi)
{
    Unk_RelocatePtr(m_pBalls, delta, lo, hi);
}

// @func 0x0067d1c0
void ProcessWeapon::vf_158()
{
    sub_0a7f5c0(m_hFlameProcess.m_pRec, m_hFlameProcess.m_id);
    ProcessWeaponBase::vf_158();
}

// @func 0x0067d1f0
void ProcessWeapon::vf_6a0(Unk_WeaponItemInfo* pOut)
{
    ProcessWeaponBase::vf_6a0(pOut);
    pOut->m_24 = m_specialAmmo;
}

// @func 0x0067d220
// Net games: hands the weapon to the net game manager when its colour replaces a material.
void sub_067d220(Process* pWeapon)
{
    if (!Unk_NetGame())
        return;
    const StringId32 tableId = sub_06c1220(pWeapon) == 1 || sub_06c1220(pWeapon) <= 2 ? 0xe77d8fba : 0xa94f33c0;
    const Unk_WeaponColorTable* pTable = (const Unk_WeaponColorTable*)LookupPointerOrDefault(tableId, NULL);
    if (!pTable)
        return;
    const U32 index = ((ProcessWeapon*)pWeapon)->field_712;
    if (index >= pTable->m_count)
        return;
    const Unk_WeaponColor& color = pTable->m_pColors[index];
    if ((*color.m_pMaterialA != 0) | *color.m_pMaterialB)
        sub_03fe1b0(g_15d5d40, pWeapon);
}

// @func 0x0067d2b0 sym=_ZN13ProcessWeaponD2Ev
// @func 0x0067d430 sym=_ZN13ProcessWeaponD0Ev
ProcessWeapon::~ProcessWeapon()
{
    if (Unk_Resolve(m_hSound))
        sub_0a7f5c0(m_hSound.m_pRec, m_hSound.m_id);
    Unk_ClearHandle(m_hSound);
    for (int i = 0; i < 4; i++)
        Unk_KillParticle(m_particles[i], false);
    Unk_KillParticle(m_flame, false);
}

// @func 0x0067d450
// Attach system of the weapon: one point, the grip.
void ProcessWeapon::vf_378(U64)
{
    sub_0a04e30((Unk_AttachSystem*)sub_07e05f0(this), 1);
    const Unk_FaArtDef* pArt = ArtDef();
    if (!pArt)
        return;
    const I32 found = sub_07e00e0(this, pArt->m_78);
    m_gripJoint = found;
    const I32 limit = Unk_At<const U16>(*(const void* const*)sub_09f88d0(sub_07dcc00(this)), 0xc);
    if (found > limit)
        m_gripJoint = 0;

    Unk_AttachSystem* pAttach = (Unk_AttachSystem*)sub_07e05f0(this);
    const I32 joint = m_gripJoint;
    const Unk_AttachPointSpec spec(0x38bcbb1f, joint, sub_067bad0());
    sub_0a05200(pAttach, &spec);
}

// @func 0x0067d650
// Animation and player events; the roles in the comments are [I].
void ProcessWeapon::vf_78(Unk_Event* pEvent)
{
    switch (pEvent->m_message)
    {
    case 0xea149113:                     // magazine out of the weapon
        m_flags &= ~1;
        break;
    case 0xf9e8248c:                     // shells in the other order
        m_flags = (m_flags & 0xf9ff) | 0x400;
        break;
    case 0x075166b4:                     // fire effects only
        sub_067e130(0, NULL, pEvent->m_numParams > 0 && *(const U8*)&pEvent->m_params[0] != 0);
        m_flags |= 0x100;
        break;
    case 0x277ec646:
        m_flags |= 0x100;
        break;
    case 0x441d9028:                     // drop the magazine
        m_flags |= 8;
        break;
    case 0x4968500b:                     // eject a shell
        sub_067e6c0();
        break;
    case 0x6d2876ff:                     // drop a magazine at the shell joint
        if (m_weaponId == 0x25be4291)
            m_flags |= 0x10;
        break;
    case 0x8932683e:                     // set the ammo
    {
        const Unk_BoxedValue* pParam = pEvent->m_numParams > 0 ? &pEvent->m_params[0] : &g_17697c0;
        const I32 count = *(const I32*)pParam;
        SetAmmo(count, vf_6c0());
        break;
    }
    case 0xbeb92e21:                     // dry fire
    {
        const Unk_Vec4 pos = vf_728().m_pos;
        sub_067df50(&pos);
        break;
    }
    case 0x18d489fd:
        m_748 |= 2;
        break;
    case 0xd6ab6417:                     // put back to an attach point of the holder
        if (pEvent->m_numParams > 0)
        {
            const U32 id = sub_0bed100((const BoxedValue*)&pEvent->m_params[0], 0);
            const U8 slot = sub_07d4ae0(id).m_value;
            sub_07d47f0((NdGameObject*)Unk_HolderOf(this), slot);
        }
        m_attachIndex = 0xff;
        m_flags &= 0xf9fe;
        break;
    case 0xe9b9a992:                     // eject the shells of the shots fired
        m_flags |= 0x40;
        break;
    case 0xc0e23ece:                     // show the shells
        m_flags |= 0x200;
        break;
    case 0xca94f99b:                     // magazine in the weapon
        m_flags |= 1;
        break;
    case 0x2495aa28:                     // the hand lets the magazine go
        m_attachIndex = 0xff;
        break;
    case 0x1b6bc2a9:                     // change hands
    {
        const U32 id = sub_07d5f30();
        if (id)
        {
            const U8 slot = sub_07d4ae0(id).m_value;
            sub_07d47f0((NdGameObject*)Unk_HolderOf(this), slot);
        }
        break;
    }
    case 0x2d8d0581:                     // the other hand takes the magazine
        if (m_magazineJoint >= 0)
        {
            const Locator loc = *Unk_JointLocator(this, m_magazineJoint);
            m_prevMagazine = sub_07e5f20(this, &loc);
            void* pAttach = sub_07e05f0(Unk_HolderOf(this));
            const U32 id = sub_07d5f30();
            if (pAttach && id)
            {
                sub_0a053b0(pAttach, &m_attachIndex, id);
                m_gripOffset = Unk_InverseCompose(GetLocator(pAttach, m_attachIndex), loc);
                m_flags &= ~1;
            }
        }
        break;
    case 0x103b61ee:                     // (BoundFrame*, ?, velocity, surface): sound of a moved magazine
        if (const Unk_FaArtDef* pArt = ArtDef())
        {
            const BoxedValue* pNone = (const BoxedValue*)&g_17697c0;
            const BoxedValue* pParams = (const BoxedValue*)pEvent->m_params;
            BoundFrame* pFrame = (BoundFrame*)(pEvent->m_numParams > 0 ? &pParams[0] : pNone)->GetPointer();
            const Unk_Vec4* pVel = *(const Unk_Vec4* const*)(pEvent->m_numParams > 2 ? &pParams[2] : pNone);
            const U8* pSurface = (const U8*)(pEvent->m_numParams > 3 ? &pParams[3] : pNone);
            const float speed = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(pVel->m, pVel->m)));
            if (!((double)speed > 1e-5))
                break;
            const I32 surface = *pSurface;
            const void* pNames = LookupPointer(0xc74021cf);
            if (!pNames)
                break;
            StringId32 sound = pArt->m_38;
            const char* name = sub_0926920(surface, pNames, false);
            if (name && *name)
            {
                char suffix[0x80];
                snprintf(suffix, sizeof(suffix), "-%s", name);
                suffix[0x7f] = 0;
                sound = sub_0be8610(sound, suffix, true);
            }
            Unk_SoundInfo info;
            sub_0703250(info.Get(), sound, pFrame->GetLocatorWs().m_pos, 0);
            const Unk_ProcessHandle hSound = Unk_HandleOf(info.Spawn());
            const float t0 = (speed - pArt->m_48) / (pArt->m_4c - pArt->m_48);
            const float t1 = t0 > 0.0f ? t0 : 0.0f;
            const float t = t1 < 1.0f ? t1 : 1.0f;
            Unk_BoxedValue volume;
            *(float*)&volume.m_value = t * pArt->m_44 + (1.0f - t) * pArt->m_40;
            volume.m_type = 6;
            Unk_SendTo(0x19fe6d8, hSound, volume, Unk_BoxNone());
        }
        break;
    default:
        ProcessWeaponBase::vf_78(pEvent);
        break;
    }
}

// @func 0x0067df50
// Dry fire: noise, script message and sound; the flag 0x80 stays until the weapon is reloaded.
void ProcessWeapon::sub_067df50(const Unk_Vec4* pPos)
{
    m_flags |= 0x80;
    const Unk_FaArtDef* pArt = ArtDef();
    if (pArt && pArt->m_d0)
    {
        sub_01d0bb0(0xb3a44976, pPos, Unk_HolderOf(this), (I32)0, 1.0f);
        Unk_Broadcast(0xb3a44976, 0);

        Unk_SoundInfo info;
        if (sub_06c1a20())
        {
            vf_728();                    // result unused in the original
            sub_0703250(info.Get(), pArt->m_d0, *pPos, 0);
        }
        else
            sub_0702e10(info.Get(), pArt->m_d0, Unk_HandleOf(this), 0, 0x38bcbb1f, 2);
        info.Spawn();
    }
    vf_700();
}

// @func 0x0067e130
// What a shot shows: particle effects, light, sound and the fire animation of the weapon.
void ProcessWeapon::sub_067e130(I32 playerIndex, const Locator* pLoc, bool b)
{
    NdGameObject* pHolder = (NdGameObject*)Unk_HolderOf(this);
    if (!m_shotPending)
    {
        const Locator base = (pHolder ? pHolder : this)->m_boundFrame.GetLocatorWs();
        m_muzzleRel = Unk_InverseCompose(base, vf_728());
    }
    const Unk_FaArtDef* pArt = ArtDef();
    if (!pArt)
        return;
    if (pHolder)
        pHolder->vf_2b8(0);

    const Locator muzzle = pLoc ? *pLoc : vf_728();
    vf_790(playerIndex, &muzzle, false);

    BoundFrame frame(m_muzzle);
    frame.sub_0a7c150(Unk_Binding((const RigidBody*)(uintptr_t)vf_658()));

    U32 lightId;
    if (Unk_At<const U8>(g_172db10, 0x2d0) != 0)
        lightId = pArt->m_a4;
    else if (Unk_At<const U32>(g_15f5110, 0xc4) != 0)
        lightId = Unk_At<const U32>(g_15f5110, 0xc4);
    else
        lightId = (m_748 & 1) ? pArt->m_a8 : pArt->m_a4;
    if (lightId)
    {
        const Unk_DynLightDesc* pDesc = (const Unk_DynLightDesc*)LookupPointer(lightId);
        DynamicGameLight* pLight = sub_0a69860(Unk_At<const U64>(g_156a480, 0x28), &frame, pDesc);
        if (pLight)
        {
            // Light colour times the tint (rgb * intensity) of the player's view; w = 0.
            const float* pTint = &Unk_At<const float>(g_1a85e50, (U64)(U32)playerIndex * 0x1110 + 0x9b0);
            const __m128 color = _mm_set_ps(0.0f, pDesc->m_04[3], pDesc->m_04[2], pDesc->m_04[1]);
            const __m128 tint = _mm_mul_ps(Unk_Float3(pTint), _mm_set1_ps(pTint[3]));
            _mm_storeu_ps(&Unk_At<float>(pLight, 0xc8), _mm_mul_ps(color, _mm_blend_ps(tint, _mm_setzero_ps(), 8)));
        }
    }

    bool running = false;
    if (sub_06c17c0(this))
        running = Unk_Resolve(m_hSound) != NULL;
    else if (sub_06c1730(this) && pArt->m_c8 && Unk_Resolve(m_hSound))
    {
        running = true;
        if (sub_06c1730(this))
            sub_0682360();
    }
    if (!running)
        m_hSound = sub_0681cb0(b);

    m_sinceShot = 0.0f;
    m_framesSinceShot = 0;
    const U32 anim = sub_06c2960();
    Unk_AnimSimpleLayer* pLayer = sub_09f9d20(sub_07dcc00(this), 0x7339d08c);
    if (anim && pLayer)
    {
        Unk_AnimSimplePlayParams params;
        params.m_17 = sub_06c0650();
        sub_09e1050(pLayer, anim, &params);
        m_animId = sub_06bfcd0();
    }
}

// @func 0x0067e6c0
// Eject one shell; not while the camera g_158a9b0 (aiming [I]) answers its slot +0x1f0 with true.
void ProcessWeapon::sub_067e6c0()
{
    if (!g_15203cc || (!g_160e6f0 && !(m_748 & 1)))
        return;
    const Unk_CameraConfig* pConfig = (const Unk_CameraConfig*)g_158a9b0;
    CameraControl* pCamera = sub_028c7d0(0, &pConfig);
    if (pCamera && pCamera->vf_1f0())
        return;
    const Unk_FaArtDef* pArt = ArtDef();
    if (!pArt || !pArt->m_34)
        return;
    const BoundFrame frame(GetShellEjectLocWs(), Unk_Binding());
    sub_08cffe0(g_16970f0, &frame, pArt->m_34, m_pHandle, field_8c, PROCESSWEAPON_FILE, 0x8d9);
}

// @func 0x0067e940
// The requests of the events: the shells of all shots fired since the last time (at their joints if
// the skeleton has them, else slightly scattered), the magazine, the magazine at joint 0x932b26d3.
void ProcessWeapon::HandleEjectRequests()
{
    const Unk_FaArtDef* pArt = ArtDef();
    if (pArt && (m_flags & 0x40))
    {
        m_flags &= ~0x40;
        const Locator ejectLoc = GetShellEjectLocWs();

        const I16 rotJoint = sub_09c78a0(sub_07dea90(this), 0xdce36f29);
        const __m128 jointRot = rotJoint >= 0
            ? sub_09f6a80((void*)((U8*)sub_07dea90(this) + 0x28), (I32)rotJoint)->m_rot.m : Unk_Identity();

        static const StringId32 s_shellJoints[6] =       // 0x160e5f0 (initialised at run time there)
        {
            0x1a4975f5, 0x040e25f0, 0x094d0329, 0x0d8c1e9e, 0x13cb4e9b, 0x170a532c
        };
        if (m_shells != 0)
        {
            const __m128 rot = ejectLoc.m_rot.m;
            const __m128 pos = _mm_add_ps(UnkQ_Rotate(rot, _mm_set_ps(0.0f, -0.02f, 0.0f, 0.0f)), ejectLoc.m_pos.m);
            const __m128 axisY = Unk_AxisY(rot);
            const __m128 axisZ = Unk_AxisZ(rot);
            for (U32 i = 0; i < m_shells; i++)
            {
                void* pSkel = sub_07dea90(this);
                const I16 joint = sub_09c78a0(pSkel, s_shellJoints[vf_6b8() + i]);
                Locator loc;
                if (joint >= 0)
                {
                    loc.m_pos = sub_09f6a80((void*)((U8*)sub_07dea90(this) + 0x28), (I32)joint)->m_pos;
                    loc.m_rot.m = jointRot;
                }
                else
                {
                    loc.m_pos.m = pos;
                    const float x = sub_0c6f700() * 0.05f + -0.05f;
                    const float y = sub_0c6f700() * 0.05f + -0.05f;
                    const float z = sub_0c6f700() * 0.05f + -0.05f;
                    const Unk_Vec4 dir(_mm_add_ps(_mm_set_ps(y, z, y, x), axisZ));
                    loc.m_rot = sub_0c6e230(dir, Unk_Vec4(axisY), true);
                }
                const BoundFrame frame(loc, Unk_Binding((const RigidBody*)(uintptr_t)vf_658()));
                if (i == 0)
                    sub_08cffe0(g_16970f0, &frame, pArt->m_34, m_pHandle, field_8c, PROCESSWEAPON_FILE, 0x2a8);
                else
                    sub_08cffe0(g_16970f0, &frame, pArt->m_34, NULL, 0, PROCESSWEAPON_FILE, 0x2ac);
            }
        }
        m_shells = 0;
    }

    if (m_flags & 8)
    {
        m_flags = (m_flags & ~9) | 1;
        if (pArt && m_magazineJoint >= 0 && pArt->m_18 && *pArt->m_18)
        {
            Locator loc = sub_067f370(false);
            Unk_MagazineSpawn data;
            data.m_pWeapon = this;
            data.m_18 = sub_06c11b0(this);
            data.m_artId = StringToStringId(pArt->m_18, true);
            const Unk_Vec4 vel(UnkQ_Rotate(m_boundFrame.GetLocatorWs().m_rot.m, pArt->m_60.m));
            data.m_velocity.m = _mm_add_ps(m_magazineVel.m, sub_07e5b40(this, &vel, 0).m);
            Unk_SpawnInfo_14ed1f0 info(0xa58e383f, this, &loc, &data);
            sub_0a80bb0(&info, NULL);
        }
    }

    if (m_flags & 0x10)
    {
        m_flags &= ~0x10;
        if (pArt && pArt->m_18 && *pArt->m_18)
        {
            Unk_MagazineSpawn data;
            data.m_artId = StringToStringId(pArt->m_18, true);
            data.m_pWeapon = this;
            data.m_18 = sub_06c11b0(this);
            const I16 shellJoint = sub_09c78a0(((Unk_JointModAnimControl*)sub_07dcc00(this))->m_pAnimData, 0x932b26d3);
            RECON_ASSERT(shellJoint >= 0, "shellJoint >= 0", PROCESSWEAPON_FILE, "HandleEjectRequests", 0x2d1);
            Locator loc = *Unk_JointLocator(this, shellJoint);
            const Unk_Vec4 vel(UnkQ_Rotate(loc.m_rot.m, pArt->m_60.m));
            const Unk_Vec4 velPlatform = sub_07e5b40(this, &vel, 0);
            const Unk_Vec4 velBody = sub_07d5330();
            data.m_velocity.m = _mm_add_ps(sub_07e5b40(this, &velBody, 1).m, velPlatform.m);
            Unk_SpawnInfo_14ed1f0 info(0xa58e383f, this, &loc, &data);
            sub_0a80bb0(&info, NULL);
        }
    }
}

// @func 0x0067f2b0
Locator ProcessWeapon::GetShellEjectLoc()
{
    const Unk_FaArtDef* pFaArtDef = ArtDef();
    RECON_ASSERT(pFaArtDef, "pFaArtDef", PROCESSWEAPON_FILE, "GetShellEjectLoc", 0x510);
    const __m128 scale = Unk_At<const Unk_Vec4* const>(sub_07dcab0(this), 0x30)->m;
    return Locator(_mm_add_ps(_mm_mul_ps(Unk_Float3(pFaArtDef->m_100), scale), _mm_setzero_ps()), Unk_Identity());
}

// @func 0x0067f370
// World locator of the magazine: in the hand, at its joint, or the weapon's own.  prev: with the hand
// where the holder's platform was in the last frame.
Locator ProcessWeapon::sub_067f370(bool prev)
{
    if (m_attachIndex != 0xff)
    {
        Locator hand = GetLocator(sub_07e05f0(Unk_HolderOf(this)), m_attachIndex);
        if (prev)
        {
            const RigidBody* pPlatform = sub_07e49a0((NdGameObject*)Unk_HolderOf(this));
            if (pPlatform)
                hand = Unk_Compose(pPlatform->m_locPrev, Unk_InverseCompose(pPlatform->m_loc, hand));
        }
        return Unk_Compose(hand, m_gripOffset);
    }
    if (m_magazineJoint >= 0)
        return *Unk_JointLocator(this, m_magazineJoint);
    return m_boundFrame.GetLocatorWs();
}

// INFERRED helper (inlined twice): replace two materials on every lod of every mesh.
static inline void Unk_ReplaceMaterials(ProcessWeapon* w, const char* a, const char* toA, const char* b, const char* toB)
{
    const I32 count = Unk_At<const I32>(sub_07e0050(w), 0x20);
    for (I32 i = 0; i < count; i++)
    {
        Unk_DrawControlMesh& mesh = Unk_At<Unk_DrawControlMesh*>(sub_07e0050(w), 0x18)[i];
        for (I64 lod = 0; lod < mesh.m_availableLods; lod++)
        {
            sub_0afb9e0(mesh.m_lods[lod].m_pInstance, a, toA);
            sub_0afb9e0(mesh.m_lods[lod].m_pInstance, b, toB);
        }
    }
}

// @func 0x0067f780
// Net colour field_712 of the weapon: the definition's two materials are replaced by those of the
// colour table (empty names: kept); 0xff puts the originals back.
void ProcessWeapon::sub_067f780()
{
    if (!sub_06bfbf0(this) || g_151f734[0xb2])
        return;
    const char* pMaterialA = Unk_At<const char* const>(sub_06bfbf0(this), 0xd8);
    const char* pMaterialB = Unk_At<const char* const>(sub_06bfbf0(this), 0xe0);
    if (field_712 == 0xff)
    {
        Unk_ReplaceMaterials(this, pMaterialA, pMaterialA, pMaterialB, pMaterialB);
        return;
    }

    StringId32 tableId = 0xa94f33c0;
    if (sub_06c1220(this) > 0)
        tableId = sub_06c1220(this) < 3 ? 0xe77d8fba : 0xa94f33c0;
    const Unk_WeaponColorTable* pTable = (const Unk_WeaponColorTable*)LookupPointerOrDefault(tableId, NULL);
    if (!pTable)
        return;
    const U32 index = field_712;
    if (index >= pTable->m_count)
        return;
    const char* toA = pTable->m_pColors[index].m_pMaterialA;
    const char* toB = pTable->m_pColors[index].m_pMaterialB;
    if (*toA == 0 || *pMaterialA == 0)
        toA = pMaterialA;
    if (*toB == 0 || *pMaterialB == 0)
        toB = pMaterialB;
    Unk_ReplaceMaterials(this, pMaterialA, toA, pMaterialB, toB);
}

// @func 0x0067f9b0
// In state 0xc82fa912 the magazine joint is moved to the hand that holds the magazine.
void ProcessWeapon::vf_348()
{
    const U32 state = sub_0a7f240(this);
    NdAttachableObject::vf_348();
    if (state != 0xc82fa912)
        return;
    Unk_JointModAnimControl* pAnimControl = (Unk_JointModAnimControl*)sub_07dcc00(this);
    Unk_AnimDataSub28* pJoints = (Unk_AnimDataSub28*)sub_09f88d0(pAnimControl);
    if (m_attachIndex == 0xff || m_magazineJoint < 0)
        return;
    const Locator magazine = sub_067f370(true);
    const I32 joint = m_magazineJoint;
    Unk_AnimJointSqt sqt;   // frame order: sqt above own [V 0x67fa2a, 0x67fa41]
    const Locator own = m_boundFrame.GetLocatorWs();
    sub_09dd2d0(pJoints, &sqt, joint, &magazine, &own);
    sub_09f7160(pJoints, m_magazineJoint, (const Unk_AnimJointXform*)&sqt);
    pAnimControl->m_pAnimData->SetStateA(1, 2);
}

// @func 0x0067fa90
// After the animation: magazine velocity, eject requests, the pending shot, the muzzle effects, and
// the end of continuous fire and of looping sounds.
void ProcessWeapon::vf_350()
{
    m_updateFrame = field_b0->m_frame;
    if (sub_0a7f240(this) != 0xc82fa912)
    {
        m_flags &= 0xffa7;
        ProcessWeaponBase::vf_350();
        return;
    }

    if (sub_08e41b0() > 1e-4f)
    {
        const Locator magazine = sub_067f370(true);
        const Locator local = sub_07e5f20(this, &magazine);
        const __m128 d = _mm_sub_ps(local.m_pos.m, m_prevMagazine.m_pos.m);
        m_magazineVel.m = _mm_mul_ps(UnkV_RecipNR(_mm_set1_ps(sub_08e41b0())), d);
        m_prevMagazine = local;
    }
    HandleEjectRequests();
    ProcessWeaponBase::vf_350();

    if (m_shotPending)
    {
        if (!(m_fireInfo.m_58 & 4))
        {
            m_fireInfo.m_dir.m = _mm_mul_ps(Unk_AxisZ(vf_728().m_rot.m), _mm_set1_ps(1000.0f));
            m_fireInfo.m_58 |= 4;
        }
        I32 playerIndex = 0;
        if (m_fireInfo.m_58 & 8)
        {
            // The type is tested on the resolved process, the index read from a second access.
            const Process* pShooter = Unk_Resolve(m_fireInfo.m_hShooter);
            if (pShooter && pShooter->field_30 == 0xa5a63e9b)          // the player
                playerIndex = Unk_At<const I32>(Unk_ProcessFromHandleNoCheck(m_fireInfo.m_hShooter.m_pRec), 0x27d4);
        }
        sub_06800c0(playerIndex, &m_fireInfo);
    }

    m_muzzle.SetLocatorWs(vf_728());
    bool any = false;
    for (int i = 0; i < 4; i++)
    {
        if (Unk_ParticleAlive(m_particles[i]))
        {
            sub_08cf1b0(g_16970f0, &m_particles[i], &m_muzzle);
            any = true;
        }
    }
    if (any && g_160e6f1)
        vf_728();                        // result unused in the original (debug drawing [I])

    if (sub_06c17c0(this))
    {
        if (m_fireStart != 0)
        {
            if (m_flags & 0x100)
                UpdateContinuousFire();
            else
                StopContinuousFire();
        }
        else if (m_flameKill > 0.0f)
        {
            m_flameKill -= GetProcessDeltaTime();
            if (0.0f >= m_flameKill)
                sub_0a7f5c0(m_hFlameProcess.m_pRec, m_hFlameProcess.m_id);
        }
    }
    else if (sub_06c1730(this))
    {
        float limit = 6.0f;
        if (!(m_flags & 2))
        {
            const float rate = Unk_Slot<float (*)(ProcessWeapon*, Unk_TextLinePrinter*)>(this, 0x720)(this, NULL);
            limit = rate + rate;
        }
        if (m_sinceSound >= limit && Unk_Resolve(m_hSound))
        {
            Unk_SendTo(0xc799f880, m_hSound, Unk_BoxNone(), Unk_BoxNone());
            Unk_ClearHandle(m_hSound);
        }
    }
    m_flags &= ~0x100;
}

// @func 0x006800c0
// Emit a shot.  With flag 1 the projectile starts on the camera's line, 0.3 behind the point next to
// the muzzle, else at the muzzle.
void ProcessWeapon::sub_06800c0(I32 playerIndex, Unk_WeaponFireInfo* pInfo)
{
    m_748 = (m_748 & ~1) | pInfo->Flag(3);
    const Locator muzzle = sub_0682f40();
    m_flags |= 0x100;

    if (sub_06c17c0(this))
    {
        if (m_fireStart == 0)
            StartContinuousFire(playerIndex, &muzzle, (pInfo->m_58 & 0x4000) != 0);
        m_shotPending = 0;
        return;
    }

    sub_067e130(playerIndex, &muzzle, false);
    m_shotPending = 0;

    if (const Process* pTarget = Unk_Resolve(pInfo->m_hTarget))
    {
        const Process* pShooter = Unk_Resolve(pInfo->m_hShooter);
        const Unk_ProcessHandle hTarget = Unk_HandleOf(pTarget);
        Unk_BoxedValue p0;
        sub_0becb20((BoxedValue*)&p0, Unk_HandleOf(pShooter));
        Unk_SendTo(0xa34f0a8f, hTarget, p0, Unk_BoxNone());
    }

    Unk_Vec4 from = muzzle.m_pos;
    if (pInfo->m_58 & 1)
    {
        const Locator camera = sub_074a020(playerIndex);
        __m128 eye = camera.m_pos.m;
        pInfo->m_dir.m = Unk_AxisZ(camera.m_rot.m);
        pInfo->m_58 |= 4;
        if (Character* pPlayer = GetPlayer(playerIndex))
        {
            const Locator shift = Unk_At<const Unk_NdPlayerCollision>(pPlayer, 0x1e30).sub_07fb320(false);
            eye = _mm_add_ps(eye, shift.m_pos.m);
            pInfo->m_dir.m = UnkQ_Rotate(shift.m_rot.m, pInfo->m_dir.m);
        }
        const __m128 dir = pInfo->m_dir.m;
        const __m128 n = UnkV_Dot3(dir, dir);
        const __m128 t = _mm_mul_ps(UnkV_Dot3(_mm_sub_ps(muzzle.m_pos.m, eye), dir), UnkV_RecipNR(n));
        const __m128 p = _mm_add_ps(eye, _mm_mul_ps(dir, _mm_max_ps(_mm_setzero_ps(), t)));
        const __m128 unit = UnkV_NormalizeOr(dir, n, _mm_set_ps(0.0f, 1.0f, 0.0f, 0.0f));
        from.m = _mm_sub_ps(p, _mm_mul_ps(unit, _mm_set1_ps(0.3f)));
    }

    Unk_WeaponFireInfo info = *pInfo;
    ProjectileEmission(playerIndex, &info, &from, &muzzle.m_pos, pInfo->Flag(5) != 0);
    sub_0681940();
}

// Remaining overrides corresponding to incomplete base slots are given as free
// functions taking an explicit this argument. [V] vtable 0x14cc9e8.
#include <string.h>
using FireVec=Unk_Vec4;
template<typename R,class...A> static inline R FireSlot(void* self,int n,A... args) {
    return Unk_Slot<R(*)(void*,A...)>(self,n)(self,args...);
}
static I32 FireFrame() { return Unk_At<I32>(sub_0a74fc0(),0x10); }
I32 RestrictAmmoCount(I32,U32,Unk_ProcessHandleRec*,U32);
I32 RollAmmoDropTable(const Unk_AmmoDropList*,U32);

// @func 0x00681c10
void Unk_FlameBalls::sub_0681c10(const Unk_FlameBall* ball) {
    U32 i=m_count;
    if (i<m_max-1) ++m_count;
    m_pBalls[i]=*ball;
    m_pBalls[i].m_probe=-1;
}

// @func 0x00681c70
bool ProcessWeapon_vf_6c8(ProcessWeapon* w) {
    // Q14: Compare the loaded ammo count with each class-specific threshold.
    const U32 id = sub_06c0f30(w);
    const auto ammo = w->Ammo();
    return id == 0xbae7bafd ? ammo < 50 : ammo <= 0;
}

// @func 0x006825c0
I32 sub_06825c0(U32 id) {
    auto def=(const Unk_FaGameplayDef*)sub_06bf260(id);
    if (!def || !def->m_ammoId) return -1;
    I32 n=RollAmmoDropTable(def->m_80,id);
    const U32 ammo=def->m_ammoId;
    auto h=Unk_NetGame() ? Unk_ProcessHandle{} : sub_04aac00(0);
    return RestrictAmmoCount(n,ammo,h.m_pRec,h.m_id);
}

// @func 0x00682630
U32 ProcessWeapon::vf_6b0() {
    auto pDef=GameplayDef();
    RECON_ASSERT(pDef,"pDef",PROCESSWEAPON_FILE,"GetAmmoName",1334);
    return pDef->m_ammoId;
}

// @func 0x00682e40
void ProcessWeapon::sub_0682e40() {
    auto def=ArtDef();
    if (def && !def->m_12c && !sub_0681ab0() && Unk_At<U32>(def,0)!=2) --Ammo();
}

// @func 0x00682e80
void ProcessWeapon::sub_0682e80() {
    if (!sub_06c1850(this)) return;
    if (--m_pumpCount<=0) m_pumpFrame=FireFrame();
    if (vf_6b8()<=0) vf_700();
    auto def=GameplayDef();
    if (def && vf_6f0()==(U32)def->m_0c) vf_700();
}

// @func 0x00682f10
bool ProcessWeapon::sub_0682f10() { return ArtDef() && ArtDef()->m_3c; }

// @func 0x00683150
void* ProcessWeapon::sub_0683150() {
    auto def=ArtDef();
    return def ? LookupPointerOrDefault(def->m_120,nullptr) : nullptr;
}

// @func 0x00684d70
I32 ProcessWeapon_vf_6f0(ProcessWeapon* w) { return w->m_pumpCount; }

// @func 0x00684d80
void ProcessWeapon::vf_6f8() {
    auto def=GameplayDef();
    if (def && m_pumpCount<=0 && FireFrame()-m_pumpFrame>(I32)(def->m_10*300)) m_pumpCount=def->m_0c;
}

// @func 0x00684de0
void ProcessWeapon::vf_700() { m_pumpCount=0; }

// @func 0x00684df0
Locator ProcessWeapon::vf_798() { return m_boundFrame.GetLocatorWs(); }

// @func 0x00684e10
bool ProcessWeapon_vf_710(ProcessWeapon* w) { return w->vf_708(); }

// @func 0x00684e20
void sub_0684e20(void*) {}

// @func 0x00684e30
void* ProcessWeapon_Factory(void*,void* p) {
    if (!p) p=::operator new(sizeof(ProcessWeapon));
    return new(p) ProcessWeapon;
}

// @func 0x00685040
Unk_ProcessStateObj* ProcessWeapon::Active::StateFactory(const Unk_StateRecord* rec,void*) {
    auto state=new(::operator new(sizeof(Active))) Active;
    state->m_pRecord=rec;
    return state;
}

// @func 0x00685070
void ProcessWeapon::vf_58() { sub_0a802a0(this,&g_160e6f8); }

// @func 0x00685080
Unk_ProcessStateObj* ProcessWeapon::Dropped::StateFactory(const Unk_StateRecord* rec,void*) {
    auto state=new(::operator new(sizeof(Dropped))) Dropped;
    state->m_pRecord=rec;
    return state;
}

// @func 0x006850b0
void ProcessWeapon::vf_670() { sub_0a802a0(this,&g_160e718); }

// @func 0x006850c0
I32 sub_06850c0(const Unk_AmmoDropList* list) {
    ScopedTempAllocator temp("",0,"");
    auto weights=new float[list->m_count];
    // Q14: Use this loop form to match the index and address calculation.
    for (U32 i=0;i < U32(list->m_count);++i) weights[i]=list->m_pEntries[i].m_weight;
    return list->m_pEntries[sub_0104b50(0,list->m_count-1,weights,-1)].m_count;
}

// @func 0x00685670
void Unk_FlameBalls::sub_0685670() { m_numTargets=0; }

// @func 0x00685880
I32 ProcessWeapon::vf_770() { return m_attachIndex==g_115ae20.m_value ? m_flags&1 : 2; }

// @func 0x006858b0 sym=_ZN13ProcessWeapon6ActiveD1Ev
// @func 0x006858c0 sym=_ZN13ProcessWeapon6ActiveD0Ev
// ProcessWeapon::Active::~Active is inline in unk/game-weapon.h (empty; the original's derived destructors call the base
// destructor directly); emitted here with the vtable.

// @func 0x006858e0 sym=_ZN13ProcessWeapon7DroppedD2Ev
// @func 0x006858f0 sym=_ZN13ProcessWeapon7DroppedD0Ev
ProcessWeapon::Dropped::~Dropped() {}

// @func 0x00685910
void ProcessWeapon::Dropped::Enter() {
    ProcessWeaponBase::Dropped::Enter();
    auto w=(ProcessWeapon*)m_pOwner;
    for (auto& ref:w->m_particles) Unk_KillParticle(ref,false);
    sub_08ce0a0(g_16970f0, &w->m_flame, true);
    sub_0a7f5c0(w->m_hFlameProcess.m_pRec,w->m_hFlameProcess.m_id);
    w->m_flame.m_p = NULL;
    w->m_flame.m_gen = 0;
}

// @func 0x00685a10
void ProcessWeapon::Dropped::Update() {
    ProcessWeaponBase::Dropped::Update();
    auto w=(ProcessWeapon*)m_pOwner;
    w->m_sinceSound+=GetProcessDeltaTime();
    float timeout=(w->m_flags&2) ? 6.f : FireSlot<float>(w,0x720,(Unk_TextLinePrinter*)nullptr)*2;
    if (sub_06c1730(w) && w->m_sinceSound>=timeout && Unk_Resolve(w->m_hSound)) {
        Unk_SendTo(0xc799f880,w->m_hSound,Unk_BoxNone(),Unk_BoxNone());
        Unk_ClearHandle(w->m_hSound);
    }
}

// Q14: internal linkage, so the constructor is inlined into the static initialiser.
namespace {
// @func 0x00685bb0 sym=_GLOBAL__sub_I_processweapon.cpp
struct Unk_Init662 {
    Unk_Init662() {
        static const char name[]="ProcessWeapon";
        g_160e5e0=0;
        g_160e5e4=150;
        g_160e5e8=g_160e5ec=300;
        g_160e6e0[0]=0;
        g_160e6e0[1]=3;
        g_160e6e0[2]=50;
        g_160e6e0[3]=3;
        U32 id=StringToStringId(name,true);
        sub_0beb8e0(&g_160e650,(void*)name,id,ProcessWeapon_Factory,0x10000,StringToStringId("ProcessWeaponBase",true));
        __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_160e650,g_1520448);
        sub_001b9a0(&g_160e6f8,name,"Active",ProcessWeapon::Active::StateFactory,StringToStringId("Active",true),6);
        sub_001b9a0(&g_160e718,name,"Dropped",ProcessWeapon::Dropped::StateFactory,StringToStringId("Dropped",true),5);
    }
} s_init662;
}  // namespace

// @func 0x00681940
void ProcessWeapon::sub_0681940() {
    auto def=GameplayDef();
    if (!def) return;
    auto noise=m_specialAmmo>0 ? def->m_20 : def->m_1c;
    if (!noise) return;
    auto who=Unk_HolderOf(this);
    auto pos=sub_01a5a10((Character*)who,true);
    sub_01d0bb0(noise,&pos,who,(I32)0,1.f);
    Unk_Broadcast(noise,who ? who->field_a8 : 0);
}

// @func 0x00681ab0
bool ProcessWeapon::sub_0681ab0() {
    bool unlimited=false;
    if (Unk_HolderOf(this) && Unk_At<U32>(Unk_HolderOf(this),0x30)==0xa5a63e9b)
        unlimited=(g_15f5110[0x39] && sub_06c11b0(this)==5) ||
            g_15f5110[0x3d] || g_15f5110[0x3a] ||
            (Unk_At<U32>(this,0x30)==0xc3792632 && !g_15198f8.sub_00727f0());
    return !sub_037cd90() && unlimited;
}

// @func 0x00682360
void ProcessWeapon::sub_0682360() {
    if (auto sound=Unk_Resolve(m_hSound)) {
        if (m_flags&2) Unk_SendTo(0x1d93c87d,Unk_HandleOf(sound),Unk_BoxU32(2,2),Unk_BoxNone());
        m_sinceSound=0;
    }
}
U32 sub_004d610();
bool sub_004e430(U32,U32,bool*);

// @func 0x00682490
I32 ProcessWeapon_vf_6a8(ProcessWeapon* w,I32 count,float scale) {
    if (count<0) {
        bool single=false;
        auto flag=sub_004d610();
        if (!sub_004e430(flag,sub_06c0f30(w),&single)) {
            sub_0a7f5b0(w);
            return 0;
        }
        count=single ? 1 : sub_06825c0(sub_06c0f30(w));
        if (!count) sub_0a7f5b0(w);
        if (count<0) count=0;
    }
    I32 n=(I32)(count*scale);
    I32 limit=w->vf_6c0();
    w->Ammo()=(I16)(n<limit ? n : limit);
    return n-w->Ammo();
}

// @func 0x00684930
float ProcessWeapon_vf_720(ProcessWeapon* w,Unk_TextLinePrinter* printer) {
    auto def=w->ArtDef();
    if (!def) return .2f;
    bool alt=w->m_altFireRate>=0;
    float rate=alt ? w->m_altFireRate : sub_06c44d0(w);
    if (printer) sub_01e2580(printer,{1,1,1,1},alt ? "%0.2f (Alt Fire Rate)" : "%0.2f (Settings fire rate)",rate);
    U32 sound=Unk_At<U32>(def,0xc8);
    if (Unk_At<U32>(def,0)==1 && sound) {
        U8 ticks=0;
        sub_0700230(&ticks,sound);
        if (ticks) {
            I32 base=(signed char)ticks;
            I32 gap=(I32)(rate*240)-base;
            float adjusted=(base+(gap<0 ? 0 : gap>127 ? 127 : gap))/240.f;
            if (printer && fabsf(adjusted-rate)>0)
                sub_01e2580(printer,{1,1,1,1},"+ %0.2f (Snd correct)",adjusted-rate);
            rate=adjusted;
        }
    }
    return rate;
}
static inline void ReloadClip(ProcessWeapon* w,Process* player,bool single) {
    bool freeAmmo=w->sub_0684ba0(player);
    auto id=w->vf_6b0();
    I32 limit=w->vf_6c0();
    I32 available=player ? FireSlot<I32>(Unk_At<void*>(player,0x11c0),0xa8,id) : 0;
    I32 missing=limit-w->Ammo();
    if (missing<=0 || (available<=0 && !freeAmmo)) return;
    I32 take=single ? 1 : freeAmmo || missing<available ? missing : available;
    if (player && !freeAmmo) FireSlot<void>(Unk_At<void*>(player,0x11c0),0x98,id,take);
    w->SetAmmo((I16)(w->Ammo()+take),limit);
    w->m_flags&=~0x80;
    if (!single) w->m_fuel=1;
}

// @func 0x00684ab0
void ProcessWeapon_vf_6d8(ProcessWeapon* w,Process* player) { ReloadClip(w,player,false); }

// @func 0x00684ba0
bool ProcessWeapon::sub_0684ba0(Process* player) {
    if (m_flags&4) return true;
    if (player) return g_15f5110[0x39] && !sub_037cd90();
    auto holder=Unk_HolderOf(this);
    // Q14: Use a common false return for a missing holder, failed type test or clear flag.
    if (holder && Unk_TypeRecordIsA(holder->field_38,(Unk_TypeRecord*)g_167af58)) {
        if (Unk_At<U8>(holder,0x494)&2) return true;
    }
    return false;
}

// @func 0x00684c90
void ProcessWeapon_vf_6e0(ProcessWeapon* w,Process* player) { ReloadClip(w,player,true); }

// @func 0x00682f40
Locator ProcessWeapon::sub_0682f40() { return Unk_Compose(GetHolderLocator(),m_muzzleRel); }

// @func 0x00684540
Unk_Binding ProcessWeapon::vf_768() {
    if (Unk_HolderOf(this)) return ((NdGameObject*)Unk_HolderOf(this))->m_boundFrame;
    return Unk_Binding();
}
FireVec sub_0c6e230(const FireVec&,const FireVec&,bool);

// @func 0x006846a0
void ProcessWeapon::vf_790(I32 index,const Locator* loc,bool flag) {
    auto def=ArtDef();
    if (!def) return;
    bool special=flag || m_specialAmmo>0;
    U32 effect=special ? def->m_84 : def->m_7c;
    if ((m_748&1) && def->m_80 && !g_15f5110[0x200]) effect=special ? def->m_88 : def->m_80;
    U32 listen=(m_748&1) ? 0 : special ? def->m_90 : def->m_8c;
    m_muzzle=BoundFrame(*loc,vf_768());
    if (sub_06c17c0(this) && m_fireStart) return;
    m_particles[m_nextParticle]=sub_08cffe0(g_16970f0,&m_muzzle,effect,nullptr,0,PROCESSWEAPON_FILE,1964);
    m_nextParticle=(m_nextParticle+1)&3;
    if (!listen) return;
    auto rot=sub_0c6e230(-Unk_At<FireVec>(sub_0aa82a0(index),0x220).m,Unk_UpY(),true);
    auto ref=((Unk_ListenMode*)g_178c858)->sub_0a9d6a0(loc->m_pos,rot,&listen);
    if (def->m_94) sub_08ce1a0(g_16970f0,&ref,def->m_94,def->m_98);
    if (def->m_9c) sub_08ce1a0(g_16970f0,&ref,def->m_9c,def->m_a0);
}

// @func 0x00685170
I32 RollAmmoDropTable(const Unk_AmmoDropList* list,U32) {
    if (!list) {
        sub_0776d40(&g_1642b90,"Unable to find ammo drop table for %s\n","");
        return -1;
    }
    I32 difficulty=g_15198f8.sub_00727f0();
    RECON_ASSERT((U32)difficulty<6,"0 <= difficulty && difficulty < DC::kDifficultySettingCount",
                 PROCESSWEAPON_FILE,"RollAmmoDropTable",2370);
    if (list[difficulty].m_count>0) return sub_06850c0(list+difficulty);
    sub_0776d40(&g_1642b90,"Could not find an ammo drop table for %s corresponding to a difficulty setting of %d\n",
                "",difficulty);
    for (I32 i=difficulty-1;i>=0;--i) if (list[i].m_count>0) return sub_06850c0(list+i);
    for (I32 i=difficulty+1;i<6;++i) if (list[i].m_count>0) return sub_06850c0(list+i);
    return -1;
}

// @func 0x00685430
I32 ProcessWeapon::vf_758(U32* out,I32) {
    I32 n=0;
    if (!m_specialAmmo) out[n++]=0xf35ffc3e;
    if ((m_flags&1) && ArtDef() && ArtDef()->m_58) out[n++]=ArtDef()->m_58;
    if (Unk_At<U8>(sub_06c1040(),0x3b)) out[n++]=0x518af3a8;
    else if (m_weaponId!=0xb46b5641) {
        auto level=Unk_At<signed char>(this,0x705);
        if (Unk_NetGame()) out[n++]=level ? 0x518af3a8 : 0x554bee1f;
        else {
            if (level!=1) out[n++]=0x518af3a8;
            if (level<=1) out[n++]=0x554bee1f;
        }
    }
    if ((m_weaponId==0x6c1ec28e || m_weaponId==0x8229e42a) &&
        (sub_0a7f240(this)==0xff44a856 || sub_0a7f240(this)==0x1a3fd7c7)) out[n++]=0x4dc2bc5c;
    if (Unk_At<U32>(sub_06bfbf0(this),0x10)==0xcfd36bc8 && !(m_flags&0x200)) {
        static const U32 ids[]={0x1a4975f5,0x40e25f0,0x94d0329,0xd8c1e9e,0x13cb4e9b,0x170a532c,0x1a4975f5};
        auto order=ids+((m_flags>>10)&1);
        I32 count=vf_6b8()+m_shells;
        for (I32 i=5;i>=0 && i>=count;--i) out[n++]=order[i];
    }
    return n;
}

// @func 0x00685680
bool Unk_FlameBalls::ApplyTargetDamage(Process* target,Unk_NetAttack* attack,float damage) {
    I32 frame=Unk_At<I32>(Unk_At<void*>(GetContextProcess(),0xb0),0x10);
    auto id=Unk_TypeRecordIsA(target->field_38,g_15c2338) ? Unk_At<U32>(target,0x1024) : target->field_a8;
    U32 i=0;
    while (i<m_numTargets && m_targets[i].m_userId!=id) ++i;
    if (i==m_numTargets) {
        if (i<8) ++m_numTargets;
        else i=0;
        m_targets[i].m_userId=id;
        m_targets[i].m_frac=0;
        m_targets[i].m_total=0;
        m_targets[i].m_frame=frame;
    } else if (m_targets[i].m_frame==frame) return false;
    auto pFaDef=(const Unk_FaGameplayDef*)sub_06bf260(m_weaponId);
    RECON_ASSERT(pFaDef,"pFaDef",PROCESSWEAPON_FILE,"ApplyTargetDamage",2534);
    auto def=pFaDef->m_1d8;
    auto& t=m_targets[i];
    if (frame-t.m_frame>(I32)(def->m_0c*300)) t.m_total=0;
    t.m_frac+=damage;
    I32 whole=(I32)t.m_frac;
    t.m_frac-=whole;
    t.m_total+=whole;
    t.m_frame=frame;
    if (!whole) return false;
    auto& flags=Unk_At<U8>(attack,0x878);
    flags=(flags&~32)|((float)(U32)t.m_total>def->m_08 ? 32 : 0);
    Unk_At<I32>(attack,0xb0)=whole;
    return true;
}

// @func 0x00681cb0
Unk_ProcessHandle ProcessWeapon::sub_0681cb0(bool flag) {
    m_sinceSound=0;
    auto def=ArtDef();
    if (!def) return {};
    bool special=flag || m_specialAmmo>0;
    bool loop=Unk_At<I32>(def,0)>0 && def->m_c8;
    U32 sound=loop ? (special && def->m_cc ? def->m_cc : def->m_c8)
                   : (special && def->m_c4 ? def->m_c4 : def->m_c0);
    Unk_SoundInfo info;
    if (!loop && sub_06c1a20()) {
        auto loc=vf_728();
        sub_07030a0(info.Get(),sound,loc.m_pos,loc.m_rot,0x20);
    } else sub_0702e10(info.Get(),sound,Unk_HandleOf(this),0x20,0x38bcbb1f,2);
    auto p=info.Spawn();
    if (!p) return {};
    auto send=[&](U32 key,U32 value) {
        Unk_SendTo(0x2e0270f5,Unk_HandleOf(p),Unk_BoxU32(key,2),Unk_BoxU32(value,2));
    };
    if (loop) {
        float rate=m_altFireRate>=0 ? m_altFireRate : sub_06c44d0(this);
        U8 ticks=0;
        sub_07015d0((Unk_SfxProcess*)p,&ticks);
        if (!ticks) {
            m_flags&=~2;
            return Unk_HandleOf(p);
        }
        I32 gap=(I32)(rate*240)-(signed char)ticks;
        send(4,m_748&1);
        send(3,gap<0 ? 0 : gap>127 ? 127 : gap);
        send(2,1);
    } else send(4,m_748&1);
    if (!(m_748&1) && def->m_d8>0)
        Unk_SendTo(0x98d1427e,Unk_HandleOf(p),Unk_BoxU32(def->m_e0[field_a8%def->m_d8],6),Unk_BoxNone());
    if (loop) m_flags|=2;
    return Unk_HandleOf(p);
}

static inline void SpendFuel(ProcessWeapon* w,float amount) {
    w->m_fuel-=amount;
    while (w->m_fuel<0) {
        w->m_fuel+=1;
        if (!w->m_freeAmmo && !--w->Ammo()) break;
    }
}
static inline void AppendFlame(ProcessWeapon* w,const Unk_FlameDef* def,bool start,bool stop) {
    Unk_FlameBall b;
    float speed=start ? 0 : def->m_14;
    b.m_life=start ? g_15203e8 : w->sub_06c5280()/speed;
    auto axis=Unk_AxisZ(w->m_muzzle.GetLocatorWs().m_rot.m);
    auto pos=w->m_muzzle.GetLocatorWs().m_pos.m;
    if (start) pos+=axis*_mm_set1_ps(.2f);
    b.m_pos.m=_mm_blend_ps(pos,_mm_set1_ps(start ? g_15203e0 : g_15203d0),8);
    b.m_vel.m=_mm_blend_ps(axis*_mm_set1_ps(speed),_mm_set1_ps(start ? g_15203e4 : speed*g_15203d8),8);
    b.m_origin.m=w->m_muzzle.GetLocatorWs().m_pos.m-axis*_mm_set1_ps(.5f);
    b.m_flags=stop ? 0 : 1;
    b.m_probe=-1;
    auto balls=w->m_pFlameBalls;
    if (!start && w->m_nextBallFrame && balls->m_count) {
        auto& flags=balls->m_pBalls[balls->m_count-1].m_flags;
        flags=(flags&~1)|2;
    }
    balls->sub_0681c10(&b);
}

// @func 0x006814a0
void ProcessWeapon::StartContinuousFire(I32 playerIndex,const Locator* loc,bool freeAmmo) {
    sub_067e130(playerIndex,loc,false);
    m_fireStart=Unk_At<I32>(g_1524a70.field_18,0x58);
    m_freeAmmo=freeAmmo;
    sub_0681940();
    auto art=ArtDef();
    if (art && art->m_bc) {
        sub_0a7f5c0(m_hFlameProcess.m_pRec,m_hFlameProcess.m_id);
        auto at=m_muzzle.GetLocatorWs();
        Unk_SpawnInfo_14ed1f0 info(0x18ae0208,this,&at);
        auto& data=Unk_At<void*>(&info,0x28);
        data=LookupPointerOrDefault(art->m_bc,nullptr);
        if (data)
            if (auto obj=(NdLocatableObject*)sub_0a80bb0(&info,nullptr)) {
                obj->sub_07cddc0(BoundFrame(at,Unk_Binding(FireSlot<RigidBody*>(this,0x658))));
                m_hFlameProcess=Unk_HandleOf(obj);
            }
    }
    if (!(m_748&1)) return;
    auto def=GameplayDef();
    if (def && def->m_1d8 && !sub_0681ab0()) SpendFuel(this,ArtDef()->m_b0*def->m_1d8->m_00);
    RECON_ASSERT(m_pFlameBalls,"m_pFlameBalls",PROCESSWEAPON_FILE,"StartContinuousFire",1008);
    AppendFlame(this,nullptr,true,false);
    m_pFlameBalls->m_damage=(def->m_1d8->m_04*(1.f/30))*sub_06c5510();
    m_pFlameBalls->m_1bc=def->m_1d8->m_10;
    m_pFlameBalls->m_upgrades=Unk_At<Unk_WeaponUpgrades>(this,0x700);
    if (sub_06c0f30(this)==0xd5078efe) {
        sub_04f6120(g_15eed78,0xac177e4c);
        sub_04f5930(g_15eed78,0xd5078efe);
    }
}

// @func 0x006810d0
void ProcessWeapon::StopContinuousFire() {
    m_fireStart=0;
    Unk_KillParticle(m_flame,true);
    if (Unk_Resolve(m_hFlameProcess)) m_flameKill=1;
    if (Unk_Resolve(m_hSound)) {
        Unk_SendTo(0xc799f880,m_hSound,Unk_BoxNone(),Unk_BoxNone());
        Unk_ClearHandle(m_hSound);
    }
    auto def=GameplayDef();
    RECON_ASSERT(m_pFlameBalls,"m_pFlameBalls",PROCESSWEAPON_FILE,"StopContinuousFire",1179);
    if (m_nextBallFrame && m_pFlameBalls->m_count) AppendFlame(this,def->m_1d8,false,true);
    m_nextBallFrame=0;
}
static Locator FlameLocator(ProcessWeapon* w) {
    auto loc=w->vf_728();
    auto camera=sub_074a020(0);
    auto d=Unk_AxisZ(camera.m_rot.m)*_mm_set1_ps(100.f)+camera.m_pos.m-loc.m_pos.m;
    auto dir=UnkV_NormalizeOr(d,UnkV_Dot3(d,d),Unk_AxisZ(loc.m_rot.m));
    loc.m_rot=sub_0c6e230(dir*_mm_set1_ps(20.f),Unk_UpY(),true);
    return loc;
}

// @func 0x00680620
void ProcessWeapon::UpdateContinuousFire() {
    auto art=ArtDef();
    auto frame=Unk_At<I32>(g_1524a70.field_18,0x58);
    if (frame-m_fireStart<(I32)(art->m_b0*300)) return;
    auto aim=[&]() { return FireSlot<bool>(g_156a488,0x50) && (m_748&1); };
    if (!m_flame.m_p || !m_flame.m_gen) {
        U32 fx=(m_748&1) ? art->m_b8 : art->m_b4;
        if (fx) {
            auto spawn=[&](const BoundFrame& f,int line) {
                auto h=Unk_HandleOf(Unk_HolderOf(this));
                m_flame=sub_08cffe0(g_16970f0,&f,fx,h.m_pRec,h.m_id,PROCESSWEAPON_FILE,line);
            };
            if (aim()) spawn(BoundFrame(FlameLocator(this),Unk_Binding()),1066);
            else spawn(m_muzzle,1070);
        }
    }
    if (Unk_ParticleAlive(m_flame)) {
        if (aim()) {
            auto loc=FlameLocator(this);
            sub_08cf040(g_16970f0,&m_flame,loc.m_pos,loc.m_rot);
        } else sub_08cf1b0(g_16970f0,&m_flame,&m_muzzle);
        float fill=vf_6b8()/100.f*4;
        float intensity=Unk_NetGame() ? .75f : .5f+.25f*Unk_At<signed char>(this,0x707);
        Unk_PartEffectParam params[2]={{2,0x2ea9b83a,intensity},{2,0xd0fc3b75,(fill>1 ? 1 : fill)*.93f}};
        sub_08ce360(g_16970f0,&m_flame,params,2);
    }
    auto game=GameplayDef();
    if (!game || !game->m_1d8) return;
    auto def=game->m_1d8;
    if (!sub_0681ab0()) SpendFuel(this,GetProcessDeltaTime()*def->m_00);
    if (!(m_748&1) || frame<m_nextBallFrame) return;
    RECON_ASSERT(m_pFlameBalls,"m_pFlameBalls",PROCESSWEAPON_FILE,"UpdateContinuousFire",1133);
    AppendFlame(this,def,false,false);
    m_nextBallFrame=frame+(I32)(1.f/(g_15203dc*def->m_14)*300);
    sub_0681940();
}

// @func 0x00682680
void ProcessWeapon_vf_6d0(ProcessWeapon* w,I32 playerIndex,const Unk_WeaponFireInfo* info) {
    w->m_fireInfo=*info;
    w->m_shotPending=1;
    auto base=w->m_boundFrame.GetLocatorWs();
    auto muzzle=w->vf_728();
    auto updated=[&]() { return w->m_updateFrame==Unk_At<I32>(Unk_At<void*>(w,0xb0),0x10); };
    if (auto owner=(NdGameObject*)Unk_HolderOf(w)) {
        base=owner->m_boundFrame.GetLocatorWs();
        auto motion=owner->m_boundFrame.sub_0a7c690();
        // 0x682810..0x682a24 composes the inverse motion (converted via a
        // matrix in the image) when the animation update is still pending.
        if (!updated()) {
            Locator inv(UnkQ_InvRotate(motion.m_rot.m,-motion.m_pos.m),UnkQ_Conj(motion.m_rot.m));
            base=Unk_Compose(base,inv);
        }
    }
    w->m_muzzleRel=Unk_InverseCompose(base,muzzle);
    if (auto who=Unk_Resolve(info->m_hShooter)) {
        if (!g_1645f10.sub_07ce520(Unk_At<U8>(who,0x178),sub_0062b50(playerIndex)))
            FireSlot<void>(Unk_At<void*>(&g_1524a70,0x90),0x10,w->m_weaponId);
    }
    if (updated()) {
        auto& pending=w->m_fireInfo;
        if (!(pending.m_58&4)) {
            pending.m_dir.m=Unk_AxisZ(w->vf_728().m_rot.m)*_mm_set1_ps(1000.f);
            pending.m_58|=4;
        }
        w->sub_06800c0(playerIndex,&pending);
    }
    if (w->m_specialAmmo>0) --w->m_specialAmmo;
    if (!info->Flag(14)) w->sub_0682e40();
    w->sub_0682e80();
    if (auto who=Unk_Resolve(info->m_hShooter))
        if (Unk_TypeRecordIsA(who->field_38,(Unk_TypeRecord*)g_15e19e0) && !w->sub_0682f10()) w->sub_067e6c0();
}

// TU-local views of the coordinator broadcast and network spawn calls. [I]
class CoordinatorManager {
public:
    void sub_02018c0(void*,int,void*,void*);
};
CoordinatorManager* sub_0201500();
Unk_9f99e0_Entry* sub_04d1c80(Character*);
struct NavPolyHandle;
struct Unk_NavMesh;
Unk_NavMesh* sub_08991b0(const NavPolyHandle*);
void sub_042a9d0(Process*,Unk_ProjectileSpawn*,Unk_9f99e0_Entry*);
void sub_042a0c0(Unk_ProcessSpawnInfo*,Unk_BulletSpawn*,Unk_9f99e0_Entry*);
void sub_042b110(Process*);
static inline FireVec FireDirection(__m128 v) {
    return v*UnkV_RsqrtNR(UnkV_Dot3(v,v));
}

// @func 0x00683180 sym=_ZN13ProcessWeapon18ProjectileEmissionEiP18Unk_WeaponFireInfoP8Unk_Vec4PKS2_b
void ProcessWeapon::ProjectileEmission(I32 playerIndex,Unk_WeaponFireInfo* info,FireVec* from,
                                         const FireVec* muzzle,bool flag) {
    if (info->Flag(1)) {
        info->m_dir.m=m_fireInfo.m_pos.m-from->m;
        info->m_58=(info->m_58&~6)|4;
    }
    auto d=info->m_dir.m;
    FireVec dir=UnkV_NormalizeOr(d,UnkV_Dot3(d,d),_mm_setr_ps(0,1,0,1));
    sub_03f4800(g_15d5d40,Unk_HolderOf(this));
    sub_0201500()->sub_02018c0(info->m_hShooter.m_pRec,info->m_hShooter.m_id,from,&dir);
    auto art=ArtDef();
    if (!art) return;
    ++m_shells;
    auto pFaGameplayDef=GameplayDef();
    auto projectile=(const Unk_ProjectileDef*)LookupPointer(art->m_120);
    auto animation=[&]() -> Unk_9f99e0_Entry* {
        if (info->Flag(3) && GetPlayer(playerIndex)) return sub_04d1c80(GetPlayer(playerIndex));
        return nullptr;
    };
    auto spawn=[&](U32 type,Locator& loc,Unk_ProjectileSpawn& data,I32 parent) {
        Unk_SpawnInfo_14ed1f0 si(type);
        Unk_At<Process*>(&si,0x10)=Unk_At<Process*>(&g_1769bb0,parent);
        Unk_At<Locator*>(&si,0x20)=&loc;
        Unk_At<Unk_ProjectileSpawn*>(&si,0x28)=&data;
        return sub_0a80bb0(&si,nullptr);
    };
    if (projectile->m_00==6) {
        Locator loc(muzzle->m,Unk_Identity());
        auto who=(NdLocatableObject*)Unk_Resolve(info->m_hShooter);
        U32 region=0;
        if (auto p=Unk_At<void*>(who,0xa0)) region=Unk_At<U32>(p,0x74);
        else if (auto player=sub_046ef40(who)) {
            auto nav=sub_08991b0((const NavPolyHandle*)((U8*)player+0x6b8));
            if (nav) region=Unk_At<U32>(nav,0x30);
        }
        // Extended spawn record uses the tail padding at 0x194..19f.
        struct ExtendedSpawn { Unk_ProjectileSpawn data; U8 field_1a0; } storage;
        auto& data=storage.data;
        data.m_frame=BoundFrame(loc,who->sub_07cdf80());
        data.m_hOwner=Unk_HandleOf(who);
        data.m_174=m_weaponId;
        data.m_settingsId=art->m_120;
        Unk_At<float>(&storage,0x194)=projectile->m_a4;
        Unk_At<I32>(&storage,0x198)=-1;
        Unk_At<U32>(&storage,0x19c)=region;
        storage.field_1a0=0;
        if (Unk_NetGame()) {
            if (auto tracker=sub_03f4800(g_15d5d40,who)) {
                Unk_At<I32>(&storage,0x198)=FireSlot<I32>(tracker,0);
                data.m_96=Unk_At<U8>(tracker,0xabe);
            }
        }
        auto aim=FireDirection(info->m_pos.m-data.m_frame.GetLocatorWs().m_pos.m);
        auto rot=sub_0c6e230(aim,Unk_UpY(),true);
        data.m_frame.sub_0a7c0a0(rot);
        data.m_velocity.m=UnkQ_Rotate(rot.m,_mm_setr_ps(0,projectile->m_d0,projectile->m_cc,projectile->m_d0));
        auto clock=Unk_At<I32>(g_156a480,(Unk_NetGame() ? 0x240 : 0x90)+0x10);
        Unk_At<float>(&data,0x104)=clock/300.f;
        auto p=spawn(0x7d517dd5,loc,data,0xf8);
        FireVec velocity=data.m_velocity;
        FireSlot<void>(p,0x6b8,&velocity,0);
        if (Unk_NetGame()) sub_042b110(p);
        return;
    }
    if (projectile->m_00==12) {
        RECON_ASSERT(pFaGameplayDef,"pFaGameplayDef",PROCESSWEAPON_FILE,"ProjectileEmission",1589);
        auto anim=animation();
        auto end=info->Flag(1) ? info->m_pos.m : from->m+info->m_dir.m;
        auto axis=FireDirection(end-from->m);
        Locator loc(from->m,sub_0c6e230(axis,Unk_UpY(),true).m);
        Unk_ProjectileSpawn data;
        auto who=(NdLocatableObject*)Unk_Resolve(info->m_hShooter);
        data.m_frame=BoundFrame(loc,who->sub_07cdf80());
        float draw=info->m_54>0 ? (info->m_54<1 ? info->m_54 : 1) : 0;
        data.m_velocity.m=axis.m*_mm_set1_ps((draw*sqrtf(sub_06c5280()*9.8f)+(1-draw)*projectile->m_34));
        data.m_hOwner=Unk_HandleOf(Unk_Resolve(info->m_hShooter));
        data.m_settingsId=art->m_120;
        data.m_174=m_weaponId;
        memcpy(&data.m_178,(U8*)this+0x700,16);
        data.m_97=info->m_54>=pFaGameplayDef->m_2c;
        data.m_00=info->Flag(15);
        if (Unk_NetGame())
            if (auto tracker=sub_03f4800(g_15d5d40,Unk_Resolve(info->m_hShooter)))
                data.m_96=Unk_At<U8>(tracker,0xabe);
        auto p=spawn(0x61d37701,loc,data,0x108);
        if (Unk_NetGame()) sub_042a9d0(p,&data,anim);
        m_flags|=1;
        return;
    }

    auto shot=dir;
    RECON_ASSERT(pFaGameplayDef,"pFaGameplayDef",PROCESSWEAPON_FILE,"ProjectileEmission",1642);
    if (info->Flag(3)) {
        if (info->Flag(9)) from->m-=dir.m*_mm_set1_ps(.2f);
        auto perturbed=ComputeAccuracy(dir,(1-info->m_4c)*info->m_50);
        auto before=sub_0c6e230(dir,Unk_UpY(),true);
        auto after=sub_0c6e230(perturbed,Unk_UpY(),true);
        auto config=(const Unk_CameraConfig*)g_158a9b0;
        auto camera=sub_028c7d0(playerIndex,&config);
        if (camera && g_15f5110[0x134]) {
            FireVec delta=UnkQ_Mul(after.m,UnkQ_Conj(before.m));
            FireSlot<void>(camera,0x278,&delta);
        } else shot=perturbed;
    }
    auto anim=animation();
    auto emit=[&](Unk_BulletSpawn& data,bool pellets) {
        data.m_muzzle=*muzzle;
        data.m_damageA=info->m_40;
        data.m_damageB=info->m_44;
        Unk_At<U32>(&data,0x48)=info->m_48;
        data.m_length=sub_06c5280();
        data.m_weaponId=m_weaponId;
        memcpy(&data.m_tag,(U8*)this+0x700,16);
        data.m_10=info->m_hTarget;
        U32 bits=(data.m_flags&0x20) | info->Flag(10) | (info->Flag(3)<<1) |
            (info->Flag(6)<<2) | (info->Flag(7)<<3) | (info->Flag(8)<<4) |
            (info->Flag(9)<<7) | ((m_flags&0x20)<<3) | (info->Flag(12)<<11) | (info->Flag(13)<<14);
        data.m_6a=(data.m_6a&~1)|(m_specialAmmo>0);
        if (pellets) {
            bits|=data.m_flags&0xb640;
        } else {
            auto level=Unk_At<signed char>(this,0x706);
            bits|=(flag<<6)|((level>0)<<12)|((level>1)<<13)|(info->Flag(0)<<15);
            data.m_6a=(data.m_6a&~2)|(info->Flag(15)<<1);
            m_tracerCount=sub_0a750e0(&m_tracerStamp) ? 0 : m_tracerCount+1;
            sub_0a75080(&m_tracerStamp,.5f);
            if (!(m_tracerCount%projectile->m_8c)) bits|=0x200;
        }
        data.m_flags=bits;
        Unk_SpawnInfo_14ed1f0 si(pellets ? 0xce8c5548 : 0xe1a7c9ab);
        Unk_At<Process*>(&si,0x10)=this;
        Unk_At<Unk_BulletSpawn*>(&si,0x28)=&data;
        if (!(m_flags&0x20)) sub_042a0c0(&si,&data,anim);
        sub_0a80bb0(&si,nullptr);
    };
    if (pFaGameplayDef->m_34>=2) {
        Unk_PelletSpawn data(Unk_Resolve(info->m_hShooter),from,&dir,art->m_120,pFaGameplayDef);
        data.m_pellets=pFaGameplayDef->m_34;
        Unk_At<U32>(&data,0x90)=pFaGameplayDef->m_38;
        data.m_a0=info->m_60;
        data.m_b0=info->m_70;
        data.m_c0=info->m_80;
        data.m_d0[0]=info->m_90;
        emit(data,true);
    } else {
        Unk_BulletSpawn data(Unk_Resolve(info->m_hShooter),from,&shot,art->m_120);
        emit(data,false);
    }
}
