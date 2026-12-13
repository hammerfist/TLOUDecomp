// Reconstruction of TU 43 (0x40450..0x404f3, 2 functions) by opus-night: two start-up hooks
// called by GameInitInternal.
// No source-path string; TUs 42 and 44 have none either, so it is a game TU of unknown name.
//
// sub_0040450 initialises the water manager (script data 0x422d70be), the rain manager (rain
// material names 0xaa5e869b) and the ripple grid; sub_00404c0 initialises the fx manager with the
// material descriptions 0x9403aa7e.
#include <stddef.h>
#include <stdint.h>

#include "unk/script.h"        // LookupPointer
#include "unk/ndlib-water.h"   // Unk_WaterMgr g_waterMgr, Unk_RainMgr, argument blocks
#include "unk/ndlib-fx.h"      // g_1a93220 (ripples), g_172e520 (fx), sub_0c10d70, sub_0a33ed0
#include "unk/movie.h"         // g_1a94480 (rain manager)

// The fx manager's init argument: {script id, data} (layout [V 0x404cd], as sub_0a33ed0 reads it).
struct Unk_FxInitRef
{
    uint32_t    m_sid;    // +0x00
    const void* m_data;   // +0x08
};

// @func 0x00040450
void sub_0040450()
{
    Unk_RainMgrArgs rain;
    rain.m_sid = 0xaa5e869b;
    rain.m_names = (const Unk_RainMaterialNames*)LookupPointer(0xaa5e869b);
    Unk_WaterMgrArgs water;
    water.m_sid = 0x422d70be;
    water.m_block = LookupPointer(0x422d70be);
    g_waterMgr.sub_0c17ba0(&water);
    ((Unk_RainMgr*)g_1a94480)->Init(&rain);
    sub_0c10d70((Unk_RippleMgr*)g_1a93220);
}

// @func 0x000404c0
void sub_00404c0()
{
    Unk_FxInitRef ref;
    ref.m_sid = 0x9403aa7e;
    ref.m_data = LookupPointer(0x9403aa7e);
    sub_0a33ed0(g_172e520, (const U8*)&ref);
}
