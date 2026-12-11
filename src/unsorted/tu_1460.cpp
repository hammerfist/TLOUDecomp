// Reconstruction of TU 1460 (0xc52c40..0xc52f33, 13 functions) by render-44.
// No source-path string (only the two per-TU helper copies have strings).  It sits between
// TU 1459 and TU 1461 (both path unknown); tu_modules.csv labels it ndlib/render/particle by
// neighbour interpolation, but its callers are in ndlib/water/water-mgr.cpp (0xc17860, 0xc17ba0,
// 0xc180c0) and its data is a copy of a block of the water surface query object g_1a999a0.
//
// One object g_1aa2560 (Unk_Obj1aa2560, unk/render.h) built by the static initialiser, the
// 0x1da8-byte copy buffer g_1aa07a8, and a counter g_1aa2578 cycling through 0..4.  Five functions
// are bare `ret`s.  Names stay placeholders.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/ndphys.h"     // g_1a999a0
#include "unk/render.h"

// @func 0x00c52c40 sym=_ZL11sub_0c52c40PcmPKcz
// @func 0x00c52d00 sym=_ZL11sub_0c52d00PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c52c40, sub_0c52d00)

uint8_t g_1aa07a8[0x1da8];
// INFERRED: a separate variable; it lies at g_1aa2560 + 0x18 and is reached with a direct
// rip-relative load and store [V 0xc52ee0], so it may also be a member (UNRESOLVED).
static uint32_t g_1aa2578;

// @func 0x00c52e20
Unk_Obj1aa2560::Unk_Obj1aa2560()
{
    m_00 = 0;
    m_04 = false;
    m_14 = 0;
    g_1aa07a8[0] = 0;
}

// @func 0x00c52e40
// Copies the block g_1a999a0 +0x630 points to (0x1da8 bytes) unless m_04 is set or it is NULL.
void sub_0c52e40(Unk_Obj1aa2560* p)
{
    if (p->m_04)
        return;
    const void* pSrc = *reinterpret_cast<void* const*>(g_1a999a0 + 0x630);
    if (pSrc)
        memcpy(g_1aa07a8, pSrc, 0x1da8);
}

// @func 0x00c52e70
void sub_0c52e70(void)
{
}

// @func 0x00c52e80
void sub_0c52e80(Unk_Obj1aa2560* p)
{
    p->m_04 = false;
}

// @func 0x00c52e90
void sub_0c52e90(Unk_Obj1aa2560* p)
{
    p->m_04 = false;
}

// @func 0x00c52ea0
void sub_0c52ea0(void)
{
}

// @func 0x00c52eb0
void sub_0c52eb0(void)
{
}

// @func 0x00c52ec0
void sub_0c52ec0(void)
{
}

// @func 0x00c52ed0
void sub_0c52ed0(void)
{
}

// @func 0x00c52ee0
// No caller found.
void sub_0c52ee0(void)
{
    g_1aa2578 = (g_1aa2578 + 1) % 5;
}

// @func 0x00c52f10 sym=_GLOBAL__sub_I_tu_1460.cpp
// Static initialiser (.init_array slot 0x1555658): constructs g_1aa2560 (constructor inlined).
// The modern build clang evaluates the constructor at compile time (all stores are zeros into
// .bss) and emits no initialiser, so this marker stays UNMAPPED there; orbis-clang emitted one.
Unk_Obj1aa2560 g_1aa2560;
