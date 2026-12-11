// tu_0608.cpp
//
// TU 608 (0x614850..0x615d31, 11 functions; 9 reconstructed here).  Reconstruction by render-50.
// No source-path string; db/curated/tu_modules.csv places it in game/render/gui by neighbour
// interpolation (directly after hud.cpp, TU 606, and TU 607).
//
// One HUD element, Unk_Hud14c7ac8 (unk/game-hud.h), driven by a DC record looked up by the script
// symbol passed to its constructor; and the four empty base slots of Unk_NdHudElement
// (+0x20..+0x38), which nd-hud.cpp's vtable vt_14f0778 points to here.  Names are placeholders;
// roles INFERRED.
//
// Not reconstructed (claims released):
//   0x614b40 (966 bytes)  slot +0x10 update;
//   0x614f30 (3503 bytes) slot +0x18 draw.
//   Both read DC record fields beyond the few laid out below (Unk_Tu608Def).
#include <stddef.h>
#include <stdint.h>

#include "unk/game-hud.h"       // Unk_Hud14c7ac8, Unk_HudFrameTex
#include "unk/render.h"         // Unk_NdHudElement, sub_0af54e0
#include "unk/state-script.h"   // Unk_ScriptPointer, Unk_ScriptPointerGet, sub_002e8f0
#include "unk/ndlib-io.h"       // sub_00fad40

// FILE-LOCAL INFERRED view: only this TU reads the DC record (fields seen in 0x614850 / 0x614a50).
struct Unk_Tu608Frame                   // 0x10 bytes
{
    uint32_t m_a;                       // +0x00 material id (0 = none)
    uint32_t m_b;                       // +0x04 material id (0 = none)
    uint64_t m_08;                      // +0x08
};
struct Unk_Tu608Def
{
    void*                 m_00;         // +0x00
    void*                 m_08;         // +0x08
    uint8_t               pad_10[4];
    float                 m_14;         // +0x14 period (m_70 = 1 / m_14)
    int32_t               m_count;      // +0x18 frames (at least one is allocated)
    uint8_t               pad_1c[4];
    const Unk_Tu608Frame* m_frames;     // +0x20
    uint8_t               pad_28[0xb4];
    bool                  m_dc;         // +0xdc false: the element bit is set to 1
};

// @func 0x00614850
// The script pointer is set up in a temporary and copied; the record lookup after it is the inlined
// accessor, the later ones are calls of 0xfad40.  Note m_0c = 0 here (other elements write 1).  [V]
Unk_Hud14c7ac8::Unk_Hud14c7ac8(uint32_t symbolId)
{
    m_08 = 0xffffffffu;
    m_10 = 0;
    m_14 = 0;
    m_1c = 0;
    m_30.m[0] = 1.0f;
    m_30.m[1] = 1.0f;
    m_30.m[2] = 1.0f;
    m_30.m[3] = 1.0f;
    m_40 = symbolId;
    m_48.m_ptr = NULL;
    m_48.m_loadCount = -1;
    m_48.m_id = 0;
    m_48.m_pInfo = NULL;
    *(uint64_t*)&m_68[0] = 0;
    m_70 = 0.0f;
    *(uint32_t*)pad_74 = 0;
    m_78 = 0;
    m_80 = 1.0f;
    m_84 = 1.0f;
    m_88 = 0.0f;
    m_8c = 1.0f;
    m_0c = 0;
    for (int i = 0; i < 0x10; ++i)
        m_90[i] = 0;

    Unk_ScriptPointer ptr;
    ptr.m_ptr = NULL;
    ptr.m_loadCount = -1;
    ptr.m_id = symbolId;
    ptr.m_pInfo = NULL;
    sub_002e8f0(&ptr);
    m_48 = ptr;

    if (Unk_ScriptPointerGet(&m_48) != NULL)
    {
        Field20() = ((Unk_Tu608Def*)sub_00fad40(&m_48))->m_00;
        Field28() = ((Unk_Tu608Def*)sub_00fad40(&m_48))->m_08;
        float rate = 0.0f;
        if (((Unk_Tu608Def*)sub_00fad40(&m_48))->m_14 > 0.001f)
            rate = 1.0f / ((Unk_Tu608Def*)sub_00fad40(&m_48))->m_14;
        m_70 = rate;
        const int32_t count = ((Unk_Tu608Def*)sub_00fad40(&m_48))->m_count;
        m_60 = new Unk_HudFrameTex[count > 0 ? count : 1];
        vf_48();
    }
    if (!((Unk_Tu608Def*)sub_00fad40(&m_48))->m_dc)
        m_08 = 1;
}

// @func 0x00614a50
// Slot +0x48: resolves both materials of every frame and copies the frame's +0x08.  [V]
void Unk_Hud14c7ac8::vf_48()
{
    const int32_t count = ((Unk_Tu608Def*)sub_00fad40(&m_48))->m_count;
    const int64_t n = count > 0 ? count : 1;
    for (int64_t i = 0; i < n; ++i)
    {
        if (((Unk_Tu608Def*)sub_00fad40(&m_48))->m_frames[i].m_a != 0)
            m_60[i].m_a = sub_0af54e0(((Unk_Tu608Def*)sub_00fad40(&m_48))->m_frames[i].m_a, 0);
        if (((Unk_Tu608Def*)sub_00fad40(&m_48))->m_frames[i].m_b != 0)
            m_60[i].m_b = sub_0af54e0(((Unk_Tu608Def*)sub_00fad40(&m_48))->m_frames[i].m_b, 0);
        m_60[i].m_18 = ((Unk_Tu608Def*)sub_00fad40(&m_48))->m_frames[i].m_08;
    }
}

// @func 0x00614f10
bool Unk_Hud14c7ac8::vf_40()
{
    return m_88 > 0.0f;
}

// @func 0x00615cf0 sym=_ZN14Unk_Hud14c7ac8D0Ev
// @func 0x00615ce0 sym=_ZN14Unk_Hud14c7ac8D2Ev
// m_60 is not freed: the destructor is empty [V].
Unk_Hud14c7ac8::~Unk_Hud14c7ac8()
{
}

// @func 0x00615d00
void Unk_NdHudElement::vf_20(void* p)
{
}

// @func 0x00615d10
void Unk_NdHudElement::vf_28(void* p)
{
}

// @func 0x00615d20
void Unk_NdHudElement::vf_30(void* p)
{
}

// @func 0x00615d30
void Unk_NdHudElement::vf_38()
{
}
