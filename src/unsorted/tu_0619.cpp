// tu_0619.cpp
//
// TU 619 (0x6261b0..0x626d05, 9 functions; 8 reconstructed here).  Reconstruction by render-50.
// No source-path string; db/curated/tu_modules.csv places it in game/render/gui by neighbour
// interpolation (between TU 618 and hud-inventory.cpp, TU 620).
//
// One HUD element, Unk_Hud14c7fe8 (unk/render.h), kept by hud.cpp at Unk_GameHud +0x570: eight
// message records and a queue of up to eight of them; the first one in the queue is drawn and
// dropped once hud 0's HudGameState +0x1180 falls back to zero.  Names are placeholders; roles
// INFERRED.
//
// Not reconstructed (claim released): 0x626820 (1221 bytes), the draw of one queued record; it
// reads the layout record at LookupPointer(0x9353ed16) +0x68, which has no layout yet.
#include <stddef.h>
#include <stdint.h>

#include "unk/game-hud.h"   // HudGameState
#include "unk/game-net.h"   // g_15ff120, Unk_NetIsNetGame
#include "unk/render.h"     // Unk_Hud14c7fe8, Unk_HudQueueRec, Unk_GameHud, sub_0af54e0
#include "unk/script.h"     // LookupPointer

// Same TU, not reconstructed: draws one record (offset is {0, 0} at the only call) [V abi 0x626820].
void sub_0626820(Unk_HudQueueRec* pRec, void* pBatch, const void* pLayout, const Unk_HudTexRef* pTex,
                 const Unk_HudVec2* pOffset, bool last);

// @func 0x006261b0
// m_08 is first written with the common base value (-1) and then with 0x2000000.  [V]
Unk_Hud14c7fe8::Unk_Hud14c7fe8(const void* pDef)
{
    m_08 = 0xffffffffu;
    m_0c = 1;
    m_10 = 0;
    m_14 = 0;
    m_1c = 0;
    m_30.m[0] = 1.0f;
    m_30.m[1] = 1.0f;
    m_30.m[2] = 1.0f;
    m_30.m[3] = 1.0f;
    m_40.m_words[0] = 0;
    m_40.m_words[1] = 0;
    m_40.m_index = 0xffffffffu;
    m_08 = 0x2000000u;
    m_40 = sub_0af54e0(*(const uint32_t*)((const uint8_t*)pDef + 0x18), 0);
    for (int i = 0; i < 8; ++i)
        m_queue[i] = NULL;
    m_170 = false;
}

// @func 0x00626390
// Copies the first 16 bytes of *pRec into the first free record and inserts it at the first empty
// queue position (the entries after it move up one place; with all eight taken it is not queued).
// A record that becomes the head is cleared.  Nothing happens when no record is free.  [V]
void sub_0626390(Unk_Hud14c7fe8* p, const Unk_HudQueueRec* pRec)
{
    uint32_t r = 0;
    while (p->m_recs[r].m_key >= 0)
    {
        if (++r == 8)
            return;
    }
    Unk_HudQueueRec* pNew = &p->m_recs[r];
    pNew->m_key = pRec->m_key;
    pNew->m_04 = pRec->m_04;
    pNew->m_08 = pRec->m_08;
    pNew->m_0c = pRec->m_0c;
    pNew->m_10 = 0;
    pNew->m_14 = 0;
    uint32_t k = 0;
    while (p->m_queue[k] != NULL)
    {
        if (++k == 8)
            return;
    }
    for (uint32_t j = 7; j > k; --j)
        p->m_queue[j] = p->m_queue[j - 1];
    p->m_queue[k] = pNew;
    if (k == 0)
    {
        pNew->m_18 = 0;
        pNew->m_10 = 0;
        pNew->m_14 = 0;
    }
}

// @func 0x00626570
void Unk_HudQueueRec::sub_0626570()
{
    m_18 = 0;
    m_10 = 0;
    m_14 = 0;
}

// @func 0x00626580
// Slot +0x38: empties the queue and frees every record.  [V]
void Unk_Hud14c7fe8::vf_38()
{
    for (int i = 0; i < 8; ++i)
        m_queue[i] = NULL;
    for (int i = 0; i < 8; ++i)
    {
        m_recs[i].m_18 = 0;
        m_recs[i].m_14 = 0;
        m_recs[i].m_10 = 0;
        m_recs[i].m_key = -1;
    }
}

// @func 0x006266c0
// Slot +0x10.  Reads hud 0 (g_15ff120) directly, not the current hud.  While the head record is
// valid and the value is zero the element is marked for update; otherwise, unless the value was
// non-zero at the previous update, the head is freed and the queue moves down.  [V]
void Unk_Hud14c7fe8::vf_10()
{
    m_0c = 0;
    const float value = ((Unk_GameHud*)g_15ff120)->m_gameState->m_1180;
    const bool wasActive = m_170;
    m_170 = value != 0.0f;
    if (wasActive)
        return;
    Unk_HudQueueRec* pHead = m_queue[0];
    if (pHead == NULL)
        return;
    if (pHead->m_key >= 0 && value == 0.0f)
    {
        m_0c = 1;
        return;
    }
    pHead->m_18 = 0;
    pHead->m_14 = 0;
    pHead->m_10 = 0;
    pHead->m_key = -1;
    for (int i = 0; i < 7; ++i)
        m_queue[i] = m_queue[i + 1];
    m_queue[7] = NULL;
    Unk_HudQueueRec* pNext = m_queue[0];
    if (pNext != NULL)
        pNext->sub_0626570();
}

// @func 0x006267b0
// Slot +0x18: draws the head record; the last flag is set in network games when nothing follows.
void Unk_Hud14c7fe8::Draw(void* pBatch)
{
    const uint8_t* pLayout = (const uint8_t*)LookupPointer(0x9353ed16);
    Unk_HudQueueRec* pHead = m_queue[0];
    if (pHead == NULL)
        return;
    const void* pRecLayout = *(const void* const*)(pLayout + 0x68);
    bool last = Unk_NetIsNetGame() ? m_queue[1] == NULL : false;
    Unk_HudVec2 offset = {0.0f, 0.0f};
    sub_0626820(pHead, pBatch, pRecLayout, &m_40, &offset, last);
}

// @func 0x00626d00 sym=_ZN14Unk_Hud14c7fe8D0Ev
// @func 0x00626cf0 sym=_ZN14Unk_Hud14c7fe8D2Ev
Unk_Hud14c7fe8::~Unk_Hud14c7fe8()
{
}
