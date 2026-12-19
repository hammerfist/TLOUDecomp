// shared/src/gamelib/gameplay/nav/nav-mesh-mgr.cpp (TU 900, 0x899ed0..0x89b42f, 29 functions).
// Reconstruction by o55-nav-3.  Path from the assert strings.
//
// The nav-mesh manager: 0x400 slots of 0x60 bytes, each holding a logged-in mesh, its id
// (slot index | unique counter << 16), its bind-spawner id, an enabled flag and the mesh box
// in world space (centre, rotation, half extents) for quick point tests.  Registration and
// removal run under a spin lock (+0x00).  The object also embeds a StringIdSelection
// (+0x18050, the debug selection of meshes).  The global instance is g_167ba80 (constructed by
// the static initialiser); the rest of the game reaches it through g_1520860.
//
// Names with image evidence: NavMeshMgr (messages 'NavMeshMgr is full ...'),
// ChangeNavMeshBindSpawner (assert function name).  The type names here are placeholders.
// The manager functions are written as free functions taking the manager first, as the
// existing declarations of sub_089a560 / sub_089b200 / sub_089a330 in unk/nav.h.
#include <math.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/corelib-memory.h"   // sub_0c7cfe0, sub_0c7e290, Unk_AllocContext
#include "unk/level.h"            // EntitySpawner, sub_07a0730, g_1524a70
#include "unk/memory.h"           // Unk_SpinLock, Unk_SpinLockAcquire / Release
#include "unk/nav.h"
#include "unk/ndlib-util.h"       // sub_0bedc00
#include "unk/startup.h"          // sub_0c84610, sub_0c84a70
#include "unk/text.h"             // StringIdSelection

typedef uint8_t  U8;
typedef uint16_t U16;
typedef uint32_t U32;
typedef uint64_t U64;

#define NAV_MESH_MGR_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/nav/nav-mesh-mgr.cpp"
#define NAV_MESH_H ".\\gamelib/gameplay/nav/nav-mesh.h"

// One manager slot (0x60 bytes).  [V offsets]
struct Unk_NavMeshMgrEntry
{
    Unk_NavMesh* m_pMesh;          // +0x00 [V] NULL: free slot
    Unk_NavMesh* field_08;         // +0x08 [V] the mesh again; tested by sub_089b200
    U32          m_bindSpawnerId;  // +0x10 [V] from the mesh (+0x34), ChangeNavMeshBindSpawner
    U32          pad_14;
    Unk_NavId    m_id;             // +0x18 [V]
    U32          field_20;         // +0x20 [V] 0xbadb100d after construction
    U8           m_enabled;        // +0x24 [V] lookups ignore disabled meshes
    U8           field_25;         // +0x25 [V] 0xff after construction
    U8           pad_26[0xa];
    Unk_Vec4     m_centerWs;       // +0x30 [V] box centre, world space
    Unk_Vec4     m_rotWs;          // +0x40 [V] mesh rotation
    Unk_Vec4     m_halfExtents;    // +0x50 [V]

    Unk_NavMeshMgrEntry()          // null id (index, poly, unique), as the null handles
    {
        m_id.m_index = 0;
        m_id.m_iPoly = 0;
        m_id.m_unique = 0;
    }
};

// The manager's lock and the word after it are cleared by their own (member) constructors,
// before the slots are constructed [V 0x899edc..0x899eed].  File-local wrappers: the shared
// Unk_SpinLock has no constructor.
struct Unk_NavMeshMgrLock : Unk_SpinLock
{
    Unk_NavMeshMgrLock()
    {
        __sync_lock_test_and_set(&m_word, (int64_t)0);
        field_10 = 0;
    }
};
struct Unk_NavMeshMgrWord
{
    volatile int64_t m_value;
    Unk_NavMeshMgrWord() { __sync_lock_test_and_set(&m_value, (int64_t)0); }
};

struct Unk_NavMeshMgr              // 0x18088 bytes
{
    enum { kMaxMeshes = 0x400 };

    Unk_NavMeshMgrLock  m_lock;                // +0x00000 [V]
    Unk_NavMeshMgrWord  field_20;              // +0x00020 [V] cleared atomically by the constructor
    U64                 pad_28;
    Unk_NavMeshMgrEntry m_entries[kMaxMeshes]; // +0x00030 [V]
    U32                 field_18030;           // +0x18030 [V] 0xbadb100d
    U32                 m_numMeshes;           // +0x18034 [V]
    void              (*m_pfnUnregister)(Unk_NavMesh*);  // +0x18038 [V] called by sub_089a3d0
    U32                 m_nextUnique;          // +0x18040 [V] high half of the next id (never 0)
    U8                  pad_18044[0xc];
    StringIdSelection   m_selection;           // +0x18050 [V]
    U32*                m_pSelectionStorage;   // +0x18080 [V] freed by sub_089af60

    Unk_NavMeshMgr();
};

static inline U64 IdBits(const Unk_NavId& id)
{
    U64 v;
    __builtin_memcpy(&v, &id, sizeof(v));
    return v;
}

static const Unk_NavId kNullId = { 0, 0, 0 };

// Inlined nav-mesh.h accessor.
static inline Unk_NavPoly* GetPoly(const Unk_NavMesh* pMesh, U32 i)
{
    RECON_ASSERT(i < pMesh->m_numPolys, "i < m_polyCount", NAV_MESH_H, "GetPoly", 0x124);
    return &pMesh->m_pPolys[i];
}

// Inlined nav-mesh.h accessor.
static inline const Unk_NavMesh::Unk_NavMeshLink* GetLink(const Unk_NavMesh* pMesh, U32 i)
{
    RECON_ASSERT(i < pMesh->m_linkCount, "i < m_linkCount", NAV_MESH_H, "GetLink", 0x125);
    return &pMesh->m_links[i];
}

// Lane-wise |v| <= lim on x, y and z.
static inline bool AllLe3(__m128 v, __m128 lim)
{
    return (_mm_movemask_ps(_mm_cmple_ps(v, lim)) & 7) == 7;
}

// @func 0x00899ed0
// INFERRED: constructor.
Unk_NavMeshMgr::Unk_NavMeshMgr()
{
    memset(m_entries, 0, sizeof(m_entries));
    m_numMeshes = 0;
    m_nextUnique = 1;
    m_pfnUnregister = NULL;
    m_pSelectionStorage = NULL;
    field_18030 = 0xbadb100d;
    for (U32 i = 0; i < kMaxMeshes; i++) {
        m_entries[i].field_20 = 0xbadb100d;
        m_entries[i].field_25 = 0xff;
    }
}

// @func 0x00899fa0
// INFERRED: sets the callback run on each unregistered mesh.
void sub_0899fa0(Unk_NavMeshMgr* pMgr, void (*pfn)(Unk_NavMesh*))
{
    pMgr->m_pfnUnregister = pfn;
}

// @func 0x00899fb0
// INFERRED: id -> mesh, also for a disabled mesh.
Unk_NavMesh* sub_0899fb0(Unk_NavMeshMgr* pMgr, Unk_NavId id)
{
    U32 i = (U32)IdBits(id) & 0xffff;   // Q14: id.m_index, read from the id word (one movzx)
    Unk_NavMesh* pResult = NULL;
    if (i <= 0x3ff) {
        Unk_NavMesh* pMesh = pMgr->m_entries[i].m_pMesh;
        if (pMesh && IdBits(pMesh->m_id) == IdBits(id))
            pResult = pMesh;
    }
    return pResult;
}

// @func 0x00899fe0
// INFERRED: registers a mesh in the first free slot and gives it its id.  Two meshes with
// the same name only produce a message; the level names are compiled out ("").
bool sub_0899fe0(Unk_NavMeshMgr* pMgr, Unk_NavMesh* pMesh)
{
    Unk_SpinLockAcquire(&pMgr->m_lock.m_word);

    U32 numSeen = 0;
    for (U64 i = 0; i < Unk_NavMeshMgr::kMaxMeshes; i++) {
        Unk_NavMesh* pOther = pMgr->m_entries[i].m_pMesh;
        if (!pOther)
            continue;
        if (pOther->m_nameId == pMesh->m_nameId && pMesh->m_nameId != 0)
            sub_089a230("Two navmeshes are named %s, from level %s and level %s\n", pMesh->m_name, "", "");
        if (++numSeen == pMgr->m_numMeshes)
            break;
    }

    U32 slot = Unk_NavMeshMgr::kMaxMeshes;
    for (U64 i = 0; i < Unk_NavMeshMgr::kMaxMeshes; i++) {
        if (!pMgr->m_entries[i].m_pMesh) {
            slot = (U32)i;
            break;
        }
    }

    bool result;
    if (slot > 0x3ff) {
        sub_089a230("NavMeshMgr is full (%d entries): Failed to register navmesh (%s, from level %s)\n",
                    Unk_NavMeshMgr::kMaxMeshes, pMesh->m_name, "");
        result = false;
    } else {
        Unk_NavMeshMgrEntry& e = pMgr->m_entries[slot];
        e.m_pMesh = pMesh;
        e.field_08 = pMesh;
        e.m_bindSpawnerId = pMesh->m_bindSpawnerId;
        Unk_NavId id;
        id.m_index = (U16)slot;
        id.m_unique = (U16)pMgr->m_nextUnique;
        id.m_iPoly = 0;
        e.m_id = id;
        pMesh->m_id = id;
        sub_089a330(pMgr, pMesh);
        e.m_enabled = !pMesh->m_disabled;
        pMgr->m_numMeshes++;
        pMgr->m_nextUnique++;
        if ((U16)pMgr->m_nextUnique == 0)
            pMgr->m_nextUnique++;
        result = true;
    }

    Unk_SpinLockRelease(&pMgr->m_lock.m_word);
    return result;
}

// @func 0x0089a230
// INFERRED: "Nav: " message on channel 6, then the same text to the TTY.
void sub_089a230(const char* fmt, ...)
{
    char buf[0x200];
    va_list args;
    va_start(args, fmt);
    vsprintf(buf, fmt, args);
    sub_0c84610(6);
    sub_0c84a70("Nav: ");
    sub_0c84610(6);
    sub_0c84a70(buf);
    sub_0bedc00(buf);
    va_end(args);
}

// @func 0x0089a330
// INFERRED: refreshes the world-space box of a moved mesh (slot from its id, unchecked).
void sub_089a330(Unk_NavMeshMgr* pMgr, Unk_NavMesh* pMesh)
{
    Unk_NavMeshMgrEntry& e = pMgr->m_entries[pMesh->m_id.m_index];
    const __m128 centerLs = _mm_add_ps(_mm_setzero_ps(), pMesh->m_50.m);
    const __m128 rot = pMesh->m_locator.m_rot.m;
    e.m_centerWs = _mm_add_ps(UnkQ_Rotate(rot, centerLs), pMesh->m_locator.m_pos.m);
    e.m_rotWs = rot;
    e.m_halfExtents = _mm_sub_ps(_mm_add_ps(pMesh->m_50.m, pMesh->m_60.m), centerLs);
}

// @func 0x0089a3d0
// INFERRED: unregisters a mesh (runs the callback, clears the slot and the mesh id).
void sub_089a3d0(Unk_NavMeshMgr* pMgr, Unk_NavMesh* pMesh)
{
    Unk_SpinLockAcquire(&pMgr->m_lock.m_word);
    U32 i = pMesh->m_id.m_index;
    if (i <= 0x3ff && pMgr->m_entries[i].m_pMesh == pMesh) {
        Unk_NavMeshMgrEntry& e = pMgr->m_entries[i];
        if (pMgr->m_pfnUnregister)
            pMgr->m_pfnUnregister(pMesh);
        pMgr->m_numMeshes--;
        e.m_id = kNullId;
        e.m_pMesh = NULL;
        e.field_08 = NULL;
        pMesh->m_id.m_index = 0;
        pMesh->m_id.m_iPoly = 0;
        pMesh->m_id.m_unique = 0;
    }
    Unk_SpinLockRelease(&pMgr->m_lock.m_word);
}

// @func 0x0089a490
// Name: DB 'ChangeNavMeshBindSpawner' [string-evidence: assert function name].
void ChangeNavMeshBindSpawner(Unk_NavMeshMgr* pMgr, Unk_NavMesh* pMesh, U32 bindSpawnerId)
{
    Unk_SpinLockAcquire(&pMgr->m_lock.m_word);
    RECON_ASSERT(pMesh, "pMesh", NAV_MESH_MGR_FILE, "ChangeNavMeshBindSpawner", 0xca);
    U32 i = pMesh->m_id.m_index;
    if (i <= 0x3ff && pMgr->m_entries[i].m_pMesh == pMesh)
        pMgr->m_entries[i].m_bindSpawnerId = bindSpawnerId;
    Unk_SpinLockRelease(&pMgr->m_lock.m_word);
}

// @func 0x0089a560
// INFERRED: id -> mesh (NULL when the slot is free, disabled or holds another id).
Unk_NavMesh* sub_089a560(Unk_NavMeshMgr* pMgr, Unk_NavId id)
{
    U32 i = id.m_index;
    if (i <= 0x3ff) {
        const Unk_NavMeshMgrEntry& e = pMgr->m_entries[i];
        if (e.m_enabled && IdBits(e.m_id) == IdBits(id))
            return e.m_pMesh;
    }
    return NULL;
}

// @func 0x0089a590
// INFERRED: the poly on the other side of a poly's mesh link (NULL when either mesh is gone).
// The manager argument is not used.
Unk_NavPoly* sub_089a590(Unk_NavMeshMgr* pMgr, const Unk_NavPoly* pPoly)
{
    (void)pMgr;
    Unk_NavMeshHandle hMesh;
    hMesh.m_id = pPoly->m_meshId;
    Unk_NavMesh* pMesh = sub_08990d0(&hMesh);
    if (!pMesh)
        return NULL;
    const Unk_NavMesh::Unk_NavMeshLink* pLink = GetLink(pMesh, pPoly->m_iLink);
    Unk_NavMeshHandle hOther = pLink->m_hMesh;
    Unk_NavMesh* pOther = sub_08990d0(&hOther);
    if (!pOther)
        return NULL;
    return GetPoly(pOther, pLink->m_iPoly);
}

// @func 0x0089a690
// INFERRED: the mesh under a point (radius 0.5, height 2) for a bind spawner, or NULL.
Unk_NavMesh* sub_089a690(Unk_NavMeshMgr* pMgr, const Unk_Vec4& pos, U32 bindSpawnerId)
{
    Unk_FindNavMeshParams params;
    params.m_radius = 0.5f;
    params.m_yThreshold = 2.0f;
    params.field_1c = 0;
    params.m_pPoly = NULL;
    params.m_pMesh = NULL;
    params.m_pos = pos;
    params.m_bindSpawnerId = bindSpawnerId;
    sub_089a6e0(pMgr, &params);
    return params.m_pMesh;
}

// pos lies in the slot's world box grown by `expand` (x, y and z).
static inline bool InEntryBox(const Unk_NavMeshMgrEntry& e, __m128 pos, __m128 expand)
{
    const __m128 local = UnkQ_InvRotate(e.m_rotWs.m, _mm_sub_ps(pos, e.m_centerWs.m));
    return AllLe3(UnkV_Abs(local), _mm_add_ps(expand, e.m_halfExtents.m));
}

// Mesh id kept in the candidate list of sub_089a6e0 (null-constructed).
struct Unk_NavMeshIdSlot
{
    Unk_NavId m_id;

    Unk_NavMeshIdSlot()
    {
        m_id.m_index = 0;
        m_id.m_iPoly = 0;
        m_id.m_unique = 0;
    }
};

// @func 0x0089a6e0
// INFERRED: closest nav poly to a point over all enabled meshes whose box (grown by
// max(radius, height)) contains it, optionally for one bind spawner.  Score: 64 * XZ
// distance^2 + Y distance^2, +1 for polys with flag 0x20; the point must lie within the
// radius in XZ and the height in Y.  Result: poly, mesh and the point in world space.
void sub_089a6e0(Unk_NavMeshMgr* pMgr, Unk_FindNavMeshParams* pParams)
{
    Unk_NavMeshIdSlot candidates[Unk_NavMeshMgr::kMaxMeshes];

    const float radius = pParams->m_radius;
    const float height = pParams->m_yThreshold;
    const __m128 pos = pParams->m_pos.m;
    const __m128 expand = _mm_set1_ps(radius > height ? radius : height);
    const U32 bindSpawnerId = pParams->m_bindSpawnerId;

    // Two loops in the image (with and without the bind-spawner test).
    U32 numCandidates = 0;
    if (bindSpawnerId == g_1133080) {
        for (U64 i = 0; i < Unk_NavMeshMgr::kMaxMeshes; i++) {
            const Unk_NavMeshMgrEntry& e = pMgr->m_entries[i];
            if (IdBits(e.m_id) != 0 && e.m_enabled && InEntryBox(e, pos, expand)) {
                candidates[numCandidates++].m_id = e.m_id;
                if (numCandidates == pMgr->m_numMeshes)
                    break;
            }
        }
    } else {
        for (U64 i = 0; i < Unk_NavMeshMgr::kMaxMeshes; i++) {
            const Unk_NavMeshMgrEntry& e = pMgr->m_entries[i];
            if (IdBits(e.m_id) != 0 && e.m_bindSpawnerId == bindSpawnerId && e.m_enabled &&
                InEntryBox(e, pos, expand)) {
                candidates[numCandidates++].m_id = e.m_id;
                if (numCandidates == pMgr->m_numMeshes)
                    break;
            }
        }
    }

    Unk_NavMeshProbe probe;
    probe.m_radius = radius;
    probe.field_14 = pParams->field_1c;

    Unk_NavMeshHandle hBest;
    hBest.m_id.m_index = 0;
    hBest.m_id.m_iPoly = 0;
    hBest.m_id.m_unique = 0;
    U32 iBestPoly = 0;
    __m128 bestPosWs = _mm_setzero_ps();

    if (numCandidates != 0) {
        const __m128 radiusSqr = _mm_set1_ps(radius * radius + 0.001f);
        const __m128 heightLim = _mm_set1_ps(fabsf(height) + 0.001f);
        __m128 bestScore = _mm_set1_ps(3.40282347e+38f);
        for (U32 k = 0; k < numCandidates; k++) {
            const Unk_NavId id = candidates[k].m_id;
            Unk_NavMesh* pMesh = sub_089a560(pMgr, id);
            if (!pMesh)
                continue;
            const __m128 local = UnkQ_InvRotate(pMesh->m_locator.m_rot.m,
                                                _mm_sub_ps(pos, pMesh->m_locator.m_pos.m));
            probe.m_pos = local;
            sub_089da70(pMesh, &probe);
            if (!probe.m_pPoly)
                continue;
            const __m128 nearest = probe.m_nearest.m;
            const __m128 d = _mm_sub_ps(nearest, local);
            const __m128 sq = _mm_mul_ps(d, d);
            const __m128 xzSqr = _mm_add_ps(UnkV_Splat0(sq), UnkV_Splat2(sq));
            if (!UnkV_AllTrue(_mm_cmple_ps(xzSqr, radiusSqr)))
                continue;
            const __m128 dy = UnkV_Abs(UnkV_Splat1(d));
            if (!UnkV_AllTrue(_mm_cmple_ps(dy, heightLim)))
                continue;
            __m128 score = _mm_add_ps(_mm_mul_ps(xzSqr, _mm_set1_ps(64.0f)), _mm_mul_ps(dy, dy));
            if (probe.m_pPoly->m_flags61 & 0x20)
                score = _mm_add_ps(score, _mm_set1_ps(1.0f));
            if (!UnkV_AllTrue(_mm_cmplt_ps(score, bestScore)))
                continue;
            bestScore = score;
            hBest.m_id = id;
            iBestPoly = probe.m_pPoly->m_iPoly;
            bestPosWs = _mm_add_ps(UnkQ_Rotate(pMesh->m_locator.m_rot.m, nearest), pMesh->m_locator.m_pos.m);
        }
    }

    if (IdBits(hBest.m_id) != 0) {
        Unk_NavMesh* pMesh = sub_089a560(pMgr, hBest.m_id);
        pParams->m_pMesh = pMesh;
        pParams->m_pPoly = GetPoly(pMesh, iBestPoly);
        pParams->m_nearestPos = bestPosWs;
    } else {
        pParams->m_pPoly = NULL;
        pParams->m_pMesh = NULL;
    }
}

// @func 0x0089ad40
// INFERRED: slot of the mesh with a name id (0x400 when none).
U32 sub_089ad40(Unk_NavMeshMgr* pMgr, U32 nameId)
{
    for (U64 i = 0; i < Unk_NavMeshMgr::kMaxMeshes; i++) {
        Unk_NavMesh* pMesh = pMgr->m_entries[i].m_pMesh;
        if (pMesh && pMesh->m_nameId == nameId)
            return (U32)i;
    }
    return Unk_NavMeshMgr::kMaxMeshes;
}

// @func 0x0089ad80
// INFERRED: handle of the mesh with a name id (null handle when none).
Unk_NavMeshHandle sub_089ad80(Unk_NavMeshMgr* pMgr, U32 nameId)
{
    Unk_NavMeshHandle h;
    U32 i = sub_089ad40(pMgr, nameId);
    if (i < Unk_NavMeshMgr::kMaxMeshes) {
        h.m_id = pMgr->m_entries[i].m_id;
    } else {
        h.m_id.m_index = 0;
        h.m_id.m_iPoly = 0;
        h.m_id.m_unique = 0;
    }
    return h;
}

// @func 0x0089adf0
// INFERRED: hands every mesh with a spawner id to that spawner as its login data.
void sub_089adf0(Unk_NavMeshMgr* pMgr)
{
    for (U32 i = 0; i < Unk_NavMeshMgr::kMaxMeshes; i++) {
        Unk_NavMesh* pMesh = pMgr->m_entries[i].m_pMesh;
        if (pMesh && pMesh->m_spawnerId) {
            EntitySpawner* pSpawner = sub_07a0730(g_1524a70.field_48, pMesh->m_spawnerId);
            if (pSpawner)
                pSpawner->m_pLoginData = pMesh;
        }
    }
}

// @func 0x0089ae50
// INFERRED: enables or disables a mesh (slot flag and the mesh's own bit).
void sub_089ae50(Unk_NavMeshMgr* pMgr, Unk_NavMeshHandle hMesh, bool enable)
{
    Unk_SpinLockAcquire(&pMgr->m_lock.m_word);
    U32 i = hMesh.m_id.m_index;
    if (i <= 0x3ff) {
        Unk_NavMeshMgrEntry& e = pMgr->m_entries[i];
        if (IdBits(e.m_id) == IdBits(hMesh.m_id)) {
            e.m_enabled = enable;
            if (Unk_NavMesh* pMesh = e.m_pMesh)
                pMesh->m_disabled = !enable;
        }
    }
    Unk_SpinLockRelease(&pMgr->m_lock.m_word);
}

// @func 0x0089af10
// INFERRED: logs every registered mesh out.
void sub_089af10(Unk_NavMeshMgr* pMgr)
{
    for (U32 i = 0; i < Unk_NavMeshMgr::kMaxMeshes; i++) {
        if (Unk_NavMesh* pMesh = pMgr->m_entries[i].m_pMesh)
            sub_088fbd0(pMesh, NULL);
    }
}

// @func 0x0089af50
// INFERRED: resets the lock word (game init).
void sub_089af50(Unk_NavMeshMgr* pMgr)
{
    __sync_lock_test_and_set(&pMgr->m_lock.m_word, (int64_t)0);
}

// @func 0x0089af60
// INFERRED: shutdown: clears the selection and frees its storage (allocator context 8).
void sub_089af60(Unk_NavMeshMgr* pMgr)
{
    if (pMgr->m_pSelectionStorage) {
        pMgr->m_selection.sub_0beaab0();
        sub_0c7cfe0("", 0, "");
        Unk_AllocContext ctx;
        ctx.field_00 = 8;
        sub_0c7e290(&ctx);
        delete[] pMgr->m_pSelectionStorage;
        pMgr->m_pSelectionStorage = NULL;
    }
}

// @func 0x0089afd0
// INFERRED: adds an id to (select) or removes it from the debug selection.
void sub_089afd0(Unk_NavMeshMgr* pMgr, U32 id, bool select)
{
    if (select)
        pMgr->m_selection.sub_0beab90(id);
    else
        pMgr->m_selection.sub_0beac50(id);
}

// @func 0x0089aff0
// INFERRED: toggles an id in the debug selection.
void sub_089aff0(Unk_NavMeshMgr* pMgr, U32 id)
{
    if (pMgr->m_selection.sub_0bead10(id))
        pMgr->m_selection.sub_0beac50(id);
    else
        pMgr->m_selection.sub_0beab90(id);
}

// @func 0x0089b030
// INFERRED: id is in the debug selection.
bool sub_089b030(Unk_NavMeshMgr* pMgr, U32 id)
{
    return pMgr->m_selection.sub_0bead10(id);
}

// @func 0x0089b040
// INFERRED: number of selected ids (read under the selection's lock).
U32 sub_089b040(Unk_NavMeshMgr* pMgr)
{
    Unk_SpinLockAcquire(&pMgr->m_selection.m_lock.m_word);
    U32 count = pMgr->m_selection.m_count;
    Unk_SpinLockRelease(&pMgr->m_selection.m_lock.m_word);
    return count;
}

// @func 0x0089b0c0
// INFERRED: clears the debug selection.
void sub_089b0c0(Unk_NavMeshMgr* pMgr)
{
    pMgr->m_selection.sub_0beadc0();
}

// @func 0x0089b0d0
// INFERRED: handles of the meshes whose volume box contains pos (at most maxCount).
U32 sub_089b0d0(Unk_NavMeshMgr* pMgr, const Unk_Vec4& pos, U32 maxCount, Unk_NavMeshHandle* pOut)
{
    U32 count = 0;
    for (U32 i = 0; i < Unk_NavMeshMgr::kMaxMeshes && count < maxCount; i++) {
        Unk_NavMesh* pMesh = pMgr->m_entries[i].m_pMesh;
        if (!pMesh)
            continue;
        const Unk_NavMeshVolume* pVol = pMesh->m_pVolume;
        if (!pVol)
            continue;
        const __m128 lo = pVol->m_min.m;
        const __m128 p = pos.m;
        if (!AllLe3(lo, p))
            continue;
        const float sy = (float)pVol->m_sizeY * 0.125f;
        const float sx = (float)pVol->m_sizeX * 0.5f;
        const float sz = (float)pVol->m_sizeZ * 0.5f;
        const __m128 size = _mm_unpacklo_ps(_mm_unpacklo_ps(_mm_set1_ps(sx), _mm_set1_ps(sz)), _mm_set1_ps(sy));
        if (!AllLe3(p, _mm_add_ps(lo, size)))
            continue;
        // The slot is taken before the handle is built [V 0x89b1a9].
        Unk_NavMeshHandle* pSlot = &pOut[count++];
        Unk_NavMeshHandle h;
        sub_08990b0(&h, pMesh);
        *pSlot = h;
    }
    return count;
}

// @func 0x0089b200
// INFERRED: the id names a registered, enabled mesh.
bool sub_089b200(Unk_NavMeshMgr* pMgr, Unk_NavId id)
{
    if (IdBits(id) == 0)
        return false;
    U32 i = id.m_index;
    if (i > 0x3ff)
        return false;
    const Unk_NavMeshMgrEntry& e = pMgr->m_entries[i];
    return IdBits(e.m_id) == IdBits(id) && e.field_08 && e.m_enabled;
}

// @func 0x0089b240
// INFERRED: pos lies in the mesh's box grown by `expand` (slot from the handle; the id itself
// is not compared), optionally for one bind spawner.
bool sub_089b240(Unk_NavMeshMgr* pMgr, Unk_NavMeshHandle hMesh, const Unk_Vec4& pos,
                 const Unk_Vec4& expand, U32 bindSpawnerId)
{
    U32 i = hMesh.m_id.m_index;
    if (i > 0x3ff)
        return false;
    const Unk_NavMeshMgrEntry& e = pMgr->m_entries[i];
    if (g_1133080 != bindSpawnerId && e.m_bindSpawnerId != bindSpawnerId)
        return false;
    if (!e.m_enabled)
        return false;
    const __m128 local = UnkQ_InvRotate(e.m_rotWs.m, _mm_sub_ps(pos.m, e.m_centerWs.m));
    return AllLe3(UnkV_Abs(local), _mm_add_ps(e.m_halfExtents.m, expand.m));
}

// @func 0x0089b320
// INFERRED: copies out the registered meshes (at most maxCount), returns the count.
U32 sub_089b320(Unk_NavMeshMgr* pMgr, Unk_NavMesh** pOut, U32 maxCount)
{
    U64 i = 0; // Q14: declared before count, matching the zeroing order
    U32 count = 0;
    for (; i < Unk_NavMeshMgr::kMaxMeshes; i++) {
        if (count < maxCount) {
            if (Unk_NavMesh* pMesh = pMgr->m_entries[i].m_pMesh) {
                pOut[count++] = pMesh;
                if (count == pMgr->m_numMeshes)
                    break;
            }
        }
    }
    return count;
}

// @func 0x0089b360 sym=_GLOBAL__sub_I_nav_mesh_mgr.cpp
// Static initialiser: constructs the manager instance.
Unk_NavMeshMgr g_167ba80;
