// tu_0616.cpp
//
// TU 616 (0x61e010..0x621c2a, 6 functions; 2 reconstructed here).  Reconstruction by render-50.
// The only path string of the TU is the inlined header shared/src/ndlib/render/gui/hud-draw-queue.h,
// which is not the TU's own file, so the path is unknown; db/curated/tu_modules.csv places it in
// game/render/gui by neighbour interpolation (between TU 615 and TU 617).
//
// Functions on the sub-object at Unk_14c8490 +0x40 (TU 623, src/unsorted/tu_0623.cpp, render-51):
// its constructor (called from 0x63d250) and the entry draw loop (called from 0x63f580).  Names
// are placeholders; roles INFERRED.
//
// Not reconstructed (claims released): 0x61e200 (5685 bytes, the update called from 0x63d650),
// 0x61fcb0 (7439 bytes, one entry's draw), and its helpers 0x61f840 (982) and 0x6219c0 (618,
// rotation geometry with _FSin).  The 0xb0-byte entry layout they need is not established.
#include <stddef.h>
#include <stdint.h>

#include "unk/render.h"     // sub_061e010, sub_061fc20, sub_0af54e0, Unk_HudTexRef

// FILE-LOCAL INFERRED view: only TU 616 reads this layout (TU 623 passes it as void*).
struct Unk_Tu616Entry                   // 0xb0 bytes [V 0x61fc77]
{
    uint8_t pad_00[0x9a];
    bool    m_9a;                       // +0x9a drawn after the others
    uint8_t pad_9b[0x15];
};
struct Unk_Tu616Owner
{
    Unk_Tu616Entry m_entries[10];       // +0x000
    int32_t        m_count;             // +0x6e0
    Unk_HudTexRef  m_tex[14];           // +0x6e4
};

// Same TU, not reconstructed: draws one entry [V abi 0x61fcb0: rdi, rdx read].
void sub_061fcb0(Unk_Tu616Entry* pEntry, void* pBatch, Unk_Tu616Owner* pOwner);

// @func 0x0061e010
// Fourteen material references by id (kind 1, or 0 for 0xd0341127, 0x68782fad and 0xf33becb4);
// the store order below is the image's.  [V]
void sub_061e010(void* p)
{
    Unk_Tu616Owner* o = (Unk_Tu616Owner*)p;
    for (int i = 0; i < 14; ++i)
    {
        o->m_tex[i].m_words[0] = 0;
        o->m_tex[i].m_words[1] = 0;
        o->m_tex[i].m_index = 0xffffffffu;
    }
    o->m_count = 0;
    o->m_tex[0] = sub_0af54e0(0xafa5df25, 1);
    o->m_tex[1] = sub_0af54e0(0xa2721081, 1);
    o->m_tex[2] = sub_0af54e0(0xfe807efc, 1);
    o->m_tex[3] = sub_0af54e0(0xf357b158, 1);
    o->m_tex[4] = sub_0af54e0(0x3bb25df9, 1);
    o->m_tex[5] = sub_0af54e0(0xd0341127, 0);
    o->m_tex[6] = sub_0af54e0(0x09eb0e06, 1);
    o->m_tex[7] = sub_0af54e0(0x23ef7e28, 1);
    o->m_tex[10] = sub_0af54e0(0x68782fad, 0);
    o->m_tex[11] = sub_0af54e0(0xf33becb4, 0);
    o->m_tex[12] = sub_0af54e0(0x7b3cd2ad, 1);
    o->m_tex[9] = sub_0af54e0(0xf85a20db, 1);
    o->m_tex[8] = sub_0af54e0(0x520d9636, 1);
    o->m_tex[13] = sub_0af54e0(0x305734df, 1);
}

// @func 0x0061fc20
// Draws every entry without m_9a, then the last entry with m_9a (if any).  The count is re-read
// after each draw.  [V]
void sub_061fc20(void* p, void* pBatch)
{
    Unk_Tu616Owner* o = (Unk_Tu616Owner*)p;
    Unk_Tu616Entry* pLast = NULL;
    for (int64_t i = 0; i < o->m_count; ++i)
    {
        Unk_Tu616Entry* pEntry = &o->m_entries[i];
        if (pEntry->m_9a)
            pLast = pEntry;
        else
            sub_061fcb0(pEntry, pBatch, o);
    }
    if (pLast != NULL)
        sub_061fcb0(pLast, pBatch, o);
}
