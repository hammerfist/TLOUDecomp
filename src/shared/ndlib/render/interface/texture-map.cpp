// texture-map.cpp
//
// TU 1291 (0xafa620..0xafa99c, 6 functions).  Reconstruction by claude-opus.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/interface/texture-map.cpp
//
// A small texture wrapper: created from a resource (sub_0afa800), from raw RGBA8 pixels
// (CreateFromRGBA8 [N]; 'format == ndgi::kRgba8unorm' [N]) or from one of the
// preallocated 128x128 textures in g_17a1290; released through the graphics device with
// the current frame number.  The class name is a placeholder.
#include "unk/nd-tu-statics.h"
#include "unk/assert.h"    // RECON_ASSERT
#include "unk/startup.h"   // Unk_AllocContext

#include <stdint.h>

typedef uint32_t U32;

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/interface/texture-map.cpp";

namespace ndgi { enum { kRgba8unorm = 0x1c }; }   // [N] value from the assert

class Unk_TextureMap;
void* sub_0b3a610();   // graphics device
bool  sub_0b01ff0(void* pDevice, Unk_TextureMap* pTex, const Unk_AllocContext* pCtx, const void* pSrc,
                  U32* pFormat, U32* pWidth, U32* pHeight, void** pView, void* pUnused);
bool  sub_0b01920(void* pDevice, Unk_TextureMap* pTex, const Unk_AllocContext* pCtx, const void* pPixels,
                  U32 width, U32 height, U32 depth, U32 format);
U32*  sub_09b1f00();   // current frame counter
void  sub_0b41620(Unk_TextureMap* pTex);
void  sub_0b01070(void* pMgr, void* pView, U32 frame);

struct Unk_PresetTexture
{
    uint8_t pad_00[8];
    void*   m_pTexture;   // +0x08
    uint8_t pad_10[0x48];
};
extern Unk_PresetTexture g_17a1290[];
extern uint8_t           g_1820740[];

class Unk_TextureMap
{
public:
    void Create(const void* pSrc);
    void CreateFromRGBA8(U32 width, U32 height, U32 depth, U32 format, const void* pPixels);
    bool CreateFromPreset(U32 index);
    void Release();

    void* m_pTexture;   // +0x00 [V]
    void* m_pView;      // +0x08 [V]
    bool  m_valid;      // +0x10 [V]
    U32   m_width;      // +0x14 [V]
    U32   m_height;     // +0x18 [V]
    U32   m_format;     // +0x1c [V]
};

// @func 0x00afa620 sym=_ZL11sub_0afa620PcmPKcz
// @func 0x00afa6e0 sym=_ZL11sub_0afa6e0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0afa620, sub_0afa6e0)

// @func 0x00afa800
// INFERRED: create from a texture resource (memory context 0xe).
void Unk_TextureMap::Create(const void* pSrc)
{
    void* pDevice = sub_0b3a610();
    Unk_AllocContext ctx;
    ctx.field_00 = 0xe;
    if (sub_0b01ff0(pDevice, this, &ctx, pSrc, &m_format, &m_width, &m_height, &m_pView, NULL))
        m_valid = true;
}

// @func 0x00afa870
void Unk_TextureMap::CreateFromRGBA8(U32 width, U32 height, U32 depth, U32 format,
                                     const void* pPixels)
{
    RECON_ASSERT(format == ndgi::kRgba8unorm, "format == ndgi::kRgba8unorm", s_file,
                 "CreateFromRGBA8", 0x13);
    void* pDevice = sub_0b3a610();
    Unk_AllocContext ctx;
    ctx.field_00 = 0xe;
    if (sub_0b01920(pDevice, this, &ctx, pPixels, width, height, depth, format)) {
        m_format = format;
        m_width = width;
        m_height = height;
        m_valid = true;
    }
}

// @func 0x00afa930
// INFERRED: use preallocated 128x128 texture `index`.
bool Unk_TextureMap::CreateFromPreset(U32 index)
{
    m_pTexture = g_17a1290[index].m_pTexture;
    m_width = 0x80;
    m_height = 0x80;
    m_valid = true;
    return true;
}

// @func 0x00afa960
void Unk_TextureMap::Release()
{
    if (!m_valid)
        return;
    const U32 frame = *sub_09b1f00();
    sub_0b41620(this);
    sub_0b01070(g_1820740, m_pView, frame);
    m_valid = false;
}
