// Reconstruction of TU 926 (0x8eb010..0x8eb056, 3 functions) by o55-weap-1.
// No source-path string.  Module: gamelib/ndphys (tu_modules.csv, neighbour interpolation,
// medium).  Two empty functions and the static initialiser (init-array slot 0x1555108) of a
// 0x50-byte global whose constructor clears every member except +0x18..+0x1f (not written:
// padding or a member without an initialiser, UNRESOLVED).  Names are placeholders.
#include <stdint.h>

// Global at .bss 0x16b91c0 (only this TU references it).  [V 0x8eb03b..0x8eb050]
struct Unk_16b91c0
{
    uint64_t m_00[2];   // +0x00 [V] 0
    uint64_t m_10;      // +0x10 [V] 0
    uint64_t m_18;      // +0x18 not written by the constructor
    uint64_t m_20[6];   // +0x20 [V] 0
    Unk_16b91c0() : m_10(0)
    {
        m_00[0] = 0; m_00[1] = 0;
        for (int i = 0; i < 6; ++i)
            m_20[i] = 0;
        // A compiler-only fence keeps the startup stores from folding into static data.
        __atomic_signal_fence(__ATOMIC_RELEASE);
    }
};

Unk_16b91c0 g_16b91c0;

// @func 0x008eb010
void sub_08eb010()
{
}

// @func 0x008eb020
void sub_08eb020()
{
}

// @func 0x008eb030 sym=_GLOBAL__sub_I_tu_0926.cpp
// Static initialiser: construct g_16b91c0 (the constructor is inlined).
