// shared/src/gamelib/gameplay/nav/platform-control.cpp (TU 904, 0x8a0350..0x8a2da3, 21 functions;
// 21 reconstructed here).  Reconstruction by o55-nav-5.  Path from the assert file string.
//
// PlatformControl: the object at NdGameObject +0x278 of a moving platform.  It holds the
// platform process handle, up to 0x40 rider process handles, the nav meshes that ride on the
// platform (at most kMaxNavMeshesPerPlatform = 0x28, 'm_navMeshes.size() <= ...') and the
// platform rigid body.  Two signature words (0x504c4154) guard it ('MEMORY OVERWRITE!').
// Action packs logged in through the spawner's login chunks are re-registered on the
// platform's nav meshes with a BoundFrame bound to the platform body.
//
// Names with image evidence (assert function names): Validate (0x8a0350), RegisterActionPack
// (0x8a1390), Destroy (0x8a15a0), GetActionPackRegistrationLocWs (0x8a2890),
// RegisterActionPackAt (0x8a2a20).  Functions keep their placeholder symbols except the last two,
// which carry their DB names.
//
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/bound-frame.h"
#include "unk/game-object.h"
#include "unk/level.h"
#include "unk/nav.h"
#include "unk/process.h"
#include "unk/simd-vec.h"
#include "unk/startup.h"   // sub_0c84610, sub_0c84a70

typedef uint8_t  U8;
typedef uint32_t U32;
typedef uint64_t U64;

#define PLATFORM_CONTROL_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/nav/platform-control.cpp"

static const U32 kSignatureWord = 0x504c4154;          // 'm_sig1 == kSignatureWord'
static const U32 kMaxNavMeshesPerPlatform = 0x28;      // 'm_navMeshes.size() <= kMaxNavMeshesPerPlatform'
// UNRESOLVED: action-pack values compared as a whole dword at +0x08 (0x8a247a, 0x8a2c7a); the
// low byte is the type index used by the type masks (0x8a23cc).
static const U32 kPlatformApType = 0xac710201;
static const U32 kQuietApType = 0xac710200;

#define kOverwriteFmt \
    "PlatformControl: MEMORY OVERWRITE! sig1=0x%08X, sig2=0x%08X, nav mesh ptrs:\n" \
    " 0x%08X\n 0x%08X\n 0x%08X\n 0x%08X\n 0x%08X\n 0x%08X\n 0x%08X\n 0x%08X\n"
#define kCountFmt \
    "navMeshCount 0x%08X suggests memory overwrite of PlatformControl data, nav mesh ptrs:\n" \
    " 0x%08X\n 0x%08X\n 0x%08X\n 0x%08X\n 0x%08X\n 0x%08X\n 0x%08X\n 0x%08X\n"

// Low 32 bits of the i-th nav mesh pointer (the messages print 8, whatever the count).
static inline U32 MeshPtr32(const Unk_PlatformControl* self, U32 i)
{
    return (U32)(uintptr_t)self->m_navMeshes.m_pData[i];
}

static inline Process* FromHandle(const Unk_ProcessHandle& h)
{
    return Unk_ProcessFromHandle(h.m_pRec, h.m_id);
}

static inline EntitySpawner* SpawnerOf(NdGameObject* pObj)
{
    return (EntitySpawner*)pObj->vf_138();
}

static inline Unk_LoginChunkView* FirstChunk(const EntitySpawner* pSpawner)
{
    return (Unk_LoginChunkView*)pSpawner->m_pLoginChunks;
}

// (x, y, z, y): a point from three floats.
static inline __m128 MakePoint(float x, float y, float z)
{
    return _mm_unpacklo_ps(_mm_unpacklo_ps(_mm_set1_ps(x), _mm_set1_ps(z)), _mm_set1_ps(y));
}

// child expressed in parent's space, to the parent's space.
static inline Locator ComposeLocator(const Locator& parent, const Locator& child)
{
    const __m128 pos = _mm_add_ps(UnkQ_Rotate(parent.m_rot.m, child.m_pos.m), parent.m_pos.m);
    return Locator(pos, UnkQ_Mul(parent.m_rot.m, child.m_rot.m));
}

// @func 0x008a0350
// Validate (assert function name): both signature words intact.
void sub_08a0350(const Unk_PlatformControl* self)
{
    RECON_ASSERTF(self->m_sig1 == kSignatureWord && self->m_sig2 == kSignatureWord,
                  "m_sig1 == kSignatureWord && m_sig2 == kSignatureWord", PLATFORM_CONTROL_FILE, "Validate", 0x29,
                  kOverwriteFmt, self->m_sig1, self->m_sig2, MeshPtr32(self, 0), MeshPtr32(self, 1),
                  MeshPtr32(self, 2), MeshPtr32(self, 3), MeshPtr32(self, 4), MeshPtr32(self, 5),
                  MeshPtr32(self, 6), MeshPtr32(self, 7));
}

// @func 0x008a0420
// INFERRED: one of the spawner's login chunks carries a nav mesh.
bool sub_08a0420(const EntitySpawner* pSpawner)
{
    if (!pSpawner)
        return false;
    for (Unk_LoginChunkView* pChunk = FirstChunk(pSpawner); pChunk; pChunk = pChunk->m_pNext) {
        if (pChunk->vf_10())
            return true;
    }
    return false;
}

// @func 0x008a0470
// INFERRED: constructor (all handles and the mesh array cleared, signatures set).
void sub_08a0470(Unk_PlatformControl* self)
{
    self->m_hOwner.m_pRec = NULL;
    self->m_hOwner.m_id = 0;
    for (U32 i = 0; i < 0x40; i++) {
        self->m_hRiders[i].m_pRec = NULL;
        self->m_hRiders[i].m_id = 0;
    }
    self->m_navMeshes.m_size = 0;
    self->m_navMeshes.m_allocSize = 0;
    self->m_navMeshes.m_pData = NULL;
    self->m_hBody.m_pBody = NULL;
    self->m_hBody.m_id = 0;
    // The last vector store ends at +0x434, leaving the handle padding untouched.
    self->m_sig1 = kSignatureWord;
    self->m_sig2 = kSignatureWord;
}

// @func 0x008a1390
// RegisterActionPack (assert function name): registers the pack at its spawner-relative
// locator (GetActionPackRegistrationLocWs, inlined with its own asserts), unbound.
void sub_08a1390(Unk_PlatformControl* self, Unk_ActionPack* pAp, U32 bindSpawnerId, bool quiet)
{
    RECON_ASSERT(pAp, "pAp", PLATFORM_CONTROL_FILE, "RegisterActionPack", 0x278);
    EntitySpawner* pApSpawner = sub_08789d0(pAp);
    RECON_ASSERT(pApSpawner, "pApSpawner", PLATFORM_CONTROL_FILE, "RegisterActionPack", 0x27b);
    const Locator spawnerLoc = sub_0795d20(pApSpawner);
    const Locator apLoc = pAp->vf_68();
    const Locator locWs = ComposeLocator(spawnerLoc, apLoc);
    BoundFrame frame(locWs, Unk_Binding());
    RegisterActionPackAt(self, pAp, &frame, bindSpawnerId, quiet);
}

// @func 0x008a1570
// INFERRED: relocation of the mesh array pointer (moved by delta when inside [lo, hi)).
void sub_08a1570(Unk_PlatformControl* self, int64_t delta, uintptr_t lo, uintptr_t hi)
{
    char* q = (char*)self->m_navMeshes.m_pData;
    if (q < (char*)hi && q >= (char*)lo && q)
        self->m_navMeshes.m_pData = (Unk_NavMesh**)(q + delta);
}

// @func 0x008a15a0
// Destroy (assert function name): unregisters the packs of the object's spawner and parks the
// meshes bound to that spawner (10000 m up), clearing their bit 1 of +0x110.
void sub_08a15a0(Unk_PlatformControl* self, NdGameObject* pObj)
{
    sub_08a0350(self);
    EntitySpawner* pSpawner = SpawnerOf(pObj);
    if (pSpawner) {
        const StringId32 spawnerId = pSpawner->m_nameId;
        if (pSpawner->m_pLevel) {
            for (Unk_LoginChunkView* pChunk = FirstChunk(pSpawner); pChunk; pChunk = pChunk->m_pNext) {
                Unk_ActionPack* pAp = pChunk->vf_18();
                if (pAp && sub_0877980(pAp))
                    pAp->vf_50();
            }
        }
        const Locator parked(MakePoint(0.0f, 10000.0f, 0.0f), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
        sub_08a0350(self);
        RECON_ASSERTF(self->m_navMeshes.m_size <= kMaxNavMeshesPerPlatform,
                      "m_navMeshes.size() <= kMaxNavMeshesPerPlatform", PLATFORM_CONTROL_FILE, "Destroy", 0xff,
                      kCountFmt, self->m_navMeshes.m_size, MeshPtr32(self, 0), MeshPtr32(self, 1),
                      MeshPtr32(self, 2), MeshPtr32(self, 3), MeshPtr32(self, 4), MeshPtr32(self, 5),
                      MeshPtr32(self, 6), MeshPtr32(self, 7));
        for (U64 i = 0; i < self->m_navMeshes.m_size; i++) {
            Unk_NavMeshMgr* pMgr = g_1520860;
            Unk_NavMeshHandle h;
            sub_08990b0(&h, self->m_navMeshes.m_pData[i]);
            Unk_NavMesh* pMesh = sub_0899fb0(pMgr, h.m_id);
            if (pMesh && pMesh->m_bindSpawnerId == spawnerId) {
                sub_08841e0(pMesh);
                sub_0884260(pMesh, &parked);
                pMesh->field_110_1 = 0;
            }
        }
    }
    sub_08a0350(self);
}

// @func 0x008a19a0
// INFERRED: adds a rider to the first free slot; nothing when already riding.  With all 0x40
// slots taken, prints the platform name and every rider.
void sub_08a19a0(Unk_PlatformControl* self, Process* pRider)
{
    if (!pRider)
        return;
    for (U64 i = 0; i < 0x40; i++) {
        Unk_ProcessHandle& h = self->m_hRiders[i];
        Process* p = FromHandle(h);
        if (!p) {
            h.m_pRec = pRider->m_pHandle;
            h.m_id = pRider->field_8c;
            return;
        }
        if (p == pRider)
            return;
    }
    const char* name = "";
    if (Process* pSelf = FromHandle(self->m_hOwner))
        name = pSelf->vf_30();
    sub_0c84610(6);
    sub_0c84a70("PlatformControl:  platform %s is full of riders!\n", name);
    for (U64 i = 0; i < 0x40; i++) {
        if (Process* p = FromHandle(self->m_hRiders[i])) {
            sub_0c84610(6);
            sub_0c84a70("PlatformControl:  rider %d is %s\n", (int)i, p->vf_30());
        }
    }
}

// @func 0x008a1c00
// INFERRED: removes a rider (clears its slot).
void sub_08a1c00(Unk_PlatformControl* self, Process* pRider)
{
    if (!pRider)
        return;
    for (I64 i = 0; i < 0x40; i++) {
        Unk_ProcessHandle& h = self->m_hRiders[i];
        if (FromHandle(h) == pRider) {
            h.m_pRec = NULL;
            h.m_id = 0;
            return;
        }
    }
}

// @func 0x008a1cd0
// INFERRED: some entry of the mesh array is non-NULL.
bool sub_08a1cd0(const Unk_PlatformControl* self)
{
    bool any = false;
    // Q14: Use this loop form to match the index and address calculation.
    const auto meshCount = self->m_navMeshes.m_size;
    for (U32 i = 0; i < meshCount; ++i) {
        if (self->m_navMeshes.m_pData[i])
            any = true;
    }
    return any;
}

// @func 0x008a1d10
// Empty.
void sub_08a1d10(Unk_PlatformControl* self)
{
    (void)self;
}

// @func 0x008a1d20
// INFERRED: locator of the platform process (its virtual +0x418 with 0), identity without one.
Locator sub_08a1d20(const Unk_PlatformControl* self)
{
    Locator loc(_mm_setzero_ps(), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
    if (Process* p = FromHandle(self->m_hOwner)) {
        // INFERRED: slot +0x418 returns a Locator pointer here; game-object.h declares
        // NdGameObject::vf_418 as U32 vf_418(U64), so the slot is called directly (PROPOSAL:
        // fix that declaration).
        typedef const Locator* (*Unk_LocatorFn)(Process*, U64);
        const Unk_LocatorFn fn = (Unk_LocatorFn)(*(void***)p)[0x418 / 8];
        if (const Locator* pLoc = fn(p, 0))
            loc = *pLoc;
    }
    return loc;
}

// @func 0x008a22d0
// INFERRED: closest-mesh search over the platform's meshes.
void sub_08a22d0(const Unk_PlatformControl* self, Unk_FindNavMeshParams* pParams)
{
    sub_08859a0(&self->m_navMeshes, pParams);
}

// @func 0x008a22e0
// INFERRED: collects up to maxOut action packs registered on the polys of the platform's
// meshes whose type bit is in typeMask; returns the count.
U32 sub_08a22e0(const Unk_PlatformControl* self, Unk_ActionPack** pOut, U32 maxOut, U32 typeMask)
{
    U32 count = 0;
    for (U32 iMesh = 0; iMesh < self->m_navMeshes.m_size; iMesh++) {
        const Unk_NavMesh* pMesh = self->m_navMeshes.m_pData[iMesh];
        if (!pMesh)
            continue;
        const U32 numPolys = pMesh->m_numPolys;
        for (U64 i = 0; i != numPolys; i++) {
            RECON_ASSERT(i < pMesh->m_numPolys, "i < m_polyCount", ".\\gamelib/gameplay/nav/nav-mesh.h", "GetPoly", 0x124);
            for (Unk_ActionPack* pAp = pMesh->m_pPolys[i].m_pRegisteredAps; pAp; pAp = pAp->m_pNextRegistered) {
                const U32 bit = 1u << (U8)pAp->m_type;
                if (count < maxOut && (bit & typeMask))
                    pOut[count++] = pAp;
            }
        }
    }
    return count;
}

// @func 0x008a2430
// INFERRED: unregisters the registered platform action packs of the object's spawner.
void sub_08a2430(Unk_PlatformControl* self, NdGameObject* pObj)
{
    (void)self;
    EntitySpawner* pSpawner = SpawnerOf(pObj);
    if (!pSpawner || !pSpawner->m_pLevel)
        return;
    for (Unk_LoginChunkView* pChunk = FirstChunk(pSpawner); pChunk; pChunk = pChunk->m_pNext) {
        Unk_ActionPack* pAp = pChunk->vf_18();
        if (pAp && pAp->m_type == kPlatformApType && sub_0877980(pAp))
            pAp->vf_50();
    }
}

// @func 0x008a24a0
// INFERRED: unregisters, then registers again (RegisterActionPack, bound to the spawner) the
// platform action packs of the object's spawner.
void sub_08a24a0(Unk_PlatformControl* self, NdGameObject* pObj)
{
    sub_08a2430(self, pObj);
    EntitySpawner* pSpawner = SpawnerOf(pObj);
    if (!pSpawner || !pSpawner->m_pLevel)
        return;
    for (Unk_LoginChunkView* pChunk = FirstChunk(pSpawner); pChunk; pChunk = pChunk->m_pNext) {
        Unk_ActionPack* pAp = pChunk->vf_18();
        if (pAp && pAp->m_type == kPlatformApType)
            sub_08a1390(self, pAp, pSpawner->m_nameId, false);
    }
}

// @func 0x008a2730
// INFERRED: collects (up to maxOut, at least one) the platform action packs of the object's
// spawner; returns the count.
U32 sub_08a2730(Unk_PlatformControl* self, NdGameObject* pObj, Unk_ActionPack** pOut, int32_t maxOut)
{
    (void)self;
    int32_t count = 0;
    EntitySpawner* pSpawner = SpawnerOf(pObj);
    if (!pSpawner || !pSpawner->m_pLevel)
        return 0;
    for (Unk_LoginChunkView* pChunk = FirstChunk(pSpawner); pChunk; pChunk = pChunk->m_pNext) {
        Unk_ActionPack* pAp = pChunk->vf_18();
        if (pAp && pAp->m_type == kPlatformApType) {
            pOut[count++] = pAp;
            if (!(count < maxOut))
                break;
        }
    }
    return (U32)count;
}

// @func 0x008a27b0
// INFERRED: enables (registered packs with bit 0 of +0xb4 set) or disables (packs with that bit
// clear) the platform action packs of the object's spawner through their virtual +0xc8.
void sub_08a27b0(Unk_PlatformControl* self, NdGameObject* pObj, bool enable)
{
    (void)self;
    EntitySpawner* pSpawner = SpawnerOf(pObj);
    if (!pSpawner || !pSpawner->m_pLevel)
        return;
    for (Unk_LoginChunkView* pChunk = FirstChunk(pSpawner); pChunk; pChunk = pChunk->m_pNext) {
        Unk_ActionPack* pAp = pChunk->vf_18();
        if (!pAp || pAp->m_type != kPlatformApType)
            continue;
        if (enable) {
            if (pAp->m_disabled && sub_0877980(pAp))
                pAp->vf_c8(true);
        } else if (!pAp->m_disabled) {
            pAp->vf_c8(false);
        }
    }
}

// @func 0x008a2890
// GetActionPackRegistrationLocWs (assert function name): the pack's locator (virtual +0x68)
// placed in world space by its spawner's locator.
Locator GetActionPackRegistrationLocWs(const Unk_PlatformControl* self, const Unk_ActionPack* pAp)
{
    (void)self;
    RECON_ASSERT(pAp, "pAp", PLATFORM_CONTROL_FILE, "GetActionPackRegistrationLocWs", 0x26b);
    EntitySpawner* pApSpawner = sub_08789d0(pAp);
    RECON_ASSERT(pApSpawner, "pApSpawner", PLATFORM_CONTROL_FILE, "GetActionPackRegistrationLocWs", 0x26e);
    const Locator spawnerLoc = sub_0795d20(pApSpawner);
    const Locator apLoc = const_cast<Unk_ActionPack*>(pAp)->vf_68();
    return ComposeLocator(spawnerLoc, apLoc);
}

// @func 0x008a2a20
// RegisterActionPackAt (assert function name): binds the pack's frame (+0x20) to the platform
// body at the given world locator, then finds a nav mesh for it: among the platform meshes for
// bindSpawnerId (else in the pack's level), then any mesh of the manager; registers through the
// pack's virtual +0x60, or prints why not (unless quiet or the pack type is 0xac710200).
void RegisterActionPackAt(Unk_PlatformControl* self, Unk_ActionPack* pAp, const BoundFrame* pFrame,
                          U32 bindSpawnerId, bool quiet)
{
    RECON_ASSERT(pAp, "pAp", PLATFORM_CONTROL_FILE, "RegisterActionPackAt", 0x285);
    Process* pSelf = FromHandle(self->m_hOwner);
    RECON_ASSERT(pSelf, "pSelf", PLATFORM_CONTROL_FILE, "RegisterActionPackAt", 0x289);
    EntitySpawner* pApSpawner = sub_08789d0(pAp);
    RECON_ASSERT(pApSpawner, "pApSpawner", PLATFORM_CONTROL_FILE, "RegisterActionPackAt", 0x290);

    const RigidBody* pBody = self->m_hBody.ToBody();
    const Locator locWs = const_cast<BoundFrame*>(pFrame)->GetLocatorWs();
    pAp->m_frame = BoundFrame(locWs, Unk_Binding(pBody));

    Unk_FindNavMeshParams params;
    params.m_radius = 0.5f;
    params.m_yThreshold = 2.0f;
    params.field_1c = 0;
    params.m_pPoly = NULL;
    params.m_pMesh = NULL;
    if (bindSpawnerId) {
        params.m_pos = sub_0899d50(pAp);
        params.m_bindSpawnerId = bindSpawnerId;
        sub_08859a0(&self->m_navMeshes, &params);
        if (!params.m_pPoly) {
            params.m_bindSpawnerId = 0;
            sub_089a6e0(g_1520860, &params);
            if (!params.m_pPoly) {
                if (pAp->m_type != kQuietApType && !quiet) {
                    const Level* pLevel = pApSpawner->m_pLevel;
                    sub_08738d0(pApSpawner, "Action Pack \"%s\" can not register with a nav mesh in level %s\n",
                                pApSpawner->m_name, pLevel ? pLevel->m_name : "null");
                }
                return;
            }
        }
    } else {
        Level* pLevel = pApSpawner->m_pLevel;
        params.m_pos = sub_0899d50(pAp);
        params.m_bindSpawnerId = 0;
        sub_0799390(pLevel, &params);
        if (!params.m_pPoly) {
            sub_089a6e0(g_1520860, &params);
            if (!params.m_pPoly) {
                if (pAp->m_type != kQuietApType && !quiet)
                    sub_08738d0(pApSpawner, "Action Pack \"%s\" can not register with a nav mesh in level %s\n",
                                pApSpawner->m_name, pLevel ? pLevel->m_name : "null");
                return;
            }
        }
    }
    pAp->RegisterSelfToNavPoly(params.m_pPoly);   // o55-nav-6: slot +0x60 takes the poly (rsi = params +0x30, 0x8a2d3c)
}

// Reconstruction by player8.
#include "unk/player-tu0904-extra.h"

inline void* operator new(size_t, void* p) { return p; }
extern "C" int sprintf(char*,const char*,...);
#include "unk/ndphys.h"
#include "unk/ndlib-util.h"

void* sub_0799a00(Level*);
void sub_07e7660(NdGameObject*, Process*);
void sub_07e32e0(NdGameObject*, NdGameObject*, RigidBody*);

namespace {
struct PlatformCover {
    Locator local;
    U32 bindId;
    U32 kind;
};

// Slot 0x418 is declared as returning U32. This caller consumes the full
// RAX and passes it on as the body pointer, consistent with 0x7e5470.
RigidBody* PlatformRoot(NdGameObject* obj)
{
    typedef RigidBody* (*GetBody)(NdGameObject*, U64);
    return (*(GetBody**)obj)[0x418/8](obj,0);
}
}

// @func 0x0008a09c0
void sub_08a09c0(void* pPlatformCtrl, NdGameObject* pObj, void* pBody, U32 skipMeshes, U32 quiet)
{
    RECON_ASSERT(pObj, "pSelf", PLATFORM_CONTROL_FILE, "Init", 0x48);
    auto self = static_cast<Unk_PlatformControl*>(pPlatformCtrl);
    sub_08a0350(self);
    self->m_hOwner.m_pRec = pObj ? pObj->m_pHandle : nullptr;
    self->m_hOwner.m_id = pObj ? pObj->field_8c : 0;
    auto body = static_cast<RigidBody*>(pBody);
    sub_0a6dec0(&self->m_hBody,body);
    auto& meshes = self->m_navMeshes;
    meshes.m_size = 0;
    meshes.m_allocSize = kMaxNavMeshesPerPlatform;
    meshes.m_pData = new Unk_NavMesh*[kMaxNavMeshesPerPlatform];
    if (body && U8(skipMeshes) != 1) {
        Locator loc = body->m_loc;
        Locator root = pObj->m_boundFrame.GetLocatorWs();
        Unk_Vec4 offset = UnkQ_InvRotate(loc.m_rot.m,_mm_sub_ps(root.m_pos.m,loc.m_pos.m));
        if (auto spawner = SpawnerOf(pObj)) {
            auto saved = spawner->m_hProcess;
            auto id = spawner->m_processId;
            spawner->m_hProcess = pObj->m_pHandle;
            spawner->m_processId = pObj->field_8c;
            if (Level* level = spawner->m_pLevel) {
                U32 bindId = spawner->m_nameId;
                U32 active = 0;
                for (auto node = FirstChunk(spawner); node; node = node->m_pNext) {
                    auto mesh = node->vf_10();
                    if (!mesh) continue;
                    if (mesh->field_110_1) {
                        ++active;
                    } else if (meshes.m_size < kMaxNavMeshesPerPlatform) {
                        meshes.m_pData[meshes.m_size++] = mesh;
                        sub_089dad0(mesh,offset);
                        sub_0884260(mesh,&loc);
                        mesh->field_110_1 = 1;
                    }
                }
                if (active) {
                    sub_0bedc00("PlatformControl::Init: object '%s' was respawned before the previous incarnation "
                                "of it was cleaned up!\n%d navmeshes were not attached to this object as a result.\n","",active);
                    spawner->m_hProcess = saved;
                    spawner->m_processId = id;
                    return;
                }
                for (auto node = FirstChunk(spawner); node; node = node->m_pNext) {
                    if (auto ap = node->vf_18()) {
                        sub_08a1390(self,ap,bindId,U8(quiet));
                        continue;
                    }
                    typedef PlatformCover* (*GetCover)(Unk_LoginChunkView*);
                    auto cover = (*(GetCover**)node)[4](node);
                    if (!cover) continue;
                    Locator point = cover->local;
                    point.m_pos.m = _mm_add_ps(point.m_pos.m,offset.m);
                    Unk_CoverApInfo info = {0,0,1.0f,cover->kind};
                    BoundFrame frame(ComposeLocator(loc,point),Unk_Binding(body));
                    if (void* storage = sub_0799a00(level)) {
                        auto pack = new(storage) Unk_CoverActionPack(frame,level,info,~0u);
                        pack->field_b4_2 = 1;
                        Unk_ApRegisterParams params;
                        params.pLevel = level;
                        params.m_bindSpawnerId = cover->bindId;
                        params.m_yThreshold = 1.0f;
                        params.m_offset = pack->m_offset;
                        // 0x7e7660 is also used for packs, via the intrusive link at +0xa0.
                        if (pack->TryRegisterSelf(params))
                            sub_07e7660(pObj,reinterpret_cast<Process*>(pack));
                        else
                            pack->~Unk_CoverActionPack();
                    }
                }
                sub_08a0350(self);
                if (meshes.m_size && PlatformRoot(pObj)) {
                    sub_07e32e0(pObj,pObj,PlatformRoot(pObj));
                    sub_0896960(&g_167b580);
                }
            }
            spawner->m_hProcess = saved;
            spawner->m_processId = id;
        }
    }
    sub_08a0350(self);
}

// @func 0x0008a1de0
void sub_08a1de0(Unk_PlatformControl* self, NdGameObject* obj)
{
    sub_08a0350(self);
    if (auto body = self->m_hBody.ToBody()) {
        Locator loc = body->m_loc;
        Locator root = obj->m_boundFrame.GetLocatorWs();
        __m128 rel = UnkQ_Mul(UnkQ_Conj(root.m_rot.m),loc.m_rot.m);
        if (__builtin_fabsf(rel[3]) < 0.99f) {
            if (auto joint = sub_0a6c290(body)) {
                char msg[128];
                sprintf(msg,"Platform: joint index %d is not aligned with the root!",sub_0907c10(joint));
            }
        }
        for (U32 i=0; i<self->m_navMeshes.m_size; ++i)
            if (auto mesh = self->m_navMeshes.m_pData[i])
                sub_0884260(mesh,&loc);
        const Locator& prev = body->m_locPrev;
        __m128 inv = UnkQ_Conj(prev.m_rot.m);
        Locator delta = ComposeLocator(body->m_loc,Locator(
            UnkQ_Rotate(inv,_mm_sub_ps(_mm_setzero_ps(),prev.m_pos.m)),inv));
        for (auto& h : self->m_hRiders) {
            auto rider = static_cast<NdGameObject*>(FromHandle(h));
            if (!rider) continue;
            _mm_lfence();
            reinterpret_cast<U8*>(rider)[0x46] = 1;
            _mm_sfence();
            if (rider->sub_07cdf80().m_handle.ToBody() != body) {
                h.m_pRec = nullptr;
                h.m_id = 0;
            } else {
                rider->vf_408(reinterpret_cast<U64>(&delta));
            }
        }
    }
    sub_08a0350(self);
}
