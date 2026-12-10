// Reconstruction of shared/src/ndlib/render/gui/hud-draw-queue.cpp (TU 1286,
// 0xaf0780..0xaf12cf, 17 functions; the queue itself is reconstructed here) by render-1.
// Path from the TU's unique __FILE__ string (assert in Draw).
//
// HudDrawQueue (unk/render.h): HUD draw items in an arena, chained in a circular list.  The
// global queue g_181db90 is defined here (static initializer 0xaf1290).
//
// Not reconstructed (claims released): PushDrawGameTextItem / PushDrawGameTextSimpleItem
// (0xaf09b0, 0xaf0bb0, named by another agent), Draw (0xaf0f70: a switch over the item types
// 0x3039..0x3046 into the HUD, text and debug-draw code) and 0xaf11a0 (Draw between GPU markers
// through the argument-less thunks 0xb32ad0 / 0xb32ae0).
#include <stddef.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/render.h"

// Item with no payload (types 0x3043 and 0x3044) [V 0xaf0e48..0xaf0e51].  File-local overlay.
struct Unk_HudMarkerItem
{
    Unk_HudListNode m_link;   // +0x00
    uint32_t        m_type;   // +0x10
};

// Inlined HudDrawQueue::PushItem (hud-draw-queue.h, assert "itemPlace", line 0xcc).
static const char s_drawQueueHeader[] = ".\\ndlib/render/gui/hud-draw-queue.h";
static inline void PushMarkerItem(HudDrawQueue* q, uint32_t type)
{
    Unk_HudListNode link;   // the item's empty link, built before the allocation [V 0xaf0de4]
    link.m_next = NULL;
    link.m_prev = NULL;
    Unk_HudMarkerItem* pPlace = (Unk_HudMarkerItem*)q->m_arena.Allocate(sizeof(Unk_HudMarkerItem), 0x10);
    RECON_ASSERTF(pPlace, "itemPlace", s_drawQueueHeader, "PushItem", 0xcc, "HudDrawQueue is out of space");
    pPlace->m_link = link;
    pPlace->m_type = type;
    Unk_HudListNode* pLast = q->m_list.m_prev;
    pPlace->m_link.m_next = pLast->m_next;
    pPlace->m_link.m_prev = pLast;
    pLast->m_next->m_prev = &pPlace->m_link;
    pPlace->m_link.m_prev->m_next = &pPlace->m_link;
}

// @func 0x00af0780 sym=_ZL11sub_0af0780PcmPKcz
// @func 0x00af0840 sym=_ZL11sub_0af0840PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0af0780, sub_0af0840)

// @func 0x00af0960 sym=_ZN12HudDrawQueueC2Ev
HudDrawQueue::HudDrawQueue()
    : m_00(false)
{
    m_list.m_next = &m_list;
    m_list.m_prev = &m_list;
    m_80 = NULL;
    m_88 = NULL;
}

// @func 0x00af09a0
void HudDrawQueue::sub_0af09a0(void* mem, uint32_t size)
{
    m_arena.sub_0c7c200(mem, size);
}

// @func 0x00af0db0
void HudDrawQueue::sub_0af0db0()
{
    PushMarkerItem(this, 0x3043);
    m_80 = m_list.m_prev;
}

// @func 0x00af0e90
void HudDrawQueue::sub_0af0e90()
{
    PushMarkerItem(this, 0x3044);
    m_88 = m_list.m_prev;
}

// @func 0x00af1190
// Draws a detached list.
void sub_0af1190(void* pBatch, const Unk_HudDrawList* pList)
{
    sub_0af0f70(pBatch, pList->m_first);
}

// @func 0x00af11e0
// Draws the list a holder points to, if any.  INFERRED: the holder's +8 points to a
// Unk_HudDrawList (its first word is read).
void sub_0af11e0(void* pBatch, const void* pHolder)
{
    const Unk_HudDrawList* pList = *(const Unk_HudDrawList* const*)((const uint8_t*)pHolder + 8);
    if (pList)
        sub_0af0f70(pBatch, pList->m_first);
}

// @func 0x00af1200
// Detaches the items: returns the first one with the two remembered marker items, and cuts the
// list after the last one (the sentinel itself is not reset).
Unk_HudDrawList HudDrawQueue::sub_0af1200()
{
    Unk_HudDrawList r;
    __builtin_memset(&r, 0, 0x19);   // two overlapping 16-byte stores [V 0xaf120c]
    if (m_list.m_next != &m_list) {
        r.m_first = m_list.m_next;
        r.m_08 = m_80;
        r.m_10 = m_88;
        m_list.m_prev->m_next = NULL;
    }
    return r;
}

// @func 0x00af1240
void HudDrawQueue::sub_0af1240()
{
    m_list.m_next = &m_list;
    m_list.m_prev = &m_list;
    m_80 = NULL;
    m_88 = NULL;
    m_arena.sub_0c7c0f0();
}

// @func 0x00af1270
// Empty (two callers).  INFERRED: no parameters.
void sub_0af1270(void)
{
}

// @func 0x00af1280
// Empty (two callers).  INFERRED: no parameters.
void sub_0af1280(void)
{
}

// @func 0x00af1290 sym=_GLOBAL__sub_I_hud_draw_queue.cpp
HudDrawQueue g_181db90;
