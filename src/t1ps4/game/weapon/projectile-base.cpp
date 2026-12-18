// projectile-base.cpp
//
// TU 681 (0x6b5030..0x6ba543, 36 functions, all reconstructed).  Reconstruction by play-3.
// Original path (assert file strings of Init, CollideWith, SelectDecalMaterial, CollideProjectile,
// unique-cpp-path-string):
//   c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/weapon/projectile-base.cpp
//
// ProjectileBase is the abstract base of the instant bullets (TUs 665 and 671): a plain Process
// whose Init copies the spawn data, whose state "Active" runs until vf_180 answers false, and which
// turns a hit into effects: tracer and fly-by sound (0x6b5c00), surface effect, decal, sound and
// explosion (0x6b7a70 -> render-mesh ray -> 0x6b8390 -> 0x6b6ec0), and the attack event (0x6b9170).
// The hit filter of the bullets (vtable 0x14d3658) and the damage formula (0x6b9f80) are here too.
//
// Names with image evidence [N]: ProjectileBase, ProjectileBase::Active (state registration in the
// static initialiser), Init, CollideWith, SelectDecalMaterial, CollideProjectile (assert function
// names), m_numHitProcesses, spawn.m_pUserData (assert texts).  Layouts: unk/game-weapon.h.
#include <math.h>
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/ndlib-util.h"      // StringToStringId, sub_0bedd70, sub_0becb40
#include "unk/memory.h"          // sub_0c6f700
#include "unk/simd-vec.h"
#include "unk/bound-frame.h"
#include "unk/startup.h"         // g_156a480, g_156a488, sub_0c84610, sub_0c84a70
#include "unk/script.h"          // LookupPointer, sub_0bc4820
#include "unk/facts.h"           // FactDictionary
#include "unk/common-audio.h"    // sub_0016fc0
#include "unk/sfx-process.h"     // sub_0702e10, sub_0703250, g_16207d0
#include "unk/camera.h"          // sub_074a020
#include "unk/level.h"           // sub_079ea80, sub_07e5540, sub_0c81270, g_181a770
#include "unk/render.h"          // sub_0aa82a0, sub_0b5c9f0
#include "unk/anim-layer.h"      // sub_0a058f0
#include "unk/ai-coordinator.h"  // AiThreatGroup
#include "unk/gamelib-script.h"  // sub_07e05f0
#include "unk/game-object.h"
#include "unk/game-ai.h"         // GetPlayer, Unk_NpcManagerAccess
#include "unk/game-net.h"        // g_151dbf8, g_1512a18, sub_06bf260
#include "unk/game-player.h"     // sub_04b9290, g_15f5110
#include "unk/game-interactable.h"   // g_15198f8
#include "unk/game-explosion.h"
#include "unk/game-effect.h"     // GetSoundForImpact
#include "unk/particle-ngen.h"   // sub_08ce360
#include "unk/game-weapon.h"

extern "C" int snprintf(char* buf, size_t size, const char* fmt, ...);
void* operator new(size_t size);
void  operator delete(void* p) noexcept;
inline void* operator new(size_t, void* p) noexcept { return p; }

#define PROJECTILE_BASE_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/weapon/projectile-base.cpp"

// Call of a vtable slot by offset, used where the shared class declares the slot with another
// prototype.
#define UNK_VCALL(R, obj, off, ...) \
    ((R (*)(void*, ##__VA_ARGS__))((*(void***)(obj))[(off) / 8]))

U32             g_16101b8;
U32             g_16101bc;
U32             g_16101c0;
U32             g_16101c4;
U32             g_16101c8;
U32             g_16101cc;
U32             g_16101d0;
U32             g_16101d4;
I32             g_16101dc;
Unk_StateRecord g_16101e0;   // ProjectileBase "Active", priority 6

// Group of decal materials (decals.dc) [V 0x6b56a0]; an item is 0x50 bytes.
struct Unk_DecalMaterial
{
    float m_prob;     // +0x00 [N 'prob']
    U32   m_effect;   // +0x04 [V 0x6b8ea4]
    U8    pad_08[0x48];
};
struct Unk_DecalMaterialGroup
{
    U32                      m_count;   // +0x00 [N 'pGroup->m_count']
    U32                      pad_04;
    const Unk_DecalMaterial* m_pItems;  // +0x08 [V]
};
static_assert(sizeof(Unk_DecalMaterial) == 0x50, "Unk_DecalMaterial");

// Bullet effect table [V 0x6b53be].
struct Unk_BulletEffectList
{
    I32                          m_count;     // +0x00 [V]
    U32                          pad_04;
    const Unk_BulletEffectEntry* m_pEntries;  // +0x08 [V]
};

// Output of sub_06b5470.
struct Unk_BulletEffectChoice
{
    const Unk_BulletEffectEntry* m_pEntry;   // +0x00 [V]
    const Unk_DecalMaterial*     m_pDecal;   // +0x08 [V]
};

// User data of the render-mesh ray (0x90 bytes, copied into the request) [V 0x6b7d7d, 0x6b8390].
struct Unk_BulletRayUser
{
    Unk_Vec4          m_rot;           // +0x00 [V]
    float             m_pos[3];        // +0x10 [V]
    float             m_dir[3];        // +0x1c [V]
    U32               m_explosionId;   // +0x28 [V]
    U32               m_weaponId;      // +0x2c [V]
    U32               m_bulletType;    // +0x30 [V]
    U32               pad_34;
    U64               m_surface;       // +0x38 [V]
    const void*       m_pTable;        // +0x40 [V]
    Unk_ProcessHandle m_hOwner;        // +0x48 [V]
    Unk_ProcessHandle m_hHit;          // +0x58 [V]
    Unk_ProcessHandle m_h50;           // +0x68 [V]
    Unk_ProcessHandle m_hTracer;       // +0x78 [V]
    U8                pad_88[8];
};
static_assert(sizeof(Unk_BulletRayUser) == 0x90, "Unk_BulletRayUser");

// What the ray callback receives: view of Unk_MeshRayHitInfo / Unk_MeshRayResult, which are
// file-local to ngen/meshraycaster.cpp.
struct Unk_BulletRayResult
{
    U8    pad_00[0x20];
    float m_uv[2];              // +0x20 [V] -1, -1: none
};
struct Unk_BulletRayHit
{
    void*                      m_pLevel;       // +0x00 [V]
    void*                      m_pFgInstance;  // +0x08 [V]
    void*                      m_pMesh;        // +0x10 [V]
    void*                      m_pSubMesh;     // +0x18 [V]
    Unk_Vec4                   m_pos;          // +0x20 [V]
    Unk_Vec4                   m_normal;       // +0x30 [V]
    const Unk_BulletRayResult* m_pResult;      // +0x40 [V]
};

// Spawn data of the particle-effect process 0x3d0bd91d [V 0x6b80d2..0x6b81fb].
struct Unk_AttachedEffectSpawn
{
    StringId32        m_effect;   // +0x00 [V]
    U32               pad_04[3];
    Unk_Vec4          m_pos;      // +0x10 [V]
    Unk_Vec4          m_rot;      // +0x20 [V]
    Unk_ProcessHandle m_hOwner;   // +0x30 [V]
    RigidBodyHandle   m_hBody;    // +0x40 [V]
    U8                m_50;       // +0x50 [V] 1
    U8                pad_51[0xf];
};

static inline __m128 UnitX() { return _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f); }
static inline __m128 UnitY() { return _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f); }
static inline __m128 UnitZ() { return _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f); }
static inline __m128 QuatIdentity() { return _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f); }

static inline Unk_ProcessHandle HandleOf(const Process* p)
{
    Unk_ProcessHandle h;
    h.m_pRec = p ? p->m_pHandle : NULL;
    h.m_id = p ? p->field_8c : 0;
    return h;
}
static inline Process* FromHandle(const Unk_ProcessHandle& h) { return Unk_ProcessFromHandle(h.m_pRec, h.m_id); }

// Event parameters.  m_extra is left as it is, like the original.
static inline void BoxEmpty(Unk_BoxedValue* v) { v->m_type = 0; v->m_value = 0; }
static inline void BoxPointer(Unk_BoxedValue* v, const void* p, U32 type)
{
    v->m_type = type;
    sub_0becb40((void**)v, (void*)p);
}
static inline void BoxFloat(Unk_BoxedValue* v, float f) { v->m_type = 6; *(float*)&v->m_value = f; }

// Shortest-arc rotation from the direction `from` to `to`: same sequence as in tu_0827.cpp and
// armik.cpp.  INFERRED helper; inlined in 0x6b7a70 and three times in 0x6b8390.
static inline __m128 ShortestArc(__m128 from, __m128 to)
{
    __m128 q = QuatIdentity();
    const float dot = _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(from, to)));
    if (0.999999f > dot) {
        const __m128 c = _mm_sub_ps(_mm_mul_ps(from, _mm_permute_ps(to, 9)), _mm_mul_ps(_mm_permute_ps(from, 9), to));
        const __m128 cSq = UnkV_Splat0(UnkV_HSum3(_mm_permute_ps(_mm_mul_ps(c, c), 9)));
        const float len = _mm_cvtss_f32(UnkV_SafeSqrt(cSq));
        if (len > 1e-5f) {
            const float h = dot * 0.5f;
            const float cw2 = h + 0.5f;
            const float cw = cw2 <= 0.0f ? 0.0f : sqrtf(cw2);
            const float sw2 = 0.5f - h;
            const float sw = sw2 <= 0.0f ? 0.0f : sqrtf(sw2);
            const __m128 v = _mm_mul_ps(_mm_permute_ps(c, 9), _mm_set1_ps(sw / len));
            const __m128 p = _mm_castpd_ps(_mm_blend_pd(_mm_castps_pd(v), _mm_castps_pd(QuatIdentity()), 2));
            const __m128 v4 = _mm_shuffle_ps(p, _mm_shuffle_ps(v, p, 0xf6), 0x84);
            const __m128 cwv = _mm_permute_ps(_mm_set_ss(cw), 0x24);
            q = _mm_shuffle_ps(v4, _mm_shuffle_ps(cwv, v4, 0xe7), 0x24);
        } else if (0.0f > dot) {
            q = UnitY();   // (0, 1, 0, 0)
        }
    }
    return q;
}

// Local y axis of a unit quaternion (column of its matrix), operation for operation as inlined.
static inline __m128 QuatAxisY(__m128 q)
{
    const __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    const __m128 sq = _mm_mul_ps(q, q);
    const __m128 a = _mm_sub_ps(_mm_mul_ps(x, y), _mm_mul_ps(w, z));
    const __m128 b = _mm_add_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    const __m128 c = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat0(sq), UnkV_Splat2(sq)));
    const __m128 v = _mm_unpackhi_ps(_mm_unpackhi_ps(a, b), c);
    return _mm_add_ps(_mm_add_ps(v, v), UnitY());
}

// q / |q| with a four-component length and no fallback.
static inline __m128 QuatNormalize(__m128 q) { return _mm_mul_ps(q, UnkV_RsqrtNR(UnkV_Dot4(q, q))); }

// Inlined form of ProjectileBase::sub_06b7a20.
static inline U32 ExplosionId(const ProjectileBase* p)
{
    const Unk_BulletSettings* pSet = p->m_pSettings;
    U32 id = 0;
    if (pSet->m_64) {
        const bool a = (p->m_flags & 1) != 0;
        id = a ? pSet->m_68 : pSet->m_70;
        if (a && g_15dee08[0x32] && pSet->m_6c)
            id = pSet->m_6c;
    }
    return id;
}

// Particle effect at a position, turned towards camera 0: inlined four times in CollideProjectile,
// out of line in 0x6b6d70.  INFERRED helper.
static inline Unk_ParticleRef SpawnFacingCamera(const Unk_Vec4* pPos, StringId32 effect)
{
    const Locator cam = sub_074a020(0);
    const __m128 d = _mm_sub_ps(pPos->m, cam.m_pos.m);
    const Unk_Vec4 dir(UnkV_NormalizeOr(d, UnkV_Dot3(d, d), UnitZ()));
    const Unk_Vec4 up(UnitY());
    const Unk_Vec4 rot = sub_0c6e230(dir, up, true);
    const BoundFrame frame(Locator(pPos->m, rot.m), Unk_Binding());
    return sub_08cffe0(g_16970f0, &frame, effect, NULL, 0, PROJECTILE_BASE_FILE, 0x56b);
}

// @func 0x006b5030
// The bullet ends at this hit: solid surface bits, or (m_4c) a Character or SimpleNpc.
bool Unk_14d3658::vf_20(const Unk_CastHit* pHit)
{
    if (((const U8*)&pHit->m_surface)[1] & 0x42)
        return true;
    if (!m_4c)
        return false;
    // Q14: Check for a process record before reading the hit process ID.
    Process* p = pHit->m_rec ? Unk_ProcessFromHandle(pHit->m_rec, pHit->m_pid) : nullptr;
    if (p == NULL)
        return false;
    return Unk_TypeRecordIsA(p->field_38, &g_1645530) || Unk_TypeRecordIsA(p->field_38, g_1575760);
}

// @func 0x006b5130
// Each process is hit once; m_4d makes the first targetable process end the walk.
bool Unk_14d3658::CollideWith(const Unk_CastHit* pHit)
{
    if (pHit->m_pBody != NULL && (((const U8*)&pHit->m_surface)[1] & 2)
        && ((0xe0ull >> (((const U8*)pHit->m_pBody)[0xf0] & 63)) & 1))   // layers 5, 6, 7
        return false;

    bool found = false;
    Process* p = Unk_ProcessFromHandle(pHit->m_rec, pHit->m_pid);
    if (p != NULL) {
        const U32 id = p->field_8c;
        for (U32 i = 0; i < m_numHitProcesses; i++) {
            if (id == m_hitProcesses[i])
                return false;
        }
        RECON_ASSERT(m_numHitProcesses < 16, "m_numHitProcesses < 16", PROJECTILE_BASE_FILE, "CollideWith", 0x65);
        m_hitProcesses[m_numHitProcesses++] = id;
        found = true;
    }
    if (m_4d && found && sub_07e27b0((NdGameObject*)p) != NULL) {
        m_4d = 0;
        return true;
    }
    return vf_20(pHit);
}

// @func 0x006b52c0
bool Unk_14d3658::vf_08(const Unk_CastHit* pHit)
{
    return vf_20(pHit);
}

// @func 0x006b52d0
Unk_BulletSpawn::Unk_BulletSpawn(Process* pOwner, const Unk_Vec4* pPos, const Unk_Vec4* pDir, U32 settingsId)
{
    m_hOwner.m_pRec = NULL;
    m_hOwner.m_id = 0;
    m_10.m_pRec = NULL;
    m_10.m_id = 0;
    m_pos = *pPos;
    m_dir = *pDir;
    m_damageA = 0x19;
    m_damageB = 0x19;
    m_48 = 0.0f;
    m_length = 200.0f;
    m_muzzle = *pPos;
    m_flags = (U16)((m_flags & 0xe001) + 0x40);   // bits 1..12 cleared, the rest kept
    m_settingsId = settingsId;
    m_weaponId = 0;
    const Unk_ProcessHandle owner = HandleOf(pOwner);
    m_hOwner.m_pRec = owner.m_pRec;
    m_hOwner.m_id = owner.m_id;
    m_pSettings = (const Unk_BulletSettings*)LookupPointer(settingsId);
}

// @func 0x006b53a0
// Last entry of a bullet type in a bullet-effect table, else the last default entry (type 0), else
// NULL.
const Unk_BulletEffectEntry* sub_06b53a0(U32 tableId, U32 bulletType, bool background)
{
    const Unk_BulletEffectList* pList = (const Unk_BulletEffectList*)LookupPointerOrDefault(tableId, NULL);
    if (pList == NULL)
        return NULL;
    const Unk_BulletEffectEntry* pDefault = NULL;
    const Unk_BulletEffectEntry* pFound = NULL;
    const Unk_BulletEffectEntry* e = pList->m_pEntries;
    if (background) {
        for (I64 i = pList->m_count; i != 0; i--, e++) {
            if ((e->m_target | 2) == 2) {
                if (e->m_bulletType == bulletType)
                    pFound = e;
                if (e->m_bulletType == 0)
                    pDefault = e;
            }
        }
    } else {
        for (I64 i = pList->m_count; i != 0; i--, e++) {
            if (e->m_target <= 1) {
                if (e->m_bulletType == bulletType)
                    pFound = e;
                if (e->m_bulletType == 0)
                    pDefault = e;
            }
        }
    }
    return pFound ? pFound : pDefault;
}

// @func 0x006b5450
// Effect table id of a sub-mesh (its +0x38 record's +0x68), 0 without.
U32 sub_06b5450(const void* pSubMesh)
{
    if (pSubMesh == NULL)
        return 0;
    const U8* p = *(const U8* const*)((const U8*)pSubMesh + 0x38);
    return p ? *(const U32*)(p + 0x68) : 0;
}

// @func 0x006b5470
// Effect entry and decal material of the sub-mesh hit (pLevel NULL: a foreground object).  The ids
// 0xf2064703 and 0x6817d2c0 mean no effect; an unknown id falls back to 0xf3ea0eaf
// ('invalid-bullet-effect' [I]).
void sub_06b5470(const void* pLevel, const void* pSubMesh, U32 bulletType, Unk_BulletEffectChoice* pOut)
{
    U32 id = sub_06b5450(pSubMesh);
    const Unk_BulletEffectEntry* pEntry = NULL;
    const Unk_DecalMaterial* pDecal = NULL;
    if (id != 0xf2064703 && id != 0x6817d2c0) {
        pEntry = sub_06b53a0(id, bulletType, pLevel == NULL);
        if (pEntry == NULL) {
            pEntry = sub_06b53a0(0xf3ea0eaf, bulletType, pLevel == NULL);
            id = 0xf3ea0eaf;
        }
        bool report = true;
        if (pEntry != NULL) {
            U32 group = pEntry->m_decalA;
            if (group == 0 && pEntry->m_0c)
                group = pEntry->m_decalB;
            if (group != 0)
                pDecal = (const Unk_DecalMaterial*)SelectDecalMaterial(group);
            if (pDecal != NULL || id == 0xf2064703 || id == 0x6817d2c0)
                report = false;
        } else {
            sub_0bedd70("Bullet effect 'invalid-bullet-effect' not found!?! Ask Jason G to fix this.\n");
        }
        if (report)
            sub_0bedd70("Decal material '%s' not found", "");
    }
    if (pOut != NULL) {
        pOut->m_pEntry = pEntry;
        pOut->m_pDecal = pDecal;
    }
}

// @func 0x006b56a0
// Random item of a decal material group, weighted by the probabilities.  [N]
const void* SelectDecalMaterial(U32 groupId)
{
    const Unk_DecalMaterialGroup* pGroup = (const Unk_DecalMaterialGroup*)LookupPointerOrDefault(groupId, NULL);
    if (pGroup == NULL)
        return NULL;
    if (pGroup->m_count == 1)
        return pGroup->m_pItems;

    float sum = 0.0f;
    // Q14: Skip empty groups, then test the count after accumulating each probability.
    if (pGroup->m_count) {
        U32 i = 0;
        do {
            const float prob = pGroup->m_pItems[i].m_prob;
            RECON_ASSERTF(prob >= 0.0f, "prob >= 0.0f", PROJECTILE_BASE_FILE, "SelectDecalMaterial", 0x222,
                          "Invalid decal material probability in decals.dc (%s)\n", "");
            sum += prob;
        } while (++i < pGroup->m_count);
    }
    const float r = sub_0c6f700() * sum;
    float acc = 0.0f;
    U32 iMtl = 0;
    for (; iMtl < pGroup->m_count; iMtl++) {
        acc += pGroup->m_pItems[iMtl].m_prob;
        if (acc >= r)
            break;
    }
    RECON_ASSERT(iMtl < pGroup->m_count, "iMtl < pGroup->m_count", PROJECTILE_BASE_FILE, "SelectDecalMaterial", 0x230);
    return &pGroup->m_pItems[iMtl];
}

// @func 0x006b5830
// Init [N].  Spawn flags -> m_flags: 0x1000 -> 0x10, 2 -> 1, 0x10 -> 2, 0x20 -> 4, 0x80 -> 0x20,
// 0x100 -> 0x40, 4 -> 0x80, 8 -> 0x100 (two-bit field), 0x4000 -> 0x400 (two-bit field).
I32 ProjectileBase::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    const I32 r = Process::vf_60(pInfo);
    if (r > 0)
        return r;

    RECON_ASSERT(pInfo->field_28 != NULL, "spawn.m_pUserData", PROJECTILE_BASE_FILE, "Init", 0x34d);
    const Unk_BulletSpawn* pSpawn = (const Unk_BulletSpawn*)pInfo->field_28;

    m_flags = (U16)((m_flags & 0xffef) | ((pSpawn->m_flags >> 8) & 0x10));
    m_flags = (U16)((m_flags & 0xfffe) | ((pSpawn->m_flags >> 1) & 1));
    m_flags = (U16)((m_flags & 0xfffd) | ((pSpawn->m_flags >> 3) & 2));
    m_flags = (U16)((m_flags & 0xfffb) | ((pSpawn->m_flags >> 3) & 4));
    m_flags = (U16)((m_flags & 0xffdf) | ((pSpawn->m_flags >> 2) & 0x20));
    m_flags = (U16)((m_flags & 0xffbf) | ((pSpawn->m_flags >> 2) & 0x40));
    m_flags = (U16)((m_flags & 0xff7f) | ((pSpawn->m_flags & 4) << 5));
    m_flags = (U16)((m_flags & 0xfcff) | ((pSpawn->m_flags & 8) << 5));
    m_flags = (U16)((m_flags & 0xf9ff) | ((pSpawn->m_flags >> 4) & 0x400));

    m_length = pSpawn->m_length;
    m_startPos = pSpawn->m_pos;
    m_hOwner.m_id = pSpawn->m_hOwner.m_id;
    m_hOwner.m_pRec = pSpawn->m_hOwner.m_pRec;
    m_d8.m_id = pSpawn->m_10.m_id;
    m_d8.m_pRec = pSpawn->m_10.m_pRec;
    m_weaponId = pSpawn->m_weaponId;
    m_tag = pSpawn->m_tag;
    m_initialPosBound.sub_0a7c000(m_startPos);
    m_muzzleFrame.sub_0a7c000(pSpawn->m_muzzle);

    if (Process* p = FromHandle(m_hOwner)) {
        NdGameObject* pOwner = (NdGameObject*)p;
        m_initialPosBound.sub_0a7c150(pOwner->sub_07cdf80());
        if (pSpawn->m_flags & 0x400)
            m_muzzleFrame.sub_0a7c150(sub_07e5540((Unk_AttachObj*)pOwner, 0));
        else
            m_muzzleFrame.sub_0a7c150(pOwner->sub_07cdf80());
    }

    m_160.m = _mm_sub_ps(m_startPos.m, _mm_mul_ps(pSpawn->m_dir.m, _mm_set1_ps(0.001f)));
    m_170 = g_156a480->field_a0;
    const bool b = (pSpawn->m_flags & 0x40) ? true : m_pSettings->m_64 != 0;
    m_flags = (U16)((m_flags & 0xfff7) | ((U32)b << 3));
    m_spawn = *(const Unk_BulletSpawn*)pInfo->field_28;
    return 0;
}

// @func 0x006b5c00
// Spawns the tracer from the muzzle to the hit; unless spawn flag 2 is set, plays the fly-by sound
// where the bullet passes closest to camera 0 when that is within 4 units.
void ProjectileBase::sub_06b5c00(BoundFrame* pHitFrame)
{
    if (m_spawn.m_flags & 2)
        m_spawn.m_dir.m = _mm_sub_ps(pHitFrame->GetLocatorWs().m_pos.m, m_spawn.m_muzzle.m);
    m_spawn.m_muzzle = m_muzzleFrame.GetLocatorWs().m_pos;

    {
        Unk_SpawnInfo_14ed1f0 info(0xa92dbbae);   // UNRESOLVED: type SID (the tracer [I])
        info.field_28 = &m_spawn;
        info.field_10 = (Process*)g_1769bb0.field_110;
        m_hTracer = HandleOf(sub_0a80bb0(&info, NULL));
    }
    if (Process* pTracer = FromHandle(m_hTracer)) {
        if (FromHandle(m_hOwner) != NULL && !Unk_SettingsExt(m_pSettings)->m_e0 && pHitFrame->IsValid()) {
            BoundFrame frame(*pHitFrame);
            frame.sub_0a7c150(((NdGameObject*)FromHandle(m_hOwner))->sub_07cdf80());
            sub_06b41d0(pTracer, &frame, 0);
        } else {
            sub_06b41d0(pTracer, pHitFrame, 0);
        }
    }

    if (m_spawn.m_flags & 2)
        return;
    Character* pPlayer = GetPlayer(0);
    if (pPlayer == NULL)
        return;
    const U8* pCamera = (const U8*)sub_0aa82a0(0);
    sub_0a058f0((const Unk_AttachSystem*)sub_07e05f0(pPlayer), 0x9c4fb3b0);   // result not used

    const Locator hit = pHitFrame->GetLocatorWs();
    const __m128 start = m_spawn.m_muzzle.m;
    const __m128 d = _mm_sub_ps(hit.m_pos.m, start);
    const __m128 lenSq = UnkV_Dot3(d, d);
    const __m128 dir = UnkV_NormalizeOr(d, lenSq, _mm_setzero_ps());
    const __m128 cam = _mm_loadu_ps((const float*)(pCamera + 0x230));
    const __m128 proj = UnkV_Dot3(dir, _mm_sub_ps(cam, start));
    if (!UnkV_AllTrue(_mm_cmplt_ps(_mm_setzero_ps(), proj)))
        return;
    if (!UnkV_AllTrue(_mm_cmple_ps(proj, UnkV_SafeSqrt(lenSq))))
        return;
    const __m128 closest = _mm_add_ps(start, _mm_mul_ps(dir, proj));
    const __m128 e = _mm_sub_ps(cam, closest);
    if (16.0f > _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(e, e)))) {
        alignas(16) U8 info[0x220];
        sub_0703250(info, 0x6d3fa639, Unk_Vec4(closest), 0);
        sub_0a80bb0((Unk_ProcessSpawnInfo*)info, NULL);
    }
}

// @func 0x006b6090
// Impact effects [N].  Kinds seen at the callers: 1 and 2 surfaces without a process, 3 a process,
// 5 the player, 6 a character; 0 spawns an effect for explosive bullets only.  Roles [I].
bool ProjectileBase::CollideProjectile(const Unk_Vec4* pPos, I32 kind, const U64* pSurface, const Unk_Vec4* pNormal,
                                       Process* pHit)
{
    RayArg arg;
    arg.m_pos = *pPos;
    arg.m_5c = m_pSettings->m_64;

    const __m128 pos = pPos->m;
    const __m128 d = _mm_sub_ps(pos, m_initialPosBound.GetLocatorWs().m_pos.m);
    const __m128 dir = UnkV_NormalizeOr(d, UnkV_Dot3(d, d), UnitY());
    arg.m_dir.m = dir;
    const __m128 e = _mm_sub_ps(pos, m_160.m);
    const __m128 back = _mm_min_ps(UnkV_SafeSqrt(UnkV_Dot3(e, e)), _mm_set1_ps(5.0f));
    arg.m_start.m = _mm_sub_ps(pPos->m, _mm_mul_ps(dir, back));

    if (g_181a770[0x3dd])
        arg.m_meshRay = 0;
    else if (g_181a770[0x3df] && !(m_flags & 1))
        arg.m_meshRay = 0;
    else
        arg.m_meshRay = Unk_SettingsExt(m_pSettings)->m_de == 0;
    arg.m_layers = ((m_flags * 2u) & 2) ^ 3;
    arg.m_pHit = pHit;
    Process* pOwner = FromHandle(m_hOwner);
    arg.m_pOwner = pOwner;
    arg.m_50 = NULL;
    if (kind == 3)
        arg.m_50 = arg.m_pHit;
    if (arg.m_50 == NULL && pOwner != NULL)
        arg.m_50 = pOwner;

    if (Unk_SettingsExt(m_pSettings)->m_00 == 5)
        g_16101dc = g_156a480->field_58;

    StringId32 effect;
    switch (kind) {
    case 0:
        if (m_pSettings->m_64)
            SpawnFacingCamera(pPos, 0x7845c8c8);
        break;

    case 1:
        if (pSurface != NULL) {
            arg.m_00 = 1;
            arg.m_pHit = NULL;
            const Unk_Vec4 normal(*pNormal);
            sub_06b7a70(&arg, *pSurface, &normal);
        } else {
            alignas(16) U8 info[0x220];
            sub_0703250(info, g_16101d0, *pPos, 0);
            sub_0a80bb0((Unk_ProcessSpawnInfo*)info, NULL);
            sub_06b80b0(0x14274a04, NULL, arg.m_50, NULL, pPos->m, QuatIdentity());
        }
        break;

    case 2:
        effect = m_pSettings->m_18;
        if (effect != 0) {
            if (pNormal != NULL && 0.8f > ((const float*)pNormal)[1])
                break;
            SpawnFacingCamera(pPos, effect);
        }
        {
            const Unk_Vec4 rot(QuatIdentity());
            FromHandle(m_hTracer);   // result not used
            const Unk_Vec4 effectRot(QuatIdentity());
            sub_06b6ec0(0, NULL, pPos, pPos, &rot, pOwner, NULL, arg.m_50, ExplosionId(this), 0, &effectRot, NULL,
                        m_pSettings->m_64 ? g_16101cc : g_16101c8, m_weaponId);
        }
        break;

    case 3:
        if (pSurface != NULL) {
            arg.m_00 = 0;
            const Unk_Vec4 normal(*pNormal);
            sub_06b7a70(&arg, *pSurface, &normal);
            break;
        }
        effect = Unk_SettingsExt(m_pSettings)->m_24;
        if (effect == 0)
            break;
        if (arg.m_pHit != NULL && Unk_SettingsExt(m_pSettings)->m_08 != NULL) {
            // The answer of the process is a surface type.
            Unk_ProcessHandleRec* pRec = arg.m_pHit->m_pHandle;
            const U32 pid = arg.m_pHit->field_8c;
            Unk_BoxedValue ret, p0, p1, p2, p3;
            BoxPointer(&p0, pPos, 9);
            BoxEmpty(&p1);
            BoxEmpty(&p2);
            BoxEmpty(&p3);
            sub_0a71ca0(&ret, NULL, 0, 0xeb5ab718, pRec, pid, &p0, &p1, &p2, &p3);
            if (ret.m_type != 0) {
                effect = sub_0926860((U8)ret.m_value, Unk_SettingsExt(m_pSettings)->m_08, true);
                if (effect == 0)
                    break;
            }
        }
        SpawnFacingCamera(pPos, effect);
        break;

    case 4:
        effect = Unk_SettingsExt(m_pSettings)->m_24;
        if (effect != 0)
            SpawnFacingCamera(pPos, effect);
        {
            const Unk_Vec4 rot(QuatIdentity());
            FromHandle(m_hTracer);   // result not used
            const Unk_Vec4 effectRot(QuatIdentity());
            sub_06b6ec0(0, NULL, pPos, pPos, &rot, pOwner, NULL, arg.m_50, ExplosionId(this), 0, &effectRot, NULL,
                        g_16101c8, m_weaponId);
        }
        break;

    case 5:
    case 6:
        effect = Unk_SettingsExt(m_pSettings)->m_74;
        if (effect != 0)
            SpawnFacingCamera(pPos, effect);
        break;

    default:
        RECON_ASSERT_FAIL("0", PROJECTILE_BASE_FILE, "CollideProjectile", "", 0x48c);
        break;
    }
    return false;
}

// @func 0x006b6d70
// The caller at 0x6a4c70 stores both return registers from 0x8cffe0.
Unk_ParticleRef sub_06b6d70(const Unk_Vec4* pPos, uint32_t effect)
{
    return SpawnFacingCamera(pPos, effect);
}

// Event 0x409cff29 to player i with 1 - the normalised distance to the explosion.  INFERRED helper;
// the original contains the loop twice, for a live and for a NULL owner.
static inline void NotifyExplosionDistance(U32 i, U32 explosionId, const Unk_Vec4* pPosA, Process* pOwner)
{
    if (GetPlayer(i) == NULL)
        return;
    const U8* pDef = (const U8*)LookupPointer(explosionId);
    const Locator playerLoc = GetPlayer(i)->m_boundFrame.GetLocatorWs();
    const float* pRadii = *(const float* const*)(pDef + 0x30);
    const __m128 d = _mm_sub_ps(pPosA->m, playerLoc.m_pos.m);
    const float dist = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d, d)));
    const float outer = sub_0050410(pRadii, g_151dbf8.sub_038d490(0xc761b894, HandleOf(pOwner), 1.0f, NULL));
    const Unk_ProcessHandle h = HandleOf(GetPlayer(i));
    const float inner = (*(const float* const*)(pDef + 0x30))[0];
    float t = (dist - inner) / (outer - inner);
    t = t > 0.0f ? t : 0.0f;
    t = t < 1.0f ? t : 1.0f;
    Unk_BoxedValue ret, p0, p1, p2, p3;
    BoxFloat(&p0, (1.0f - t) + t * 0.0f);
    BoxEmpty(&p1);
    BoxEmpty(&p2);
    BoxEmpty(&p3);
    sub_0a71ca0(&ret, NULL, 0, 0x409cff29, h.m_pRec, h.m_id, &p0, &p1, &p2, &p3);
}

// @func 0x006b6ec0
// Sound (attached to the process hit), particle effect and explosion of an impact.
void sub_06b6ec0(U64 surface, const void* pTable, const Unk_Vec4* pPosA, const Unk_Vec4* pPosB, const Unk_Vec4* pRot,
                 Process* pOwner, Process* pHit, Process* p8, U32 explosionId, U32 effectId, const Unk_Vec4* pEffectRot,
                 const Unk_PartEffectParam* pParams, U32 soundId, U32 weaponId)
{
    if (soundId == 0)
        soundId = GetSoundForImpact("bullet-hit", (U8)surface);
    if (soundId != 0) {
        if (pHit != NULL) {
            alignas(16) U8 info[sizeof(Unk_SfxSpawnInfo)];
            Unk_ProcessHandle hHit;
            hHit.m_pRec = pHit->m_pHandle;
            hHit.m_id = pHit->field_8c;
            sub_0702e10((Unk_SfxSpawnInfo*)info, soundId, hHit, 0, 0, 3);
            const Process* pSound = sub_0a80bb0((Unk_ProcessSpawnInfo*)info, NULL);
            const Locator loc = ((NdGameObject*)pHit)->m_boundFrame.GetLocatorWs();
            const Unk_Vec4 offset(UnkQ_InvRotate(loc.m_rot.m, _mm_sub_ps(pPosB->m, loc.m_pos.m)));
            const Unk_ProcessHandle hSound = HandleOf(pSound);
            Unk_BoxedValue ret, p0, p1, p2, p3;
            BoxPointer(&p0, &offset, 0xa);
            BoxEmpty(&p1);
            BoxEmpty(&p2);
            BoxEmpty(&p3);
            sub_0a71ca0(&ret, NULL, 0, 0xa75e1fee, hSound.m_pRec, hSound.m_id, &p0, &p1, &p2, &p3);
        } else {
            alignas(16) U8 info[0x220];
            sub_0703250(info, soundId, *pPosB, 0);
            sub_0a80bb0((Unk_ProcessSpawnInfo*)info, NULL);
        }
    }

    if (pTable != NULL && effectId == 0) {
        const U32 s = (U8)surface;
        effectId = sub_0926860(s <= 0x48 ? s : 0, pTable, true);
    }
    if (effectId != 0)
        sub_06b80b0(effectId, pParams, p8, (NdGameObject*)pHit, pPosA->m, pEffectRot->m);

    if (explosionId == 0)
        return;

    if (Process* pNetOwner = sub_03aded0(pOwner)) {
        if (const void* pDef = LookupPointer(explosionId)) {
            const BoundFrame a(*pPosA, Unk_Binding());
            const BoundFrame b(*pPosA, Unk_Binding());
            const bool isCharacter = pHit != NULL && Unk_TypeRecordIsA(pHit->field_38, &g_1645530);
            sub_0050cb0(pDef, weaponId, &a, &b, pHit, pOwner, pOwner, 0, isCharacter,
                        *(const U32*)((const U8*)pNetOwner + 0x1024));
        }
    } else {
        // An explosion 0x51b2c041 without a process hit is moved along the normal.
        const bool offset = pHit == NULL && explosionId == 0x51b2c041;
        Unk_Vec4 pos(offset ? *pPosB : *pPosA);
        if (offset) {
            const Unk_Vec4 axis(QuatAxisY(pRot->m));
            const BoundFrame unused;
            pos = sub_004ea80(&pos, &axis, &unused);
        }
        Unk_ExplosionParams params;
        params.field_00 = explosionId;
        params.field_04 = weaponId;
        params.field_10 = BoundFrame(pos, Unk_Binding());
        params.field_e0 = 1;
        params.field_e8 = HandleOf(pHit);
        params.field_108 = HandleOf(pOwner);
        params.field_128_4 = pHit != NULL && Unk_TypeRecordIsA(pHit->field_38, &g_1645530);
        const BoundFrame frame(pos, Unk_Binding());
        Process* pExplosion = sub_00508d0(&params, &frame, false);
        if (offset && pExplosion != NULL) {
            Unk_BoxedValue ret, p0, p1, p2, p3;
            BoxEmpty(&p0);
            BoxEmpty(&p1);
            BoxEmpty(&p2);
            BoxEmpty(&p3);
            sub_0a71ca0(&ret, NULL, 0, 0x68a37889, pExplosion->m_pHandle, pExplosion->field_8c, &p0, &p1, &p2, &p3);
        }
    }

    for (U32 i = 0; i < 2; i++)
        NotifyExplosionDistance(i, explosionId, pPosA, pOwner);
}

// @func 0x006b7a20
// Explosion id of the settings: m_68 with flag 1 (m_6c for it in a net game), else m_70.
U32 ProjectileBase::sub_06b7a20()
{
    return ExplosionId(this);
}

// Render-mesh ray callback of sub_06b7a70, defined below.
void sub_06b8390(void* pResult, void* pUser);

// @func 0x006b7a70
// Impact on a surface: either queues a ray against the render meshes, whose callback spawns the
// effects, or spawns them at once.
void ProjectileBase::sub_06b7a70(const RayArg* pArg, U64 surface, const Unk_Vec4* pNormal)
{
    if (Unk_SettingsExt(m_pSettings)->m_08 == NULL)
        return;

    const __m128 normal = pNormal->m;
    Unk_Vec4 rot(ShortestArc(_mm_setr_ps(0.0f, 1.0f, 0.0f, 1.0f), normal));
    // Guard against a rotation that ends up upside down.
    if (UnkV_AllTrue(_mm_cmplt_ps(UnkV_Dot3(normal, QuatAxisY(rot.m)), _mm_setzero_ps())))
        rot.m = UnitZ();   // (0, 0, 1, 0)

    const U32 rawType = (U8)surface;
    const U32 type = rawType > 0x48 ? 0 : rawType;
    if (g_181a770[0x6e2]) {
        // The text is not used in this build.
        char text[0x200];
        const char* pName = type <= 0x48 ? g_1519620[type] : "invalid-data";
        if (type == rawType)
            snprintf(text, 0x1ff, "%s (%d)", pName, type);
        else
            snprintf(text, 0x1ff, "%s (%d) [overrides %s (%d)]", pName, type,
                     rawType <= 0x48 ? g_1519620[rawType] : "invalid-data", rawType);
    }

    const U32 explosionId = ExplosionId(this);
    if (pArg->m_meshRay) {
        Unk_BulletRayUser user;
        user.m_hOwner = HandleOf(pArg->m_pOwner);
        user.m_hHit = HandleOf(pArg->m_pHit);
        user.m_h50 = HandleOf(pArg->m_50);
        user.m_hTracer.m_id = m_hTracer.m_id;
        user.m_hTracer.m_pRec = m_hTracer.m_pRec;
        user.m_pos[0] = ((const float*)&pArg->m_pos)[0];
        user.m_pos[1] = ((const float*)&pArg->m_pos)[1];
        user.m_pos[2] = ((const float*)&pArg->m_pos)[2];
        user.m_dir[0] = ((const float*)&pArg->m_dir)[0];
        user.m_dir[1] = ((const float*)&pArg->m_dir)[1];
        user.m_dir[2] = ((const float*)&pArg->m_dir)[2];
        user.m_rot = rot;
        user.m_surface = surface;
        user.m_explosionId = explosionId;
        user.m_weaponId = m_weaponId;
        user.m_pTable = Unk_SettingsExt(m_pSettings)->m_08;
        user.m_bulletType = Unk_SettingsExt(m_pSettings)->m_00;
        const Unk_Vec4 start(pArg->m_start);
        const Unk_Vec4 end(_mm_add_ps(start.m, _mm_mul_ps(pArg->m_dir.m, _mm_set1_ps(100.0f))));
        sub_0b5c9f0(g_1a53a60, &start, &end, 2, 1, pArg->m_layers, sub_06b8390, &user);
    } else {
        const void* pTable = Unk_SettingsExt(m_pSettings)->m_08;
        FromHandle(m_hTracer);   // result not used
        const Unk_Vec4 effectRot(QuatIdentity());
        sub_06b6ec0(surface, pTable, &pArg->m_pos, &pArg->m_pos, &rot, pArg->m_pOwner, pArg->m_pHit, pArg->m_50,
                    explosionId, 0, &effectRot, NULL, 0, m_weaponId);
    }
}

// @func 0x006b80b0
// Particle effect: free in the world without a parent, else through the process 0x3d0bd91d bound to
// a body of the parent.
void sub_06b80b0(StringId32 effect, const Unk_PartEffectParam* pParams, Process* pOwner, NdGameObject* pParent,
                 __m128 pos, __m128 rot)
{
    if (effect == 0)
        return;

    Unk_AttachedEffectSpawn data;
    data.m_hOwner.m_pRec = NULL;
    data.m_hOwner.m_id = 0;
    data.m_pos.m = pos;
    data.m_rot.m = rot;
    data.m_50 = 1;

    if (pParent != NULL) {
        data.m_effect = effect;
        data.m_hOwner = HandleOf(pOwner);
        {
            RigidBodyHandle h;
            sub_0a6dec0(&h, UNK_VCALL(RigidBody*, pParent, 0x418, U64)(pParent, 0));
            data.m_hBody.m_id = h.m_id;
            data.m_hBody.m_pBody = h.m_pBody;
        }
        if (pParent->field_30 == 0x8b7d6f1a) {   // UNRESOLVED: name SID of the parent
            RigidBodyHandle h;
            sub_0a6dec0(&h, pParent->sub_07cdf20());
            data.m_hBody.m_id = h.m_id;
            data.m_hBody.m_pBody = h.m_pBody;
        }
        if (const U8* pSpawner = (const U8*)pParent->vf_138()) {
            const I32 def = 0;
            const Unk_EntityDbValue* v = sub_079ea80(*(const Unk_EntityDbTable* const*)(pSpawner + 0x68), 0xca8a4993);
            if (v != NULL && sub_079eb40(v, &def) > 0) {
                RigidBodyHandle h;
                sub_0a6dec0(&h, pParent->sub_07cdf20());
                data.m_hBody.m_id = h.m_id;
                data.m_hBody.m_pBody = h.m_pBody;
            }
        }
        Unk_SpawnInfo_14ed1f0 info(0x3d0bd91d, (Process*)g_1769bb0.field_f8, NULL, &data);
        Process* p = sub_0a80bb0(&info, NULL);
        if (pParams != NULL && p != NULL)
            sub_08ce360(g_16970f0, (const Unk_ParticleRef*)((const U8*)p + 0xc8), pParams, -1);
        return;
    }

    const BoundFrame frame(Locator(pos, rot), Unk_Binding());
    Unk_ParticleRef ref = sub_08cffe0(g_16970f0, &frame, effect, NULL, 0, PROJECTILE_BASE_FILE, 0xeb);
    if (ref.m_p != NULL && pParams != NULL && ref.m_gen != 0)
        sub_08ce360(g_16970f0, &ref, pParams, -1);
    if (g_16970f0[0xfd3]) {
        ref = sub_08cffe0(g_16970f0, &frame, *(const U32*)(g_16970f0 + 0xfd8), NULL, 0, PROJECTILE_BASE_FILE, 0xf1);
        if (ref.m_p != NULL && pParams != NULL && ref.m_gen != 0)
            sub_08ce360(g_16970f0, &ref, pParams, -1);
    }
}

// Index of the first entry of a kind in a mesh's {count +0x28, 0x20-byte entries +0x50} table, -1
// without.  INFERRED helper, inlined twice in 0x6b8390.
static inline U32 FindMeshParam(const U8* pEntries, U32 count, U32 kind)
{
    for (U32 i = 0; i < count; i++) {
        if (*(const U32*)(pEntries + ((U64)i << 5)) == kind)
            return i;
    }
    return 0xffffffff;
}

// Projects a texture decal onto a mesh that belongs to no process: takes the first of the three
// slots whose lane of the shader constants at +0x2f0 is not positive, marks it and writes scale and
// offset to +0x300 + 0x10 * slot.  Roles [I].  INFERRED helper, inlined in 0x6b8390.
static inline void SetMeshTextureDecal(const void* pMesh, float scale, float offU, float offV)
{
    float* pData = *(float* const*)((const U8*)pMesh + 0x118);
    if (pData == NULL)
        return;
    const U8* pDesc = *(const U8* const*)((const U8*)pMesh + 0x110);
    const U8* pEntries = *(const U8* const*)(pDesc + 0x50);
    if (pEntries == NULL)
        return;
    const U32 count = *(const U32*)(pDesc + 0x28);
    if (FindMeshParam(pEntries, count, 5) == 0xffffffff)
        return;
    float used[4] = { pData[0x2f0 / 4], pData[0x2f4 / 4], pData[0x2f8 / 4], pData[0x2fc / 4] };
    U32 slot = 0;
    if (used[0] > 0.0f) {
        slot = 1;
        if (used[1] > 0.0f) {
            slot = 2;
            if (used[2] > 0.0f)
                return;
        }
    }
    if (FindMeshParam(pEntries, count, slot + 6) == 0xffffffff)
        return;
    used[slot] = 1.0f;
    for (U32 i = 0; i < 4; i++)
        pData[0x2f0 / 4 + i] = used[i];
    float* pOut = (float*)((U8*)pData + ((U64)(slot + 6) << 4) + 0x2a0);
    pOut[0] = scale;
    pOut[1] = scale;
    pOut[2] = offU;
    pOut[3] = offV;
}

// @func 0x006b8390
// Callback of the render-mesh ray: effect entry and decal of the sub-mesh hit, texture decal, then
// the impact effects.
void sub_06b8390(void* pResult, void* pUser)
{
    const Unk_BulletRayHit* pHit = (const Unk_BulletRayHit*)pResult;
    const Unk_BulletRayUser* pRay = (const Unk_BulletRayUser*)pUser;

    FromHandle(pRay->m_hTracer);   // result not used
    if (pHit->m_pMesh == NULL)
        return;
    const __m128 hitPos = pHit->m_pos.m;
    const __m128 normal = pHit->m_normal.m;
    if (pHit->m_pFgInstance != NULL && pRay->m_explosionId == 0
        && (((const U8*)pHit->m_pFgInstance)[0x19b] & 4))
        return;

    // The w lanes repeat z and y as in the original.
    const Unk_Vec4 pos(_mm_setr_ps(pRay->m_pos[0], pRay->m_pos[1], pRay->m_pos[2], pRay->m_pos[2]));
    const Unk_Vec4 rayRot(pRay->m_rot);
    const Unk_Vec4 surfacePos(hitPos);
    const Unk_Vec4 rot(QuatNormalize(ShortestArc(UnitY(), normal)));
    const __m128 rayDir = _mm_setr_ps(pRay->m_dir[0], pRay->m_dir[1], pRay->m_dir[2], pRay->m_dir[1]);

    Process* pOwner = FromHandle(pRay->m_hOwner);
    NdGameObject* pHitObj = (NdGameObject*)FromHandle(pRay->m_hHit);
    Process* p50 = FromHandle(pRay->m_h50);

    Unk_BulletEffectChoice choice;
    choice.m_pEntry = NULL;
    choice.m_pDecal = NULL;
    sub_06b5470(pHit->m_pLevel, pHit->m_pSubMesh, pRay->m_bulletType, &choice);
    const Unk_BulletEffectEntry* pEntry = choice.m_pEntry;

    // The original keeps the rotation right behind the four parameters.  sub_08ce360 is called with
    // count -1 (stop at type 0) and all four are in use, so it goes on into the rotation; kept.
    struct
    {
        Unk_PartEffectParam params[4];
        Unk_Vec4            effectRot;
    } fx;
    for (U32 i = 0; i < 4; i++) {
        fx.params[i].m_type = 0;
        fx.params[i].m_id = 0;
    }
    fx.effectRot.m = QuatIdentity();

    U32 effectId = 0;
    U32 soundId = 0;
    bool textureDecals = false;
    float decalScale = 1.0f;
    if (pEntry != NULL) {
        textureDecals = pEntry->m_0c != 0;
        effectId = pEntry->m_effect;
        soundId = pEntry->m_sound;
        decalScale = pEntry->m_10;

        // Direction back to the shooter, and its reflection about the normal.
        const __m128 axisX = UnkQ_Rotate(rot.m, UnitX());
        const __m128 axisY = UnkQ_Rotate(rot.m, UnitY());
        const __m128 axisZ = UnkQ_Rotate(rot.m, UnitZ());
        const __m128 toShooter = _mm_sub_ps(_mm_setzero_ps(), rayDir);
        const __m128 in = UnkV_NormalizeOr(toShooter, UnkV_Dot3(toShooter, toShooter), UnitZ());
        const __m128 dx = UnkV_Dot3(in, axisX);
        const __m128 r1 = _mm_sub_ps(in, _mm_mul_ps(axisX, _mm_add_ps(dx, dx)));
        const __m128 dz = UnkV_Dot3(axisZ, r1);
        const __m128 reflected = _mm_sub_ps(r1, _mm_mul_ps(axisZ, _mm_add_ps(dz, dz)));

        switch (pEntry->m_orientation) {
        case 2:
            fx.effectRot.m = ShortestArc(UnitY(), in);
            break;
        case 1:
            fx.effectRot.m = ShortestArc(UnitY(), reflected);
            break;
        case 0:
            fx.effectRot.m = rot.m;
            break;
        default:
            break;
        }
        fx.params[0].m_type = 1;
        fx.params[0].m_id = 0x0229250e;   // UNRESOLVED: parameter SIDs
        fx.params[0].m_vec.m = axisY;
        fx.params[1].m_type = 1;
        fx.params[1].m_id = 0xbed11fba;
        fx.params[1].m_vec.m = reflected;
        fx.params[2].m_type = 1;
        fx.params[2].m_id = 0x925dc7d7;
        fx.params[2].m_vec.m = in;
        fx.effectRot.m = QuatNormalize(fx.effectRot.m);

        const void* pWeaponInfo = sub_06bf0a0(pRay->m_weaponId);
        const bool special = pWeaponInfo != NULL && *(const U32*)((const U8*)pWeaponInfo + 0x120) == 0x8ea48a2d;
        fx.params[3].m_type = 2;
        fx.params[3].m_id = 0xa90c4ed4;
        fx.params[3].m_value = (float)(I32)((U32)special ^ 1);
    }

    if (choice.m_pDecal != NULL) {
        StringId32 levelId = 0;
        if (pHit->m_pLevel != NULL) {
            if (const U8* pLevel = *(const U8* const*)((const U8*)pHit->m_pLevel + 0x110))
                levelId = *(const U32*)(pLevel + 0x74);
        }
        BoundFrame frame(surfacePos, rot, Unk_Binding());
        sub_08c1490(&g_1694c60, choice.m_pDecal->m_effect, levelId, &frame);
    }

    if (textureDecals) {
        const float u = pHit->m_pResult->m_uv[0];
        const float v = pHit->m_pResult->m_uv[1];
        if (u == -1.0f && v == -1.0f) {
            sub_0c84610(6);
            sub_0c84a70("Bullet effect has 'texture-decals' set to true, but the surface hit doesn't have uvs, or the "
                        "ray-cast didn't return them! Only ray-cast on specific PATs return uvs!\n");
        } else {
            const float offU = -(decalScale * u);
            const float offV = -(decalScale * v);
            if (pHitObj != NULL) {
                if (!sub_07ea830(pHitObj, decalScale, decalScale, offU, offV))
                    sub_07ea930(pHitObj, u, v);
            } else if (pHit->m_pLevel != NULL) {
                SetMeshTextureDecal(pHit->m_pMesh, decalScale, offU, offV);
            }
        }
    }

    sub_06b6ec0(pRay->m_surface, pRay->m_pTable, &surfacePos, &pos, &rayRot, pOwner, pHitObj, p50, pRay->m_explosionId,
                effectId, &fx.effectRot, fx.params, soundId, pRay->m_weaponId);
}

// @func 0x006b9170
// Completes the attack info and sends it to the process hit.  The callers also pass 1 as a third
// argument, which is not read.
void ProjectileBase::sub_06b9170(Process* pHit, Unk_NetAttack* pAttack)
{
    Unk_BulletAttack* pInfo = (Unk_BulletAttack*)pAttack;
    if (m_flags & 0x40)
        return;
    FromHandle(pInfo->m_hAttacker);   // result not used
    pInfo->m_flags = (U16)((pInfo->m_flags & 0xff7f) | ((m_flags >> 3) & 0x80));
    GetPlayer(0);                     // result not used
    if (Character* pCharacter = (Character*)sub_07be670(pHit))
        UNK_VCALL(bool, pCharacter, 0x6c0)(pCharacter);   // result not used
    if (g_15761d0[0x3e])
        return;
    switch (Unk_SettingsExt(m_pSettings)->m_04) {
    case 0: pInfo->m_damageType = 1; break;
    case 1: pInfo->m_damageType = 2; break;
    case 2: pInfo->m_damageType = 3; break;
    case 3: pInfo->m_damageType = 5; break;
    default: break;
    }
    pInfo->m_flags = (U16)((pInfo->m_flags & 0xffdf) | (m_pSettings->m_30 << 5));
    const Unk_ProcessHandle h = HandleOf(pHit);
    sub_003c800(pAttack, h.m_pRec, h.m_id);
}

// @func 0x006b92f0
// Dialog request 0x413da4b1 with the player as the speaker and two times of its net record.
void ProjectileBase::sub_06b92f0(Character* pPlayer)
{
    if (pPlayer == NULL)
        return;
    FactEntry entries[16];
    FactDictionary facts;
    facts.m_entries = entries;
    facts.m_capacity = 16;
    facts.m_count = 0;

    const U8* pRec = g_1512a18 + (U64) * (const U32*)((const U8*)pPlayer + 0x27d4) * 0x43a0;
    const Unk_ProcessFrames a = sub_04b9290(pRec);
    const Unk_ProcessFrames b = sub_04b92b0(pRec);
    {
        Unk_BoxedValue v;
        v.m_type = 3;
        *(U32*)&v.m_value = pPlayer->field_a8;
        const FactEntry e(0xb01c028e, v);
        sub_0007480(&facts, &e);
    }
    {
        Unk_BoxedValue v;
        BoxFloat(&v, (float)a.m_value / 300.0f);
        const FactEntry e(0x92f52a53, v);
        sub_0007480(&facts, &e);
    }
    {
        Unk_BoxedValue v;
        BoxFloat(&v, (float)b.m_value / 300.0f);
        const FactEntry e(0xc2da8d88, v);
        sub_0007480(&facts, &e);
    }
    sub_0016fc0(g_1565d90, 0x413da4b1, &facts, &g_16207d0, NULL);
}

// @func 0x006b95a0
// @func 0x006b95b0 sym=_ZN14ProjectileBaseD0Ev
ProjectileBase::~ProjectileBase()
{
}

// @func 0x006b95d0
const void* ProjectileBase::sub_06b95d0()
{
    const U32 id = ExplosionId(this);
    return id != 0 ? LookupPointer(id) : NULL;
}

// @func 0x006b9630
// Name: DB 'ProjectileBase::Active::$StateFactory' [string-evidence: state record].
Unk_ProcessStateObj* ProjectileBase::Active::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Active* s = new Active;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x006b9660
// Go to state Active.
void ProjectileBase::vf_58()
{
    sub_0a802a0(this, &g_16101e0);
}

// @func 0x006b9670
// Launch velocity that reaches *pTarget from `from`.  t = distance / speed; x and z follow
// d + t * accel, y a fall with 9.81.  speed <= 0 gives 0, a distance of 0 gives *pAccel.
Unk_Vec4 sub_06b9670(Unk_Vec4 from, const Unk_Vec4* pTarget, const Unk_Vec4* pAccel, float speed)
{
    if (0.0f >= speed)
        return Unk_Vec4(_mm_setzero_ps());
    const __m128 d = _mm_sub_ps(pTarget->m, from.m);
    const __m128 len = UnkV_SafeSqrt(UnkV_Dot3(d, d));
    const __m128 accel = pAccel->m;
    const __m128 t1 = _mm_mul_ss(UnkV_RecipNR(_mm_set1_ps(speed)), len);
    const float t = _mm_cvtss_f32(t1);
    if (1.17549435e-38f > t)
        return Unk_Vec4(accel);

    const __m128 tv = _mm_set1_ps(t);
    const __m128 invT = UnkV_RecipNR(tv);
    const __m128 inv2T = UnkV_RecipNR(_mm_set1_ps(t + t));
    const __m128 fall = _mm_mul_ps(_mm_set1_ps(t * t), _mm_set1_ps(-9.81f));
    const __m128 xz = _mm_add_ps(d, _mm_mul_ps(tv, accel));
    const __m128 dy = UnkV_Splat1(d);
    const __m128 y = _mm_mul_ps(_mm_sub_ps(_mm_add_ps(dy, dy), fall), inv2T);
    const __m128 x = _mm_mul_ps(UnkV_Splat0(xz), invT);
    const __m128 z = _mm_mul_ps(UnkV_Splat2(xz), invT);
    const __m128 xy = _mm_blend_ps(_mm_castsi128_ps(_mm_move_epi64(_mm_castps_si128(y))), x, 1);   // (x, y, 0, 0)
    return Unk_Vec4(_mm_shuffle_ps(xy, _mm_shuffle_ps(z, xy, 0xf6), 0x84));                        // (x, y, z, 0)
}

// @func 0x006b97e0
// Empty.  UNRESOLVED: no caller found; arguments unknown.
void sub_06b97e0()
{
}

// Distance from the object's point 0x0fb430ff (slot +0x258, a Locator in real use) to the segment
// *pPrev .. *pCur is at most 2.  INFERRED helper, inlined twice in 0x6b97f0.
static inline bool NearSegment(Process* p, const Unk_Vec4* pPrev, const Unk_Vec4* pCur)
{
    const Locator loc = UNK_VCALL(Locator, p, 0x258, U32)(p, 0x0fb430ff);
    const __m128 point = loc.m_pos.m;
    const __m128 a = pPrev->m;
    const __m128 ab = _mm_sub_ps(pCur->m, a);
    const __m128 inv = UnkV_RecipNR(UnkV_Dot3(ab, ab));
    __m128 t = _mm_mul_ps(UnkV_Dot3(ab, _mm_sub_ps(point, a)), inv);
    t = _mm_min_ps(_mm_max_ps(t, _mm_setzero_ps()), _mm_set1_ps(1.0f));
    const __m128 d = _mm_sub_ps(point, _mm_add_ps(a, _mm_mul_ps(ab, t)));
    return 2.0f >= _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d, d)));
}

// Event 0xf018cf8c (posted) from the shooter: frame of the bullet, frame of the shot, b.  INFERRED
// helper, inlined three times in 0x6b97f0.
static inline void PostFlyBy(NdGameObject* pShooter, Process* pTarget, BoundFrame* pCurFrame, BoundFrame* pFromFrame, bool b)
{
    const Unk_ProcessHandle hShooter = HandleOf(pShooter);
    const Unk_ProcessHandle hTarget = HandleOf(pTarget);
    Unk_BoxedValue p0, p1, p2, p3;
    BoxPointer(&p0, pCurFrame, 0xd);
    BoxPointer(&p1, pFromFrame, 0xd);
    p2.m_type = 1;
    *(bool*)&p2.m_value = b;
    BoxEmpty(&p3);
    sub_0a72150(hShooter.m_pRec, hShooter.m_id, &g_176fe00, 0xf018cf8c, hTarget.m_pRec, hTarget.m_id, &p0, &p1, &p2, &p3);
}

// @func 0x006b97f0
// Tells the NPCs and the player near the path of a bullet, and enemies of the shooter within 10
// units of its position, about the shot.
void sub_06b97f0(NdGameObject* pShooter, Process* pHit, const Unk_Vec4* pFrom, const Unk_Vec4* pPrev, const Unk_Vec4* pCur,
                 bool b)
{
    if (pShooter == NULL || g_15761d0[0x3e])
        return;

    // Both frames come from the allocation context 0xb and are never freed here.
    Unk_AllocContext ctxA;
    ctxA.field_00 = 0xb;
    BoundFrame* pCurFrame = new (sub_0c81270(sizeof(BoundFrame), &ctxA, 0x10)) BoundFrame(*pCur, Unk_Binding());
    Unk_AllocContext ctxB;
    ctxB.field_00 = 0xb;
    BoundFrame* pFromFrame = new (sub_0c81270(sizeof(BoundFrame), &ctxB, 0x10)) BoundFrame(*pFrom, Unk_Binding());

    {
        // The access object is built by the second constructor 0xd5b90.
        alignas(Unk_NpcManagerAccess) U8 mem[sizeof(Unk_NpcManagerAccess)];
        Unk_NpcManagerAccess* pAccess = (Unk_NpcManagerAccess*)mem;
        sub_00d5b90(pAccess);
        for (U32 i = 0; i < pAccess->m_pMgr->m_numNpc; i++) {
            Process* pNpc = sub_00c9250(pAccess->m_pMgr, i);
            if (pNpc == NULL || pNpc == pHit || pNpc == pShooter)
                continue;
            if (NearSegment(pNpc, pPrev, pCur))
                PostFlyBy(pShooter, pNpc, pCurFrame, pFromFrame, b);
        }
        pAccess->~Unk_NpcManagerAccess();
    }

    Process* pPlayer = GetPlayer(0);
    if (pPlayer != NULL && pPlayer != pShooter && NearSegment(pPlayer, pPrev, pCur))
        PostFlyBy(pShooter, pPlayer, pCurFrame, pFromFrame, b);

    NdGameObject* objects[16];
    const Unk_Vec4 sphere(_mm_blend_ps(pCur->m, _mm_setr_ps(0.0f, 0.0f, 0.0f, 10.0f), 8));
    const I32 count = sub_07d9200(&sphere, objects, 16);
    for (I32 i = 0; i < count; i++) {
        NdGameObject* p = objects[i];
        if (p->field_30 == 0xa5a63e9b || Unk_TypeRecordIsA(p->field_38, g_156feb0))   // the player, NPCs
            continue;
        if (g_1645f10.sub_07ce550(p->field_178, pShooter->field_178))
            PostFlyBy(pShooter, objects[i], pCurFrame, pFromFrame, b);
    }
}

// @func 0x006b9f80
// Damage of one hit: base damage of the weapon for the body part, times upgrade, difficulty,
// close-range and body factors.
I32 sub_06b9f80(U32 weaponId, const Unk_ProjectileTag* pTag, Character* pTarget, Character* pShooter, const RigidBody* pBody)
{
    const Unk_WeaponUpgrades* pUpgrades = (const Unk_WeaponUpgrades*)pTag;
    const RigidBody* pPart = pUpgrades->m_levels[6] > 0 ? NULL : pBody;   // armor-piercing
    const U32 part = UNK_VCALL(U32, pTarget, 0x478, const RigidBody*)(pTarget, pPart);
    float base = (float)sub_069f740(weaponId, part);

    if (weaponId == 0x8229e42a && UNK_VCALL(bool, g_156a488, 0x50)(g_156a488)) {
        Character* pNpc = sub_0095ba0(pTarget);
        if (pNpc != NULL && !Unk_TypeRecordIsA(pNpc->field_38, &g_15790d0)) {
            // Without a player among the threats with bit 0x40 of +0x1fd clear the hit is deadly.
            AiThreatGroup* pGroup = sub_021de90(Unk_NpcKnowledge(pNpc));
            bool known = false;
            for (I32 i = 0; i < pGroup->sub_01ffbd0(); i++) {
                const U8* pThreat = (const U8*)pGroup->GetThreat(i);
                if (pThreat == NULL)
                    continue;
                const Unk_ProcessHandle* pHandle = (const Unk_ProcessHandle*)(pThreat + 0x38);
                if (FromHandle(*pHandle) == NULL)
                    continue;
                // Read again without the liveness test.
                Process* p = pHandle->m_pRec->m_pProcess;
                if (g_177157b | g_177157c)
                    CheckProcessAccessConflict(p);
                if (g_177157d)
                    RecordProcessAccess(p, "", 0, "");
                __builtin_ia32_lfence();
                p->field_46 = 1;
                __builtin_ia32_sfence();
                if (Unk_TypeRecordIsA(p->field_38, g_15e19e0) && !(pThreat[0x1fd] & 0x40))
                    known = true;
            }
            if (!known)
                base = 1000.0f;
        }
    }

    float mult = sub_06c5440(weaponId, pUpgrades);
    const float alt = weaponId == 0xb7bfac29 ? 10.0f : mult;
    if (g_15f5110[0x2fc])
        mult = alt;
    if (g_15198f8.sub_00727f0() == 5) {
        const bool b = Unk_TypeRecordIsA(pTarget->field_38, &g_15790d0);
        const U8* pSettings = g_15198f8.sub_0072830();
        mult *= *(const float*)(pSettings + (b ? 0x84 : 0x88));
    }
    float damage = g_15e19c4 ? 10000.0f : mult * base;

    const U8* pWeapon = (const U8*)sub_06bf260(weaponId);
    if (pShooter != NULL && pWeapon != NULL && *(const float*)(pWeapon + 0x1cc) > 0.0f) {
        const Unk_Vec4 targetPos(pTarget->m_boundFrame.GetLocatorWs().m_pos);
        __m128 d = _mm_sub_ps(targetPos.m, pShooter->m_boundFrame.GetLocatorWs().m_pos.m);
        d = _mm_mul_ps(d, d);
        const float range = *(const float*)(pWeapon + 0x1cc);
        const __m128 diff = _mm_sub_ps(_mm_set1_ps(range * range), _mm_add_ps(UnkV_Splat0(d), UnkV_Splat2(d)));
        if (_mm_movemask_ps(diff) == 0)
            damage *= *(const float*)(pWeapon + 0x1d0);
    }

    float bodyFactor = 1.0f;
    if (pBody != NULL && (*(const U32*)((const U8*)pBody + 0xac) & 0xe000) == 0x4000) {
        const U8* pExtra = *(const U8* const*)((const U8*)pBody + 0xe8);
        const U32 key = pExtra != NULL ? *(const U32*)(pExtra + 0x30) : 0;
        if (key != 0) {
            const U8* pRec = (const U8*)sub_06bf260(weaponId);
            if (pRec != NULL) {
                const Unk_DcMap* const* ppMap = *(const Unk_DcMap* const* const*)(pRec + 0x180);
                if (ppMap != NULL) {
                    if (const float* pFactor = (const float*)sub_0bc4820(*ppMap, key))
                        bodyFactor = *pFactor;
                }
            }
        }
    }
    return (I32)(I64)floorf(bodyFactor * damage);
}

// @func 0x006ba3f0
float sub_06ba3f0(U32 weaponId)
{
    const U8* pRec = (const U8*)sub_06bf260(weaponId);
    return pRec != NULL ? *(const float*)(pRec + 0x5c) : 0.0f;
}

// @func 0x006ba410
// @func 0x006ba420 sym=_ZN11Unk_14d3658D0Ev
Unk_14d3658::~Unk_14d3658()
{
}

// @func 0x006ba430
// @func 0x006ba440 sym=_ZN14ProjectileBase6ActiveD0Ev
ProjectileBase::Active::~Active()
{
}

// @func 0x006ba460
void ProjectileBase::Active::Exit()
{
    ((ProjectileBase*)m_pOwner)->vf_188();
}

// @func 0x006ba470
void ProjectileBase::Active::Update()
{
    ProjectileBase* pSelf = (ProjectileBase*)m_pOwner;
    if (!pSelf->vf_180())
        pSelf->vf_50();
}

// @func 0x006ba4a0 sym=_GLOBAL__sub_I_projectile_base.cpp
// Static initialiser: the constants shared by the bullets (they are not const in the image) and the
// state "Active".  ProjectileBase itself has no type record here.
static void RegisterTypes()
{
    g_16101b8 = 0;
    g_16101bc = 0x96;
    g_16101c0 = 0x12c;
    g_16101c4 = 0x12c;
    g_16101c8 = 0xcf03c73c;
    g_16101cc = 0xc4f9662d;
    g_16101d0 = 0x6b28890f;
    g_16101d4 = 0x6b28890f;
    g_16101dc = (I32)0xc0000000;
    sub_001b9a0(&g_16101e0, "ProjectileBase", "Active", ProjectileBase::Active::StateFactory,
                StringToStringId("Active", true), 6);
}
static struct Unk_Init681 { Unk_Init681() { RegisterTypes(); } } s_init681;
