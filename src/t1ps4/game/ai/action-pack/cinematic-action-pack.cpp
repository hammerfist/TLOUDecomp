// t1ps4/src/game/ai/action-pack/cinematic-action-pack.cpp (TU 101, 0x8f970..0x909dc, 36 functions;
// 36 reconstructed here).  Reconstruction by o55-gai-12.
//
// Path evidence: the assert file string 'c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/
// action-pack/cinematic-action-pack.cpp' in the constructor (0x8fb4a), with the function name
// 'CinematicActionPack' and the expression 'GetDef()'.
//
// CinematicActionPack (unk/nav.h): the action pack of type kCinematicActionPack, used by up to
// eight processes at once.  Its def (sub_0090bf0, TU 102, an AI DC record found by m_defId) lists
// one typed DC entry per user; each entry names the roles (Character vf_708, 0x80e056d1 = any)
// that may take it.  vf_b8 adds a user with the entry index sub_008fc90 finds for it; vf_b0 / vf_a8
// test the users; vf_108 / vf_118 set and clear a per-user flag and vf_110 tests it for every def
// entry.  An optional action-pack mutex (m_pMutex, by name m_mutexNameId of the spawn info) is
// joined in the constructor and left in the destructor.  The entry accessors (0x8fc40, 0x8fec0,
// 0x8ff30, 0x8ff90) filter the user's entry by its DC type; 0x900f0 looks the character's
// animation record up in the entry's map (key 0xcde4b742 for processes of type 0xa5a63e9b, else the
// character config record +0x30, then the fallback key 0xf19e22dc).
//
// The non-virtual functions are free functions taking the base, as declared earlier in
// unk/game-ai.h by the callers' authors.
//
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/game-ai.h"          // Unk_CapDef, sub_0090bf0, Unk_CapAnimRecord, sub_0095be0
#include "unk/game-object.h"      // Character, g_1645530
#include "unk/gamelib-script.h"   // sub_0bebb00
#include "unk/memory.h"           // sub_0c6f700
#include "unk/nav.h"              // CinematicActionPack, Unk_ActionPackMutex, g_167b580
#include "unk/process.h"          // Process, Unk_ProcessFromHandle, Unk_TypeRecordIsA
#include "unk/script.h"           // sub_0bc4820
#include "unk/startup.h"          // g_1524a70

#define CINEMATIC_ACTION_PACK_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/action-pack/cinematic-action-pack.cpp"

static_assert(offsetof(CinematicActionPack, m_numUsers) == 0xb8, "m_numUsers offset");
static_assert(offsetof(CinematicActionPack, m_hUsers) == 0xd0, "m_hUsers offset");
static_assert(offsetof(CinematicActionPack, m_timer) == 0x178, "m_timer offset");
static_assert(sizeof(CinematicActionPack) == 0x190, "CinematicActionPack size");

static const U32 kAnyRole = 0x80e056d1;   // role id matching every user [V 0x8fdf5]

// DC type of a typed DC pointer: the word before it.  [V 0x8ff07]
static inline U32 Unk_CapEntryType(const Unk_CapEntry* p)
{
    return ((const U32*)p)[-1];
}

// The user's def entry (unchecked type), inlined in the typed accessors.  [V 0x8fc40]
static inline const Unk_CapEntry* Unk_CapUserEntry(const Unk_ActionPack* pAp, Process* pProcess)
{
    const CinematicActionPack* self = static_cast<const CinematicActionPack*>(pAp);
    I32 index = sub_008fc90(pAp, pProcess);
    if (index == -1)
        return NULL;
    const Unk_CapDef* pDef = self->GetDef();
    if (pDef == NULL)
        return NULL;
    return pDef->m_pEntries[index];
}

// @func 0x0008f970 sym=_ZN19CinematicActionPackC2ERK16Unk_CapSpawnInfo
CinematicActionPack::CinematicActionPack(const Unk_CapSpawnInfo& info)
    : Unk_ActionPack(kCinematicActionPack, info.m_offset, info.m_frame, info.m_pLevel, info.m_spawnerId)
{
    m_numUsers = 0;
    field_bc = info.field_84;
    m_usageTime = info.m_usageTime;
    m_defId = info.m_defId;
    field_c8_0 = info.field_8c;
    field_c8_1 = info.field_8d;
    field_c8_2 = info.field_8e;
    field_c8_3 = info.field_8f;
    field_c8_4 = info.field_90;
    for (int i = 0; i < 8; i++) {
        m_hUsers[i].m_pRec = NULL;
        m_hUsers[i].m_id = 0;
    }
    m_timer = 0;
    m_pMutex = NULL;
    m_pUserData = NULL;

    if (info.m_mutexNameId) {
        Unk_ActionPackMutex* pMutex = sub_0896290(&g_167b580, info.m_mutexNameId);
        if (pMutex) {
            sub_0895540(pMutex, this);
            m_pMutex = pMutex;
        }
    }

    RECON_ASSERT(GetDef(), "GetDef()", CINEMATIC_ACTION_PACK_FILE, "CinematicActionPack", 0x38);
    m_timer = 0;
}

// @func 0x0008fb80 sym=_ZNK19CinematicActionPack6GetDefEv
const Unk_CapDef* CinematicActionPack::GetDef() const
{
    if (m_defId == 0)
        return NULL;
    return sub_0090bf0(m_defId);
}

// @func 0x0008fba0 sym=_ZN19CinematicActionPackD2Ev
// @func 0x0008fbf0 sym=_ZN19CinematicActionPackD0Ev
CinematicActionPack::~CinematicActionPack()
{
    if (m_pMutex) {
        sub_0895710(m_pMutex, this);
        m_pMutex = NULL;
    }
}

// @func 0x0008fc40
const Unk_CapEntry* sub_008fc40(const Unk_ActionPack* pAp, Process* pProcess)
{
    return Unk_CapUserEntry(pAp, pProcess);
}

// @func 0x0008fc90
// The entry index of pProcess when it already uses the pack; otherwise, when the def has an entry
// left, the first entry not taken by a user whose role list holds kAnyRole or the process's role
// (Character vf_708; kAnyRole for other processes).  -1: none.
I32 sub_008fc90(const Unk_ActionPack* pAp, Process* pProcess)
{
    const CinematicActionPack* self = static_cast<const CinematicActionPack*>(pAp);
    for (U32 i = 0; i < self->m_numUsers; i++) {
        if (Unk_ProcessFromHandle(self->m_hUsers[i].m_pRec, self->m_hUsers[i].m_id) == pProcess)
            return self->m_userEntry[i];
    }

    U32 role = kAnyRole;
    if (Unk_TypeRecordIsA(pProcess->field_38, &g_1645530))
        role = static_cast<Character*>(pProcess)->vf_708();

    const Unk_CapDef* pDef = self->GetDef();
    if (pDef && pDef->m_count != self->m_numUsers) {
        for (U32 iEntry = 0; iEntry < pDef->m_count; iEntry++) {
            bool taken = false;
            for (U32 i = 0; i < self->m_numUsers; i++) {
                if (self->m_userEntry[i] == iEntry) {
                    taken = true;
                    break;
                }
            }
            if (taken)
                continue;
            const Unk_CapEntry* pEntry = pDef->m_pEntries[iEntry];
            if (pEntry == NULL)
                continue;
            const Unk_CapRoleList* pList = pEntry->m_pRoleList;
            for (U32 j = 0; j < pList->m_count; j++) {
                U32 r = pList->m_pRoles[j];
                if (r == kAnyRole || r == role)
                    return iEntry;
            }
        }
    }
    return -1;
}

// @func 0x0008fec0
// The user's entry when its type is 0x4d16731a or 0x3288e05f.
const Unk_CapAnimDef* sub_008fec0(const Unk_ActionPack* pAp, Character* pNpc)
{
    const Unk_CapEntry* pEntry = Unk_CapUserEntry(pAp, pNpc);
    if (pEntry == NULL)
        return NULL;
    U32 type = Unk_CapEntryType(pEntry);
    if (type == 0x4d16731a || type == 0x3288e05f)
        return (const Unk_CapAnimDef*)pEntry;
    return NULL;
}

// @func 0x0008ff30
const Unk_CapAnimDef* sub_008ff30(const Unk_ActionPack* pAp, Character* pNpc)
{
    const Unk_CapEntry* pEntry = Unk_CapUserEntry(pAp, pNpc);
    if (pEntry == NULL)
        return NULL;
    return Unk_CapEntryType(pEntry) == 0x4d16731a ? (const Unk_CapAnimDef*)pEntry : NULL;
}

// @func 0x0008ff90
const Unk_CapAnimSimple* sub_008ff90(const Unk_ActionPack* pAp, Character* pNpc)
{
    const Unk_CapEntry* pEntry = Unk_CapUserEntry(pAp, pNpc);
    if (pEntry == NULL)
        return NULL;
    return Unk_CapEntryType(pEntry) == 0x3abf9607 ? (const Unk_CapAnimSimple*)pEntry : NULL;
}

// @func 0x0008fff0
const char* CinematicActionPack::vf_38() const
{
    static char s_text[0x100];
    const char* pBase = Unk_ActionPack::vf_38();
    if (m_pMutex) {
        snprintf(s_text, 0x100, "%s (%d users)", pBase, m_pMutex->m_numUsers);
    } else {
        strncpy(s_text, pBase, 0x100);
        s_text[0xff] = 0;
    }
    return s_text;
}

// @func 0x00090060
void CinematicActionPack::vf_20()
{
}

// @func 0x00090070
// The def is not checked for NULL here.
const char* CinematicActionPack::vf_30() const
{
    return sub_0090bf0(m_defId)->m_name;
}

// @func 0x00090090
void CinematicActionPack::vf_18()
{
    m_numUsers = 0;
    m_timer = 0;
    Unk_ActionPack::vf_18();
}

// @func 0x000900b0
// After the base unregisters, a pack with bit 2 of +0xb4 set (set by the factory, TU 100 0x8f79d)
// runs its own complete destructor through the vtable (slot +0x00).
void CinematicActionPack::vf_50()
{
    Unk_ActionPack::vf_50();
    if (field_b4_2)
        this->~CinematicActionPack();
}

// @func 0x000900e0
void CinematicActionPack::vf_e0(const uint32_t* p)
{
    m_timer += *p;
}

// @func 0x000900f0
// Animation record of the character's entry: the entry's map value for the character's key, else
// for 0xf19e22dc.  Key 0xcde4b742 for processes of DC type 0xa5a63e9b; otherwise the NPC's config
// record (slot +0xa78) +0x30, or 0 for a non-NPC.
const Unk_CapAnimRecord* sub_00900f0(const Unk_ActionPack* pAp, Character* pNpc)
{
    U32 key = 0xcde4b742;
    if (!pNpc || !sub_0bebb00(pNpc->field_38, 0xa5a63e9b)) {
        Character* pChar = sub_0095be0(pNpc);
        key = 0;
        if (pChar) {
            typedef const U8* (*Fn)(Character*);
            const U8* pConfig = (*(Fn**)pChar)[0xa78 / 8](pChar);
            key = *(const U32*)(pConfig + 0x30);
        }
        if (pNpc == NULL)
            return NULL;
    }

    const Unk_CapAnimDef* pDef = sub_008fec0(pAp, pNpc);
    if (pDef == NULL)
        return NULL;
    const Unk_CapEntry* pEntry = (const Unk_CapEntry*)pDef;
    const Unk_CapAnimRecord* pRec = (const Unk_CapAnimRecord*)sub_0bc4820(pEntry->m_pAnimMap, key);
    if (pRec == NULL)
        pRec = (const Unk_CapAnimRecord*)sub_0bc4820(pEntry->m_pAnimMap, 0xf19e22dc);
    return pRec;
}

// @func 0x000901d0
const Unk_CapWeightedAnim* sub_00901d0(const Unk_ActionPack* pAp, Character* pNpc)
{
    return sub_0090270(sub_00900f0(pAp, pNpc));
}

// @func 0x00090270
// Entry picked at random with probability proportional to its weight; NULL without one.
const Unk_CapWeightedAnim* sub_0090270(const Unk_CapAnimRecord* pRec)
{
    if (pRec == NULL)
        return NULL;
    float total = 0.0f;
    for (I32 i = 0; i < pRec->m_numAnims; i++)
        total += pRec->m_pAnims[i].m_weight;
    float pick = sub_0c6f700() * total;
    float sum = 0.0f;
    for (I32 i = 0; i < pRec->m_numAnims; i++) {
        sum += pRec->m_pAnims[i].m_weight;
        if (sum >= pick)
            return &pRec->m_pAnims[i];
    }
    return NULL;
}

// @func 0x00090310
// The record is not checked for NULL.
U32 sub_0090310(const Unk_ActionPack* pAp, Character* pNpc)
{
    return sub_0090320(sub_00900f0(pAp, pNpc));
}

// @func 0x00090320
U32 sub_0090320(const Unk_CapAnimRecord* pRec)
{
    return *(const U32*)((const U8*)pRec + 0x30);   // UNRESOLVED: role of the record's +0x30
}

// @func 0x00090330
// Start the usage timer: now + m_usageTime seconds (300 ticks a second), or -300 when bit 1 of
// +0xc8 is set or m_usageTime is negative (or NaN).
void sub_0090330(Unk_ActionPack* pAp)
{
    CinematicActionPack* self = static_cast<CinematicActionPack*>(pAp);
    if (!self->field_c8_1 && self->m_usageTime >= 0.0f)
        self->m_timer = (I32)(self->m_usageTime * 300.0f) + g_1524a70.field_18->field_58;
    else
        self->m_timer = -300;
}

// @func 0x00090380
void sub_0090380(Unk_ActionPack* pAp, Process* pProcess)
{
    CinematicActionPack* self = static_cast<CinematicActionPack*>(pAp);
    if (self->m_pMutex)
        sub_08957c0(self->m_pMutex, pProcess);
}

// @func 0x000903a0
void sub_00903a0(Unk_ActionPack* pAp, Process* pProcess)
{
    CinematicActionPack* self = static_cast<CinematicActionPack*>(pAp);
    if (self->m_pMutex)
        sub_08958a0(self->m_pMutex, pProcess);
}

// @func 0x000903c0
bool CinematicActionPack::vf_a8()
{
    return m_numUsers != 0;
}

// @func 0x000903d0
bool CinematicActionPack::vf_b0(const void* pProcess)
{
    for (U32 i = 0; i < m_numUsers; i++) {
        if (Unk_ProcessFromHandle(m_hUsers[i].m_pRec, m_hUsers[i].m_id) == pProcess)
            return true;
    }
    return false;
}

// @func 0x000904c0
// No bound check on m_numUsers (8 handles).
bool CinematicActionPack::vf_b8(Process* pProcess)
{
    if (vf_b0(pProcess))
        return true;
    I32 index = sub_008fc90(this, pProcess);
    if (index == -1)
        return false;
    U32 n = m_numUsers;
    Unk_ProcessHandle* pHandle = &m_hUsers[n];
    Unk_ProcessHandleRec* pRec = NULL;
    U32 id = 0;
    if (pProcess) {
        pRec = pProcess->m_pHandle;
        id = pProcess->field_8c;
    }
    pHandle->m_pRec = pRec;
    pHandle->m_id = id;
    m_userEntry[n] = index;
    m_userDone[n] = 0;
    m_numUsers = n + 1;
    return true;
}

// @func 0x000906a0
bool CinematicActionPack::vf_100()
{
    if (!Unk_ActionPack::vf_98(true))
        return false;
    if (m_pMutex)
        return sub_0895990(m_pMutex, this);
    return true;
}

// @func 0x000906e0
void CinematicActionPack::vf_108(Process* pProcess)
{
    for (U64 i = 0; i < m_numUsers; i++) {
        if (Unk_ProcessFromHandle(m_hUsers[i].m_pRec, m_hUsers[i].m_id) == pProcess) {
            m_userDone[i] = 1;
            return;
        }
    }
}

// @func 0x000907d0
// The flags are tested for the def's entry count, not the user count.
bool CinematicActionPack::vf_110()
{
    const Unk_CapDef* pDef = GetDef();
    if (pDef) {
        for (U64 i = 0; i < pDef->m_count; i++) {
            if (!m_userDone[i])
                return false;
        }
    }
    return true;
}

// @func 0x00090820
void CinematicActionPack::vf_118(Process* pProcess)
{
    for (U64 i = 0; i < m_numUsers; i++) {
        if (Unk_ProcessFromHandle(m_hUsers[i].m_pRec, m_hUsers[i].m_id) == pProcess) {
            m_userDone[i] = 0;
            return;
        }
    }
}

// @func 0x00090910
// A user may use the pack while it is enabled and not player-blocked (bit 1 of +0xb4 without bit
// 4); another process only when bit 4 of +0xc8 is set and the def has an entry for it, or else
// when vf_100 allows it.
bool CinematicActionPack::vf_a0(Process* pProcess)
{
    if (vf_b0(pProcess)) {
        if (m_disabled)
            return false;
        return !(field_b4_1 && !field_b4_4);
    }
    if (field_c8_4 && sub_008fc90(this, pProcess) != -1)
        return true;
    return vf_100();
}

// @func 0x00090980
// The base result is ignored.
bool CinematicActionPack::RegisterSelfToNavPoly(Unk_NavPoly* pPoly)
{
    Unk_ActionPack::RegisterSelfToNavPoly(pPoly);
    if (m_pMutex)
        sub_0895480(m_pMutex, this);
    return true;
}

// @func 0x000909b0
void* CinematicActionPack::vf_40() const
{
    return m_pUserData;
}

// @func 0x000909c0
void CinematicActionPack::vf_48(void* p)
{
    m_pUserData = p;
}

// @func 0x000909d0
bool CinematicActionPack::vf_f8() const
{
    return field_c8_4;
}

// The binary passes a process to this slot. Use a free function until
// vf_c0's declaration is reconciled across all action pack classes.

// @func 0x00090550
void sub_0090550(CinematicActionPack* pack,Process* process)
{
    for (U32 i=0;i<pack->m_numUsers;i++) {
        auto& user=pack->m_hUsers[i];
        if (Unk_ProcessFromHandle(user.m_pRec,user.m_id)!=process) continue;
        U32 last=pack->m_numUsers-1;
        user.m_id=pack->m_hUsers[last].m_id;
        user.m_pRec=pack->m_hUsers[last].m_pRec;
        pack->m_userEntry[i]=pack->m_userEntry[last];
        pack->m_userDone[i]=pack->m_userDone[last];
        pack->m_numUsers=last;
    }
}
