// shared/src/ndlib/anim/mesh-table.cpp (TU 1082, 0x9cb080..0x9cc01f, 24 functions).
// Reconstruction by o55-ndanim-1.  Path from the assert strings.
//
// The mesh table: up to 600 entries (g_17164d0, count g_171fad0) that pair a mesh
// resource and a collision resource logged in from the same package, looked up by the
// mesh name id or by the mesh pointer, plus an intrusive list of listeners (head
// g_171fad8) told about every login and logout.  Types in unk/anim-layer.h.
//
// Names with image evidence: LoginMesh, LoginCollision (assert function names);
// m_numEntries, kMaxNumEntries, pCollision->m_res.m_pItemName, pMeshName (assert texts).
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/ndlib-util.h"   // StringToStringId
#include "unk/ndlib-io.h"     // Unk_Package, sub_0a577b0, g_1754d68
#include "unk/anim-layer.h"   // Unk_MeshTableEntry, Unk_MeshTableListener

#define MESH_TABLE_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/anim/mesh-table.cpp"

static const int32_t kMaxNumEntries = 600;

static_assert(sizeof(Unk_MeshTableEntry) == 0x40, "size");

// @func 0x009cb080 sym=_ZL11sub_09cb080PcmPKcz
// @func 0x009cb140 sym=_ZL11sub_09cb140PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09cb080, sub_09cb140)

// Listener list head (vt_14eacd8); constructed by this TU's static initialiser.
static Unk_MeshTableListener g_171fad8;

// Last entry with this mesh name id.  Unless anyPackage, the entry's package must be
// found and have flag 0x10 set; the package is looked up in both cases.
static inline Unk_MeshTableEntry* MeshTable_Find(uint32_t meshNameId, bool anyPackage)
{
    for (int i = g_171fad0 - 1; i >= 0; i--) {
        if (g_17164d0[i].m_meshNameId == meshNameId) {
            Unk_Package* pPackage = sub_0a577b0(&g_1754d68, g_17164d0[i].m_pPackageName);
            if (anyPackage || (pPackage && (pPackage->field_024 & 0x10)))
                return &g_17164d0[i];
        }
    }
    return NULL;
}

// Last entry holding this mesh.
static inline Unk_MeshTableEntry* MeshTable_FindByMesh(const Unk_MeshRes* pMesh)
{
    for (int i = g_171fad0 - 1; i >= 0; i--) {
        if (g_17164d0[i].m_pMesh == pMesh)
            return &g_17164d0[i];
    }
    return NULL;
}

// @func 0x009cb260
void sub_09cb260()
{
    g_171fad8.m_pNext = &g_171fad8;
    g_171fad8.m_pPrev = &g_171fad8;
}

// @func 0x009cb280
// Inserts the listener after the head.
void sub_09cb280(Unk_MeshTableListener* pListener)
{
    pListener->m_pNext = pListener;   // INFERRED: overwritten at once; kept as compiled
    pListener->m_pNext = g_171fad8.m_pNext;
    pListener->m_pPrev = &g_171fad8;
    pListener->m_pNext->m_pPrev = pListener;
    pListener->m_pPrev->m_pNext = pListener;
}

// @func 0x009cb2b0
void sub_09cb2b0(Unk_MeshTableListener* pListener)
{
    Unk_MeshTableListener* pNext = pListener->m_pNext;
    pNext->m_pPrev = pListener->m_pPrev;
    pListener->m_pPrev->m_pNext = pNext;
    pListener->m_pNext = NULL;
    pListener->m_pPrev = NULL;
}

// @func 0x009cb2d0
Unk_MeshTableEntry* sub_09cb2d0(uint32_t meshNameId, bool anyPackage)
{
    return MeshTable_Find(meshNameId, anyPackage);
}

// @func 0x009cb3d0
Unk_MeshTableEntry* sub_09cb3d0(const Unk_MeshRes* pMesh)
{
    return MeshTable_FindByMesh(pMesh);
}

// @func 0x009cb420
Unk_MeshRes* sub_09cb420(uint32_t meshNameId)
{
    Unk_MeshTableEntry* pEntry = MeshTable_Find(meshNameId, false);
    return pEntry ? pEntry->m_pMesh : NULL;
}

// @func 0x009cb4d0
Unk_CollisionRes* sub_09cb4d0(uint32_t meshNameId)
{
    Unk_MeshTableEntry* pEntry = MeshTable_Find(meshNameId, false);
    return pEntry ? pEntry->m_pCollision : NULL;
}

// @func 0x009cb590
void* sub_09cb590(const Unk_MeshRes* pMesh)
{
    Unk_MeshTableEntry* pEntry = MeshTable_FindByMesh(pMesh);
    return pEntry ? pEntry->m_pMeshData : NULL;
}

// @func 0x009cb5f0
const char* sub_09cb5f0(uint32_t meshNameId)
{
    Unk_MeshTableEntry* pEntry = MeshTable_Find(meshNameId, false);
    return pEntry ? pEntry->m_pMeshName : NULL;
}

// @func 0x009cb6b0
const char* sub_09cb6b0(uint32_t meshNameId)
{
    Unk_MeshTableEntry* pEntry = MeshTable_Find(meshNameId, false);
    return pEntry ? pEntry->m_pPackageName : NULL;
}

// @func 0x009cb760
void sub_09cb760(const Unk_MeshRes* pMesh)
{
    Unk_MeshTableEntry* pEntry = MeshTable_FindByMesh(pMesh);
    if (pEntry)
        pEntry->m_refCount++;
}

// @func 0x009cb7b0
void sub_09cb7b0(const Unk_MeshRes* pMesh)
{
    Unk_MeshTableEntry* pEntry = MeshTable_FindByMesh(pMesh);
    if (pEntry)
        pEntry->m_refCount--;
}

// @func 0x009cb800
// Adds (or reuses, when an entry of the same name and package exists) the entry for a
// mesh and tells every listener (kind 1).  An item named "geo" takes the package name.
void LoginMesh(Unk_MeshRes* pMesh, void* pMeshData, const char* pPackageName)
{
    const char* pMeshName = pMesh->m_res.m_pItemName;
    if (strcmp(pMeshName, "geo") == 0)
        pMeshName = pPackageName;
    uint32_t meshNameId = StringToStringId(pMeshName, true);
    uint32_t packageId = StringToStringId(pPackageName, true);

    Unk_MeshTableEntry* pEntry = MeshTable_Find(meshNameId, true);
    if (!pEntry || pEntry->m_packageId != packageId) {
        RECON_ASSERT(g_171fad0 < kMaxNumEntries, "m_numEntries < kMaxNumEntries",
                     MESH_TABLE_FILE, "LoginMesh", 0xb4);
        pEntry = &g_17164d0[g_171fad0++];
        pEntry->m_pCollision = NULL;
        pEntry->m_pMeshName = pMeshName;
        pEntry->m_meshNameId = meshNameId;
        pEntry->m_pPackageName = pPackageName;
        pEntry->m_packageId = packageId;
        pEntry->m_refCount = 0;
    }
    pEntry->m_pMesh = pMesh;
    pEntry->m_pMeshData = pMeshData;

    for (Unk_MeshTableListener* p = g_171fad8.m_pNext; p != &g_171fad8; p = p->m_pNext)
        p->OnLogin(pEntry, 1);
}

// @func 0x009cb9a0
// Logs a mesh out of every entry of this package: listeners are told (kind 1); an entry
// that still has collision keeps it, otherwise the last entry is moved into its slot.
void sub_09cb9a0(Unk_MeshRes* pMesh, const char* pPackageName)
{
    uint32_t packageId = StringToStringId(pPackageName, true);
    for (int i = 0; i < g_171fad0; i++) {
        Unk_MeshTableEntry* pEntry = &g_17164d0[i];
        if (pEntry->m_pMesh != pMesh || pEntry->m_packageId != packageId)
            continue;
        for (Unk_MeshTableListener* p = g_171fad8.m_pNext; p != &g_171fad8; p = p->m_pNext)
            p->OnLogout(pEntry, 1);
        if (g_17164d0[i].m_pCollision) {
            pEntry->m_pMesh = NULL;
            g_17164d0[i].m_pMeshData = NULL;
        } else {
            g_171fad0--;
            const Unk_MeshTableEntry& last = g_17164d0[g_171fad0];
            pEntry->m_pMesh = last.m_pMesh;
            pEntry->m_pCollision = last.m_pCollision;
            pEntry->m_pMeshData = last.m_pMeshData;
            pEntry->m_pMeshName = last.m_pMeshName;
            pEntry->m_meshNameId = last.m_meshNameId;
            pEntry->m_pPackageName = last.m_pPackageName;
            pEntry->m_packageId = last.m_packageId;
            pEntry->m_38 = last.m_38;
            pEntry->m_refCount = last.m_refCount;
            i--;
        }
    }
}

// @func 0x009cbae0
// Collision items are named "mesh.collision.<mesh>" or "collision.<mesh>"; the entry is
// found or added by the mesh name, then listeners are told (kind 2).
void LoginCollision(Unk_CollisionRes* pCollision, const char* pPackageName)
{
    const char* pMeshName;
    if (strncmp(pCollision->m_res.m_pItemName, "mesh.collision.", 15) == 0) {
        pMeshName = pCollision->m_res.m_pItemName + 15;
    } else {
        RECON_ASSERTF(strncmp(pCollision->m_res.m_pItemName, "collision.", 10) == 0,
                      "strncmp(pCollision->m_res.m_pItemName, \"collision.\", 10) == 0",
                      MESH_TABLE_FILE, "LoginCollision", 0x110,
                      "Collision data in %s seems out of date. Please ba force it", pPackageName);
        pMeshName = pCollision->m_res.m_pItemName + 10;
    }
    RECON_ASSERT(pMeshName[0] != 0, "pMeshName[0] != 0", MESH_TABLE_FILE, "LoginCollision", 0x113);

    uint32_t meshNameId = StringToStringId(pMeshName, true);
    uint32_t packageId = StringToStringId(pPackageName, true);

    Unk_MeshTableEntry* pEntry = MeshTable_Find(meshNameId, true);
    if (!pEntry || pEntry->m_packageId != packageId) {
        RECON_ASSERT(g_171fad0 < kMaxNumEntries, "m_numEntries < kMaxNumEntries",
                     MESH_TABLE_FILE, "LoginCollision", 0x12d);
        pEntry = &g_17164d0[g_171fad0++];
        pEntry->m_pMesh = NULL;
        pEntry->m_pMeshData = NULL;
        pEntry->m_pMeshName = pMeshName;
        pEntry->m_meshNameId = meshNameId;
        pEntry->m_pPackageName = pPackageName;
        pEntry->m_packageId = packageId;
        pEntry->m_refCount = 0;
    }
    pEntry->m_pCollision = pCollision;

    for (Unk_MeshTableListener* p = g_171fad8.m_pNext; p != &g_171fad8; p = p->m_pNext)
        p->OnLogin(pEntry, 2);
}

// @func 0x009cbd50
// Collision counterpart of sub_09cb9a0 (kind 2; an entry that still has a mesh keeps it).
void sub_09cbd50(Unk_CollisionRes* pCollision, const char* pPackageName)
{
    uint32_t packageId = StringToStringId(pPackageName, true);
    for (int i = 0; i < g_171fad0; i++) {
        Unk_MeshTableEntry* pEntry = &g_17164d0[i];
        if (pEntry->m_pCollision != pCollision || pEntry->m_packageId != packageId)
            continue;
        for (Unk_MeshTableListener* p = g_171fad8.m_pNext; p != &g_171fad8; p = p->m_pNext)
            p->OnLogout(pEntry, 2);
        if (pEntry->m_pMesh) {
            g_17164d0[i].m_pCollision = NULL;
        } else {
            g_171fad0--;
            const Unk_MeshTableEntry& last = g_17164d0[g_171fad0];
            pEntry->m_pMesh = last.m_pMesh;
            pEntry->m_pCollision = last.m_pCollision;
            pEntry->m_pMeshData = last.m_pMeshData;
            pEntry->m_pMeshName = last.m_pMeshName;
            pEntry->m_meshNameId = last.m_meshNameId;
            pEntry->m_pPackageName = last.m_pPackageName;
            pEntry->m_packageId = last.m_packageId;
            pEntry->m_38 = last.m_38;
            pEntry->m_refCount = last.m_refCount;
            i--;
        }
    }
}

// @func 0x009cbea0
// Sum of the reference counts of the package's entries.
int32_t sub_09cbea0(uint32_t packageId)
{
    int32_t total = 0;
    for (int i = g_171fad0 - 1; i >= 0; i--) {
        if (g_17164d0[i].m_packageId == packageId)
            total += g_17164d0[i].m_refCount;
    }
    return total;
}

// @func 0x009cbf00
// Empty function (no callers or references).  UNRESOLVED role.
void sub_09cbf00()
{
}

// @func 0x009cbf10
// Tells every listener about each entry of the package (kind 3 with collision, else 1).
void sub_09cbf10(uint32_t packageId)
{
    for (int64_t i = 0; i < g_171fad0; i++) {
        if (g_17164d0[i].m_packageId != packageId)
            continue;
        uint32_t kind = g_17164d0[i].m_pCollision ? 3 : 1;
        for (Unk_MeshTableListener* p = g_171fad8.m_pNext; p != &g_171fad8; p = p->m_pNext)
            p->OnLogout(&g_17164d0[i], kind);
    }
}

// @func 0x009cbfe0
void Unk_MeshTableListener::OnLogin(Unk_MeshTableEntry* pEntry, uint32_t kind)
{
}

// @func 0x009cbff0
void Unk_MeshTableListener::OnLogout(Unk_MeshTableEntry* pEntry, uint32_t kind)
{
}

// UNRESOLVED: the original constructs g_171fad8 in a dynamic static initialiser
// (0x9cc000: vtable vt_14eacd8, NULL links).  Clang folds the inline constructor into
// constant initialisation, so that function is not reproduced here.
// Explicit form of the listener sentinel's dynamic initialiser.
inline void* operator new(size_t,void* p) noexcept { return p; }

// @func 0x009cc000
void sub_09cc000() { new (&g_171fad8) Unk_MeshTableListener(); }
