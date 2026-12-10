// shared/src/gamelib/gameplay/nav/nav-mesh-login.cpp (TU 890, 0x88e550..0x88fd45, 9 functions).
// Reconstruction by o55-nav-5.  Path from the assert strings ('Login' asserts name this file).
//
// Nav-mesh login and logout.  Login registers the mesh with the nav-mesh manager, stamps every
// poly with the mesh handle, creates the poly path nodes, binds the mesh to its bind spawner
// (or, when the spawner's property 0x9e7cdc88 is false, hands it to the spawner as a login
// chunk and parks it at (0, 10000, 0)), then joins its links to the matching links of the
// meshes already logged in: both sides store each other's handle and poly indices, the
// pre-link poly of each side is fitted onto the other side's link quad (LoginLink) and the
// path-node links are rerouted from the pre-link poly to the other mesh.  Finally it builds
// the grid view and the search grid of the mesh.  Logout undoes the links, unregisters the
// action packs of every poly, frees the path nodes and the grids and unregisters the mesh.
// Both run under the exclusive lock of the nav-mesh manager (word +0x20).
//
// Mesh links (Unk_NavMesh::Unk_NavMeshLink, 0x20 bytes from +0x138): id, other mesh handle,
// own pre-link poly, own link poly, the other side's pre-link poly and link poly.
//
// Names with image evidence: none recorded as symbols.  Messages name NavMesh::Login and
// NavMesh::LoginLink (0x88f050 and 0x88e550); the placeholders are kept because level.cpp
// already declares sub_088f050 / sub_088fbd0.
#include <math.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/level.h"            // Level, EntitySpawner, AddLoginChunk, property lookups
#include "unk/nav.h"
#include "unk/ndlib-util.h"       // sub_0bedc00, StringToStringId
#include "unk/search-map.h"       // Unk_SearchMapGrid, sub_0852a50, sub_0853dd0
#include "unk/simd-vec.h"
#include "unk/startup.h"          // g_1524a70, sub_0c6acc0, sub_0c84610, sub_0c84a70

typedef uint8_t  U8;
typedef int8_t   I8;
typedef uint16_t U16;
typedef uint32_t U32;
typedef uint64_t U64;

#define NAV_MESH_LOGIN_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/nav/nav-mesh-login.cpp"
#define NAV_MESH_H ".\\gamelib/gameplay/nav/nav-mesh.h"

static const U32   kNoPoly = 0xffffffff;
static const float kLinkMatchDistSqr = 0.0025f;   // 0x1133d6c: vertices closer than 5 cm match

typedef Unk_NavMesh::Unk_NavMeshLink NavMeshLink;

// Inlined nav-mesh.h accessor.
static inline Unk_NavPoly* GetPoly(const Unk_NavMesh* pMesh, U32 i)
{
    RECON_ASSERT(i < pMesh->m_numPolys, "i < m_polyCount", NAV_MESH_H, "GetPoly", 0x124);
    return &pMesh->m_pPolys[i];
}

// Inlined nav-mesh.h accessor.
static inline const NavMeshLink* GetLink(const Unk_NavMesh* pMesh, U32 i)
{
    RECON_ASSERT(i < pMesh->m_linkCount, "i < m_linkCount", NAV_MESH_H, "GetLink", 0x125);
    return &pMesh->m_links[i];
}

static inline float Lane0(__m128 v) { return _mm_cvtss_f32(v); }

// (x, y, z, y): a point from three floats.
static inline __m128 MakePoint(float x, float y, float z)
{
    return _mm_unpacklo_ps(_mm_unpacklo_ps(_mm_set1_ps(x), _mm_set1_ps(z)), _mm_set1_ps(y));
}

static inline __m128 Vertex(const Unk_NavPoly* pPoly, U32 i)
{
    return MakePoint(pPoly->m_verts[i][0], pPoly->m_verts[i][1], pPoly->m_verts[i][2]);
}

static inline float DistSqr(__m128 a, __m128 b)
{
    const __m128 d = _mm_sub_ps(a, b);
    return Lane0(UnkV_HSum3(_mm_mul_ps(d, d)));
}

static inline void StoreXyz(float* p, __m128 v)
{
    p[0] = _mm_cvtss_f32(v);
    *(int32_t*)&p[1] = _mm_extract_ps(v, 1);
    *(int32_t*)&p[2] = _mm_extract_ps(v, 2);
}

// Exclusive lock on the nav-mesh manager's reader/writer word (+0x20; the manager layout is
// private to nav-mesh-mgr.cpp).  Spins without pause [V 0x88fc00].
static inline volatile int64_t* NavMeshMgrRwWord(Unk_NavMeshMgr* pMgr)
{
    return (volatile int64_t*)((U8*)pMgr + 0x20);
}

static inline void WriteLock(volatile int64_t* p)
{
    while (!__sync_bool_compare_and_swap(p, (int64_t)0, (int64_t)0x8000000000000000ull)) {
    }
    __builtin_ia32_lfence();
}

static inline void WriteUnlock(volatile int64_t* p)
{
    __builtin_ia32_sfence();
    __sync_lock_test_and_set(p, (int64_t)0);
}

// Game interface fields read here (Unk_GameIface's data members are not declared): the
// game name at +0x110 (compared with "t1ps4") and two option bytes.  [V]
static inline const char* GameName()
{
    return *(const char* const*)((const U8*)g_1524a70.field_00 + 0x110);
}
static inline bool GameOption(U32 offset)   // +0x2e92: build grid views; +0x2e93: move bound meshes
{
    return *((const U8*)g_1524a70.field_00 + offset) != 0;
}

// Position of the level's parent space: the moving frame's locator when the level has one
// (+0x90, or +0xb0 when the job query succeeds with a negative +0x38 byte), else the level
// origin.  Same inline as entity-spawner.cpp's LevelSpace (position only).  [I helper]
static inline const Unk_Vec4& LevelSpacePos(const Level* pLevel)
{
    const Unk_LevelFrame* f = pLevel->field_1b0;
    if (f == NULL)
        return pLevel->m_origin;
    Unk_c6acc0_out info;
    bool ok = sub_0c6acc0(&info);
    return ((ok && info.field_38 < 0) ? f->m_locB0 : f->m_loc90).m_pos;
}

// Login chunk handed to the bind spawner when the mesh is not attached to it (0x20 bytes,
// vt_14e5e28: D1, D0, mesh getter).  Its first two qwords overlay Unk_LoginChunk (vtable
// pointer, m_pNext).  Only this TU creates it.
struct Unk_NavMeshLoginChunk
{
    explicit Unk_NavMeshLoginChunk(Unk_NavMesh* pMesh) : m_pNext(NULL), field_10(0), m_pMesh(pMesh) {}
    virtual ~Unk_NavMeshLoginChunk();
    virtual Unk_NavMesh* vf_10() const;

    Unk_LoginChunk* m_pNext;     // +0x08 [V] cleared
    U64             field_10;    // +0x10 [V] cleared
    Unk_NavMesh*    m_pMesh;     // +0x18 [V]
};

// @func 0x0088e550
// INFERRED: LoginLink ('NavMesh::LoginLink' messages).  The other mesh's link poly must be a
// quad with a corner matching this side's pre-link poly vertex 0 and the next corner matching
// vertex 1; vertices 2 and 3 of the pre-link poly are then moved onto the remaining corners
// (in this mesh's space).  False with a message otherwise.
bool sub_088e550(Unk_NavMesh* self, U32 iLink)
{
    NavMeshLink& link = self->m_links[iLink];
    Unk_NavMesh* pOther = sub_0899fb0(g_1520860, link.m_hMesh.m_id);
    if (!pOther)
        return false;
    const U32 iPre = link.m_iPrePoly;
    if (iPre == kNoPoly) {
        sub_088e950("NavMesh::LoginLink: link attachment failed because %s has no pre-link polygon "
                    "(poly that is adjacent to the link poly)\n", self->m_name);
        return false;
    }
    const U32 iDest = link.m_iPoly;
    if (iDest == kNoPoly) {
        sub_088e950("NavMesh::LoginLink: link attachment failed because %s has no pre-link polygon "
                    "(poly that is adjacent to the link poly)\n", pOther->m_name);
        return false;
    }
    Unk_NavPoly* pPolys = self->m_pPolys;
    const Unk_NavPoly* pDest = GetPoly(pOther, iDest);
    if (pDest->m_numAdjacent != 4) {
        sub_088e950("NavMesh::LoginLink: link attachment failed because the destination polygon in %s is not a quad\n",
                    pOther->m_name);
        return false;
    }
    Unk_NavPoly* pPre = &pPolys[iPre];

    Unk_Vec4 corners[4];
    float distSqr[4];
    const __m128 v0 = Vertex(pPre, 0);
    float best = kLinkMatchDistSqr;
    U32 iBest = 4;
    bool found = false;
    for (U32 k = 0; k < 4; k++) {
        corners[k] = _mm_sub_ps(_mm_add_ps(pOther->m_50.m, Vertex(pDest, k)), self->m_50.m);
        distSqr[k] = DistSqr(v0, corners[k].m);
        if (distSqr[k] < best) {
            best = distSqr[k];
            iBest = k;
            found = true;
        }
    }
    if (found) {
        if (DistSqr(corners[(iBest + 1) & 3].m, Vertex(pPre, 1)) < kLinkMatchDistSqr) {
            StoreXyz(pPre->m_verts[2], corners[(iBest + 2) & 3].m);
            StoreXyz(pPre->m_verts[3], corners[(iBest + 3) & 3].m);
            return true;
        }
    }

    float closest = 3.40282347e+38f;
    for (U32 k = 0; k < 4; k++)
        closest = closest < distSqr[k] ? closest : distSqr[k];
    char* name0 = (char*)__builtin_alloca(0x101);
    char* name1 = (char*)__builtin_alloca(0x101);
    strncpy(name0, self->m_name, 0x100);
    strncpy(name1, pOther->m_name, 0x100);
    sub_088e950("NavMesh::LoginLink: link attachment between nav meshes\n  %s and\n  %s\n"
                "failed because the vertices of the link edges are not a close enough match.\n"
                "Closest distance found was %f\n", name0, name1, (double)sqrtf(closest));
    return false;
}

// @func 0x0088e950
// "Nav: " message on channel 6, then the same text to the TTY (same code as sub_089a230).
void sub_088e950(const char* fmt, ...)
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

// @func 0x0088ea50
// INFERRED: detach link iLink.  Every link of the other mesh with the same id gets its path
// nodes rerouted back (link poly -> other mesh removed, link poly -> own pre-link poly added,
// on both sides) when all four poly indices are in range, and both handles are cleared.
void sub_088ea50(Unk_NavMesh* self, U32 iLink)
{
    NavMeshLink& link = self->m_links[iLink];
    Unk_NavMesh* pOther = sub_0899fb0(g_1520860, link.m_hMesh.m_id);
    if (!pOther)
        return;
    const U32 numPolys = self->m_numPolys;
    const U32 otherNumPolys = pOther->m_numPolys;
    for (U32 j = 0; j < pOther->m_linkCount; j++) {
        NavMeshLink& other = pOther->m_links[j];
        if (link.m_linkId != other.m_linkId)
            continue;
        if (link.m_iLinkPoly < numPolys && link.m_iPrePoly < numPolys &&
            other.m_iLinkPoly < otherNumPolys && other.m_iPrePoly < otherNumPolys) {
            Unk_NavPoly* pA = GetPoly(self, link.m_iLinkPoly);
            Unk_NavPoly* pB = GetPoly(self, link.m_iPrePoly);
            Unk_NavPoly* pC = GetPoly(pOther, other.m_iLinkPoly);
            Unk_NavPoly* pD = GetPoly(pOther, other.m_iPrePoly);
            const I8 edgeA = sub_088eeb0(pA, pB);
            const I8 edgeC = sub_088eeb0(pC, pD);
            g_NavPathNodeMgr.sub_08aae50(pA->m_iPathNode, pC->m_iPathNode);
            g_NavPathNodeMgr.sub_08aadf0(pA->m_iPathNode, pB->m_iPathNode, edgeA, 0);
            g_NavPathNodeMgr.sub_08aae50(pC->m_iPathNode, pA->m_iPathNode);
            g_NavPathNodeMgr.sub_08aadf0(pC->m_iPathNode, pD->m_iPathNode, edgeC, 0);
        }
        Unk_NavMeshHandle h;
        sub_08990b0(&h, NULL);
        link.m_hMesh = h;
        Unk_NavMeshHandle h2;
        sub_08990b0(&h2, NULL);
        other.m_hMesh = h2;
    }
}

// @func 0x0088eeb0
// INFERRED: index of the edge of pPoly that leads to pOther, -1 if none.  In the same mesh it
// is the adjacency slot holding pOther's index; across meshes, the adjacent link poly (flag
// 0x20) whose mesh link points at pOther's index.
I8 sub_088eeb0(const Unk_NavPoly* pPoly, const Unk_NavPoly* pOther)
{
    const U32 n = pPoly->m_numAdjacent;
    Unk_NavMeshHandle h;
    h.m_id = pPoly->m_meshId;
    const Unk_NavMesh* pMesh = sub_08990d0(&h);
    h.m_id = pOther->m_meshId;
    if (pMesh == sub_08990d0(&h)) {
        for (U32 i = 0; i < n; i++) {
            if (pPoly->m_adjacent[i] == pOther->m_iPoly)
                return (I8)i;
        }
        return -1;
    }
    h.m_id = pPoly->m_meshId;
    pMesh = sub_08990d0(&h);
    for (U32 i = 0; i < n; i++) {
        const U32 iAdj = pPoly->m_adjacent[i];
        if (iAdj == kNoPoly)
            continue;
        const Unk_NavPoly* pAdj = GetPoly(pMesh, iAdj);
        if (!(pAdj->m_flags61 & 0x20))
            continue;
        if (GetLink(pMesh, pAdj->m_iLink)->m_iPoly == pOther->m_iPoly)
            return (I8)i;
    }
    return -1;
}

// @func 0x0088f050
// INFERRED: NavMesh::Login ('Login' assert function, 'NavMesh::Login' messages).  See the file
// header.  The level name id (+0x30), the level space offset and the XZ area class (+0x10e) are
// set before the mesh is registered; everything else runs only when the manager accepts it.
void sub_088f050(Unk_NavMesh* self, Level* pLevel)
{
    if (strcmp("t1ps4", GameName()) == 0) {
        RECON_ASSERTF(self->m_numPolys < 256, "m_polyCount < 256", NAV_MESH_LOGIN_FILE, "Login", 0x11c,
                      "NavMesh '%s' has more than 255 polys (%d), which we can't support for T1PS4!",
                      self->m_name, self->m_numPolys);
    }
    RECON_ASSERTF(self->m_versionId == 4, "kVersionId == m_versionId", NAV_MESH_LOGIN_FILE, "Login", 0x11f,
                  "Logged in NavMesh version mismatch: got '%d', expected '%d'", self->m_versionId, 4);

    self->m_id.m_index = 0;
    self->m_id.m_iPoly = 0;
    self->m_id.m_unique = 0;
    self->m_levelNameId = pLevel->m_nameId;
    self->m_50 = _mm_add_ps(LevelSpacePos(pLevel).m, self->m_50.m);
    const Unk_Vec4 area = sub_0884fd0(self);
    self->field_10e = (Lane0(area.m) <= 6.5f) ? 1 : 0xffff;
    self->field_10c = 0;

    Unk_NavMeshMgr* pMgr = g_1520860;
    volatile int64_t* pLock = NavMeshMgrRwWord(pMgr);
    WriteLock(pLock);
    if (sub_0899fe0(pMgr, self)) {
        for (U32 i = 0; i < self->m_numPolys; i++) {
            Unk_NavPoly* pPoly = &self->m_pPolys[i];
            Unk_NavMeshHandle h;
            sub_08990b0(&h, self);
            pPoly->m_meshId = h.m_id;
        }
        const bool nodesOk = g_NavPathNodeMgr.sub_08aaec0(self);
        self->m_pathNodesOk = nodesOk;
        if (!nodesOk)
            sub_088e950("Nav Mesh '%s' failed to register its path nodes (are we out?)\n", self->m_name);

        if (self->m_bindSpawnerId != 0) {
            EntitySpawner* pSpawner = sub_079d520(pLevel, self->m_bindSpawnerId);
            if (pSpawner) {
                bool def = false;
                const Unk_EntityDbValue* v = sub_079ea80(pSpawner->m_pProps, 0x9e7cdc88);
                const bool attach = v ? sub_079eb50(v, &def) : def;
                if (attach) {
                    pSpawner->m_pLoginData = self;
                    self->m_spawnerId = self->m_bindSpawnerId;
                    self->m_bindSpawnerId = 0;
                    if (GameOption(0x2e93)) {
                        const Locator loc = sub_07968d0(pSpawner);
                        const __m128 p = _mm_add_ps(MakePoint(self->m_70[0], self->m_70[1], self->m_70[2]),
                                                    loc.m_pos.m);
                        self->m_50 = _mm_add_ps(p, LevelSpacePos(pLevel).m);
                        self->m_70[2] = 0.0f;
                        self->m_70[0] = 0.0f;
                        self->m_70[1] = 0.0f;
                    }
                    ChangeNavMeshBindSpawner(pMgr, self, self->m_bindSpawnerId);
                    sub_089a330(pMgr, self);
                } else {
                    Unk_NavMeshLoginChunk* pChunk = new Unk_NavMeshLoginChunk(self);
                    AddLoginChunk(pSpawner, (Unk_LoginChunk*)pChunk);
                    const Locator parked(MakePoint(0.0f, 10000.0f, 0.0f), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
                    sub_0884260(self, &parked);
                    const Unk_Vec4 zero = _mm_setzero_ps();
                    sub_089dad0(self, zero);
                }
            }
        }

        // Join the links with the links of the meshes already logged in.
        Unk_NavMesh* meshes[0x400];
        const U32 numMeshes = sub_089b320(g_1520860, meshes, 0x400);
        for (U32 iLink = 0; iLink < self->m_linkCount; iLink++) {
            NavMeshLink& link = self->m_links[iLink];
            Unk_NavMesh* pMatch = NULL;
            U32 iMatch = 0;
            NavMeshLink* pMatchLink = NULL;
            for (U32 m = 0; m < numMeshes; m++) {
                Unk_NavMesh* pOther = meshes[m];
                if (pOther == self)
                    continue;
                for (U32 j = 0; j < pOther->m_linkCount; j++) {
                    NavMeshLink& other = pOther->m_links[j];
                    if (link.m_linkId != other.m_linkId)
                        continue;
                    if (pMatch) {
                        // The link-id string is "" in this build (string ids are not resolved).
                        sub_088e950("NavMesh::Login: logging in %s (level %s),\n", self->m_name, pLevel->m_name);
                        sub_088e950("  while matching link table entry-%d (link-id %s) found too many matches:\n",
                                    iLink, "");
                        sub_088e950("    match1: %s link entry %d\n", pMatch->m_name, iMatch);
                        sub_088e950("    match2: %s link entry %d\n", pOther->m_name, j);
                        sub_088e950("This indicates an error in nav mesh layout.\n");
                        if (link.m_iPrePoly != kNoPoly)
                            self->m_pPolys[link.m_iPrePoly].m_flags61 |= 0x80;
                    }
                    if (!sub_0899fb0(g_1520860, other.m_hMesh.m_id)) {
                        pMatch = pOther;
                        iMatch = j;
                        pMatchLink = &other;
                    }
                }
            }
            if (!pMatch)
                continue;

            Unk_NavMeshHandle h;
            sub_08990b0(&h, pMatch);
            link.m_hMesh = h;
            Unk_NavMeshHandle h2;
            sub_08990b0(&h2, self);
            pMatchLink->m_hMesh = h2;
            link.m_iOtherPrePoly = pMatchLink->m_iPrePoly;
            link.m_iPoly = pMatchLink->m_iLinkPoly;
            pMatchLink->m_iOtherPrePoly = link.m_iPrePoly;
            pMatchLink->m_iPoly = link.m_iLinkPoly;
            const bool ok0 = sub_088e550(self, iLink);
            const bool ok1 = sub_088e550(pMatch, iMatch);
            if (ok0 && ok1) {
                Unk_NavPoly* pA = GetPoly(self, link.m_iLinkPoly);
                Unk_NavPoly* pB = GetPoly(self, link.m_iPrePoly);
                Unk_NavPoly* pC = GetPoly(pMatch, pMatchLink->m_iLinkPoly);
                Unk_NavPoly* pD = GetPoly(pMatch, pMatchLink->m_iPrePoly);
                const I8 edgeA = sub_088eeb0(pA, pC);
                const I8 edgeC = sub_088eeb0(pC, pA);
                g_NavPathNodeMgr.sub_08aae50(pA->m_iPathNode, pB->m_iPathNode);
                g_NavPathNodeMgr.sub_08aadf0(pA->m_iPathNode, pC->m_iPathNode, edgeA, 0);
                g_NavPathNodeMgr.sub_08aae50(pC->m_iPathNode, pD->m_iPathNode);
                g_NavPathNodeMgr.sub_08aadf0(pC->m_iPathNode, pA->m_iPathNode, edgeC, 0);
            } else {
                sub_088e950("NavMesh::Login: logging in %s (level %s)\n", self->m_name, pLevel->m_name);
                sub_088e950("  link table entry-%d (link-id %s) is bad\n", iLink, "");
                if (link.m_iPrePoly != kNoPoly)
                    self->m_pPolys[link.m_iPrePoly].m_flags61 |= 0x80;
                sub_088ea50(self, iLink);
            }
        }

        sub_0896960(&g_167b580);
        self->m_pNavGrid = NULL;
        if (GameOption(0x2e92)) {
            Unk_NavGrid* pGrid = new Unk_NavGrid;
            self->m_pNavGrid = pGrid;
            pGrid->Init((const Unk_NavGridLevel*)self);
        }
        StringToStringId(self->m_name, true);   // result unused [V 0x88faa0]
        if (sub_084bc10()) {
            self->m_pSearchMapGrid = NULL;
        } else {
            Unk_SearchMapGrid* pSearchGrid = new Unk_SearchMapGrid;
            self->m_pSearchMapGrid = pSearchGrid;
            sub_0852a50(pSearchGrid, self, 0, 0);
        }
    }
    WriteUnlock(pLock);
}

// @func 0x0088fbd0
// INFERRED: NavMesh logout (callers LogoutNavMesh, sub_089af10).  pLevel is not read.
void sub_088fbd0(Unk_NavMesh* self, Level* pLevel)
{
    (void)pLevel;
    volatile int64_t* pLock = NavMeshMgrRwWord(g_1520860);
    WriteLock(pLock);
    self->m_disabled = 0;
    for (U32 i = 0; i < self->m_linkCount; i++)
        sub_088ea50(self, i);
    sub_08aa9e0();   // the original passes &g_1693eb0; the callee is empty
    const U32 numPolys = self->m_numPolys;
    for (U32 i = 0; i < numPolys; i++) {
        Unk_ActionPack* pAp = self->m_pPolys[i].m_pRegisteredAps;
        while (pAp) {
            Unk_ActionPack* pNext = pAp->m_pNextRegistered;
            pAp->vf_50();
            pAp = pNext;
        }
    }
    sub_08aa9e0();   // as above
    g_NavPathNodeMgr.sub_08ab480(self);
    if (self->m_pNavGrid) {
        delete self->m_pNavGrid;
        self->m_pNavGrid = NULL;
    }
    if (Unk_SearchMapGrid* pSearchGrid = self->m_pSearchMapGrid) {
        sub_0853dd0(pSearchGrid);   // out-of-line destructor body
        operator delete(pSearchGrid);
        self->m_pSearchMapGrid = NULL;
    }
    sub_089a3d0(g_1520860, self);
    WriteUnlock(pLock);
}

// Deleting destructor (vt_14e5e28 slot 1, a tail call to operator delete).
// @func 0x0088fd30 sym=_ZN21Unk_NavMeshLoginChunkD0Ev

// Empty destructor (vt_14e5e28 slot 0).
// @func 0x0088fd20 sym=_ZN21Unk_NavMeshLoginChunkD1Ev
Unk_NavMeshLoginChunk::~Unk_NavMeshLoginChunk()
{
}

// @func 0x0088fd40
// INFERRED: the mesh the chunk carries.
Unk_NavMesh* Unk_NavMeshLoginChunk::vf_10() const
{
    return m_pMesh;
}
