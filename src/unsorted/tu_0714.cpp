// Reconstruction of TU 714 (0x6ed4e0..0x6ed535, 2 functions) by opus-night.
// No source-path string; the TU sits before gamelib/feature/feature-db-ref.cpp (TU 715), and TU
// 713 has no path either, so it is a gamelib TU of unknown name.
//
// sub_06ed500 (called by GameInitInternal) starts the anim-data pool, installs sub_06ed4e0 as the
// process manager's pre-relocate callback and registers two boxable types.  sub_06ed4e0 forwards
// the relocation to the empty sub_09283c0 (collision-cast.cpp).
#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"       // g_1769bb0 (Unk_ProcessMgr::SetPreRelocateCallback)
#include "unk/anim-layer.h"    // StartUp
#include "unk/ndlib-util.h"    // Register, Unk_BoxableType
#include "unk/ndphys.h"        // sub_09283c0

// @func 0x006ed4e0
// Pre-relocate callback: (range start, delta, context) [I from the forwarding]: calls
// sub_09283c0(context, start, start + delta).
void sub_06ed4e0(const uint64_t* pStart, uint64_t delta, void* pCtx)
{
    uint64_t start = *pStart;
    sub_09283c0(pCtx, start, delta + start);
}

// @func 0x006ed500
void sub_06ed500()
{
    StartUp();
    g_1769bb0.SetPreRelocateCallback((void*)sub_06ed4e0);
    Register(&g_15205a8);
    Register(&g_1520680);
}
