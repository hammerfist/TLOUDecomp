// Reconstruction of TU 1432 (0xc1e760..0xc1ea24, 4 functions): the laser list that fxmgr.cpp
// keeps at g_172e520 + 0xf980.  Reconstruction by render-65
// (sub_0c1e940) and render-105 (the rest).
//
// Path UNRESOLVED.  The TU has no path string and no strings at all.  It follows
// ndlib/anim/anim-snapshot-layer.cpp (TU 1431); db/curated/tu_modules.csv gives "ndlib"
// (neighbour interpolation + library signature, medium).  The file name stays tu_1432.cpp.
//
// fx, not render: the only callers of sub_0c1e940 are fxmgr.cpp (TU 1162) sub_0a34ac0,
// sub_0a34e10 and sub_0a367f0, all on g_172e520 + 0xf980 [V]; the laser records it fills are
// read back by fxmgr.cpp ComputeLaserVertexStream (Unk_FxLaser there).  The other function
// (0xc1e9a0) only draws the list through the compiled-out immediate-mode
// API of TU 1359 (line width 3.0, begin primitive 2, colour (1, 0, 0), two vertices per laser,
// end) [V 0xc1e9aa..0xc1ea1f].
#include <stddef.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/ndlib-fx.h"   // sub_0c1e940 (render-42 section), U32, I32
#include "unk/render.h"     // Unk_Vec4f, sub_0ba9c10..sub_0ba9cf0

// @func 0x00c1e760 sym=_ZL11sub_0c1e760PcmPKcz
// @func 0x00c1e820 sym=_ZL11sub_0c1e820PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c1e760, sub_0c1e820)

// File-local overlay of the laser list [V 0xc1e940].  INFERRED layout from the stores only;
// fxmgr.cpp reads the same records through its own Unk_FxLaser.  Proposal: move one shared
// definition into unk/ndlib-fx.h.
struct Unk_T1432Laser
{
    float m_00[4];   // +0x00 [V] a (rdx)
    float m_10[4];   // +0x10 [V] c (r8)
    float m_20[4];   // +0x20 [V] b (rcx)
    float m_30[4];   // +0x30 [V] d (r9)
    float m_40;      // +0x40 [V] f (xmm0)
    U32   m_44;      // +0x44 [V] index
    U8    m_48;      // +0x48 [V] e (only the low byte of the stack argument is read)
    U8    pad_49[7];
};

struct Unk_T1432LaserList
{
    int32_t        m_count;       // +0x00 [V] signed load (movsxd), capacity 70
    U8             pad_04[0xc];
    Unk_T1432Laser m_lasers[70];  // +0x10 [V] 0x50-byte records
};

// @func 0x00c1e940
// Appends one laser unless the list is full.  The count is sign-extended and compared unsigned
// with 69 (`movsxd; cmp 0x45; ja`), so a negative count is also rejected [V].
void sub_0c1e940(void* pObj, U32 index, const void* a, const void* b, const void* c, const void* d,
                 float f, U8 e)
{
    Unk_T1432LaserList* p = (Unk_T1432LaserList*)pObj;
    int64_t n = p->m_count;
    if ((uint64_t)n > 69)
        return;
    p->m_count = (int32_t)n + 1;
    Unk_T1432Laser* l = &p->m_lasers[n];
    l->m_44 = index;
    __builtin_memcpy(l->m_00, a, 16);
    __builtin_memcpy(l->m_20, b, 16);
    __builtin_memcpy(l->m_10, c, 16);
    __builtin_memcpy(l->m_30, d, 16);
    l->m_40 = f;
    l->m_48 = e;
}

// @func 0x00c1e9a0
// Debug drawing of the list (no caller): a red line of width 3 from m_00 to m_10 of each laser.  All
// the calls are empty functions in this build.  The count is compared unsigned here [V 0xc1ea13].
void sub_0c1e9a0(const void* pObj)
{
    const Unk_T1432LaserList* p = (const Unk_T1432LaserList*)pObj;
    sub_0ba9cf0(3.0f);
    sub_0ba9c10(2);
    sub_0ba9cc0(1.0f, 0.0f, 0.0f);
    for (uint32_t i = 0; i < (uint32_t)p->m_count; ++i) {
        sub_0ba9c40((const Unk_Vec4f*)p->m_lasers[i].m_00);
        sub_0ba9c40((const Unk_Vec4f*)p->m_lasers[i].m_10);
    }
    sub_0ba9c20();
}
