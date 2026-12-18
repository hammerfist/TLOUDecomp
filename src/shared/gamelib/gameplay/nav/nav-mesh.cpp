// shared/src/gamelib/gameplay/nav/nav-mesh.cpp (TU 884, 0x883d70..0x8842bd, 12 functions).
// Reconstruction by opus55-nav-1.  Path from the assert strings.
//
// Nav poly / nav mesh members: the list of action packs registered on a poly, poly
// adjacency, the mesh locator, and one path-node flag helper inlined from
// nav-path-node-mgr.h.  Types in unk/nav.h.
//
// Names with image evidence (assert function names): ValidateRegisteredActionPacks,
// RegisterActionPack, IsAdjacentPoly, NavPoly::kNoAdjacent, GetNode, kMaxNodeCount.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/nav.h"
#include "unk/startup.h"    // g_1524a70 (field_48: level manager)

#define NAV_MESH_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/nav/nav-mesh.cpp"
#define NAV_PATH_NODE_MGR_H ".\\gamelib/gameplay/nav/nav-path-node-mgr.h"

static const uint32_t kNoAdjacent = 0xffffffff;   // NavPoly::kNoAdjacent

// ---------------------------------------------------------------------------------------
// Path node manager (nav-path-node-mgr.h / .cpp), g_1693eb0.  Partial. [V]
struct Unk_PathNode            // 0x30 bytes
{
    uint8_t pad_00[0x2f];
    uint8_t m_blocked : 1;     // +0x2f bit 0 [I role]
};
struct Unk_PathNodeMgr
{
    uint32_t       m_numNodes;   // +0x000
    uint8_t        pad_004[0x41c];
    Unk_PathNode*  m_pNodes;     // +0x420

    // Name: GetNode [string-evidence: assert in nav-path-node-mgr.h, 'i < kMaxNodeCount'].
    Unk_PathNode* GetNode(uint32_t i)
    {
        RECON_ASSERT(i < 0x2000, "i < kMaxNodeCount", NAV_PATH_NODE_MGR_H, "GetNode", 0xaa);
        return &m_pNodes[i];
    }
};
extern Unk_PathNodeMgr g_1693eb0;

// Object with a path node (+0x08) and a flag byte (+0x61).  UNRESOLVED: class.
struct Unk_PathNodeOwner
{
    uint8_t  pad_00[8];
    uint16_t m_iPathNode;    // +0x08
    uint8_t  pad_0a[0x57];
    uint8_t  m_61_lo : 4;    // +0x61
    uint8_t  m_blocked : 1;  // +0x61 bit 4 [I role]
};

// @func 0x00883d70
// INFERRED: sets the blocked bit (flags bit 4) and mirrors it into the owner's path node.
// Callers: NdGameObject and ProcessNavBlocker destructors, among others.
void sub_0883d70(Unk_PathNodeOwner* self, bool blocked)
{
    if (self->m_blocked == blocked)
        return;
    self->m_blocked = blocked;
    uint32_t i = self->m_iPathNode;
    if (i < g_1693eb0.m_numNodes) {
        Unk_PathNode* pNode = g_1693eb0.GetNode(i);
        pNode->m_blocked = blocked;
    }
}

// ---------------------------------------------------------------------------------------
// Action packs registered on a poly.

// @func 0x00883e20
// Name: ValidateRegisteredActionPacks [string-evidence: assert function name].
void ValidateRegisteredActionPacks(const Unk_NavPoly* self)
{
    for (const Unk_ActionPack* pAp = self->m_pRegisteredAps; pAp; pAp = pAp->m_pNextRegistered)
        RECON_ASSERT(!sub_08789b0(pAp), "!pAp->IsCorrupted()", NAV_MESH_FILE,
                     "ValidateRegisteredActionPacks", 0x3c);
}

// @func 0x00883eb0
// Name: RegisterActionPack [string-evidence: assert function name].  Appends the pack to
// the list unless it is already there.
void RegisterActionPack(Unk_NavPoly* self, Unk_ActionPack* pActionPack)
{
    RECON_ASSERT(!sub_08789b0(pActionPack), "!pActionPack->IsCorrupted()", NAV_MESH_FILE,
                 "RegisterActionPack", 0x46);
    RECON_ASSERT(sub_08991d0(&pActionPack->m_hRegisteredPoly) == NULL,
                 "pActionPack->GetRegisteredNavPoly() == NULL", NAV_MESH_FILE,
                 "RegisterActionPack", 0x47);
    Unk_ActionPack** ppLink = &self->m_pRegisteredAps;
    for (Unk_ActionPack* pAp = *ppLink; pAp != pActionPack; pAp = *ppLink) {
        if (!pAp) {
            *ppLink = pActionPack;
            return;
        }
        RECON_ASSERT(!sub_08789b0(pAp), "!pAp->IsCorrupted()", NAV_MESH_FILE,
                     "RegisterActionPack", 0x5c);
        ppLink = &pAp->m_pNextRegistered;
    }
}

// @func 0x00883fe0
// INFERRED: unregister: unlinks the pack and clears its poly handle and link; false when
// the pack is not in the list (caller sub_0877b30).
bool sub_0883fe0(Unk_NavPoly* self, Unk_ActionPack* pActionPack)
{
    Unk_ActionPack** ppLink = &self->m_pRegisteredAps;
    for (Unk_ActionPack* pAp = *ppLink; pAp != pActionPack; pAp = *ppLink) {
        ppLink = &pAp->m_pNextRegistered;
        if (!pAp)
            return false;
    }
    *ppLink = pActionPack->m_pNextRegistered;
    // handle and link cleared together (one 16-byte store)
    __builtin_memset(&pActionPack->m_hRegisteredPoly, 0, sizeof(NavPolyHandle) + sizeof(Unk_ActionPack*));
    return true;
}

static inline void Unk_RelocateAp(Unk_ActionPack*& p, ptrdiff_t delta, uintptr_t lo, uintptr_t hi)
{
    char* q = (char*)p;
    if (q < (char*)hi && q >= (char*)lo && q)
        p = (Unk_ActionPack*)(q + delta);
}

// @func 0x00884020
// INFERRED: relocates the link that points at pActionPack.
void sub_0884020(Unk_NavPoly* self, Unk_ActionPack* pActionPack, ptrdiff_t delta, uintptr_t lo, uintptr_t hi)
{
    if (self->m_pRegisteredAps == pActionPack) {
        Unk_RelocateAp(self->m_pRegisteredAps, delta, lo, hi);
        return;
    }
    for (Unk_ActionPack* pAp = self->m_pRegisteredAps; pAp; pAp = pAp->m_pNextRegistered) {
        if (pAp->m_pNextRegistered == pActionPack) {
            Unk_RelocateAp(pAp->m_pNextRegistered, delta, lo, hi);
            return;
        }
    }
}

// ---------------------------------------------------------------------------------------
// Adjacency.

// Q14: the adjacent id is read through a by-index accessor; the original keeps the 32-bit index
// and zero-extends it in the loop instead of walking a pointer [V 0x8840e0].
static inline uint32_t AdjacentId(const Unk_NavPoly* self, uint32_t i)
{
    return self->m_adjacent[i];
}

// @func 0x00884080 sym=_Z14IsAdjacentPolyPK11Unk_NavPolyj
// Name: IsAdjacentPoly [string-evidence: assert function name, expression
// 'polyId != NavPoly::kNoAdjacent'].
bool IsAdjacentPoly(const Unk_NavPoly* self, uint32_t polyId)
{
    RECON_ASSERT(polyId != kNoAdjacent, "polyId != NavPoly::kNoAdjacent", NAV_MESH_FILE,
                 "IsAdjacentPoly", 0xa3);
    for (uint32_t i = 0; i < self->m_numAdjacent; i++)
        if (AdjacentId(self, i) == polyId)
            return true;
    return false;
}

// @func 0x00884100 sym=_Z14IsAdjacentPolyPK11Unk_NavPolyS1_
// Name: IsAdjacentPoly [string-evidence: assert function name, expression 'other'].
bool IsAdjacentPoly(const Unk_NavPoly* self, const Unk_NavPoly* other)
{
    RECON_ASSERT(other, "other", NAV_MESH_FILE, "IsAdjacentPoly", 0xb1);
    return IsAdjacentPoly(self, other->m_iPoly);
}

// @func 0x008841c0
// Empty (caller sub_00fc5b0).  UNRESOLVED.
void sub_08841c0()
{
}

// @func 0x008841d0
// Empty.  UNRESOLVED.
void sub_08841d0()
{
}

// ---------------------------------------------------------------------------------------
// Mesh.

// @func 0x008841e0
// INFERRED: asks every action pack registered on any poly to unregister (slot +0x50);
// callers LogoutInGameData, sub_08a15a0.
void sub_08841e0(Unk_NavMesh* self)
{
    for (uint64_t i = 0; i < self->m_numPolys; i++) {
        Unk_ActionPack* const* ppHead = &self->m_pPolys[i].m_pRegisteredAps;
        Unk_ActionPack* pAp = *ppHead;
        while (pAp) {
            pAp->vf_50();
            Unk_ActionPack* pNext = *ppHead;
            if (!pNext)
                break;
            if (pAp == pNext)
                break;
            pAp = pNext;
        }
    }
}

// @func 0x00884260
// INFERRED: sets the mesh locator and tells the manager.
void sub_0884260(Unk_NavMesh* self, const Locator* pLoc)
{
    self->m_locator = *pLoc;
    sub_089a330(g_1520860, self);
}

// Level manager lookup (level-mgr.cpp).
struct Unk_LevelMgr;
class EntitySpawner;
EntitySpawner* sub_07a0730(const Unk_LevelMgr* pMgr, uint32_t id);

// @func 0x00884290
// INFERRED: clears +0x70 of the spawner named by +0x108 (caller: script
// 'remove-nav-mesh-crouch-constraint').
void sub_0884290(const uint8_t* self)
{
    uint32_t id = *(const uint32_t*)(self + 0x108);
    if (!id)
        return;
    EntitySpawner* pSpawner = sub_07a0730(g_1524a70.field_48, id);
    if (pSpawner)
        *(void**)((uint8_t*)pSpawner + 0x70) = NULL;
}
