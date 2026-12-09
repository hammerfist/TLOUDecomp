// shared/src/gamelib/gameplay/nav/nav-mesh-handle.cpp (TU 897, 0x8990b0..0x899213, 6 functions).
// Reconstruction by opus55-nav-1.  Path from the assert strings.
//
// Handles that refer to a nav mesh (or to one poly of it) through an 8-byte id instead of a
// pointer, so they stay safe when meshes are logged out.  The id is resolved through the
// nav-mesh manager (pointer g_1520860, TU 900 nav-mesh-mgr.cpp):
//   sub_089a560(mgr, id)  slot = id & 0xffff (<= 0x3ff), 0x60-byte slots: returns the mesh
//                         pointer (+0x30) when the slot is in use (+0x54) and holds the same
//                         id (+0x48); NULL otherwise.
//   sub_089b200(mgr, id)  the same test as a bool (also requires +0x38 non-NULL).
//
// The id layout (u16, u16, u32) follows from the zeroing stores of the null handle; the u32
// half is the poly index in a poly handle and 0 in a mesh's own id (the poly-handle lookups
// pass only the low dword).  Names with image evidence: NavPolyHandle (assert function
// name).  The class/type names below are placeholders.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"

typedef uint8_t  U8;
typedef uint16_t U16;
typedef uint32_t U32;
typedef uint64_t U64;

#define NAV_MESH_HANDLE_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/nav/nav-mesh-handle.cpp"

// 8-byte nav id. [V layout, roles I]
struct Unk_NavId
{
    U16 m_index;      // +0 manager slot (low 16 bits are the slot index)
    U16 m_unique;     // +2 INFERRED: generation / uniqueness half of the mesh id
    U32 m_iPoly;      // +4 poly index (0 in a mesh's own id)
};

// Nav mesh (partial). [V offsets]
struct Unk_NavMesh
{
    U8        pad_00[0x38];
    Unk_NavId m_id;          // +0x38
    U8        pad_40[0x08];
    U8*       m_pPolys;      // +0x48 polys, 0x80 bytes each
    U8        pad_50[0x2c];
    U16       m_numPolys;    // +0x7c
};

// Nav poly (partial, 0x80 bytes). [V offsets]
struct Unk_NavPoly
{
    U32       m_iPoly;       // +0x00 own index in the mesh
    U8        pad_04[0x54];
    Unk_NavId m_meshId;      // +0x58 owning mesh id
};

struct Unk_NavMeshMgr;
extern Unk_NavMeshMgr* g_1520860;                                     // nav-mesh manager
Unk_NavMesh* sub_089a560(Unk_NavMeshMgr* pMgr, Unk_NavId id);               // id -> mesh or NULL
bool         sub_089b200(Unk_NavMeshMgr* pMgr, Unk_NavId id);               // id still valid

// Mesh handle: the mesh id. [V]
struct Unk_NavMeshHandle
{
    Unk_NavId m_id;
};

// Poly handle: the mesh id with the poly index in the high half. [V]
struct NavPolyHandle
{
    Unk_NavId m_id;

    NavPolyHandle(const Unk_NavPoly* pPoly);
};

// @func 0x008990b0
// INFERRED: mesh handle constructor from a mesh pointer (NULL gives the null id).
void sub_08990b0(Unk_NavMeshHandle* self, const Unk_NavMesh* pMesh)
{
    if (pMesh) {
        self->m_id = pMesh->m_id;
    } else {
        self->m_id.m_index = 0;
        self->m_id.m_iPoly = 0;
        self->m_id.m_unique = 0;
    }
}

// @func 0x008990d0
// INFERRED: mesh handle -> mesh pointer.
Unk_NavMesh* sub_08990d0(const Unk_NavMeshHandle* self)
{
    return sub_089a560(g_1520860, self->m_id);
}

// @func 0x008990f0
// INFERRED: mesh handle still refers to a logged-in mesh.
bool sub_08990f0(const Unk_NavMeshHandle* self)
{
    return sub_089b200(g_1520860, self->m_id);
}

// @func 0x00899110
// Name: DB 'NavPolyHandle' [string-evidence: assert function name, expression 'pMesh'].
NavPolyHandle::NavPolyHandle(const Unk_NavPoly* pPoly)
{
    if (pPoly) {
        Unk_NavMesh* pMesh = sub_089a560(g_1520860, pPoly->m_meshId);
        RECON_ASSERT(pMesh, "pMesh", NAV_MESH_HANDLE_FILE, "NavPolyHandle", 0x3b);
        m_id = pMesh->m_id;
        m_id.m_iPoly = pPoly->m_iPoly;
    } else {
        m_id.m_index = 0;
        m_id.m_iPoly = 0;
        m_id.m_unique = 0;
    }
}

// The mesh id of a poly handle: the handle's id with the poly index cleared.
static inline Unk_NavId MeshIdOf(const NavPolyHandle* h)
{
    Unk_NavId id = h->m_id;
    id.m_iPoly = 0;
    return id;
}

// @func 0x008991b0
// INFERRED: poly handle -> owning mesh.
Unk_NavMesh* sub_08991b0(const NavPolyHandle* self)
{
    Unk_NavId id = MeshIdOf(self);
    return sub_089a560(g_1520860, id);
}

// @func 0x008991d0
// INFERRED: poly handle -> poly (NULL when the mesh is gone or the index is out of range).
Unk_NavPoly* sub_08991d0(const NavPolyHandle* self)
{
    Unk_NavMesh* pMesh = sub_089a560(g_1520860, MeshIdOf(self));
    if (pMesh && self->m_id.m_iPoly < pMesh->m_numPolys)
        return (Unk_NavPoly*)(pMesh->m_pPolys + (U64)self->m_id.m_iPoly * 0x80);
    return NULL;
}
