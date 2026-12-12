// projectile-bullet-instant.cpp
//
// TU 665 (0x688570..0x68bcef, 14 functions, all reconstructed).  Reconstruction by play-3.
// Original path (assert file strings of Init and HandleCollision, unique-cpp-path-string):
//   c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/weapon/projectile-bullet-instant.cpp
//
// ProjectileBulletInstant: one bullet that hits at once.  Init starts a ray cast (or takes over the
// hits of the delay compensation), the first update walks the hits, HandleCollision does the damage
// to each process and the last part spawns the tracer.
//
// Names with image evidence [N]: ProjectileBulletInstant (type record), Init and HandleCollision
// (assert function names), m_initialPosBound, attackInfo, m_numBloodEffects (assert texts).
#include <float.h>
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/ndlib-util.h"      // Unk_TypeRecord, StringToStringId
#include "unk/memory.h"          // sub_0c6f700
#include "unk/simd-vec.h"
#include "unk/bound-frame.h"
#include "unk/startup.h"         // g_1524a70
#include "unk/level.h"           // sub_07e5540
#include "unk/game-object.h"     // sub_0935bc0.., sub_07dbfd0, sub_0a6c2d0
#include "unk/ndphys.h"          // Unk_CastJob, Unk_CastHit
#include "unk/game-ai.h"         // sub_0062b50, sub_00ed3e0, g_1645f10
#include "unk/game-net.h"        // g_151dbf8, sub_03f4800, sub_0436630, sub_06bf260
#include "unk/game-player.h"     // g_15f5110, g_15e1f70
#include "unk/game-effect.h"     // sub_0043940
#include "unk/game-weapon.h"

void* operator new(size_t size);
void  operator delete(void* p) noexcept;
inline void* operator new(size_t, void* p) noexcept { return p; }

#define BULLET_INSTANT_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/weapon/projectile-bullet-instant.cpp"

// Call of a vtable slot by offset, used where the shared class declares the slot with another
// prototype.
#define UNK_VCALL(R, obj, off, ...) \
    ((R (*)(void*, ##__VA_ARGS__))((*(void***)(obj))[(off) / 8]))

U32            g_160e9e0;   // [V] 0; no use found
Unk_Vec4       g_160e9f0;   // [V] splat 5; no use found
Unk_TypeRecord g_160ea00;   // type "ProjectileBulletInstant"

// (process, body) list with its terminator, 0x88 bytes.
struct Unk_HitBodies
{
    Unk_HitBody m_items[16];
    Unk_HitBody m_end;
};

// vtable 0x14cd8d0, 0x4e0 bytes.  File-local: no other TU uses the class.
class ProjectileBulletInstant : public ProjectileBase
{
public:
    ProjectileBulletInstant() { sub_0935bc0(Job()); }
    virtual ~ProjectileBulletInstant();               // +0x000 0x68bbd0, +0x008 D0 0x68bc10
    virtual I32  vf_60(Unk_ProcessSpawnInfo* pInfo);  // +0x060 0x688730 Init [N]
    virtual bool vf_180();                            // +0x180 0x689d00
    virtual void vf_188();                            // +0x188 0x68bc50

    bool sub_0688bf0();                               // 0x688bf0 use the delay-compensated hits
    void sub_0689210();                               // 0x689210 start the ray
    void sub_068a2c0(Unk_CastHit* pHits, U32 numHits, const Unk_HitBodies* pBodies);        // 0x68a2c0
    void HandleCollision(Unk_CastHit* pHit, float* pScale, const Unk_HitBodies* pBodies);   // 0x68a8d0 [N]

    Unk_CastJob* Job() { return (Unk_CastJob*)m_rayJob; }

    Unk_Vec4        m_2b0;              // +0x2b0 [V] muzzle; not read in this TU
    U8              pad_2c0[0x20];
    Unk_Vec4        m_2e0;              // +0x2e0 [V] muzzle, later the last position
    Unk_Vec4        m_2f0;              // +0x2f0 [V] length of the last step
    U8              m_300;              // +0x300 [V] 1: head shots possible, 2: wait for the cast and report
                                        //   the shot (spawn flags 1, 2); 4: cleared by 0x689210
    U8              pad_301[0xf];
    BoundFrame      m_hitFrame;         // +0x310 [V]
    Unk_BulletSpawn m_spawnCopy;        // +0x370 [V]
    alignas(16) U8  m_rayJob[0xd0];     // +0x400 [V]
    U8              pad_4d0[0x10];
};
static_assert(offsetof(ProjectileBulletInstant, m_hitFrame) == 0x310, "ProjectileBulletInstant");
static_assert(offsetof(ProjectileBulletInstant, m_rayJob) == 0x400, "ProjectileBulletInstant");
static_assert(sizeof(ProjectileBulletInstant) == 0x4e0, "ProjectileBulletInstant");

static inline Process* FromHandle(const Unk_ProcessHandle& h) { return Unk_ProcessFromHandle(h.m_pRec, h.m_id); }
static inline __m128 UnitX() { return _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f); }
static inline __m128 UnitY() { return _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f); }
static inline float LengthSqr(__m128 v) { return _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(v, v))); }

// Local z axis of a unit quaternion (column of its matrix), operation for operation as inlined.
static inline __m128 QuatAxisZ(__m128 q)
{
    const __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    const __m128 sq = _mm_mul_ps(q, q);
    const __m128 a = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    const __m128 b = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    const __m128 c = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat0(sq), UnkV_Splat1(sq)));
    const __m128 v = _mm_unpackhi_ps(_mm_unpackhi_ps(a, c), b);
    return _mm_add_ps(_mm_add_ps(v, v), _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
}

// The player's entry in g_15e1f70 (0x43a0 bytes each).
static inline const U8* PlayerRecord(const Process* pPlayer)
{
    return (const U8*)&g_15e1f70[0] + (U64) * (const U32*)((const U8*)pPlayer + 0x27d4) * 0x43a0;
}

void sub_0689380(Unk_CastJob* pJob, const Unk_Vec4* pFrom, const Unk_Vec4* pDir, const NdGameObject* pOwner, U32 count);

// @func 0x00688570
// Name: DB 'ProjectileBulletInstant::$TypeFactory' [string-evidence: type record].
static void* ProjectileBulletInstant_Factory(void* a, void* b)
{
    (void)a;
    if (b == NULL)
        b = operator new(sizeof(ProjectileBulletInstant));
    return new (b) ProjectileBulletInstant;
}

// @func 0x006886f0
// Answer of sub_00c4370 for an Npc, false otherwise.  No caller found.
bool sub_06886f0(Process* pHit, const void* pBodies)
{
    if (pHit == NULL || pBodies == NULL)
        return false;
    if (!Unk_TypeRecordIsA(pHit->field_38, g_156feb0))
        return false;
    return sub_00c4370(pHit, pBodies);
}

// @func 0x00688730
// Init [N].  The result of the base Init is ignored, like in the original.
I32 ProjectileBulletInstant::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    const Unk_BulletSpawn* pSpawn = (const Unk_BulletSpawn*)pInfo->field_28;
    m_pSettings = pSpawn->m_pSettings;
    ProjectileBase::vf_60(pInfo);

    m_2b0 = pSpawn->m_muzzle;
    m_damageA = pSpawn->m_damageA;
    m_damageB = pSpawn->m_damageB;
    m_17c = pSpawn->m_48;
    m_2e0 = pSpawn->m_muzzle;
    m_2f0.m = _mm_setzero_ps();
    m_300 = (U8)((m_300 & 0xfe) | (pSpawn->m_flags & 1));

    if (Process* pOwner = FromHandle(pSpawn->m_hOwner)) {
        m_initialPosBound = ((NdGameObject*)pOwner)->m_boundFrame;
        RECON_ASSERT(1e20f > LengthSqr(m_initialPosBound.GetLocatorWs().m_pos.m),
                     "LengthSqr(m_initialPosBound.GetTranslationWs()) < Sqr(1e10f)", BULLET_INSTANT_FILE, "Init", 0x49);
        RECON_ASSERT(1e20f > LengthSqr(m_initialPosBound.m_loc.m_pos.m),
                     "LengthSqr(m_initialPosBound.GetTranslationPs()) < Sqr(1e10f)", BULLET_INSTANT_FILE, "Init", 0x4a);
    }
    m_initialPosBound.sub_0a7c000(pSpawn->m_pos);
    RECON_ASSERT(1e20f > LengthSqr(m_initialPosBound.GetLocatorWs().m_pos.m),
                 "LengthSqr(m_initialPosBound.GetTranslationWs()) < Sqr(1e10f)", BULLET_INSTANT_FILE, "Init", 0x4e);
    RECON_ASSERT(1e20f > LengthSqr(m_initialPosBound.m_loc.m_pos.m),
                 "LengthSqr(m_initialPosBound.GetTranslationPs()) < Sqr(1e10f)", BULLET_INSTANT_FILE, "Init", 0x4f);

    const Unk_Vec4 dir(pSpawn->m_dir);
    const Unk_Vec4 up(UnitY());
    m_initialPosBound.sub_0a7c0a0(sub_0c6e230(dir, up, true));
    {
        const Unk_Vec4 rot(m_initialPosBound.GetLocatorWs().m_rot);
        RECON_ASSERT(sub_0c6e5d0(rot), "IsNormal(m_initialPosBound.GetRotationWs())", BULLET_INSTANT_FILE, "Init", 0x51);
    }
    {
        const Unk_Vec4 rot(m_initialPosBound.m_loc.m_rot);
        RECON_ASSERT(sub_0c6e5d0(rot), "IsNormal(m_initialPosBound.GetRotationPs())", BULLET_INSTANT_FILE, "Init", 0x52);
    }
    if (Unk_SettingsExt(m_pSettings)->m_e0)
        m_initialPosBound.sub_0a7c150(Unk_Binding());

    m_hitFrame = m_initialPosBound;
    m_300 = (U8)((m_300 & 0xfd) | (pSpawn->m_flags & 2));
    m_spawnCopy = *pSpawn;

    if (sub_0688bf0())
        vf_50();
    else
        sub_0689210();
    return 0;
}

// @func 0x00688bf0
// A shot of the player with spawn flag 0x8000 uses the hits that bullet-frame-delay-compensation
// has ready, when one of them is a targetable process.
bool ProjectileBulletInstant::sub_0688bf0()
{
    const Process* pOwner = FromHandle(m_hOwner);
    if (pOwner == NULL || pOwner->field_30 != 0xa5a63e9b)
        return false;
    if (!(m_spawnCopy.m_flags & 0x8000))
        return false;
    const Unk_DelayedShot* pShot =
        sub_0673490(g_1512ec8 + (U64) * (const U32*)((const U8*)pOwner + 0x27d4) * 0x2a10);
    if (pShot == NULL)
        return false;

    Unk_CastHit hits[16];
    U32 numHits = 0;
    bool anyTarget = false;
    for (U32 i = 0; i < pShot->m_numHits; i++) {
        const Unk_DelayedHitResult r = sub_0673660(&pShot->m_hits[i]);
        if (!r.m_valid)
            continue;
        if (Process* p = Unk_ProcessFromHandle(r.m_hit.m_rec, r.m_hit.m_pid)) {
            if (sub_07e27b0((NdGameObject*)p) != NULL)
                anyTarget = true;
        }
        hits[numHits++] = r.m_hit;
    }
    if (!anyTarget)
        return false;

    Unk_HitBodies bodies;
    bodies.m_end.m_pid = 0;
    bodies.m_end.m_body = 0;
    memcpy(bodies.m_items, pShot->m_bodies, sizeof(bodies.m_items));
    sub_068a2c0(hits, numHits, &bodies);
    return true;
}

// @func 0x00689210
void ProjectileBulletInstant::sub_0689210()
{
    const NdGameObject* pOwner = (const NdGameObject*)sub_07dbfd0(FromHandle(m_hOwner));
    const Unk_Vec4 from(m_initialPosBound.GetLocatorWs().m_pos);
    const __m128 axis = QuatAxisZ(m_initialPosBound.GetLocatorWs().m_rot.m);
    const Unk_Vec4 dir(_mm_mul_ps(_mm_set1_ps(m_length), axis));
    sub_0689380(Job(), &from, &dir, pOwner, 1);
    m_300 &= 0xfb;
}

// @func 0x00689380
// Opens the job with `count` parallel rays, the others on a circle of 0.02 about the first, and
// starts it.  The process of the owner is ignored; the layers depend on sub_07ce550 for the owner's
// faction and sub_0062b50(0).
void sub_0689380(Unk_CastJob* pJob, const Unk_Vec4* pFrom, const Unk_Vec4* pDir, const NdGameObject* pOwner, U32 count)
{
    pJob->vf_10(count, 0x10, 0, 0xe, 0, 0);

    Unk_ProbeFilter28 filter;
    if (pOwner != NULL) {
        const U8 faction = pOwner->field_178;
        const bool b = g_1645f10.sub_07ce550(faction, sub_0062b50(0));
        filter.field_18 = pOwner->field_8c;
        filter.m_layers = b ? 0x17fafe : 0x17fade;
        filter.field_10 = pOwner->m_pHandle;
    } else {
        filter.m_layers = 0x17fafe;
        filter.field_10 = NULL;
        filter.field_18 = 0;
    }
    filter.field_08 = 0;
    filter.field_20 = 0;

    {
        const Unk_Vec4 to(_mm_add_ps(pFrom->m, pDir->m));
        sub_0935fd0(pJob, 0, pFrom, &to);
    }
    if (count >= 2) {
        const __m128 d = pDir->m;
        const __m128 dYzx = _mm_permute_ps(d, 9);
        const __m128 side = _mm_permute_ps(_mm_sub_ps(_mm_mul_ps(dYzx, UnitY()), _mm_mul_ps(d, UnitX())), 9);
        const __m128 a = UnkV_NormalizeOr(side, UnkV_Dot3(side, side), UnitX());
        const __m128 up = _mm_permute_ps(_mm_sub_ps(_mm_mul_ps(d, _mm_permute_ps(a, 9)), _mm_mul_ps(dYzx, a)), 9);
        const __m128 b = UnkV_NormalizeOr(up, UnkV_Dot3(up, up), UnitY());
        const __m128 a02 = _mm_mul_ps(a, _mm_set1_ps(0.02f));
        const __m128 b02 = _mm_mul_ps(b, _mm_set1_ps(0.02f));
        const float step = 6.28318548f / (float)(count - 1);
        float angle = 0.0f;
        for (U32 i = 1; i != count; i++) {
            const __m128 p = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(sinf(angle)), a02), pFrom->m);
            const Unk_Vec4 from(_mm_sub_ps(p, _mm_mul_ps(_mm_set1_ps(cosf(angle)), b02)));
            const Unk_Vec4 to(_mm_add_ps(from.m, pDir->m));
            sub_0935fd0(pJob, (I32)i, &from, &to);
            angle += step;
        }
    }
    sub_09363c0(pJob, &filter);
    pJob->vf_18("", 0, "", 0);
}

// @func 0x006896a0
// Hits of the best ray of the job: the ray whose first targetable process is nearest, with more
// targetable hits winning for the same process.  Optionally lists the bodies that ray hit.
U32 sub_06896a0(Unk_CastJob* pJob, bool stopAtCharacters, bool stopAtTarget, Unk_CastHit* pOut, U32 maxHits,
                Unk_HitBody* pBodies, U32 maxBodies)
{
    sub_0927f80(pJob);

    Unk_CastHit hit;
    Unk_CastHit* pHits = (Unk_CastHit*)__builtin_alloca((size_t)maxHits * sizeof(Unk_CastHit) + 0x10);
    pHits = (Unk_CastHit*)(((uintptr_t)pHits + 0xf) & ~(uintptr_t)0xf);
    for (U32 i = 0; i < maxHits; i++)
        new (&pHits[i]) Unk_CastHit;

    U32 bestCount = 0;
    U32 bestProbe = 0;
    U32 bestTargets = 0;
    float bestFraction = 0.0f;
    const Process* pBest = NULL;
    for (U32 i = 0; i < pJob->m_numProbes; i++) {
        Unk_14d3658 filter(stopAtCharacters, stopAtTarget);
        Unk_CastHitIterator it;
        sub_08e8db0(&it, pJob, i, &filter);

        U32 n = 0;
        U32 numTargets = 0;
        float fraction = 0.0f;
        const Process* pFirst = NULL;
        while (sub_08e8df0(&it, &hit) && n < maxHits) {
            Process* p = Unk_ProcessFromHandle(hit.m_rec, hit.m_pid);
            if (p != NULL && sub_07e27b0((NdGameObject*)p) != NULL) {
                numTargets++;
                if (pFirst == NULL) {
                    pFirst = Unk_ProcessFromHandle(hit.m_rec, hit.m_pid);
                    fraction = hit.m_fraction;
                }
            }
            pHits[n++] = hit;
        }

        const bool better = pBest == NULL || (pBest == pFirst && bestTargets < numTargets)
            || (pFirst != NULL && pBest != pFirst && bestFraction > fraction);
        if (better) {
            memcpy(pOut, pHits, (size_t)n * sizeof(Unk_CastHit));
            pBest = pFirst;
            bestTargets = numTargets;
            bestProbe = i;
            bestFraction = fraction;
            bestCount = n;
        }
    }

    if (pBodies != NULL && bestTargets != 0) {
        const U32 numHits = sub_09367e0(pJob, (I32)bestProbe);
        U32 k = 0;
        for (U32 j = 0; j < numHits; j++) {
            const Unk_ProbeHitObject obj = sub_0936bc0(pJob, (I32)bestProbe, (I32)j);
            const Process* p = Unk_ProcessFromHandle((Unk_ProcessHandleRec*)obj.m_rec, obj.m_pid);
            if (p == NULL || obj.m_hBody.m_pBody == NULL)
                continue;
            const U32 pid = p->field_8c;
            const U32 body = sub_0907650(obj.m_hBody.m_pBody);
            if (body == 0)
                continue;
            pBodies[k].m_body = body;
            pBodies[k].m_pid = pid;
            k++;
            if (k >= maxBodies)
                break;
        }
    }
    return bestCount;
}

// @func 0x00689d00
// Update: true while the cast is not ready.
bool ProjectileBulletInstant::vf_180()
{
    if (m_300 & 2) {
        // Byte +0x46 of the job, bit 5: UNRESOLVED (finished [I]).
        if (!sub_0935fa0(Job()) || !(m_rayJob[0x46] & 0x20))
            return true;
    }
    sub_0927f80(Job());

    const Process* pPlayer = FromHandle(m_hOwner);
    if (pPlayer != NULL && pPlayer->field_30 != 0xa5a63e9b)
        pPlayer = NULL;
    bool stopAtTarget = false;
    if (!(m_flags & 0x40) && pPlayer != NULL && (m_300 & 2))
        stopAtTarget = PlayerRecord(pPlayer)[0x4370] != 0;

    Unk_HitBodies bodies;
    memset(&bodies, 0, sizeof(bodies));
    Unk_CastHit hits[16];
    const U32 numHits =
        sub_06896a0(Job(), (m_spawnCopy.m_flags & 0x2000) != 0, stopAtTarget, hits, 16, bodies.m_items, 16);
    if (g_15f5110[0x150]) {
        // End and start of the ray; not used in this build.
        Unk_Vec4 end = sub_09366d0(Job(), 0);
        if (numHits != 0)
            end = hits[0].m_point;
        sub_09366b0(Job(), 0);
    }
    sub_068a2c0(hits, numHits, &bodies);
    return false;
}

// @func 0x0068a2c0
// Handles the hits in order until the bullet stops, then the tracer and the fly-by events.
void ProjectileBulletInstant::sub_068a2c0(Unk_CastHit* pHits, U32 numHits, const Unk_HitBodies* pBodies)
{
    float scale = 1.0f;
    I32 last = (I32)(numHits - 1);
    for (U32 i = 0; i < numHits; i++) {
        Unk_CastHit* pHit = &pHits[i];
        if (i != 0) {
            const __m128 a = pHits[i - 1].m_point.m;
            m_160.m = _mm_add_ps(a, _mm_mul_ps(_mm_sub_ps(pHit->m_point.m, a), _mm_set1_ps(0.5f)));
        }
        HandleCollision(pHit, &scale, pBodies);
        if (!(m_spawnCopy.m_flags & 0x2000) && pHit->m_rec != NULL && pHit->m_pid != 0) {
            // Read without the access bookkeeping.
            const Process* p = pHit->m_rec->m_pProcess;
            if (p != NULL && p->field_8c == pHit->m_pid
                && (Unk_TypeRecordIsA(p->field_38, &g_1645530) || Unk_TypeRecordIsA(p->field_38, g_1575760))) {
                last = (I32)i;
                break;
            }
        }
        if (0.3f > scale) {
            last = (I32)i;
            break;
        }
    }

    Process* pLastHit = NULL;
    bool noProcess = true;
    bool flag = false;
    if (last >= 0) {
        pLastHit = Unk_ProcessFromHandle(pHits[last].m_rec, pHits[last].m_pid);
        if (pLastHit != NULL) {
            flag = pLastHit->field_a8 == 0xcde4b742;   // UNRESOLVED: SID
            noProcess = false;
        }
    } else {
        const __m128 axis = QuatAxisZ(m_initialPosBound.GetLocatorWs().m_rot.m);
        const __m128 ray = _mm_mul_ps(_mm_set1_ps(m_length), axis);
        m_hitFrame.sub_0a7c000(Unk_Vec4(_mm_add_ps(ray, m_initialPosBound.GetLocatorWs().m_pos.m)));
    }

    // Frame of the tracer's end: bound to the platform of the object hit, or to the shooter's
    // without a process.
    BoundFrame frame(m_hitFrame);
    if (m_hitFrame.m_handle.ToBody() != NULL && sub_0a6c2d0(m_hitFrame.m_handle.ToBody()) != NULL) {
        Process* pObj = sub_0a6c2d0(m_hitFrame.m_handle.ToBody());
        if (UNK_VCALL(void*, pObj, 0x438)(pObj) != NULL) {
            NdGameObject* pObj2 = (NdGameObject*)sub_0a6c2d0(m_hitFrame.m_handle.ToBody());
            frame.sub_0a7c150(Unk_Binding((const RigidBody*)sub_07e49a0(pObj2)));
        } else {
            frame.sub_0a7c150(Unk_Binding());
        }
    }
    NdGameObject* pOwner = (NdGameObject*)sub_07dbfd0(FromHandle(m_hOwner));
    if (noProcess && pOwner != NULL)
        frame.sub_0a7c150(pOwner->sub_07cdf80());
    if (Unk_SettingsExt(m_pSettings)->m_e0)
        frame.sub_0a7c150(m_hitFrame);
    if (pOwner == NULL || !sub_0a7f180(pOwner, 0x5ec9a3e7))   // UNRESOLVED: state SID
        sub_06b5c00(&frame);

    m_hitFrame.GetLocatorWs();   // result not used
    m_160 = m_2e0;
    m_2e0 = m_hitFrame.GetLocatorWs().m_pos;
    const __m128 step = _mm_sub_ps(m_2e0.m, m_160.m);
    m_2f0.m = UnkV_SafeSqrt(UnkV_Dot3(step, step));
    sub_06b97f0((NdGameObject*)FromHandle(m_hOwner), pLastHit, &m_startPos, &m_160, &m_2e0, flag);
}

// @func 0x0068a8d0
// One hit [N]: damage by body part, distance and upgrade, impact effects, attack event.  *pScale is
// the share of the damage the bullet still has; a character or simple npc halves it.
void ProjectileBulletInstant::HandleCollision(Unk_CastHit* pHit, float* pScale, const Unk_HitBodies* pBodies)
{
    float      maxDist = FLT_MAX;
    Process*   pOwner = FromHandle(m_hOwner);
    const bool ownerLive = pOwner != NULL;
    bool       isPlayer = false;
    Character* pPlayer = NULL;
    if (ownerLive && pOwner->field_30 == 0xa5a63e9b) {
        void* pObj = *(void* const*)((const U8*)pOwner + 0x1098);
        maxDist = UNK_VCALL(float, pObj, 0xc0)(pObj);
        isPlayer = true;
        pPlayer = (Character*)pOwner;
    }
    sub_07dbfd0(pOwner);   // result not used

    const __m128 start = m_initialPosBound.GetLocatorWs().m_pos.m;
    const __m128 ray = _mm_mul_ps(_mm_set1_ps(m_length), QuatAxisZ(m_initialPosBound.GetLocatorWs().m_rot.m));
    const float  fraction = pHit->m_fraction;
    m_hitFrame = m_initialPosBound;
    if (fraction > 0.0f)
        m_hitFrame.sub_0a7c000(pHit->m_point);
    else
        m_hitFrame.sub_0a7c000(Unk_Vec4(_mm_add_ps(ray, start)));
    if (0.0f > fraction)
        return;

    Process*   pTarget = Unk_ProcessFromHandle(pHit->m_rec, pHit->m_pid);
    Character* pCharacter = (Character*)sub_07be670(pTarget);
    Character* pSimpleNpc = sub_00ed3e0(pTarget);
    bool       headShot = false;

    if (pTarget == NULL) {
        const U32 b = ((U32)pHit->m_surface >> 14) & 1;   // UNRESOLVED: surface bit
        const Unk_Vec4 pos(m_hitFrame.GetLocatorWs().m_pos);
        CollideProjectile(&pos, (I32)b + 1, b ? NULL : &pHit->m_surface, &pHit->m_normal, NULL);
    } else {
        if (m_flags & 1) {
            if (isPlayer) {
                const float s = *pScale;
                m_damageA = (U32)(I64)((float)(U32)sub_06b9f80(m_weaponId, &m_tag, (Character*)pTarget, pPlayer,
                                                               pHit->m_pBody) * s);
                const float s2 = *pScale;
                m_damageB = (U32)(I64)((float)(U32)sub_06b9f80(m_weaponId, &m_tag, (Character*)pTarget, pPlayer, NULL)
                                       * s2);
                const U32 weaponId = m_weaponId;
                sub_07e27b0((NdGameObject*)pTarget);   // result passed to sub_06ba3f0, which does not read it
                m_17c = sub_06ba3f0(weaponId);
            } else {
                m_damageA = 0;
                m_damageB = 0;
                m_17c = 0.0f;
            }
        }
        m_hitFrame.sub_0a7c150(sub_07e5540((Unk_AttachObj*)pTarget, 0));

        bool nearHead = false;
        const RigidBody* pBody = pHit->m_pBody;
        if (pBody != NULL) {
            const StringId32 joint = *(const StringId32*)((const U8*)pBody + 0xa0);
            const bool vital =
                pCharacter != NULL ? UNK_VCALL(bool, pCharacter, 0x898, const RigidBody*)(pCharacter, pBody) : false;
            bool headJoint;   // [I] from the damage factor and the assert-free names of the weapon record
            if (joint == 0xe2b046b4 || joint == 0x3c9e3b58)   // UNRESOLVED: joint SIDs
                headJoint = ownerLive;
            else
                headJoint = ownerLive && joint == 0xcde4b742;
            if (headJoint && Unk_TypeRecordIsA(pOwner->field_38, &g_1645530)) {
                const bool canHead = pCharacter != NULL ? UNK_VCALL(bool, pCharacter, 0x8a0)(pCharacter) : true;
                if (isPlayer && vital
                    && g_1645f10.sub_07ce550(((NdGameObject*)pTarget)->field_178, pPlayer->field_178)) {
                    Unk_ProcessHandle h;
                    h.m_pRec = pPlayer->m_pHandle;
                    h.m_id = pPlayer->field_8c;
                    const I32 add = g_151dbf8.sub_038d710(0x3af066ee, h, 0, NULL);
                    void* pHealth = add > 0 ? *(void* const*)((const U8*)pPlayer + 0x3e8) : NULL;   // role [I]
                    if (pHealth != NULL) {
                        const I32 max = UNK_VCALL(I32, pHealth, 0xb8)(pHealth);
                        const I32 value = UNK_VCALL(I32, pHealth, 0xb0)(pHealth) + add;
                        UNK_VCALL(void, pHealth, 0x50, I32)(pHealth, max <= value ? max : value);
                        sub_0436630(pPlayer, NULL);
                    }
                }
                if (vital && canHead && (m_flags & 1)) {
                    const U8* pWeapon = (const U8*)sub_06bf260(m_weaponId);
                    const __m128 d = _mm_sub_ps(m_startPos.m, pHit->m_point.m);
                    float dist = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d, d)));
                    if (m_spawnCopy.m_flags & 0x800) {
                        dist -= *(const float*)(pWeapon + 0x178);
                        dist = 0.0f > dist ? 0.0f : dist;
                    }
                    float chance = 1.0f;
                    if (!(*(const float*)(pWeapon + 0x16c) > maxDist)) {
                        const float lo = *(const float*)(pWeapon + 0x170);
                        const float hi = *(const float*)(pWeapon + 0x174);
                        float t = (dist - lo) / (hi - lo);
                        t = t > 0.0f ? t : 0.0f;
                        t = t < 1.0f ? t : 1.0f;
                        chance = (1.0f - t) + t * 0.0f;
                    }
                    const float r = sub_0c6f700();
                    nearHead = true;
                    if ((m_300 & 1) && chance > r + 0.0f) {
                        headShot = true;
                        m_damageA = (U32)(I64)((float)m_damageA * *(const float*)(pWeapon + 0x168));
                    }
                } else {
                    float damage = (float)m_damageA;
                    if (pCharacter != NULL)
                        damage = UNK_VCALL(float, pCharacter, 0x6d8, const RigidBody*, U64)(pCharacter, pBody, 0) * damage;
                    m_damageA = (U32)(I64)damage;
                }
            }
        }

        I32 kind;
        if (pTarget->field_30 == 0xa5a63e9b && !m_pSettings->m_64)
            kind = 5;
        else if ((pCharacter != NULL || pSimpleNpc != NULL) && !m_pSettings->m_64)
            kind = 6;
        else
            kind = 3;
        const Unk_Vec4 pos(m_hitFrame.GetLocatorWs().m_pos);
        CollideProjectile(&pos, kind, &pHit->m_surface, &pHit->m_normal, pTarget);

        if (!headShot && nearHead) {
            const __m128 p = m_hitFrame.GetLocatorWs().m_pos.m;
            m_hitFrame.sub_0a7c000(Unk_Vec4(_mm_add_ps(p, _mm_setr_ps(0.0f, -0.2f, 0.0f, -0.2f))));
        }
    }

    if (!headShot && (m_300 & 2) && (pCharacter == NULL || UNK_VCALL(bool, pCharacter, 0x6c0)(pCharacter))
        && (pSimpleNpc == NULL || *(const I16*)((const U8*)pSimpleNpc + 0x3b8) < 0))
        sub_06b92f0(pPlayer);

    if ((m_300 & 2) && isPlayer && (pCharacter != NULL || pSimpleNpc != NULL) && (PlayerRecord(pPlayer)[0x4350] & 8))
        return;

    const BoundFrame savedFrame(m_hitFrame);
    if (m_spawnCopy.m_flags & 4) {
        // The attack goes to a chosen process.
        Process* pChosen = FromHandle(m_spawnCopy.m_10);
        pCharacter = (Character*)sub_07be670(pChosen);
        pSimpleNpc = sub_00ed3e0(pChosen);
        if (pChosen != NULL && pTarget != pChosen) {
            m_hitFrame.sub_0a7c000(((NdGameObject*)pChosen)->m_boundFrame.GetLocatorWs().m_pos);
            pHit->m_pBody = NULL;
            pHit->m_38 = 0;
        }
        pTarget = pChosen;
    }

    if (pTarget != NULL && !(m_flags & 0x40)) {
        Unk_BulletAttack attackInfo;
        Unk_BulletAttack_Open(&attackInfo, 0);
        attackInfo.m_weaponId = m_weaponId;
        attackInfo.m_tag = m_tag;
        attackInfo.m_hAttacker.m_id = m_hOwner.m_id;
        attackInfo.m_hAttacker.m_pRec = m_hOwner.m_pRec;
        attackInfo.m_flags = (U16)((attackInfo.m_flags + m_pSettings->m_64 * 2u) | (U32)headShot | ((m_flags >> 2) & 8)
                                   | ((m_flags >> 2) & 4));
        attackInfo.m_frame = m_initialPosBound;
        attackInfo.m_flags = (U16)((attackInfo.m_flags & 0xff7f) | ((m_spawnCopy.m_flags >> 7) & 0x80));
        bool c = false;
        if (pBodies != NULL && Unk_TypeRecordIsA(pTarget->field_38, g_156feb0))
            c = sub_00c4370(pTarget, pBodies);
        attackInfo.m_flags = (U16)((attackInfo.m_flags & 0xfeff) | ((U32)c << 8));

        if (pCharacter != NULL) {
            const bool all = g_1524a70.field_10[0x32] != 0;
            if (pHit->m_pBody != NULL) {
                const __m128 facing = QuatAxisZ(pCharacter->m_boundFrame.GetLocatorWs().m_rot.m);
                const bool sameSide = _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(facing, ray))) > 0.0f;
                attackInfo.m_numBloodEffects =
                    sub_0043940(pCharacter, sub_0907650(pHit->m_pBody), sameSide, all, attackInfo.m_bloodEffects,
                                Unk_BulletAttack::kMaxNumBloodEffects);
                RECON_ASSERT(attackInfo.m_numBloodEffects <= Unk_BulletAttack::kMaxNumBloodEffects,
                             "attackInfo.m_numBloodEffects <= AttackInfo::kMaxNumBloodEffects", BULLET_INSTANT_FILE,
                             "HandleCollision", 0x289);
            } else if (pHit->m_38 != 0) {
                const U32 key = UNK_VCALL(U32, pCharacter, 0x8c8, U64)(pCharacter, pHit->m_38);
                if (key != 0) {
                    const __m128 facing = QuatAxisZ(pCharacter->m_boundFrame.GetLocatorWs().m_rot.m);
                    const bool sameSide = _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(facing, ray))) > 0.0f;
                    attackInfo.m_numBloodEffects = sub_0043940(pCharacter, key, sameSide, all, attackInfo.m_bloodEffects,
                                                               Unk_BulletAttack::kMaxNumBloodEffects);
                    RECON_ASSERT(attackInfo.m_numBloodEffects <= Unk_BulletAttack::kMaxNumBloodEffects,
                                 "attackInfo.m_numBloodEffects <= AttackInfo::kMaxNumBloodEffects", BULLET_INSTANT_FILE,
                                 "HandleCollision", 0x293);
                }
            }
        }

        const bool living = pCharacter != NULL || pSimpleNpc != NULL;
        const U32  damage = living ? m_damageA : m_damageB;
        attackInfo.m_points.m_numPoints = 1;
        attackInfo.m_points.m_damage = damage;
        attackInfo.m_points.m_790 = m_17c;
        Unk_AttackPoint* pPoint = &attackInfo.m_points.m_points[0];
        {
            RigidBodyHandle h;
            sub_0a6dec0(&h, pHit->m_pBody);
            pPoint->m_hBody.m_id = h.m_id;
            pPoint->m_hBody.m_pBody = h.m_pBody;
        }
        pPoint->m_40 = pHit->m_38;
        pPoint->m_pos = m_hitFrame.GetLocatorWs().m_pos;
        pPoint->m_dir.m = QuatAxisZ(m_initialPosBound.GetLocatorWs().m_rot.m);
        pPoint->m_damage = damage;
        pPoint->m_normal = pHit->m_normal;
        attackInfo.m_86c = (float)damage * Unk_SettingsExt(m_pSettings)->m_c4 / 100.0f;
        attackInfo.m_874 = Unk_SettingsExt(m_pSettings)->m_c8;
        if (g_15dee08[0x32]) {
            const U8* pTracker = (const U8*)sub_03f4800(g_15d5d40, FromHandle(m_hOwner));
            if (pTracker != NULL)
                attackInfo.m_878 = (U8)((attackInfo.m_878 & 0xfe) | pTracker[0xabe]);
        }
        if (!(m_flags & 0x100) || !living)
            sub_06b9170(pTarget, attackInfo.Get());
        Unk_BulletAttack_Close(&attackInfo);
    }

    if (pSimpleNpc != NULL || pCharacter != NULL)
        *pScale *= 0.5f;
    m_hitFrame = savedFrame;
}

// @func 0x0068bbd0
// @func 0x0068bc10 sym=_ZN23ProjectileBulletInstantD0Ev
ProjectileBulletInstant::~ProjectileBulletInstant()
{
    sub_0927c10(Job());
}

// @func 0x0068bc50
void ProjectileBulletInstant::vf_188()
{
}

// @func 0x0068bc60 sym=_GLOBAL__sub_I_projectile_bullet_instant.cpp
static void RegisterTypes()
{
    static const char kName[] = "ProjectileBulletInstant";
    g_160e9e0 = 0;
    g_160e9f0.m = _mm_set1_ps(5.0f);
    const StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0(&g_160ea00, (void*)kName, id, ProjectileBulletInstant_Factory, 0x1000,
                StringToStringId("ProjectileBase", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_160ea00, g_1520448);
}
static struct Unk_Init665 { Unk_Init665() { RegisterTypes(); } } s_init665;
