// projectile-process.cpp
//
// TU 661 (0x676d20..0x67b83e, 53 functions).  Reconstruction by play-4.
// Original path (assert file string, unique-cpp-path-string):
//   c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/weapon/projectile-process.cpp
//
// ProjectileProcess: base process of everything that is thrown or shot and can be seen flying
// (grenades, throwables, arrows, mines, pustules).  An NdDrawableObject that integrates its own
// ballistic motion:
//   * before the first collision UpdateMovement evaluates the parabola from the spawn frame, the
//     initial velocity and the clock ticks since spawn; afterwards it integrates step by step;
//   * collisions come from a sphere cast job that is started one update ahead (vf_688 for the first
//     one, the end of DetectAndResolveSphereCollision for the next ones) and read in the following
//     update.  Probe 0 is the sphere itself (bounces), probe 1 a larger sphere with mask 0xc0
//     (stick-to targets, only when slot +0x6a8 accepts the body), probe 2 a mask-4 crossing that
//     plays an effect once [I: water surface];
//   * in network games remote projectiles run state NetMove, which follows the position history
//     m_snapshot filled by event 0x3b4cacd2;
//   * at most 48 projectiles of the limited kinds exist (g_hLimitedProjectile): a new one kills the
//     oldest.
// EmitProjectileProcess builds the spawn data and creates the process.
//
// Names with image evidence: the assert function names Init, ResolveSphereCollision,
// DetectAndResolveSphereCollision, UpdateMovement, GetExplosionSettingsId, AddToProjectileLimit,
// FindFreeProjectileLimitSlot, RemoveFromProjectileLimit, GetProjectileLimitCount,
// GetLimitedProjectile, EmitProjectileProcess; the members m_velocity, m_bulletSettingsId,
// m_limitListIndex; the type and state registrations (0x67b370).  The rest is by offset.
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/startup.h"         // g_156a480, g_1524a70
#include "unk/level.h"           // sub_079f700
#include "unk/memory.h"          // sub_0c6f700
#include "unk/simd-vec.h"
#include "unk/bound-frame.h"
#include "unk/game-object.h"
#include "unk/ndphys.h"          // sphere cast job
#include "unk/sce-net.h"         // Unk_NetSimpleSnapshot
#include "unk/script.h"          // LookupPointer
#include "unk/gamelib-script.h"  // sub_0bebb00
#include "unk/state-script.h"    // g_1642b90, sub_0776d40
#include "unk/ndlib-util.h"      // BoxedValue
#include "unk/joint-modifiers.h" // sub_0a74fc0
#include "unk/render.h"          // sub_0cd1360
#include "unk/sfx-process.h"     // sub_0702e10, sub_0703250
#include "unk/game-ai.h"         // GetPlayer, sub_049c950, sub_06778e0, g_15dee08, g_160e510
#include "unk/game-player.h"     // g_15f5110
#include "unk/game-net.h"        // SendNetEventEmitGrenade, sub_03d8f10
#include "unk/game-weapon.h"

void* operator new(size_t size);
void  operator delete(void* p) noexcept;
inline void* operator new(size_t, void* p) noexcept { return p; }

#define PROJECTILE_PROCESS_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/weapon/projectile-process.cpp"

static const U32 kMaxProjectileLimit = 0x30;               // [N assert text]
static const U32 kInvalidLimitListIndex = 0xffffffff;      // [N assert text]
static const U32 SID_Player = 0xa5a63e9b;                  // 'Player'
static const U32 SID_NetCharacter = 0xf2c86c22;            // 'NetCharacter'
static const U32 SID_ProjectileArrow = 0x61d37701;         // 'ProjectileArrow'
static const U32 SID_ProjectileGrenade = 0x5db3d1a5;       // 'ProjectileGrenade'
static const U32 SID_ProjectileThrowable = 0x7d517dd5;     // 'ProjectileThrowable'
static const U32 SID_ProjectileInfectedPustule = 0x13adc5ef;   // 'ProjectileInfectedPustule'

U32               g_160e1e8;                       // [V] only zeroed (static initialiser); role UNRESOLVED
Unk_ProcessHandle g_160e1f0[kMaxProjectileLimit];  // g_hLimitedProjectile [N]
bool              g_160e4f1;                       // [V] debug flag
float             g_15203c8 = 0.4f;                // .data: radius of probe 1 (stick-to targets)
alignas(8) U8     g_160e510[0x90];                 // Unk_TypeRecord "ProjectileProcess" (bytes in game-ai.h)
Unk_StateRecord   g_160e5a0;                       // ProjectileProcess "Active", priority 6
Unk_StateRecord   g_160e5c0;                       // ProjectileProcess "NetMove", priority 6

// State "Active" (vtable 0x14cc910, 0x20 bytes).
class ProjectileProcess::Active : public Unk_ProcessStateObj
{
public:
    Active() { m_18 = 0; }
    virtual ~Active();          // 0x67b2e0 / 0x67b2f0
    virtual void Enter();       // +0x18 0x67aac0
    virtual void Update();      // +0x28 0x67ab10
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);   // 0x67ab80

    I32 m_18;                   // +0x18 [V] g_156a480->field_250 value of the next position event
};

// State "NetMove" (vtable 0x14cc958, 0x18 bytes).
// UNRESOLVED: its Enter slot holds 0x7e9990, an empty function of nd-game-object.cpp that the states
// of NdGameObject and NdDrawableObject have there too, so there may be a base class between this one
// and Unk_ProcessStateObj; the factory writes no other vtable.
class ProjectileProcess::NetMove : public Unk_ProcessStateObj
{
public:
    virtual ~NetMove();         // 0x67b310 / 0x67b320
    virtual void Update();      // +0x28 0x67abd0
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);   // 0x67abe0
};

// Debug display object g_160e4f8 (vtable 0x14cc9a0, 7 slots; 0x18 bytes).  The other slots are the
// defaults of a base class in TU 53 (0x499e0..0x49a40; three more classes use them).  File-local
// overlay: neither class has a known name.
class Unk_DebugTextBase
{
public:
    virtual void vf_00();                       // 0x499e0 empty
    virtual void vf_08();                       // 0x499f0 empty
    virtual void vf_10();                       // 0x49a00 empty
    virtual U32  vf_18();                       // 0x49a10 returns 0
    virtual void vf_20(char* pBuf, U32 size);   // 0x49a20
    virtual void vf_28();                       // 0x49a30 empty
    virtual void vf_30();                       // 0x49a40 empty

    U64 m_08, m_10;                             // +0x08 [V] 0
    Unk_DebugTextBase() : m_08(0), m_10(0) {}
};
class Unk_14cc9a0 : public Unk_DebugTextBase
{
public:
    virtual void vf_20(char* pBuf, U32 size);   // 0x67b340
};

// ---------------------------------------------------------------------------
// Inline helpers
// ---------------------------------------------------------------------------

// Lanes x, y, z finite (w ignored).
static inline bool Unk_IsFinite3(__m128 v)
{
    const __m128 inf = _mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
    const __m128 e = _mm_and_ps(_mm_permute_ps(v, 0xa4), inf);
    return _mm_movemask_ps(_mm_cmpeq_ps(e, inf)) == 0;
}

static inline bool Unk_IsFiniteLocator(const Locator& l)
{
    const __m128 inf = _mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
    if (!Unk_IsFinite3(l.m_pos.m))
        return false;
    return _mm_movemask_ps(_mm_cmpeq_ps(_mm_and_ps(l.m_rot.m, inf), inf)) == 0;
}

// 'IsNegative' [N assert text]: any sign bit set.
static inline bool Unk_IsNegative(__m128 v) { return _mm_movemask_ps(v) != 0; }

static inline void Unk_SetHandle(Unk_ProcessHandle* pOut, const Process* p)
{
    Unk_ProcessHandleRec* const handleRec = p ? p->m_pHandle : NULL;
    const U32 handleId = p ? p->field_8c : 0;
    pOut->m_pRec = handleRec;
    pOut->m_id = handleId;
}

// Owner process of a body (+0x88 handle record, +0x90 id).
static inline Process* Unk_BodyOwner(const RigidBody* pBody)
{
    return Unk_ProcessFromHandle(*(Unk_ProcessHandleRec* const*)((const U8*)pBody + 0x88),
                                 *(const U32*)((const U8*)pBody + 0x90));
}

// World position of a local offset: the original reads the locator twice (position, rotation).
static inline __m128 Unk_OffsetToWorld(BoundFrame* pFrame, const Unk_Vec4& offset)
{
    const __m128 pos = pFrame->GetLocatorWs().m_pos.m;
    const __m128 rot = pFrame->GetLocatorWs().m_rot.m;
    return _mm_add_ps(UnkQ_Rotate(rot, offset.m), pos);
}

// Bounce factor of a hit surface: 0.05 for surface types 0x1b and 0x1c and for bit 0x20000.
// World-space position of a bound frame.  INFERRED: an inline helper; in 0x679800 its Locator
// sits above the caller's own locals, as an inlined callee's local does.
static inline __m128 Unk_PositionWs(BoundFrame& frame)
{
    return frame.GetLocatorWs().m_pos.m;
}

// Rotation turning +z onto `dir` with +y kept up.  INFERRED: an inline helper; in 0x677650 its
// `up` local sits above the caller's temporaries, as an inlined callee's local does.
static inline Unk_Vec4 Unk_RotationFromDir(const Unk_Vec4& dir)
{
    const Unk_Vec4 up(_mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
    return sub_0c6e230(dir, up, true);
}

static inline float Unk_BounceFactor(U64 surface)
{
    const float factor = (U32)(U8)surface - 0x1b < 2 ? 0.05f : 0.3f;
    return surface & 0x20000 ? 0.05f : factor;
}

// A live particle reference: {slot, generation} with the slot's object still of that generation.
static inline bool Unk_IsParticleAlive(const Unk_ParticleRef& ref)
{
    if (!ref.m_p || !ref.m_gen)
        return false;
    const U32* pObj = *(const U32* const*)ref.m_p;
    return pObj && *pObj == ref.m_gen;
}

static inline bool Unk_IsSanePos(__m128 v)
{
    return Unk_IsFinite3(v) && Unk_IsNegative(_mm_add_ps(UnkV_Dot3(v, v), _mm_set1_ps(-1.0e8f)));
}
#define PROJ_ASSERT_OLDPOS(v, line)                                                              \
    RECON_ASSERT(Unk_IsSanePos(v),                                                               \
                 "IsFinite(oldPos) && IsNegative(LengthSqr(oldPos - kOrigin) - Scalar(1.0e8f))", \
                 PROJECTILE_PROCESS_FILE, "DetectAndResolveSphereCollision", line)
#define PROJ_ASSERT_NEWPOS(v, line)                                                              \
    RECON_ASSERT(Unk_IsSanePos(v),                                                               \
                 "IsFinite(newPos) && IsNegative(LengthSqr(newPos - kOrigin) - Scalar(1.0e8f))", \
                 PROJECTILE_PROCESS_FILE, "DetectAndResolveSphereCollision", line)

// The three probes of a projectile between two positions (see the file header).  The owner handle is
// resolved again for each of the first two.  INFERRED helper: the same sequence is inline in
// 0x6792a0 and 0x677e80.  sub_09373f0 stores all of rcx; unk/ndphys.h declares it 32 bits wide, which
// loses nothing here (m_728 is 0x200).
static inline void Unk_SetProjectileProbes(ProjectileProcess* p, const Unk_Vec4* pStart, const Unk_Vec4* pEnd)
{
    Unk_CastJob* pJob = p->m_570.Get();
    Unk_ProcessHandle hIgnore;

    sub_0937240(pJob, 0, pStart, pEnd);
    sub_09372b0(pJob, 0, p->m_484);
    const U64 mask = p->m_720;
    const U64 layers0 = p->m_728;
    Unk_SetHandle(&hIgnore, Unk_ProcessFromHandle(p->m_hOwner));
    sub_09373f0(pJob, 0, mask, (U32)layers0, &hIgnore);

    sub_0937240(pJob, 1, pStart, pEnd);
    sub_09372b0(pJob, 1, g_15203c8);
    const U64 layers1 = p->m_728;
    Unk_SetHandle(&hIgnore, Unk_ProcessFromHandle(p->m_hOwner));
    sub_09373f0(pJob, 1, 0xc0, (U32)layers1, &hIgnore);

    sub_0937240(pJob, 2, pStart, pEnd);
    sub_09372b0(pJob, 2, p->m_484);
    Unk_SetHandle(&hIgnore, NULL);
    sub_09373f0(pJob, 2, 4, 0, &hIgnore);

    sub_09370e0(pJob, "", 0, "", 0);
}

// ---------------------------------------------------------------------------

// @func 0x00676d20 sym=_ZN17ProjectileProcessC2Ev
// UNRESOLVED: m_spawnFrame is built by BoundFrame's second constructor (sub_0a7b8e0, called with
// esi = 0; same body as BoundFrame()), which the class declaration cannot express.
ProjectileProcess::ProjectileProcess()
{
    m_hOwner.m_pRec = NULL;
    m_hOwner.m_id = 0;
    m_3f8.m_pRec = NULL;
    m_3f8.m_id = 0;
    m_480 = 0;
    m_4a0.m_pRec = NULL;
    m_4a0.m_id = 0;
    m_4d0.m_pRec = NULL;
    m_4d0.m_id = 0;
    m_540 = 0.0f;
    m_bulletSettingsId = 0;
    m_690.m_pRec = NULL;
    m_690.m_id = 0;
}

// @func 0x00676e50
// Init [N]: spawn data -> members, owner, limits and defaults; starts the sound that follows the
// projectile; attaches to the level of vf_260; network-driven projectiles go to NetMove.
I32 ProjectileProcess::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    m_680.m_p = NULL;
    m_680.m_gen = 0;
    m_4c1 = 0;

    Unk_ProjectileSpawn* pSpawn = (Unk_ProjectileSpawn*)pInfo->field_28;
    m_bulletSettingsId = pSpawn->m_settingsId;
    m_650 = pSpawn->m_174;
    m_654 = pSpawn->m_178;

    const I32 result = NdDrawableObject::vf_60(pInfo);
    if (result > 0)
        return result;

    vf_1b0((U64)(uintptr_t)&pSpawn->m_frame);

    Process* pOwner = Unk_ProcessFromHandle(pSpawn->m_hOwner);
    Unk_SetHandle(&m_hOwner, pOwner);
    m_ownerPlayer = -1;
    if (Process* pPlayer = sub_049c950(pOwner))
        m_ownerPlayer = *(const I32*)((const U8*)pPlayer + 0x27d4);   // player index [I]

    m_spawnFrame = pSpawn->m_frame;
    const __m128 vel = pSpawn->m_velocity.m;
    m_velocity.m = vel;
    m_4b0.m = vel;
    m_4c6 = pSpawn->m_98;
    m_4e0 = pSpawn->m_targetFrame;
    RECON_ASSERT(Unk_IsFinite3(m_velocity.m), "IsFinite(m_velocity)", PROJECTILE_PROCESS_FILE, "Init", 0x71);

    m_480 = sub_0a74fc0()->m_frame;
    m_484 = 0.05f;
    m_488 = 0.0f;
    RigidBodyHandle hBody;
    sub_0a6dec0(&hBody, NULL);
    m_490 = hBody;
    m_4c0 = 0;
    m_4c2 = 0;
    m_4c3 = 0;
    m_limitListIndex = kInvalidLimitListIndex;
    m_4cc = 9.8f;
    m_540 = pSpawn->m_108;
    m_548 = 0;
    m_550.m = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
    m_560 = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(m_velocity.m, m_velocity.m)));
    m_4c7 = 0;
    m_710 = pSpawn->m_188;
    m_714 = pSpawn->m_18c;
    m_718 = pSpawn->m_190;
    RECON_ASSERT(m_bulletSettingsId, "m_bulletSettingsId", PROJECTILE_PROCESS_FILE, "Init", 0x85);

    const U8 attachSound = ((const Unk_BulletSettings*)LookupPointer(m_bulletSettingsId))->m_dd;
    const U32 soundId = ((const Unk_BulletSettings*)LookupPointer(m_bulletSettingsId))->m_2c;
    if (soundId)
    {
        alignas(16) U8 info[0x220];
        Unk_ProcessHandle hSelf;
        hSelf.m_pRec = m_pHandle;
        hSelf.m_id = field_8c;
        sub_0702e10((Unk_SfxSpawnInfo*)info, soundId, hSelf, 0, attachSound ? 0x19d64d2a /* 'root' */ : 0, 3);
        Unk_SetHandle(&m_690, sub_0a80bb0((Unk_ProcessSpawnInfo*)info, NULL));
    }

    Unk_LevelMgr* pMgr = g_1524a70.field_48;
    sub_0a7f3f0(this, sub_079f700(pMgr, vf_260()));

    m_4c4 = pSpawn->m_95;
    if (m_4c4 && !sub_0bebb00(field_38, SID_ProjectileArrow))
        vf_658();
    m_4c5 = pSpawn->m_96;
    m_720 = 0x17dafa;
    m_728 = 0x200;
    m_700.m = _mm_setzero_ps();
    return 0;
}

// @func 0x006772f0
// INFERRED: set the owner process and its player index.
void ProjectileProcess::sub_06772f0(Process* pOwner)
{
    Unk_SetHandle(&m_hOwner, pOwner);
    m_ownerPlayer = -1;
    if (Process* pPlayer = sub_049c950(pOwner))
        m_ownerPlayer = *(const I32*)((const U8*)pPlayer + 0x27d4);
}

// @func 0x00677350
// The settings record ('pBulletSettings').
const Unk_BulletSettings* ProjectileProcess::sub_0677350()
{
    return (const Unk_BulletSettings*)LookupPointer(m_bulletSettingsId);
}

// @func 0x00677360
// Second init step: base, then the first probes from the sphere centre.
I32 ProjectileProcess::vf_68(Unk_ProcessSpawnInfo* pInfo)
{
    const I32 result = NdGameObject::vf_68(pInfo);
    if (result == 0)
        vf_688(Unk_Vec4(Unk_OffsetToWorld(&m_boundFrame, m_700)));
    return result;
}

// @func 0x00677440
Unk_Vec4 ProjectileProcess::sub_0677440()
{
    return Unk_Vec4(Unk_OffsetToWorld(&m_boundFrame, m_700));
}

// Event parameter i, or the empty value when the event has fewer.
static inline const Unk_BoxedValue* Unk_Param(const Unk_Event* pEvent, int i)
{
    return (I16)pEvent->m_numParams > i ? &pEvent->m_params[i] : &g_17697c0;
}

// @func 0x00677500
// Events: 0x3b4cacd2 (time, frame, object id) and 0xfba06e04 (object id, event) feed the network
// snapshot; 0x75a9eee5 (object id) kills the projectile when the id is the snapshot's.
void ProjectileProcess::vf_78(Unk_Event* pEvent)
{
    switch (pEvent->m_message)
    {
    case 0x3b4cacd2:
    {
        const float t = *(const float*)&Unk_Param(pEvent, 0)->m_value;
        const BoundFrame frame(*(const BoundFrame*)Unk_AsBoxed(Unk_Param(pEvent, 1))->GetPointer());
        const U32 id = (U32)Unk_Param(pEvent, 2)->m_value;
        m_snapshot.Unk_NetSimpleSnapshot::vf_00(frame, id, t);
        break;
    }
    case 0xfba06e04:
    {
        const U32 id = (U32)Unk_Param(pEvent, 0)->m_value;
        m_snapshot.Unk_NetSimpleSnapshot::vf_08(
            id, *(const Unk_NetSimpleEvent*)Unk_AsBoxed(Unk_Param(pEvent, 1))->GetPointer());
        break;
    }
    case 0x75a9eee5:
        if (m_snapshot.field_08 == (U32)Unk_Param(pEvent, 0)->m_value)
            sub_0a7f5b0(this);
        break;
    default:
        NdDrawableObject::vf_78(pEvent);
        break;
    }
}

// @func 0x00677650
// Start the trail effect at the spawn frame, its z axis against the velocity.
void ProjectileProcess::vf_6b0()
{
    const U32 effect = sub_0677790();
    if (effect == 0)
        return;
    m_6a0 = m_spawnFrame;
    const __m128 back = _mm_sub_ps(_mm_setzero_ps(), m_velocity.m);
    // Q14: Dot3P reproduces the original's add operand order.
    m_6a0.sub_0a7c0a0(Unk_RotationFromDir(
        Unk_Vec4(UnkV_NormalizeOr(back, UnkV_Dot3P(back, back), _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f)))));
    Unk_ProcessHandle hSelf;
    Unk_SetHandle(&hSelf, this);
    m_680 = sub_08cffe0(g_16970f0, &m_6a0, effect, hSelf.m_pRec, hSelf.m_id, PROJECTILE_PROCESS_FILE, 0xf5);
}

// @func 0x00677790
// Trail effect id: +0x84 for the player's own projectiles (unless g_15f5110 +0x200), else +0x7c when
// g_15f5110 +0x40 exceeds 10000 and that effect exists, else +0x78.
U32 ProjectileProcess::sub_0677790()
{
    const Unk_BulletSettings* pSettings = (const Unk_BulletSettings*)LookupPointer(m_bulletSettingsId);
    const Process* pOwner = Unk_ProcessFromHandle(m_hOwner);
    if (pOwner && pOwner->field_30 == SID_Player && !g_15f5110[0x200])
        return pSettings->m_84;
    if (*(const float*)&g_15f5110[0x40] > 10000.0f && pSettings->m_7c)
        return pSettings->m_7c;
    return pSettings->m_78;
}

// @func 0x00677880
// OnKillProcess: base, stop the trail, kill the process of m_4d0.
void ProjectileProcess::vf_158()
{
    NdGameObject::vf_158();
    sub_08ce0a0(g_16970f0, &m_680, true);
    if (m_4d0.m_pRec && m_4d0.m_id)
    {
        const Process* p = m_4d0.m_pRec->m_pProcess;
        if (p && p->field_8c == m_4d0.m_id)
            sub_0a7f5c0(m_4d0.m_pRec, m_4d0.m_id);
    }
}

// @func 0x006778e0
// Owner of a projectile: the player by index, else the process of the owner handle.
Process* sub_06778e0(Process* pProjectile)
{
    ProjectileProcess* p = (ProjectileProcess*)pProjectile;
    if (p->m_ownerPlayer >= 0)
        return GetPlayer(p->m_ownerPlayer);
    return Unk_ProcessFromHandle(p->m_hOwner);
}

// @func 0x00677980
// ResolveSphereCollision [N]: remove the velocity into the surface (relative to the body) and add
// `bounce` of it back; remember the body's owner; vf_698 may bring the projectile to rest, except on
// characters (a2 = 0).  Returns the position unchanged.
Unk_Vec4 ProjectileProcess::ResolveSphereCollision(Unk_Vec4 pos, Unk_Vec4 normal, RigidBody* pBody, float bounce)
{
    normal.m = _mm_mul_ps(normal.m, UnkV_RsqrtNR(UnkV_Dot3(normal.m, normal.m)));
    const __m128 lenErr = UnkV_Abs(_mm_add_ps(UnkV_SafeSqrt(UnkV_Dot3(normal.m, normal.m)), _mm_set1_ps(-1.0f)));
    RECON_ASSERT(0.001f > _mm_cvtss_f32(lenErr), "Abs(Length(normal)-1.0f) < 0.001f", PROJECTILE_PROCESS_FILE,
                 "ResolveSphereCollision", 0x11a);

    GetProcessDeltaTime();   // result not used

    __m128 bodyVel = _mm_setzero_ps();
    if (pBody)
        bodyVel = sub_090ae60(pBody, pos).m;

    const __m128 rel = _mm_sub_ps(m_velocity.m, bodyVel);
    const __m128 into = _mm_min_ps(UnkV_Dot3(rel, normal.m), _mm_setzero_ps());
    const __m128 vn = _mm_mul_ps(normal.m, into);
    m_488 = _mm_cvtss_f32(_mm_max_ps(_mm_set1_ps(m_488), UnkV_SafeSqrt(UnkV_Dot3(vn, vn))));

    const __m128 k = _mm_add_ps(_mm_set1_ps(bounce), _mm_set1_ps(1.0f));
    m_velocity.m = _mm_sub_ps(m_velocity.m, _mm_mul_ps(k, vn));
    RECON_ASSERT(Unk_IsFinite3(m_velocity.m), "IsFinite(m_velocity)", PROJECTILE_PROCESS_FILE,
                 "ResolveSphereCollision", 0x135);

    m_4c0 = 1;

    U64 a2 = 0;
    if (pBody)
    {
        Process* pOwner = Unk_BodyOwner(pBody);
        if (pOwner && !Unk_TypeRecordIsA(pOwner->field_38, &g_1645530))
            a2 = ((NdGameObject*)pOwner)->vf_438();
        Unk_SetHandle(&m_3f8, pOwner);
    }

    vf_698(pBody, a2);
    return pos;
}

// @func 0x00677d40
// Come to rest on a body when slow (speed^2 < 0.2): bind to the platform body of its owner.
void ProjectileProcess::vf_698(RigidBody* pBody, U64 a2)
{
    if (!a2 || m_4c3)
        return;
    if (!Unk_IsNegative(_mm_add_ps(UnkV_Dot3(m_velocity.m, m_velocity.m), _mm_set1_ps(-0.2f))))
        return;
    m_velocity.m = _mm_setzero_ps();
    Process* pOwner = Unk_BodyOwner(pBody);
    RigidBody* pPlatform = pOwner ? sub_07e49a0((NdGameObject*)pOwner) : NULL;
    vf_1a8((U64)(uintptr_t)pPlatform);
    m_4c2 = 1;
}

// @func 0x00677e50
float ProjectileProcess::sub_0677e50(const Unk_Vec4* pNormal, U64 surface)
{
    (void)pNormal;
    return Unk_BounceFactor(surface);
}

// @func 0x00677e80
// DetectAndResolveSphereCollision [N].  First half: read the probes started in the previous update.
// Probe 1 gives a stick-to candidate (nearest hit facing the motion) that vf_6a8 may accept; then
// every hit of probe 0 nearer than the best so far that faces the motion is taken, and a hit within
// radius + 1 cm of the start is resolved at once.  The last hit taken resolves at its fraction of the
// way and the rest of the step continues with the new velocity.  Second half: start the probes of the
// next step, from *pOldPos to *pNewPos.
void ProjectileProcess::DetectAndResolveSphereCollision(Unk_Vec4* pNewPos, Unk_Vec4* pOldPos)
{
    const float kNoHit = 3.40282347e+38f;
    const __m128 kPointW = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    Unk_CastJob* pJob = m_570.Get();

    m_4c0 = 0;
    m_488 = 0.0f;
    RigidBodyHandle hBody;
    sub_0a6dec0(&hBody, NULL);
    m_490 = hBody;
    const float dt = GetProcessDeltaTime();
    Unk_Vec4 startPos(*pOldPos);
    RigidBody* pHitBody = NULL;

    if (sub_0937210(pJob))
    {
        sub_0927f80(pJob);
        startPos = sub_09376d0(pJob, 0);

        float best = kNoHit;
        __m128 hitNormal = _mm_setzero_ps();
        __m128 stickPoint = _mm_setzero_ps();
        bool found = false;

        const U32 numHits1 = sub_09377f0(pJob, 1);
        const Unk_Vec4 start1 = sub_09376d0(pJob, 1);
        const Unk_Vec4 end1 = sub_09376f0(pJob, 1);
        if (numHits1 != 0)
        {
            const __m128 move1 = _mm_sub_ps(end1.m, start1.m);
            for (U32 j = 0; j != numHits1; j++)
            {
                const float t = _mm_cvtss_f32(sub_0937970(pJob, 1, j).m);
                if (!(t >= 0.0f) || !(best > t))
                    continue;
                if (!(0.0f > _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(move1, sub_0937ab0(pJob, 1, j).m)))))
                    continue;
                pHitBody = sub_0937b40(pJob, 1, j).m_hBody.m_pBody;
                hitNormal = sub_0937ab0(pJob, 1, j).m;
                const Unk_Vec4 offset = sub_0937c30(pJob, 1, j);
                const Unk_Vec4 centre = sub_0937a60(pJob, 1, j);
                stickPoint = _mm_add_ps(offset.m, centre.m);
                sub_0937a60(pJob, 1, j);   // result not used
                best = t;
                found = true;
            }
        }
        if (!found)
            best = -1.0f;

        bool stuck = false;
        if (best >= 0.0f && vf_6a8(pHitBody))
        {
            RigidBodyHandle h;
            sub_0a6dec0(&h, pHitBody);
            m_490 = h;
            m_4c0 = 1;
            m_640.m = stickPoint;
            m_550.m = hitNormal;
            stuck = true;
        }
        else
        {
            pHitBody = NULL;
            hitNormal = _mm_setzero_ps();
            best = kNoHit;
        }

        const U32 numHits = sub_09377f0(pJob, 0);
        if (stuck || numHits != 0)
        {
            *pOldPos = sub_09376d0(pJob, 0);
            *pNewPos = sub_09376f0(pJob, 0);
            const __m128 oldPos = pOldPos->m;
            PROJ_ASSERT_OLDPOS(oldPos, 0x1d2);
            PROJ_ASSERT_NEWPOS(pNewPos->m, 0x1d3);
            const __m128 move = _mm_sub_ps(pNewPos->m, pOldPos->m);

            for (U32 j = 0; j != numHits; j++)
            {
                const float t = _mm_cvtss_f32(sub_0937970(pJob, 0, j).m);
                if (!(t >= 0.0f) || !(best > t))
                    continue;
                const Unk_Vec4 normal = sub_0937ab0(pJob, 0, j);
                if (!(0.0f > _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(move, normal.m)))))
                    continue;

                const Unk_Vec4 offset = sub_0937c30(pJob, 0, j);
                const Unk_Vec4 centre = sub_0937a60(pJob, 0, j);
                const __m128 contact = _mm_add_ps(offset.m, centre.m);
                m_640.m = contact;
                if (g_160e4f1)
                    sub_0937a60(pJob, 0, j);   // debug: result not used
                const Unk_ProbeHitObject hit = sub_0937b40(pJob, 0, j);
                m_548 = sub_0937ba0(pJob, 0, j);
                m_550 = sub_0937ab0(pJob, 0, j);

                const __m128 d = _mm_sub_ps(contact, pOldPos->m);
                if (0.01f + m_484 > _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d, d))))
                {
                    *pNewPos = ResolveSphereCollision(Unk_Vec4(oldPos), normal, hit.m_hBody.m_pBody,
                                                      Unk_BounceFactor(m_548));
                    pOldPos->m = oldPos;
                    PROJ_ASSERT_OLDPOS(oldPos, 0x1f5);
                    PROJ_ASSERT_NEWPOS(pNewPos->m, 0x1f6);
                }

                hitNormal = normal.m;
                pHitBody = hit.m_hBody.m_pBody;
                RigidBodyHandle h;
                sub_0a6dec0(&h, sub_0a6c400(sub_0937ae0(pJob, 0, j)));
                m_490 = h;
                Unk_SetHandle(&m_4a0, Unk_ProcessFromHandle((Unk_ProcessHandleRec*)hit.m_rec, hit.m_pid));
                best = t;
            }

            if (best > 0.0f && kNoHit > best)
            {
                const __m128 hitPos = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(best), move), oldPos);
                *pNewPos = ResolveSphereCollision(Unk_Vec4(hitPos), Unk_Vec4(hitNormal), pHitBody,
                                                  Unk_BounceFactor(m_548));
                pOldPos->m = hitPos;
                PROJ_ASSERT_OLDPOS(hitPos, 0x20d);
                PROJ_ASSERT_NEWPOS(pNewPos->m, 0x20e);
            }

            // Follow the parent body, then continue from the hit point for the rest of the step.
            const __m128 ride = _mm_blend_ps(m_boundFrame.sub_0a7c430().m_pos.m, kPointW, 8);
            const __m128 from = _mm_add_ps(ride, pNewPos->m);
            pNewPos->m = from;
            pOldPos->m = from;
            PROJ_ASSERT_OLDPOS(from, 0x216);
            PROJ_ASSERT_NEWPOS(pNewPos->m, 0x217);

            if (best >= 0.0f && kNoHit > best)
            {
                best = best < 1.0f ? best : 1.0f;
                const __m128 step = _mm_mul_ps(_mm_set1_ps(dt), m_velocity.m);
                pNewPos->m = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(1.0f - best), step), pNewPos->m);
                PROJ_ASSERT_OLDPOS(pOldPos->m, 0x21f);
                PROJ_ASSERT_NEWPOS(pNewPos->m, 0x220);
            }
        }

        if (!m_4c7 && sub_0937810(pJob, 2, 0) && best > _mm_cvtss_f32(sub_0937970(pJob, 2, 0).m))
        {
            vf_678(sub_0937a60(pJob, 2, 0));
            m_4c7 = 1;
        }
        sub_0937230(pJob);
    }

    if (m_4c0)
    {
        m_4c1 = 1;
        vf_670(&startPos, &m_640, &m_550, pHitBody);
        if (m_flags & 4)
            return;
    }

    if (m_540 > 0.0f)
    {
        // Free-flight distance: skip the probes until it is used up, then start them where it ended.
        const __m128 ride = _mm_blend_ps(m_boundFrame.sub_0a7c430().m_pos.m, kPointW, 8);
        const __m128 back = _mm_sub_ps(_mm_add_ps(ride, pOldPos->m), pNewPos->m);
        const float length = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(back, back)));
        const float rest = length - m_540;
        m_540 = m_540 - length;
        if (0.0f > rest)
            return;
        const __m128 dir = UnkV_NormalizeOr(back, UnkV_Dot3(back, back), _mm_setzero_ps());
        pOldPos->m = _mm_add_ps(pNewPos->m, _mm_mul_ps(_mm_set1_ps(rest), dir));
    }

    sub_0936fc0(pJob, 3, 0x10, 0, 0xe, NULL, 0);
    const __m128 d = _mm_sub_ps(pNewPos->m, pOldPos->m);
    RECON_ASSERT(Unk_IsNegative(_mm_add_ps(UnkV_Dot3(d, d), _mm_set1_ps(-1.0e4f))),
                 "IsNegative(LengthSqr(newPos - oldPos) - Scalar(1.0e4f))", PROJECTILE_PROCESS_FILE,
                 "DetectAndResolveSphereCollision", 0x254);
    Unk_SetProjectileProbes(this, pOldPos, pNewPos);
}

// @func 0x006792a0
// Start the first probes: from pos along one step of the velocity, shortened by the free-flight
// distance; nothing for a step shorter than 1 mm.
void ProjectileProcess::vf_688(Unk_Vec4 pos)
{
    Unk_Vec4 start(pos);
    __m128 move = _mm_mul_ps(_mm_set1_ps(GetProcessDeltaTime()), m_velocity.m);
    if (m_540 > 0.0f)
    {
        const float rest = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(move, move))) - m_540;
        if (0.0f > rest)
            return;
        const __m128 end = _mm_add_ps(move, pos.m);
        const __m128 back = _mm_sub_ps(pos.m, end);
        const __m128 dir = UnkV_NormalizeOr(back, UnkV_Dot3(back, back), _mm_setzero_ps());
        start.m = _mm_add_ps(end, _mm_mul_ps(_mm_set1_ps(rest), dir));
        move = _mm_sub_ps(end, start.m);
    }
    if (0.001f > _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(move, move))))
        return;

    sub_0936fc0(m_570.Get(), 3, 0x10, 0, 0xe, NULL, 0);
    const Unk_Vec4 end(_mm_add_ps(move, start.m));   // recomputed for each probe in the original
    Unk_SetProjectileProbes(this, &start, &end);
}

// @func 0x00679720
// Effects of the probe-2 crossing (mask 4): particle and sound at the point.
void ProjectileProcess::vf_678(const Unk_Vec4& pos)
{
    const Unk_BulletSettings* pSettings = (const Unk_BulletSettings*)LookupPointer(m_bulletSettingsId);
    if (pSettings)
    {
        if (pSettings->m_18)
        {
            const Unk_Binding binding;
            const BoundFrame frame(pos, binding);
            sub_08cffe0(g_16970f0, &frame, pSettings->m_18, NULL, 0, PROJECTILE_PROCESS_FILE, 0x2a3);
        }
        if (pSettings->m_1c)
        {
            alignas(16) U8 info[0x220];
            sub_0703250(info, pSettings->m_1c, pos, 0);
            sub_0a80bb0((Unk_ProcessSpawnInfo*)info, NULL);
        }
    }
    m_670 = pos;
}

// @func 0x00679800
// Kill the projectile below the world (y < -50000 without world extents) or faster than 1000 m/s.
bool ProjectileProcess::sub_0679800()
{
    Unk_Vec4 lo, hi;
    __m128 floorY;
    if (sub_0935670(&lo, &hi))
        floorY = _mm_add_ps(UnkV_Splat1(lo.m), _mm_setzero_ps());
    else
        floorY = _mm_set1_ps(-50000.0f);
    const __m128 y = UnkV_Splat1(Unk_PositionWs(m_boundFrame));
    if (UnkV_AllTrue(_mm_cmplt_ps(y, floorY)) ||
        // Q14: Dot3P reproduces the original's add operand order.
        UnkV_AllTrue(_mm_cmplt_ps(_mm_set1_ps(1.0e6f), UnkV_Dot3P(m_velocity.m, m_velocity.m))))
    {
        sub_0a7f5b0(this);
        return true;
    }
    return false;
}

// @func 0x006798b0
Unk_Vec4 ProjectileProcess::sub_06798b0(Unk_Vec4 rot)
{
    return Unk_Vec4(UnkQ_Rotate(rot.m, m_700.m));
}

// @func 0x00679920
// UpdateMovement [N]: one step of the ballistic motion, collisions, trail effect, world limits.
void ProjectileProcess::UpdateMovement(float dt)
{
    if (!m_4c2)
    {
        const __m128 oldPos = Unk_OffsetToWorld(&m_boundFrame, m_700);
        const Unk_Vec4 acc = vf_6a0(dt);
        const __m128 vdt = _mm_set1_ps(dt);
        Unk_Vec4 probeEnd(Unk_OffsetToWorld(&m_boundFrame, m_700));
        __m128 newPos;
        if (m_4c1)
        {
            const __m128 vel = m_velocity.m;
            const __m128 newVel = _mm_add_ps(vel, _mm_mul_ps(vdt, acc.m));
            m_velocity.m = newVel;
            probeEnd.m = _mm_add_ps(probeEnd.m, _mm_mul_ps(vdt, newVel));
            const __m128 fall = _mm_mul_ps(vdt, _mm_mul_ps(vdt, _mm_mul_ps(acc.m, _mm_set1_ps(0.5f))));
            newPos = _mm_add_ps(_mm_mul_ps(vdt, vel), _mm_add_ps(oldPos, fall));
        }
        else
        {
            // Closed form from the spawn frame: the position now, and one step ahead for the probes.
            const __m128 kHalfY = _mm_setr_ps(0.0f, 0.5f, 0.0f, 0.5f);
            const float t = (float)(sub_0a74fc0()->m_frame - m_480) / 300.0f;
            const __m128 t0 = _mm_set1_ps(t);
            const __m128 t1 = _mm_set1_ps(t + dt);
            const __m128 from0 = m_spawnFrame.GetLocatorWs().m_pos.m;
            newPos = _mm_add_ps(_mm_add_ps(_mm_mul_ps(t0, m_4b0.m), from0),
                                _mm_mul_ps(t0, _mm_mul_ps(_mm_mul_ps(kHalfY, acc.m), t0)));
            const __m128 from1 = m_spawnFrame.GetLocatorWs().m_pos.m;
            probeEnd.m = _mm_add_ps(_mm_add_ps(_mm_mul_ps(t1, m_4b0.m), from1),
                                    _mm_mul_ps(t1, _mm_mul_ps(t1, _mm_mul_ps(kHalfY, acc.m))));
            m_velocity.m = _mm_mul_ps(_mm_sub_ps(newPos, oldPos), UnkV_RecipNR(vdt));
        }

        Unk_Vec4 probeStart(oldPos);
        DetectAndResolveSphereCollision(&probeEnd, &probeStart);

        const __m128 rot = m_boundFrame.GetLocatorWs().m_rot.m;
        sub_07cde20(Unk_Vec4(_mm_sub_ps(newPos, UnkQ_Rotate(rot, m_700.m))));
        RECON_ASSERT(Unk_IsFiniteLocator(m_boundFrame.GetLocatorWs()), "IsFinite(GetBoundFrame().GetLocator())",
                     PROJECTILE_PROCESS_FILE, "UpdateMovement", 0x2f5);
    }

    // The trail effect follows while it is alive.
    if (Unk_IsParticleAlive(m_680))
    {
        const Locator* pParent = m_6a0.GetParentSpace();
        const __m128 pos = m_boundFrame.GetLocatorWs().m_pos.m;
        const Unk_Vec4 posPs(UnkQ_InvRotate(pParent->m_rot.m, _mm_sub_ps(pos, pParent->m_pos.m)));
        const __m128 back = _mm_sub_ps(_mm_setzero_ps(), m_velocity.m);
        const Unk_Vec4 dir(UnkV_NormalizeOr(back, UnkV_Dot3(back, back), _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f)));
        const Unk_Vec4 up(_mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
        const Unk_Vec4 rot = sub_0c6e230(dir, up, true);
        sub_08cf040(g_16970f0, &m_680, posPs, rot);
    }

    sub_0679800();   // inlined in the original
}

// @func 0x00679f70
// Network-driven movement: take the interpolated frame of the snapshot; (re)start the trail effect
// when it is gone, and move it.
void ProjectileProcess::vf_668()
{
    BoundFrame frame;
    sub_0c058c0(&m_snapshot, this);
    if (!m_snapshot.Unk_NetSimpleSnapshot::GetSnapshotLocator(&frame))
        return;
    sub_07cddc0(frame);
    if (!Unk_IsParticleAlive(m_680))
        vf_6b0();
    const Locator* pParent = m_6a0.GetParentSpace();
    const __m128 pos = m_boundFrame.GetLocatorWs().m_pos.m;
    const Unk_Vec4 posPs(UnkQ_InvRotate(pParent->m_rot.m, _mm_sub_ps(pos, pParent->m_pos.m)));
    sub_08ceed0(g_16970f0, &m_680, &posPs);
}

// @func 0x0067a0b0
Unk_ProcessFrames ProjectileProcess::sub_067a0b0()
{
    Unk_ProcessFrames r;
    r.m_value = sub_0a74fc0()->m_frame - m_480;
    return r;
}

// @func 0x0067a0e0
// GetExplosionSettingsId [N]: 0 without an explosion; in network games +0x6c for (net) players; in
// the campaign +0x68 for owners friendly to faction sub_0062a50(); else +0x70.
U32 ProjectileProcess::GetExplosionSettingsId()
{
    const Unk_BulletSettings* pBulletSettings = (const Unk_BulletSettings*)LookupPointer(m_bulletSettingsId);
    RECON_ASSERT(pBulletSettings, "pBulletSettings", PROJECTILE_PROCESS_FILE, "GetExplosionSettingsId", 0x329);

    const Process* pOwner = sub_06778e0(this);   // inlined in the original
    if (!pBulletSettings->m_64)
        return 0;

    U32 explosionSettingsId;
    if (g_15dee08[0x32])
    {
        if (pOwner && (pOwner->field_30 == SID_NetCharacter || pOwner->field_30 == SID_Player))
            explosionSettingsId = pBulletSettings->m_6c;
        else
            explosionSettingsId = pBulletSettings->m_70;
    }
    else if (pOwner && g_1645f10.sub_07ce520(((const NdGameObject*)pOwner)->field_178, sub_0062a50()))
        explosionSettingsId = pBulletSettings->m_68;
    else
        explosionSettingsId = pBulletSettings->m_70;
    RECON_ASSERT(explosionSettingsId, "explosionSettingsId != INVALID_STRING_ID", PROJECTILE_PROCESS_FILE,
                 "GetExplosionSettingsId", 0x33f);
    return explosionSettingsId;
}

// @func 0x0067a270
const Unk_ExplosionSettings* ProjectileProcess::sub_067a270()
{
    const U32 id = GetExplosionSettingsId();
    return id ? (const Unk_ExplosionSettings*)LookupPointer(id) : NULL;
}

// @func 0x0067a290
U32 ProjectileProcess::vf_260()
{
    return ((const Unk_BulletSettings*)LookupPointer(m_bulletSettingsId))->m_d8;
}

// @func 0x0067a2b0
// Acceleration: gravity downwards.
Unk_Vec4 ProjectileProcess::vf_6a0(float dt)
{
    (void)dt;
    return Unk_Vec4(_mm_mul_ps(_mm_set1_ps(m_4cc), _mm_setr_ps(0.0f, -1.0f, 0.0f, 0.0f)));
}

// @func 0x0067a2d0
// AddToProjectileLimit [N]
void ProjectileProcess::AddToProjectileLimit()
{
    if (m_limitListIndex != kInvalidLimitListIndex || (m_flags & 2))
        return;
    m_limitListIndex = FindFreeProjectileLimitSlot();
    RECON_ASSERT(m_limitListIndex < kMaxProjectileLimit, "m_limitListIndex < kMaxProjectileLimit",
                 PROJECTILE_PROCESS_FILE, "AddToProjectileLimit", 0x373);
    Unk_ProcessHandle* pSlot = &g_160e1f0[m_limitListIndex];
    pSlot->m_pRec = m_pHandle;
    pSlot->m_id = field_8c;
}

static inline ProjectileProcess* Unk_LimitedProjectile(U32 i)
{
    return (ProjectileProcess*)Unk_ProcessFromHandle(g_160e1f0[i]);
}

// @func 0x0067a360
// FindFreeProjectileLimitSlot [N]: a slot without a live process, or the slot of the oldest
// projectile, which is killed.
U32 ProjectileProcess::FindFreeProjectileLimitSlot()
{
    U32 iOldest = kMaxProjectileLimit;
    I32 oldestAge = 0;
    for (U32 i = 0; i < kMaxProjectileLimit; i++)
    {
        const ProjectileProcess* p = Unk_LimitedProjectile(i);
        if (!p)
            return i;
        const I32 age = sub_0a74fc0()->m_frame - p->m_480;
        if (oldestAge < age)
        {
            oldestAge = age;
            iOldest = i;
        }
    }
    RECON_ASSERT(iOldest < kMaxProjectileLimit, "iOldest < kMaxProjectileLimit", PROJECTILE_PROCESS_FILE,
                 "FindFreeProjectileLimitSlot", 0x39f);

    ProjectileProcess* pVictim = Unk_LimitedProjectile(iOldest);
    RECON_ASSERT(pVictim, "pVictim", PROJECTILE_PROCESS_FILE, "FindFreeProjectileLimitSlot", 0x3a2);
    RECON_ASSERT(pVictim != this, "pVictim != this", PROJECTILE_PROCESS_FILE, "FindFreeProjectileLimitSlot", 0x3a3);
    RECON_ASSERT(pVictim->m_limitListIndex == iOldest, "pVictim->m_limitListIndex == iOldest",
                 PROJECTILE_PROCESS_FILE, "FindFreeProjectileLimitSlot", 0x3a4);
    sub_0776d40(&g_1642b90, "WARNING: More than %u projectiles in world - removed a %s!\n", kMaxProjectileLimit,
                pVictim->field_28);
    sub_0a7f5b0(pVictim);
    RECON_ASSERT(Unk_LimitedProjectile(iOldest) == NULL, "g_hLimitedProjectile[iOldest].ToProcess() == NULL",
                 PROJECTILE_PROCESS_FILE, "FindFreeProjectileLimitSlot", 0x3ab);
    return iOldest;
}

// @func 0x0067a6a0
// RemoveFromProjectileLimit [N]
void ProjectileProcess::RemoveFromProjectileLimit()
{
    if ((m_flags & 2) || m_limitListIndex == kInvalidLimitListIndex)
        return;
    RECON_ASSERT(m_limitListIndex < kMaxProjectileLimit, "m_limitListIndex < kMaxProjectileLimit",
                 PROJECTILE_PROCESS_FILE, "RemoveFromProjectileLimit", 0x37c);
    g_160e1f0[m_limitListIndex].m_pRec = NULL;
    g_160e1f0[m_limitListIndex].m_id = 0;
    m_limitListIndex = kInvalidLimitListIndex;
}

// @func 0x0067a730
// GetProjectileLimitCount [N]
U32 GetProjectileLimitCount()
{
    U32 count = 0;
    for (U32 i = 0; i < kMaxProjectileLimit; i++)
    {
        const ProjectileProcess* pProj = Unk_LimitedProjectile(i);
        if (!pProj)
            continue;
        RECON_ASSERT(pProj->m_limitListIndex != kInvalidLimitListIndex,
                     "pProj->m_limitListIndex != kInvalidLimitListIndex", PROJECTILE_PROCESS_FILE,
                     "GetProjectileLimitCount", 0x3b9);
        count++;
    }
    return count;
}

// @func 0x0067a850
// GetLimitedProjectile [N]
ProjectileProcess* GetLimitedProjectile(U32 index)
{
    U32 count = 0;
    for (U32 i = 0; i < kMaxProjectileLimit; i++)
    {
        ProjectileProcess* pProj = Unk_LimitedProjectile(i);
        if (!pProj)
            continue;
        if (count == index)
            return pProj;
        RECON_ASSERT(pProj->m_limitListIndex != kInvalidLimitListIndex,
                     "pProj->m_limitListIndex != kInvalidLimitListIndex", PROJECTILE_PROCESS_FILE,
                     "GetLimitedProjectile", 0x3cc);
        count++;
    }
    return NULL;
}

// @func 0x0067a970 sym=_ZL25ProjectileProcess_FactoryPvS_
// Name: DB 'ProjectileProcess::$TypeFactory' [string-evidence: type record].
static void* ProjectileProcess_Factory(void* a, void* b)
{
    (void)a;
    if (b == NULL)
        b = operator new(sizeof(ProjectileProcess));
    return new (b) ProjectileProcess();
}

// @func 0x0067aac0
// Enter: trail effect; in network games the first position event is due in 30 frames.
void ProjectileProcess::Active::Enter()
{
    ((ProjectileProcess*)m_pOwner)->vf_6b0();
    m_18 = 0;
    if (g_15dee08[0x32])
        m_18 = g_156a480->field_250 + 0x1e;
}

// @func 0x0067ab10
void ProjectileProcess::Active::Update()
{
    ProjectileProcess* pSelf = (ProjectileProcess*)m_pOwner;
    // Q14: Read the simulation step before dispatching UpdateMovement.
    const float dt = sub_08e41b0();
    pSelf->UpdateMovement(dt);
    if (g_15dee08[0x32])
    {
        const I32 frame = g_156a480->field_250;
        if (frame >= m_18)
        {
            sub_03d8f10(pSelf);
            m_18 = frame + 0x1e;
        }
    }
}

// @func 0x0067ab80
// Name: DB 'ProjectileProcess::Active::$StateFactory' [string-evidence: state record].
Unk_ProcessStateObj* ProjectileProcess::Active::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Active* s = new Active;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x0067abc0
void ProjectileProcess::vf_58()
{
    sub_0a802a0(this, &g_160e5a0);
}

// @func 0x0067abd0
void ProjectileProcess::NetMove::Update()
{
    ((ProjectileProcess*)m_pOwner)->vf_668();
}

// @func 0x0067abe0
// Name: DB 'ProjectileProcess::NetMove::$StateFactory' [string-evidence: state record].
Unk_ProcessStateObj* ProjectileProcess::NetMove::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    NetMove* s = new NetMove;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x0067ac10
void ProjectileProcess::vf_658()
{
    sub_0a802a0(this, &g_160e5c0);
}

// @func 0x0067ac20
// EmitProjectileProcess [N].  Grenades of anyone but the player roll +0x92 against +0x08 of record
// 0x880397e9.  Throwables (and pustules) are launched at once; a grenade is announced to the network.
Process* EmitProjectileProcess(StringId32 type, NdGameObject* pOwner, const Locator* pLoc, const Unk_Vec4* pVelocity,
                               U32 settingsId, U32 a6, const BoundFrame* pTargetFrame)
{
    Unk_ProjectileSpawn info;
    const Unk_Binding binding = pOwner ? pOwner->sub_07cdf80() : Unk_Binding();
    info.m_frame = BoundFrame(*pLoc, binding);
    info.m_velocity = *pVelocity;
    RECON_ASSERT(Unk_IsFinite3(info.m_velocity.m), "IsFinite(info.m_velocity)", PROJECTILE_PROCESS_FILE,
                 "EmitProjectileProcess", 0x40b);
    Unk_SetHandle(&info.m_hOwner, pOwner);
    info.m_settingsId = settingsId;
    info.m_174 = a6;
    if (pTargetFrame)
    {
        info.m_98 = 1;
        info.m_targetFrame = *pTargetFrame;
    }

    if (type == SID_ProjectileGrenade && Unk_ProcessFromHandle(info.m_hOwner) &&
        Unk_ProcessFromHandle(info.m_hOwner)->field_30 != SID_Player)
    {
        const U8* pRecord = (const U8*)LookupPointer(0x880397e9);   // record type UNRESOLVED
        info.m_92 = *(const float*)(pRecord + 8) > sub_0c6f700();
    }

    Locator loc = *pLoc;
    Unk_SpawnInfo_14ed1f0 spawn(type);
    spawn.field_20 = &loc;
    spawn.field_28 = &info;
    spawn.field_10 = g_1769bb0.field_c0;
    Process* p = sub_0a80bb0(&spawn, NULL);

    if (type == SID_ProjectileInfectedPustule || type == SID_ProjectileThrowable)
    {
        // UNRESOLVED: ProjectileInfectedPustule is another TU's class; slot +0x6b8 is called on both.
        if (p)
            ((ProjectileThrowable*)p)->vf_6b8(*pVelocity, 0, 0.0f);
    }
    else if (type == SID_ProjectileGrenade)
        SendNetEventEmitGrenade(p);
    return p;
}

// @func 0x0067afe0
Process* sub_067afe0(StringId32 type, NdGameObject* pOwner, const Locator* pLoc, const Unk_Vec4* pTarget,
                     const Unk_Vec4* pAccel, U32 settingsId, U32 a7, float speed)
{
    const Unk_Vec4 velocity = sub_06b9670(pLoc->m_pos, pTarget, pAccel, speed);
    return EmitProjectileProcess(type, pOwner, pLoc, &velocity, settingsId, a7, NULL);
}

// @func 0x0067b050
Process* sub_067b050(NdGameObject* pOwner, U32 settingsId, const Locator* pLoc, const Unk_Vec4* pVelocity)
{
    return EmitProjectileProcess(SID_ProjectileGrenade, pOwner, pLoc, pVelocity, settingsId, 0, NULL);
}

// @func 0x0067b080
void sub_067b080(NdGameObject* pOwner, U32 settingsId, const Locator* pLoc, const Unk_Vec4* pTarget,
                 const Unk_Vec4* pAccel, U32 count, bool passTarget, float speed, float spacingDeg)
{
    const Unk_Vec4 velocity = sub_06b9670(pLoc->m_pos, pTarget, pAccel, speed);
    const Locator target(pTarget->m, _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
    const BoundFrame frame(target, Unk_Binding((const RigidBody*)NULL));
    if (count == 0)
        return;
    const float half = ((float)count + -1.0f) * 0.5f;
    const BoundFrame* pFrame = passTarget ? &frame : NULL;
    for (U32 i = 0; i != count; i++)
    {
        const float yaw = ((float)(I32)i - half) * spacingDeg * 0.0174533f;
        const Unk_Vec4 rot = sub_0cd1360(0.0f, yaw, 0.0f, 0);
        const Unk_Vec4 v(UnkQ_Rotate(rot.m, velocity.m));
        EmitProjectileProcess(SID_ProjectileGrenade, pOwner, pLoc, &v, settingsId, 0, pFrame);
    }
}

// @func 0x0067b240 sym=_ZN17ProjectileProcessD2Ev
// @func 0x0067b280 sym=_ZN17ProjectileProcessD0Ev
ProjectileProcess::~ProjectileProcess()
{
}

// @func 0x0067b2c0
void ProjectileProcess::vf_670(const Unk_Vec4*, const Unk_Vec4*, const Unk_Vec4*, RigidBody*)
{
}

// @func 0x0067b2d0
bool ProjectileProcess::vf_6a8(RigidBody*)
{
    return false;
}

// @func 0x0067b2e0 sym=_ZN17ProjectileProcess6ActiveD2Ev
// @func 0x0067b2f0 sym=_ZN17ProjectileProcess6ActiveD0Ev
ProjectileProcess::Active::~Active()
{
}

// @func 0x0067b310 sym=_ZN17ProjectileProcess7NetMoveD2Ev
// @func 0x0067b320 sym=_ZN17ProjectileProcess7NetMoveD0Ev
ProjectileProcess::NetMove::~NetMove()
{
}

// @func 0x0067b340
void Unk_14cc9a0::vf_20(char* pBuf, U32 size)
{
    const U32 count = GetProjectileLimitCount();
    snprintf(pBuf, size, "Num Grenades:      %3u (max %3u)\n\n", count, kMaxProjectileLimit);
}

alignas(8) static U8 g_160e4f8[sizeof(Unk_14cc9a0)];   // Unk_14cc9a0, built by the static initialiser

// @func 0x0067b370 sym=_GLOBAL__sub_I_projectile_process.cpp
// Static initialiser: the limit list, the debug display object, type "ProjectileProcess" (parent
// "NdDrawableObject", 0x10000), states "Active" and "NetMove" (priority 6).
static void RegisterTypes()
{
    static const char kName[] = "ProjectileProcess";
    g_160e1e8 = 0;
    for (U32 i = 0; i < kMaxProjectileLimit; i++)
    {
        g_160e1f0[i].m_pRec = NULL;
        g_160e1f0[i].m_id = 0;
    }
    new (g_160e4f8) Unk_14cc9a0;

    Unk_TypeRecord* pRecord = (Unk_TypeRecord*)g_160e510;
    const StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0(pRecord, (void*)kName, id, ProjectileProcess_Factory, 0x10000,
                StringToStringId("NdDrawableObject", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, pRecord, g_1520448);
    sub_001b9a0(&g_160e5a0, kName, "Active", ProjectileProcess::Active::StateFactory,
                StringToStringId("Active", true), 6);
    sub_001b9a0(&g_160e5c0, kName, "NetMove", ProjectileProcess::NetMove::StateFactory,
                StringToStringId("NetMove", true), 6);
}
// Q14: internal linkage, so the constructor is inlined into the static initialiser.
namespace {
struct Unk_Init661 { Unk_Init661() { RegisterTypes(); } } s_init661;
}  // namespace
