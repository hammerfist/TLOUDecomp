// Reconstruction of TU 1263 (0xacb160..0xacb3eb, 6 functions) by render-44.
// No source-path string: besides the two per-TU helper copies the TU only reaches the debug render
// mode table at 0x14ef350, whose strings are mode names ("Disabled", "DebugLighting", ... [N]), not
// a path.  It sits between TU 1262 (path unknown) and TU 1266 (ndlib/render/draw-control.cpp);
// tu_modules.csv labels it ndlib/render by neighbour interpolation, so the file lives in
// src/unsorted/.
//
// Four queries on the selected debug render mode (g_1526120 + 0x54) and its table entry
// (Unk_DebugRenderModeDesc, unk/render.h).  The table itself is not reproduced here.
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/render.h"

// @func 0x00acb160 sym=_ZL11sub_0acb160PcmPKcz
// @func 0x00acb220 sym=_ZL11sub_0acb220PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0acb160, sub_0acb220)

static inline int32_t Unk_SelectedMode()
{
    return *(const int32_t*)(g_1526120 + 0x54);
}

// @func 0x00acb340
// [V] No caller found in xrefs (UNRESOLVED: maybe reached through a pointer).
bool sub_0acb340(void)
{
    if (*(const uint32_t*)(g_1526120 + 0x98) != 0)
        return false;
    int32_t mode = Unk_SelectedMode();
    if (mode == 0)
        return true;
    return g_14ef350[mode].m_08 != 0;
}

// @func 0x00acb380
bool sub_0acb380(void)
{
    if (*(const uint32_t*)(g_1526120 + 0x98) != 0)
        return false;
    return g_14ef350[Unk_SelectedMode()].m_0c != 0;
}

// @func 0x00acb3b0
uint32_t sub_0acb3b0(void)
{
    return g_14ef350[Unk_SelectedMode()].m_0c;
}

// @func 0x00acb3d0
int32_t sub_0acb3d0(void)
{
    return g_14ef350[Unk_SelectedMode()].m_10;
}
