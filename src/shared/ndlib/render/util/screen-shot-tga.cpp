// shared/src/ndlib/render/util/screen-shot-tga.cpp (TU 1357, 0xba84e0..0xba8e87, 3 functions).
// Reconstruction by render-1.  Path from the assert file string.
//
// TGA output of ScreenShotAct (unk/render.h): an 18-byte header (image type 10, RLE true
// colour, 24 bits, origin bottom-left), then the image in bands of 30 rows.  Each band is
// copied bottom-up into a scratch area and run-length encoded into a second area of
// outputSize.m_w * 30 * 4 bytes, which is written with one synchronous write.
//
// Kept as compiled (original behaviour):
//   * the band copy uses the buffer width with 4 bytes per pixel instead of m_stride and
//     ignores srcX; the last band copies 30 rows even when fewer remain;
//   * the encoder counts outputSize.m_w * 30 pixels of rows that are buffer.m_width long;
//   * a repeat packet starts when two neighbours are equal, but its length counts from the
//     second pixel (two equal pixels give a 1-pixel repeat packet), and a raw packet takes
//     pixel i + 1 when pixels i + 2 and i + 3 differ (it never compares i + 1 with i + 2).
//   * with sub_0ba31d0() true the function asserts '0' after writing the header and closes.
//
// Names with image evidence: DumpFrameTga (function-name string); nextPixel, numPixels,
// tgaBuffer.GetCurrOffset() / GetBufferSize() (assert text).
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/startup.h"          // g_1524a70, sub_0c84610, sub_0c84a70
#include "unk/corelib-memory.h"   // operator new[](size, context), sub_0c7cfe0, sub_0c7e290, sub_0c81070
#include "unk/ndlib-io.h"         // Unk_FileSystem
#include "unk/level.h"            // g_181a770
#include "unk/render.h"

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/util/screen-shot-tga.cpp";

// @func 0x00ba84e0 sym=_ZL11sub_0ba84e0PcmPKcz
// @func 0x00ba85a0 sym=_ZL11sub_0ba85a0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0ba84e0, sub_0ba85a0)

// TGA file header (18 bytes on the stack at 0xba88ac..0xba88ff).  Field names [I] (TGA format).
#pragma pack(push, 1)
struct Unk_TgaHeader
{
    uint8_t  m_idLength;       // +0x00
    uint8_t  m_colorMapType;   // +0x01
    uint8_t  m_imageType;      // +0x02 10: RLE true colour
    uint8_t  m_colorMap[5];    // +0x03
    uint16_t m_xOrigin;        // +0x08
    uint16_t m_yOrigin;        // +0x0a
    uint16_t m_width;          // +0x0c
    uint16_t m_height;         // +0x0e
    uint8_t  m_bitsPerPixel;   // +0x10
    uint8_t  m_descriptor;     // +0x11
};
#pragma pack(pop)

static const uint32_t kBandRows = 30;   // [V imul 0x1e]

static inline void PutBgr(uint8_t* p, uint32_t pixel)
{
    p[0] = (uint8_t)(pixel >> 16);
    p[1] = (uint8_t)(pixel >> 8);
    p[2] = (uint8_t)pixel;
}

// @func 0x00ba86c0
void ScreenShotAct::DumpFrameTga(const char* dir, const char* name, const Unk_ScreenShotBuffer* pBuffer,
                                 uint32_t srcX, uint32_t srcY, Unk_ScreenShotSize outputSize)
{
    const Unk_ScreenShotBuffer& buffer = *pBuffer;
    const bool rawMode = sub_0ba31d0();
    RECON_ASSERT(sub_0ba26e0(pBuffer), "buffer.Valid()", s_file, "DumpFrameTga", 0x6a);
    RECON_ASSERT(srcX + outputSize.m_w <= buffer.m_width, "srcX + outputSize.m_w <= buffer.m_width",
                 s_file, "DumpFrameTga", 0x6b);
    RECON_ASSERT(srcY + outputSize.m_h <= buffer.m_height, "srcY + outputSize.m_h <= buffer.m_height",
                 s_file, "DumpFrameTga", 0x6c);

    if (!g_1524a70.field_28->sub_0a48690(dir) && g_1524a70.field_28->sub_0a485b0(dir) > 0)
    {
        sub_0c84610(6);
        sub_0c84a70("DumpFrame() - Failed to create folder %s\n", dir);
    }

    char path[260];
    sprintf(path, "%s/%s.tga", dir, name);
    if (g_181a770[0x470] && !sub_0ba31d0())
        sprintf(path, "%s.tga", m_40);

    (void)__builtin_ia32_rdtsc();   // unused timing read [V 0xba885f]
    int32_t fh;
    if (g_1524a70.field_28->sub_0a489b0(path, &fh, 0x241, 0) > 0)
    {
        sub_0c84610(6);
        sub_0c84a70("DumpFrame() - file '%s' can't be created\n", path);
        return;
    }

    Unk_TgaHeader header;
    memset(&header, 0, sizeof(header));
    header.m_imageType    = 10;
    header.m_width        = (uint16_t)outputSize.m_w;
    header.m_height       = (uint16_t)outputSize.m_h;
    header.m_bitsPerPixel = 24;
    g_1524a70.field_28->sub_0a48d30(fh, &header, sizeof(header), 0);

    if (rawMode)
    {
        RECON_ASSERT(false, "0", s_file, "DumpFrameTga", 0x9d);
    }
    else
    {
        // One block: the RLE output (m_width * 30 * 4 bytes), then the band of pixels.
        Unk_AllocContext context;
        context.field_00 = 8;
        uint8_t* const pTgaBuffer = new (&context) uint8_t[(uint64_t)(uint32_t)(buffer.m_width * 60) * 4];
        uint32_t* const pPixels = (uint32_t*)(pTgaBuffer + (uint64_t)(uint32_t)(buffer.m_width * kBandRows) * 4);

        const uint32_t numPixels = outputSize.m_w * kBandRows;
        const int32_t  tgaBufferSize = (int32_t)(outputSize.m_w * kBandRows * 4);
        // Bottom row + 1 of the requested area (srcX not applied).
        const uint32_t* pSrcEnd = (const uint32_t*)buffer.m_pBuffer + (uint32_t)((srcY + outputSize.m_h) * buffer.m_width);

        for (uint32_t rowsDone = 0; rowsDone < outputSize.m_h; rowsDone += kBandRows)
        {
            // Copy the band bottom-up.
            for (uint32_t i = 0; i < kBandRows; ++i)
            {
                const uint32_t width = buffer.m_width;
                memcpy(pPixels + (uint64_t)width * i, pSrcEnd - (uint64_t)(uint32_t)(width * kBandRows) +
                       (uint64_t)(kBandRows - 1 - i) * width, (uint64_t)width * 4);
            }

            int32_t offset = 0;
            uint32_t cur = 0;
            while (cur < numPixels)
            {
                if (cur == numPixels - 1)
                {
                    // Last pixel: a raw packet of one.
                    pTgaBuffer[offset] = 0;
                    PutBgr(pTgaBuffer + offset + 1, pPixels[cur]);
                    offset += 4;
                    break;
                }
                const uint32_t nextPixel = cur + 1;
                RECON_ASSERT(nextPixel < numPixels, "nextPixel < numPixels", s_file, "DumpFrameTga", 0xe2);
                const uint32_t pixel = pPixels[cur];
                if ((pixel & 0xffffff) == (pPixels[nextPixel] & 0xffffff))
                {
                    // Repeat packet.
                    uint32_t count = 1;
                    bool same = true;
                    while (nextPixel + count < numPixels && same)
                    {
                        same = (pPixels[nextPixel + count] & 0xffffff) == (pixel & 0xffffff);
                        count += same;
                        if (count > 0x7f)
                            break;
                    }
                    pTgaBuffer[offset] = (uint8_t)(0x80 + count - 1);
                    PutBgr(pTgaBuffer + offset + 1, pixel);
                    offset += 4;
                    cur += count;
                }
                else
                {
                    // Raw packet.
                    uint32_t count = 1;
                    while (cur + count + 1 != numPixels)
                    {
                        const uint32_t b = cur + count + 2;
                        if (b == numPixels)
                        {
                            ++count;
                            break;
                        }
                        const bool differ = ((pPixels[b] ^ pPixels[b - 1]) & 0xffffff) != 0;
                        count += differ;
                        if (!differ || count > 0x7f)
                            break;
                    }
                    pTgaBuffer[offset] = (uint8_t)(count - 1);
                    for (uint32_t k = 0; k < count; ++k)
                        PutBgr(pTgaBuffer + offset + 1 + 3 * k, pPixels[cur + k]);
                    offset += 3 * count + 1;
                    cur += count;
                }
            }

            RECON_ASSERT(offset <= tgaBufferSize, "tgaBuffer.GetCurrOffset() <= tgaBuffer.GetBufferSize()",
                         s_file, "DumpFrameTga", 0x122);
            g_1524a70.field_28->sub_0a48d30(fh, pTgaBuffer, (uint32_t)offset, 0);
            pSrcEnd -= (uint32_t)(buffer.m_width * kBandRows);
        }

        sub_0c7cfe0("", 0, "");
        Unk_AllocContext freeContext;
        freeContext.field_00 = 8;
        sub_0c7e290(&freeContext);
        if (pTgaBuffer != NULL)
            sub_0c81070(pTgaBuffer);
    }
    g_1524a70.field_28->sub_0a48ab0(fh);
}
