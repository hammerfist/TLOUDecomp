// Reconstruction of TU 1282 (0xaedaf0..0xaede02, 5 functions): the 'rainbowCmd' console command.
// Reconstruction by render-45.
//
// Path UNRESOLVED: no path string.  The TU sits between tu_1281.cpp and tu_1283.cpp (material
// debug menu), after ndlib/render/dev/render-options.cpp (TU 1279); db/curated/tu_modules.csv
// gives ndlib/render (neighbour interpolation, low).  The file name stays tu_1282.cpp.
// Render-debug evidence: the command prints the final camera view g_172db10 (camera.h) and hands
// the text to sub_09b01a0, the same sink tu_1280.cpp uses for "selectedInGame %s".
//
// The first two functions are the per-TU ndlib helper pair (code hashes 067a7c8b... and
// 0f68aaf4..., src/include/unk/nd-tu-statics.h).
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "unk/camera.h"     // g_172db10
#include "unk/ndlib-io.h"   // sub_09ada40, Unk_CmdHandler
#include "unk/render.h"     // sub_09b01a0, sub_0aeddd0 (render-45 section)
#include "unk/nd-tu-statics.h"

// 0x181db78: command record argument (not read by sub_09ada40) [V].
uint8_t g_181db78;

// @func 0x00aedaf0 sym=_ZL11sub_0aedaf0PcmPKcz
// @func 0x00aedbb0 sym=_ZL11sub_0aedbb0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0aedaf0, sub_0aedbb0)

// @func 0x00aedcd0
// 'rainbowCmd': prints the argument count and argv[0] (or "nothing" with fewer than two
// arguments), then sends the camera position and three more vectors of the final view (+0x260,
// +0x240, +0x250; xyz of each, roles UNRESOLVED) as text [V].
static void cmd_rainbowCmd(int32_t argc, const char* const* argv)
{
    printf("%d %s", argc, argc >= 2 ? argv[0] : "nothing");
    const uint8_t* cam = (const uint8_t*)&g_172db10[0];
    const float* pos = (const float*)(cam + 0x000);
    const float* a = (const float*)(cam + 0x260);
    const float* b = (const float*)(cam + 0x240);
    const float* c = (const float*)(cam + 0x250);
    char text[0x180];
    snprintf(text, sizeof(text), "Camera %f %f %f %f %f %f %f %f %f %f %f %f ",
             pos[0], pos[1], pos[2], a[0], a[1], a[2], b[0], b[1], b[2], c[0], c[1], c[2]);
    text[sizeof(text) - 1] = 0;
    sub_09b01a0(0, text);
}

// @func 0x00aeddd0
// Empty; called by sub_09b2e10 (TU 1060) [V].
void sub_0aeddd0()
{
}

// @func 0x00aedde0 sym=_GLOBAL__sub_I_tu_1282.cpp
// Static initialiser: registers 'rainbowCmd' (flag true) [V].
static struct Unk_Init1282
{
    Unk_Init1282()
    {
        sub_09ada40(&g_181db78, "rainbowCmd", (Unk_CmdHandler)cmd_rainbowCmd, NULL, true);
    }
} s_init1282;
