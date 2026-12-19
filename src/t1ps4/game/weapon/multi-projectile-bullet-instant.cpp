// multi-projectile-bullet-instant.cpp
//
// TU 671 (0x69d240..0x69f65f, 13 functions, all reconstructed).  Reconstruction by play-3.
// Original path (assert file string of SetupAndKickCollisionJob, unique-cpp-path-string):
//   c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/weapon/multi-projectile-bullet-instant.cpp
//
// MultiProjectileBulletInstant: one shot with several pellets (shotgun-like weapons).  Init casts
// one ray per pellet; the first update collects the points hit on each process, spawns the impact
// effects and sends one attack per process.
//
// Names with image evidence [N]: MultiProjectileBulletInstant (type record; its Init in a message),
// SetupAndKickCollisionJob (assert function name), m_rayJob (assert text).
#include <stddef.h>
#include <stdint.h>

#include "unk/static-init.h"
#include "unk/assert.h"
#include "unk/process.h"
#include "unk/ndlib-util.h"      // Unk_TypeRecord, StringToStringId
#include "unk/simd-vec.h"
#include "unk/bound-frame.h"
#include "unk/startup.h"         // PushAllocator, sub_0c84610, sub_0c84a70
#include "unk/script.h"          // LookupPointerOrDefault, sub_0bc4820
#include "unk/level.h"           // sub_07e5540
#include "unk/game-object.h"     // sub_0935bc0.., sub_0866810, sub_08cffe0
#include "unk/ndphys.h"          // Unk_CastJob, Unk_CastHit
#include "unk/game-ai.h"         // sub_0062b50, g_1645f10, sub_049c950
#include "unk/game-net.h"        // sub_03f4800
#include "unk/game-player.h"     // g_15f5110
#include "unk/game-weapon.h"

void* operator new(size_t size);
void* operator new[](size_t size);
void  operator delete(void* p) noexcept;
inline void* operator new(size_t, void* p) noexcept { return p; }

#define MULTI_BULLET_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/weapon/multi-projectile-bullet-instant.cpp"

// Call of a vtable slot by offset, used where the shared class declares the slot with another
// prototype.
#define UNK_VCALL(R, obj, off, ...) \
    ((R (*)(void*, ##__VA_ARGS__))((*(void***)(obj))[(off) / 8]))

static Unk_StaticWord g_160f8c0(0);   // [V] 0; no use found
Unk_TypeRecord g_160f8c8;   // type "MultiProjectileBulletInstant"

enum { kMaxTargets = 25 };   // [V] array sizes 0x64, 0xc8, 0xbea0

// vtable 0x14cfb88, 0x480 bytes.  File-local: no other TU uses the class.
class MultiProjectileBulletInstant : public ProjectileBase
{
public:
    MultiProjectileBulletInstant() { sub_0935bc0(Job()); }
    virtual ~MultiProjectileBulletInstant();                        // +0x000 0x69f550, +0x008 D0 0x69f590
    virtual void vf_10(I64 delta, uintptr_t lo, uintptr_t hi);      // +0x010 0x69f520 relocate
    virtual I32  vf_60(Unk_ProcessSpawnInfo* pInfo);                // +0x060 0x69d400 Init [N message]
    virtual bool vf_180();                                          // +0x180 0x69e640
    virtual void vf_188();                                          // +0x188 0x69f3d0

    void SetupAndKickCollisionJob(const Unk_MultiBulletSpawn* pSpawn);   // 0x69d780 [N]
    U32  sub_069dd20(Process* pHit, U32 numExtra, const Unk_MultiBulletSpawn* pSpawn, float dist);
    void sub_069de60(Process* pHit, U32 numExtra, const Unk_MultiBulletSpawn* pSpawn, const Unk_AttackPoints* pPoints,
                     const Unk_HitBody* pBodies);
    void sub_069e660(const Unk_MultiBulletSpawn* pSpawn);
    bool sub_069f3e0(U32 key, U32 subKey, float* pA0, float* pA1, float* pA2, float* pB0, float* pB1, float* pB2);

    Unk_CastJob* Job() { return (Unk_CastJob*)m_rayJob; }

    Unk_MultiBulletSpawn m_multiSpawn;        // +0x2b0 [V] copy of the spawn data
    alignas(16) U8       m_rayJob[0xd0];      // +0x390 [N 'm_rayJob']
    Unk_PelletTargets    m_targets;           // +0x460 [V]
    U8                   pad_470[0x10];
};
static_assert(offsetof(MultiProjectileBulletInstant, m_rayJob) == 0x390, "MultiProjectileBulletInstant");
static_assert(sizeof(MultiProjectileBulletInstant) == 0x480, "MultiProjectileBulletInstant");

static inline Unk_ProcessHandle HandleOf(const Process* p)
{
    Unk_ProcessHandle h;
    h.m_pRec = p ? p->m_pHandle : NULL;
    h.m_id = p ? p->field_8c : 0;
    return h;
}
static inline Process* FromHandle(const Unk_ProcessHandle& h) { return Unk_ProcessFromHandle(h.m_pRec, h.m_id); }

// @func 0x0069d240
// Name: DB 'MultiProjectileBulletInstant::$TypeFactory' [string-evidence: type record].
static void* MultiProjectileBulletInstant_Factory(void* a, void* b)
{
    (void)a;
    if (b == NULL)
        b = operator new(sizeof(MultiProjectileBulletInstant));
    return new (b) MultiProjectileBulletInstant;
}

// @func 0x0069d400
// Init.  The result of the base Init is ignored, like in the original.
I32 MultiProjectileBulletInstant::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    const Unk_MultiBulletSpawn* pSpawn = (const Unk_MultiBulletSpawn*)pInfo->field_28;
    m_multiSpawn = *pSpawn;
    m_pSettings = pSpawn->m_pSettings;
    ProjectileBase::vf_60(pInfo);

    if (pSpawn->m_d0) {
        m_targets.m_count = 0;
        m_targets.m_capacity = 0x10;
        m_targets.m_pItems = (Unk_PelletTarget*)operator new[](0x10 * sizeof(Unk_PelletTarget));
    }
    SetupAndKickCollisionJob(pSpawn);

    // Trail effect from the muzzle.
    StringId32 effect = m_pSettings->m_78;
    if ((pSpawn->m_flags & 2) && m_pSettings->m_84 != 0)
        effect = m_pSettings->m_84;
    if (effect != 0) {
        Unk_Binding binding;
        if (Process* pOwner = FromHandle(pSpawn->m_hOwner)) {
            if (pSpawn->m_flags & 0x400)
                binding = sub_07e5540((Unk_AttachObj*)pOwner, 0);
            else
                binding = ((NdGameObject*)pOwner)->sub_07cdf80();
        }
        const __m128 d = pSpawn->m_dir.m;
        const Unk_Vec4 dir(_mm_mul_ps(d, UnkV_RsqrtNR(UnkV_Dot3(d, d))));
        const Unk_Vec4 up(_mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
        const Unk_Vec4 rot = sub_0c6e230(dir, up, true);
        const BoundFrame frame(Locator(pSpawn->m_muzzle.m, rot.m), binding);
        sub_08cffe0(g_16970f0, &frame, effect, m_pHandle, field_8c, MULTI_BULLET_FILE, 0x3e);
    }
    return 0;
}

// @func 0x0069d780
// One ray per pellet: first towards the targets chosen by sub_06aa8c0, the rest scattered about the
// aim direction.
void MultiProjectileBulletInstant::SetupAndKickCollisionJob(const Unk_MultiBulletSpawn* pSpawn)
{
    Unk_CastJob* pJob = Job();
    RECON_ASSERT(!sub_0935fa0(pJob), "!m_rayJob.IsValid()", MULTI_BULLET_FILE, "SetupAndKickCollisionJob", 0x101);
    if (sub_0935fa0(pJob))
        sub_0935fc0(pJob);
    if (pSpawn->m_d0)
        sub_06aa8c0(pSpawn, &m_targets);

    const U32 count = (U32)pSpawn->m_pPellets->m_numPellets;
    const float wideFraction = pSpawn->m_pPellets->m_40;
    sub_0935c70(pJob, (I32)count, 8, 0, 0xe, 0, 0);

    const __m128 d = pSpawn->m_dir.m;
    const Unk_Vec4 aim(UnkV_NormalizeOr(d, UnkV_Dot3(d, d), _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f)));

    U32 i = 0;
    for (; i < count && i < m_targets.m_count; i++) {
        const __m128 e = _mm_sub_ps(m_targets.m_pItems[i].m_pos.m, pSpawn->m_pos.m);
        const Unk_Vec4 dir(UnkV_NormalizeOr(e, UnkV_Dot3(e, e), aim.m));
        sub_0936090(pJob, (I32)i, &pSpawn->m_pos, &dir, pSpawn->m_length);
        const Unk_ProcessHandle hIgnore = HandleOf(FromHandle(pSpawn->m_hOwner));
        sub_0936310(pJob, (I32)i, 0x40e4, 0, &hIgnore);
    }

    U64 mask = 0x17cade;
    if (Process* pOwner = FromHandle(m_hOwner)) {
        const U8 faction = ((NdGameObject*)pOwner)->field_178;
        if (g_1645f10.sub_07ce550(faction, sub_0062b50(0)))
            mask = 0x17cafe;
    }

    if (i < count) {
        const U32 numWide = (U32)(I64)((float)(I32)count * wideFraction);
        for (; i != count; i++) {
            const Unk_PelletSettings* pPellets = pSpawn->m_pPellets;
            const float factor = i >= (U32)pPellets->m_numPellets - numWide ? pPellets->m_38 : pPellets->m_3c;
            const float spread = sub_06c52a0(pSpawn->m_weaponId, (const Unk_WeaponUpgrades*)&pSpawn->m_tag);
            const Unk_Vec4 dir = ComputeAccuracy(aim, spread * factor);
            sub_0936090(pJob, (I32)i, &pSpawn->m_pos, &dir, pSpawn->m_length);
            if (!(pSpawn->m_flags & 2)) {
                Unk_ProcessHandle hNone;
                hNone.m_pRec = NULL;
                hNone.m_id = 0;
                sub_0936310(pJob, (I32)i, mask, 0, &hNone);
            } else {
                const Unk_ProcessHandle hIgnore = HandleOf(FromHandle(pSpawn->m_hOwner));
                sub_0936310(pJob, (I32)i, 0x17cafe, 0, &hIgnore);
            }
        }
    }
    sub_0935e50(pJob, "", 0, "", 0);
}

// @func 0x0069dd20
// Damage for a process hit at a mean distance.  numExtra: hits after the first one; 0 gives 0.
// When slot +0x470 answers false the distance does not count.
U32 MultiProjectileBulletInstant::sub_069dd20(Process* pHit, U32 numExtra, const Unk_MultiBulletSpawn* pSpawn, float dist)
{
    if (numExtra == 0)
        return 0;

    float damage;
    bool byDistance;   // set by the process, true without one
    if (pHit != NULL)
        UNK_VCALL(void, pHit, 0x470, bool*)(pHit, &byDistance);   // UNRESOLVED: role, result not used
    else
        byDistance = true;
    if (!byDistance) {
        damage = 100.0f;
    } else {
        if (pSpawn->m_pPellets->m_pCurve == NULL)
            return 0;
        const float range = sub_06c5190(pSpawn->m_weaponId, (const Unk_WeaponUpgrades*)&pSpawn->m_tag);
        const float curveRange = sub_0866d50(pSpawn->m_pPellets->m_pCurve);
        float x = dist / (range / curveRange);
        if (pSpawn->m_flags & 0x80)
            x = x / pSpawn->m_pPellets->m_c4;
        damage = sub_0866810(pSpawn->m_pPellets->m_pCurve, x);
        if (g_15dee08[0x32])
            damage = damage < pSpawn->m_pPellets->m_50 ? damage : pSpawn->m_pPellets->m_50;
        if (pHit == NULL)
            return (U32)(I64)damage;
    }
    const U32 base = (U32)sub_06b9f80(m_weaponId, &m_tag, (Character*)pHit, NULL, NULL);
    damage = damage * ((float)base / 100.0f);
    return (U32)(I64)damage;
}

// @func 0x0069de60
// Builds and sends the attack for one process.
void MultiProjectileBulletInstant::sub_069de60(Process* pHit, U32 numExtra, const Unk_MultiBulletSpawn* pSpawn,
                                               const Unk_AttackPoints* pPoints, const Unk_HitBody* pBodies)
{
    if (m_flags & 0x40)
        return;

    // Mean distance of the points from the shooter.  Original bug: the shooter is not tested.
    const Locator ownerLoc = ((NdGameObject*)FromHandle(m_hOwner))->m_boundFrame.GetLocatorWs();
    float dist = 0.0f;
    const U32 numPoints = pPoints->m_numPoints;
    if (numPoints != 0) {
        for (U32 i = 0; i < numPoints; i++) {
            const __m128 d = _mm_sub_ps(ownerLoc.m_pos.m, pPoints->m_points[i].m_pos.m);
            dist += _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d, d)));
        }
        dist /= (float)numPoints;
    }

    const U16 flags = m_flags;
    U32 damage = 0;
    bool special = false;
    bool found = false;
    for (U32 i = 0; i < m_targets.m_count; i++) {
        const Unk_PelletTarget* t = &m_targets.m_pItems[i];
        if (FromHandle(t->m_hProcess) == pHit) {
            damage = m_targets.m_pItems[i].m_damage;
            special = m_targets.m_pItems[i].m_24 != 0;
            found = true;
            break;
        }
    }
    if (!found) {
        if (flags & 1)
            damage = sub_069dd20(pHit, numExtra, pSpawn, dist);
        else
            damage = m_multiSpawn.m_damageA;
    }

    bool b;   // set by the process, true without one
    if (pHit != NULL)
        UNK_VCALL(void, pHit, 0x470, bool*)(pHit, &b);
    else
        b = true;
    if (damage == 0 && b)
        return;
    if ((flags & 1) && g_15e19c4 && pPoints->m_numPoints != 0)
        damage = pPoints->m_points[0].m_damage;

    Unk_BulletAttack attack;
    Unk_BulletAttack_Open(&attack, 0);
    attack.m_kind = 0;
    attack.m_hAttacker.m_id = m_hOwner.m_id;
    attack.m_hAttacker.m_pRec = m_hOwner.m_pRec;
    attack.m_flags = (U16)((attack.m_flags + m_pSettings->m_64 * 2) | ((m_flags >> 2) & 4) | (U32)special);
    attack.m_damageType = 3;
    attack.m_frame = m_initialPosBound;
    attack.m_flags = (U16)((attack.m_flags & 0xff7f) | ((pSpawn->m_flags >> 7) & 0x80));
    if (pHit != NULL && Unk_TypeRecordIsA(pHit->field_38, g_156feb0)) {
        const bool c = sub_00c4370(pHit, pBodies);
        attack.m_flags = (U16)((attack.m_flags & 0xfeff) | ((U32)c << 8));
    }

    const float fDamage = (float)damage;
    const Unk_BulletSettingsExt* pExt = Unk_SettingsExt(m_pSettings);
    attack.m_86c = fDamage * pExt->m_c4 / 100.0f / (float)pSpawn->m_pPellets->m_numPellets;
    attack.m_874 = pExt->m_c8;
    attack.m_weaponId = m_weaponId;
    attack.m_tag = m_tag;
    attack.m_points.m_numPoints = pPoints->m_numPoints;
    for (U32 i = 0; i < Unk_AttackPoints::kMaxPoints; i++)
        attack.m_points.m_points[i] = pPoints->m_points[i];
    attack.m_points.m_damage = damage;
    attack.m_points.m_790 = pSpawn->m_48;

    if (b) {
        // All points at the joint 0x3664cf97 of the process (the world origin without one), along
        // the shot.
        __m128 pos = _mm_setzero_ps();
        if (pHit != NULL)
            pos = UNK_VCALL(Locator, pHit, 0x258, U32)(pHit, 0x3664cf97).m_pos.m;
        const U32 n = attack.m_points.m_numPoints;
        if (n != 0) {
            const __m128 d = pSpawn->m_dir.m;
            const __m128 dir = UnkV_NormalizeOr(d, UnkV_Dot3(d, d), _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f));
            const U32 share = (U32)(I64)(fDamage / (float)n);
            for (U32 i = 0; i < n; i++) {
                attack.m_points.m_points[i].m_pos.m = pos;
                attack.m_points.m_points[i].m_dir.m = dir;
                attack.m_points.m_points[i].m_damage = share;
            }
        }
    } else {
        const U32 n = attack.m_points.m_numPoints;
        if (n != 0) {
            const U32 share = (U32)(I64)(fDamage / (float)n);
            for (U32 i = 0; i < n; i++)
                attack.m_points.m_points[i].m_damage = share;
        }
    }

    if (g_15dee08[0x32]) {
        const U8* pTracker = (const U8*)sub_03f4800(g_15d5d40, FromHandle(m_hOwner));
        if (pTracker != NULL)
            attack.m_878 = (U8)((attack.m_878 & 0xfe) | pTracker[0xabe]);
    }
    sub_06b9170(pHit, attack.Get());
    Unk_BulletAttack_Close(&attack);
}

// @func 0x0069e640
bool MultiProjectileBulletInstant::vf_180()
{
    sub_069e660(&m_multiSpawn);
    return false;
}

// @func 0x0069e660
// Collects the hits of all rays by process, spawns the impact effects and sends the attacks.
void MultiProjectileBulletInstant::sub_069e660(const Unk_MultiBulletSpawn* pSpawn)
{
    Unk_CastJob* pJob = Job();
    if (!sub_0935fa0(pJob))
        return;
    sub_0927f80(pJob);

    Unk_AllocContext ctx;
    ctx.field_00 = 0xb;
    PushAllocator(&ctx, "", 0, "");
    const U32 numProbes = pJob->m_numProbes;
    U32* pExtra = (U32*)operator new[](kMaxTargets * sizeof(U32));   // hits after the first one
    Process** ppTargets = (Process**)operator new[](kMaxTargets * sizeof(Process*));
    Unk_AttackPoints* pPoints = new Unk_AttackPoints[kMaxTargets];

    // Bodies hit by the first ray.  Original bug: the list ends at a body id of 0, but all nine
    // entries can be in use.
    Unk_HitBody bodies[9];
    for (U32 i = 0; i < 9; i++) {
        bodies[i].m_pid = 0;
        bodies[i].m_body = 0;
    }
    U32 numBodies = 0;
    const U32 numHits = sub_09367e0(pJob, 0);
    for (U32 i = 0; i < numHits; i++) {
        const Unk_ProbeHitObject obj = sub_0936bc0(pJob, 0, (I32)i);
        Process* p = Unk_ProcessFromHandle((Unk_ProcessHandleRec*)obj.m_rec, obj.m_pid);
        if (p == NULL || obj.m_hBody.m_pBody == NULL)
            continue;
        const U32 pid = p->field_8c;
        const U32 body = sub_0907650(obj.m_hBody.m_pBody);
        if (body == 0)
            continue;
        bodies[numBodies].m_body = body;
        bodies[numBodies].m_pid = pid;
        numBodies++;
        if (numBodies >= 9)
            break;
    }

    U32 numTargets = 0;
    for (U32 i = 0; i != numProbes; i++) {
        Unk_14d3658 filter(false, false);
        Unk_CastHitIterator it;
        sub_08e8db0(&it, pJob, i, &filter);
        Unk_CastHit hit;
        while (sub_08e8df0(&it, &hit)) {
            Process* p = Unk_ProcessFromHandle(hit.m_rec, hit.m_pid);
            const void* pCharacter = sub_07be670(p);
            if (pCharacter != NULL && (m_flags & 0x100))
                continue;
            const Unk_Vec4 pos(hit.m_point);
            const Unk_Vec4 normal(hit.m_normal);
            if (i % pSpawn->m_pPellets->m_44 == 0) {
                const U64 surface = hit.m_surface;
                if (p == NULL)
                    CollideProjectile(&pos, (surface & 0x4000) ? 2 : 1, &surface, &normal, NULL);
                else if (p->field_30 == 0xa5a63e9b && !m_pSettings->m_64)
                    CollideProjectile(&pos, 5, &surface, &normal, p);
                else if (!Unk_TypeRecordIsA(p->field_38, &g_1645530) || m_pSettings->m_64)
                    CollideProjectile(&pos, 3, &surface, &normal, p);
            }
            const bool debug = g_15f5110[0x150] != 0;
            if (debug)
                sub_09366b0(pJob, (I32)i);   // result not used
            if (p == NULL)
                continue;

            Unk_AttackPoint point;
            point.m_pos = pos;
            sub_0a6dec0(&point.m_hBody, hit.m_pBody);
            point.m_dir = sub_09366f0(pJob, (I32)i);
            point.m_normal = normal;
            point.m_40 = hit.m_38;
            point.m_damage = pCharacter != NULL ? pSpawn->m_damageA : pSpawn->m_damageB;

            U32 j = 0;
            while (j < numTargets && ppTargets[j] != p)
                j++;
            if (j < numTargets) {
                Unk_AttackPoints* pRec = &pPoints[j];
                const U32 n = pRec->m_numPoints;
                if (n <= 0x17) {
                    pRec->m_points[n] = point;
                    pRec->m_numPoints = n + 1;
                    pRec->m_damage += point.m_damage;
                } else {
                    sub_0c84610(6);
                    sub_0c84a70("MultiProjectileBulletInstant::Init() - Too many attack points\n");
                }
                pExtra[j]++;
            } else if (numTargets <= 0x18) {
                // The first hit counts neither in pExtra nor in m_damage of the record.
                ppTargets[numTargets] = p;
                pExtra[numTargets] = 0;
                pPoints[numTargets].m_numPoints = 1;
                pPoints[numTargets].m_points[0] = point;
                numTargets++;
            }
        }
    }

    if (pSpawn->m_flags & 4) {
        // The chosen target is always attacked.  Original bugs: its pExtra entry is not set, and
        // the arrays have no room for it after 25 other targets.
        bool found = false;
        for (U32 j = 0; j < numTargets; j++) {
            Process* p = ppTargets[j];
            if (p == FromHandle(pSpawn->m_10))
                found = true;
        }
        if (!found)
            ppTargets[numTargets++] = FromHandle(pSpawn->m_10);
    }

    if (numTargets == 0)
        sub_06b92f0((Character*)sub_049c950(FromHandle(m_hOwner)));
    for (U32 j = 0; j < numTargets; j++)
        sub_069de60(ppTargets[j], pExtra[j], pSpawn, &pPoints[j], bodies);
    PopAllocator();
}

// @func 0x0069f3d0
void MultiProjectileBulletInstant::vf_188()
{
}

// @func 0x0069f3e0
// Two float triples of a DC table (0xd9e938b1 in a net game, else 0x5341a54d): the default entry
// 0xf19e22dc, then the entry subKey over it.  Returns true when both triples were found.
// UNRESOLVED: no caller found; the first argument is not used (a member function [I]).
bool MultiProjectileBulletInstant::sub_069f3e0(U32 key, U32 subKey, float* pA0, float* pA1, float* pA2, float* pB0, float* pB1,
                                               float* pB2)
{
    struct Entry   // [V]
    {
        const float* m_pA;
        const float* m_pB;
    };
    const void* pTable = LookupPointerOrDefault(g_15dee08[0x32] ? 0xd9e938b1 : 0x5341a54d, NULL);
    if (pTable == NULL)
        return false;
    const Unk_DcMap* pMap = (const Unk_DcMap*)sub_0bc4820((const Unk_DcMap*)pTable, key);
    if (pMap == NULL)
        return false;
    const Entry* pEntry = (const Entry*)sub_0bc4820(pMap, subKey);
    const Entry* pDefault = (const Entry*)sub_0bc4820(pMap, 0xf19e22dc);

    bool a = false;
    bool b = false;
    if (pDefault != NULL) {
        if (pDefault->m_pA != NULL) {
            *pA0 = pDefault->m_pA[0];
            *pA1 = pDefault->m_pA[1];
            *pA2 = pDefault->m_pA[2];
            a = true;
        }
        if (pDefault->m_pB != NULL) {
            *pB0 = pDefault->m_pB[0];
            *pB1 = pDefault->m_pB[1];
            *pB2 = pDefault->m_pB[2];
            b = true;
        }
    }
    if (pEntry != NULL) {
        if (pEntry->m_pA != NULL) {
            *pA0 = pEntry->m_pA[0];
            *pA1 = pEntry->m_pA[1];
            *pA2 = pEntry->m_pA[2];
            a = true;
        }
        if (pEntry->m_pB != NULL) {
            *pB0 = pEntry->m_pB[0];
            *pB1 = pEntry->m_pB[1];
            *pB2 = pEntry->m_pB[2];
            b = true;
        }
    }
    return a && b;
}

// @func 0x0069f520
void MultiProjectileBulletInstant::vf_10(I64 delta, uintptr_t lo, uintptr_t hi)
{
    char* p = (char*)m_targets.m_pItems;
    if (p < (char*)hi && p >= (char*)lo && p)
        m_targets.m_pItems = (Unk_PelletTarget*)(p + delta);
    Process::vf_10(delta, lo, hi);
}

// @func 0x0069f550
// @func 0x0069f590 sym=_ZN28MultiProjectileBulletInstantD0Ev
MultiProjectileBulletInstant::~MultiProjectileBulletInstant()
{
    m_targets.m_count = 0;   // destructor of m_targets, which is a member after m_rayJob
    sub_0927c10(Job());
}

// @func 0x0069f5e0 sym=_GLOBAL__sub_I_multi_projectile_bullet_instant.cpp
static void RegisterTypes()
{
    static const char kName[] = "MultiProjectileBulletInstant";
    const StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0(&g_160f8c8, (void*)kName, id, MultiProjectileBulletInstant_Factory, 0x1000,
                StringToStringId("ProjectileBase", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_160f8c8, g_1520448);
}
static struct Unk_Init671 { Unk_Init671() { RegisterTypes(); } } s_init671;
