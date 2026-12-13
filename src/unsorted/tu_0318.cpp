// Reconstruction of TU 318 (0x27caf0..0x27ccdd, 3 functions) by opus-night.
// No source-path string; TU 317 (tu_0317.cpp) and TU 319 have none either and TU 320 is
// t1ps4/src/game/anim/gesture-menu.cpp, so it is a game/anim TU of unknown name.
//
// A two-slot handler object like TU 317's (vtable 0x149b5d8: slot 0 sub_027caf0, slot 1
// sub_027cb00), called with a record and a flag mask.  Slot 0 with bit 0 calls vox.cpp 0x22b60
// on the record's id; slot 1 with bit 0 first detaches the record's mesh from every game object
// (walk of the root tree, sub_027cb60) when +0x34 > 0, then calls vox.cpp 0x22a80; with bit 1 it
// tail-calls havok-data.cpp 0x8f8030 on the proto collection.  The handler class and the record
// have no registration string: placeholders.
//
// Original behaviour kept: sub_027cb60 hands NdGameObject::vf_290 the geometry of LOD 0 of the
// mesh whose LOD j matched, read before NotifyMeshUnloaded, whatever j is.
#include <stddef.h>
#include <stdint.h>

#include "unk/common-audio.h"   // sub_0022a80, sub_0022b60
#include "unk/game-object.h"    // sub_07dbfd0, sub_07e0050, NdGameObject
#include "unk/ndphys.h"         // Unk_HavokProtoCollection, sub_08f8030
#include "unk/process.h"        // g_1769bb0, sub_0a7a750, Process
#include "unk/render.h"         // IDrawControl, Unk_DrawControlMesh, NotifyMeshUnloaded

// Record passed to both slots (only these offsets are read).  [V 0x27caf6, 0x27cb13..0x27cb4f]
struct Unk_027cb00_Arg
{
    Unk_MeshRes*              m_pGeo;    // +0x00 [V] walk data of sub_027cb60
    Unk_HavokProtoCollection* m_pColl;   // +0x08 [V] sub_08f8030
    uint8_t                   pad_10[0x10];
    uint32_t                  m_20;      // +0x20 [V] first argument of the vox.cpp calls
    uint32_t                  pad_24;
    void*                     m_28;      // +0x28 [V] moved into rsi for sub_08f8030, which does not read it
    uint32_t                  pad_30;
    int32_t                   m_34;      // +0x34 [V] > 0: detach the mesh first
};

// File-local overlay of the handler object (vtable 0x149b5d8, 2 slots).  Its data is never read.
class Unk_149b5d8
{
public:
    virtual void vf_00(const Unk_027cb00_Arg* pArg, uint32_t flags);   // sub_027caf0
    virtual void vf_08(const Unk_027cb00_Arg* pArg, uint32_t flags);   // sub_027cb00
};

// @func 0x0027caf0 sym=_ZN11Unk_149b5d85vf_00EPK15Unk_027cb00_Argj
void Unk_149b5d8::vf_00(const Unk_027cb00_Arg* pArg, uint32_t flags)
{
    if (flags & 1)
        sub_0022b60(pArg->m_20, 0);
}

// @func 0x0027cb60
// Walk callback: when a game object's draw control holds the mesh, notify the object (vf_5a0),
// then unload the mesh from every matching LOD; always continue.
static bool sub_027cb60(Process* pProcess, void* pData)
{
    Unk_MeshRes* pGeo = (Unk_MeshRes*)pData;
    NdGameObject* pObj = sub_07dbfd0(pProcess);
    if (pObj == NULL)
        return true;
    IDrawControl* pDc = (IDrawControl*)sub_07e0050((Process*)pObj);
    if (pDc == NULL || pDc->m_numMeshes == 0)
        return true;

    bool found = false;
    for (uint64_t i = 0; i < pDc->m_numMeshes; i++)
    {
        const Unk_DrawControlMesh& mesh = pDc->m_pMeshes[i];
        for (uint64_t j = 0; j < mesh.m_availableLods; j++)
            if (mesh.m_lods[j].m_pGeo == pGeo)
                found = true;
    }
    if (found)
        pObj->vf_5a0();

    for (uint32_t i = 0; i < pDc->m_numMeshes; i++)
    {
        Unk_DrawControlMesh& mesh = pDc->m_pMeshes[i];
        for (uint32_t j = 0; j < mesh.m_availableLods; j++)
        {
            if (mesh.m_lods[j].m_pGeo == pGeo)
            {
                Unk_MeshRes* pLod0 = mesh.m_lods[0].m_pGeo;
                NotifyMeshUnloaded(pDc, pGeo);
                pObj->vf_290(pLod0);
            }
        }
    }
    return true;
}

// @func 0x0027cb00 sym=_ZN11Unk_149b5d85vf_08EPK15Unk_027cb00_Argj
// The original also moves m_28 into rsi for the sub_08f8030 tail call; sub_08f8030 reads only
// rdi, so its project prototype has one parameter.  UNRESOLVED: what m_28 is.
void Unk_149b5d8::vf_08(const Unk_027cb00_Arg* pArg, uint32_t flags)
{
    if (flags & 1)
    {
        if (pArg->m_34 > 0)
            sub_0a7a750(&g_1769bb0, g_1769bb0.field_a0, sub_027cb60, pArg->m_pGeo);
        sub_0022a80(pArg->m_20, 0);
    }
    if (flags & 2)
        sub_08f8030(pArg->m_pColl);
}
