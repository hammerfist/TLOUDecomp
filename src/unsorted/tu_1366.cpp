// Reconstruction of TU 1366 (0xbb7490..0xbb787d, 5 functions): a value-noise image.
// Reconstruction by render-46.
//
// Path UNRESOLVED.  The TU has no path string.  Its neighbours are TU 1365 (no path) and TU 1367
// (ndlib/render/util/screen-shot-bmp.cpp).  db/curated/tu_modules.csv gives ndlib/render/util
// (neighbour interpolation).  The file name stays tu_1366.cpp (src/unsorted/AGENTS.md).
//
// What the code does [V]: TU 1364 (sub_0bb65a0) builds an Unk_T1366NoiseImage on the stack, fills it
// with sub_0bb76b0, uploads m_pData as a texture and frees it with sub_0bb7670.  The image object
// is passed to sub_0c72650 (TU 1493, octave value noise) as the noise object: its +0x00 m_size is
// the wrap period that sub_0c72650 reads.
//
// The first two functions are the per-TU ndlib helper pair (code hashes 067a7c8b... and
// 0f68aaf4..., src/include/unk/nd-tu-statics.h).
#include <stddef.h>
#include <stdint.h>

#include "unk/corelib-memory.h"   // operator new[](size_t, uint32_t align) = sub_0c810b0
#include "unk/render.h"           // Unk_T1366NoiseImage (render-46 section)
#include "unk/nd-tu-statics.h"

// TU 1493 (src/unsorted/tu_1493.cpp); the object type is defined there.
struct Unk_ValueNoise2D;
float sub_0c72650(const Unk_ValueNoise2D* self, float x, float y, float persistence, unsigned int octaves);

// @func 0x00bb7490 sym=_ZL11sub_0bb7490PcmPKcz
// @func 0x00bb7550 sym=_ZL11sub_0bb7550PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0bb7490, sub_0bb7550)

// @func 0x00bb7670
void sub_0bb7670(Unk_T1366NoiseImage* pImage)
{
    if (pImage->m_pData != NULL) {
        delete[] pImage->m_pData;
        pImage->m_pData = NULL;
    }
}

// @func 0x00bb76a0
uint32_t* sub_0bb76a0(Unk_T1366NoiseImage* pImage)
{
    return pImage->m_pData;
}

// Q14: converted straight to a byte (cvttss2si + movzx in the original, zero-extended before each shift).
static inline uint8_t Ni_Byte(float n)
{
    return (uint8_t)((0.5f * n + 0.5f) * 255.0f);
}

// @func 0x00bb76b0
// size 0 keeps the current m_size.  Allocates m_size * m_size texels (4 bytes each, 128-byte
// aligned; the 32-bit product is not overflow checked).  Each texel packs four samples taken at
// x, x+1, x+2, x+3 (byte 0 .. byte 3), mapped from [-1, 1] to [0, 255].
// NOTE (original behaviour): x steps by 4 per texel, so each row writes m_size / 4 texels and rows
// follow each other at that pitch; only a quarter of the allocation is written.  TU 1364 uploads
// the buffer as m_size x m_size texels with a pitch of m_size * 4 bytes.
void sub_0bb76b0(Unk_T1366NoiseImage* pImage, uint32_t size, uint32_t octaves, float persistence)
{
    if (size != 0)
        pImage->m_size = size;
    const uint32_t n = pImage->m_size;
    uint32_t* p = (uint32_t*)operator new[]((size_t)(n * n) * 4, 0x80u);
    pImage->m_pData = p;
    const Unk_ValueNoise2D* noise = (const Unk_ValueNoise2D*)pImage;
    for (uint32_t y = 0; y < pImage->m_size; y++) {
        for (uint32_t x = 0; x < pImage->m_size; x += 4) {
            const float n0 = sub_0c72650(noise, (float)x, (float)y, persistence, octaves);
            const float n1 = sub_0c72650(noise, (float)(x + 1), (float)y, persistence, octaves);
            const float n2 = sub_0c72650(noise, (float)(x + 2), (float)y, persistence, octaves);
            const float n3 = sub_0c72650(noise, (float)(x + 3), (float)y, persistence, octaves);
            // Q14: bytes combined from byte 0 upwards, the original's order.
            *p++ = (uint32_t)Ni_Byte(n0) | ((uint32_t)Ni_Byte(n1) << 8) | ((uint32_t)Ni_Byte(n2) << 16) |
                   ((uint32_t)Ni_Byte(n3) << 24);
        }
    }
}
