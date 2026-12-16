// Reconstruction of TU 710 (0x6e72a0..0x6e74c0, 8 functions) by opus-night.
// No source-path string; it sits between gamelib/feature/cedgedb.cpp (TU 709) and
// gamelib/feature/feature-db.cpp (TU 711), and its message names FeatureDbManager.
//
// The feature-database manager g_161f5d8 (Unk_FeatureDbMgr, unk/feature.h): login takes a free
// slot, appends it to the active list and moves the db into level space (sub_06e78b0); logout
// unregisters it (sub_06ed3f0), clears the slot and swaps the last active entry into its place.
// The manager functions are written as free functions: no member symbol is evidenced.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/feature.h"
#include "unk/ndphys.h"    // sub_06e73d0 (void* view)
#include "unk/render.h"    // MsgSetThreadChannel
#include "unk/startup.h"   // sub_0c84a70

// @func 0x006e72a0
// No callers or data references were found.  m_numActive is left alone.
void sub_06e72a0(Unk_FeatureDbMgr* pMgr)
{
    // Two array clears merged into one memset call (not a tail call: the merged call is new) [V].
    memset(pMgr->m_slots, 0, sizeof(pMgr->m_slots));
    memset(pMgr->m_pActive, 0, sizeof(pMgr->m_pActive));
}

// @func 0x006e72c0
Unk_FeatureDb* sub_06e72c0(const Unk_FeatureDbMgr* pMgr, int32_t i)
{
    const Unk_FeatureDbSlot* pSlot = pMgr->m_pActive[i];
    const Level* pLevel = pSlot->m_pLevel;
    if (!pLevel || (((const uint8_t*)pLevel)[2] & 0x10))   // UNRESOLVED: what Level byte +2 bit 4 is
        return pSlot->m_pDb;
    return NULL;
}

// @func 0x006e72e0
// UNRESOLVED: role; the callers (cedgedb.cpp queries) ignore the result.
int sub_06e72e0(const Unk_FeatureDbMgr* pMgr, int32_t i)
{
    (void)pMgr;
    (void)i;
    return 0;
}

// @func 0x006e72f0
Unk_FeatureDbSlot* sub_06e72f0(Unk_FeatureDbSlot* pSlot)
{
    pSlot->m_pLevel = NULL;
    pSlot->m_pDb = NULL;
    return pSlot;
}

// @func 0x006e7380
Unk_FeatureDbSlot* sub_06e7380(Unk_FeatureDbMgr* pMgr)
{
    for (int64_t i = 0; i < 128; i++)
    {
        if (pMgr->m_slots[i].m_pDb == NULL)
        {
            Unk_FeatureDbSlot* pSlot = &pMgr->m_slots[i];
            if (pSlot == NULL)
                return NULL;
            pMgr->m_pActive[pMgr->m_numActive++] = pSlot;
            return pSlot;
        }
    }
    return NULL;
}

// @func 0x006e7300
void sub_06e7300(Unk_FeatureDbMgr* pMgr, Level* pLevel, Unk_FeatureDb* pDb)
{
    Unk_FeatureDbSlot* pSlot = sub_06e7380(pMgr);
    if (pSlot)
    {
        pSlot->m_pLevel = pLevel;
        pSlot->m_pDb = pDb;
        sub_06e78b0(pDb, pLevel);
        return;
    }
    MsgSetThreadChannel(6);
    sub_0c84a70("FeatureDbManager::LoginFeatureDb(): Overflow, too many feature dbs logged in (max = %i)",
                128);
}

// @func 0x006e7460
// The original reloads m_numActive after clearing the slot; this form keeps the loop's value
// (MISMATCH, same behaviour).
void sub_06e7460(Unk_FeatureDbMgr* pMgr, Unk_FeatureDb* pDb)
{
    int32_t index = -1;
    for (int64_t i = 0; i < pMgr->m_numActive; i++)
    {
        if (pMgr->m_pActive[i]->m_pDb == pDb)
        {
            index = (int32_t)i;
            break;
        }
    }
    if (index >= 0)
    {
        sub_06e72f0(pMgr->m_pActive[index]);
        int32_t n = pMgr->m_numActive;
        pMgr->m_numActive = n - 1;
        pMgr->m_pActive[index] = pMgr->m_pActive[n - 1];
    }
}

// @func 0x006e73d0
// Same as sub_06e7460 after unregistering the db; void* parameters as declared in ndphys.h.
void sub_06e73d0(void* pMgrArg, void* pDbArg)
{
    Unk_FeatureDbMgr* pMgr = (Unk_FeatureDbMgr*)pMgrArg;
    sub_06ed3f0(pDbArg);
    sub_06e7460(pMgr, (Unk_FeatureDb*)pDbArg);
}
