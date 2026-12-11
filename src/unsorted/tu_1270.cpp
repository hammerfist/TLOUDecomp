// Reconstruction of TU 1270 (0xad4030..0xadc0c2, 4 functions): render-target set-up.
// Reconstruction by render-1 (3 of 4 functions).
//
// Path UNRESOLVED.  The TU has no path string of its own: the only file string is the inlined
// '.\corelib/memory/heaparena.h' of HeapArena::SetHeapCurrent.  It sits between TU 1269 (no path)
// and ndlib/render/vis-probe.cpp (TU 1271); db/curated/tu_modules.csv gives ndlib/render.  The
// file name stays tu_1270.cpp (src/unsorted/AGENTS.md).
//
// NOT reconstructed: sub_0ad4210 (29385 bytes, over the 8 KB limit of this pass), declared in
// unk/render.h and called by sub_0abf090 (render-target-mgr.cpp).  It creates the frame's render
// targets in g_17a1290 and calls sub_0adb4e0 below twice, once on each side of a settings test
// (g_181a770 +0x216).
#include <stddef.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/startup.h"     // Unk_AllocContext
#include "unk/memory.h"      // HeapArena
#include "unk/render.h"      // Unk_RenderTargetMgr, sub_0abcc40, sub_0abc160, sub_0abc2a0, sub_0b85...
#include "unk/ndlib-fx.h"    // g_17a1290, g_1a75f30

// @func 0x00ad4030 sym=_ZL11sub_0ad4030PcmPKcz
// @func 0x00ad40f0 sym=_ZL11sub_0ad40f0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0ad4030, sub_0ad40f0)

// Largest number of arena bytes in use seen after sub_0adb4e0 [V: written only when larger].
// Accessed rip-relative, so internal [V].
static uint32_t s_180cba4;

// One render target of sub_0adb4e0: 1 mip, 1 slice by default, a30 1, a38 0, type as passed,
// a50 0, context 0x11 [V].
static inline void T1270_Create(Unk_RenderTargetMgr* mgr, Unk_GfxDevice* pDevice, uint32_t index, uint32_t w,
                                uint32_t h, uint32_t slices, uint32_t format, uint32_t a40, uint32_t type)
{
    Unk_AllocContext ctx = { 0x11 };
    sub_0abcc40(mgr, pDevice, &ctx, index, w, h, 1, slices, format, format, 1, 0, a40, type, 0, false);
}

// HeapArena::SetHeapCurrent (heaparena.h lines 0xab / 0xac), inlined [V].
static inline void T1270_SetHeapCurrent(HeapArena* a, uint8_t* newCurrent)
{
    RECON_ASSERTF((a->field_18 & 2) != 0, "IsExternalModificationAllowed()",
                  ".\\corelib/memory/heaparena.h", "SetHeapCurrent", 0xab,
                  "You may not call SetHeapCurrent() on a HeapArena that has not been flagged "
                  "to allow external modification!");
    RECON_ASSERT(a->field_10 <= newCurrent && newCurrent <= a->field_08 &&
                     a->field_08 <= a->field_10 + a->field_18_size,
                 "m_pMemory <= newCurrent && newCurrent <= m_pStack && m_pStack <= m_pMemory + m_info.m_size",
                 ".\\corelib/memory/heaparena.h", "SetHeapCurrent", 0xac);
    a->m_pTop = newCurrent;
}

// @func 0x00adb4e0
// Creates a fixed set of render targets in g_17a1290 from the arena pArena and then returns the
// arena to where it started (its peak use kept in s_180cba4).  Recreates the two buffers at
// g_1a75f30 +0x720 (0x10000 bytes) and +0x790 first.  Targets 0x9d, 0xa0, 0x1f..0x22, 0x9e and
// 0x9f are sized from w x h (/8, /2, /16, /128, /1024 rounded up); the others are fixed.  Each
// colour target then gets its views through sub_0abc160 / sub_0abc2a0 with the format.  The
// formats and the meaning of `type` are UNRESOLVED.  Caller sub_0ad4210.
void sub_0adb4e0(Unk_GfxDevice* pDevice, HeapArena* pArena, uint32_t type, uint32_t w, uint32_t h)
{
    Unk_RenderTargetMgr* mgr = (Unk_RenderTargetMgr*)g_17a1290;
    uint8_t* const pSaved = pArena->m_pTop;

    Unk_PostBuffer* pBuf = *(Unk_PostBuffer**)(g_1a75f30 + 0x720);
    sub_0b854f0(pBuf);
    {
        Unk_AllocContext ctx = { 0x11 };
        sub_0b85680(*(Unk_PostBuffer**)(g_1a75f30 + 0x720), pDevice, &ctx, 0x10000, 0, 0x88, 0, NULL);
    }
    sub_0b854f0(*(Unk_PostBuffer**)(g_1a75f30 + 0x790));
    {
        Unk_AllocContext ctx = { 0x11 };
        sub_0b85550(*(Unk_PostBuffer**)(g_1a75f30 + 0x790), pDevice, &ctx, 0x80, 0x20, 0x80, 0xa, 0);
    }

    T1270_Create(mgr, pDevice, 0xaf, 0x10, 0x800, 1, 2, 0xa8, type);
    sub_0abc160(&mgr->m_colors[0xaf], pDevice, 2);
    sub_0abc2a0(&mgr->m_colors[0xaf], pDevice, 2);
    T1270_Create(mgr, pDevice, 0x71, 0x200, 4, 1, 2, 0xa8, type);
    sub_0abc160(&mgr->m_colors[0x71], pDevice, 2);
    sub_0abc2a0(&mgr->m_colors[0x71], pDevice, 2);
    T1270_Create(mgr, pDevice, 0x73, 0x200, 4, 0x20, 2, 0xa8, type);
    sub_0abc160(&mgr->m_colors[0x73], pDevice, 2);
    sub_0abc2a0(&mgr->m_colors[0x73], pDevice, 2);
    T1270_Create(mgr, pDevice, 0x72, 0x200, 4, 1, 2, 0xa8, type);
    sub_0abc160(&mgr->m_colors[0x72], pDevice, 2);
    sub_0abc2a0(&mgr->m_colors[0x72], pDevice, 2);
    T1270_Create(mgr, pDevice, 0x74, 0x200, 0x200, 1, 0x22, 0xa8, type);
    sub_0abc160(&mgr->m_colors[0x74], pDevice, 0x22);
    sub_0abc2a0(&mgr->m_colors[0x74], pDevice, 0x22);
    T1270_Create(mgr, pDevice, 0x76, 0x200, 0x200, 0x20, 0x22, 0xa8, type);
    sub_0abc160(&mgr->m_colors[0x76], pDevice, 0x22);
    sub_0abc2a0(&mgr->m_colors[0x76], pDevice, 0x22);
    T1270_Create(mgr, pDevice, 0x75, 0x200, 0x200, 1, 0xa, 0xa8, type);
    sub_0abc160(&mgr->m_colors[0x75], pDevice, 0xa);
    sub_0abc2a0(&mgr->m_colors[0x75], pDevice, 0xa);
    T1270_Create(mgr, pDevice, 0x77, 0x200, 0x200, 1, 2, 0xa8, type);
    sub_0abc160(&mgr->m_colors[0x77], pDevice, 2);
    sub_0abc2a0(&mgr->m_colors[0x77], pDevice, 2);
    T1270_Create(mgr, pDevice, 0x78, 0x200, 0x200, 1, 0xa, 0xa8, type);
    sub_0abc160(&mgr->m_colors[0x78], pDevice, 0xa);
    sub_0abc2a0(&mgr->m_colors[0x78], pDevice, 0xa);

    T1270_Create(mgr, pDevice, 0x9d, w, h, 1, 0xa, 0x28, type);
    sub_0abc160(&mgr->m_colors[0x9d], pDevice, 0xa);
    T1270_Create(mgr, pDevice, 0xa0, w >> 3, h >> 3, 1, 0xa, 0x28, type);
    sub_0abc160(&mgr->m_colors[0xa0], pDevice, 0xa);
    T1270_Create(mgr, pDevice, 0x1f, (w + 1) >> 1, (h + 1) >> 1, 1, 0x36, 0x28, type);
    sub_0abc160(&mgr->m_colors[0x1f], pDevice, 0x36);
    T1270_Create(mgr, pDevice, 0x20, (w + 0xf) >> 4, (h + 0xf) >> 4, 1, 0x36, 0x28, type);
    sub_0abc160(&mgr->m_colors[0x20], pDevice, 0x36);
    T1270_Create(mgr, pDevice, 0x21, (w + 0x7f) >> 7, (h + 0x7f) >> 7, 1, 0x36, 0x28, type);
    sub_0abc160(&mgr->m_colors[0x21], pDevice, 0x36);
    T1270_Create(mgr, pDevice, 0x22, (w + 0x3ff) >> 10, (h + 0x3ff) >> 10, 1, 0x36, 0x28, type);
    sub_0abc160(&mgr->m_colors[0x22], pDevice, 0x36);

    T1270_Create(mgr, pDevice, 0x9e, w, h, 1, 0xa, 0xa8, type);
    sub_0abc160(&mgr->m_colors[0x9e], pDevice, 0xa);
    sub_0abc2a0(&mgr->m_colors[0x9e], pDevice, 0xa);
    T1270_Create(mgr, pDevice, 0x9f, w, h, 1, 0xa, 0xa8, type);
    sub_0abc160(&mgr->m_colors[0x9f], pDevice, 0xa);
    sub_0abc2a0(&mgr->m_colors[0x9f], pDevice, 0xa);

    const uint32_t used = (uint32_t)(pArena->m_pTop - pArena->field_10);
    if (used > s_180cba4)
        s_180cba4 = used;
    T1270_SetHeapCurrent(pArena, pSaved);
}
