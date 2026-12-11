// tu_0615.cpp
//
// TU 615 (0x61ceb0..0x61e005, 9 functions; 8 reconstructed here).  Reconstruction by render-50.
// No source-path string; db/curated/tu_modules.csv places it in game/render/gui by neighbour
// interpolation (between TU 614 and TU 616, HUD element TUs used by hud.cpp, TU 606).
//
// One HUD element, Unk_Hud14c7d10 (unk/render.h), kept by hud.cpp at Unk_GameHud +0x588: eight
// message records and a queue of up to eight of them ordered by a signed priority.  It draws only
// in network games while the net game manager's +0x57a8 is 3.  Names are placeholders; roles
// INFERRED.
//
// Not reconstructed (claim released): 0x61d580 (2662 bytes), the draw of the head record; it reads
// the layout record at LookupPointer(0x9353ed16) +0x80, which has no layout yet.
#include <stddef.h>
#include <stdint.h>

#include "unk/game-net.h"   // g_15d5d40, Unk_NetIsNetGame
#include "unk/render.h"     // Unk_Hud14c7d10, Unk_HudPrioRec, sub_0af6720, Unk_HudVec2
#include "unk/script.h"     // LookupPointer

// Same TU, not reconstructed: draws one record (offset is {0, 0} at the only call).  The two
// material references travel by value (rcx:r8 and the stack) [V 0x61d524..0x61d571].
void sub_061d580(Unk_HudPrioRec* pRec, void* pBatch, const void* pLayout, Unk_HudTexRef texA,
                 const Unk_HudVec2* pOffset, Unk_HudTexRef texB, bool last);

// @func 0x0061ceb0
// m_08 is first written with the common base value (-1) and then with 0x100000.  [V]
Unk_Hud14c7d10::Unk_Hud14c7d10(const void* pDef)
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
    m_4c.m_words[0] = 0;
    m_4c.m_words[1] = 0;
    m_4c.m_index = 0xffffffffu;
    m_08 = 0x100000u;
    m_40 = sub_0af6720(*(const char* const*)((const uint8_t*)pDef + 0x18), 0);
    m_4c = sub_0af6720(*(const char* const*)((const uint8_t*)pDef + 0x40), 0);
    for (int i = 0; i < 8; ++i)
        m_queue[i] = NULL;
}

// @func 0x0061d130
// Copies the first 0x24 bytes of *pRec into the first free record and inserts it before the first
// queued record (after the head) whose priority is not above it, or at the first empty position.
// The head is never displaced; with all eight queued and the last one not lower it is not queued.
// A record that becomes the head is reset.  Nothing happens when no record is free.  [V]
// Original behaviour kept: inserting at the last position overwrites queue[7] without shifting, so
// the record it pointed to stays occupied (key != 0) but is no longer queued.
void sub_061d130(Unk_Hud14c7d10* p, const Unk_HudPrioRec* pRec)
{
    uint32_t r = 0;
    while (p->m_recs[r].m_key != 0)
    {
        if (++r == 8)
            return;
    }
    Unk_HudPrioRec* pNew = &p->m_recs[r];
    pNew->m_key = pRec->m_key;
    pNew->m_04 = pRec->m_04;
    for (int i = 0; i < 8; ++i)
        pNew->m_08[i] = pRec->m_08[i];
    pNew->m_10 = pRec->m_10;
    pNew->m_14 = pRec->m_14;
    pNew->m_18 = pRec->m_18;
    pNew->m_1c = pRec->m_1c;
    pNew->m_prio = pRec->m_prio;
    pNew->m_21 = pRec->m_21;
    pNew->pad_22[0] = pRec->pad_22[0];
    pNew->pad_22[1] = pRec->pad_22[1];
    pNew->m_24 = 0;
    pNew->m_28 = 0;
    pNew->m_30 = -1;
    uint32_t k = 0;
    if (p->m_queue[0] != NULL)
    {
        for (k = 1; k < 8; ++k)
        {
            if (p->m_queue[k] == NULL || pRec->m_prio > p->m_queue[k]->m_prio)
                break;
        }
        if (k == 8)
            return;
    }
    for (uint32_t j = 7; j > k; --j)
        p->m_queue[j] = p->m_queue[j - 1];
    p->m_queue[k] = pNew;
    if (k == 0)
    {
        pNew->m_2c = 0;
        pNew->m_24 = 0;
        pNew->m_28 = 0;
        pNew->m_30 = -1;
    }
}

// @func 0x0061d3b0
void Unk_HudPrioRec::sub_061d3b0()
{
    m_2c = 0;
    m_24 = 0;
    m_28 = 0;
    m_30 = -1;
}

// @func 0x0061d3d0
// Slot +0x38: clears every record (key 0, but also m_10 = 0 and m_1c = 0.0, unlike the
// constructor) and the queue, as one 0x1e0-byte clear.  [V]
void Unk_Hud14c7d10::vf_38()
{
    uint8_t* q = (uint8_t*)m_recs;
    for (uint32_t i = 0; i < 0x1e0; ++i)
        q[i] = 0;
}

// @func 0x0061d450
// Slot +0x10: the element stays marked while the head record has a key; a head with key 0 is
// dropped (not freed) and the next record becomes the head.  [V]
void Unk_Hud14c7d10::vf_10()
{
    m_0c = 0;
    Unk_HudPrioRec* pHead = m_queue[0];
    if (pHead == NULL)
        return;
    if (pHead->m_key != 0)
    {
        m_0c = 1;
        return;
    }
    for (int i = 0; i < 7; ++i)
        m_queue[i] = m_queue[i + 1];
    m_queue[7] = NULL;
    Unk_HudPrioRec* pNext = m_queue[0];
    if (pNext != NULL)
        pNext->sub_061d3b0();
}

// @func 0x0061d4e0
// Slot +0x18: draws the head record; the last flag is set when nothing follows it.
void Unk_Hud14c7d10::Draw(void* pBatch)
{
    if (!Unk_NetIsNetGame())
        return;
    if (*(const uint32_t*)(g_15d5d40 + 0x57a8) != 3)
        return;
    const uint8_t* pLayout = (const uint8_t*)LookupPointer(0x9353ed16);
    Unk_HudPrioRec* pHead = m_queue[0];
    if (pHead == NULL)
        return;
    Unk_HudVec2 offset = {0.0f, 0.0f};
    sub_061d580(pHead, pBatch, *(const void* const*)(pLayout + 0x80), m_40, &offset, m_4c,
                m_queue[1] == NULL);
}

// @func 0x0061e000 sym=_ZN14Unk_Hud14c7d10D0Ev
// @func 0x0061dff0 sym=_ZN14Unk_Hud14c7d10D2Ev
Unk_Hud14c7d10::~Unk_Hud14c7d10()
{
}
