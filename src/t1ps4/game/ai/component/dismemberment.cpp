// t1ps4/src/game/ai/component/dismemberment.cpp (TU 212, 0x1ac200..0x1b04ae, 48 functions).
// Reconstruction by o55-gaic-3 (partial).  Path and the class name Dismemberment from the
// assert strings ('pChar' in function 'Dismemberment'; 'pMatIds' / 'maxMatIds > 0' /
// 'numMatIds < maxMatIds' in GatherMaterialsForHiddenRenderables).
//
// Limb dismemberment of a character (NPC or player).  The component keeps a handle to its
// character and up to 0x40 limbs copied from a DC set (sub_01ac580): per limb a limb record
// (looked up by id; +0x00 limb id, +0x0c / +0x10 mesh ids), a second record (+0x49 / +0x4a
// flags), and two words.  Two 64-bit masks (+0x620, +0x628) hold one bit per limb; the
// script functions npc-limb-is-dismembered? / player-limb-is-dismembered? read +0x628
// through sub_01ad890.  Meshes of a limb are shown or hidden in the character's draw control
// by sub_01ac200 (a visibility bit per sub-mesh of each FgInstance).
//
// Remaining 24 functions reconstructed by pending2.
// Record and set layouts are file-local overlays (only touched by this TU so far).  Field
// names other than the class name are placeholders.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/process.h"        // Process, Unk_ProcessFromHandle
#include "unk/process-handle.h" // Unk_ProcessHandle
#include "unk/game-object.h"    // NdGameObject, sub_07e0050, sub_07e3df0
#include "unk/script.h"         // LookupPointerOrDefault
#include "unk/render.h"         // FgInstance, sub_0afb770
#include "unk/anim-layer.h"     // FindPointIndexById, sub_0a05500
#include "unk/bound-frame.h"    // BoundFrame, Locator
#include "unk/level.h"          // Unk_GetGameIface, Unk_GetLevelMgr, sub_07a0730, sub_0796fb0
#include "unk/startup.h"        // g_1524a70, g_156a488
#include "unk/game-ai.h"        // g_15dee08

#define DISMEMBERMENT_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/component/dismemberment.cpp"

static const U32 kMaxLimbs = 0x40;   // [V] array sizes 0x200 / 0x100 bytes; bit masks of 64 bits

// Limb record (DC, looked up by id).  [V]
struct Unk_DmLimbDef
{
    StringId32 m_limbId;   // +0x00 [V] compared with Unk_DmLimbKey::m_limbId
    U32 m_joint, m_model;
    StringId32 m_meshA;    // +0x0c [V] mesh id passed to sub_01ac200
    StringId32 m_meshB;    // +0x10 [V] mesh id passed to sub_01ac200; 0xd37019f9 tested by sub_01adb30
    U8 pad_14[0x2e0-0x14];
};

// Second per-limb record (DC, looked up by id).  [V]
struct Unk_DmLimbFx
{
    U32 m_effect; U8 pad_04[12]; Unk_Vec4 m_offset, m_direction;
    U32 m_joint; U8 pad_34[12]; U32 m_effect40, m_set; bool m_48;
    bool m_49;   // +0x49 [V] sub_01af470
    bool m_4a;   // +0x4a [V] sub_01af490
};

// DC set the limbs are copied from (sub_01ac580).  [V]
struct Unk_DmSet
{
    U8         pad_00[0x10];
    U32        m_count;              // +0x010 [V]
    U8         pad_14[0x204];
    U32        m_218[kMaxLimbs];     // +0x218 [V] copied to Dismemberment +0x410
    StringId32 m_limbIds[kMaxLimbs]; // +0x318 [V] limb record ids
    StringId32 m_fxIds[kMaxLimbs];   // +0x418 [V] second record ids
    U32        m_518[kMaxLimbs];     // +0x518 [V] copied to Dismemberment +0x510
    U64        m_618;                // +0x618 [V] copied to Dismemberment +0x610
};

// Query key: a limb id and a second word.  [V 0x1adb5c, 0x1adba9]
struct Unk_DmLimbKey
{
    StringId32 m_limbId;   // +0x00 [V]
    StringId32 m_kind;     // +0x04 [V] 0xd1061f2d tested by sub_01adb30
};

// Views of the draw control and its instances, only the members sub_01ac200 reads. [V 0x1ac22f..0x1ac3a7]
struct Unk_DmSubMeshDef  { U8 pad_00[0x64]; StringId32 m_meshId; };          // +0x64 [V]
struct Unk_DmSubMesh     { U8 pad_00[0x38]; const Unk_DmSubMeshDef* m_pDef; U8 pad_40[0x350]; };   // 0x390 bytes [V stride]
struct Unk_DmInstanceSlot{ FgInstance* m_pInst; U8 pad_08[0x18]; };          // 0x20 bytes [V stride]
struct Unk_DmInstanceSet { Unk_DmInstanceSlot m_slots[16]; U8 pad_200[0x10]; };   // 0x210 bytes [V stride]
struct Unk_DmDrawControl
{
    U8                 pad_00[0x18];
    Unk_DmInstanceSet* m_pSets;     // +0x18 [V]
    U32                m_numSets;   // +0x20 [V]
};
static inline U32 Unk_DmNumSubMeshes(const FgInstance* p)   // FgInstance +0x2f0 [V 0x1ac29c]
{
    return *(const U32*)((const U8*)p + 0x2f0);
}
static inline Unk_DmSubMesh* Unk_DmSubMeshes(const FgInstance* p)   // FgInstance +0x2f8 [V 0x1ac2b0]
{
    return *(Unk_DmSubMesh* const*)((const U8*)p + 0x2f8);
}
// Instance data (sub_0afb770): byte +0x00 (bit 2 set after a change) and a visibility bit
// set at +0xf0 (one bit per sub-mesh).  [V 0x1ac2f5, 0x1ac302]  Roles [I].
static inline U8*  Unk_DmInstFlags(FgInstance* p) { return (U8*)sub_0afb770(p); }
static inline U64* Unk_DmInstBits(FgInstance* p)  { return (U64*)((U8*)sub_0afb770(p) + 0xf0); }



bool sub_01ac200(void* pDrawControl, StringId32 meshId, bool show);
void sub_01ac740(const Unk_DmSet* pSet, void* pDrawControl);

// @func 0x001ac200
// Show (show) or hide every sub-mesh whose definition carries meshId in all instances of the
// draw control; returns whether one was found.  The loops are unswitched on `show`.
bool sub_01ac200(void* pDrawControl, StringId32 meshId, bool show)
{
    if (pDrawControl == NULL || meshId == 0)
        return false;
    Unk_DmDrawControl* pDc = (Unk_DmDrawControl*)pDrawControl;
    bool found = false;
    for (U32 i = 0; i < pDc->m_numSets; i++) {
        Unk_DmInstanceSet* pSets = pDc->m_pSets;   // read once per set [V 0x1ac260]
        for (U32 k = 0; k < 16; k++) {
            FgInstance* pInst = pSets[i].m_slots[k].m_pInst;
            if (pInst == NULL)
                continue;
            U32 n = Unk_DmNumSubMeshes(pInst);
            for (I32 j = 0; (U32)j != n; j++) {
                Unk_DmSubMesh* pSub = &Unk_DmSubMeshes(pInst)[j];
                if (pSub == NULL || pSub->m_pDef == NULL || pSub->m_pDef->m_meshId != meshId)
                    continue;
                if (show)
                    Unk_DmInstBits(pInst)[(U64)j >> 6] |= 1ull << (j & 63);
                else
                    Unk_DmInstBits(pInst)[(U64)j >> 6] &= ~(1ull << (j & 63));
                *Unk_DmInstFlags(pInst) |= 4;
                found = true;
            }
        }
    }
    return found;
}

// @func 0x001ac420
// Constructor (function name 'Dismemberment' in the assert, line 0xb0): handle of the
// character, empty limb set; with pSrc, the limb set is copied from it.
Dismemberment::Dismemberment(Process* pChar, const Dismemberment* pSrc)
{
    m_hChar.m_pRec = pChar ? pChar->m_pHandle : NULL;
    m_hChar.m_id = pChar ? pChar->field_8c : 0;
    m_610 = 0;
    m_numLimbs = 0;
    m_mask620 = 0;
    m_mask628 = 0;
    m_630 = 0x41;
    m_638 = 0;
    RECON_ASSERT(pChar, "pChar", DISMEMBERMENT_FILE, "Dismemberment", 0xb0);
    if (pSrc != NULL) {
        // Q14: both addresses are formed before the copies, as in the image (0x1ac4d7, 0x1ac4de).
        U32* p410 = m_410;
        U32* p510 = m_510;
        m_610 = pSrc->m_610;
        m_numLimbs = pSrc->m_numLimbs;
        m_mask620 = pSrc->m_mask620;
        m_mask628 = pSrc->m_mask628;
        memcpy(m_limbs, pSrc->m_limbs, m_numLimbs * sizeof(m_limbs[0]));
        memcpy(m_fx, pSrc->m_fx, m_numLimbs * sizeof(m_fx[0]));
        memcpy(p410, pSrc->m_410, m_numLimbs * sizeof(m_410[0]));
        memcpy(p510, pSrc->m_510, m_numLimbs * sizeof(m_510[0]));
    }
}

// @func 0x001ac580
// Copy the limbs of a DC set (only when empty, or when forced), then hide the meshes of every
// limb in the character's draw control (sub_01ac740 inlined).
void Dismemberment::sub_01ac580(const Unk_DmSet* pSet, bool force)
{
    if (m_numLimbs != 0 && !force)
        return;
    m_numLimbs = pSet->m_count;
    m_610 = pSet->m_618;
    for (U32 i = 0; i < m_numLimbs; i++) {
        m_limbs[i] = (const Unk_DmLimbDef*)LookupPointerOrDefault(pSet->m_limbIds[i], NULL);
        m_fx[i] = (const Unk_DmLimbFx*)LookupPointerOrDefault(pSet->m_fxIds[i], NULL);
        m_410[i] = pSet->m_218[i];
        m_510[i] = pSet->m_518[i];
    }
    Process* pChar = Unk_ProcessFromHandle(m_hChar.m_pRec, m_hChar.m_id);
    if (pChar == NULL)
        return;
    void* pDc = sub_07e0050(pChar);
    if (pDc == NULL)
        return;
    sub_01ac740(pSet, pDc);
}

// @func 0x001ac740
// Hide both meshes of every limb of the set in the draw control.
void sub_01ac740(const Unk_DmSet* pSet, void* pDrawControl)
{
    if (pDrawControl == NULL)
        return;
    for (U32 i = 0; i < pSet->m_count; i++) {
        const Unk_DmLimbDef* pDef = (const Unk_DmLimbDef*)LookupPointerOrDefault(pSet->m_limbIds[i], NULL);
        if (pDef == NULL)
            continue;
        StringId32 a = pDef->m_meshA;
        StringId32 b = pDef->m_meshB;
        if (a != 0)
            sub_01ac200(pDrawControl, a, false);
        if (b != 0)
            sub_01ac200(pDrawControl, b, false);
    }
}

// @func 0x001ac7b0
// Draw control of the character (NULL when the handle is stale).  No references in the image.
void* Dismemberment::sub_01ac7b0()
{
    Process* pChar = Unk_ProcessFromHandle(m_hChar.m_pRec, m_hChar.m_id);
    if (pChar == NULL)
        return NULL;
    return sub_07e0050(pChar);
}

// @func 0x001ac840
// Callers 0x49aa0, 0xb3000, 0x469750.  Return type UNRESOLVED (void assumed).
void Dismemberment::sub_01ac840()
{
    if (sub_01ac870())
        sub_01aca90();
}

// @func 0x001ad020
// Limb record at index when it is the limb limbId, else NULL.  No references in the image.
const Unk_DmLimbDef* Dismemberment::sub_01ad020(U32 index, StringId32 limbId)
{
    const Unk_DmLimbDef* pDef = m_limbs[index];
    if (pDef == NULL)
        return NULL;
    return pDef->m_limbId == limbId ? pDef : NULL;
}

// @func 0x001ad040
// Some limb has its +0x620 bit.  Callers 0x1bb030, 0x1bd9e0.
bool Dismemberment::sub_01ad040()
{
    return m_mask620 != 0;
}

// @func 0x001ad050
bool Dismemberment::sub_01ad050(U32 index)
{
    return (m_mask620 >> index) & 1;
}

// @func 0x001ad060
// +0x620 bit of the first limb matching the key.  No references in the image.
bool Dismemberment::sub_01ad060(const Unk_DmLimbKey* pKey)
{
    bool result = false;
    for (U32 i = 0; i < m_numLimbs; i++) {
        if (m_limbs[i] != NULL && m_limbs[i]->m_limbId == pKey->m_limbId) {
            result = (m_mask620 >> i) & 1;
            break;
        }
    }
    return result;
}

// @func 0x001ad0a0
// False when a limb matching the key has its +0x620 or +0x628 bit.  Callers 0x1360d0,
// 0x139240, npc-can-damage-limb? (0x1521e0).
bool Dismemberment::sub_01ad0a0(const Unk_DmLimbKey* pKey)
{
    for (U32 i = 0; i < m_numLimbs; i++) {
        if (m_limbs[i] == NULL || m_limbs[i]->m_limbId != pKey->m_limbId)
            continue;
        if ((m_mask620 >> i) & 1)
            return false;
        if (m_mask628 & (1ull << i))
            return false;
    }
    return true;
}

// @func 0x001ad0f0
bool Dismemberment::sub_01ad0f0(U32 index)
{
    return (m_mask628 >> index) & 1;
}

// @func 0x001ad4b0
// Gore check of the script function is-gore-allowed? (0x81f00): false for the id 0x9c4fb3b0
// when the game interface's slot +0x38 answers true; in network games (g_15dee08 +0x32)
// false unless byte +0x4d2 is set and slot +0x40 answers false; else the word at
// g_156a488 +0x33e0.
bool sub_01ad4b0(StringId32 id)
{
    if (Unk_GetGameIface()->vf_38() && id == 0x9c4fb3b0)
        return false;
    if (g_15dee08[0x32] != 0) {
        if (g_15dee08[0x4d2] == 0)
            return false;
        if (Unk_GetGameIface()->vf_40())
            return false;
    }
    return *(const U32*)((const U8*)g_156a488 + 0x33e0) != 0;
}

// @func 0x001ad880
// Some limb has its +0x628 bit.  Callers 0x1bb030, 0x1bd9e0.
bool Dismemberment::sub_01ad880()
{
    return m_mask628 != 0;
}

// @func 0x001ad890
// +0x628 bit of the first limb matching the key.  Callers npc-limb-is-dismembered? (0x151f20),
// npc-is-decapitated? (0x152380), player-limb-is-dismembered? (0x530790).
bool Dismemberment::sub_01ad890(const Unk_DmLimbKey* pKey)
{
    bool result = false;
    for (U32 i = 0; i < m_numLimbs; i++) {
        if (m_limbs[i] != NULL && m_limbs[i]->m_limbId == pKey->m_limbId) {
            result = (m_mask628 >> i) & 1;
            break;
        }
    }
    return result;
}

// @func 0x001adb30
// Over the limbs matching the key: 2 / 0 when the key's second word is 0xd1061f2d, no matching
// limb has mesh B 0xd37019f9, and every one has (2) or not (0) a mesh B; otherwise 1 when every
// matching limb has a mesh A.  No references in the image.  Meaning UNRESOLVED.
I32 Dismemberment::sub_01adb30(const Unk_DmLimbKey* pKey)
{
    bool allA = true;
    bool allB = true;
    bool special = false;
    for (U32 i = 0; i < m_numLimbs; i++) {
        const Unk_DmLimbDef* pDef = m_limbs[i];
        if (pDef == NULL || pDef->m_limbId != pKey->m_limbId)
            continue;
        if (pDef->m_meshA == 0)
            allA = false;
        if (pDef->m_meshB != 0)
            special = pDef->m_meshB == 0xd37019f9 ? true : special;
        else
            allB = false;
    }
    if (!special && pKey->m_kind == 0xd1061f2d)
        return allB ? 2 : 0;
    return allA;
}

// @func 0x001adbd0
// Joint index of the character's attach point pointId (0 when absent or the handle is stale).
I32 Dismemberment::sub_01adbd0(U32 pointId)
{
    Process* pChar = Unk_ProcessFromHandle(m_hChar.m_pRec, m_hChar.m_id);
    if (pChar == NULL)
        return 0;
    const Unk_AttachSystem* pSys = (const Unk_AttachSystem*)sub_07e3df0(static_cast<NdGameObject*>(pChar));
    if (pSys == NULL)
        return 0;
    U8 index = FindPointIndexById(pSys, pointId);
    if (index == 0xff)
        return 0;
    return sub_0a05500(pSys, index);
}

// @func 0x001af470
bool Dismemberment::sub_01af470(U32 index)
{
    const Unk_DmLimbFx* pFx = m_fx[index];
    return pFx ? pFx->m_49 : false;
}

// @func 0x001af490
bool Dismemberment::sub_01af490(U32 index)
{
    const Unk_DmLimbFx* pFx = m_fx[index];
    return pFx ? pFx->m_4a : false;
}

// @func 0x001af4b0
// Hide the two meshes in the draw control.  No references in the image.
bool sub_01af4b0(StringId32 meshA, StringId32 meshB, void* pDrawControl)
{
    if (pDrawControl == NULL)
        return false;
    if (meshA != 0)
        sub_01ac200(pDrawControl, meshA, false);
    if (meshB != 0)
        sub_01ac200(pDrawControl, meshB, false);
    return true;
}

// @func 0x001b0100
// Distinct limb records of the limbs with their +0x628 bit, into pOut; returns the count.
// No references in the image.
U32 Dismemberment::sub_01b0100(const Unk_DmLimbDef** pOut)
{
    U32 n = 0;
    for (U32 i = 0; i < m_numLimbs; i++) {
        if (!(m_mask628 & (1ull << i)))
            continue;
        const Unk_DmLimbDef* pDef = m_limbs[i];
        // Q14: Skip duplicate definitions immediately on a hit in the output prefix.
        bool found = false;
        for (U32 j = 0; j < n; ++j) {
            if (pOut[j] == pDef) {
                found = true;
                break;
            }
        }
        if (!found)
            pOut[n++] = pDef;
    }
    return n;
}

// @func 0x001b0160
// Rotation of the spawner named by the game interface's word +0x3200 (identity when there is
// none).  No references in the image.
Unk_Vec4 sub_01b0160()
{
    Unk_Vec4 rot(_mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
    StringId32 id = *(const StringId32*)((const U8*)Unk_GetGameIface() + 0x3200);
    if (id != 0) {
        if (const EntitySpawner* pSpawner = sub_07a0730(Unk_GetLevelMgr(), id)) {
            rot = sub_0796fb0(pSpawner).GetLocatorWs().m_rot;
        }
    }
    return rot;
}

// @func 0x001b01e0
// id is 0x1b, 0x1c or 0x3f.  No references in the image.
bool sub_01b01e0(I32 id)
{
    return id == 0x1b || id == 0x1c || id == 0x3f;
}

// @func 0x001b0200
// The game interface's word +0x3200 is set.  No references in the image.
bool sub_01b0200()
{
    return *(const StringId32*)((const U8*)Unk_GetGameIface() + 0x3200) != 0;
}

#include "unk/ai-anim-controllers.h"
using namespace Unk_Ctrl;

void sub_0043600(NdGameObject*,U32);
void sub_0429150(Process*,const Unk_DismembermentHit*,bool);
U32 sub_09fb8e0(void*,U32);
U32 sub_08d2850(void*);
Unk_Vec4 sub_0a6c600(const RigidBody*);
I32 sub_0909540(void*);
bool sub_0908d70(RigidBody*,U32);
bool sub_08d8860(I32,I32,const Unk_AnimDataSub28*);
void DisableCapsuleAmbientOccluder(IDrawControl*,U32);
I16 sub_09c78a0(void*,U32);
U32 sub_0beed50(U32);
extern Unk_TypeRecord g_16456c0;
struct NdParticleTracker { void sub_07c36a0(Process*); };

static bool dmEnabled(U32 id)
{
    if (slot<bool>(at<void*>(&g_1524a70,0),0x38) && id==0x9c4fb3b0) return false;
    if (g_15dee08[0x32] && (!g_15dee08[0x4d2] || slot<bool>(at<void*>(&g_1524a70,0),0x40))) return false;
    return at<U32>(g_156a488,0x33e0)!=0;
}

static Unk_Ray* dmRay()
{
    Unk_NpcManagerAccessB access;
    auto*& caster=at<Unk_RayCaster*>(access.m_pMgr,0x450);
    RECON_ASSERT(caster,"m_pRayCaster",".\\game/ai/agent/npc-manager.h","GetRayCaster",0x49);
    return caster->GetRay(0);
}


// @func 0x001ac400
void sub_01ac400(U32 id,NdGameObject* obj)
{
    if (id && obj) sub_0043600(obj,id);
}


// @func 0x001acf40 sym=_ZN13DismembermentD2Ev
Dismemberment::~Dismemberment()
{
    if (m_638) {
        at<U8>(dmRay(),0x5a)&=~1;
        m_638=0;
    }
}


// @func 0x001ad520
U32 Dismemberment::sub_01ad520(U32 id)
{
    auto* p=owner();
    if (!p) return 0;
    auto* ac=anim(p);
    if (!ac) return 0;
    I32 index=sub_01adbd0(id);
    if (!index) return 0;
    auto* cache=(const Unk_AnimDataSub28*)sub_09f8930(ac);
    if (!cache) return 0;
    I32 parent=sub_09f6e20(cache,index);
    return parent==-1?0:sub_09fb8e0(ac,parent);
}


// @func 0x001ad610
Unk_ProcessHandle Dismemberment::sub_01ad610(U32 id,U32 joint)
{
    // Q14: return an empty effect handle on the null record path before validating the character id.
    auto* p = m_hChar.m_pRec ? owner() : nullptr;
    if (!p) return {};
    Unk_EffInfo info(0x5645883a,id,at<BoundFrame>(p,0xd0),joint!=0,0);
    return slot<Unk_ProcessHandle>(at<void*>(p,0x160),0x40,&info);
}


// @func 0x001ad710
Unk_ProcessHandle Dismemberment::sub_01ad710(U32 id,U32 joint,const Unk_Vec4* offset,const Unk_Vec4* direction)
{
    auto* p=m_hChar.m_pRec ? owner() : nullptr;
    if (!p) return {};
    Unk_EffInfo info;
    info.field_04=0x68a84033;
    info.field_08=id;
    auto* rec=p->m_pHandle;
    const U32 pid=p->field_8c;
    info.m_hTarget.m_pRec=rec;
    info.m_hTarget.m_id=pid;
    info.field_58=1;
    info.field_59=1;
    info.field_68=joint;
    at<U32>(&info,0x70)=0x19d64d2a;
    info.field_90=2;
    info.field_94=2;
    at<Unk_Vec4>(&info,0xa0)=*offset;
    at<Unk_Vec4>(&info,0xb0)=*direction;
    at<U32>(&info,0xd4)=1;
    at<Process*>(&info,0x170)=p;
    return slot<Unk_ProcessHandle>(at<void*>(p,0x160),0x40,&info);
}


// @func 0x001ad100
bool Dismemberment::sub_01ad100(const Unk_DismembermentHit* hit)
{
    if (!hit->field_22 && g_15dee08[0x32]) sub_0429150(owner(),hit,true);
    U32 id=hit->m_limbId;
    for (U32 i=0;i<m_numLimbs;++i)
        if (m_limbs[i] && m_limbs[i]->m_limbId==id && ((m_mask620|m_mask628)&(U64(1)<<i))) return false;
    auto* p=owner();
    if (!p) return false;
    auto* dc=(IDrawControl*)sub_07e0050(p);
    if (!dc) return false;
    auto* skel=sub_07dea90(p);
    for (U32 i=0;i<m_numLimbs;++i) {
        auto* limb=m_limbs[i];
        auto* fx=m_fx[i];
        if (!limb || limb->m_limbId!=id || !fx || (fx->m_48 && !slot<bool>(p,0x6c0))) continue;
        if (dmEnabled(id)) {
            if (fx->m_49) {
                if (sub_0ad00f0(dc,m_410[i],-1)) sub_0acfe00(dc,m_410[i],-1);
                else sub_0acf9a0(dc,m_410[i],-1);
            }
            if (!fx->m_effect) continue;
            U32 joint=fx->m_joint?fx->m_joint:limb->m_joint;
            if (!joint) joint=sub_01ad520(id);
            if (sub_09c78a0(skel,joint)==-1) continue;
            sub_01ad610(fx->m_effect40,joint);
            if (hit->field_21) sub_01ad710(fx->m_effect,joint,&fx->m_offset,&fx->m_direction);
            sub_01ac400(fx->m_set,(NdGameObject*)p);
        }
        m_mask620|=U64(1)<<i;
    }
    return true;
}


// @func 0x001ad8d0
bool Dismemberment::sub_01ad8d0(const Unk_DismembermentHit* hit)
{
    if (!dmEnabled(hit->m_limbId)) return false;
    auto* p=owner();
    if (!p) return false;
    auto* dc=(IDrawControl*)sub_07e0050(p);
    if (!dc || !sub_01adb30((const Unk_DmLimbKey*)hit)) return false;
    for (U32 i=0;i<m_numLimbs;++i) {
        if (!m_limbs[i] || m_limbs[i]->m_limbId!=hit->m_limbId) continue;
        if (m_mask628&(U64(1)<<i)) return false;
        if (!sub_0ad00f0(dc,m_410[i],-1)) return m_410[i] && sub_01adbd0(hit->m_limbId)!=0;
    }
    return false;
}


// @func 0x001adc90
bool Dismemberment::sub_01adc90(const Unk_DismembermentHit* hit)
{
    if (!hit->field_22 && g_15dee08[0x32]) sub_0429150(owner(),hit,false);
    if (!sub_01ad8d0(hit) || !sub_01ade60(hit)) return false;
    I32 mode=sub_01adb30((const Unk_DmLimbKey*)hit);
    if (mode==1) sub_01ae060(hit);
    if (mode==2) sub_01ae520(hit);
    if (!sub_01aed00(hit) || !sub_01aefd0(hit->m_limbId)) return false;
    sub_01af1f0(hit->m_limbId);
    sub_01af370(hit->m_limbId);
    return true;
}


// @func 0x001ade60
bool Dismemberment::sub_01ade60(const Unk_DismembermentHit* hit)
{
    auto* p=owner();
    if (!p) return false;
    auto* dc=sub_07e0050(p);
    if (!dc) return false;
    I32 mode=sub_01adb30((const Unk_DmLimbKey*)hit);
    for (U32 i=0;i<m_numLimbs;++i) {
        auto* limb=m_limbs[i];
        if (limb && limb->m_limbId==hit->m_limbId)
            sub_01ac200(dc,mode==2?limb->m_meshB:limb->m_meshA,true);
    }
    return true;
}


// @func 0x001aed00
bool Dismemberment::sub_01aed00(const Unk_DismembermentHit* hit)
{
    auto* p=owner();
    if (!p) return false;
    auto* dc=(IDrawControl*)sub_07e0050(p);
    if (!dc) return false;
    I32 mode=sub_01adb30((const Unk_DmLimbKey*)hit);
    for (U32 i=0;i<m_numLimbs;++i) {
        if (!m_limbs[i] || m_limbs[i]->m_limbId!=hit->m_limbId) continue;
        U32 id=m_410[i];
        if (m_fx[i] && m_fx[i]->m_4a) {
            if (mode==2) {
                if (sub_0ad00f0(dc,id,-1)) sub_0acfe00(dc,id,-1);
                else sub_0acf9a0(dc,id,-1);
            }
        } else if (!sub_0ad00f0(dc,id,-1)) sub_0acf9a0(dc,id,-1);
        m_mask628|=U64(1)<<i;
    }
    return true;
}


// @func 0x001aefd0
bool Dismemberment::sub_01aefd0(U32 id)
{
    auto* p=owner();
    if (!p) return false;
    const Unk_DmLimbDef* limb=nullptr;
    for (U32 i=0;i<m_numLimbs && !limb;++i) limb=sub_01ad020(i,id);
    if (!limb) return false;
    I16 index=sub_09c78a0(sub_07dea90(p),limb->m_joint);
    if (index==-1 || !anim(p)) return false;
    auto* cache=(Unk_AnimDataSub28*)sub_09f88d0(anim(p));
    if (!cache) return false;
    auto* group=at<void*>(p,0x210);
    U8* bodies=at<U8*>(group,0x48);
    for (U32 i=0;i<at<U32>(at<void*>(p,0x210),0x10);++i) {
        auto* body=(RigidBody*)(bodies+i*0x120);
        if (!body || !sub_0909540(body) || (at<U32>(body,0xac)&0xe000)!=0x4000) continue;
        auto* spec=at<void*>(body,0xe8);
        if (!spec) continue;
        I32 joint=sub_07e00e0(p,at<U32>(spec,0x34));
        while (joint>index) joint=sub_09f6e20(cache,joint);
        if (joint==index) sub_0908d70(body,0);
    }
    return true;
}


// @func 0x001af1f0
bool Dismemberment::sub_01af1f0(U32 id)
{
    auto* p=owner();
    if (!p) return false;
    auto* ac=anim(p);
    if (!ac) return false;
    auto* cache=(const Unk_AnimDataSub28*)sub_09f8930(ac);
    if (!cache) return false;
    auto* sys=(Unk_AttachSystem*)sub_07e3df0((NdGameObject*)p);
    if (!sys) return false;
    auto* dc=(IDrawControl*)sub_07e0050(p);
    if (!dc) return false;
    I32 index=sub_01adbd0(id);
    if (!index) return false;
    U32 n=at<U32>(sys,4);
    for (U32 i=0;i<n;++i) {
        auto* point=GetPointSpec(sys,i);
        auto joint=at<I32>((void*)point,0x24);
        if (sub_08d8860(joint,index,cache)) DisableCapsuleAmbientOccluder(dc,joint);
    }
    return true;
}


// @func 0x001af370
bool Dismemberment::sub_01af370(U32 id)
{
    if (id!=0x9c4fb3b0) return false;
    // Q14: test the owner record on its own branch before the id check so the false path can return directly.
    auto* p = m_hChar.m_pRec ? owner() : nullptr;
    if (!p) return false;
    slot<void>(slot<void*>(p,0x370),0xf8,false);
    slot<void>(slot<void*>(p,0x370),0xc8);
    slot<void>(slot<void*>(p,0x370),0xc0,10.f);
    return true;
}


// @func 0x001af500
U32 Dismemberment::sub_01af500(U32 id)
{
    auto* p=owner();
    if (!p) return 0;
    auto* ac=anim(p);
    if (!ac) return 0;
    I32 index=sub_01adbd0(id);
    return index?sub_09fb8e0(ac,index):0;
}

// Per-effect record assignment skips the 12 alignment bytes after the id.
static void dmCopyEffect(void* dst,const void* src)
{
    memcpy(dst,src,4);
    memcpy((U8*)dst+0x10,(const U8*)src+0x10,0x30);
}


// @func 0x001af890
Unk_DmLimbDef* sub_01af890(Unk_DmLimbDef* dst,const Unk_DmLimbDef* src)
{
    memcpy(dst,src,0x14);
    const int effects[]={0x20,0x60,0xa0,0xe0,0x120,0x170,0x1c0,0x200,0x240,0x290};
    for (int off:effects)
        dmCopyEffect((U8*)dst+off,(const U8*)src+off);
    const int ids[]={0x160,0x1b0,0x280};
    for (int off:ids)
        memcpy((U8*)dst+off,(const U8*)src+off,4);
    memcpy((U8*)dst+0x2d0,(const U8*)src+0x2d0,16);
    return dst;
}


// @func 0x001af5d0
bool Dismemberment::sub_01af5d0(U32 id,Unk_DmSet* set,Unk_DmLimbDef* out)
{
    out->m_limbId=0;
    auto* dc=(IDrawControl*)sub_01ac7b0();
    if (!dc) return false;
    const Unk_DmLimbDef* match=nullptr;
    U32 n=0, meshes[kMaxLimbs], values[kMaxLimbs];
    U64 mask=0;
    for (U32 i=0;i<m_numLimbs;++i) {
        if (!m_limbs[i] || m_limbs[i]->m_limbId!=id || sub_0ad00f0(dc,m_410[i],-1) || sub_01af490(i)) continue;
        match=m_limbs[i];
        meshes[n]=m_410[i];
        values[n]=m_510[i];
        if ((m_610>>i)&1) mask|=U64(1)<<n;
        ++n;
    }
    if (!match || !n || !match->m_model) return false;
    at<U32>(set,0)=match->m_model;
    at<U32>(set,4)=sub_0beed50(match->m_model);
    set->m_count=n;
    for (U32 i=0;i<n;++i) {
        at<void*>(set,0x18+8*i)=sub_09cb420(meshes[i]);
        set->m_218[i]=meshes[i];
        set->m_518[i]=values[i];
        set->m_618|=mask&(U64(1)<<i);
    }
    sub_01af890(out,match);
    return true;
}


// @func 0x001afd80
U32 Dismemberment::GatherMaterialsForHiddenRenderables(U32* pMatIds,U32 maxMatIds)
{
    RECON_ASSERT(pMatIds,"pMatIds",DISMEMBERMENT_FILE,"GatherMaterialsForHiddenRenderables",0x525);
    RECON_ASSERT(maxMatIds>0,"maxMatIds > 0",DISMEMBERMENT_FILE,"GatherMaterialsForHiddenRenderables",0x526);
    auto* dc=(Unk_DmDrawControl*)sub_01ac7b0();
    if (!dc) return 0;
    U32 count=0;
    for (U32 i=0;i<dc->m_numSets;++i) {
        for (auto& entry:dc->m_pSets[i].m_slots) {
            auto* inst=entry.m_pInst;
            if (!inst) continue;
            U32 n=Unk_DmNumSubMeshes(inst);
            for (U32 j=0;j<n;++j) {
                auto* flags=(const U64*)(sub_0afb7f0((Unk_FgInstance*)inst)+0xf0);
                if ((flags[j/64]>>(j%64))&1) continue;
                auto* sub=Unk_DmSubMeshes(inst)+j;
                if (!sub || !sub->m_pDef) continue;
                U32 id=sub->m_pDef->m_meshId, k=0;
                while (k<count && pMatIds[k]!=id) ++k;
                if (k<count) continue;
                RECON_ASSERT(count<maxMatIds,"numMatIds < maxMatIds",DISMEMBERMENT_FILE,"GatherMaterialsForHiddenRenderables",0x55f);
                pMatIds[count++]=id;
                if (count==maxMatIds) return count;
            }
        }
    }
    return count;
}


// @func 0x001b0040
void Dismemberment::sub_01b0040(U32 id,Process* target)
{
    for (U32 i=0;i<m_numLimbs;++i) {
        auto* limb=m_limbs[i];
        if (!limb || limb->m_limbId!=id || !((m_mask620>>i)&1)) continue;
        auto* fx=m_fx[i];
        if (!fx || !fx->m_effect) continue;
        U32 joint=fx->m_joint?fx->m_joint:limb->m_joint;
        if (!joint) joint=sub_01ad520(id);
        sub_01b0220(fx->m_effect,joint,target);
    }
}


// @func 0x001b0220
void Dismemberment::sub_01b0220(U32 id,U32 joint,Process* target)
{
    auto* p=owner();
    if (!p) return;
    for (int pass=0;pass<2;++pass) {
        auto* root=pass?at<Process*>(&g_1769bb0,0x110):p;
        if (!root) return;
        for (auto* child=sub_0a7dd00(root);child;child=sub_0a7dd20(child)) {
            if (!Unk_TypeRecordIsA(child->field_38,&g_16456c0)) continue;
            if (pass && Unk_ProcessFromHandle(at<Unk_ProcessHandleRec*>(child,0xd0),at<U32>(child,0xd8))!=p) continue;
            if (at<U32>(child,0xcc)!=id || at<U32>(child,0xe4)!=joint) continue;
            if (target) {
                ((NdParticleTracker*)child)->sub_07c36a0(target);
                if (!pass) slot<void>(child,0xc8,target);
            } else sub_0a7f5b0(child);
            break;
        } }
}

void* sub_07c01e0(Character*);
bool IsRagdollPhysicalized(Character*);
void sub_08e4320();
void sub_08e43c0();
I32 sub_08d5cb0(void*,U32);
void* sub_08d4be0(void*,I32);
Unk_Vec4 sub_0909b20(const RigidBody*);
struct Composite939;
bool sub_091c500(Composite939*,U32);
void sub_091dd60(void*,U32);
void sub_0909b90(RigidBody*,const Unk_Vec4*,const Unk_Vec4*);
float sub_0104ae0(float,float);
float sub_0104b10();
float sub_0c6f700();
Unk_Vec4 sub_0c6ff60(const Unk_Vec4&,const Unk_Vec4&,const float&);
struct ResolvedLook;
void sub_0bee270(ResolvedLook*);


// @func 0x001afc00
void sub_01afc00(Process* p,U32 id,Unk_Vec4* out)
{
    auto* rig=sub_07c01e0((Character*)p);
    if (rig && IsRagdollPhysicalized((Character*)p)) {
        auto* sys=(Unk_AttachSystem*)sub_07e05f0(p);
        if (!sys) return;
        auto point=FindPointIndexById(sys,id);
        if (point==0xff) return;
        auto index=sub_0a05500(sys,point);
        if (!index) return;
        sub_08e4320();
        for (U32 i=0;i<sub_08d2850(rig);++i) {
            if (sub_08d5cb0(rig,i)!=index) continue;
            if (void* data=sub_08d4be0(rig,i)) {
                *out=at<Unk_Vec4>(data,0x230);
                break;
            }
        }
        sub_08e43c0();
    } else if (void* group=at<void*>(p,0x210)) {
        auto* body=at<U8*>(group,0x48);
        for (U32 i=0;i<at<U32>(group,0x10);++i,body+=0x120) {
            if (!body || (at<U32>(body,0xac)&0xe000)!=0x4000) continue;
            auto* desc=at<void*>(body,0xe8);
            if (desc && at<U32>(desc,0x30)==id) {
                *out=sub_0909b20((RigidBody*)body);
                break;
            }
        }
    }
}


// @func 0x001ae060
bool Dismemberment::sub_01ae060(const Unk_DismembermentHit* hit)
{
    auto* p=owner();
    if (!p) return false;
    alignas(16) U8 look[0x700];
    sub_0bee270((ResolvedLook*)look);
    alignas(16) Unk_DmLimbDef limb={};   // failure reads m_model, zero-initialized here
    if (!sub_01af5d0(hit->m_limbId,(Unk_DmSet*)look,&limb)) return !limb.m_model;
    Unk_Vec4 velocity=_mm_setzero_ps();
    if (hit->field_20) sub_01afc00(p,hit->m_limbId,&velocity);
    velocity.m+=hit->m_impulse.m;
    for (int i=0;i<4;++i) sub_0c6f700();
    alignas(16) U8 args[0x160]={};
    at<Unk_ProcessHandleRec*>(args,0)=p->m_pHandle;
    at<U32>(args,8)=p->field_8c;
    at<U32>(args,0x10)=hit->m_kind;
    U32 joint=limb.m_joint?limb.m_joint:sub_01ad520(hit->m_limbId);
    at<U32>(args,0x14)=joint;
    at<Unk_Vec4>(args,0x20)=velocity;
    for (int i=0;i<4;++i) dmCopyEffect(args+0x30+0x40*i,(U8*)&limb+0x60+0x40*i);
    at<U32>(args,0x130)=at<U32>(&limb,0x160);
    at<U32>(args,0x154)=GatherMaterialsForHiddenRenderables((U32*)(args+0x134),8);
    auto loc=at<BoundFrame>(p,0xd0).GetLocatorWs();
    Unk_SpawnInfo_14ed1f0 info(0x77b29b37,at<Process*>(&g_1769bb0,0xc0),&loc,args);
    at<U32>(&info,0x60)=limb.m_model;
    at<void*>(&info,0x88)=look;
    auto* spawned=sub_0a80bb0(&info,nullptr);
    if (!spawned) return false;
    sub_01b0040(hit->m_limbId,spawned);
    sub_01ad610(at<U32>(&limb,0x1b0),joint);
    if (hit->field_21)
        sub_01ad710(at<U32>(&limb,0x170),joint,&at<Unk_Vec4>(&limb,0x180),&at<Unk_Vec4>(&limb,0x190));
    sub_01ac400(at<U32>(&limb,0x280),(NdGameObject*)p);
    return true;
}


// @func 0x001ae520
bool Dismemberment::sub_01ae520(const Unk_DismembermentHit* hit)
{
    auto* p=owner();
    if (!p || !anim(p)) return false;
    auto* cache=(Unk_AnimDataSub28*)sub_09f88d0(anim(p));
    if (!cache) return false;
    U32 id=hit->m_limbId;
    void* limb=nullptr;
    for (U32 i=0;i<m_numLimbs && !limb;++i) limb=(void*)sub_01ad020(i,id);
    if (!limb) return false;
    auto* spec=at<U32>(limb,0x20)?(U8*)limb+0x20:nullptr;
    sub_01b0040(id,nullptr);
    U32 joint=at<U32>(limb,0x2c0);
    if (!joint) joint=at<U32>(limb,4);
    if (!joint) joint=sub_01ad520(id);
    sub_01ad610(at<U32>(limb,0x2d0),joint);
    if (hit->field_21)
        sub_01ad710(at<U32>(limb,0x290),joint,&at<Unk_Vec4>(limb,0x2a0),&at<Unk_Vec4>(limb,0x2b0));
    sub_01ac400(at<U32>(limb,0x2d4),(NdGameObject*)p);
    if (!spec) return false;
    auto* skel=sub_07dea90(p);
    U32 jointId=at<U32>(spec,0x30);
    I16 index=jointId?sub_09c78a0(skel,jointId):sub_01adbd0(id);
    auto* loc=(const Locator*)sub_09f6a80((const Unk_AnimDataSub28*)cache,(U32)index);
    Locator spawn(loc->m_pos.m+UnkQ_Rotate(loc->m_rot.m,at<Unk_Vec4>(spec,0x10).m),
                  UnkQ_Mul(loc->m_rot.m,at<Unk_Vec4>(spec,0x20).m));
    Unk_SpawnInfo_14ed1f0 info(0x2db62a42,at<Process*>(&g_1769bb0,0xc0),&spawn);
    at<U32>(&info,0x60)=at<U32>(spec,0);
    auto* child=sub_0a80bb0(&info,nullptr);
    if (!child) return false;
    slot<void>(child,0xc8,p);
    at<U8>(child,0x3ff)=0;
    auto* group=at<Composite939*>(child,0x210);
    if (!group) return true;
    sub_091c500(group,3);
    sub_091dd60(group,9);
    for (U32 i=0;i<at<U32>(group,0x10);++i) {
        U8* b=at<U8*>(group,0x48)+i*0x120;
        if (b) b[0xad]|=0x10;
    }
    Unk_Vec4 velocity=_mm_setzero_ps();
    if (hit->field_20) sub_01afc00(p,id,&velocity);
    velocity.m+=hit->m_impulse.m;
    float speed=__builtin_sqrtf(dot(velocity.m,velocity.m));
    if (!(speed>0)) return true;
    float x=2*sub_0c6f700()-1, y=2*sub_0c6f700()-1, z=2*sub_0c6f700()-1;
    Unk_Vec4 angular=_mm_setr_ps(x,y,z,y)*_mm_set1_ps(20*sub_0c6f700()+10);
    auto v=velocity.m;
    auto cross=_mm_permute_ps(v*_mm_set_ss(1)-_mm_permute_ps(v,9)*_mm_setr_ps(0,1,0,0),9);
    Unk_Vec4 side=unit(cross,_mm_set_ss(1));
    for (U32 i=0;i<at<U32>(group,0x10);++i) {
        auto* b=(RigidBody*)(at<U8*>(group,0x48)+i*0x120);
        if (!b) continue;
        float angle=sub_0104ae0(0,6.2831853f);
        float radius=__builtin_sqrtf(sub_0104b10());
        radius*=sub_0104ae0(0,6);
        __m128 dir=v+sub_0c6ff60(side,velocity,angle).m*_mm_set1_ps(radius);
        float scale=speed+speed*(sub_0c6f700()*.4f-.2f);
        Unk_Vec4 linear=unit(dir,_mm_setzero_ps())*_mm_set1_ps(scale);
        sub_0909b90(b,&linear,&angular);
    }
    return true;
}


// @func 0x001ac870
bool Dismemberment::sub_01ac870()
{
    if (!at<U32>(g_156a488,0x33e0) || g_15dee08[0x32] || (I32)m_630<0 || !m_mask628)
        return false;
    auto* p=owner();
    if (!p || !slot<bool>(p,0x6c0)) return false;
    I32 age[4];
    at<void(*)(I32*,Process*)>(*(void**)p,0xb0)(age,p);
    if (age[0]<300) return false;
    auto* group=at<void*>(p,0x210);
    if (!group || !at<void*>(group,0x78) || !at<U32>(group,0x2c)) return false;
    auto* controller=*at<void**>(group,0x78);
    if (!controller) return false;
    auto* rig=slot<void*>(controller,0x28);
    if (!rig) return false;
    float maximum=0;
    for (U32 i=0;i<sub_08d2850(rig);++i) {
        auto* bodies=at<U8*>(rig,0x58);
        if (!bodies) continue;
        auto v=sub_0a6c600((RigidBody*)(bodies+i*0x60)).m;
        float speed2=dot(v,v);
        if (speed2>maximum) maximum=speed2;
    }
    return maximum<.0016f;
}

struct Unk_Ray {
    void SetSourcePosWs(const Unk_Vec4&);
    void SetDestPosWs(const Unk_Vec4&);
    RigidBody* GetHitBody() const;
};


// @func 0x001aca90
void Dismemberment::sub_01aca90()
{
    auto* ray=dmRay();
    auto& flags=at<U8>(ray,0x5a);
    if (m_638) {
        if (!(flags&2)) return;
        if (flags&4) {
            auto start=at<Unk_Vec4>(ray,0).m;
            auto dir=at<Unk_Vec4>(ray,0x10).m-start;
            auto pos=start+dir*_mm_set1_ps(at<float>(ray,0x40)/__builtin_sqrtf(dot(dir,dir)));
            __m128 rot=sub_01b0160().m;
            BoundFrame point(Locator(pos,rot),Unk_Binding(ray->GetHitBody()));
            U32 material=at<U16>(ray,0x26);
            bool alternate=material<=63 && ((0x8000000018000000ull>>material)&1);
            U32 fx=at<U32>((void*)m_638,alternate?0x200:at<U32>(at<void*>(&g_1524a70,0),0x3200)?0x240:0x1c0);
            sub_08cffe0(g_16970f0,&point,fx,nullptr,0,DISMEMBERMENT_FILE,0x5f0);
        }
        flags&=~1;
        m_638=0;
        --m_630;
    } else if (!(flags&1)) {
        auto* p=owner();
        const Unk_DmLimbDef* defs[kMaxLimbs];
        U32 count=sub_01b0100(defs);
        if (m_630>count) m_630=count-1;
        auto* limb=defs[m_630];
        flags|=1;
        auto* skel=sub_07dcab0((NdGameObject*)p);
        I16 joint=sub_09c78a0(skel,limb->m_joint);
        auto* loc=(const Locator*)sub_09f6a80((const Unk_AnimDataSub28*)((U8*)skel+0x28),(U32)joint);
        int off=at<U32>(at<void*>(&g_1524a70,0),0x3200)?0x240:0x1c0;
        auto pos=loc->m_pos.m+UnkQ_Rotate(loc->m_rot.m,at<Unk_Vec4>((void*)limb,off+0x10).m);
        pos+=_mm_setr_ps(0,.2f,0,.2f);
        ray->SetSourcePosWs(pos);
        ray->SetDestPosWs(pos+_mm_setr_ps(0,-.5f,0,-.5f));
        m_638=(U64)limb;
    }
}
