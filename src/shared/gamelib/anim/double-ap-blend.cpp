// shared/src/gamelib/anim/double-ap-blend.cpp (TU 719, 0x6fa590..0x6fb799, 8 functions).
// Reconstruction by o55-gik-1.  Path: the TU's unique .cpp path string (database `tus`).
//
// Parameters of a blend between two action-pack reference frames.  The three constructors write
// the whole record (unk/gamelib-anim.h); the `this` stores before the first BoundFrame call show
// +0x18 is initialised ahead of the two BoundFrame members, the rest in the body.
//
// Not reconstructed: sub_06fa920 (869 bytes), CalculateFirstApRef (0x6fac90, 2043 bytes),
// sub_06fb490 (294 bytes), sub_06fb5c0 (411 bytes): anim-control / anim-state queries whose
// callees are not declared yet.
#include <stddef.h>
#include <stdint.h>

#include "unk/anim-layer.h"     // sub_09b4c20, Unk_AnimTreeKeySource / Record
#include "unk/bound-frame.h"
#include "unk/game-object.h"    // sub_07dcc00
#include "unk/gamelib-anim.h"

// @func 0x006fa590 sym=_ZN17Unk_DoubleApBlendC2EjRK10BoundFrameS2_ffffbb
Unk_DoubleApBlend::Unk_DoubleApBlend(U32 animId, const BoundFrame& apRef0, const BoundFrame& apRef1, float f0,
                                     float f1, float f2, float f3, bool b4, bool b5)
    : m_18(g_1156a40)
{
    m_00 = animId;
    m_apRef0 = apRef0;
    m_apRef1 = apRef1;
    m_e8 = true;
    m_08 = f0;
    m_0c = f1;
    m_10 = f2;
    m_14 = f3;
    m_ec = 0;
    m_04 = 0;
    m_f0 = false;
    m_f1 = false;
    m_f3 = false;
    m_f4 = b4;
    m_f5 = b5;
    m_f8 = 0;
    m_120 = 0.0f;
    m_124 = false;
    m_f2 = false;
    m_125 = false;
    m_e0 = 0;
}

// @func 0x006fa6c0 sym=_ZN17Unk_DoubleApBlendC2EjjRK10BoundFrameffffbb
// Only the second frame is given; +0x20 stays default-constructed.
Unk_DoubleApBlend::Unk_DoubleApBlend(U32 animId, U32 ec, const BoundFrame& apRef1, float f0, float f1, float f2,
                                     float f3, bool b4, bool b5)
    : m_18(g_1156a40)
{
    m_00 = animId;
    m_apRef1 = apRef1;
    m_e8 = false;
    m_08 = f0;
    m_0c = f1;
    m_10 = f2;
    m_14 = f3;
    m_ec = ec;
    m_04 = 0;
    m_f0 = false;
    m_f1 = false;
    m_f3 = false;
    m_f4 = b4;
    m_f5 = b5;
    m_f8 = 0;
    m_120 = 0.0f;
    m_124 = false;
    m_f2 = false;
    m_125 = false;
    m_e0 = 0;
}

// @func 0x006fa7e0 sym=_ZN17Unk_DoubleApBlendC2EjjRK7LocatorRK10BoundFramefffffbb
// The second frame plus a locator (+0x100) and its float (+0x120); m_e8 is set although +0x20
// stays default-constructed (as compiled).
Unk_DoubleApBlend::Unk_DoubleApBlend(U32 animId, U32 f8, const Locator& loc, const BoundFrame& apRef1, float f0,
                                     float f1, float f2, float f3, float f120, bool b4, bool b5)
    : m_18(g_1156a40)
{
    m_00 = animId;
    m_apRef1 = apRef1;
    m_e8 = true;
    m_08 = f0;
    m_0c = f1;
    m_10 = f2;
    m_14 = f3;
    m_ec = 0;
    m_04 = 0;
    m_f0 = false;
    m_f1 = false;
    m_f3 = false;
    m_f4 = b4;
    m_f5 = b5;
    m_f8 = f8;
    m_100 = loc;
    m_120 = f120;
    m_124 = false;
    m_f2 = false;
    m_125 = false;
    m_e0 = 0;
}

// @func 0x006fb760
// Field +0x20 of the object's anim tree record for m_00, or 0 when the record's +0x60 is set.
// The record pointer is not checked for NULL.
U32 Unk_DoubleApBlend::sub_06fb760(NdGameObject* pObj) const
{
    void* pTree = sub_09fa7c0(sub_07dcc00(pObj));
    const U8* pRec = (const U8*)sub_09b4c20((const Unk_AnimTreeKeySource*)pTree, m_00);
    if (*(void* const*)(pRec + 0x60) != NULL)
        return 0;
    return *(const U32*)(pRec + 0x20);
}
