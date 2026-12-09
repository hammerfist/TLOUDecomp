// shared/src/gamelib/gameplay/nav/nav-blocker-mgr.cpp (TU 888, 0x887810..0x887e21, 10 functions).
// Reconstruction by claude-opus.  Path from the assert strings.
//
// The nav blocker manager: one 0x9098-byte buffer holding the faction bit array (0x80
// bytes), a small header and a fixed pool of 0x200 nav blockers (0x48 bytes each, from
// +0x98), plus a parallel array of owner process handles.  Allocate takes the first free
// blocker (and lists every blocker when none is left); blockers whose owner process is gone
// are freed by sub_0887d50.
//
// Names with image evidence: SetFactionEnemyBits, Allocate (assert function names),
// NavBlockerMgr (message text 'NavBlockerMgr::Allocate'), NavBlockerBuffer and its
// kFactionBitArraySize (assert expression).  Everything else is a placeholder.
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "unk/startup.h"     // PushAllocator, PopAllocator, Unk_AllocContext
#include "unk/assert.h"
#include "unk/process.h"     // Process, Unk_ProcessFromHandle
#include "unk/nav.h"         // Unk_NavMeshHandle, sub_08990b0, sub_08990d0

#define NAV_BLOCKER_MGR_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/nav/nav-blocker-mgr.cpp"

void* sub_0c810b0(size_t size, uint32_t align);   // operator new[] (size, align)
void* operator new[](size_t size);
void  operator delete[](void* p) noexcept;

// Nav blocker (0x48 bytes, nav-blocker.cpp area).  Only the fields used here.
struct Unk_NavBlocker
{
    void sub_08a8c70(int a1, void* a2);   // INFERRED: initialise (TU 906)

    uint8_t           pad_00[0x10];
    Unk_NavMeshHandle m_hMesh;            // +0x10
    uint8_t           pad_18[4];
    uint32_t          m_ownerId;          // +0x1c owner process id (0: none)
    uint8_t           pad_20[4];
    uint8_t           m_flags;            // +0x24 bit 0: allocated
    uint8_t           pad_25[0x23];
};

struct NavBlockerBuffer
{
    enum { kFactionBitArraySize = 0x80, kNumBlockers = 0x200 };

    uint8_t        m_factionBits[kFactionBitArraySize];   // +0x00 0xef until set
    uint8_t        m_numFactions;                         // +0x80
    uint8_t        pad_81[3];
    uint32_t       m_size;                                // +0x84 sizeof(NavBlockerBuffer)
    uint32_t       m_numBlockers;                         // +0x88
    uint32_t       m_magic;                               // +0x8c 0xd0dabb1e
    uint8_t        pad_90[8];
    Unk_NavBlocker m_blockers[kNumBlockers];              // +0x98
};

// Owner handle of a blocker (16 bytes).  The array constructor clears both halves.
struct Unk_BlockerOwner : Unk_ProcessHandle
{
    Unk_BlockerOwner() { m_pRec = NULL; m_id = 0; }

    // INFERRED: the handle's validity test without the access bookkeeping.
    bool IsValid() const
    {
        if (m_pRec == NULL || m_id == 0)
            return false;
        const Process* p = m_pRec->m_pProcess;
        return p != NULL && p->field_8c == m_id;
    }
    Process* ToProcess() const { return Unk_ProcessFromHandle(m_pRec, m_id); }
};

class NavBlockerMgr
{
public:
    void            sub_0887810();
    void            sub_0887940();
    void            SetFactionEnemyBits(const void* pBits, int numFactions);
    Unk_NavBlocker* Allocate(Process* pOwner, int a2, void* a3);
    void            sub_0887c50(void* a1, Unk_NavBlocker* pBlocker);
    void            sub_0887d50();
    uint32_t        sub_0887dd0() const;
    Unk_NavBlocker* sub_0887de0(uint32_t index) const;

    NavBlockerBuffer* m_pBuffer;      // +0x00
    Unk_BlockerOwner* m_pOwners;      // +0x08 one per blocker
    uint32_t          m_numBlockers;  // +0x10
};

// @func 0x00887810
// INFERRED: Init.
void NavBlockerMgr::sub_0887810()
{
    Unk_AllocContext ctx = { 0x39 };
    PushAllocator(&ctx, "", 0, "");
    m_numBlockers = NavBlockerBuffer::kNumBlockers;
    m_pBuffer = (NavBlockerBuffer*)sub_0c810b0(sizeof(NavBlockerBuffer), 16);
    memset(m_pBuffer, 0, sizeof(NavBlockerBuffer));
    // UNRESOLVED: the original fills these 0x80 bytes with sixteen 8-byte stores, last first.
    memset(m_pBuffer->m_factionBits, 0xef, sizeof(m_pBuffer->m_factionBits));
    m_pBuffer->m_numFactions = 1;
    m_pBuffer->m_size = sizeof(NavBlockerBuffer);
    m_pBuffer->m_numBlockers = m_numBlockers;
    m_pBuffer->m_magic = 0xd0dabb1e;
    m_pOwners = new Unk_BlockerOwner[m_numBlockers];
    PopAllocator();
}

// @func 0x00887930
// INFERRED: size of the blocker buffer.
uint32_t sub_0887930()
{
    return sizeof(NavBlockerBuffer);
}

// @func 0x00887940
// INFERRED: Shutdown.
void NavBlockerMgr::sub_0887940()
{
    if (m_pBuffer) {
        delete[] (uint8_t*)m_pBuffer;
        m_pBuffer = NULL;
    }
    if (m_pOwners) {
        delete[] m_pOwners;
        m_pOwners = NULL;
    }
}

// @func 0x00887980
void NavBlockerMgr::SetFactionEnemyBits(const void* pBits, int numFactions)
{
    const uint32_t byteCount = (uint32_t)(numFactions * numFactions + 7) / 8;
    if (!(byteCount <= NavBlockerBuffer::kFactionBitArraySize)) {
        RECON_ASSERT_FAIL("byteCount <= NavBlockerBuffer::kFactionBitArraySize", NAV_BLOCKER_MGR_FILE,
                          "SetFactionEnemyBits", "", 0x3b);
        return;
    }
    m_pBuffer->m_numFactions = (uint8_t)numFactions;
    memcpy(m_pBuffer->m_factionBits, pBits, byteCount);
}

// @func 0x008879e0
Unk_NavBlocker* NavBlockerMgr::Allocate(Process* pOwner, int a2, void* a3)
{
    const uint32_t numBlockers = m_numBlockers;
    Unk_NavBlocker* pBlockers = m_pBuffer->m_blockers;
    Unk_NavBlocker* pAllocated = NULL;
    uint32_t i;
    for (i = 0; i < numBlockers; i++) {
        if (!(pBlockers[i].m_flags & 1)) {
            pAllocated = &pBlockers[i];
            break;
        }
    }
    if (pAllocated) {
        Unk_BlockerOwner& owner = m_pOwners[i];
        if (pOwner) {
            owner.m_pRec = pOwner->m_pHandle;
            owner.m_id = pOwner->field_8c;
            pAllocated->sub_08a8c70(a2, a3);
            pAllocated->m_ownerId = pOwner->field_8c;
        } else {
            owner.m_pRec = NULL;
            owner.m_id = 0;
            pAllocated->sub_08a8c70(a2, a3);
            pAllocated->m_ownerId = 0;
        }
        pAllocated->m_flags |= 1;
        return pAllocated;
    }

    puts("NavBlockerMgr::Allocate:  ran out of NavBlocker slots!");
    for (i = 0; i < numBlockers; i++) {
        Unk_NavBlocker* pBlocker = &pBlockers[i];
        if (!(pBlocker->m_flags & 1))
            continue;
        Process* pProcess = m_pOwners[i].ToProcess();
        const Unk_NavMesh* pMesh = sub_08990d0(&pBlocker->m_hMesh);
        const char* meshName = pMesh ? pMesh->m_name : "?";
        printf("NavBlocker %3d: navmesh '%s', owner '%s'\n", i, meshName,
               pProcess ? pProcess->vf_30() : "?");
    }
    RECON_ASSERTF(pAllocated, "pAllocated", NAV_BLOCKER_MGR_FILE, "Allocate", 0x61,
                  "NavBlockerMgr::Allocate:  ran out of NavBlocker slots!\n");
    return NULL;
}

// @func 0x00887c50
// INFERRED: Free.  a1 is not read (callers pass 0).
void NavBlockerMgr::sub_0887c50(void* a1, Unk_NavBlocker* pBlocker)
{
    (void)a1;
    const int index = (int)(pBlocker - m_pBuffer->m_blockers);
    if (index < 0 || (uint32_t)index >= m_numBlockers)
        return;
    Process* pOwner = m_pOwners[index].ToProcess();   // only for its access bookkeeping
    (void)pOwner;
    pBlocker->m_flags &= ~1;
    Unk_NavMeshHandle hNone;
    sub_08990b0(&hNone, NULL);
    pBlocker->m_hMesh = hNone;
    m_pOwners[index].m_pRec = NULL;
    m_pOwners[index].m_id = 0;
}

// @func 0x00887d50
// Frees every blocker whose owner process is gone.
void NavBlockerMgr::sub_0887d50()
{
    for (uint32_t i = 0; i < m_numBlockers; i++) {
        Unk_NavBlocker* pBlocker = &m_pBuffer->m_blockers[i];
        if ((pBlocker->m_flags & 1) && !m_pOwners[i].IsValid())
            sub_0887c50(NULL, pBlocker);   // UNRESOLVED: rsi is not set by the original call
    }
}

// @func 0x00887dd0
uint32_t NavBlockerMgr::sub_0887dd0() const
{
    return m_numBlockers;
}

// @func 0x00887de0
// Blocker `index` when it is allocated and on a live mesh, else NULL.
Unk_NavBlocker* NavBlockerMgr::sub_0887de0(uint32_t index) const
{
    Unk_NavBlocker* pBlocker = &m_pBuffer->m_blockers[index];
    if ((pBlocker->m_flags & 1) && sub_08990d0(&pBlocker->m_hMesh))
        return pBlocker;
    return NULL;
}

// @func 0x00887e20
void sub_0887e20()
{
}
