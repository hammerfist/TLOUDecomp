// shared/src/ndlib/anim/anim-control.cpp (TU 1114, 0x9f8350..0x9fba83, 101 functions).
// Reconstruction by o55-ndanim-19.  Path from the assert strings (unique-cpp-path-string).
//
// The animation control: a 0x290-byte object (layout Unk_AnimCtrl in unk/anim-layer.h) that owns
// the layer entries of one animated object (simple / state / pose / snapshot / command-generator
// layers, 0x20-byte entries at +0x28), the anim table (+0x58) and tree table (+0x278) used for
// lookups, the overlay set (+0x48), and the DC anim actor (+0x38) with its three type-factory
// blocks (+0x40).  All functions take the control as `void* pAnimControl`, as the existing
// declarations of their callers do.
//
// Names with image evidence (assert function names / expressions): EnableAsyncUpdate,
// DisableAsyncUpdate, IsAsyncUpdateEnabled, GetSkeleton, GetArtItemSkel, AllocateOverlays,
// AnimActorInfo / AnimInstanceInfo / AnimTopInfo (type names); GetJointCache (0x9f88d0,
// 0x9f8930), LookupAnimCached (0x9f9680, 0x9f9790), GetLayerByIndex (0x9fa8d0, 0x9faa30,
// 0x9faab0, 0x9fac10) are recorded in notes only, the placeholders being used by callers.
// m_pAnimData, m_numLayers, m_pAnimOverlays come from assert texts.
//
// Layer lookup idioms (inlined everywhere in the original, written here as the helpers below):
//   GetLayerOfType: id 0 -> NULL; the first active entry with that id, its layer if of the type.
//   ReuseTyped:     an inactive entry of the type whose id is 0 (claimed: id, priority) or equal.
//   Reactivate:     an inactive entry with that id (type not checked).
// Const lookups by id never check the type (0x9fab20, 0x9fab70, 0x9fabc0, 0x9fac90, 0x9face0,
// 0x9fad30: six identical bodies).
//
// BeginStep, debug printing and command generation reconstructed by pending5.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/process.h"       // Unk_ProcessFromHandle, g_1769bb0, sub_0a7a0e0, StringToStringId, sub_0beb8e0
#include "unk/cutscene.h"      // Unk_Tu1126Array, sub_0a0cbe0 / sub_0a0cbf0 / sub_0a0cc40
#include "unk/ndlib-util.h"    // g_1a89ce8, sub_0bec020, sub_0bec0c0
#include "unk/script.h"        // LookupPointerOrDefault, LookupPointerInModule
#include "unk/startup.h"       // g_1524d10 (anim options)
#include "unk/anim-layer.h"

#define ANIM_CONTROL_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/anim/anim-control.cpp"

static_assert(sizeof(Unk_AnimCtrlLayerEntry) == 0x20, "size");
static_assert(sizeof(Unk_AnimCtrl) == 0x290, "size");
static_assert(sizeof(Unk_AnimCtrlInfo) == 0x30, "size");
static_assert(sizeof(Unk_AnimStateLayerParams) == 0x38, "size");
static_assert(offsetof(Unk_AnimCtrl, m_treeTable) == 0x278, "offset");
static_assert(offsetof(Unk_AnimActorDc, m_defaultState) == 0x98, "offset");

// @func 0x009f8350 sym=_ZL11sub_09f8350PcmPKcz
// @func 0x009f8410 sym=_ZL11sub_09f8410PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09f8350, sub_09f8410)

// g_animOptions.m_validateCachedAnimLookups [N assert text]: byte +0xd1 of g_1524d10.  [V 0x9f9694]
static inline bool AnimCtrl_ValidateCachedLookups()
{
    return g_1524d10[0xd1] != 0;
}

static inline Unk_AnimCtrl* AnimCtrl(void* p) { return (Unk_AnimCtrl*)p; }
static inline const Unk_AnimCtrl* AnimCtrl(const void* p) { return (const Unk_AnimCtrl*)p; }
static inline Unk_AnimTable* AnimCtrl_Table(Unk_AnimCtrl* self) { return (Unk_AnimTable*)self->m_table; }

// State layer +0x500: the control's m_50 (inside the padding of Unk_AnimStateLayer). [V 0x9f9607]
static inline void AnimCtrl_SetState500(AnimLayer* pLayer, const uint32_t* p)
{
    *(const uint32_t**)((char*)pLayer + 0x500) = p;
}

// Virtual slots of the layers that unk/anim-layer.h does not declare with these signatures; the
// original calls them through the vtable.  [V]
typedef uint32_t (*Unk_AnimLayerSlot3Fn)(AnimLayer* pLayer);                          // +0x18: 32-bit result (0x9fb11e)
typedef void     (*Unk_AnimLayerSlot7Fn)(AnimLayer* pLayer, void* pCtrl, float dt);    // +0x38 (0x9faecc)
typedef void     (*Unk_AnimLayerSlot10Fn)(AnimLayer* pLayer, uint32_t id, uint32_t mode, const Unk_AnimActorDc* pActor);   // +0x50 (0x9f8c41)

static inline void** AnimCtrl_VTable(AnimLayer* pLayer)
{
    return *(void***)pLayer;
}

// Allocation the constructor runs on without a NULL test (the pose / snapshot layers are
// allocated with 0x58 bytes [V 0x9f8c74], more than their declared classes).  [I helper]
struct Unk_AnimCtrlMem { void* m_p; };
inline void* operator new(size_t, Unk_AnimCtrlMem mem) { return mem.m_p; }

// Owner process id of the anim data when its handle is live, else 0 (no access hooks). [V 0x9f8b74]
static inline uint32_t AnimCtrl_OwnerId(const Unk_AnimData* pAnim)
{
    const Unk_ProcessHandleRec* pRec = (const Unk_ProcessHandleRec*)pAnim->m_hOwnerRec;
    uint32_t id;
    if (pRec == NULL || (id = pAnim->m_hOwnerId) == 0 || pRec->m_pProcess == NULL || pRec->m_pProcess->field_8c != id)
        return 0;
    return id;
}

// Relocate one pointer when it lies in [lo, hi).
template <typename T>
static inline void AnimCtrl_Relocate(T*& p, int64_t delta, uintptr_t lo, uintptr_t hi)
{
    char* q = (char*)p;
    if (q < (char*)hi && q >= (char*)lo && q)
        p = (T*)(q + delta);
}

// First active entry with id `id`: its layer (may be NULL), or NULL.
static inline AnimLayer* AnimCtrl_FindActive(const Unk_AnimCtrl* self, uint32_t id)
{
    for (uint64_t i = 0; i < self->m_numLayers; i++) {
        if (self->m_pLayers[i].m_active && self->m_pLayers[i].m_id == id)
            return self->m_pLayers[i].m_pLayer;
    }
    return NULL;
}

static inline AnimLayer* AnimCtrl_GetLayerOfType(const Unk_AnimCtrl* self, uint32_t id, uint32_t type)
{
    if (id == 0)
        return NULL;
    AnimLayer* pLayer = AnimCtrl_FindActive(self, id);
    if (pLayer && pLayer->m_type == type)
        return pLayer;
    return NULL;
}

static inline AnimLayer* AnimCtrl_GetLayer(const Unk_AnimCtrl* self, uint32_t id)
{
    if (id == 0)
        return NULL;
    return AnimCtrl_FindActive(self, id);
}

static inline AnimLayer* AnimCtrl_ReuseTyped(Unk_AnimCtrl* self, uint32_t type, uint32_t id, uint32_t priority)
{
    for (uint64_t i = 0; i < self->m_numLayers; i++) {
        Unk_AnimCtrlLayerEntry* e = &self->m_pLayers[i];
        AnimLayer* pLayer;
        if (!e->m_active && (pLayer = e->m_pLayer) != NULL && pLayer->m_type == type) {
            if (e->m_id == 0) {
                e->m_id = id;
                e->m_active = 1;
                self->m_pLayers[i].m_priority = priority;
                return pLayer;
            }
            if (e->m_id == id) {
                e->m_active = 1;
                return pLayer;
            }
        }
    }
    return NULL;
}

static inline AnimLayer* AnimCtrl_Reactivate(Unk_AnimCtrl* self, uint32_t id)
{
    for (uint64_t i = 0; i < self->m_numLayers; i++) {
        Unk_AnimCtrlLayerEntry* e = &self->m_pLayers[i];
        AnimLayer* pLayer;
        if (!e->m_active && (pLayer = e->m_pLayer) != NULL && e->m_id == id) {
            e->m_active = 1;
            return pLayer;
        }
    }
    return NULL;
}

static inline void AnimCtrl_ReleaseEntry(Unk_AnimCtrlLayerEntry* e)
{
    e->m_active = 0;
    e->m_id = 0;
    e->m_priority = 0x7fffffff;
}

// Remapped name through the overlays, when there are any.
static inline uint32_t AnimCtrl_Remap(const Unk_AnimCtrl* self, uint32_t name)
{
    if (self->m_pAnimOverlays)
        name = self->m_pAnimOverlays->sub_09eea90(name);
    return name;
}

// Random value written into the first info block after a reset / step. [V 0x9f941c, 0x9faf18]
static inline void AnimCtrl_RandomizeInfo(Unk_AnimCtrl* self)
{
    Unk_AnimCtrlInfo00* p;
    if (self->m_pInfo && (p = self->m_pInfo->m_p00) != NULL)
        p->m_0c = sub_0c6f700() + 0.0f;   // INFERRED: a range [0, 1) folded to rand + 0
}

// ---------------------------------------------------------------------------
// Type registration (static initialiser 0x9fb990).
// ---------------------------------------------------------------------------

// @func 0x009f8530 sym=_ZL25AnimActorInfo_TypeFactoryPvS_
// Name: DB 'AnimActorInfo::$TypeFactory' [string-evidence].  No constructor: memory only.
__attribute__((used)) static void* AnimActorInfo_TypeFactory(void* a, void* pMem)
{
    (void)a;
    if (pMem)
        return pMem;
    return operator new(0x70);
}

// @func 0x009f8550 sym=_ZL28AnimInstanceInfo_TypeFactoryPvS_
// Name: DB 'AnimInstanceInfo::$TypeFactory' [string-evidence].
__attribute__((used)) static void* AnimInstanceInfo_TypeFactory(void* a, void* pMem)
{
    (void)a;
    if (pMem)
        return pMem;
    return operator new(4);
}

// @func 0x009f8570 sym=_ZL23AnimTopInfo_TypeFactoryPvS_
// Name: DB 'AnimTopInfo::$TypeFactory' [string-evidence].
__attribute__((used)) static void* AnimTopInfo_TypeFactory(void* a, void* pMem)
{
    (void)a;
    if (pMem)
        return pMem;
    return operator new(0x40);
}

// @func 0x009f8590
// Defaults of the state layer parameters.  6 callers (game code).
void sub_09f8590(Unk_AnimStateLayerParams* pParams)
{
    pParams->m_mode = 1;
    pParams->m_priority = 0x7fffffff;
    pParams->m_08 = 1;
    pParams->m_0c = 1;
    pParams->m_10 = 0;
    pParams->m_seed = 0;
    pParams->m_20 = 0;
    pParams->m_28 = 0;
    pParams->m_2c = 0;
    pParams->m_2e[0] = 0;
    pParams->m_2e[1] = 0;
    pParams->m_2e[2] = 0;
    pParams->m_2e[3] = 0;
    pParams->m_2e[4] = 0;
    pParams->m_2e[5] = 0;
    pParams->m_2e[6] = 0;
    pParams->m_2e[7] = 0;
    pParams->m_36 = 2;
}

// @func 0x009f85d0
// Constructor (m_maxLayers and m_pLayers are left unset).
void sub_09f85d0(void* pAnimControl)
{
    Unk_AnimCtrl* self = AnimCtrl(pAnimControl);
    sub_0a0cbe0((Unk_Tu1126Array*)self->m_00);
    self->m_pAnimData = NULL;
    self->m_numLayers = 0;
    self->m_layerTypes = 0;
    self->m_actorId = 0;
    self->m_pActor = NULL;
    self->m_pInfo = NULL;
    self->m_pAnimOverlays = NULL;
    self->m_50 = NULL;
    sub_09d79c0(AnimCtrl_Table(self));
    new (Unk_AnimCtrlMem{&self->m_treeTable}) Unk_AnimTreeTable();
    self->m_288 = 0;
    self->m_28a = 0;
}

// @func 0x009f8630
// Init: anim data, table for the skeleton, the owner's anim bucket, `a` for the +0x00 array and
// room for `numLayers` entries (rounded up to 4, low byte only [V and 0xfc]).  Returns 0.
uint32_t sub_09f8630(void* pAnimControl, Unk_AnimData* pAnim, const Unk_AnimSkelInfo* pSkel, uint32_t a,
                     uint32_t numLayers)
{
    Unk_AnimCtrl* self = AnimCtrl(pAnimControl);
    self->m_pAnimData = pAnim;
    sub_09d7a00(AnimCtrl_Table(self), *(const uint32_t*)((const char*)pSkel + 0x50),
                *(const uint32_t*)((const char*)pSkel->m_28 + 4));
    Unk_AnimData* pData = self->m_pAnimData;
    if (Process* pOwner = Unk_ProcessFromHandle((Unk_ProcessHandleRec*)pData->m_hOwnerRec, pData->m_hOwnerId)) {
        uint32_t bucket = sub_0a7a0e0(&g_1769bb0, pOwner);
        if (bucket != 8)
            ChangeBucket((Unk_AnimMgr*)g_172ad80, self->m_pAnimData, bucket);
    }
    sub_0a0cbf0((Unk_Tu1126Array*)self->m_00, a);
    self->m_maxLayers = (uint8_t)((numLayers + 3) & ~3u);
    self->m_pLayers = (Unk_AnimCtrlLayerEntry*)sub_0c810b0((uint64_t)self->m_maxLayers * 0x20, 0x10);
    memset(self->m_pLayers, 0, (uint64_t)self->m_maxLayers * 0x20);
    return 0;
}

// @func 0x009f8750
// Name: EnableAsyncUpdate [string-evidence].
void EnableAsyncUpdate(void* pAnimControl, uint32_t mask)
{
    Unk_AnimCtrl* self = AnimCtrl(pAnimControl);
    RECON_ASSERT(self->m_pAnimData, "m_pAnimData", ANIM_CONTROL_FILE, "EnableAsyncUpdate", 0x79);
    self->m_pAnimData->m_flags |= mask;
}

// @func 0x009f87b0
// Name: DisableAsyncUpdate [string-evidence].
void DisableAsyncUpdate(void* pAnimControl, uint32_t mask)
{
    Unk_AnimCtrl* self = AnimCtrl(pAnimControl);
    RECON_ASSERT(self->m_pAnimData, "m_pAnimData", ANIM_CONTROL_FILE, "DisableAsyncUpdate", 0x80);
    self->m_pAnimData->m_flags &= ~mask;
}

// @func 0x009f8810
// Name: IsAsyncUpdateEnabled [string-evidence].
bool IsAsyncUpdateEnabled(void* pAnimControl, uint32_t mask)
{
    Unk_AnimCtrl* self = AnimCtrl(pAnimControl);
    RECON_ASSERT(self->m_pAnimData, "m_pAnimData", ANIM_CONTROL_FILE, "IsAsyncUpdateEnabled", 0x87);
    return (self->m_pAnimData->m_flags & mask) != 0;
}

// @func 0x009f8870
// Name: GetSkeleton [string-evidence].
void* GetSkeleton(void* pAnimControl)
{
    Unk_AnimCtrl* self = AnimCtrl(pAnimControl);
    RECON_ASSERT(self->m_pAnimData, "m_pAnimData", ANIM_CONTROL_FILE, "GetSkeleton", 0x8e);
    return self->m_pAnimData->m_pSkelInfo->m_28;
}

// @func 0x009f88d0
// GetJointCache [assert function name; placeholder kept for the callers].
void* sub_09f88d0(void* pAnimControl)
{
    Unk_AnimCtrl* self = AnimCtrl(pAnimControl);
    RECON_ASSERT(self->m_pAnimData, "m_pAnimData", ANIM_CONTROL_FILE, "GetJointCache", 0x95);
    return &self->m_pAnimData->m_28;
}

// @func 0x009f8930
// GetJointCache, const variant [assert function name].
const void* sub_09f8930(const void* pAnimControl)
{
    const Unk_AnimCtrl* self = AnimCtrl(pAnimControl);
    RECON_ASSERT(self->m_pAnimData, "m_pAnimData", ANIM_CONTROL_FILE, "GetJointCache", 0x9c);
    return &self->m_pAnimData->m_28;
}

// @func 0x009f8990
// Name: GetArtItemSkel [string-evidence].
const Unk_AnimSkelInfo* GetArtItemSkel(void* pAnimControl)
{
    Unk_AnimCtrl* self = AnimCtrl(pAnimControl);
    RECON_ASSERT(self->m_pAnimData, "m_pAnimData", ANIM_CONTROL_FILE, "GetArtItemSkel", 0xa3);
    return self->m_pAnimData->m_pSkelInfo;
}

// @func 0x009f89f0
// Append a layer entry (no capacity check).  No callers: inlined by the layer creators below.
void sub_09f89f0(void* pAnimControl, AnimLayer* pLayer, uint32_t type, uint32_t id, uint32_t priority)
{
    Unk_AnimCtrl* self = AnimCtrl(pAnimControl);
    Unk_AnimCtrlLayerEntry* e = &self->m_pLayers[self->m_numLayers++];
    e->m_pLayer = pLayer;
    e->m_id = id;
    e->m_type = type;
    e->m_priority = priority;
    e->m_active = 0;
    self->m_layerTypes |= type;
}

// @func 0x009f8ac0
// Overlay snapshot of the overlays, or NULL (same body as 0x9fb980).
Unk_AnimOverlay* sub_09f8ac0(void* pAnimControl)
{
    Unk_AnimCtrl* self = AnimCtrl(pAnimControl);
    return self->m_pAnimOverlays ? self->m_pAnimOverlays->m_pOverlaySnapshot : NULL;
}

// @func 0x009f8a20
// Create a simple layer (type 1) with `numInstances` instances and set it up.
void sub_09f8a20(void* pAnimControl, uint32_t id, uint32_t blendMode, uint32_t priority, uint32_t numInstances)
{
    Unk_AnimCtrl* self = AnimCtrl(pAnimControl);
    Unk_AnimSimpleLayer* pLayer = new (Unk_AlignedNewTag{0x10})
        Unk_AnimSimpleLayer(self->m_table, sub_09f8ac0(self), numInstances);
    sub_09f89f0(self, pLayer, 1, id, priority);
    pLayer->Setup(id, blendMode);
}

// @func 0x009f8ad0
// Create an unnamed simple layer (id 0, priority 0x7fffffff), not set up.
void sub_09f8ad0(void* pAnimControl, uint32_t numInstances)
{
    Unk_AnimCtrl* self = AnimCtrl(pAnimControl);
    Unk_AnimSimpleLayer* pLayer = new (Unk_AlignedNewTag{0x10})
        Unk_AnimSimpleLayer(self->m_table, sub_09f8ac0(self), numInstances);
    sub_09f89f0(self, pLayer, 1, 0, 0x7fffffff);
}

// @func 0x009f8b50
// Create a state layer (type 2, 0x550 bytes) from pParams; the seed defaults to owner id +
// layer id.  A named layer is then set up through slot 10.
void sub_09f8b50(void* pAnimControl, uint32_t id, const Unk_AnimStateLayerParams* pParams)
{
    Unk_AnimCtrl* self = AnimCtrl(pAnimControl);
    uint32_t seed = id;
    if (self->m_pAnimData)
        seed = AnimCtrl_OwnerId(self->m_pAnimData) + id;
    Unk_AnimStateLayerParams params = *pParams;
    if (pParams->m_seed != 0)
        seed = pParams->m_seed;
    params.m_seed = seed;
    Unk_AnimStateLayer* pLayer = (Unk_AnimStateLayer*)operator new(0x550);
    sub_09cc200(pLayer, AnimCtrl_Table(self), &self->m_treeTable, self->m_pInfo, sub_09f8ac0(self), &params);
    sub_09f89f0(self, pLayer, 2, id, pParams->m_priority);
    if (id != 0)
        ((Unk_AnimLayerSlot10Fn)AnimCtrl_VTable(pLayer)[10])(pLayer, id, pParams->m_mode, self->m_pActor);
}

// @func 0x009f8c60
// Create a pose layer (type 4) and set it up (base AnimLayer::Setup, called directly).
void sub_09f8c60(void* pAnimControl, uint32_t id, uint32_t blendMode, uint32_t priority)
{
    Unk_AnimCtrl* self = AnimCtrl(pAnimControl);
    AnimPoseLayer* pLayer = new (Unk_AnimCtrlMem{sub_0c81090(0x58, 0x10)}) AnimPoseLayer(self->m_table, sub_09f8ac0(self));
    sub_09f89f0(self, pLayer, 4, id, priority);
    pLayer->AnimLayer::Setup(id, blendMode);
}

// @func 0x009f8d00
// Create an unnamed pose layer.
void sub_09f8d00(void* pAnimControl)
{
    Unk_AnimCtrl* self = AnimCtrl(pAnimControl);
    AnimPoseLayer* pLayer = new (Unk_AnimCtrlMem{sub_0c81090(0x58, 0x10)}) AnimPoseLayer(self->m_table, sub_09f8ac0(self));
    sub_09f89f0(self, pLayer, 4, 0, 0x7fffffff);
}

// @func 0x009f8d80
// Create a snapshot layer (type 8) and set it up (base AnimLayer::Setup).
void sub_09f8d80(void* pAnimControl, uint32_t id, uint32_t blendMode, uint32_t priority)
{
    Unk_AnimCtrl* self = AnimCtrl(pAnimControl);
    AnimSnapshotLayer* pLayer = new (Unk_AnimCtrlMem{sub_0c81090(0x58, 0x10)})
        AnimSnapshotLayer(self->m_table, sub_09f8ac0(self));
    sub_09f89f0(self, pLayer, 8, id, priority);
    pLayer->AnimLayer::Setup(id, blendMode);
}

// @func 0x009f8e20
// Create an unnamed snapshot layer.
void sub_09f8e20(void* pAnimControl)
{
    Unk_AnimCtrl* self = AnimCtrl(pAnimControl);
    AnimSnapshotLayer* pLayer = new (Unk_AnimCtrlMem{sub_0c81090(0x58, 0x10)})
        AnimSnapshotLayer(self->m_table, sub_09f8ac0(self));
    sub_09f89f0(self, pLayer, 8, 0, 0x7fffffff);
}

// @func 0x009f8ea0
// Create a command-generator layer (type 0x10) and set it up (base AnimLayer::Setup).
void sub_09f8ea0(void* pAnimControl, uint32_t id, uint32_t blendMode, uint32_t priority)
{
    Unk_AnimCtrl* self = AnimCtrl(pAnimControl);
    AnimCmdGeneratorLayer* pLayer = new AnimCmdGeneratorLayer(self->m_table, sub_09f8ac0(self));
    sub_09f89f0(self, pLayer, 0x10, id, priority);
    pLayer->AnimLayer::Setup(id, blendMode);
}

// @func 0x009f8f30
// Create an unnamed command-generator layer.
void sub_09f8f30(void* pAnimControl)
{
    Unk_AnimCtrl* self = AnimCtrl(pAnimControl);
    AnimCmdGeneratorLayer* pLayer = new AnimCmdGeneratorLayer(self->m_table, sub_09f8ac0(self));
    sub_09f89f0(self, pLayer, 0x10, 0, 0x7fffffff);
}

// @func 0x009f8fa0
// Set the DC anim actor `actorId` and copy its three typed blocks into new type-factory
// instances.  0 on success (also for id 0), 0xcf60001 when the actor is not found, 0xcf10002
// when a type or block is missing or mismatched.  Error meanings [I].
uint32_t sub_09f8fa0(void* pAnimControl, uint32_t actorId)
{
    Unk_AnimCtrl* self = AnimCtrl(pAnimControl);
    if (actorId == 0)
        return 0;
    const Unk_AnimActorDc* pActor = (const Unk_AnimActorDc*)LookupPointerOrDefault(actorId, NULL);
    if (pActor == NULL)
        return 0xcf60001;
    self->m_actorId = actorId;
    self->m_pActor = pActor;
    void* p0 = sub_0bec020(&g_1a89ce8, pActor->m_typeId0, NULL, NULL);
    if (p0 == NULL)
        return 0xcf10002;
    void* p1 = sub_0bec020(&g_1a89ce8, self->m_pActor->m_typeId1, NULL, NULL);
    if (p1 == NULL)
        return 0xcf10002;
    void* p2 = sub_0bec020(&g_1a89ce8, self->m_pActor->m_typeId2, NULL, NULL);
    if (p2 == NULL)
        return 0xcf10002;
    const Unk_AnimActorDc* a = self->m_pActor;
    if (a->m_pData0 == NULL || a->m_pData1 == NULL || a->m_pData2 == NULL)
        return 0xcf10002;
    if (*a->m_pData0 != a->m_18 || *a->m_pData1 != a->m_38 || *a->m_pData2 != a->m_58)
        return 0xcf10002;
    Unk_AnimCtrlInfo* pInfo = (Unk_AnimCtrlInfo*)operator new(0x30);
    self->m_pInfo = pInfo;
    pInfo->m_p00 = (Unk_AnimCtrlInfo00*)p0;
    pInfo->m_p08 = p1;
    pInfo->m_p10 = (Unk_9fa7b0_Data*)p2;
    self->m_pInfo->m_size00 = (int32_t)sub_0bec0c0(&g_1a89ce8, a->m_typeId0);
    self->m_pInfo->m_size08 = (int32_t)sub_0bec0c0(&g_1a89ce8, self->m_pActor->m_typeId1);
    self->m_pInfo->m_size10 = (int32_t)sub_0bec0c0(&g_1a89ce8, self->m_pActor->m_typeId2);
    memcpy(p0, self->m_pActor->m_pData0, self->m_pInfo->m_size00);
    memcpy(p1, self->m_pActor->m_pData1, self->m_pInfo->m_size08);
    memcpy(p2, self->m_pActor->m_pData2, self->m_pInfo->m_size10);
    return 0;
}

// Simple layer `id`: the active one, else an inactive simple layer claimed for it; set up with
// blendMode.  NULL when there is none.
static inline AnimLayer* AnimCtrl_SimpleLayer(Unk_AnimCtrl* self, uint32_t id, uint32_t blendMode, uint32_t priority)
{
    AnimLayer* pLayer = AnimCtrl_GetLayerOfType(self, id, 1);
    if (pLayer == NULL) {
        pLayer = AnimCtrl_ReuseTyped(self, 1, id, priority);
        if (pLayer == NULL)
            return NULL;
    }
    pLayer->Setup(id, blendMode);
    return pLayer;
}

// @func 0x009f9460
AnimLayer* sub_09f9460(void* pAnimControl, uint32_t id, uint32_t blendMode, uint32_t priority)
{
    return AnimCtrl_SimpleLayer(AnimCtrl(pAnimControl), id, blendMode, priority);
}

// @func 0x009f9540
// State layer `id`: the active one, else an inactive state layer claimed for it (which gets
// m_50); set up through slot 10.
AnimLayer* sub_09f9540(void* pAnimControl, uint32_t id, uint32_t blendMode, uint32_t priority)
{
    Unk_AnimCtrl* self = AnimCtrl(pAnimControl);
    AnimLayer* pLayer = AnimCtrl_GetLayerOfType(self, id, 2);
    if (pLayer == NULL) {
        pLayer = AnimCtrl_ReuseTyped(self, 2, id, priority);
        if (pLayer == NULL)
            return NULL;
        AnimCtrl_SetState500(pLayer, self->m_50);
    }
    ((Unk_AnimLayerSlot10Fn)AnimCtrl_VTable(pLayer)[10])(pLayer, id, blendMode, self->m_pActor);
    return pLayer;
}

// @func 0x009f9160
// Reset to the base state: the simple layers 0x2dcf3713 (priority 5) and 0xd7d78739 (6) are
// faded out at once, the base state layer 0x7339d08c (priority 0xe) starts `stateId` (the
// actor's default state when 0) at full fade.  Returns 0.
uint32_t sub_09f9160(void* pAnimControl, uint32_t stateId)
{
    Unk_AnimCtrl* self = AnimCtrl(pAnimControl);
    AnimLayer* pA = AnimCtrl_SimpleLayer(self, 0x2dcf3713, 1, 5);
    AnimLayer* pB = AnimCtrl_SimpleLayer(self, 0xd7d78739, 1, 6);
    if (pA)
        sub_09f5120(pA, 0.0f, 0.0f, 1);
    if (pB)
        sub_09f5120(pB, 0.0f, 0.0f, 1);
    Unk_AnimStateLayer* pBase = (Unk_AnimStateLayer*)sub_09f9540(self, 0x7339d08c, 1, 0xe);
    const uint32_t* pState = stateId != 0 ? &stateId : &self->m_pActor->m_defaultState;
    uint32_t state = *pState;
    Unk_AnimFadeParams params;
    params.m_a0 = 0.0f;
    params.m_a4 = 0.0f;
    params.m_a8 = 0.0f;
    params.m_c8 = 1;
    params.m_hasApRef = 0;
    params.m_c9_9 = 0;
    sub_09cd0d0(pBase, state, &params);
    sub_09f5120(pBase, 1.0f, 0.0f, 1);
    AnimCtrl_RandomizeInfo(self);
    return 0;
}

// @func 0x009f9630
// First info block, or NULL.
void* sub_09f9630(void* pAnimControl)
{
    Unk_AnimCtrl* self = AnimCtrl(pAnimControl);
    return self->m_pInfo ? self->m_pInfo->m_p00 : NULL;
}

// @func 0x009f9640
// &m_table.
void* sub_09f9640(void* pAnimControl)
{
    return AnimCtrl(pAnimControl)->m_table;
}

// @func 0x009f9650
// &m_table (second copy, const variant [I]).
void* sub_09f9650(void* pAnimControl)
{
    return AnimCtrl(pAnimControl)->m_table;
}

// @func 0x009f9660
// &m_treeTable.
void* sub_09f9660(void* pAnimControl)
{
    return &AnimCtrl(pAnimControl)->m_treeTable;
}

// @func 0x009f9670
// &m_treeTable (second copy).
const void* sub_09f9670(const void* pAnimControl)
{
    return &AnimCtrl(pAnimControl)->m_treeTable;
}

// Unk_AnimLookupCache equality ('lookup.Equals(res)' [N]).
static inline bool AnimCtrl_Equals(const Unk_AnimLookupCache& a, const Unk_AnimLookupCache& b)
{
    return a.m_id == b.m_id && a.m_pValue == b.m_pValue && a.m_stamp.m_a == b.m_stamp.m_a &&
           a.m_stamp.m_b == b.m_stamp.m_b;
}

// @func 0x009f9680
// LookupAnimCached [assert function name]: the cached lookup when still valid, else a fresh
// lookup (sub_09d8270, no overlay remap) of the same name; with lookup validation on, a valid
// cache must equal the fresh result.
Unk_AnimLookupCache sub_09f9680(void* pAnimControl, const Unk_AnimLookupCache& lookup)
{
    Unk_AnimCtrl* self = AnimCtrl(pAnimControl);
    if (!AnimCtrl_ValidateCachedLookups() && sub_09bafc0(&lookup))
        return lookup;
    uint32_t id = lookup.m_id;
    // Constructed by sub_09bafb0 only (no Unk_CacheStamp constructor call) [V 0x9f96d4].
    alignas(8) uint8_t buf[sizeof(Unk_AnimLookupCache)];
    Unk_AnimLookupCache& res = *(Unk_AnimLookupCache*)buf;
    sub_09bafb0(&res, id);
    sub_09baff0(&res, sub_09d8270(AnimCtrl_Table(self), id));
    RECON_ASSERT(!AnimCtrl_ValidateCachedLookups() || !sub_09bafc0(&lookup) || AnimCtrl_Equals(lookup, res),
                 "!g_animOptions.m_validateCachedAnimLookups || !lookup.CachedValueValid() || lookup.Equals(res)",
                 ANIM_CONTROL_FILE, "LookupAnimCached", 0x1c2);
    return res;
}

// Unk_AnimTrack equality, in the order the original compares (d, c, a, b, m_10, stamp).
static inline bool AnimCtrl_Equals(const Unk_AnimTrack& a, const Unk_AnimTrack& b)
{
    return a.d == b.d && b.c == a.c && a.a == b.a && a.b == b.b && a.m_10 == b.m_10 &&
           (uint32_t)a.m_18 == (uint32_t)b.m_18 && (uint32_t)(a.m_18 >> 32) == (uint32_t)(b.m_18 >> 32);
}

// @func 0x009f9790
// LookupAnimCached [assert function name], overlay variant: the cached track when still valid
// for the overlays, else the name remapped through the overlay cache and looked up again.
Unk_AnimTrack sub_09f9790(void* pAnimControl, const Unk_AnimTrack& cur)
{
    Unk_AnimCtrl* self = AnimCtrl(pAnimControl);
    Unk_AnimOverlays* pOverlays = self->m_pAnimOverlays;
    if (!AnimCtrl_ValidateCachedLookups() && sub_09bb020(&cur, (const uint32_t* const*)pOverlays))
        return cur;
    Unk_AnimTrack res;
    res.Set(cur.a);
    if (pOverlays) {
        Unk_AnimRemapCache r = pOverlays->sub_09eeae0(*(const Unk_AnimRemapCache*)&cur);   // the cached track's key [V 0x9f9825]
        if (r.m_hash != res.c) {
            if (res.b != r.m_remapped) {
                res.d = r.m_remapped;
                res.m_10 = NULL;
            }
            res.a = r.m_name;
            res.b = r.m_remapped;
            res.c = r.m_hash;
        }
    }
    uint32_t name = res.d;
    Unk_AnimStateSnapshot::Unk_AnimTableKey key = sub_09d81d0(AnimCtrl_Table(self), name);
    const void* pAnim = sub_09d8120(AnimCtrl_Table(self), name);
    sub_09bb070(&res, key.m_name, (void*)pAnim);
    RECON_ASSERT(!AnimCtrl_ValidateCachedLookups() || !sub_09bb020(&cur, (const uint32_t* const*)pOverlays) ||
                     AnimCtrl_Equals(cur, res),
                 "!g_animOptions.m_validateCachedAnimLookups || !lookup.CachedValueValid(pOverlays) || lookup.Equals(res)",
                 ANIM_CONTROL_FILE, "LookupAnimCached", 0x1e1);
    return res;
}

// @func 0x009f9960
// Table key of anim `animId` after the overlay remap.
Unk_AnimIdLookup sub_09f9960(void* pAnimControl, uint32_t animId)
{
    Unk_AnimCtrl* self = AnimCtrl(pAnimControl);
    uint32_t name = AnimCtrl_Remap(self, animId);
    Unk_AnimStateSnapshot::Unk_AnimTableKey k = sub_09d81d0(AnimCtrl_Table(self), name);
    Unk_AnimIdLookup r;
    r.m_animId = k.m_name;
    r.field_04 = k.m_a;
    r.field_08 = k.m_b;
    return r;
}

// @func 0x009f9990
// Same lookup, result discarded; returns "" (a name accessor compiled out of this build [I]).
const char* sub_09f9990(void* pAnimControl, uint32_t animId)
{
    Unk_AnimCtrl* self = AnimCtrl(pAnimControl);
    uint32_t name = AnimCtrl_Remap(self, animId);
    sub_09d81d0(AnimCtrl_Table(self), name);
    return "";
}

// @func 0x009f99d0
// sub_09d8270 on the table, no remap.
const void* sub_09f99d0(void* pAnimControl, uint32_t animId)
{
    return sub_09d8270(AnimCtrl_Table(AnimCtrl(pAnimControl)), animId);
}

// @func 0x009f99e0
// Anim `id` after the overlay remap.
Unk_9f99e0_Entry* sub_09f99e0(void* pAnimControl, uint32_t id)
{
    Unk_AnimCtrl* self = AnimCtrl(pAnimControl);
    uint32_t name = AnimCtrl_Remap(self, id);
    return (Unk_9f99e0_Entry*)sub_09d8120(AnimCtrl_Table(self), name);
}

// @func 0x009f9a10
// Anim `id`, no remap.
Unk_9f99e0_Entry* sub_09f9a10(void* pAnimControl, uint32_t id)
{
    return (Unk_9f99e0_Entry*)sub_09d8120(AnimCtrl_Table(AnimCtrl(pAnimControl)), id);
}

// @func 0x009f9a20
// sub_09d8300 on the table, no remap.
const void* sub_09f9a20(void* pAnimControl, uint32_t id)
{
    return sub_09d8300(AnimCtrl_Table(AnimCtrl(pAnimControl)), id);
}

// @func 0x009f9a30
// Relocate: the info block and its blocks, the overlays, every layer (all m_maxLayers slots),
// the entry array, the +0x00 array and both tables.
void sub_09f9a30(void* pAnimControl, int64_t delta, uintptr_t lo, uintptr_t hi)
{
    Unk_AnimCtrl* self = AnimCtrl(pAnimControl);
    if (self->m_pInfo) {
        AnimCtrl_Relocate(self->m_pInfo->m_p00, delta, lo, hi);
        AnimCtrl_Relocate(self->m_pInfo->m_p08, delta, lo, hi);
        AnimCtrl_Relocate(self->m_pInfo->m_p10, delta, lo, hi);
        AnimCtrl_Relocate(self->m_pInfo, delta, lo, hi);
    }
    if (self->m_pAnimOverlays) {
        self->m_pAnimOverlays->sub_09eeb80(delta, lo, hi);
        AnimCtrl_Relocate(self->m_pAnimOverlays, delta, lo, hi);
    }
    for (uint32_t i = 0; i < self->m_maxLayers; i++) {
        if (AnimLayer* pLayer = self->m_pLayers[i].m_pLayer) {
            AnimLayer*& rLayer = self->m_pLayers[i].m_pLayer;
            pLayer->Relocate(delta, lo, hi);
            AnimCtrl_Relocate(rLayer, delta, lo, hi);
        }
    }
    AnimCtrl_Relocate(self->m_pLayers, delta, lo, hi);
    sub_0a0cc40((Unk_Tu1126Array*)self->m_00, delta, lo, hi);
    sub_09d80b0(AnimCtrl_Table(self), delta, lo, hi);
    self->m_treeTable.Relocate(delta, lo, hi);
}

// @func 0x009f9bd0
// Claim an inactive layer of `type` for `id` (an unnamed one gets id and priority).
AnimLayer* sub_09f9bd0(void* pAnimControl, uint32_t type, uint32_t id, uint32_t priority)
{
    Unk_AnimCtrl* self = AnimCtrl(pAnimControl);
    for (uint32_t i = 0; i < self->m_numLayers; i++) {
        Unk_AnimCtrlLayerEntry* e = &self->m_pLayers[i];
        AnimLayer* pLayer;
        if (!e->m_active && (pLayer = e->m_pLayer) != NULL && pLayer->m_type == type) {
            if (e->m_id == 0) {
                e->m_id = id;
                e->m_active = 1;
                self->m_pLayers[i].m_priority = priority;
                return pLayer;
            }
            if (e->m_id == id) {
                e->m_active = 1;
                return pLayer;
            }
        }
    }
    return NULL;
}

// @func 0x009f9c40
// Reactivate the inactive layer `id` (any type).
AnimLayer* sub_09f9c40(void* pAnimControl, uint32_t id)
{
    Unk_AnimCtrl* self = AnimCtrl(pAnimControl);
    for (uint32_t i = 0; i < self->m_numLayers; i++) {
        Unk_AnimCtrlLayerEntry* e = &self->m_pLayers[i];
        AnimLayer* pLayer;
        if (!e->m_active && (pLayer = e->m_pLayer) != NULL && e->m_id == id) {
            e->m_active = 1;
            return pLayer;
        }
    }
    return NULL;
}

// @func 0x009f9c90
// Simple layer `id`, reactivating it when inactive.
AnimLayer* sub_09f9c90(void* pAnimControl, uint32_t id)
{
    Unk_AnimCtrl* self = AnimCtrl(pAnimControl);
    if (AnimLayer* pLayer = AnimCtrl_GetLayerOfType(self, id, 1))
        return pLayer;
    return AnimCtrl_Reactivate(self, id);
}

// @func 0x009f9d20
// Active simple layer `id`, or NULL.
Unk_AnimSimpleLayer* sub_09f9d20(void* pAnimControl, uint32_t layerId)
{
    // Q14: type test into a result local; the original returns NULL from it separately.
    AnimLayer* pLayer = AnimCtrl_GetLayer(AnimCtrl(pAnimControl), layerId);
    Unk_AnimSimpleLayer* pResult = NULL;
    if (pLayer != NULL && pLayer->m_type == 1)
        pResult = (Unk_AnimSimpleLayer*)pLayer;
    return pResult;
}

// Fade parameters for a state started from a DC record: the inlined constructor, a fresh
// reference frame, zero times, m_c8 = 1.  [V 0x9f9e62..0x9f9f1b, 0x9fa026..0x9fa0dc]
static inline void AnimCtrl_InitStartParams(Unk_AnimFadeParams* pParams)
{
    alignas(16) uint8_t frame[sizeof(BoundFrame)];
    pParams->m_a0 = 0.0f;
    sub_0a7b8e0((BoundFrame*)frame);
    pParams->m_apRef = *(const BoundFrame*)frame;
    pParams->m_c8 = 1;
    pParams->m_a4 = 0.0f;
    pParams->m_a8 = 0.0f;
    pParams->m_hasApRef = 0;
}

// @func 0x009f9d80
// State layer `id` (reactivated when inactive, then given m_50); when it exists and the actor
// has record `stateId`, start that record on it.
AnimLayer* sub_09f9d80(void* pAnimControl, uint32_t id, uint32_t stateId)
{
    Unk_AnimCtrl* self = AnimCtrl(pAnimControl);
    AnimLayer* pLayer = AnimCtrl_GetLayerOfType(self, id, 2);
    if (pLayer == NULL) {
        pLayer = AnimCtrl_Reactivate(self, id);
        if (pLayer)
            AnimCtrl_SetState500(pLayer, self->m_50);
    }
    const Unk_AnimTreeKeyRecord* pRec = sub_09b4c20((const Unk_AnimTreeKeySource*)self->m_pActor, stateId);
    if (pLayer && pRec) {
        Unk_AnimFadeParams params;
        AnimCtrl_InitStartParams(&params);
        sub_09fcb10((Unk_AnimStateLayer*)pLayer, pRec, &params);
    }
    return pLayer;
}

// @func 0x009f9f40
// State layer `id`, reactivated (and given m_50) when inactive.
AnimLayer* sub_09f9f40(void* pAnimControl, uint32_t id)
{
    Unk_AnimCtrl* self = AnimCtrl(pAnimControl);
    if (AnimLayer* pLayer = AnimCtrl_GetLayerOfType(self, id, 2))
        return pLayer;
    AnimLayer* pLayer = AnimCtrl_Reactivate(self, id);
    if (pLayer)
        AnimCtrl_SetState500(pLayer, self->m_50);
    return pLayer;
}

// @func 0x009f9fe0
// State layer `id` (sub_09f9540), then start the actor's record `state` on it.
AnimLayer* sub_09f9fe0(void* pAnimControl, uint32_t layerId, uint32_t state, uint32_t blendMode, uint32_t priority)
{
    Unk_AnimCtrl* self = AnimCtrl(pAnimControl);
    AnimLayer* pLayer = sub_09f9540(self, layerId, blendMode, priority);
    const Unk_AnimTreeKeyRecord* pRec = sub_09b4c20((const Unk_AnimTreeKeySource*)self->m_pActor, state);
    if (pLayer && pRec) {
        Unk_AnimFadeParams params;
        AnimCtrl_InitStartParams(&params);
        sub_09fcb10((Unk_AnimStateLayer*)pLayer, pRec, &params);
    }
    return pLayer;
}

// @func 0x009fa100
// Active state layer `id`, or NULL.
Unk_AnimStateLayer* sub_09fa100(void* pAnimControl, uint32_t layerId)
{
    // Q14: type test into a result local; the original returns NULL from it separately.
    AnimLayer* pLayer = AnimCtrl_GetLayer(AnimCtrl(pAnimControl), layerId);
    Unk_AnimStateLayer* pResult = NULL;
    if (pLayer != NULL && pLayer->m_type == 2)
        pResult = (Unk_AnimStateLayer*)pLayer;
    return pResult;
}

// Layer `id` of `type` (reactivated when inactive), set up with its own blend mode and pData.
static inline AnimLayer* AnimCtrl_ResumeWithData(Unk_AnimCtrl* self, uint32_t id, uint32_t type, void* pData)
{
    AnimLayer* pLayer = AnimCtrl_GetLayerOfType(self, id, type);
    if (pLayer == NULL) {
        pLayer = AnimCtrl_Reactivate(self, id);
        if (pLayer == NULL)
            return NULL;
    }
    pLayer->Setup(id, sub_09c6e20(pLayer), pData);
    return pLayer;
}

// Layer `id` of `type` (or an inactive one claimed), set up with blendMode and pData.
static inline AnimLayer* AnimCtrl_ClaimWithData(Unk_AnimCtrl* self, uint32_t id, uint32_t type, uint32_t blendMode,
                                                uint32_t priority, void* pData)
{
    AnimLayer* pLayer = AnimCtrl_GetLayerOfType(self, id, type);
    if (pLayer == NULL) {
        pLayer = AnimCtrl_ReuseTyped(self, type, id, priority);
        if (pLayer == NULL)
            return NULL;
    }
    pLayer->Setup(id, blendMode, pData);
    return pLayer;
}

// @func 0x009fa160
// Pose layer `id` resumed with pData.
AnimLayer* sub_09fa160(void* pAnimControl, uint32_t id, void* pData)
{
    return AnimCtrl_ResumeWithData(AnimCtrl(pAnimControl), id, 4, pData);
}

// @func 0x009fa230
// Active pose layer `id`, or NULL.
AnimLayer* sub_09fa230(void* pAnimControl, uint32_t id)
{
    // Q14: type test into a result local; the original returns NULL from it separately.
    AnimLayer* pLayer = AnimCtrl_GetLayer(AnimCtrl(pAnimControl), id);
    AnimLayer* pResult = NULL;
    if (pLayer != NULL && pLayer->m_type == 4)
        pResult = pLayer;
    return pResult;
}

// @func 0x009fa290
// Pose layer `id` (or a claimed one) set up with pData.
AnimLayer* sub_09fa290(void* pAnimControl, uint32_t id, uint32_t blendMode, uint32_t priority, void* pData)
{
    return AnimCtrl_ClaimWithData(AnimCtrl(pAnimControl), id, 4, blendMode, priority, pData);
}

// @func 0x009fa370
// Snapshot layer `id` resumed with pData.
AnimLayer* sub_09fa370(void* pAnimControl, uint32_t id, void* pData)
{
    return AnimCtrl_ResumeWithData(AnimCtrl(pAnimControl), id, 8, pData);
}

// @func 0x009fa440
// Active snapshot layer `id`, or NULL.
AnimLayer* sub_09fa440(void* pAnimControl, uint32_t id)
{
    // Q14: type test into a result local; the original returns NULL from it separately.
    AnimLayer* pLayer = AnimCtrl_GetLayer(AnimCtrl(pAnimControl), id);
    AnimLayer* pResult = NULL;
    if (pLayer != NULL && pLayer->m_type == 8)
        pResult = pLayer;
    return pResult;
}

// @func 0x009fa4a0
// Snapshot layer `id` (or a claimed one) set up with pData.
AnimLayer* sub_09fa4a0(void* pAnimControl, uint32_t id, uint32_t blendMode, uint32_t priority, void* pData)
{
    return AnimCtrl_ClaimWithData(AnimCtrl(pAnimControl), id, 8, blendMode, priority, pData);
}

// @func 0x009fa580
// Command-generator layer `id` resumed with pData.
AnimLayer* sub_09fa580(void* pAnimControl, uint32_t id, void* pData)
{
    return AnimCtrl_ResumeWithData(AnimCtrl(pAnimControl), id, 0x10, pData);
}

// @func 0x009fa650
// Active command-generator layer `id`, or NULL.
AnimLayer* sub_09fa650(void* pAnimControl, uint32_t id)
{
    // Q14: type test into a result local; the original returns NULL from it separately.
    AnimLayer* pLayer = AnimCtrl_GetLayer(AnimCtrl(pAnimControl), id);
    AnimLayer* pResult = NULL;
    if (pLayer != NULL && pLayer->m_type == 0x10)
        pResult = pLayer;
    return pResult;
}

// @func 0x009fa6b0
// Command-generator layer `id` (or a claimed one) set up with pData.
AnimLayer* sub_09fa6b0(void* pAnimControl, uint32_t id, uint32_t blendMode, uint32_t priority, void* pData)
{
    return AnimCtrl_ClaimWithData(AnimCtrl(pAnimControl), id, 0x10, blendMode, priority, pData);
}

// @func 0x009fa790
// The info block (as an integer, as declared for ss-animate.cpp).
uint64_t sub_09fa790(void* pAnimControl)
{
    return (uint64_t)AnimCtrl(pAnimControl)->m_pInfo;
}

// @func 0x009fa7a0
// Second info block, or NULL.
void* sub_09fa7a0(void* pAnimControl)
{
    Unk_AnimCtrl* self = AnimCtrl(pAnimControl);
    return self->m_pInfo ? self->m_pInfo->m_p08 : NULL;
}

// @func 0x009fa7b0
// Third info block, or NULL.
Unk_9fa7b0_Data* sub_09fa7b0(void* pAnimControl)
{
    Unk_AnimCtrl* self = AnimCtrl(pAnimControl);
    return self->m_pInfo ? self->m_pInfo->m_p10 : NULL;
}

// @func 0x009fa7c0
// The DC anim actor.
void* sub_09fa7c0(void* pAnimControl)
{
    return (void*)AnimCtrl(pAnimControl)->m_pActor;
}

// @func 0x009fa7d0
// Active entry `id`, or NULL.
Unk_AnimCtrlLayerEntry* sub_09fa7d0(void* pAnimControl, uint32_t id)
{
    Unk_AnimCtrl* self = AnimCtrl(pAnimControl);
    for (uint32_t i = 0; i < self->m_numLayers; i++) {
        if (self->m_pLayers[i].m_active && self->m_pLayers[i].m_id == id)
            return &self->m_pLayers[i];
    }
    return NULL;
}

// @func 0x009fa810
// Active layer `id` of any type, or NULL.
AnimLayer* sub_09fa810(void* pAnimControl, uint32_t id)
{
    Unk_AnimCtrl* self = AnimCtrl(pAnimControl);
    if (id == 0)
        return NULL;
    for (uint32_t i = 0; i < self->m_numLayers; i++) {
        if (self->m_pLayers[i].m_active && self->m_pLayers[i].m_id == id)
            return self->m_pLayers[i].m_pLayer;
    }
    return NULL;
}

// @func 0x009fa860
// Release the active layer `id`: the layer's slot 8, then the entry is freed.
void sub_09fa860(void* pAnimControl, uint32_t id)
{
    Unk_AnimCtrl* self = AnimCtrl(pAnimControl);
    for (uint64_t i = 0; i < self->m_numLayers; i++) {
        Unk_AnimCtrlLayerEntry* e = &self->m_pLayers[i];
        if (e->m_active && e->m_id == id) {
            if (AnimLayer* pLayer = e->m_pLayer)
                pLayer->vf_40();
            AnimCtrl_ReleaseEntry(e);
            return;
        }
    }
}

// GetLayerByIndex [assert function name and expression], lines 0x38c / 0x3f2.
static inline AnimLayer* AnimCtrl_GetLayerByIndex(const Unk_AnimCtrl* self, int32_t index, int line)
{
    RECON_ASSERT(index >= 0 && (uint32_t)index < self->m_numLayers, "index >= 0 && index < m_numLayers",
                 ANIM_CONTROL_FILE, "GetLayerByIndex", line);
    const Unk_AnimCtrlLayerEntry* e = &self->m_pLayers[index];
    return e->m_active ? e->m_pLayer : NULL;
}

// @func 0x009fa8d0
// GetLayerByIndex [assert function name].
AnimLayer* sub_09fa8d0(void* pAnimControl, int32_t index)
{
    return AnimCtrl_GetLayerByIndex(AnimCtrl(pAnimControl), index, 0x38c);
}

// @func 0x009fa940
// The simple layer whose first active instance plays `name`, or NULL.
AnimLayer* sub_09fa940(void* pAnimControl, uint32_t name)
{
    Unk_AnimCtrl* self = AnimCtrl(pAnimControl);
    for (uint64_t i = 0; i < self->m_numLayers; i++) {
        Unk_AnimCtrlLayerEntry* e = &self->m_pLayers[i];
        if (e->m_active && e->m_type == 1) {
            Unk_AnimSimpleLayer* pLayer = (Unk_AnimSimpleLayer*)e->m_pLayer;
            if (pLayer->m_numActive != 0 && sub_09e1350(pLayer, 0)->m_name == name)
                return pLayer;
        }
    }
    return NULL;
}

// @func 0x009fa9e0
// Active layer `id` of any type, or NULL.
AnimLayer* sub_09fa9e0(void* pAnimControl, uint32_t layerId)
{
    return AnimCtrl_GetLayer(AnimCtrl(pAnimControl), layerId);
}

// @func 0x009faa30
// Simple layer at `index` (GetLayerByIndex inlined), or NULL.
AnimLayer* sub_09faa30(void* pAnimControl, int32_t index)
{
    AnimLayer* pLayer = AnimCtrl_GetLayerByIndex(AnimCtrl(pAnimControl), index, 0x38c);
    if (pLayer && pLayer->m_type == 1)
        return pLayer;
    return NULL;
}

// @func 0x009faab0
// GetLayerByIndex, const variant [assert function name].
const AnimLayer* sub_09faab0(const void* pAnimControl, int32_t index)
{
    return AnimCtrl_GetLayerByIndex(AnimCtrl(pAnimControl), index, 0x3f2);
}

// @func 0x009fab20
// Const layer `id` (no type check).
const AnimLayer* sub_09fab20(const void* pAnimControl, uint32_t layerId)
{
    return AnimCtrl_GetLayer(AnimCtrl(pAnimControl), layerId);
}

// @func 0x009fab70
// Const layer `id` (no type check; second copy).
const AnimLayer* sub_09fab70(const void* pAnimControl, uint32_t layerId)
{
    return AnimCtrl_GetLayer(AnimCtrl(pAnimControl), layerId);
}

// @func 0x009fabc0
// Const "state layer" `id`: no type check in the code [V].
const Unk_AnimStateLayer* sub_09fabc0(const void* pAnimControl, uint32_t layerId)
{
    return (const Unk_AnimStateLayer*)AnimCtrl_GetLayer(AnimCtrl(pAnimControl), layerId);
}

// @func 0x009fac10
// Const state layer at `index` (GetLayerByIndex inlined), or NULL.
const AnimLayer* sub_09fac10(const void* pAnimControl, int32_t index)
{
    const AnimLayer* pLayer = AnimCtrl_GetLayerByIndex(AnimCtrl(pAnimControl), index, 0x3f2);
    if (pLayer && pLayer->m_type == 2)
        return pLayer;
    return NULL;
}

// @func 0x009fac90
// Const layer `id` (no type check).
const AnimLayer* sub_09fac90(const void* pAnimControl, uint32_t layerId)
{
    return AnimCtrl_GetLayer(AnimCtrl(pAnimControl), layerId);
}

// @func 0x009face0
// Const layer `id` (no type check).
const AnimLayer* sub_09face0(const void* pAnimControl, uint32_t layerId)
{
    return AnimCtrl_GetLayer(AnimCtrl(pAnimControl), layerId);
}

// @func 0x009fad30
// Const layer `id` (no type check).
const AnimLayer* sub_09fad30(const void* pAnimControl, uint32_t layerId)
{
    return AnimCtrl_GetLayer(AnimCtrl(pAnimControl), layerId);
}

// @func 0x009fad80
// The base state layer 0x7339d08c, or NULL.
Unk_AnimStateLayer* sub_09fad80(void* pAnimControl)
{
    // Q14: type test into a result local; the original returns NULL from it separately.
    AnimLayer* pLayer = AnimCtrl_GetLayer(AnimCtrl(pAnimControl), 0x7339d08c);
    Unk_AnimStateLayer* pResult = NULL;
    if (pLayer != NULL && pLayer->m_type == 2)
        pResult = (Unk_AnimStateLayer*)pLayer;
    return pResult;
}

// @func 0x009fade0
// The base state layer 0x7339d08c, or NULL (second copy).
void* sub_09fade0(void* pAnimControl)
{
    // Q14: type test into a result local; the original returns NULL from it separately.
    AnimLayer* pLayer = AnimCtrl_GetLayer(AnimCtrl(pAnimControl), 0x7339d08c);
    AnimLayer* pResult = NULL;
    if (pLayer != NULL && pLayer->m_type == 2)
        pResult = pLayer;
    return pResult;
}

// @func 0x009fae60
// End of the step: every active layer's slot 7 (with NULL instead of the control when its
// m_3e is set); a layer that faded out (m_3d set and fade 0) is released.  Then the random
// value of the first info block.
void sub_09fae60(void* pAnimControl, float dt)
{
    Unk_AnimCtrl* self = AnimCtrl(pAnimControl);
    uint64_t n = self->m_numLayers;
    for (uint64_t i = 0; i < n; i++) {
        Unk_AnimCtrlLayerEntry* e = &self->m_pLayers[i];
        if (!e->m_active)
            continue;
        AnimLayer* pLayer = e->m_pLayer;
        __builtin_prefetch(pLayer);
        __builtin_prefetch((char*)pLayer + 0x80);
        Unk_AnimCtrl* pCtrl = self;
        Unk_AnimLayerSlot7Fn update = (Unk_AnimLayerSlot7Fn)AnimCtrl_VTable(pLayer)[7];   // read before the m_3e test [V 0x9faeb2]
        if (pLayer->m_3e)
            pCtrl = NULL;
        update(pLayer, pCtrl, dt);

        if (pLayer->m_3d && pLayer->m_fade == 0.0f) {
            pLayer->vf_40();
            AnimCtrl_ReleaseEntry(e);
        }
    }
    AnimCtrl_RandomizeInfo(self);
}

// @func 0x009fb0d0
// Sum of slot 3 over the active layers whose slot 4 is true.
uint32_t sub_09fb0d0(void* pAnimControl)
{
    Unk_AnimCtrl* self = AnimCtrl(pAnimControl);
    uint32_t total = 0;
    for (uint32_t i = 0; i < self->m_numLayers; i++) {
        if (self->m_pLayers[i].m_active) {
            AnimLayer* pLayer = self->m_pLayers[i].m_pLayer;
            if (pLayer->vf_20())
                total += ((Unk_AnimLayerSlot3Fn)AnimCtrl_VTable(pLayer)[3])(pLayer);
        }
    }
    return total;
}

// @func 0x009fb580
// Returns its argument.
void* sub_09fb580(void* p)
{
    return p;
}

// @func 0x009fb590
// Set the priority of the active entry `id`.
void sub_09fb590(void* pAnimControl, uint32_t id, uint32_t priority)
{
    Unk_AnimCtrl* self = AnimCtrl(pAnimControl);
    Unk_AnimCtrlLayerEntry* pFound = NULL;
    for (uint64_t i = 0; i < self->m_numLayers; i++) {
        if (self->m_pLayers[i].m_active && self->m_pLayers[i].m_id == id) {
            pFound = &self->m_pLayers[i];
            break;
        }
    }
    if (pFound)
        pFound->m_priority = priority;
}

// @func 0x009fb5e0
// Start a fade on layer `id` (sub_09f5120); true when the layer exists.
bool sub_09fb5e0(void* pAnimControl, uint32_t id, uint8_t mode, float target, float time)
{
    AnimLayer* pLayer = AnimCtrl_GetLayer(AnimCtrl(pAnimControl), id);
    if (pLayer == NULL)
        return false;
    sub_09f5120(pLayer, target, time, mode);
    return true;
}

// @func 0x009fb640
// Fade layer `id` out (sub_09c6e90); true when the layer exists.
bool sub_09fb640(void* pAnimControl, uint32_t layerId, uint8_t mode, float time)
{
    AnimLayer* pLayer = AnimCtrl_GetLayer(AnimCtrl(pAnimControl), layerId);
    if (pLayer == NULL)
        return false;
    sub_09c6e90(pLayer, time, mode);
    return true;
}

// @func 0x009fb6a0
// Re-resolve the anims of the active state (sub_09cd790) and simple (sub_09e23d0) layers.
void sub_09fb6a0(void* pAnimControl)
{
    Unk_AnimCtrl* self = AnimCtrl(pAnimControl);
    for (uint32_t i = 0; i < self->m_numLayers; i++) {
        if (self->m_pLayers[i].m_active) {
            AnimLayer* pLayer = self->m_pLayers[i].m_pLayer;
            switch (pLayer->m_type) {
            case 1:
                sub_09e23d0((Unk_AnimSimpleLayer*)pLayer);
                break;
            case 2:
                sub_09cd790((Unk_AnimStateLayer*)pLayer);
                break;
            }
        }
    }
}

// @func 0x009fb710
// After a DC reload: look the actor up again (and hand it to every active state layer), and
// re-resolve m_50 in module 0xdbf88c96 (copied to every active state entry's layer).
void sub_09fb710(void* pAnimControl)
{
    Unk_AnimCtrl* self = AnimCtrl(pAnimControl);
    if (self->m_actorId != 0) {
        const Unk_AnimActorDc* pActor = (const Unk_AnimActorDc*)LookupPointerOrDefault(self->m_actorId, NULL);
        if (pActor) {
            for (uint32_t i = 0; i < self->m_numLayers; i++) {
                AnimLayer* pLayer;
                if (self->m_pLayers[i].m_active && (pLayer = self->m_pLayers[i].m_pLayer) != NULL &&
                    pLayer->m_type == 2)
                    sub_09cd680((Unk_AnimStateLayer*)pLayer, (const Unk_AnimTreeKeySource*)pActor);
            }
            self->m_pActor = pActor;
        }
    }
    if (self->m_50) {
        const uint32_t* p = (const uint32_t*)LookupPointerInModule(*self->m_50, 0xdbf88c96);
        self->m_50 = p;
        uint64_t n = self->m_numLayers;
        Unk_AnimCtrlLayerEntry* pEntries = self->m_pLayers;
        for (uint64_t i = 0; i < n; i++) {
            if (pEntries[i].m_active && pEntries[i].m_type == 2)
                AnimCtrl_SetState500(pEntries[i].m_pLayer, p);
        }
    }
}

// @func 0x009fb7e0
// Set m_50 and copy it to every active state entry's layer.
void sub_09fb7e0(void* pAnimControl, const uint32_t* p)
{
    Unk_AnimCtrl* self = AnimCtrl(pAnimControl);
    self->m_50 = p;
    uint64_t n = self->m_numLayers;
    Unk_AnimCtrlLayerEntry* pEntries = self->m_pLayers;
    for (uint64_t i = 0; i < n; i++) {
        if (pEntries[i].m_active && pEntries[i].m_type == 2)
            AnimCtrl_SetState500(pEntries[i].m_pLayer, p);
    }
}

// @func 0x009fb830
// Hand the overlay snapshot to every active simple (sub_09e2410) and state (sub_09cd7e0) layer.
void sub_09fb830(void* pAnimControl, Unk_AnimOverlay* pSnapshot)
{
    Unk_AnimCtrl* self = AnimCtrl(pAnimControl);
    for (uint32_t i = 0; i < self->m_numLayers; i++) {
        AnimLayer* pLayer;
        if (self->m_pLayers[i].m_active && (pLayer = self->m_pLayers[i].m_pLayer) != NULL) {
            uint32_t type = pLayer->m_type;
            if (type == 2)
                sub_09cd7e0((Unk_AnimStateLayer*)pLayer, pSnapshot);
            else if (type == 1)
                sub_09e2410((Unk_AnimSimpleLayer*)pLayer, pSnapshot);
        }
    }
}

// Joint-id table of the skeleton (Unk_AnimSkelInfo::m_38, 0x10-byte entries).  [V 0x9fb8cf]
struct Unk_AnimCtrlJointIdEntry
{
    uint32_t    m_id;    // +0x00 [V]
    uint32_t    pad_04;
    const void* m_08;    // +0x08 [V] UNRESOLVED
};

// @func 0x009fb8b0
// Joint count of the skeleton.
uint32_t sub_09fb8b0(void* pAnimControl)
{
    return AnimCtrl(pAnimControl)->m_pAnimData->m_pSkelInfo->m_numJoints;
}

// @func 0x009fb8c0
// +0x08 of joint `index`'s id entry, or NULL when out of range.
const void* sub_09fb8c0(void* pAnimControl, uint32_t index)
{
    const Unk_AnimSkelInfo* pSkel = AnimCtrl(pAnimControl)->m_pAnimData->m_pSkelInfo;
    if (index < pSkel->m_numJoints)
        return ((const Unk_AnimCtrlJointIdEntry*)pSkel->m_38)[index].m_08;
    return NULL;
}

// @func 0x009fb8e0
// Id of joint `index`, or 0 when out of range.
uint32_t sub_09fb8e0(void* pAnimControl, uint32_t index)
{
    const Unk_AnimSkelInfo* pSkel = AnimCtrl(pAnimControl)->m_pAnimData->m_pSkelInfo;
    if (index < pSkel->m_numJoints)
        return ((const Unk_AnimCtrlJointIdEntry*)pSkel->m_38)[index].m_id;
    return 0;
}

// @func 0x009fb900
// Name: AllocateOverlays [string-evidence].
void AllocateOverlays(void* pAnimControl, uint32_t prioritiesId, bool flag)
{
    Unk_AnimCtrl* self = AnimCtrl(pAnimControl);
    RECON_ASSERT(self->m_pAnimOverlays == NULL, "m_pAnimOverlays == NULL", ANIM_CONTROL_FILE, "AllocateOverlays", 0x5c6);
    Unk_AnimOverlays* pOverlays = (Unk_AnimOverlays*)operator new(0x20);
    pOverlays->sub_09edd10();
    self->m_pAnimOverlays = pOverlays;
    pOverlays->Init(prioritiesId, flag);
}

// @func 0x009fb980
// Overlay snapshot of the overlays, or NULL (same body as 0x9f8ac0).
Unk_AnimOverlay* sub_09fb980(void* pAnimControl)
{
    Unk_AnimCtrl* self = AnimCtrl(pAnimControl);
    return self->m_pAnimOverlays ? self->m_pAnimOverlays->m_pOverlaySnapshot : NULL;
}

// ---------------------------------------------------------------------------
// Static initialiser: the three DC types of the actor blocks (no parent).
// ---------------------------------------------------------------------------
Unk_TypeRecord g_172ab60;   // "AnimActorInfo"
Unk_TypeRecord g_172abf0;   // "AnimInstanceInfo"
Unk_TypeRecord g_172ac80;   // "AnimTopInfo"

static const char kAnimActorInfoName[] = "AnimActorInfo";
static const char kAnimInstanceInfoName[] = "AnimInstanceInfo";
static const char kAnimTopInfoName[] = "AnimTopInfo";

// @func 0x009fb990 sym=_GLOBAL__sub_I_anim_control.cpp
static void RegisterAnimControlTypes()
{
    sub_0beb8e0(&g_172ab60, (void*)kAnimActorInfoName, StringToStringId(kAnimActorInfoName, true),
                AnimActorInfo_TypeFactory, 0x70, 0);
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_172ab60, g_1520448);
    sub_0beb8e0(&g_172abf0, (void*)kAnimInstanceInfoName, StringToStringId(kAnimInstanceInfoName, true),
                AnimInstanceInfo_TypeFactory, 4, 0);
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_172abf0, g_1520448);
    sub_0beb8e0(&g_172ac80, (void*)kAnimTopInfoName, StringToStringId(kAnimTopInfoName, true),
                AnimTopInfo_TypeFactory, 0x40, 0);
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_172ac80, g_1520448);
}
// Q14: internal linkage, so the constructor is inlined into the static initialiser.
namespace { struct Unk_Init1114 { Unk_Init1114() { RegisterAnimControlTypes(); } } s_init1114; }
struct Unk_AnimCmdContext;
void beginControlStep(void*,float) __asm__("_ZN15Unk_AnimControl17BeginStepInternalEf");
void sub_0c85090(uint32_t,uint32_t);
void sub_0c84c70(uint32_t,const char*,...);
void sub_0c84610(uint32_t);
void sub_0c84640(const char*,...);
bool sub_0be8670(uint32_t,const uint32_t*);
void sub_09e1040();
void sub_0c1dd20();
void sub_0c1e6c0();
void sub_0a06ca0();
void sub_09e13b0(Unk_AnimSimpleLayer*,Unk_AnimCmdList*,uint32_t,bool,const Unk_AnimCmdGenInfo*);
void sub_09ce1a0(Unk_AnimStateLayer*,Unk_AnimCmdList*,uint32_t,void*,bool,void*,Unk_AnimData*);
void sub_0c1dd30(AnimPoseLayer*,Unk_AnimCmdList*,void*,void*,bool);
void sub_0c1e6d0(AnimSnapshotLayer*,Unk_AnimCmdList*,const Unk_AnimCmdContext*);
void sub_0a06a80(AnimCmdGeneratorLayer*,Unk_AnimCmdList*,void*,void*,bool);


// @func 0x009fae40
void sub_09fae40(void* control,float dt)
{
    beginControlStep(control,dt);
    AnimCtrl(control)->m_28a = 1;
}

// @func 0x009faf50
void sub_09faf50(void* control, const Locator*, void* excluded, uint32_t channel)
{
    auto self = AnimCtrl(control);
    sub_0c85090(channel,0xffffffff);
    if (self->m_pActor) {
        auto move = (float*)self->m_pInfo->m_p10;
        auto goal = (float*)self->m_pInfo->m_p00;
        sub_0c84c70(channel,"%s, Move Angle: %3.2f (%1.4f), Facing Diff: %3.2f, Dist to goal: %3.1f\n",
                    *(const char* const*)self->m_pActor,move ? move[1] : 0,move ? move[2] : 0,
                    move ? move[12] : 0,goal ? goal[1] : 0);
    } else sub_0c84c70(channel,"AnimActor: (simple)\n");
    for (unsigned i=0; i<self->m_numLayers; ++i) {
        auto& e = self->m_pLayers[i];
        if (!e.m_active || sub_0be8670(e.m_id,(uint32_t*)excluded)) continue;
        // The shipping debug hooks ignore channel and priority. The state hook
        // tail-calls vf_20 and does not consume the extra info pointer either.
        switch (e.m_pLayer->m_type) {
        case 1: sub_09e1040(); break;
        case 2: sub_09ce190((Unk_AnimStateLayer*)e.m_pLayer); break;
        case 4: sub_0c1dd20(); break;
        case 8: sub_0c1e6c0(); break;
        case 16: sub_0a06ca0(); break;
        }
    }
}

// @func 0x009fb140
void sub_09fb140(void* control,void* output,void* context,uint32_t group)
{
    auto self = AnimCtrl(control);
    auto list = (Unk_AnimCmdList*)output;
    auto& countWord = *(uint32_t**)((char*)output+0x18);
    auto emit = [&](uint16_t opcode,uint16_t size) {
        unsigned index = list->m_numWords;
        AnimCmdHeader(list->m_pWords,index,opcode,size);
        list->m_numWords += size;
        return list->m_pWords+index+1;
    };
    unsigned n = g_1524d10[0xc0] ? 1 :
        sub_09bb0d0((const Unk_RsxSkel*)((Unk_AnimSkelInfo*)context)->m_28,group);
    for (unsigned j=0; j<n; ++j) {
        auto header = emit(3,3);
        header[0] = j;
        countWord = header+1;
        *countWord = 1;
        list->m_maxInstance = 0;
        bool instance = false;
        for (unsigned i=0; i<self->m_numLayers; ++i) {
            auto& e = self->m_pLayers[i];
            auto layer = e.m_pLayer;
            if (g_1524d10[0xc0]) emit(0x19,2)[0] = layer->m_20;
            if (!e.m_active || !layer->vf_20()) continue;
            if (sub_09c6e20(layer)==2 && g_1524d10[0x30]) continue;
            if (layer->m_20!=0x7339d08c && g_1524d10[0x32]) continue;
            if (*(int32_t*)(g_1524d10+0x34)==int32_t(i)) {
                sub_0c84610(2);
                auto data = self->m_pAnimData;
                auto handle = [&]() {
                    return Unk_ProcessFromHandle((Unk_ProcessHandleRec*)data->m_hOwnerRec,data->m_hOwnerId);
                };
                const char* name = handle() ? handle()->vf_30() : "???";
                sub_0c84640("%s: layer %s disabled\n",name,"");
                continue;
            }
            switch (layer->m_type) {
            case 1:
                sub_09e13b0((Unk_AnimSimpleLayer*)layer,list,j,instance,(Unk_AnimCmdGenInfo*)context);
                break;
            case 2:
                sub_09ce1a0((Unk_AnimStateLayer*)layer,list,j,self->m_pInfo->m_p00,instance,
                            context,self->m_pAnimData);
                break;
            case 4:
                sub_0c1dd30((AnimPoseLayer*)layer,list,context,(void*)(uintptr_t)j,instance);
                break;
            case 8:
                sub_0c1e6d0((AnimSnapshotLayer*)layer,list,(Unk_AnimCmdContext*)context);
                break;
            case 16:
                sub_0a06a80((AnimCmdGeneratorLayer*)layer,list,context,(void*)(uintptr_t)j,instance);
                break;
            default:
                RECON_ASSERT(false,"false",ANIM_CONTROL_FILE,"CreateAnimCmds",0x518);
                break;
            }
            instance = true;
        }
        if (!instance) emit(13,2)[0] = 0;
        emit(4,1);
        *countWord = list->m_maxInstance+1;
        countWord = nullptr;
        list->m_maxInstance = 0;
    }
}
