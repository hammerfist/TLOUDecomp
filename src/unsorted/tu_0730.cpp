// Reconstruction of TU 730 (0x735db0..0x735e98, 3 functions) by o55-weap-1.
// No source-path string; the TU sits between gamelib/audio/virtual-bank.cpp (TU 729) and
// gamelib/audio/nd-vox-controller-base.cpp (TU 731).  Module: gamelib/audio (tu_modules.csv,
// neighbour interpolation, medium).
//
// Three volume limits (0..1, all 1 at start-up) plus a registered float setting g_1520540
// (default 1).  sub_0735e30 applies the smallest of them to the ARM categories 0 and 2 (category
// 0 also limited by the third value).  What the three limits stand for is UNRESOLVED (7 callers
// set them through sub_0735e00).  Names are placeholders.
#include <stdint.h>

#include "unk/render.h"        // sub_0bcbaa0 (settings.cpp float default)
#include "unk/sfx-process.h"   // g_1622210, sub_070d4f0

extern float g_1520540;        // .data float setting owned by this TU (default 1.0)
static float g_162cda0[3];     // .bss volume limits [V 0x735dc3..0x735dd7]

// @func 0x00735db0
// Start-up (caller GameInitInternal): reset the limits and register the setting.
void sub_0735db0()
{
    g_162cda0[0] = 1.0f;
    g_162cda0[1] = 1.0f;
    g_162cda0[2] = 1.0f;
    // Q14: bind the default to a temporary so the three limits are stored separately.
    const float& def = 1.0f;
    sub_0bcbaa0(&g_1520540, &def);
}

// @func 0x00735e00
// Set limit `index` (0..2, otherwise ignored), clamped to 0..1.
void sub_0735e00(uint32_t index, float value)
{
    if (index > 2)
        return;
    value = value > 0.0f ? value : 0.0f;
    g_162cda0[index] = value < 1.0f ? value : 1.0f;
}

// @func 0x00735e30
void sub_0735e30()
{
    float a = g_162cda0[0] < g_162cda0[1] ? g_162cda0[0] : g_162cda0[1];
    float b = g_1520540 < g_162cda0[2] ? g_1520540 : g_162cda0[2];
    sub_070d4f0(&g_1622210, 0, a < b ? a : b);
    sub_070d4f0(&g_1622210, 2, a < g_1520540 ? a : g_1520540);
}
