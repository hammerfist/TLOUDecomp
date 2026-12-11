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
// Reconstructed here: the constructor, the DC set copy, mesh visibility, the mask queries
// and small helpers.  Not reconstructed (left out, see the report): 0x1ac400 (needs a
// declaration of blood-mask-util.cpp's sub_0043600), 0x1ac870, 0x1aca90, 0x1acf40,
// 0x1ad100, 0x1ad520, 0x1ad610, 0x1ad710, 0x1ad8d0, 0x1adc90, 0x1ade60, 0x1ae060,
// 0x1ae520, 0x1aed00, 0x1aefd0, 0x1af1f0, 0x1af370, 0x1af500, 0x1af5d0, 0x1af890,
// 0x1afc00, 0x1afd80 GatherMaterialsForHiddenRenderables, 0x1b0040, 0x1b0220.
//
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
    U8         pad_04[8];
    StringId32 m_meshA;    // +0x0c [V] mesh id passed to sub_01ac200
    StringId32 m_meshB;    // +0x10 [V] mesh id passed to sub_01ac200; 0xd37019f9 tested by sub_01adb30
};

// Second per-limb record (DC, looked up by id).  [V]
struct Unk_DmLimbFx
{
    U8   pad_00[0x49];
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

// Game interface slot +0x40 returns a bool here although unk/level.h declares it void. [V 0x1ad4f8]
static inline bool Unk_DmGameIfaceVf40()
{
    typedef bool (*Fn)(Unk_GameIface*);
    Unk_GameIface* p = Unk_GetGameIface();
    return ((Fn)(*(void***)p)[0x40 / 8])(p);
}

class Dismemberment
{
public:
    Dismemberment(Process* pChar, const Dismemberment* pSrc);
    void  sub_01ac580(const Unk_DmSet* pSet, bool force);
    void* sub_01ac7b0();
    void  sub_01ac840();
    bool  sub_01ac870();   // not reconstructed
    void  sub_01aca90();   // not reconstructed
    const Unk_DmLimbDef* sub_01ad020(U32 index, StringId32 limbId);
    bool  sub_01ad040();
    bool  sub_01ad050(U32 index);
    bool  sub_01ad060(const Unk_DmLimbKey* pKey);
    bool  sub_01ad0a0(const Unk_DmLimbKey* pKey);
    bool  sub_01ad0f0(U32 index);
    bool  sub_01ad880();
    bool  sub_01ad890(const Unk_DmLimbKey* pKey);
    I32   sub_01adb30(const Unk_DmLimbKey* pKey);
    I32   sub_01adbd0(U32 pointId);
    bool  sub_01af470(U32 index);
    bool  sub_01af490(U32 index);
    U32   sub_01b0100(const Unk_DmLimbDef** pOut);

    Unk_ProcessHandle    m_hChar;                // +0x000 [V] the character
    const Unk_DmLimbDef* m_limbs[kMaxLimbs];     // +0x010 [V]
    const Unk_DmLimbFx*  m_fx[kMaxLimbs];        // +0x210 [V]
    U32                  m_410[kMaxLimbs];       // +0x410 [V]
    U32                  m_510[kMaxLimbs];       // +0x510 [V]
    U64                  m_610;                  // +0x610 [V]
    U32                  m_numLimbs;             // +0x618 [V]
    U32                  pad_61c;
    U64                  m_mask620;              // +0x620 [V] one bit per limb
    U64                  m_mask628;              // +0x628 [V] one bit per limb ('is dismembered' [I])
    U32                  m_630;                  // +0x630 [V] 0x41
    U32                  pad_634;
    U64                  m_638;                  // +0x638 [V]
};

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
        m_610 = pSrc->m_610;
        m_numLimbs = pSrc->m_numLimbs;
        m_mask620 = pSrc->m_mask620;
        m_mask628 = pSrc->m_mask628;
        memcpy(m_limbs, pSrc->m_limbs, m_numLimbs * sizeof(m_limbs[0]));
        memcpy(m_fx, pSrc->m_fx, m_numLimbs * sizeof(m_fx[0]));
        memcpy(m_410, pSrc->m_410, m_numLimbs * sizeof(m_410[0]));
        memcpy(m_510, pSrc->m_510, m_numLimbs * sizeof(m_510[0]));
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
    for (U32 i = 0; i < m_numLimbs; i++) {
        if (m_limbs[i] != NULL && m_limbs[i]->m_limbId == pKey->m_limbId)
            return (m_mask620 >> i) & 1;
    }
    return false;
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
        if (Unk_DmGameIfaceVf40())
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
    for (U32 i = 0; i < m_numLimbs; i++) {
        if (m_limbs[i] != NULL && m_limbs[i]->m_limbId == pKey->m_limbId)
            return (m_mask628 >> i) & 1;
    }
    return false;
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
        U32 j;
        for (j = 0; j < n; j++) {
            if (pOut[j] == pDef)
                break;
        }
        if (j == n)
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
            BoundFrame frame = sub_0796fb0(pSpawner);
            rot = frame.GetLocatorWs().m_rot;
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
