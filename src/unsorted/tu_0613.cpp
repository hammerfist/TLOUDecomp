// tu_0613.cpp
//
// TU 613 (0x61bc60..0x61cc80, 5 functions; 2 reconstructed here).  Reconstruction by render-50.
// No source-path string; db/curated/tu_modules.csv places it in game/render/gui by neighbour
// interpolation (between TU 612 and TU 614, HUD element TUs used by hud.cpp, TU 606).
//
// Helpers of a list object embedded in the TU 623 HUD element (hud.cpp passes element +0x580's
// +0x7d0 to sub_061c100).  Names are placeholders; roles INFERRED.
//
// Not reconstructed (claims released):
//   0x61bc60 (353 bytes)  and 0x61bdd0 (815 bytes): a blinking draw helper and the quad draw it
//       calls twice; 0x61bdd0 takes six float arguments and two 8-byte vectors in xmm registers
//       whose roles are not established, so neither signature could be written from evidence.
//   0x61c240 (2624 bytes): draw called by 0x63f580 (TU 623, not reconstructed); its arguments come
//       from that unreconstructed caller.
#include <stddef.h>
#include <stdint.h>

#include "unk/render.h"     // sub_061c100
#include "unk/startup.h"    // g_156a480

// FILE-LOCAL INFERRED views: only this TU reads these layouts.
struct Unk_Tu613Entry                   // 0x50 bytes [V 0x61c127, 0x61c19f..0x61c1ee]
{
    uint8_t  m_00[0x10];                // +0x00 copy of *c
    int32_t  m_key;                     // +0x10 0 = free
    int32_t  m_14;                      // +0x14
    float    m_18;                      // +0x18
    uint8_t  pad_1c[4];
    int32_t  m_frame;                   // +0x20 frame stamp when the entry was (re)used
    uint8_t  m_24[0x10];                // +0x24 copy of *d (flag 1)
    uint8_t  m_34[0x10];                // +0x34 copy of *e (flag 2)
    uint8_t  m_flags;                   // +0x44 bit 0 d, bit 1 e, bit 2 set
    uint8_t  pad_45[0xb];
};
struct Unk_Tu613List
{
    Unk_Tu613Entry m_entries[8];        // +0x000
    int32_t        m_count;             // +0x280
};
struct Unk_Tu613Node
{
    int32_t        m_key;               // +0x00
    uint8_t        pad_04[0x34];
    Unk_Tu613Node* m_next;              // +0x38
};

static inline void Tu613_Copy16(uint8_t* pDst, const void* pSrc)
{
    for (int i = 0; i < 0x10; ++i)
        pDst[i] = ((const uint8_t*)pSrc)[i];
}

// @func 0x0061c100
// Updates the entry with key a, or takes the first free one (key 0), or appends while fewer than
// eight are used; a new or reused free entry gets the current frame stamp.  With eight used and no
// match nothing happens.  [V]
void sub_061c100(void* p, int32_t a, int32_t b, void* c, void* d, void* e, float f)
{
    Unk_Tu613List* pList = (Unk_Tu613List*)p;
    const int64_t n = pList->m_count;
    Unk_Tu613Entry* pEntry = NULL;
    for (int64_t i = 0; i < n; ++i)
    {
        if (pList->m_entries[i].m_key == a)
        {
            pEntry = &pList->m_entries[i];
            break;
        }
    }
    if (pEntry == NULL)
    {
        for (int64_t i = 0; i < n; ++i)
        {
            if (pList->m_entries[i].m_key == 0)
            {
                pEntry = &pList->m_entries[i];
                break;
            }
        }
        if (pEntry == NULL)
        {
            if (n > 7)
                return;
            pEntry = &pList->m_entries[n];
            pList->m_count = (int32_t)n + 1;
        }
        pEntry->m_frame = *(const int32_t*)((const uint8_t*)g_156a480 + 0xa0);
    }
    pEntry->m_key = a;
    pEntry->m_14 = b;
    Tu613_Copy16(pEntry->m_00, c);
    pEntry->m_18 = f;
    uint8_t flags = pEntry->m_flags & 0xfc;
    pEntry->m_flags = flags;
    if (d != NULL)
    {
        flags |= 1;
        pEntry->m_flags = flags;
        Tu613_Copy16(pEntry->m_24, d);
    }
    if (e != NULL)
    {
        flags |= 2;
        pEntry->m_flags = flags;
        Tu613_Copy16(pEntry->m_34, e);
    }
    pEntry->m_flags = flags | 4;
}

// @func 0x0061c200
// No callers in the image.  Finds the node with the given key in the list at (*(p + 0x5f0)) + 8.
// The owner type of p is UNRESOLVED.  [V]
Unk_Tu613Node* sub_061c200(const void* p, int32_t key)
{
    const uint8_t* pOwner = *(const uint8_t* const*)((const uint8_t*)p + 0x5f0);
    for (Unk_Tu613Node* pNode = *(Unk_Tu613Node* const*)(pOwner + 8); pNode != NULL; pNode = pNode->m_next)
    {
        if (pNode->m_key == key)
            return pNode;
    }
    return NULL;
}
