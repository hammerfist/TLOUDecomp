// Reconstruction of TU 1308 (0xb22a40..0xb22cd0, 5 functions, all here) by render-43.
// No source-path string (no strings besides those of the per-TU helpers); it sits between
// ndlib/render/lighting/probetree-weight-control.cpp (TU 1307) and
// ndlib/render/lighting/lightenv-mgr.cpp (TU 1309), so it is an ndlib/render/lighting TU of
// unknown name.
//
// The TU owns g_1961b80 (0x10 bytes: a 32 x 32 texture made from the initial data g_15262d0 and
// its view; class name UNRESOLVED).  ssr.cpp binds the view (+0x08) [V 0xb12340].  The texture
// contents (8 bytes per texel, format argument 0x10) are original data and are not reproduced.
#include <stddef.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/render.h"
#include "unk/ndlib-fx.h"         // g_1961b80

// @func 0x00b22a40 sym=_ZL11sub_0b22a40PcmPKcz
// @func 0x00b22b00 sym=_ZL11sub_0b22b00PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0b22a40, sub_0b22b00)

// The object g_1961b80 (declared U8[] in unk/ndlib-fx.h).  File-local layout.
struct Unk_1961b80   // file-local
{
    void* m_texture;   // +0x00
    void* m_view;      // +0x08
};

// Storage.  INFERRED: storage form; size from the constructor's single 16-byte clear.
__attribute__((aligned(16))) uint8_t g_1961b80[sizeof(Unk_1961b80)];

// @func 0x00b22c20
// Constructor (clears both pointers).  No direct callers and no static initialiser in the TU.
void sub_0b22c20(uint8_t* p)
{
    Unk_1961b80* o = (Unk_1961b80*)p;
    o->m_texture = NULL;
    o->m_view = NULL;
}

// @func 0x00b22c30
// Creates the 32 x 32 texture (memory type 0xd, row pitch 0x100) from g_15262d0 and its view.
// Caller sub_0a86c60.
void sub_0b22c30(uint8_t* p, Unk_GfxDevice* pDevice)
{
    Unk_1961b80* o = (Unk_1961b80*)p;
    uint32_t memType = 0xd;
    Unk_TextureDesc2d desc;
    desc.m_00 = 0x20;
    desc.m_02 = 0x20;
    desc.m_04 = 1;
    desc.m_05 = 1;
    desc.m_06 = 0x10;
    desc.m_07 = 0;
    desc.m_08 = 0x10001;
    desc.m_0c = 8;
    Unk_TextureInitData init;
    init.m_data = g_15262d0;
    init.m_08 = 0x100;
    o->m_texture = CreateTextureMap2d(pDevice, &memType, &desc, &init, NULL);
    o->m_view = sub_0b406c0(pDevice, o->m_texture, 0x10);
}

// @func 0x00b22cb0
// Releases the texture and the view.  Caller sub_0a86ef0.
void sub_0b22cb0(uint8_t* p)
{
    Unk_1961b80* o = (Unk_1961b80*)p;
    sub_0b3fbf0(&o->m_texture);
    sub_0b41620(&o->m_view);
}
