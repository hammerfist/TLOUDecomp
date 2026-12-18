// t1ps4/src/game/net/net-interactable-manager.cpp (TU 436, 0x411420..0x411cc9, 16 functions).
// Reconstruction by opus55-speech-1.  Path, the class name NetInteractableManager and
// AddNetInteractable from the assert strings in 0x411830; "NetInteractable" is the name
// prefix built by 0x4116e0.
//
// A fixed table of 64 networked interactables: a parallel array of user ids (Process
// +0xa8; 0 = free) and of 0x28-byte entries holding a handle to the object, frame stamps
// (g_156a480->field_250, 300 per unit [I]) and a pair of owner ids.
//
// The paired sub_0c84ff0(0x16, 1) / sub_0c84ff0(0x16, 0) calls on several failure paths
// look like a message macro on channel 0x16 whose text was compiled out; reproduced by
// Unk_NetMsgMark (INFERRED).
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/script.h"    // StringToStringId
#include "unk/startup.h"   // g_156a480
#include "unk/msg.h"       // sub_0c84ff0

#define NET_INTERACTABLE_MANAGER_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/net/net-interactable-manager.cpp"

static const uint32_t kMaxNetInteractables = 0x40;   // [V] loop bound
static const float    kFramesPerUnit       = 300.0f; // [V] divisor of frame differences
static const float    kOwnerTimeout        = 5.0f;   // [V]

void  sub_0c81070(void* p);   // corelib operator delete[] [I]

// net-game-manager.cpp (TU not reconstructed): the net game manager object at g_15d5d40.
struct Unk_NetGameSettings
{
    uint8_t pad_00[0x1c];
    float   m_interactableTimeout;   // +0x1c [V] compared against entry ages
};
extern uint8_t g_15d5d40[];
bool                 sub_03f3780(void* pMgr);
Unk_NetGameSettings* sub_03ee260(void* pMgr);
void                 sub_03f1850(void* pMgr, uint32_t ownerId);
// net-event-pickup.cpp: report an interactable whose object is gone / timed out [I].
void                 sub_041ef90(uint32_t userId);

static inline void Unk_NetMsgMark()
{
    sub_0c84ff0(0x16, 1);
    sub_0c84ff0(0x16, 0);
}

static inline int32_t Unk_NetFrame()
{
    return g_156a480->field_250;
}

struct Unk_NetInteractableEntry
{
    Unk_NetInteractableEntry() : m_pRec(NULL), m_objId(0), m_ownerFrame(0), m_addFrame(0), m_frame20(0) {}

    bool IsValid() const
    {
        if (m_pRec == NULL || m_objId == 0)
            return false;
        Process* p = m_pRec->m_pProcess;
        return p != NULL && p->field_8c == m_objId;
    }

    Unk_ProcessHandleRec* m_pRec;         // +0x00 [V] handle to the object
    uint32_t              m_objId;        // +0x08 [V]
    uint32_t              pad_0c;
    int32_t               m_ownerFrame;   // +0x10 [V] frame of the last owner change
    int32_t               m_addFrame;     // +0x14 [V] frame passed to AddNetInteractable
    uint32_t              m_owner0;       // +0x18 [V]
    uint32_t              m_owner1;       // +0x1c [V]
    int32_t               m_frame20;      // +0x20 [V]
    uint8_t               m_locked;       // +0x24 [V]
    uint8_t               pad_25[3];
};

class NetInteractableManager
{
public:
    NetInteractableManager();
    void     Init();
    void     Clear();
    void     Shutdown();
    void     Update();
    uint32_t sub_04116c0();
    uint32_t NextId();
    uint32_t MakeName(int32_t a, int32_t b);
    void     KillAll();
    bool     AddNetInteractable(Process* pObj, const int32_t* pFrame);
    void     RemoveNetInteractable(uint32_t userId, bool kill);
    bool     sub_0411a30(uint32_t userId, uint32_t owner0, uint32_t owner1);
    Unk_NetInteractableEntry* Find(uint32_t userId);
    void     SetOwners(uint32_t userId, uint32_t owner0, uint32_t owner1);
    void     ClearOwners(uint32_t userId);
    void     SetLocked(uint32_t userId, bool locked);

    // The out-of-line Find (0x411b70) is also inlined everywhere else.
    Unk_NetInteractableEntry* FindInline(uint32_t userId)
    {
        // Q14: Use this loop form to match the index and address calculation.
        for (I32 i = 0; i <= kMaxNetInteractables - 1; i++) {
            if (m_pUserIds[i] == userId)
                return &m_pEntries[i];
        }
        return NULL;
    }

    uint32_t*                 m_pUserIds;   // +0x00 [V] 0x40 entries
    Unk_NetInteractableEntry* m_pEntries;   // +0x08 [V] 0x40 entries
    uint32_t                  m_counter;    // +0x10 [V]
};

// @func 0x00411420
NetInteractableManager::NetInteractableManager()
    : m_pUserIds(NULL), m_pEntries(NULL), m_counter(0)
{
}

// @func 0x00411430
void NetInteractableManager::Init()
{
    m_pUserIds = new uint32_t[kMaxNetInteractables];
    m_pEntries = new Unk_NetInteractableEntry[kMaxNetInteractables];
    Clear();
}

// @func 0x00411500
void NetInteractableManager::Clear()
{
    memset(m_pUserIds, 0, kMaxNetInteractables * sizeof(uint32_t));
    memset(m_pEntries, 0, kMaxNetInteractables * sizeof(Unk_NetInteractableEntry));
    m_counter = 0;
}

// @func 0x00411570
void NetInteractableManager::Shutdown()
{
    if (m_pUserIds) {
        sub_0c81070(m_pUserIds);
        m_pUserIds = NULL;
    }
    if (m_pEntries) {
        sub_0c81070(m_pEntries);
        m_pEntries = NULL;
    }
}

// @func 0x004115b0
// Reports entries whose object is gone, or older than the game's timeout.
void NetInteractableManager::Update()
{
    if (!sub_03f3780(g_15d5d40))
        return;
    Unk_NetGameSettings* pSettings = sub_03ee260(g_15d5d40);
    if (pSettings == NULL)
        return;

    for (size_t i = 0; i < kMaxNetInteractables; i++) {
        uint32_t userId = m_pUserIds[i];
        if (userId == 0)
            continue;
        Unk_NetInteractableEntry* pEntry = &m_pEntries[i];
        if (pEntry == NULL)
            continue;
        if (!pEntry->IsValid()) {
            sub_041ef90(userId);
            continue;
        }
        float timeout = pSettings->m_interactableTimeout;
        if (!(timeout >= 0.0f))
            continue;
        if (pEntry->m_addFrame / kFramesPerUnit == 0.0f)
            continue;
        if ((Unk_NetFrame() - pEntry->m_addFrame) / kFramesPerUnit > timeout)
            sub_041ef90(userId);
    }
}

// @func 0x004116c0
uint32_t NetInteractableManager::sub_04116c0()
{
    return 0;
}

// @func 0x004116d0
uint32_t NetInteractableManager::NextId()
{
    return ++m_counter;
}

// @func 0x004116e0
// String id of "NetInteractable-<a>-<b>".
uint32_t NetInteractableManager::MakeName(int32_t a, int32_t b)
{
    char name[0x20];
    sprintf(name, "%s-%i-%i", "NetInteractable", a, b);
    return StringToStringId(name, true);
}

// @func 0x00411720
// Kill every live object in the table, then clear it.
void NetInteractableManager::KillAll()
{
    for (size_t i = 0; i < kMaxNetInteractables; i++) {
        Unk_NetInteractableEntry* pEntry = &m_pEntries[i];
        if (Process* p = Unk_ProcessFromHandle(pEntry->m_pRec, pEntry->m_objId))
            sub_0a7f5b0(p);
    }
    Clear();
}

// @func 0x00411830
// AddNetInteractable (string-evidence): (re)use the object's slot, else the first free one.
bool NetInteractableManager::AddNetInteractable(Process* pObj, const int32_t* pFrame)
{
    uint32_t userId = pObj->field_a8;
    int32_t  slot   = -1;
    for (size_t i = 0; i < kMaxNetInteractables; i++) {
        if (m_pUserIds[i] == userId) {
            Unk_NetMsgMark();
            slot = (int32_t)i;
            goto found;
        }
        if (slot == -1)
            slot = m_pUserIds[i] == 0 ? (int32_t)i : slot;
    }
    if (slot == -1) {
        // UNRESOLVED: the formatter receives the constant 0 as "total".
        RECON_ASSERTF(false, "false", NET_INTERACTABLE_MANAGER_FILE, "AddNetInteractable", 0x8f,
                      "NetInteractableManager - too many interactables! total = %i\n", 0);
        return false;
    }
found:
    m_pUserIds[slot] = userId;
    Unk_NetInteractableEntry& entry = m_pEntries[slot];
    if (pObj) {
        entry.m_pRec  = pObj->m_pHandle;
        entry.m_objId = pObj->field_8c;
    } else {
        entry.m_pRec  = NULL;
        entry.m_objId = 0;
    }
    entry.m_ownerFrame = 0;
    entry.m_addFrame   = *pFrame;
    entry.m_owner0     = 0;
    entry.m_owner1     = 0;
    entry.m_frame20    = 0;
    entry.m_locked     = 0;
    return true;
}

// @func 0x00411970
void NetInteractableManager::RemoveNetInteractable(uint32_t userId, bool kill)
{
    Unk_NetMsgMark();
    // Q14: Use this loop form to match the index and address calculation.
    for (I32 i = 0; i <= kMaxNetInteractables - 1; i++) {
        if (m_pUserIds[i] == userId) {
            if (kill)
                sub_0a7f5c0(m_pEntries[i].m_pRec, m_pEntries[i].m_objId);
            m_pUserIds[i] = 0;
            memset(&m_pEntries[i], 0, sizeof(Unk_NetInteractableEntry));
            return;
        }
    }
    Unk_NetMsgMark();
}

// @func 0x00411a30
// May the pair (owner0, owner1) take the interactable?  Unlocked entries only, and not
// within kOwnerTimeout of the last change; a stale foreign claim is released.
bool NetInteractableManager::sub_0411a30(uint32_t userId, uint32_t owner0, uint32_t owner1)
{
    // Q14: keep the search index signed until the entry address is formed.
    Unk_NetInteractableEntry* pEntry = NULL;
    for (I32 i = 0; i < kMaxNetInteractables; ++i) {
        if (m_pUserIds[i] == userId) {
            pEntry = &m_pEntries[i];
            break;
        }
    }
    // Q14: Leave the locked or missing entry case last to match branch order.
    if (pEntry && !pEntry->m_locked) {
        int32_t frame = Unk_NetFrame();
        if ((frame - pEntry->m_frame20) / kFramesPerUnit < kOwnerTimeout)
            return false;

        if ((pEntry->m_owner0 == 0 || pEntry->m_owner0 == owner0) &&
            (pEntry->m_owner1 == 0 || pEntry->m_owner1 == owner1))
            return true;
        if (pEntry->m_owner0 == owner0 && pEntry->m_owner1 != owner1)
            return false;

        if ((frame - pEntry->m_ownerFrame) / kFramesPerUnit > kOwnerTimeout) {
            sub_03f1850(g_15d5d40, pEntry->m_owner0);
            Unk_NetMsgMark();
            pEntry->m_owner0 = 0;
            pEntry->m_owner1 = 0;
            return true;
        }
        return false;
    }
    Unk_NetMsgMark();
    return false;
}

// @func 0x00411b70
Unk_NetInteractableEntry* NetInteractableManager::Find(uint32_t userId)
{
    return FindInline(userId);
}

// @func 0x00411ba0
void NetInteractableManager::SetOwners(uint32_t userId, uint32_t owner0, uint32_t owner1)
{
    Unk_NetInteractableEntry* pEntry = FindInline(userId);
    if (pEntry == NULL) {
        Unk_NetMsgMark();
        return;
    }
    pEntry->m_owner0     = owner0;
    pEntry->m_owner1     = owner1;
    pEntry->m_ownerFrame = Unk_NetFrame();
}

// @func 0x00411c20
void NetInteractableManager::ClearOwners(uint32_t userId)
{
    Unk_NetInteractableEntry* pEntry = FindInline(userId);
    if (pEntry == NULL) {
        Unk_NetMsgMark();
        return;
    }
    pEntry->m_owner0 = 0;
    pEntry->m_owner1 = 0;
}

// @func 0x00411c80
void NetInteractableManager::SetLocked(uint32_t userId, bool locked)
{
    if (Unk_NetInteractableEntry* pEntry = FindInline(userId)) {
        pEntry->m_owner0 = 0;
        pEntry->m_owner1 = 0;
        pEntry->m_locked = locked;
    }
}
