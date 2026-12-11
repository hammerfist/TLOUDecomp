// tu_0614.cpp
//
// TU 614 (0x61cc80..0x61cea8, 10 functions; all reconstructed here).  Reconstruction by render-50.
// No source-path string; db/curated/tu_modules.csv places it in game/render/gui by neighbour
// interpolation (between TU 613 and TU 615, which hud.cpp, TU 606, calls for its HUD elements).
//
// Two classes:
//   * Unk_14c7ce0 (unk/render.h): the guarded singleton at 0x1600118 (guard 0x1600228) to which
//     every fullscreen-effects list (fullscreen-effects.cpp) registers from its constructor; its
//     three other slots run one of the lists' slots over all of them.
//   * Unk_Hud14c7c88 (unk/render.h): a HUD element constructed by hud.cpp's ReadConfigFile whose
//     draw slot runs the lists' slot +0x08 with index 0.
// All names are placeholders.
#include <stddef.h>
#include <stdint.h>

#include "unk/render.h"    // Unk_14c7ce0, Unk_Hud14c7c88, Unk_NdHudElement
#include "unk/startup.h"   // g_1524a70

// INFERRED file-local view of the fullscreen-effects list base (vtable slots only).  UNRESOLVED:
// fullscreen-effects.cpp declares the same class (Unk_14c7948) file-locally; proposal: move it to
// unk/render.h so that both TUs use one declaration.
class Unk_FseListView
{
public:
    virtual void vf_00(int32_t i) = 0;
    virtual void vf_08(int32_t i) = 0;
    virtual void vf_10(int32_t i) = 0;
};

// INFERRED file-local view of the object at g_1524a70 +0x08 (padding in unk/startup.h; also viewed
// file-locally by vis-probe.cpp): slot +0x00 returns bool [V 0x61ccfe].
class Unk_Tu614GameMode
{
public:
    virtual bool vf_00();
};

static inline bool Tu614_Vetoed()
{
    Unk_Tu614GameMode* p = *(Unk_Tu614GameMode**)((uint8_t*)&g_1524a70 + 0x08);
    return p->vf_00();
}

static inline Unk_FseListView* Tu614_List(Unk_14c7ce0* pReg, uint32_t i)
{
    return (Unk_FseListView*)pReg->m_lists[i];
}

// @func 0x0061cc80
// Appends a list (no bound check).  [V]
void Unk_14c7ce0::vf_00(Unk_14c7948* pList)
{
    m_lists[m_count] = pList;
    m_count = m_count + 1;
}

// @func 0x0061cc90
void Unk_14c7ce0::vf_08(int32_t i)
{
    for (uint32_t n = 0; n < m_count; ++n)
        Tu614_List(this, n)->vf_00(i);
}

// @func 0x0061cce0
void Unk_14c7ce0::vf_10(int32_t i)
{
    if (Tu614_Vetoed())
        return;
    for (uint32_t n = 0; n < m_count; ++n)
        Tu614_List(this, n)->vf_08(i);
}

// @func 0x0061cd40
void Unk_14c7ce0::vf_18(int32_t i)
{
    if (Tu614_Vetoed())
        return;
    for (uint32_t n = 0; n < m_count; ++n)
        Tu614_List(this, n)->vf_10(i);
}

// @func 0x0061cda0
// The singleton: a guarded static local (only the vtable and m_count are written).  [V]
Unk_14c7ce0* sub_061cda0()
{
    static Unk_14c7ce0 s_registry;
    return &s_registry;
}

// @func 0x0061cdf0
// Slot +0x18 (draw): the argument is not read; runs the lists' slot +0x08 with index 0 through
// the inlined singleton.  [V]
void Unk_Hud14c7c88::vf_18(void* p)
{
    (void)p;
    sub_061cda0()->vf_10(0);
}

// @func 0x0061ce50
// The base members are written here (Unk_NdHudElement declares no constructor).  [V]
Unk_Hud14c7c88::Unk_Hud14c7c88()
{
    m_08 = 0xffffffffu;
    m_0c = 1;
    m_10 = 0;
    m_14 = 0;
    m_1c = 0;
    m_30.m[0] = 1.0f;
    m_30.m[1] = 1.0f;
    m_30.m[2] = 1.0f;
    m_30.m[3] = 1.0f;
}

// @func 0x0061ce90 sym=_ZN14Unk_Hud14c7c88D0Ev
// @func 0x0061ce80 sym=_ZN14Unk_Hud14c7c88D2Ev
Unk_Hud14c7c88::~Unk_Hud14c7c88()
{
}

// @func 0x0061cea0
void Unk_Hud14c7c88::vf_10()
{
    m_0c = 1;
}
