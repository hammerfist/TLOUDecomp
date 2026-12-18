// shared/src/ndlib/render/util/screen-shot-jpeg.cpp (TU 1368, 0xbb8730..0xbb8d0c, 6 functions).
// Reconstruction by render-1.  Path from the assert file string.
//
// JPEG output of ScreenShotAct (unk/render.h): the whole buffer is encoded by the SDK JPEG
// encoder wrapper of TU 1457 (mode 2) into a temporary block of width * height * 4 bytes,
// then written to <dir>/<name>.jpg (DumpFrameJpeg) or handed to the tasker connection
// g_16f77b8 (DumpFrameJpegToTasker).  Both ignore srcX / srcY: the encoder is given the full
// buffer, and the output size is passed but not read (0xc508c0).  The two stitch entry
// points only print "Not implemented!".
//
// Names with image evidence: DumpFrameJpeg, DumpFrameJpegToTasker (function-name strings);
// StitchHiResScreenShotJpeg / StitchStereo3dScreenShotJpeg (message text) are kept in
// comments, the functions keep placeholders.
#include <stddef.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/startup.h"          // g_1524a70, sub_0c84610, sub_0c84a70
#include "unk/corelib-memory.h"   // operator new[](size, context), sub_0c7cfe0, sub_0c7e290, sub_0c81070
#include "unk/ndlib-io.h"         // Unk_FileSystem, g_1743038
#include "unk/sce-net.h"          // g_16f77b8 (tasker connection)
#include "unk/render.h"

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/util/screen-shot-jpeg.cpp";

// @func 0x00bb8730 sym=_ZL11sub_0bb8730PcmPKcz
// @func 0x00bb87f0 sym=_ZL11sub_0bb87f0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0bb8730, sub_0bb87f0)

// Both functions end with the free of a block from allocator context 8, the same sequence as
// Unk_ScreenShotBuffer::DisposeBuffer (screen-shot.cpp) [V 0xbb8b0c..0xbb8b3b].  It is written
// out in place: its context follows each function's own locals in the frame (rbp-0x140 /
// rbp-0x30), where an inlined helper's local would come first.

// @func 0x00bb8910
void ScreenShotAct::DumpFrameJpeg(const char* dir, const char* name, const Unk_ScreenShotBuffer* pBuffer,
                                  uint32_t srcX, uint32_t srcY, Unk_ScreenShotSize outputSize)
{
    (void)srcX;
    (void)srcY;
    RECON_ASSERT(sub_0ba26e0(pBuffer), "buffer.Valid()", s_file, "DumpFrameJpeg", 0x1e0);
    RECON_ASSERT(sub_0ba26c0(pBuffer->m_format) == 4, "buffer.PixelByteSize() == 4", s_file,
                 "DumpFrameJpeg", 0x1e1);
    sub_0ba31d0();   // result unused [V 0xbb89be]

    if (!g_1524a70.field_28->sub_0a48690(dir) && g_1524a70.field_28->sub_0a485b0(dir) > 0)
    {
        sub_0c84610(6);
        sub_0c84a70("DumpFrame() - Failed to create folder %s\n", dir);
    }

    char path[264];
    sub_0ba3b80(path, dir, name, "jpg");

    uint32_t size = sub_0c508b0(pBuffer->m_width, pBuffer->m_height);
    Unk_AllocContext context;
    context.field_00 = 8;
    uint8_t* const pOut = new (&context) uint8_t[size];
    int32_t fh;   // function scope: its slot (rbp-0x13c) lies between context and the free's context
    if (sub_0c508c0(pBuffer->m_width, pBuffer->m_height, pBuffer->m_stride, pBuffer->m_pBuffer, 2,
                    outputSize.m_w, outputSize.m_h, pOut, &size))
    {
        if (g_1743038.sub_0a489b0(path, &fh, 0x241, 0) > 0)
        {
            sub_0c84610(6);
            sub_0c84a70("Couldn't open file for writing!\n");
        }
        else
        {
            g_1743038.sub_0a48d30(fh, pOut, size, 0);
            g_1743038.sub_0a48ab0(fh);
        }
    }
    else
    {
        sub_0c84610(6);
        sub_0c84a70("ERROR WRITING JPEG SCREENSHOT!\n");
    }
    sub_0c7cfe0("", 0, "");
    Unk_AllocContext freeContext;
    freeContext.field_00 = 8;
    sub_0c7e290(&freeContext);
    if (pOut != NULL)
        sub_0c81070(pOut);
}

// @func 0x00bb8b60
void ScreenShotAct::DumpFrameJpegToTasker(const Unk_ScreenShotBuffer* pBuffer, uint32_t srcX, uint32_t srcY,
                                          Unk_ScreenShotSize outputSize)
{
    (void)srcX;
    (void)srcY;
    RECON_ASSERT(sub_0ba26e0(pBuffer), "buffer.Valid()", s_file, "DumpFrameJpegToTasker", 0x210);
    RECON_ASSERT(sub_0ba26c0(pBuffer->m_format) == 4, "buffer.PixelByteSize() == 4", s_file,
                 "DumpFrameJpegToTasker", 0x211);
    sub_0ba31d0();   // result unused [V 0xbb8c01]

    uint32_t size = sub_0c508b0(pBuffer->m_width, pBuffer->m_height);
    Unk_AllocContext context;
    context.field_00 = 8;
    uint8_t* const pOut = new (&context) uint8_t[size];
    if (sub_0c508c0(pBuffer->m_width, pBuffer->m_height, pBuffer->m_stride, pBuffer->m_pBuffer, 2,
                    outputSize.m_w, outputSize.m_h, pOut, &size))
    {
        g_16f77b8.sub_09a9610(pOut, size);
    }
    else
    {
        sub_0c84610(6);
        sub_0c84a70("ERROR WRITING JPEG SCREENSHOT!\n");
    }
    sub_0c7cfe0("", 0, "");
    Unk_AllocContext freeContext;
    freeContext.field_00 = 8;
    sub_0c7e290(&freeContext);
    if (pOut != NULL)
        sub_0c81070(pOut);
}

// @func 0x00bb8cd0
// 'ScreenShotAct::StitchHiResScreenShotJpeg()' [N message].
void ScreenShotAct::sub_0bb8cd0(int32_t arg, bool flag)
{
    (void)arg;
    (void)flag;
    sub_0c84610(6);
    sub_0c84a70("ScreenShotAct::StitchHiResScreenShotJpeg(): Not implemented!\n");
}

// @func 0x00bb8cf0
// 'ScreenShotAct::StitchStereo3dScreenShotJpeg()' [N message].
void ScreenShotAct::sub_0bb8cf0(bool flag)
{
    (void)flag;
    sub_0c84610(6);
    sub_0c84a70("ScreenShotAct::StitchStereo3dScreenShotJpeg(): Not implemented!\n");
}
