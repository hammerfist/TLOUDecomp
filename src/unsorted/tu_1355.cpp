// Reconstruction of TU 1355 (0xba6bf0..0xba7d0d, 6 functions; 5 reconstructed here) by render-1.
// No source-path string; the TU sits between TU 1354 (no path either) and
// ndlib/render/util/glyph.cpp (TU 1356), and
// carries the ndlib per-TU helper pair.  Module ndlib/render/util (neighbour interpolation).
//
// Content: the PNG and "server" outputs of ScreenShotAct (unk/render.h).  The PNG entry
// points only print "Not implemented yet!" (messages name them ScreenShotAct::DumpFramePng,
// ::StitchHiResScreenShotPng, ::StitchStereo3dScreenShotPng).
//
// Not reconstructed (claim released): 0xba6df0 (3799 bytes), the hand-off of a frame to the
// screenshot server ('compile20-dog.naughtydog.com', 'PNG sent to server in %f ms ...',
// 'ScreenShot (%s Format not supported by Server').
#include <stddef.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/startup.h"   // sub_0c84610, sub_0c84a70
#include "unk/render.h"

// @func 0x00ba6bf0 sym=_ZL11sub_0ba6bf0PcmPKcz
// @func 0x00ba6cb0 sym=_ZL11sub_0ba6cb0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0ba6bf0, sub_0ba6cb0)

// @func 0x00ba6dd0
// 'ScreenShotAct::DumpFramePng()' [N message].
void ScreenShotAct::sub_0ba6dd0(const char* dir, const char* name, const Unk_ScreenShotBuffer* pBuffer,
                                uint32_t srcX, uint32_t srcY, Unk_ScreenShotSize outputSize)
{
    (void)dir;
    (void)name;
    (void)pBuffer;
    (void)srcX;
    (void)srcY;
    (void)outputSize;
    sub_0c84610(6);
    sub_0c84a70("ScreenShotAct::DumpFramePng(): Not implemented yet!\n");
}

// @func 0x00ba7cd0
// 'ScreenShotAct::StitchHiResScreenShotPng()' [N message].
void ScreenShotAct::sub_0ba7cd0(int32_t arg, bool flag)
{
    (void)arg;
    (void)flag;
    sub_0c84610(6);
    sub_0c84a70("ScreenShotAct::StitchHiResScreenShotPng(): Not implemented yet!\n");
}

// @func 0x00ba7cf0
// 'ScreenShotAct::StitchStereo3dScreenShotPng()' [N message].
void ScreenShotAct::sub_0ba7cf0(bool flag)
{
    (void)flag;
    sub_0c84610(6);
    sub_0c84a70("ScreenShotAct::StitchStereo3dScreenShotPng(): Not implemented yet!\n");
}
