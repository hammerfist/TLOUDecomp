// Reconstruction of TU 614 (0x61cc80..0x61cea8, 10 functions).  Reconstruction by o55-gunk-5.
// No source-path string (no asserts); the TU sits between the game render/gui TUs (hud.cpp TU
// 606, hud-super-soaker.cpp TU 609) and the other path-less HUD TUs 610-613, and its only callers
// are hud.cpp and render/fullscreen-effects.cpp (TU 604), so it is game render/gui code of
// unknown name.
//
// Contents:
//   * Unk_14c7ce0, a fixed list of 32 listeners (Unk_14c7948) with three broadcast slots, and
//     its function-local static instance getter sub_061cda0;
//   * Unk_14c7c88, a HUD element (Unk_NdHudElement subclass) whose Draw only broadcasts
//     vf_10(0) to the listeners.
// Class names are placeholders (vtable addresses); roles INFERRED.  Declarations in unk/render.h.
#include <stdint.h>

#include "unk/render.h"    // Unk_NdHudElement, Unk_14c7948, Unk_14c7ce0, Unk_14c7c88
#include "unk/startup.h"   // g_1524a70

// Object behind g_1524a70 +0x08: only slot +0x00 (returns bool) is called.  Same declaration
// as the file-local one in shared/ndlib/nd-frame-state.cpp (identical definition, ODR-safe);
// proposal: move it to unk/startup.h.
class Unk_1524a70_08
{
public:
    virtual bool vf_00();
};

// @func 0x0061cc80
void Unk_14c7ce0::vf_00(Unk_14c7948* p)
{
    m_items[m_count] = p;
    m_count++;
}

// @func 0x0061cc90
void Unk_14c7ce0::vf_08(int32_t a)
{
    for (uint64_t i = 0; i < m_count; i++)
        m_items[i]->vf_00(a);
}

// @func 0x0061cce0
void Unk_14c7ce0::vf_10(int32_t a)
{
    Unk_1524a70_08* p = *(Unk_1524a70_08**)g_1524a70.pad_08;
    if (!p->vf_00()) {
        for (uint64_t i = 0; i < m_count; i++)
            m_items[i]->vf_08(a);
    }
}

// @func 0x0061cd40
void Unk_14c7ce0::vf_18(int32_t a)
{
    Unk_1524a70_08* p = *(Unk_1524a70_08**)g_1524a70.pad_08;
    if (!p->vf_00()) {
        for (uint64_t i = 0; i < m_count; i++)
            m_items[i]->vf_10(a);
    }
}

// @func 0x0061cda0
Unk_14c7ce0* sub_061cda0()
{
    static Unk_14c7ce0 s_instance;   // 0x1600118, guard 0x1600228
    return &s_instance;
}

// @func 0x0061cdf0 sym=_ZN11Unk_14c7c884DrawEPv
// pBatch is not read.
void Unk_14c7c88::Draw(void* pBatch)
{
    sub_061cda0()->vf_10(0);
}

// @func 0x0061ce50 sym=_ZN11Unk_14c7c88C2Ev
Unk_14c7c88::Unk_14c7c88()
{
    m_30.m[0] = 1.0f;
    m_30.m[1] = 1.0f;
    m_30.m[2] = 1.0f;
    m_30.m[3] = 1.0f;
    m_08 = 0xffffffff;
    m_0c = 1;
    m_10 = 0;
    m_14 = 0;
}

// @func 0x0061ce80 sym=_ZN11Unk_14c7c88D2Ev
// @func 0x0061ce90 sym=_ZN11Unk_14c7c88D0Ev
Unk_14c7c88::~Unk_14c7c88()
{
}

// @func 0x0061cea0
void Unk_14c7c88::vf_10()
{
    m_0c = 1;
}
