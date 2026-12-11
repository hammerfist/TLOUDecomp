// shared/src/ndlib/render/draw-control.cpp (TU 1266, 0xacd580..0xad24eb, 68 functions).
// Reconstruction by render-7.  Path from the assert strings (unique-cpp-path-string).
//
// The draw control of a game object (IDrawControl [N], layout in unk/render.h): an array of
// meshes, each with up to 16 LODs (foreground instance, freed instance kept for relinking,
// mesh-table geometry, mesh id), per-view visibility bits, the ambient-occluder lists of the
// object and the mesh ambient-occluder infos attached to it.
//
// Visibility: an instance's view bits (sub_0afb770(inst)->m_visMask) are the AND of the mesh's
// bits (+0x206), the control's bits (+0x24) and the bits inherited from another control (+0x25).
// "Main view" disabling sets instance flag 0x40; hiding the whole control also clears the
// instances' listen-mode visibility (SetInstanceVisibility).
//
// Not reconstructed (released): AddMesh 0xacda60 (2.9 KB) and its wrapper 0xacda50 (argument
// list depends on AddMesh), AttachMeshAmbientOccluders 0xad1360, 0xad1a40, 0xad1d30.
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/startup.h"      // Unk_AllocContext, PushAllocator, PopAllocator, sub_0c84610, sub_0c84a70, g_1524a70
#include "unk/anim-layer.h"   // Unk_AnimData, Unk_MeshRes, sub_09cb* (mesh table)
#include "unk/foreground.h"   // Unk_FgInstance, Unk_FgDrawMgr, g_17a8d00
#include "unk/level.h"        // g_181a770
#include "unk/render.h"

#define DRAW_CONTROL_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/draw-control.cpp"

// @func 0x00acd580 sym=_ZL11sub_0acd580PcmPKcz
// @func 0x00acd640 sym=_ZL11sub_0acd640PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0acd580, sub_0acd640)

// ---------------------------------------------------------------------------
// Raw fields of other TUs' objects (Unk_FgInstance is an opaque 0x3f0-byte block in
// unk/foreground.h; Unk_MeshRes declares only its name; Unk_GoAmbientOccluders is file-local
// to nd-game-object.cpp).  Offsets [V] at the addresses given.
// ---------------------------------------------------------------------------
static inline uint32_t& InstFlags(Unk_FgInstance* p)      { return *(uint32_t*)(p->m_bytes + 0x198); }  // [V 0xacec23]
static inline uint8_t&  InstByteDc(Unk_FgInstance* p)     { return p->m_bytes[0xdc]; }                    // [V 0xad244f]
static inline uint8_t&  InstByteDd(Unk_FgInstance* p)     { return p->m_bytes[0xdd]; }                    // [V 0xacec2a]
static inline uint32_t& InstWord04(Unk_FgInstance* p)     { return *(uint32_t*)(p->m_bytes + 0x4); }    // [V 0xad2448]
static inline uint64_t& InstQword3d0(Unk_FgInstance* p)   { return *(uint64_t*)(p->m_bytes + 0x3d0); }  // [V 0xacefe7]

// Instance sub-elements (0x390 bytes, array at +0x2f8, count at +0x2f0) [V 0xacecc6..0xaced06]:
// true when the instance has bit 0/1 of +0x268 set and one element has bit 0/1 of +0x240 set.
static inline bool InstHasFlaggedElement(Unk_FgInstance* p)
{
    if (p->m_bytes[0x268] & 3) {
        int64_t n = *(int32_t*)(p->m_bytes + 0x2f0);
        uint8_t* pElem = *(uint8_t**)(p->m_bytes + 0x2f8);
        for (int64_t i = 0; i < n; i++) {
            if (pElem[i * 0x390 + 0x240] & 3)
                return true;
        }
    }
    return false;
}

static inline const char* GeoName(const Unk_MeshRes* g)  { return g->m_res.m_pItemName; }
static inline uint32_t    GeoAoId(const Unk_MeshRes* g)   { return *(const uint32_t*)((const uint8_t*)g + 0x18); }  // [V 0xad12f5]
static inline uint64_t    GeoPrototypeId(const Unk_MeshRes* g) { return *(const uint64_t*)((const uint8_t*)g + 0x20); }  // [N 'pArtItemGeo->m_prototypeId']
static inline float       GeoLodDist(const Unk_MeshRes* g) { return *(const float*)((const uint8_t*)g + 0x38); }  // [V 0xacf25a]

// Ambient-occluder lists (nd-game-object.cpp layout: occluders +0x00, count +0x08, capacity
// +0x0c, 0x30-byte capsule records +0x20) [N 'm_pAmbientOccluders->m_ambientOccludersList.m_occluders'].
// File-local overlay of the capsule record (only this TU reads its fields) [V 0xad0eef..0xad0f03].
struct Unk_CapsuleOccluderAux
{
    Unk_Vec4f m_a;        // +0x00
    Unk_Vec4f m_b;        // +0x10
    uint32_t  m_id;       // +0x20 [V] matched by Enable/DisableCapsuleAmbientOccluder
    uint8_t   pad_24[0xc];
};
static inline Unk_AmbientOccluderGpu*& AoOccluders(Unk_GoAmbientOccluders* ao) { return *(Unk_AmbientOccluderGpu**)ao; }
static inline uint32_t& AoCount(Unk_GoAmbientOccluders* ao)    { return *(uint32_t*)((uint8_t*)ao + 0x8); }
static inline uint32_t& AoCapacity(Unk_GoAmbientOccluders* ao) { return *(uint32_t*)((uint8_t*)ao + 0xc); }
static inline Unk_CapsuleOccluderAux* AoAux(Unk_GoAmbientOccluders* ao) { return *(Unk_CapsuleOccluderAux**)((uint8_t*)ao + 0x20); }

// ---------------------------------------------------------------------------
// Small inline helpers of this file.
// ---------------------------------------------------------------------------
static inline uint8_t ViewBit(int32_t view) { return view == -1 ? 0xff : (uint8_t)(1 << view); }

static inline Unk_GoAmbientOccluders* NewAmbientOccluders()
{
    Unk_AllocContext ctx = { 0x2f };
    PushAllocator(&ctx, "", 0, "");
    // INFERRED: operator new + init function; the type is incomplete outside nd-game-object.cpp.
    Unk_GoAmbientOccluders* ao = (Unk_GoAmbientOccluders*)operator new(0x90);
    sub_07eaad0(ao);
    return ao;
}

void sub_0acd990(void* pDrawControl);
void sub_0ad17d0(IDrawControl* pDc, Unk_MeshAoInfo* pInfo);

// @func 0x00acd760
// Constructor [I]: caller sub_07dcc60 (nd-game-object.cpp).
void sub_0acd760(IDrawControl* pDc, Unk_AnimData* pAnimData, uint32_t maxMeshes)
{
    pDc->m_00 = false;
    pDc->m_pAnimData = pAnimData;
    pDc->m_maxMeshes = maxMeshes;
    pDc->m_numMeshes = 0;
    pDc->m_visMask = 0xff;
    pDc->m_parentVisMask = 0xff;
    pDc->m_flags = 0;
    pDc->m_numAmbientOccluderInfosAttached = 0;
    pDc->m_pMeshes = new Unk_DrawControlMesh[maxMeshes];
    pDc->m_pAmbientOccluders = NewAmbientOccluders();
    PopAllocator();
}

// @func 0x00acd980
// Jump to the destructor (5-byte thunk) [I: complete / base destructor pair].
void sub_0acd980(void* pDrawControl)
{
    sub_0acd990(pDrawControl);
}

// @func 0x00acea70
// Removes every mesh, last first; an entry without geometry is just dropped.
void sub_0acea70(IDrawControl* pDc)
{
    while (uint32_t n = pDc->m_numMeshes) {
        Unk_MeshRes* pGeo = pDc->m_pMeshes[n - 1].m_lods[0].m_pGeo;
        if (pGeo)
            RemoveMesh(pDc, pGeo, false);
        else
            pDc->m_numMeshes = n - 1;
    }
}

// @func 0x00acf500
// Unregisters the occluder lists and detaches every mesh ambient-occluder info.
void sub_0acf500(IDrawControl* pDc)
{
    sub_07ead60(pDc->m_pAmbientOccluders);
    for (uint32_t i = 0; i < pDc->m_numAmbientOccluderInfosAttached; i++) {
        sub_0ad17d0(pDc, pDc->m_ambientOccluderInfos[i]);
        sub_09f4330(pDc->m_ambientOccluderInfos[i]);
        pDc->m_ambientOccluderInfos[i] = NULL;
    }
    pDc->m_numAmbientOccluderInfosAttached = 0;
}

// @func 0x00acd990
// Destructor [I] (called from ~NdGameObject): sub_0acea70 and sub_0acf500 inlined.  The list
// pointer is passed to sub_07ead60 without a NULL test.
void sub_0acd990(void* pDrawControl)
{
    IDrawControl* pDc = (IDrawControl*)pDrawControl;
    sub_0acea70(pDc);
    sub_0acf500(pDc);
    if (pDc->m_pAmbientOccluders) {
        AddOccludersListToZombieList((Unk_AmbientShadows*)g_1961cd8, pDc->m_pAmbientOccluders);
        pDc->m_pAmbientOccluders = NULL;
    }
}

// @func 0x00ace5e0
// Removes the mesh whose first LOD uses pGeo: releases every LOD's geometry and instances and
// moves the last mesh into the hole.
// Original bug kept: the loop then continues with the next index, so the moved mesh is not
// tested again.
// UNRESOLVED: third argument; both callers pass 0 in edx and the function never reads it.
void RemoveMesh(IDrawControl* pDc, Unk_MeshRes* pGeo, bool unused)
{
    (void)unused;
    if (!pGeo)
        return;
    for (uint64_t i = 0; i < pDc->m_numMeshes; i++) {
        Unk_DrawControlMesh& mesh = pDc->m_pMeshes[i];
        RECON_ASSERT(mesh.m_availableLods > 0, "mesh.m_availableLods > 0", DRAW_CONTROL_FILE, "RemoveMesh", 0x112);
        if (mesh.m_lods[0].m_pGeo != pGeo)
            continue;
        for (uint32_t j = 0; j < mesh.m_availableLods; j++) {
            Unk_DrawControlLod& lod = mesh.m_lods[j];
            if (!lod.m_pGeo)
                continue;
            sub_09cb7b0(lod.m_pGeo);
            sub_0ae07d0(g_180cbc0, lod.m_pInstance);
            g_17a8d00.FreeInstance(lod.m_pInstance, pDc->m_pAnimData, false);
            g_17a8d00.FreeInstance(lod.m_pFreedInstance, pDc->m_pAnimData, true);
        }
        uint32_t last = --pDc->m_numMeshes;
        if (i < last)
            pDc->m_pMeshes[i] = pDc->m_pMeshes[last];
    }
}

// @func 0x00aceac0
// The geometry pGeo is being unloaded: every LOD using it keeps its instance as the freed
// instance (detached from the anim data, flag 2 set) for Relink.
void NotifyMeshUnloaded(IDrawControl* pDc, Unk_MeshRes* pGeo)
{
    for (uint64_t i = 0; i < pDc->m_numMeshes; i++) {
        Unk_DrawControlMesh& mesh = pDc->m_pMeshes[i];
        RECON_ASSERT(mesh.m_availableLods > 0, "mesh.m_availableLods > 0", DRAW_CONTROL_FILE,
                     "NotifyMeshUnloaded", 0x148);
        for (uint32_t j = 0; j < mesh.m_availableLods; j++) {
            Unk_DrawControlLod& currentLod = mesh.m_lods[j];
            if (currentLod.m_pGeo != pGeo)
                continue;
            sub_09cb7b0(pGeo);
            sub_0ae07d0(g_180cbc0, currentLod.m_pInstance);
            RECON_ASSERT(!currentLod.m_pFreedInstance, "!currentLod.m_pFreedInstance", DRAW_CONTROL_FILE,
                         "NotifyMeshUnloaded", 0x154);
            g_17a8d00.DetachInstanceFromAnimData(currentLod.m_pInstance, pDc->m_pAnimData);
            Unk_FgInstance* pInst = currentLod.m_pInstance;
            InstFlags(pInst) |= 2;
            InstByteDd(pInst) = 0;
            currentLod.m_pFreedInstance = pInst;
            currentLod.m_pInstance = NULL;
            currentLod.m_pGeo = NULL;
        }
    }
}

// @func 0x00acec90
// For each mesh whose LOD 0 instance has no flagged element (InstHasFlaggedElement), sets
// instance flag 0x400 on the first higher LOD instance that has one.  Role UNRESOLVED.
void sub_0acec90(IDrawControl* pDc)
{
    for (uint32_t i = 0; i < pDc->m_numMeshes; i++) {
        Unk_DrawControlMesh& mesh = pDc->m_pMeshes[i];
        Unk_FgInstance* pInst0 = mesh.m_lods[0].m_pInstance;
        if (!pInst0)
            continue;
        if (InstHasFlaggedElement(pInst0))
            continue;
        for (uint32_t j = 1; j < mesh.m_availableLods; j++) {
            Unk_FgInstance* pInst = mesh.m_lods[j].m_pInstance;
            if (pInst && InstHasFlaggedElement(pInst)) {
                InstFlags(pInst) |= 0x400;
                break;
            }
        }
    }
}

// @func 0x00acedb0
// Re-creates the instances of LODs whose geometry was unloaded (mesh id set, no geometry)
// once the geometry is back and its package is loaded; drops the LOD (id 0) when the mesh
// table no longer knows the id.  The freed instance is released in both cases.
void Relink(IDrawControl* pDc)
{
    for (uint32_t i = 0; i < pDc->m_numMeshes; i++) {
        Unk_DrawControlMesh& mesh = pDc->m_pMeshes[i];
        for (uint32_t j = 0; j < mesh.m_availableLods; j++) {
            Unk_DrawControlLod& lod = mesh.m_lods[j];
            if (lod.m_meshId == 0 || lod.m_pGeo != NULL)
                continue;
            RECON_ASSERT(!lod.m_pInstance, "!lod.m_pInstance", DRAW_CONTROL_FILE, "Relink", 0x212);
            RECON_ASSERT(lod.m_pFreedInstance, "lod.m_pFreedInstance", DRAW_CONTROL_FILE, "Relink", 0x213);
            Unk_MeshRes* pArtItemGeo = sub_09cb420(lod.m_meshId);
            if (pArtItemGeo) {
                if (!sub_07a0260(g_1524a70.field_48, StringToStringId(sub_09cb6b0(lod.m_meshId), true)))
                    continue;
                lod.m_pGeo = pArtItemGeo;
                void* pMeshData = sub_09cb590(pArtItemGeo);
                lod.m_pInstance = g_17a8d00.AllocateInstance(pDc->m_pAnimData);
                uint32_t vis = mesh.m_visMask & pDc->m_visMask & pDc->m_parentVisMask;
                RECON_ASSERT(GeoPrototypeId(pArtItemGeo), "pArtItemGeo->m_prototypeId", DRAW_CONTROL_FILE,
                             "Relink", 0x225);
                sub_0afb220(lod.m_pInstance, pDc->m_pAnimData, pMeshData, GeoPrototypeId(pArtItemGeo));
                sub_0afb770(lod.m_pInstance)->m_visMask = vis;
                InstQword3d0(lod.m_pInstance) = InstQword3d0(lod.m_pFreedInstance);
                if (sub_0afc910(lod.m_pFreedInstance))
                    AllocateShaderInstanceParams(lod.m_pInstance);
                sub_09cb760(pArtItemGeo);
                InstFlags(lod.m_pInstance) &= ~2u;
                sub_0ae06b0(g_180cbc0, lod.m_pInstance, g_180cbb0, 0);
                g_17a8d00.FreeInstance(lod.m_pFreedInstance, pDc->m_pAnimData, true);
                lod.m_pFreedInstance = NULL;
            } else {
                lod.m_meshId = 0;
                g_17a8d00.FreeInstance(lod.m_pFreedInstance, pDc->m_pAnimData, true);
                lod.m_pFreedInstance = NULL;
            }
        }
    }
}

// LOD switch distance of LOD j (LOD 0 and LODs without geometry: 0) [V 0xacf3d0..0xacf3e7].
static inline float GetLodDistance(const Unk_DrawControlMesh& mesh, uint32_t j, float scale, float bias)
{
    float d = 0.0f;
    if (j != 0 && mesh.m_lods[j].m_pGeo)
        d = bias + scale * GeoLodDist(mesh.m_lods[j].m_pGeo);
    return d;
}

// @func 0x00acf0d0
// Name [N]: message 'IDrawControl::GetActiveLodList(): Ran out of room in instance buffer!'.
// Collects, for every mesh visible in `view`, the instance of the LOD chosen by the squared
// distance from pPos to the bounding sphere centre; returns the count.  The geometry of LOD 0
// holds the disappear distance (+0x38); the snprintf error texts are built but not used.
uint32_t GetActiveLodList(void* pDrawControl, int32_t view, const Unk_Vec4* pPos,
                          Unk_FgInstance** ppOut, uint32_t maxOut)
{
    IDrawControl* pDc = (IDrawControl*)pDrawControl;
    float scale = g_1526068 * g_152606c * g_1526070;
    float bias = g_180cb94;
    int32_t selMesh = g_1526074;
    if (g_1526120[0x70] && !pDc->m_00)
        return 0;

    uint32_t count = 0;
    uint32_t viewBit = 1u << view;
    uint32_t forceLod0 = pDc->m_flags & 4;
    for (uint32_t i = 0; i < pDc->m_numMeshes; i++) {
        Unk_DrawControlMesh& mesh = pDc->m_pMeshes[i];
        uint32_t vis = mesh.m_visMask & pDc->m_visMask & pDc->m_parentVisMask;
        if (!(viewBit & vis))
            continue;
        uint32_t meshFlag = mesh.m_flags & 1;
        uint32_t lod;
        if (forceLod0 && meshFlag) {
            lod = 0;
        } else if (g_181a770[0x74b]) {
            uint32_t n = mesh.m_availableLods >= 16 ? 16 : mesh.m_availableLods;
            lod = n ? n - 1 : 0;
        } else {
            __m128 d = _mm_sub_ps(pDc->m_pAnimData->m_pBound->m_sphere.m, pPos->m);
            d = _mm_mul_ps(d, d);
            __m128 s = _mm_add_ps(d, _mm_permute_ps(d, 0x39));
            s = _mm_add_ps(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(d), 1)), s);
            float distSq = _mm_cvtss_f32(s);   // x*x + y*y + z*z

            Unk_MeshRes* pGeo0 = mesh.m_lods[0].m_pGeo;
            if (pGeo0 && GeoLodDist(pGeo0) > 0.0f) {
                float disappear = GeoLodDist(pGeo0);
                char err[0x100];
                err[0] = 0;
                float farthest = mesh.m_availableLods < 2
                                     ? -1.0f
                                     : GetLodDistance(mesh, mesh.m_availableLods - 1, 1.0f, 0.0f);
                if (farthest >= disappear)
                    snprintf(err, 0xff, "LOD ERROR: Disappear dist (%.1f)\nis closer than farthest LOD\n%s",
                             (double)disappear, GeoName(pGeo0));
                else if (farthest == 0.0f)
                    snprintf(err, 0xff,
                             "LOD ERROR: Disappear dist (%.1f)\nappears to be swapped with LOD distance\n%s",
                             (double)disappear, GeoName(pGeo0));
                if (!err[0] && !(distSq < disappear * disappear))
                    continue;
            }
            uint32_t n = mesh.m_availableLods;
            lod = 0;
            for (uint32_t j = 0; j < n; j++) {
                float dist = GetLodDistance(mesh, j, scale, bias);
                if (dist * dist > distSq)
                    break;
                lod = j;
            }
            lod += g_180cb90;
            if (meshFlag && lod == 0)
                lod = 1;
            if (lod > n - 1)
                lod = n - 1;
        }
        if (g_1526060 != -1)
            lod = g_1526060;

        Unk_FgInstance* pInst = mesh.m_lods[lod].m_pInstance;
        if (!pInst)
            continue;
        if (count >= maxOut) {
            sub_0c84610(6);   // MsgSetThreadChannel
            sub_0c84a70("IDrawControl::GetActiveLodList(): Ran out of room in instance buffer!\n");
            return count;
        }
        *ppOut++ = pInst;
        count++;
        if (selMesh != -1 && i != (uint32_t)selMesh)
            InstFlags(pInst) |= 1;
        else
            InstFlags(pInst) &= ~1u;
    }
    return count;
}

// @func 0x00acf4e0
// Bounding sphere of the anim data (Unk_AnimBoundInfo::m_sphere).
void* sub_0acf4e0(void* pDrawControl)
{
    return &((IDrawControl*)pDrawControl)->m_pAnimData->m_pBound->m_sphere;
}

// @func 0x00acf4f0
// Empty.
void sub_0acf4f0()
{
}

// @func 0x00acf560
// Relocation: every LOD's instance and freed instance, then the mesh array pointer.
void sub_0acf560(IDrawControl* pDc, int64_t delta, uintptr_t lo, uintptr_t hi)
{
    for (uint32_t i = 0; i < pDc->m_numMeshes; i++) {
        for (uint32_t j = 0; j < pDc->m_pMeshes[i].m_availableLods; j++) {
            Unk_DrawControlLod& lod = pDc->m_pMeshes[i].m_lods[j];
            if (lod.m_pInstance)
                sub_0afb700(lod.m_pInstance, delta, lo, hi);
            if (lod.m_pFreedInstance)
                sub_0afb700(lod.m_pFreedInstance, delta, lo, hi);
        }
    }
    char* q = (char*)pDc->m_pMeshes;
    if (q < (char*)hi && q >= (char*)lo && q)
        pDc->m_pMeshes = (Unk_DrawControlMesh*)(q + delta);
}

// @func 0x00acf6b0
// Index of the mesh with the given id, or -1.
int32_t sub_0acf6b0(const IDrawControl* pDc, uint32_t meshId)
{
    for (int32_t i = 0; i < (int32_t)pDc->m_numMeshes; i++) {
        if (pDc->m_pMeshes[i].m_lods[0].m_meshId == meshId)
            return i;
    }
    return -1;
}

// @func 0x00acf660
// Mesh with the given id, or NULL (sub_0acf6b0 inlined).
Unk_DrawControlMesh* sub_0acf660(void* pDrawControl, uint32_t meshId)
{
    IDrawControl* pDc = (IDrawControl*)pDrawControl;
    int32_t index = sub_0acf6b0(pDc, meshId);
    return index >= 0 ? &pDc->m_pMeshes[index] : NULL;
}

// @func 0x00acf6f0
// Disables the mesh's instances in the main view (instance flag 0x40); `this` is not read.
void sub_0acf6f0(IDrawControl* pDc, Unk_DrawControlMesh* pMesh)
{
    (void)pDc;
    for (uint64_t j = 0; j < pMesh->m_availableLods; j++) {
        if (pMesh->m_lods[j].m_pGeo)
            InstFlags(pMesh->m_lods[j].m_pInstance) |= 0x40;
    }
}

// @func 0x00acf730
// Enables the mesh's instances in the main view again.
void sub_0acf730(IDrawControl* pDc, Unk_DrawControlMesh* pMesh)
{
    (void)pDc;
    for (uint64_t j = 0; j < pMesh->m_availableLods; j++) {
        if (pMesh->m_lods[j].m_pGeo)
            InstFlags(pMesh->m_lods[j].m_pInstance) &= ~0x40u;
    }
}

// @func 0x00acf770
// Listen-mode visibility of every LOD instance of the mesh (no NULL test).
void sub_0acf770(IDrawControl* pDc, Unk_DrawControlMesh* pMesh, bool visible)
{
    (void)pDc;
    for (uint32_t j = 0; j < pMesh->m_availableLods; j++)
        SetInstanceVisibility(g_178c858, pMesh->m_lods[j].m_pInstance, visible);
}

// @func 0x00acf7d0
// Writes the combined view bits to every LOD instance of the mesh.
void sub_0acf7d0(IDrawControl* pDc, Unk_DrawControlMesh* pMesh)
{
    uint32_t vis = pMesh->m_visMask & pDc->m_visMask & pDc->m_parentVisMask;
    for (uint32_t j = 0; j < pMesh->m_availableLods; j++) {
        if (pMesh->m_lods[j].m_pGeo)
            sub_0afb770(pMesh->m_lods[j].m_pInstance)->m_visMask = vis;
    }
}

// @func 0x00acf840
// Hides every mesh in `view` (-1: all views).
void sub_0acf840(void* pDrawControl, int32_t view)
{
    IDrawControl* pDc = (IDrawControl*)pDrawControl;
    uint8_t mask = ~ViewBit(view);
    for (uint32_t i = 0; i < pDc->m_numMeshes; i++) {
        Unk_DrawControlMesh& mesh = pDc->m_pMeshes[i];
        mesh.m_visMask &= mask;
        sub_0acf7d0(pDc, &mesh);
    }
}

// @func 0x00acf930
// Disables every mesh in the main view and sets control flag 0.
void sub_0acf930(IDrawControl* pDc)
{
    pDc->m_flags |= 1;
    for (uint64_t i = 0; i < pDc->m_numMeshes; i++)
        sub_0acf6f0(pDc, &pDc->m_pMeshes[i]);
}

// @func 0x00acf9a0
// Hides the meshes with the given id in `view`.
void sub_0acf9a0(void* pDrawControl, uint32_t meshId, int32_t view)
{
    IDrawControl* pDc = (IDrawControl*)pDrawControl;
    uint8_t mask = ~ViewBit(view);
    for (uint32_t i = 0; i < pDc->m_numMeshes; i++) {
        Unk_DrawControlMesh& mesh = pDc->m_pMeshes[i];
        if (mesh.m_lods[0].m_meshId != meshId)
            continue;
        mesh.m_visMask &= mask;
        sub_0acf7d0(pDc, &mesh);
    }
}

// @func 0x00acfaa0
// Disables the meshes with the given id in the main view.
void sub_0acfaa0(IDrawControl* pDc, uint32_t meshId)
{
    for (uint64_t i = 0; i < pDc->m_numMeshes; i++) {
        if (pDc->m_pMeshes[i].m_lods[0].m_meshId == meshId)
            sub_0acf6f0(pDc, &pDc->m_pMeshes[i]);
    }
}

// @func 0x00acfb10
void HideMesh(IDrawControl* pDc, uint32_t meshIndex, int32_t view)
{
    RECON_ASSERT(meshIndex < pDc->m_numMeshes, "meshIndex < GetNumMeshes()", DRAW_CONTROL_FILE, "HideMesh", 0x3c9);
    Unk_DrawControlMesh& mesh = pDc->m_pMeshes[meshIndex];
    mesh.m_visMask &= ~ViewBit(view);
    sub_0acf7d0(pDc, &mesh);
}

// @func 0x00acfc00
void DisableMeshFromMainView(IDrawControl* pDc, uint32_t meshIndex)
{
    RECON_ASSERT(meshIndex < pDc->m_numMeshes, "meshIndex < GetNumMeshes()", DRAW_CONTROL_FILE,
                 "DisableMeshFromMainView", 0x3d3);
    sub_0acf6f0(pDc, &pDc->m_pMeshes[meshIndex]);
}

// @func 0x00acfc90
// Shows every mesh in `view` (-1: all views).
void sub_0acfc90(void* pDrawControl, int32_t view)
{
    IDrawControl* pDc = (IDrawControl*)pDrawControl;
    uint8_t mask = ViewBit(view);
    for (uint32_t i = 0; i < pDc->m_numMeshes; i++) {
        Unk_DrawControlMesh& mesh = pDc->m_pMeshes[i];
        mesh.m_visMask |= mask;
        sub_0acf7d0(pDc, &mesh);
    }
}

// @func 0x00acfd80
// Clears control flag 0 and, unless the control is hidden (flag 1), enables every mesh in the
// main view again.
void sub_0acfd80(IDrawControl* pDc)
{
    uint32_t flags = pDc->m_flags;
    pDc->m_flags = flags & ~1u;
    if (flags & 2)
        return;
    for (uint64_t i = 0; i < pDc->m_numMeshes; i++)
        sub_0acf730(pDc, &pDc->m_pMeshes[i]);
}

// @func 0x00acfe00
// Shows the meshes with the given id in `view`.
void sub_0acfe00(void* pDrawControl, uint32_t meshId, int32_t view)
{
    IDrawControl* pDc = (IDrawControl*)pDrawControl;
    uint8_t mask = ViewBit(view);
    for (uint32_t i = 0; i < pDc->m_numMeshes; i++) {
        Unk_DrawControlMesh& mesh = pDc->m_pMeshes[i];
        if (mesh.m_lods[0].m_meshId != meshId)
            continue;
        mesh.m_visMask |= mask;
        sub_0acf7d0(pDc, &mesh);
    }
}

// @func 0x00acff00
// Enables the meshes with the given id in the main view.
void sub_0acff00(IDrawControl* pDc, uint32_t meshId)
{
    for (uint64_t i = 0; i < pDc->m_numMeshes; i++) {
        if (pDc->m_pMeshes[i].m_lods[0].m_meshId == meshId)
            sub_0acf730(pDc, &pDc->m_pMeshes[i]);
    }
}

// @func 0x00acff70
void ShowMesh(IDrawControl* pDc, uint32_t meshIndex, int32_t view)
{
    RECON_ASSERT(meshIndex < pDc->m_numMeshes, "meshIndex < GetNumMeshes()", DRAW_CONTROL_FILE, "ShowMesh", 0x410);
    Unk_DrawControlMesh& mesh = pDc->m_pMeshes[meshIndex];
    mesh.m_visMask |= ViewBit(view);
    sub_0acf7d0(pDc, &mesh);
}

// @func 0x00ad0060
void EnableMeshInMainView(IDrawControl* pDc, uint32_t meshIndex)
{
    RECON_ASSERT(meshIndex < pDc->m_numMeshes, "meshIndex < GetNumMeshes()", DRAW_CONTROL_FILE,
                 "EnableMeshInMainView", 0x41a);
    sub_0acf730(pDc, &pDc->m_pMeshes[meshIndex]);
}

// @func 0x00ad00f0
// True when a mesh with the given id exists and is hidden in `view`.
bool sub_0ad00f0(IDrawControl* pDc, uint32_t meshId, int32_t view)
{
    for (uint64_t i = 0; i < pDc->m_numMeshes; i++) {
        if (pDc->m_pMeshes[i].m_lods[0].m_meshId == meshId)
            return (pDc->m_pMeshes[i].m_visMask & ViewBit(view)) == 0;
    }
    return false;
}

// @func 0x00ad0150
// True when mesh 0 is hidden in `view` (no mesh-count test).
bool sub_0ad0150(IDrawControl* pDc, int32_t view)
{
    return (pDc->m_pMeshes[0].m_visMask & ViewBit(view)) == 0;
}

// @func 0x00ad0180
// Hides the whole control (flag 1): main view off and listen-mode visibility off.
void sub_0ad0180(IDrawControl* pDc)
{
    if (pDc->m_flags & 2)
        return;
    pDc->m_flags |= 2;
    for (uint32_t i = 0; i < pDc->m_numMeshes; i++) {
        sub_0acf6f0(pDc, &pDc->m_pMeshes[i]);
        sub_0acf770(pDc, &pDc->m_pMeshes[i], false);
    }
}

// @func 0x00ad0260
// Shows the control again; the meshes stay off when flag 0 is set.
void sub_0ad0260(IDrawControl* pDc)
{
    uint32_t flags = pDc->m_flags;
    if (!(flags & 2))
        return;
    pDc->m_flags = flags & ~2u;
    if (flags & 1)
        return;
    for (uint32_t i = 0; i < pDc->m_numMeshes; i++) {
        sub_0acf730(pDc, &pDc->m_pMeshes[i]);
        sub_0acf770(pDc, &pDc->m_pMeshes[i], true);
    }
}

// @func 0x00ad0340
// Hidden (flag 1).
bool sub_0ad0340(const IDrawControl* pDc)
{
    return (pDc->m_flags & 2) >> 1;
}

// @func 0x00ad0350
// Clears the control's bit for `view`, refreshes every mesh and unregisters the occluder lists.
void sub_0ad0350(void* pDrawControl, int32_t view)
{
    IDrawControl* pDc = (IDrawControl*)pDrawControl;
    pDc->m_visMask &= ~(uint32_t)ViewBit(view);
    for (uint32_t i = 0; i < pDc->m_numMeshes; i++)
        sub_0acf7d0(pDc, &pDc->m_pMeshes[i]);
    sub_07ead60(pDc->m_pAmbientOccluders);
}

// @func 0x00ad0450
// Sets the control's bit for `view`, refreshes every mesh and registers the occluder lists.
// UNRESOLVED: the second argument of sub_07eacc0 is the id of the last mesh visited (0 without
// meshes) [V 0xad04ad / 0xad053f]; its meaning is unknown.
void sub_0ad0450(void* pDrawControl, int32_t view)
{
    IDrawControl* pDc = (IDrawControl*)pDrawControl;
    pDc->m_visMask |= ViewBit(view);
    uint32_t lastId = 0;
    for (uint32_t i = 0; i < pDc->m_numMeshes; i++) {
        lastId = pDc->m_pMeshes[i].m_lods[0].m_meshId;
        sub_0acf7d0(pDc, &pDc->m_pMeshes[i]);
    }
    sub_07eacc0(pDc->m_pAmbientOccluders, lastId);
}

// @func 0x00ad0560
// True when the control is hidden in `view`.
bool sub_0ad0560(const IDrawControl* pDc, int32_t view)
{
    return (pDc->m_visMask & ViewBit(view)) == 0;
}

// @func 0x00ad0590
// Inherits the view bits of another control (0xff without one or for itself).
void sub_0ad0590(IDrawControl* pDc, const IDrawControl* pOther)
{
    pDc->m_parentVisMask = (pOther && pOther != pDc) ? pOther->m_visMask : 0xff;
    for (uint32_t i = 0; i < pDc->m_numMeshes; i++)
        sub_0acf7d0(pDc, &pDc->m_pMeshes[i]);
}

// @func 0x00ad0680
// Hidden state follows another control (sub_0ad0180 / sub_0ad0260 inlined).
void sub_0ad0680(IDrawControl* pDc, const IDrawControl* pOther)
{
    if (pOther && (pOther->m_flags & 2))
        sub_0ad0180(pDc);
    else
        sub_0ad0260(pDc);
}

// @func 0x00ad0830
// Main-view state follows another control (sub_0acf930 / sub_0acfd80 inlined).
void sub_0ad0830(IDrawControl* pDc, const IDrawControl* pOther)
{
    if (pOther && (pOther->m_flags & 1))
        sub_0acf930(pDc);
    else
        sub_0acfd80(pDc);
}

// @func 0x00ad0930
// Sets instance flags on every LOD instance.
void sub_0ad0930(void* pDrawControl, uint32_t flags)
{
    IDrawControl* pDc = (IDrawControl*)pDrawControl;
    for (uint64_t i = 0; i < pDc->m_numMeshes; i++) {
        for (uint64_t j = 0; j < pDc->m_pMeshes[i].m_availableLods; j++) {
            Unk_FgInstance* pInst = pDc->m_pMeshes[i].m_lods[j].m_pInstance;
            if (pInst)
                InstFlags(pInst) |= flags;
        }
    }
}

// @func 0x00ad09c0
// Clears instance flags on every LOD instance.
void sub_0ad09c0(void* pDrawControl, uint32_t flags)
{
    IDrawControl* pDc = (IDrawControl*)pDrawControl;
    for (uint64_t i = 0; i < pDc->m_numMeshes; i++) {
        for (uint64_t j = 0; j < pDc->m_pMeshes[i].m_availableLods; j++) {
            Unk_FgInstance* pInst = pDc->m_pMeshes[i].m_lods[j].m_pInstance;
            if (pInst)
                InstFlags(pInst) &= ~flags;
        }
    }
}

// @func 0x00ad0a50
// Saves which instances have `flags` into a bit array (one bit per non-NULL instance, in
// order; bits past numWords * 64 are dropped), then sets or clears `flags` on all of them.
void sub_0ad0a50(IDrawControl* pDc, uint32_t flags, bool set, uint64_t* pBits, uint32_t numWords)
{
    memset(pBits, 0, (uint64_t)numWords * 8);
    uint32_t bit = 0;
    for (uint64_t i = 0; i < pDc->m_numMeshes; i++) {
        for (uint64_t j = 0; j < pDc->m_pMeshes[i].m_availableLods; j++) {
            Unk_FgInstance* pInst = pDc->m_pMeshes[i].m_lods[j].m_pInstance;
            if (!pInst)
                continue;
            uint32_t f = InstFlags(pInst);
            if ((f & flags) && (bit >> 6) < numWords)
                pBits[bit >> 6] |= 1ull << (bit & 63);
            InstFlags(pInst) = set ? (f | flags) : (f & ~flags);
            bit++;
        }
    }
}

// @func 0x00ad0c30
// Restores `flags` on every instance from a bit array written by sub_0ad0a50.
void sub_0ad0c30(IDrawControl* pDc, uint32_t flags, const uint64_t* pBits, uint32_t numWords)
{
    uint32_t bit = 0;
    for (uint64_t i = 0; i < pDc->m_numMeshes; i++) {
        for (uint64_t j = 0; j < pDc->m_pMeshes[i].m_availableLods; j++) {
            Unk_FgInstance* pInst = pDc->m_pMeshes[i].m_lods[j].m_pInstance;
            if (!pInst)
                continue;
            if ((bit >> 6) < numWords) {
                if ((pBits[bit >> 6] >> (bit & 63)) & 1)
                    InstFlags(pInst) |= flags;
                else
                    InstFlags(pInst) &= ~flags;
            }
            bit++;
        }
    }
}

// @func 0x00ad0d10
// AllocateShaderInstanceParams for every LOD instance.
void sub_0ad0d10(IDrawControl* pDc)
{
    for (uint32_t i = 0; i < pDc->m_numMeshes; i++) {
        for (uint32_t j = 0; j < pDc->m_pMeshes[i].m_availableLods; j++) {
            Unk_FgInstance* pInst = pDc->m_pMeshes[i].m_lods[j].m_pInstance;
            if (pInst)
                AllocateShaderInstanceParams(pInst);
        }
    }
}

// @func 0x00ad0d90
// sub_0afca80(instance, a) for every LOD instance.
void sub_0ad0d90(IDrawControl* pDc, uint32_t a)
{
    for (uint32_t i = 0; i < pDc->m_numMeshes; i++) {
        for (uint32_t j = 0; j < pDc->m_pMeshes[i].m_availableLods; j++) {
            Unk_FgInstance* pInst = pDc->m_pMeshes[i].m_lods[j].m_pInstance;
            if (pInst)
                sub_0afca80(pInst, a);
        }
    }
}

// @func 0x00ad0e30
// Sets the bounding sphere of the anim data and its flag bit 0.
void sub_0ad0e30(void* pDrawControl, const Unk_Vec4* pSphere)
{
    Unk_AnimData* pAnim = ((IDrawControl*)pDrawControl)->m_pAnimData;
    pAnim->m_pBound->m_sphere = *pSphere;
    pAnim->m_flags |= 1;
}

// @func 0x00ad0e50
// Name [N]: __FUNCTION__ string.  Appends a capsule occluder: record (id, a, b) and the w lanes
// of the four occluder vectors (w0, w1, w1, 1 / invScale) [V 0xad0ee5..0xad0f5b].
// INFERRED: parameter names; the original writes the w lanes with vector blends.
void AttachCapsuleAmbientOccluder(IDrawControl* pDc, uint32_t id, const Unk_Vec4f* pA, const Unk_Vec4f* pB,
                                  float w0, float invScale, float w1)
{
    RECON_ASSERT(AoOccluders(pDc->m_pAmbientOccluders) != NULL,
                 "m_pAmbientOccluders->m_ambientOccludersList.m_occluders != NULL", DRAW_CONTROL_FILE,
                 "AttachCapsuleAmbientOccluder", 0x552);
    Unk_GoAmbientOccluders* ao = pDc->m_pAmbientOccluders;
    uint32_t n = AoCount(ao);
    uint32_t capacity = AoCapacity(ao);
    if (n >= capacity) {
        sub_0c84610(6);   // MsgSetThreadChannel
        sub_0c84a70("Attempting to add another ambient occluder but we currently only support %d occluders! [%s]\n",
                    capacity,
                    pDc->m_numMeshes ? GeoName(pDc->m_pMeshes[0].m_lods[0].m_pGeo) : "unknown-mesh");
        return;
    }
    Unk_CapsuleOccluderAux* pAux = &AoAux(ao)[n];
    pAux->m_id = id;
    pAux->m_a = *pA;
    pAux->m_b = *pB;
    Unk_AmbientOccluderGpu* pOcc = &AoOccluders(ao)[n];
    pOcc->m[0].m[3] = w0;
    pOcc->m[1].m[3] = w1;
    pOcc->m[2].m[3] = w1;
    pOcc->m[3].m[3] = 1.0f / invScale;
    AoCount(ao) = n + 1;
}

// @func 0x00ad0fc0
// Copies the enabled state (sign of occluder vector 0's w) from another control.  The list
// pointers themselves are not tested for NULL.
void InheritCapsuleAmbientOccluderEnabledFrom(IDrawControl* pDc, const IDrawControl* pOtherDrawCtrl)
{
    if (!pOtherDrawCtrl || pOtherDrawCtrl == pDc)
        return;
    if (!AoOccluders(pDc->m_pAmbientOccluders) || !AoOccluders(pOtherDrawCtrl->m_pAmbientOccluders))
        return;
    uint32_t numAmbientOccluders = AoCount(pDc->m_pAmbientOccluders);
    RECON_ASSERT(AoCount(pOtherDrawCtrl->m_pAmbientOccluders) == numAmbientOccluders,
                 "pOtherDrawCtrl->m_pAmbientOccluders->GetNumAmbientOccluders() == numAmbientOccluders",
                 DRAW_CONTROL_FILE, "InheritCapsuleAmbientOccluderEnabledFrom", 0x57f);
    const Unk_AmbientOccluderGpu* pSrc = AoOccluders(pOtherDrawCtrl->m_pAmbientOccluders);
    Unk_AmbientOccluderGpu* pDst = AoOccluders(pDc->m_pAmbientOccluders);
    for (uint32_t i = 0; i < numAmbientOccluders; i++)
        pDst[i].m[0].m[3] = pSrc[i].m[0].m[3];
}

// @func 0x00ad1080
// Enables the capsule occluders with the given id (negative w of vector 0 made positive).
void EnableCapsuleAmbientOccluder(IDrawControl* pDc, uint32_t id)
{
    RECON_ASSERT(AoOccluders(pDc->m_pAmbientOccluders) != NULL,
                 "m_pAmbientOccluders->m_ambientOccludersList.m_occluders != NULL", DRAW_CONTROL_FILE,
                 "EnableCapsuleAmbientOccluder", 0x58a);
    Unk_GoAmbientOccluders* ao = pDc->m_pAmbientOccluders;
    for (uint32_t i = 0; i < AoCount(ao); i++) {
        if (AoAux(ao)[i].m_id != id)
            continue;
        float& w = AoOccluders(ao)[i].m[0].m[3];
        if (0.0f > w)
            w = -w;
    }
}

// @func 0x00ad1130
// Disables the capsule occluders with the given id (positive w of vector 0 made negative).
void DisableCapsuleAmbientOccluder(IDrawControl* pDc, uint32_t id)
{
    RECON_ASSERT(AoOccluders(pDc->m_pAmbientOccluders) != NULL,
                 "m_pAmbientOccluders->m_ambientOccludersList.m_occluders != NULL", DRAW_CONTROL_FILE,
                 "DisableCapsuleAmbientOccluder", 0x5a0);
    Unk_GoAmbientOccluders* ao = pDc->m_pAmbientOccluders;
    for (uint32_t i = 0; i < AoCount(ao); i++) {
        if (AoAux(ao)[i].m_id != id)
            continue;
        float& w = AoOccluders(ao)[i].m[0].m[3];
        if (w > 0.0f)
            w = -w;
    }
}

// @func 0x00ad11e0
// Creates the occluder lists on first use and registers them (sub_07eacc0).
void sub_0ad11e0(void* pDrawControl, uint32_t id)
{
    IDrawControl* pDc = (IDrawControl*)pDrawControl;
    if (!pDc->m_pAmbientOccluders) {
        pDc->m_pAmbientOccluders = NewAmbientOccluders();
        PopAllocator();
    }
    sub_07eacc0(pDc->m_pAmbientOccluders, id);
}

// @func 0x00ad1250
// Unregisters the occluder lists.
void sub_0ad1250(void* pDrawControl)
{
    sub_07ead60(((IDrawControl*)pDrawControl)->m_pAmbientOccluders);
}

// @func 0x00ad1260
// True when the meshes' geometry has ambient occluders (sum of both counts of each mesh's
// sub_09f4270 record).  *pMeshId becomes the id of the first such mesh while it still holds
// its value on entry.
bool MeshesUseAmbientOccluders(const IDrawControl* pDc, uint32_t* pMeshId)
{
    uint32_t numA = 0;
    uint32_t numB = 0;
    uint32_t n = pDc->m_numMeshes;
    if (n) {
        uint32_t initialId = *pMeshId;
        for (uint32_t i = 0; i < n; i++) {
            const Unk_DrawControlMesh& mesh = pDc->m_pMeshes[i];
            const Unk_MeshRes* artItemGeo = mesh.m_lods[0].m_pGeo;
            RECON_ASSERT(artItemGeo, "artItemGeo", DRAW_CONTROL_FILE, "MeshesUseAmbientOccluders", 0x5d4);
            Unk_MeshAoInfo* pInfo = sub_09f4270(GeoAoId(artItemGeo));
            if (!pInfo)
                continue;
            if (*pMeshId == initialId)
                *pMeshId = mesh.m_lods[0].m_meshId;
            numA += pInfo->m_numCubemap;
            numB += pInfo->m_numVolume;
        }
    }
    return (numA | numB) != 0;
}

// @func 0x00ad17d0
// Detaches a mesh ambient-occluder info: removes its records from the occluder lists and
// swaps the last attached info into its slot.
void sub_0ad17d0(IDrawControl* pDc, Unk_MeshAoInfo* pInfo)
{
    uint32_t i;
    for (i = 0; i < pDc->m_numAmbientOccluderInfosAttached; i++) {
        if (pDc->m_ambientOccluderInfos[i] == pInfo)
            break;
    }
    if (i == pDc->m_numAmbientOccluderInfosAttached)
        return;
    for (uint32_t j = 0; j < pInfo->m_numCubemap; j++)
        sub_07eadf0(pDc->m_pAmbientOccluders, *(void**)(pInfo->m_18 + j * 0x60 + 0x48));
    for (uint32_t j = 0; j < pInfo->m_numVolume; j++)
        sub_07eaf30(pDc->m_pAmbientOccluders, *(void**)(pInfo->m_20 + j * 0x30 + 0x10));
    uint32_t last = pDc->m_numAmbientOccluderInfosAttached - 1;
    if (i < last)
        pDc->m_ambientOccluderInfos[i] = pDc->m_ambientOccluderInfos[last];
    pDc->m_numAmbientOccluderInfosAttached--;
}

// @func 0x00ad18d0
// Sizes the occluder lists for all meshes' infos (sub_07eb060) and attaches each mesh's info
// record (reference count +1).
void InitMeshAmbientOccluders(IDrawControl* pDc)
{
    uint32_t n = pDc->m_numMeshes;
    uint32_t numA = 0;
    uint32_t numB = 0;
    for (uint32_t i = 0; i < n; i++) {
        const Unk_MeshRes* artItemGeo = pDc->m_pMeshes[i].m_lods[0].m_pGeo;
        RECON_ASSERT(artItemGeo, "artItemGeo", DRAW_CONTROL_FILE, "InitMeshAmbientOccluders", 0x65c);
        Unk_MeshAoInfo* pInfo = sub_09f4270(GeoAoId(artItemGeo));
        if (pInfo) {
            numA += pInfo->m_numCubemap;
            numB += pInfo->m_numVolume;
        }
    }
    if (!(numA | numB))
        return;
    if (!pDc->m_pAmbientOccluders) {
        pDc->m_pAmbientOccluders = NewAmbientOccluders();
        PopAllocator();
    }
    sub_07eb060(pDc->m_pAmbientOccluders, 0, numA, numB);
    for (uint32_t i = 0; i < n; i++) {
        Unk_MeshAoRecord* pRecord = sub_09f41c0(pDc->m_pMeshes[i].m_lods[0].m_meshId);
        if (pRecord) {
            pRecord->m_refCount++;
            AttachMeshAmbientOccluders(pDc, pRecord);
        }
    }
}

// @func 0x00ad23f0
// Jump to sub_0ad17d0 (5-byte thunk).
void sub_0ad23f0(IDrawControl* pDc, Unk_MeshAoInfo* pInfo)
{
    sub_0ad17d0(pDc, pInfo);
}

// @func 0x00ad2400
// Every LOD instance: +0x04 = 100, +0xdc = b, +0xdd = 1.  Roles UNRESOLVED.
void sub_0ad2400(void* pDrawControl, bool b)
{
    IDrawControl* pDc = (IDrawControl*)pDrawControl;
    for (int32_t i = 0; i < (int32_t)pDc->m_numMeshes; i++) {
        for (int64_t j = 0; j < pDc->m_pMeshes[i].m_availableLods; j++) {
            Unk_FgInstance* pInst = pDc->m_pMeshes[i].m_lods[j].m_pInstance;
            if (pInst) {
                InstWord04(pInst) = 100;
                InstByteDc(pInst) = b;
                InstByteDd(pInst) = 1;
            }
        }
    }
}

// @func 0x00ad2480
// Every LOD instance: +0xdd = 0.
void sub_0ad2480(void* pDrawControl)
{
    IDrawControl* pDc = (IDrawControl*)pDrawControl;
    for (int32_t i = 0; i < (int32_t)pDc->m_numMeshes; i++) {
        for (int64_t j = 0; j < pDc->m_pMeshes[i].m_availableLods; j++) {
            Unk_FgInstance* pInst = pDc->m_pMeshes[i].m_lods[j].m_pInstance;
            if (pInst)
                InstByteDd(pInst) = 0;
        }
    }
}
