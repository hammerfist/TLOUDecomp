// Reconstruction of shared/src/ndlib/render/texture/tga-reader.cpp (TU 1346,
// 0xb9f6f0..0xba0a39, 5 functions) by render-1.  Path from the __FILE__ string of its asserts.
//
// Loads a .tga file into a 32-bit 2D texture: sub_0ba0320 reads the file (sub_0c1ed20),
// unpacks it with sub_0b9f8d0 ('UnpackTarga' in the asserts), optionally builds a box-filtered
// mip chain and creates the texture with CreateTextureMap2d.  sub_0ba0200 ('MipsBySize') is the
// out-of-line copy of the mip-count helper that sub_0ba0320 also inlines.
//
// Original behaviour kept:
//   * The RLE buffer is sized for the pixels only, but the header and id are copied to its
//     start and the pixels written after them, so it is overrun by 18 + id-length bytes.
//   * A raw RLE packet advances the source by its full length even when clamped to the row.
//   * 24-bit pixels get alpha 0.
//   * Every mip level is described with the level-0 row and image sizes.
//   * A failed unpack returns without freeing the file buffer.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/startup.h"   // Unk_AllocContext, PushAllocator, PopAllocator
#include "unk/render.h"

static const char s_file[] = "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/texture/tga-reader.cpp";

static const uint8_t kColorMapNone = 0;   // name from assert text

// @func 0x00b9f6f0 sym=_ZL11sub_0b9f6f0PcmPKcz
// @func 0x00b9f7b0 sym=_ZL11sub_0b9f7b0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0b9f6f0, sub_0b9f7b0)

// @func 0x00b9f8d0
// 'UnpackTarga': uncompressed or RLE, RGB (24/32-bit) or 8-bit grey, to 32-bit pixels
// (A<<24 | B<<16 | G<<8 | R from the file's B, G, R, A bytes; grey replicated to all four).
// Rows are flipped unless the descriptor's top-left bit (0x20) is set.
bool sub_0b9f8d0(uint32_t** ppPixels, uint32_t* pWidth, uint32_t* pHeight, const Unk_TgaReadHeader* header)
{
    const uint8_t type = header->field_02;
    RECON_ASSERTF(header->m_colorMapType == kColorMapNone, "header->m_colorMapType == kColorMapNone", s_file,
                  "UnpackTarga", 0x89, "palettised targa images are not yet supported");
    const bool isRGB = (type | 8) == 10;
    const bool isGreyscale = (type | 8) == 11;
    RECON_ASSERTF(isRGB || isGreyscale, "isRGB || isGreyscale", s_file, "UnpackTarga", 0x8a,
                  "non-rgb or non-grey targa images are not yet supported");
    const uint8_t descriptor = header->field_11;
    uint64_t width = header->field_0c;
    const uint16_t height = header->field_0e;
    const bool isRLE = (type | 1) == 11;
    RECON_ASSERTF(isGreyscale || header->m_bits == 24 || header->m_bits == 32, "header->m_bits == 24", s_file,
                  "UnpackTarga", 0x95, "only 24 and 32-bit and grey targas are currently supported");

    const uint8_t bits = header->m_bits;
    const uint64_t numPixels = (uint64_t)height * width;
    uint8_t* decoded = NULL;
    const uint8_t* base = (const uint8_t*)header;
    if (isRLE) {
        uint32_t size = ((uint32_t)numPixels * bits) >> 3;
        decoded = new uint8_t[size >= 4 ? size : 4];
        const uint64_t idLength = header->field_00;
        memcpy(decoded, header, idLength + 18);
        const uint64_t bpp = (bits == 32) ? 4 : ((bits == 24) ? 3 : 1);
        const uint8_t* src = (const uint8_t*)header + idLength + 18;
        for (uint32_t row = 0; row < height; row++) {
            uint8_t* dst = decoded + idLength + 18 + row * (bpp * width);
            for (uint32_t x = 0; x < width;) {
                const uint8_t c = *src++;
                const uint64_t packet = (c & 0x7f) + 1;
                uint64_t count = width - x;
                if (count >= packet)
                    count = packet;
                if (c & 0x80) {
                    if (bpp == 1) {
                        memset(dst, *src, count);
                    } else if (bpp == 4) {
                        const uint32_t pixel = *(const uint32_t*)src;
                        for (uint64_t i = 0; i < count; i++)
                            ((uint32_t*)dst)[i] = pixel;
                    } else if (bpp == 2) {
                        const uint16_t pixel = *(const uint16_t*)src;
                        for (uint64_t i = 0; i < count; i++)
                            ((uint16_t*)dst)[i] = pixel;
                    } else if (bpp == 3) {
                        const uint16_t lo = *(const uint16_t*)src;
                        const uint8_t hi = src[2];
                        for (uint64_t i = 0; i < count; i++) {
                            *(uint16_t*)(dst + i * 3) = lo;
                            dst[i * 3 + 2] = hi;
                        }
                    } else {
                        for (uint64_t i = 0; i < count; i++)
                            for (uint64_t b = 0; b < bpp; b++)
                                dst[i * bpp + b] = src[b];
                    }
                    src += bpp;
                } else {
                    memcpy(dst, src, count * bpp);
                    src += packet * bpp;   // original: full packet, even when count was clamped
                }
                x += (uint32_t)count;
                dst += count * bpp;
            }
        }
        base = decoded;
    }

    uint32_t* out = (uint32_t*)new uint8_t[numPixels * 4];
    if (height) {
        const bool topLeft = (descriptor & 0x20) != 0;
        const uint32_t rowBytes = (bits * (uint32_t)width) >> 3;
        const uint8_t* pixels = base + header->field_00 + 18;
        uint32_t* dst = out;
        if (isGreyscale) {
            for (uint32_t y = 0; y < height; y++) {
                const uint32_t srcRow = topLeft ? y : (uint32_t)(height - 1) - y;
                const uint8_t* src = pixels + srcRow * rowBytes;
                for (uint32_t x = 0; x < (uint32_t)width; x++) {
                    const uint32_t g = src[x];
                    dst[x] = (g << 16) | g | (g << 24) | (g << 8);
                }
                dst += width;
            }
        } else {
            const uint32_t bpp = bits >> 3;
            for (uint32_t y = 0; y < height; y++) {
                const uint32_t srcRow = topLeft ? y : (uint32_t)(height - 1) - y;
                const uint8_t* src = pixels + srcRow * rowBytes;
                if (bpp == 4) {
                    for (uint32_t x = 0; x < (uint32_t)width; x++, src += bpp)
                        dst[x] = (src[3] << 24) | (src[0] << 16) | (src[1] << 8) | src[2];
                } else {
                    for (uint32_t x = 0; x < (uint32_t)width; x++, src += bpp)
                        dst[x] = (src[0] << 16) | (src[1] << 8) | src[2];
                }
                dst += width;
            }
        }
    }
    if (decoded)
        delete[] decoded;
    *ppPixels = out;
    *pWidth = (uint32_t)width;
    *pHeight = height;
    return true;
}

// Mip count of a power-of-two size (log2 + 1); asserts and gives 0 otherwise.
static inline uint32_t MipsBySize(int32_t size)
{
    switch (size) {
    case 1:    return 1;
    case 2:    return 2;
    case 4:    return 3;
    case 8:    return 4;
    case 0x10: return 5;
    case 0x20: return 6;
    case 0x40: return 7;
    case 0x80: return 8;
    case 0x100: return 9;
    case 0x200: return 10;
    case 0x400: return 11;
    case 0x800: return 12;
    case 0x1000: return 13;
    case 0x2000: return 14;
    default:
        RECON_ASSERT(false, "0", s_file, "MipsBySize", 0xfc);
        return 0;
    }
}

// @func 0x00ba0200
uint32_t sub_0ba0200(int32_t size)
{
    return MipsBySize(size);
}

// @func 0x00ba0320
// Returns the texture (0 when the file cannot be read); *pFileSize = the file's size.
uint64_t sub_0ba0320(void* pDevice, const char* path, bool mips, uint32_t* pFileSize)
{
    Unk_AllocContext context;
    context.field_00 = 0x2e;
    PushAllocator(&context, "", 0, "");
    uint64_t texture = 0;
    Unk_FileData file;
    file.m_00 = NULL;
    file.m_08 = 0;
    if (sub_0c1ed20(&file, path)) {
        *pFileSize = (uint32_t)file.m_08;
        uint32_t* pixels = NULL;
        uint32_t width;
        uint32_t height;
        if (sub_0b9f8d0(&pixels, &width, &height, (const Unk_TgaReadHeader*)file.m_00)) {
            sub_0c1ecf0(&file);
            uint32_t numMips = 1;
            if (mips) {
                uint32_t mipsW = MipsBySize((int32_t)width);
                numMips = MipsBySize((int32_t)height);
                if (mipsW < numMips)
                    numMips = mipsW;
            }

            uint32_t** levels = new uint32_t*[numMips];
            uint32_t levelW = width;
            uint32_t levelH = height;
            for (uint64_t i = 0; i < numMips; i++) {
                if (i == 0) {
                    levels[0] = pixels;
                    continue;
                }
                const uint32_t* src = levels[i - 1];
                const uint32_t srcW = levelW;
                levelW >>= 1;
                levelH >>= 1;
                uint32_t* dst = new uint32_t[levelW * levelH];
                levels[i] = dst;
                uint32_t out = 0;
                uint32_t srcIndex = 0;
                for (uint32_t y = 0; y < levelH; y++) {
                    uint32_t s = srcIndex;
                    for (uint32_t x = 0; x < levelW; x++, s += 2) {
                        const uint32_t p0 = src[s];
                        const uint32_t p1 = src[s + 1];
                        const uint32_t p2 = src[srcW + s];
                        const uint32_t p3 = src[srcW + s + 1];
                        const uint32_t a = ((p0 >> 24) + (p1 >> 24) + (p2 >> 24) + (p3 >> 24)) >> 2;
                        const uint32_t r = (((p0 >> 16) & 0xff) + ((p1 >> 16) & 0xff) + ((p2 >> 16) & 0xff) +
                                            ((p3 >> 16) & 0xff)) >> 2;
                        const uint32_t g = (((p0 >> 8) & 0xff) + ((p1 >> 8) & 0xff) + ((p2 >> 8) & 0xff) +
                                            ((p3 >> 8) & 0xff)) >> 2;
                        const uint32_t b = ((p0 & 0xff) + (p1 & 0xff) + (p2 & 0xff) + (p3 & 0xff)) >> 2;
                        dst[out++] = (a << 24) | (r << 16) | (g << 8) | b;
                    }
                    srcIndex += srcW * 2;
                }
            }

            Unk_TextureInitData data[numMips];
            for (uint32_t i = 0; i < numMips; i++) {
                data[i].m_data = NULL;
                data[i].m_08 = 0;
            }
            for (uint32_t i = 0; i < numMips; i++) {
                data[i].m_data = levels[i];
                // Two 32-bit words: row bytes, image bytes (original: level-0 sizes for every level).
                data[i].m_08 = (uint32_t)(width * 4) | ((uint64_t)(uint32_t)(height * (width * 4)) << 32);
            }
            Unk_TextureDesc2d desc;
            desc.m_00 = (uint16_t)width;
            desc.m_02 = (uint16_t)height;
            desc.m_04 = numMips ? (uint8_t)numMips : 1;   // mip count, 1 when none is given
            desc.m_05 = 1;
            desc.m_06 = 0x1c;
            desc.m_07 = 0;
            desc.m_08 = 0x10001;
            desc.m_0c = 8;
            uint32_t texMem = 0xe;   // passed by reference [V]
            texture = (uint64_t)CreateTextureMap2d(pDevice, &texMem, &desc, data, NULL);
            sub_0b2dbb0(&texture, path);
            for (uint32_t i = 0; i < numMips; i++)
                delete[] levels[i];
            delete[] levels;
        }
    }
    PopAllocator();
    return texture;
}
