// Reconstruction of TU 381 (0x31a9b0..0x31afe7, 14 functions): the menu colour transform
// (Unk_MenuColorXform, 0x28 bytes) and its animator (Unk_MenuColorAnim).
// No source-path string; the TU sits between game/menu/menuhost.cpp (TU 380) and the pathless
// TU 382, before game/menu/menudatasource.cpp (TU 383), so it is a t1ps4 game/menu TU of
// unknown name.  Its callers are menu code (control-clip.cpp, menucontrol.cpp,
// menucontrolpage.cpp).
// Reconstruction by o55-ghud-2.  Types and declarations: unk/game-menu.h.
//
// Colour transform lanes [V]: m[0..4] and m[7] are multiplied and m[5], m[6], m[8], m[9] added by
// the combine (0x31ac90); m[1..4] hold a colour (0x31aa10 / 0x31aa60 / 0x31aab0 / 0x31aac0).
// Default value {1,1,1,1, 1,0,0,1, 0,0} (0x10cb020).  Lane roles beyond that are UNRESOLVED.
//
// The animator's easing (m_curve, [V] switch tables 0x10cb0a0 / 0x10cb0b8 / 0x10cb0d0):
// 0 t^3, 1 t, 2 t^2, 3 1-(1-t)^2, 4 and 5 smoothstep(t, 0, 0.2) (sub_0c6ee00), other values t.
#include <stddef.h>
#include <stdint.h>
#include <x86intrin.h>

#include "unk/game-menu.h"
#include "unk/corelib-math.h"   // sub_0c6ee00
#include "unk/simd-vec.h"

// @func 0x0031a9b0 sym=_ZN18Unk_MenuColorXformC2Ev
Unk_MenuColorXform::Unk_MenuColorXform()
{
    m[0] = 1.0f;
    m[1] = 1.0f;
    m[2] = 1.0f;
    m[3] = 1.0f;
    m[4] = 1.0f;
    m[5] = 0.0f;
    m[6] = 0.0f;
    m[7] = 1.0f;
    m[8] = 0.0f;
    m[9] = 0.0f;
}

// @func 0x0031a9d0
// The default transform returned by value (no callers in the image).
Unk_MenuColorXform sub_031a9d0()
{
    return Unk_MenuColorXform();
}

// @func 0x0031a9f0 sym=_ZN18Unk_MenuColorXformC2ERKS_
Unk_MenuColorXform::Unk_MenuColorXform(const Unk_MenuColorXform& o)
{
    *this = o;
}

// @func 0x0031aa10
// Packs the colour lanes m[1..4] (scaled by 255, truncated) into bytes 0..3.
uint32_t sub_031aa10(const Unk_MenuColorXform* p)
{
    int r = (int)(p->m[1] * 255.0f);
    int g = (int)(p->m[2] * 255.0f);
    int b = (int)(p->m[3] * 255.0f);
    int a = (int)(p->m[4] * 255.0f);
    // Q14: terms ORed in this order for the original's or-chain (g|r, then a, then b).
    return (uint32_t)(((b << 16) & 0xff0000) | (a << 24) | (r & 0xff) | ((g << 8) & 0xff00));
}

// @func 0x0031aa60
// Unpacks a 32-bit colour into m[1..4]: m[1] = bits 16..23, m[2] = bits 8..15, m[3] = bits 0..7,
// m[4] = bits 24..31, each divided by 255.  Note the byte order differs from sub_031aa10 [V].
Unk_MenuColorXform* sub_031aa60(Unk_MenuColorXform* pDst, uint32_t c)
{
    pDst->m[1] = (float)(int)((c >> 16) & 0xff) / 255.0f;
    pDst->m[2] = (float)(int)((c >> 8) & 0xff) / 255.0f;
    pDst->m[3] = (float)(int)(c & 0xff) / 255.0f;
    pDst->m[4] = (float)(int)(c >> 24) / 255.0f;
    return pDst;
}

// @func 0x0031aab0
Unk_MenuColor sub_031aab0(const Unk_MenuColorXform* p)
{
    return Unk_MenuColor(p->m[1], p->m[2], p->m[3], p->m[4]);
}

// @func 0x0031aac0
// Lane-by-lane copy (four dword moves: source and destination may alias) [V].
Unk_MenuColorXform* sub_031aac0(Unk_MenuColorXform* pDst, const Unk_Vec4* pSrc)
{
    const float* s = (const float*)&pSrc->m;
    pDst->m[1] = s[0];
    pDst->m[2] = s[1];
    pDst->m[3] = s[2];
    pDst->m[4] = s[3];
    return pDst;
}

// @func 0x0031aae0
Unk_MenuColorXform* sub_031aae0(Unk_MenuColorXform* pDst, uint32_t id, float f)
{
    Unk_MenuColor c = sub_0374850(id, f);
    pDst->m[1] = c.m[0];
    pDst->m[2] = c.m[1];
    pDst->m[3] = c.m[2];
    pDst->m[4] = c.m[3];
    return pDst;
}

// @func 0x0031ab10
// Blend (1 - t) * a + t * b of every lane, then: m[1..3] and m[7] clamped to [0, 1], m[6] to
// [0, 2], and m[4] recomputed with t clamped to [0, 1].  m[0], m[5], m[8], m[9] are not clamped.
Unk_MenuColorXform sub_031ab10(const Unk_MenuColorXform* a, const Unk_MenuColorXform* b, float t)
{
    Unk_MenuColorXform r;
    float s = 1.0f - t;
    for (int i = 0; i < 10; i++)
        r.m[i] = s * a->m[i] + t * b->m[i];

    if (r.m[1] < 0.0f)
        r.m[1] = 0.0f;
    else if (r.m[1] > 1.0f)
        r.m[1] = 1.0f;
    if (r.m[2] < 0.0f)
        r.m[2] = 0.0f;
    else if (r.m[2] > 1.0f)
        r.m[2] = 1.0f;
    if (r.m[3] < 0.0f)
        r.m[3] = 0.0f;
    else if (r.m[3] > 1.0f)
        r.m[3] = 1.0f;
    if (r.m[6] < 0.0f)
        r.m[6] = 0.0f;
    else if (r.m[6] > 2.0f)
        r.m[6] = 2.0f;
    if (r.m[7] < 0.0f)
        r.m[7] = 0.0f;
    else if (r.m[7] > 1.0f)
        r.m[7] = 1.0f;

    float tc = t;
    if (tc < 0.0f)
        tc = 0.0f;
    else if (tc > 1.0f)
        tc = 1.0f;
    r.m[4] = a->m[4] * (1.0f - tc) + tc * b->m[4];
    return r;
}

// @func 0x0031ac90
// Combine: lanes 0-4 and 7 multiplied by pSrc, lanes 5, 6, 8, 9 offset by pSrc.
Unk_MenuColorXform* sub_031ac90(Unk_MenuColorXform* pDst, const Unk_MenuColorXform* pSrc)
{
    pDst->m[0] = pSrc->m[0] * pDst->m[0];
    pDst->m[1] = pSrc->m[1] * pDst->m[1];
    pDst->m[2] = pSrc->m[2] * pDst->m[2];
    pDst->m[3] = pSrc->m[3] * pDst->m[3];
    pDst->m[4] = pSrc->m[4] * pDst->m[4];
    pDst->m[5] = pSrc->m[5] + pDst->m[5];
    pDst->m[6] = pSrc->m[6] + pDst->m[6];
    pDst->m[7] = pSrc->m[7] * pDst->m[7];
    pDst->m[8] = pSrc->m[8] + pDst->m[8];
    pDst->m[9] = pSrc->m[9] + pDst->m[9];
    return pDst;
}

// @func 0x0031ad30
// Advances the progress by dt * rate, capped at 1.
void Unk_MenuColorAnim::sub_031ad30(float dt)
{
    float t = m_t + dt * m_rate;
    m_t = 1.0f < t ? 1.0f : t;
}

// @func 0x0031ad50
// Starts a new animation from the current value to *pTarget.  A negative duration takes the
// default (sub_0338110); a duration of at most 0.0001 completes at once.
void Unk_MenuColorAnim::sub_031ad50(const Unk_MenuColorXform* pTarget, int curve, float duration)
{
    if (duration < 0.0f)
        duration = sub_0338110();
    // UNRESOLVED: 0x31aec0 is inlined here, so the (unread) flag argument is not visible.
    m_from = sub_031aec0(true);
    m_to = *pTarget;
    m_curve = curve;
    if (duration > 0.0001f)
    {
        m_t = 0.0f;
        m_rate = 1.0f / duration;
    }
    else
    {
        m_t = 1.0f;
        m_rate = 1.0f;
    }
}

// @func 0x0031aec0
// Current value: m_from before the start, m_to at the end, else the eased blend.
// The flag (edx) is never read.
Unk_MenuColorXform Unk_MenuColorAnim::sub_031aec0(bool) const
{
    if (m_t <= 0.0f)
        return m_from;
    if (m_t >= 1.0f)
        return m_to;
    return sub_031ab10(&m_from, &m_to, sub_031af80(m_curve));
}

// @func 0x0031af80
// Eased progress for an easing curve (inlined into the two functions above).
// Q14: curve 1 (linear) takes the default m_t; the jump table covers 0..4 and curve 5 is tested after
// it (cmp 5 in the default block) [V 0x31af82, 0x31afab].
float Unk_MenuColorAnim::sub_031af80(int curve) const
{
    switch (curve)
    {
    case 0:
        return m_t * (m_t * m_t);
    case 2:
        return m_t * m_t;
    case 3:
    {
        float u = 1.0f - m_t;
        return 1.0f - u * u;
    }
    case 4:
        return sub_0c6ee00(m_t, 0.0f, 0.2f);
    }
    if (curve == 5)
        return sub_0c6ee00(m_t, 0.0f, 0.2f);
    return m_t;
}
