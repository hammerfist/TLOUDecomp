// Reconstruction of TU 1297 (0xb04150..0xb043aa, 5 functions; 5 reconstructed here) by render-1.
// No source-path string; the TU sits between ndlib/render/interface/texture-mgr-base.cpp (TU 1295)
// and ndlib/render/interface/texture-mgr.cpp (TU 1298), and carries the ndlib per-TU helper pair.
// Module ndlib/render/interface (neighbour interpolation).
//
// Content: the Unk_LoadedTexture slot helpers (unk/render.h) used by texture-mgr-base.cpp:
// construct, release a slot's objects, and drop an unregistered texture's reference.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/ndlib-io.h"   // g_1820740
#include "unk/render.h"

// @func 0x00b04150 sym=_ZL11sub_0b04150PcmPKcz
// @func 0x00b04210 sym=_ZL11sub_0b04210PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0b04150, sub_0b04210)

// @func 0x00b04330
// Constructor: clears everything except m_20 and the bytes from +0x48 on that are not m_loaded or
// +0x50..+0x60 [V 0xb04334..0xb04345].
void sub_0b04330(Unk_LoadedTexture* pTexture)
{
    pTexture->m_texture = NULL;
    pTexture->m_volume = NULL;
    pTexture->m_view = NULL;
    pTexture->m_fileName = NULL;
    memset(&pTexture->m_28, 0, 0x20);   // +0x28..+0x48: m_28, m_30, m_34, m_38, m_uid, +0x40 word, pad
    pTexture->m_loaded = false;
    memset(pTexture->pad_49 + 7, 0, 0x10);   // +0x50..+0x60: +0x50, m_58, m_5c
}

// @func 0x00b04350
// Drop a reference held on a texture that is neither registered in the uid table nor has a uid.
void sub_0b04350(Unk_LoadedTexture* pTexture)
{
    if (pTexture->m_inTable || pTexture->m_uid != 0)
        return;
    sub_0b00c80(g_1820740, pTexture);
}

// @func 0x00b04370
// Release the view (after detaching its index), the 2D texture and the volume texture.
void sub_0b04370(Unk_LoadedTexture* pTexture)
{
    sub_0b43d20(&pTexture->m_view, -1);
    sub_0b41620(&pTexture->m_view);
    sub_0b3fbf0(&pTexture->m_texture);
    sub_0b3fbf0(&pTexture->m_volume);
}
