// Reconstruction of TU 1335 (0xb84af0..0xb850c5, 10 functions): a 0x21c-byte post-processing
// state (two instances at g_1a75af0) and the part of the post-processing compute constants it
// fills.
// Reconstruction by render-1.
//
// Path UNRESOLVED.  The TU has no path string (only the two per-TU helper copies).  It sits
// between ndlib/render/particle/ngen/particle-engine.cpp (TU 1334) and
// ndlib/render/post/post-shading-win.cpp (TU 1336); db/curated/tu_modules.csv gives
// ndlib/render (neighbour interpolation).  The file name stays tu_1335.cpp
// (src/unsorted/AGENTS.md).
//
// The state object [V 0xb84d10]: +0x04..+0x203 128 floats set to 1.0, +0x204 0, +0x208 and
// +0x20c 0 (from the memset), +0x210 1.0, +0x214 a dword copied into the constants, +0x218 a
// bool; +0x00 is not initialised.  INFERRED: an exposure / histogram state (one value per
// bucket).  Five functions are a bare `ret`.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/ndlib-util.h"    // sub_09b1f00
#include "unk/camera.h"        // g_181a770
#include "unk/render.h"        // g_1a75af0, g_178c78c

// @func 0x00b84af0 sym=_ZL11sub_0b84af0PcmPKcz
// @func 0x00b84bb0 sym=_ZL11sub_0b84bb0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0b84af0, sub_0b84bb0)

// The state object (0x21c bytes [V: the second instance's clear starts at +0x220]); only this
// TU lays it out.
struct Unk_T1335State
{
    Unk_T1335State();

    uint32_t m_00;              // +0x000 not initialised
    float    m_04[128];         // +0x004 1.0
    uint32_t m_204;             // +0x204
    uint32_t m_208;             // +0x208
    uint32_t m_20c;             // +0x20c
    float    m_210;             // +0x210 1.0
    uint32_t m_214;             // +0x214 copied to the constants (mode 1)
    bool     m_218;             // +0x218 mode 1 uses m_214
    uint8_t  pad_219[3];
};
static_assert(sizeof(Unk_T1335State) == 0x21c, "state size");

// @func 0x00b84cd0
// Empty [V]; no caller.  Arguments UNRESOLVED.
void sub_0b84cd0(void)
{
}

// @func 0x00b84ce0
// Empty [V]; no caller.  Arguments UNRESOLVED.
void sub_0b84ce0(void)
{
}

// @func 0x00b84cf0
// Empty [V]; no caller.  Arguments UNRESOLVED.
void sub_0b84cf0(void)
{
}

// @func 0x00b84d00
// Empty [V]; the debug draw called by render-mgr.cpp (sub_0a96d50, sub_0a97420).
void sub_0b84d00(uint8_t* p, Unk_WindowContext* pWin, float x0, float y0, float x1, float y1)
{
    (void)p; (void)pWin; (void)x0; (void)y0; (void)x1; (void)y1;
}

// @func 0x00b84d10 sym=_ZN14Unk_T1335StateC2Ev
// Constructor [V]; no caller (the static initialiser inlines it).
Unk_T1335State::Unk_T1335State()
{
    memset(&m_04, 0, 0x20c);
    for (int i = 0; i < 128; ++i)
        m_04[i] = 1.0f;
    m_204 = 0;
    m_210 = 1.0f;
    m_214 = 0;
    m_218 = false;
}

// @func 0x00b84de0
// Empty [V]; no caller.  Arguments UNRESOLVED.
void sub_0b84de0(void)
{
}

// The two instances at g_1a75af0 [V 0xb84f46]; render.h declares the storage as uint8_t[].
uint8_t g_1a75af0[2 * 0x21c] __attribute__((aligned(16)));

inline void* operator new(size_t, void* p) noexcept { return p; }

// @func 0x00b84f40 sym=_GLOBAL__sub_I_tu_1335.cpp
// Static initialiser (init_array entry 0x15554f8): constructs both instances.  INFERRED: the
// original defines them as objects; the placement form keeps render.h's uint8_t[] declaration.
static struct Unk_T1335Init
{
    Unk_T1335Init()
    {
        new (g_1a75af0) Unk_T1335State;
        new (g_1a75af0 + 0x21c) Unk_T1335State;
    }
} s_init1335;

// @func 0x00b84df0
// Fills constant words of the post-processing compute block from the settings (caller
// UpdatePostProcessingCsConst, which passes the first instance and a = true):
//   +0x04 the frame value +0x20 (or 0.030303 when it is 0, g_178c78c is clear and option
//         g_181a770 +0x409 is set) / max(1e-4, settings +0xaec), clamped to [0.01, 1];
//   +0x08 0; +0x00 settings +0xaf0; +0x0c / +0x10 min / max of settings +0xadc and +0xae0;
//   +0x18 settings +0xd34; +0x1c settings +0xd30; +0x74 settings +0xae8 clamped to [0, 128];
//   +0x70 the mode (settings +0xad0) with bit 31 set, and +0x14 its parameter, as below.
// The bool is a byte test [V test r14b 0xb84f0b]; render.h had it as uint32_t.
void sub_0b84df0(uint8_t* pObj, void* pConst, const uint8_t* pSettings, bool a)
{
    const Unk_T1335State* pState = (const Unk_T1335State*)pObj;
    uint8_t* c = (uint8_t*)pConst;
    const uint8_t* pFrame = sub_09b1f00();
    float v = *(const float*)(pFrame + 0x20);
    if (v == 0.0f && g_178c78c[0] == 0 && g_181a770[0x409] != 0)
        v = 0.03030303120613098f;

    const uint32_t mode = *(const uint32_t*)(pSettings + 0xad0);
    const float s_aec = *(const float*)(pSettings + 0xaec);
    const float d = 9.999999747378752e-05f > s_aec ? 9.999999747378752e-05f : s_aec;
    float x = v / d;
    x = x < 1.0f ? x : 1.0f;
    x = x > 0.009999999776482582f ? x : 0.009999999776482582f;
    *(float*)(c + 0x04) = x;
    *(uint32_t*)(c + 0x08) = 0;
    *(uint32_t*)(c + 0x00) = *(const uint32_t*)(pSettings + 0xaf0);
    const float lo = *(const float*)(pSettings + 0xadc);
    const float hi = *(const float*)(pSettings + 0xae0);
    *(float*)(c + 0x0c) = lo < hi ? lo : hi;
    *(float*)(c + 0x10) = lo > hi ? lo : hi;
    *(uint32_t*)(c + 0x18) = *(const uint32_t*)(pSettings + 0xd34);
    *(uint32_t*)(c + 0x1c) = *(const uint32_t*)(pSettings + 0xd30);
    int32_t n = *(const int32_t*)(pSettings + 0xae8);
    n = n < 0 ? 0 : n;
    n = n < 0x81 ? n : 0x80;
    *(int32_t*)(c + 0x74) = n;
    *(uint32_t*)(c + 0x70) = mode;
    if (mode == 0)
    {
        *(uint32_t*)(c + 0x70) = 0x80000000u;
        *(uint32_t*)(c + 0x14) = *(const uint32_t*)(pSettings + 0xae4);
    }
    else if (mode == 1 && pState->m_218)
    {
        *(uint32_t*)(c + 0x70) = 0x80000001u;
        *(uint32_t*)(c + 0x14) = pState->m_214;
    }
    else if (!a)
    {
        *(uint32_t*)(c + 0x70) = mode | 0x80000000u;
        *(uint32_t*)(c + 0x14) = 0;
    }
}
