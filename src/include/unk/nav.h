// Nav mesh types shared by the reconstructed shared/src/gamelib/gameplay/nav TUs
// (nav-mesh-handle.cpp TU 897, nav-mesh.cpp TU 884).  Provisional: offsets [V], roles [I]
// unless noted.  Type names are placeholders except where noted.
#pragma once

#include <stddef.h>
#include <stdint.h>

#include "unk/bound-frame.h"   // Locator

// 8-byte nav id. [V layout, roles I]
struct Unk_NavId
{
    uint16_t m_index;      // +0 manager slot (low 16 bits are the slot index)
    uint16_t m_unique;     // +2 INFERRED: generation / uniqueness half of the mesh id
    uint32_t m_iPoly;      // +4 poly index (0 in a mesh's own id)
};

// Mesh handle: the mesh id. [V]
struct Unk_NavMeshHandle
{
    Unk_NavId m_id;
};

struct Unk_NavPoly;

// Poly handle: the mesh id with the poly index in the high half.  Name NavPolyHandle from
// an assert function name [string-evidence].
struct NavPolyHandle
{
    Unk_NavId m_id;

    NavPolyHandle(const Unk_NavPoly* pPoly);          // 0x899110
};
Unk_NavPoly* sub_08991d0(const NavPolyHandle* self);  // handle -> poly or NULL

// Action pack (action-pack.cpp), partial.  Registered action packs of a poly form a list
// through m_pNextRegistered ('pActionPack->GetRegisteredNavPoly()' assert text).
class Unk_ActionPack
{
public:
    virtual void vf_00(); virtual void vf_08(); virtual void vf_10(); virtual void vf_18();
    virtual void vf_20(); virtual void vf_28(); virtual void vf_30(); virtual void vf_38();
    virtual void vf_40(); virtual void vf_48();
    virtual void vf_50();                         // +0x50 INFERRED: unregister from its poly

    uint8_t         pad_08[0x88];
    NavPolyHandle   m_hRegisteredPoly;            // +0x90
    Unk_ActionPack* m_pNextRegistered;            // +0x98
};
bool sub_08789b0(const Unk_ActionPack* pAp);      // IsCorrupted ('!pAp->IsCorrupted()')

// Nav poly (0x80 bytes). [V offsets]  Name NavPoly from assert text 'NavPoly::kNoAdjacent'.
struct Unk_NavPoly
{
    uint32_t        m_iPoly;            // +0x00 own index in the mesh
    uint8_t         pad_04[0x08];
    uint32_t        m_adjacent[0x11];   // +0x0c adjacent poly ids (count +0x60) [I size]
    Unk_ActionPack* m_pRegisteredAps;   // +0x50 registered action packs
    Unk_NavId       m_meshId;           // +0x58 owning mesh id
    uint8_t         m_numAdjacent;      // +0x60
    uint8_t         pad_61[0x1f];
};

// Nav mesh (partial). [V offsets]
struct Unk_NavMesh
{
    uint8_t      pad_00[0x38];
    Unk_NavId    m_id;          // +0x38
    const char*  m_name;        // +0x40 [V] printed as the mesh name (nav-blocker-mgr.cpp)
    Unk_NavPoly* m_pPolys;      // +0x48 polys, 0x80 bytes each
    uint8_t      pad_50[0x2c];
    uint16_t     m_numPolys;    // +0x7c
    uint8_t      pad_7e[2];
    Locator      m_locator;     // +0x80 INFERRED role
};

// nav-mesh-handle.cpp (TU 897).
void         sub_08990b0(Unk_NavMeshHandle* self, const Unk_NavMesh* pMesh);   // handle from a mesh (NULL: null id)
Unk_NavMesh* sub_08990d0(const Unk_NavMeshHandle* self);                       // handle -> mesh or NULL

struct Unk_NavMeshMgr;
extern Unk_NavMeshMgr* g_1520860;                                     // nav-mesh manager
Unk_NavMesh* sub_089a560(Unk_NavMeshMgr* pMgr, Unk_NavId id);         // id -> mesh or NULL
bool         sub_089b200(Unk_NavMeshMgr* pMgr, Unk_NavId id);         // id still valid
void         sub_089a330(Unk_NavMeshMgr* pMgr, Unk_NavMesh* pMesh);   // INFERRED: mesh moved
