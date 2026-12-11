// shared/src/ndlib/render/util/screen-shot-bmp.cpp (TU 1367, 0xbb7880..0xbb872c, 5 functions;
// all reconstructed here).  Reconstruction by render-1 and render-34.  Path from the assert
// file string.
//
// BMP output of ScreenShotAct (unk/render.h): BITMAPFILEHEADER + BITMAPINFOHEADER (32 bits,
// 10000 pixels per metre), then the image bottom-up in bands of 30 rows.  Each band is
// copied into a scratch area, then flipped vertically pair by pair while R and B are swapped
// and alpha is forced to 0xff, into an output area of outSize.m_w * 30 pixels, which is
// written with one synchronous write.
//
// Kept as compiled: the last band always holds 30 rows, so when outSize.m_h is not a multiple
// of 30 the rows above srcY are read and the file is longer than its header says.
//
// 0xbb80b0, the hi-res stitch ('StitchHiResScreenShot() - ...' message) that joins the
// hirezN.raw tiles, was added by render-34.
//
// Names with image evidence: DumpFrameBmp (function-name string); sourceBuffer, outSize
// (assert text); StitchStereo3dScreenShotBmp (message text, comment only).
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <math.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/startup.h"          // g_1524a70, sub_0c84610, sub_0c84a70
#include "unk/corelib-memory.h"   // operator new[](size, context), sub_0c7cfe0, sub_0c7e290, sub_0c81070
#include "unk/ndlib-io.h"         // Unk_FileSystem
#include "unk/render.h"

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/util/screen-shot-bmp.cpp";

// @func 0x00bb7880 sym=_ZL11sub_0bb7880PcmPKcz
// @func 0x00bb7940 sym=_ZL11sub_0bb7940PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0bb7880, sub_0bb7940)

// BMP headers (stack 0xbb7d0b..0xbb7d95).  Field names [I] (BMP format).
#pragma pack(push, 1)
struct Unk_BmpFileHeader
{
    uint16_t m_type;        // +0x00 'BM'
    uint32_t m_size;        // +0x02
    uint16_t m_reserved1;   // +0x06
    uint16_t m_reserved2;   // +0x08
    uint32_t m_offBits;     // +0x0a 0x36
};
#pragma pack(pop)

struct Unk_BmpInfoHeader
{
    uint32_t m_size;            // +0x00 0x28
    int32_t  m_width;           // +0x04
    int32_t  m_height;          // +0x08 positive: bottom-up
    uint16_t m_planes;          // +0x0c 1
    uint16_t m_bitCount;        // +0x0e 32
    uint32_t m_compression;     // +0x10 0
    uint32_t m_sizeImage;       // +0x14 0
    int32_t  m_xPelsPerMeter;   // +0x18 10000
    int32_t  m_yPelsPerMeter;   // +0x1c 10000
    uint32_t m_clrUsed;         // +0x20
    uint32_t m_clrImportant;    // +0x24
};

static const uint32_t kBandRows = 30;   // [V imul 0x1e]

// RGBA (R in the low byte) to BGRA with opaque alpha [V bextr 0x810].
static inline uint32_t ToBgra(uint32_t p)
{
    return (p << 16) | (p & 0xff00) | ((p >> 16) & 0xff) | 0xff000000;
}

// @func 0x00bb7a60
void ScreenShotAct::DumpFrameBmp(const char* dir, const char* name, const Unk_ScreenShotBuffer* pBuffer,
                                 uint32_t srcX, uint32_t srcY, Unk_ScreenShotSize outSize)
{
    const Unk_ScreenShotBuffer& sourceBuffer = *pBuffer;
    sub_0ba31d0();   // result unused [V 0xbb7a9d]
    RECON_ASSERT(sub_0ba26e0(pBuffer), "sourceBuffer.Valid()", s_file, "DumpFrameBmp", 0x6f);
    RECON_ASSERT(outSize.m_w != 0, "outSize.m_w != 0", s_file, "DumpFrameBmp", 0x70);
    RECON_ASSERT(outSize.m_h != 0, "outSize.m_h != 0", s_file, "DumpFrameBmp", 0x71);
    RECON_ASSERT(srcX + outSize.m_w <= sourceBuffer.m_width, "srcX + outSize.m_w <= sourceBuffer.m_width",
                 s_file, "DumpFrameBmp", 0x72);
    RECON_ASSERT(srcY + outSize.m_h <= sourceBuffer.m_height, "srcY + outSize.m_h <= sourceBuffer.m_height",
                 s_file, "DumpFrameBmp", 0x73);
    RECON_ASSERT(sub_0ba26c0(sourceBuffer.m_format) == 4, "sourceBuffer.PixelByteSize() == 4", s_file,
                 "DumpFrameBmp", 0x74);

    if (!g_1524a70.field_28->sub_0a48690(dir) && g_1524a70.field_28->sub_0a485b0(dir) > 0)
    {
        sub_0c84610(6);
        sub_0c84a70("DumpFrame() - Failed to create folder %s\n", dir);
    }

    char path[264];
    sub_0ba3b80(path, dir, name, "bmp");
    const uint32_t stride = sourceBuffer.m_stride;
    (void)__builtin_ia32_rdtsc();   // unused timing read [V 0xbb7c93]
    int32_t fh;
    if (g_1524a70.field_28->sub_0a489b0(path, &fh, 0x241, 0) > 0)
    {
        sub_0c84610(6);
        sub_0c84a70("DumpFrame() - file '%s' can't be created\n", path);
        return;
    }

    Unk_BmpFileHeader fileHeader;
    fileHeader.m_type      = 0x4d42;
    fileHeader.m_size      = outSize.m_w * 4 * outSize.m_h + 0x36;
    fileHeader.m_reserved1 = 0;
    fileHeader.m_reserved2 = 0;
    fileHeader.m_offBits   = 0x36;
    g_1524a70.field_28->sub_0a48d30(fh, &fileHeader, sizeof(fileHeader), 0);

    const uint32_t stridePixels = stride >> 2;
    Unk_BmpInfoHeader infoHeader;
    infoHeader.m_size          = 0x28;
    infoHeader.m_width         = outSize.m_w;
    infoHeader.m_height        = outSize.m_h;
    infoHeader.m_planes        = 1;
    infoHeader.m_bitCount      = 0x20;
    infoHeader.m_compression   = 0;
    infoHeader.m_sizeImage     = 0;
    infoHeader.m_xPelsPerMeter = 10000;
    infoHeader.m_yPelsPerMeter = 10000;
    infoHeader.m_clrUsed       = 0;
    infoHeader.m_clrImportant  = 0;
    g_1524a70.field_28->sub_0a48d30(fh, &infoHeader, sizeof(infoHeader), 0);

    // One block: the output band (m_width * 30 pixels), then the copied source band.
    Unk_AllocContext context;
    context.field_00 = 8;
    uint32_t* const pOut = (uint32_t*)new (&context) uint8_t[(uint64_t)(uint32_t)(sourceBuffer.m_width * 60) * 4];
    uint32_t* const pBand = pOut + (uint32_t)(sourceBuffer.m_width * kBandRows);

    // Start of the row below the area; moves up one band per iteration.
    const uint32_t* pEnd = (const uint32_t*)sourceBuffer.m_pBuffer + (uint32_t)((srcY + outSize.m_h) * stridePixels);
    for (uint32_t rowsDone = 0; rowsDone < outSize.m_h; rowsDone += kBandRows)
    {
        memcpy(pBand, pEnd - (uint32_t)(stridePixels * kBandRows), (uint32_t)(stride * kBandRows));
        for (uint32_t k = 0; k < kBandRows / 2; ++k)
        {
            const uint32_t* pTop    = pBand + (uint64_t)k * stridePixels;
            const uint32_t* pBottom = pBand + (uint64_t)(kBandRows - 1 - k) * stridePixels;
            uint32_t* pOutTop    = pOut + (uint64_t)k * outSize.m_w;
            uint32_t* pOutBottom = pOut + (uint64_t)(kBandRows - 1 - k) * outSize.m_w;
            for (uint32_t x = 0; x < outSize.m_w; ++x)
            {
                const uint32_t top    = pTop[srcX + x];
                const uint32_t bottom = pBottom[srcX + x];
                pOutTop[x]    = ToBgra(bottom);
                pOutBottom[x] = ToBgra(top);
            }
        }
        g_1524a70.field_28->sub_0a48d30(fh, pOut, (uint64_t)(uint32_t)(outSize.m_w * kBandRows) * 4, 0);
        pEnd -= (uint64_t)stridePixels * kBandRows;
    }

    sub_0c7cfe0("", 0, "");
    Unk_AllocContext freeContext;
    freeContext.field_00 = 8;
    sub_0c7e290(&freeContext);
    if (pOut != NULL)
        sub_0c81070(pOut);
    g_1524a70.field_28->sub_0a48ab0(fh);
}

// @func 0x00bb80b0
// Hi-res stitch ('StitchHiResScreenShot()' [N message]): count tiles of half the display size
// (g_179f820 +0x08 / +0x0c, halved), side = (uint32_t)sqrtf(count) per row and column, read from
// "<base>hirez<N>.raw" and written as one 32-bit BMP of side * halfW by side * halfH pixels.
// For each row of tiles the side tile files are opened, then 30-row bands are read from every
// tile, converted to BGRA with opaque alpha into one band of the output and written.
// Kept as compiled: open and read results are never checked; only the band allocation is
// tested, and its failure returns without freeing the tile buffer; the BMP height is positive
// (bottom-up) while the tiles are written top row first; every band holds 30 rows even when
// halfH is not a multiple of 30.
void ScreenShotAct::sub_0bb80b0(int32_t count, bool flag)
{
    int32_t handles[count];   // one per tile of a row (VLA) [V 0xbb80cd]
    char path[256];
    if (flag) {
        sprintf(path, "%s/%s.bmp", m_pSnapshotPathName, m_20);
    } else {
        char stamp[256];
        sub_0ba1cd0(stamp);
        sprintf(m_pSnapshotPathName, "%s/screenshot", sub_0ba24e0());
        sprintf(m_20, "shot_%s.bmp", stamp);
        sprintf(path, "%s/%s", m_pSnapshotPathName, m_20);
    }

    const uint32_t side  = (uint32_t)sqrtf((float)count);
    const uint32_t halfW = g_179f820.field_08 >> 1;
    const uint32_t halfH = g_179f820.field_0c >> 1;
    const uint32_t outW  = side * halfW;
    Unk_AllocContext context;
    context.field_00 = 8;
    uint32_t* const pTile = (uint32_t*)sub_0c811e0((uint64_t)(uint32_t)(halfW * kBandRows) * 4, &context);
    Unk_AllocContext bandContext;
    bandContext.field_00 = 8;
    uint32_t* const pBand = (uint32_t*)sub_0c812c0((uint64_t)(uint32_t)(outW * kBandRows) * 4, &bandContext, 0x10);
    if (!pBand) {
        sub_0c84610(6);
        sub_0c84a70("StitchHiResScreenShot() - Failed to allocate temporary buffers\n");
        return;
    }

    if (g_181a770[0x470])
        sprintf(path, "%s.bmp", m_40);
    const uint32_t outH = side * halfH;
    int32_t fh;
    g_1524a70.field_28->sub_0a489b0(path, &fh, 0x241, 0);
    char tileBase[256];
    if (g_181a770[0x470])
        sprintf(tileBase, "%s/tmp/%s/hirez", m_58, m_60);
    else
        sprintf(tileBase, "%s/screenshot/tmp/hirez", sub_0ba24e0());

    Unk_BmpFileHeader fileHeader;
    fileHeader.m_type      = 0x4d42;
    fileHeader.m_size      = outH * outW * 4 + 0x36;
    fileHeader.m_reserved1 = 0;
    fileHeader.m_reserved2 = 0;
    fileHeader.m_offBits   = 0x36;
    g_1524a70.field_28->sub_0a48d30(fh, &fileHeader, sizeof(fileHeader), 0);

    Unk_BmpInfoHeader infoHeader;
    infoHeader.m_size          = 0x28;
    infoHeader.m_width         = outW;
    infoHeader.m_height        = outH;
    infoHeader.m_planes        = 1;
    infoHeader.m_bitCount      = 0x20;
    infoHeader.m_compression   = 0;
    infoHeader.m_sizeImage     = 0;
    infoHeader.m_xPelsPerMeter = 10000;
    infoHeader.m_yPelsPerMeter = 10000;
    infoHeader.m_clrUsed       = 0;
    infoHeader.m_clrImportant  = 0;
    g_1524a70.field_28->sub_0a48d30(fh, &infoHeader, sizeof(infoHeader), 0);

    for (uint32_t tileY = 0, first = 0; tileY < side; tileY++, first += side) {
        for (uint32_t k = 0; k < side; k++) {
            sprintf(path, "%s%d.raw", tileBase, first + k);
            g_1524a70.field_28->sub_0a489b0(path, &handles[k], 0, 0);
        }
        for (uint32_t y = 0; y < halfH; y += kBandRows) {
            for (uint32_t k = 0, col = 0; k < side; k++, col += halfW) {
                g_1524a70.field_28->sub_0a48c00(handles[k], pTile, (uint64_t)(uint32_t)(halfW * kBandRows) * 4,
                                                NULL, 0, 0);
                uint32_t* pDst = pBand + col;
                for (uint32_t row = 0, src = 0; row < kBandRows; row++, src += halfW) {
                    for (uint32_t x = 0; x < halfW; x++)
                        pDst[x] = ToBgra(pTile[src + x]);
                    pDst += outW;
                }
            }
            g_1524a70.field_28->sub_0a48d30(fh, pBand, (uint64_t)(uint32_t)(outW * kBandRows) * 4, 0);
        }
        for (uint32_t k = 0; k < side; k++)
            g_1524a70.field_28->sub_0a48ab0(handles[k]);
    }
    g_1524a70.field_28->sub_0a48ab0(fh);

    sub_0c7cfe0("", 0, "");
    Unk_AllocContext freeContext;
    freeContext.field_00 = 8;
    sub_0c7e290(&freeContext);
    if (pTile != NULL)
        sub_0c81070(pTile);
    sub_0c7cfe0("", 0, "");
    Unk_AllocContext freeContext2;
    freeContext2.field_00 = 8;
    sub_0c7e290(&freeContext2);
    if (pBand != NULL)
        sub_0c81070(pBand);
}

// @func 0x00bb8710
// 'ScreenShotAct::StitchStereo3dScreenShotBmp()' [N message].
void ScreenShotAct::sub_0bb8710(bool flag)
{
    (void)flag;
    sub_0c84610(6);
    sub_0c84a70("ScreenShotAct::StitchStereo3dScreenShotBmp(): Not implemented!\n");
}
