// Reconstruction of TU 1364 (0xbb63b0..0xbb6690, 5 functions): a value-noise texture.
// Reconstruction by render-46.
//
// Path UNRESOLVED.  The TU has no path string.  Its neighbours are TU 1363 and TU 1365, which
// have no path; ndlib/render/util/screen-shot-bmp.cpp is TU 1367.  db/curated/tu_modules.csv gives
// ndlib/render/util (neighbour interpolation).  The file name stays tu_1364.cpp
// (src/unsorted/AGENTS.md).
//
// What the code does [V]: render-mgr.cpp creates the texture in g_1a7c1f8 with
// sub_0bb65a0(g_1a7c1f8, pDevice, 0x40, 4, 0.25f) (0xa86c60) and releases it with sub_0bb6670
// (0xa86ef0).  The object holds a texture and its view (format 0x3d).  The texels come from the
// noise image of TU 1366.
//
// The first two functions are the per-TU ndlib helper pair (code hashes 067a7c8b... and
// 0f68aaf4..., src/include/unk/nd-tu-statics.h).
#include <stddef.h>
#include <stdint.h>

#include "unk/render.h"   // CreateTextureMap2d, sub_0b406c0, sub_0b3fbf0, sub_0b41620, TU 1366 decls
#include "unk/nd-tu-statics.h"

// @func 0x00bb63b0 sym=_ZL11sub_0bb63b0PcmPKcz
// @func 0x00bb6470 sym=_ZL11sub_0bb6470PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0bb63b0, sub_0bb6470)

// File-local view of the 16-byte object (g_1a7c1f8).
struct Unk_T1364NoiseTexture
{
    void* m_texture;   // +0x00 CreateTextureMap2d
    void* m_view;      // +0x08 sub_0b406c0
};

// @func 0x00bb6590
// No callers [V]: the object's constructor, out of line.
void sub_0bb6590(uint8_t* p)
{
    Unk_T1364NoiseTexture* t = (Unk_T1364NoiseTexture*)p;
    t->m_texture = NULL;
    t->m_view = NULL;
}

// @func 0x00bb65a0
// size x size texture of format 0x3d, memory type 0xd, row pitch size * 4; a, b = noise octaves and
// persistence (sub_0bb76b0).
void sub_0bb65a0(uint8_t* p, Unk_GfxDevice* pDevice, uint32_t a, uint32_t b, float f)
{
    Unk_T1364NoiseTexture* t = (Unk_T1364NoiseTexture*)p;
    Unk_T1366NoiseImage image;
    image.m_size = a;
    image.m_pData = NULL;
    sub_0bb76b0(&image, a, b, f);

    Unk_TextureInitData init;
    init.m_data = sub_0bb76a0(&image);
    init.m_08 = a * 4;

    Unk_TextureDesc2d desc;
    desc.m_00 = (uint16_t)a;
    desc.m_02 = (uint16_t)a;
    desc.m_04 = 1;
    desc.m_05 = 1;
    desc.m_06 = 0x3d;
    desc.m_07 = 0;
    desc.m_08 = 0x10001;
    desc.m_0c = 8;

    const uint32_t memType = 0xd;
    t->m_texture = CreateTextureMap2d(pDevice, &memType, &desc, &init, NULL);
    t->m_view = sub_0b406c0(pDevice, t->m_texture, 0x3d);
    sub_0bb7670(&image);
}

// @func 0x00bb6670
void sub_0bb6670(uint8_t* p)
{
    Unk_T1364NoiseTexture* t = (Unk_T1364NoiseTexture*)p;
    sub_0b3fbf0(&t->m_texture);
    sub_0b41620(&t->m_view);
}
