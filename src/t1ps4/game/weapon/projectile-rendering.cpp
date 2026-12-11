// projectile-rendering.cpp
//
// TU 673 (0x69f840..0x6a0244, 3 functions).  Reconstruction by render-45.
// Original path (assert file string of RenderGrenadeArc, unique-cpp-path-string):
//   c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/weapon/projectile-rendering.cpp
//
// The grenade-arc renderer: a dynamic vertex buffer (0xc4 vertices of 0x24 bytes) created at
// start-up and drawn by RenderGrenadeArc.
//
// Not reconstructed (claim released): RenderGrenadeArc 0x69f890 (2425 bytes: builds the input
// layout of a 3-attribute technique from three rodata tables, then the arc vertices with about
// twenty rodata vectors; left for a later pass).
#include <stddef.h>
#include <stdint.h>

#include "unk/startup.h"          // sub_069f840 declaration
#include "unk/corelib-memory.h"   // Unk_AllocContext
#include "unk/render.h"           // sub_0b49220, Unk_GfxDevice
#include "unk/process.h"          // U32, StringId32 (needed by game-player.h)
#include "unk/game-player.h"      // g_160f960

#define PROJECTILE_RENDERING_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/weapon/projectile-rendering.cpp"

// Vertex buffer of the arc (sub_069f840; cleared by the static initialiser).
void* g_160fa00;
// g_1520400 (.data word copied to g_160f960 +0x88; it holds 0x110618c, a rodata address) is
// declared in unk/game-player.h as the default effect name (merge).

// @func 0x0069f840
// Creates the arc vertex buffer: 0xc4 vertices of 0x24 bytes, no initial data, context 0xf
// (common-game-init.cpp passes the device).
void sub_069f840(void* a0)
{
    Unk_AllocContext ctx = { 0xf };
    g_160fa00 = sub_0b49220((Unk_GfxDevice*)a0, &ctx, NULL, 0xc4, 0x24, 7, 0, 0);
}

// @func 0x006a0210 sym=_GLOBAL__sub_I_projectile_rendering.cpp
// INFERRED: the constructors of the TU's globals inlined into the initialiser.  g_160f960 is
// larger than the 0x40 bytes unk/game-player.h declares: +0x60 (16 bytes), +0x80 and +0x88 are
// written here, so they are reached through byte offsets.
static void InitProjectileRenderingGlobals()
{
    g_160fa00 = NULL;
    uint8_t* const p = (uint8_t*)&g_160f960;
    void* const v = (void*)g_1520400;
    *(uint64_t*)(p + 0x60) = 0;
    *(uint64_t*)(p + 0x68) = 0;
    p[0x80] = 0;
    *(void**)(p + 0x88) = v;
}
static struct Unk_Init673 { Unk_Init673() { InitProjectileRenderingGlobals(); } } s_init673;
