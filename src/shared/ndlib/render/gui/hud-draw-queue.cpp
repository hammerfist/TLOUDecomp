// hud-draw-queue.cpp
//
// TU 1286 (0xaf0780..0xaf12ce, 17 functions).  Reconstruction by o55-rnd-7; 0xaf09b0, 0xaf0bb0,
// 0xaf0f70 and 0xaf11a0 reviewed against the asm and recorded by render-46 (marker items end Draw).
// Original path (assert file string at 0xaf0a2b):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/gui/hud-draw-queue.cpp
//
// HudDrawQueue [N, assert text]: HUD draw items are allocated from a HeapArena, appended to a
// circular list and drawn later by Draw (0xaf0f70), which dispatches on the item type
// (0x3039..0x3046) to the hud-quad / text / debug-text drawing code.  Two marker items
// (0x3043, 0x3044) remember list positions so that parts of the queue can be drawn separately.
// The PushItem header template (hud-draw-queue.h, line 0xcc) is inlined into the marker pushes.
// Layouts and callees: unk/ndlib-gui.h.
#include "unk/nd-tu-statics.h"
#include "unk/assert.h"       // RECON_ASSERTF
#include "unk/ndlib-gui.h"

#include <stdint.h>
#include <string.h>

inline void* operator new(size_t, void* p) noexcept { return p; }   // placement new (no <new>)

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/gui/hud-draw-queue.cpp";
static const char s_header[] = ".\\ndlib/render/gui/hud-draw-queue.h";

// Item payloads (overlays used by this TU only).
// Text item (0x303d / 0x303e): parameters at +0x20, text at +0xd0 [V 0xaf0a64]; the
// allocation is strlen + 0xe0 [V 0xaf09da].
struct Unk_HudTextItem : Unk_HudDrawItem {
    Unk_HudTextItem() : Unk_HudDrawItem() {}   // the header is zeroed first [V 0xaf0a60]
    Unk_HudTextParams m_params;     // +0x20 [V] (0xb0 bytes with its 16-byte alignment)
    char              m_text[1];    // +0xd0 [V] strcpy target
};
// Marker item (0x3043 / 0x3044), 0x18 bytes [V 0xaf0dcd].
struct Unk_HudMarkerItem : Unk_HudDrawItem {
};

static inline void AppendItem(Unk_HudListNode* pList, Unk_HudListNode* pItem)
{
    Unk_HudListNode* pLast = pList->m_prev;
    Unk_HudListNode* pNext = pLast->m_next;   // read once [V 0xaf0e5c]
    pItem->m_next = pNext;
    pItem->m_prev = pLast;
    pNext->m_prev = pItem;
    pItem->m_prev->m_next = pItem;
}

// INFERRED: inline PushItem of hud-draw-queue.h for a marker item.
static inline void PushMarker(Unk_HudDrawQueue* pQueue, uint32_t type)
{
    Unk_HudListNode zero = { NULL, NULL };   // built before the allocation [V 0xaf0de4]
    void* itemPlace = pQueue->m_arena.Allocate(sizeof(Unk_HudMarkerItem), 0x10);
    RECON_ASSERTF(itemPlace, "itemPlace", s_header, "PushItem", 0xcc, "HudDrawQueue is out of space");
    Unk_HudMarkerItem* pItem = (Unk_HudMarkerItem*)itemPlace;
    *(Unk_HudListNode*)pItem = zero;
    pItem->m_type = type;
    AppendItem(&pQueue->m_list, pItem);
}

// @func 0x00af0780 sym=_ZL11sub_0af0780PcmPKcz
// @func 0x00af0840 sym=_ZL11sub_0af0840PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0af0780, sub_0af0840)

// @func 0x00af0960 sym=_ZN16Unk_HudDrawQueueC2Ev
Unk_HudDrawQueue::Unk_HudDrawQueue()
    : m_00(0)   // stored before the arena is constructed [V 0xaf096d]
{
    m_list.m_next = &m_list;
    m_list.m_prev = &m_list;
    m_80 = NULL;
    m_88 = NULL;
}

// @func 0x00af09a0
void Unk_HudDrawQueue::Init(void* pMem, uint32_t size)
{
    m_arena.sub_0c7c200(pMem, size);
}

// @func 0x00af09b0
void Unk_HudDrawQueue::PushDrawGameTextItem(const Unk_HudTextParams* pParams, const char* text)
{
    void* itemPlace = m_arena.Allocate((uint32_t)strlen(text) + sizeof(Unk_HudTextItem), 0x10);
    RECON_ASSERTF(itemPlace, "itemPlace", s_file, "PushDrawGameTextItem", 0x2b,
                  "HudDrawQueue is out of space");
    Unk_HudTextItem* pItem = new (itemPlace) Unk_HudTextItem;
    pItem->m_type = 0x303d;
    pItem->m_params = *pParams;
    strcpy(pItem->m_text, text);
    AppendItem(&m_list, pItem);
}

// @func 0x00af0bb0
void Unk_HudDrawQueue::PushDrawGameTextSimpleItem(const Unk_HudTextParams* pParams, const char* text)
{
    void* itemPlace = m_arena.Allocate((uint32_t)strlen(text) + sizeof(Unk_HudTextItem), 0x10);
    RECON_ASSERTF(itemPlace, "itemPlace", s_file, "PushDrawGameTextSimpleItem", 0x3f,
                  "HudDrawQueue is out of space");
    Unk_HudTextItem* pItem = new (itemPlace) Unk_HudTextItem;
    pItem->m_type = 0x303e;
    pItem->m_params = *pParams;
    strcpy(pItem->m_text, text);
    AppendItem(&m_list, pItem);
}

// @func 0x00af0db0
void Unk_HudDrawQueue::sub_0af0db0()
{
    PushMarker(this, 0x3043);
    m_80 = m_list.m_prev;
}

// @func 0x00af0e90
void Unk_HudDrawQueue::sub_0af0e90()
{
    PushMarker(this, 0x3044);
    m_88 = m_list.m_prev;
}

// @func 0x00af0f70
// Draw [N function string]: walks the NULL-terminated item list.  An item of type 0x3039 that
// sub_0af8810 rejects suppresses the following 0x303a..0x303c items until the next 0x3039.
// A marker item (0x3043 / 0x3044) stops the walk.
void sub_0af0f70(Unk_WindowContext* pWin, Unk_HudListNode* pFirst)
{
    bool skip = false;
    for (Unk_HudListNode* p = pFirst; p != NULL; p = p->m_next) {
        uint8_t* pItem = (uint8_t*)p;
        switch (((Unk_HudDrawItem*)p)->m_type) {
        case 0x3039:
            skip = !sub_0af8810(pWin, pItem + 0x18, pItem[0x38] ? pItem + 0x40 : NULL);
            break;
        case 0x303a:
            if (!skip)
                sub_0af8d40(pWin, pItem + 0x20, *(const float*)(pItem + 0x130));
            break;
        case 0x303b:
            if (!skip)
                sub_0af90f0(pWin, pItem + 0x18, NULL, 0);
            break;
        case 0x303c:
            if (!skip)
                sub_0af90f0(pWin, pItem + 0x18, pItem + 0x38, 0);
            break;
        case 0x303d:
            sub_0bae030(&((Unk_HudTextItem*)p)->m_params, ((Unk_HudTextItem*)p)->m_text);
            break;
        case 0x303e:
            sub_0badec0(&((Unk_HudTextItem*)p)->m_params, ((Unk_HudTextItem*)p)->m_text);
            break;
        case 0x303f:
            sub_0bb3850(pWin, *(void**)(pItem + 0x18), pItem + 0x20, pItem + 0x40, pItem + 0x84,
                        pItem + 0xa0, *(const float*)(pItem + 0x80));
            break;
        case 0x3040:
            sub_0ba9d50(pWin);
            break;
        case 0x3041:
            sub_0ba6370(g_1a7bc48, pWin);
            break;
        case 0x3042:
            sub_0b63030(g_1a74350 + 0x1240, pWin->m_08, pItem + 0x18, NULL, false);
            break;
        case 0x3043:
        case 0x3044:
            // [V jump table 0x1171b48: both entries go to the epilogue 0xaf117c] a marker item
            // ends the walk (fixed by render-46; it was 'break').
            return;
        case 0x3045:
            sub_0bac140(pWin);
            break;
        case 0x3046: {
            // Q14: the floats are read before the two words [V 0xaf1129].
            const float x = *(const float*)(pItem + 0x14);
            const float y = *(const float*)(pItem + 0x18);
            const float c = *(const float*)(pItem + 0x1c);
            const float d = *(const float*)(pItem + 0x20);
            sub_0bada70(pWin, *(const uint32_t*)(pItem + 0x24), *(const uint32_t*)(pItem + 0x28), "%s",
                        x, y, c, d, *(const char* const*)(pItem + 0x30));
            break;
        }
        default:
            RECON_ASSERTF(false, "false", s_file, "Draw", 0xc6, "Unknown HudDrawQueue::Item encountered");
            break;
        }
    }
}

// @func 0x00af1190
void sub_0af1190(Unk_WindowContext* pWin, const Unk_HudDrawList* pList)
{
    sub_0af0f70(pWin, pList->m_first);
}

// @func 0x00af11a0
// Draws the items after marker 0x3044 inside a "HudDrawQueue" GPU marker.
void sub_0af11a0(Unk_WindowContext* pWin, const Unk_HudDrawList* pList)
{
    sub_0b32ad0(pWin->m_08, "HudDrawQueue");
    sub_0af0f70(pWin, pList->m_10->m_next);
    sub_0b32ae0(pWin->m_08);
}

// @func 0x00af11e0
// Draws the items after marker 0x3043, if it was pushed.
void sub_0af11e0(Unk_WindowContext* pWin, const Unk_HudDrawList* pList)
{
    if (pList->m_08)
        sub_0af0f70(pWin, pList->m_08->m_next);
}

// @func 0x00af1200
// Hands the current list out (NULL-terminating it at the tail) if it is not empty.
Unk_HudDrawList Unk_HudDrawQueue::sub_0af1200()
{
    Unk_HudListNode* pFirst = m_list.m_next;   // read before the result is cleared [V 0xaf1200]
    Unk_HudDrawList list;
    list.m_first = NULL;
    list.m_08 = NULL;
    list.m_10 = NULL;
    list.m_18 = 0;
    if (pFirst != &m_list) {
        list.m_first = pFirst;
        list.m_08 = m_80;
        list.m_10 = m_88;
        m_list.m_prev->m_next = NULL;
    }
    return list;
}

// @func 0x00af1240
// Empties the list and the arena.
void Unk_HudDrawQueue::sub_0af1240()
{
    m_list.m_next = &m_list;
    m_list.m_prev = &m_list;
    m_80 = NULL;
    m_88 = NULL;
    m_arena.sub_0c7c0f0();
}

// @func 0x00af1270
void sub_0af1270(void* p)
{
}

// @func 0x00af1280
void sub_0af1280(void* p)
{
}

Unk_HudDrawQueue g_181db90;   // .bss 0x181db90 [V]

// @func 0x00af1290 sym=_GLOBAL__sub_I_hud_draw_queue.cpp
// Static initialiser: constructs g_181db90.
