// Reconstruction of TU 1353 (0xba6120..0xba63ab, 6 functions): three shader sets used by HUD drawing.
// Reconstruction by render-46.
//
// Path UNRESOLVED.  The TU has no path string.  It lies between TU 1352 and TU 1354, neither of
// which has a path; the nearest named TU is ndlib/render/util/screen-shot-tga.cpp (TU 1357).
// db/curated/tu_modules.csv gives ndlib/render/util (neighbour interpolation).  The file name stays
// tu_1353.cpp (src/unsorted/AGENTS.md).
//
// What the code does [V]: g_1a7bc48 holds three 0x18-byte sets of three pointers.  sub_0ba6310
// (render-mgr.cpp) fills each set's first pointer from shader-library entries 4, 8 and 0xb
// (sub_0bb9620) and clears the other two.  sub_0ba6370 binds a set's first pointer on a window
// context, if it is not NULL; HudDrawQueue Draw (item 0x3041) and five other callers use it.
// sub_0ba6300 stores the three pointers of a set (seven calls from 0xba0c60).  The static
// initialiser 0xba6390 clears +0x08..+0x17 of each set and leaves the first pointer alone.
//
// The first two functions are the per-TU ndlib helper pair (code hashes 067a7c8b... and
// 0f68aaf4..., src/include/unk/nd-tu-statics.h).
#include <stddef.h>
#include <stdint.h>

#include "unk/render.h"     // Unk_WindowContext, sub_0ba4980, render-46 section (sub_0bb9620)
#include "unk/ndlib-gui.h"  // g_1a7bc48, sub_0ba6370
#include "unk/nd-tu-statics.h"

// @func 0x00ba6120 sym=_ZL11sub_0ba6120PcmPKcz
// @func 0x00ba61e0 sym=_ZL11sub_0ba61e0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0ba6120, sub_0ba61e0)

// A set of three pointers.  Only the first is used here [V].  The roles of the other two are
// UNRESOLVED; 0xba0c60 passes values read from its own object.
struct Unk_T1353Set
{
    void* m_00;   // +0x00 [V] bound with sub_0ba4980
    void* m_08;   // +0x08
    void* m_10;   // +0x10
};
static_assert(sizeof(Unk_T1353Set) == 0x18, "set size");

// @func 0x00ba6300
void sub_0ba6300(void* pSet, void* a, void* b, void* c)
{
    Unk_T1353Set* s = (Unk_T1353Set*)pSet;
    s->m_00 = a;
    s->m_08 = b;
    s->m_10 = c;
}

// @func 0x00ba6310
void sub_0ba6310(uint8_t* p)
{
    Unk_T1353Set* s = (Unk_T1353Set*)p;
    s[0].m_00 = sub_0bb9620(4);
    s[0].m_08 = NULL;
    s[0].m_10 = NULL;
    s[1].m_00 = sub_0bb9620(8);
    s[1].m_08 = NULL;
    s[1].m_10 = NULL;
    s[2].m_00 = sub_0bb9620(0xb);
    s[2].m_08 = NULL;
    s[2].m_10 = NULL;
}

// @func 0x00ba6370
void sub_0ba6370(void* pObj, Unk_WindowContext* pWin)
{
    Unk_T1353Set* s = (Unk_T1353Set*)pObj;
    if (s->m_00 != NULL)
        sub_0ba4980(pWin, s->m_00);
}

// The three sets.  ndlib-gui.h declares them as bytes; the original is an object whose
// constructor clears +0x08..+0x17 of each set (INFERRED from the static initialiser).
uint8_t g_1a7bc48[3 * sizeof(Unk_T1353Set)] __attribute__((aligned(16)));

namespace {
struct T1353_StaticInit
{
    T1353_StaticInit()
    {
        Unk_T1353Set* s = (Unk_T1353Set*)g_1a7bc48;
        for (int i = 0; i < 3; i++) {
            s[i].m_08 = NULL;
            s[i].m_10 = NULL;
        }
    }
};
T1353_StaticInit s_staticInit;
}   // namespace

// @func 0x00ba6390 sym=_GLOBAL__sub_I_tu_1353.cpp
// Static initialiser: constructs g_1a7bc48 (above).
