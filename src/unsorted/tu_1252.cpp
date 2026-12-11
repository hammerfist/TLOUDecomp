// Reconstruction of TU 1252 (0xabbcc0..0xabbf76, 4 functions): constructor of the 0x1490-byte
// draw list and its static instance g_179fe00.
// Reconstruction by render-45.
//
// Path UNRESOLVED: no path string (only the per-TU helper pair's assert format).
// db/curated/tu_modules.csv gives ndlib/render (neighbour interpolation, medium).  The file name
// stays tu_1252.cpp (src/unsorted/AGENTS.md).
// Render evidence: sub_0abbea0 is called by listen-mode.cpp (0xa9ddd8, 0xa9ec81, 0xa9efba) and two
// other render TUs (0xad3d94, 0xae0a47).  The static initialiser constructs g_179fe00, the
// background manager that publishes the level backgrounds to the renderer (render.h, background.cpp
// section) [V].
//
// Both bodies clear the same fields: +0x180, the 64-bit +0x190 (atomic exchange with 0),
// +0x620, +0x630 (atomic exchange), +0x640, the sub-object at +0x650 (sub_0a607a0), +0x1480 and
// +0x1488.  Field roles UNRESOLVED.
//
// The first two functions are the per-TU ndlib helper pair (code hashes 067a7c8b... and
// 0f68aaf4..., src/include/unk/nd-tu-statics.h).
#include <stddef.h>
#include <stdint.h>

#include "unk/ndlib-fx.h"   // g_179fe00
#include "unk/render.h"     // sub_0abbea0, sub_0a607a0 (render-45 section)
#include "unk/nd-tu-statics.h"

static inline void DrawList_Construct(uint8_t* p)
{
    *(uint32_t*)(p + 0x180) = 0;
    __atomic_exchange_n((uint64_t*)(p + 0x190), (uint64_t)0, __ATOMIC_SEQ_CST);
    *(uint32_t*)(p + 0x620) = 0;
    __atomic_exchange_n((uint64_t*)(p + 0x630), (uint64_t)0, __ATOMIC_SEQ_CST);
    *(uint64_t*)(p + 0x640) = 0;
    sub_0a607a0(p + 0x650);
    *(uint64_t*)(p + 0x1480) = 0;
    *(uint32_t*)(p + 0x1488) = 0;
}

// @func 0x00abbcc0 sym=_ZL11sub_0abbcc0PcmPKcz
// @func 0x00abbd80 sym=_ZL11sub_0abbd80PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0abbcc0, sub_0abbd80)

// @func 0x00abbea0
// Constructor of a draw list (5 callers) [V].
void sub_0abbea0(void* pDrawList)
{
    DrawList_Construct((uint8_t*)pDrawList);
}

// @func 0x00abbf10 sym=_GLOBAL__sub_I_tu_1252.cpp
// Static initialiser: the same constructor, inlined, on g_179fe00 [V].
static struct Unk_Init1252
{
    Unk_Init1252()
    {
        DrawList_Construct(g_179fe00);
    }
} s_init1252;
