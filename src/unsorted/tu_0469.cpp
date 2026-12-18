// TU 469 (0x476f30..0x477300, 5 functions).  Reconstruction by play-7.
// No source-path string of its own; the TU lies between player/player-move-mode.cpp (TU 468) and
// TU 470.  Module: game/player.
//
// Unk_476f30 (unk/game-player.h): a bound frame that follows either a fixed frame or an attach
// point of another process (an Unk_TargetSpot at +0xd0 plus the process handle +0x100), its value of
// the previous update (+0x60) and the resulting velocity (+0xc0).  The throw-object controller
// (TU 487) embeds one.  Roles in comments are INFERRED.
#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"            // Clock, Unk_ProcessFromHandle
#include "unk/game-object.h"        // NdLocatableObject, Unk_TargetSpot
#include "unk/gamelib-script.h"     // sub_07e05f0
#include "unk/joint-modifiers.h"    // sub_0a74fc0
#include "unk/simd-vec.h"
#include "unk/bound-frame.h"
#include "unk/game-player.h"

#define UNK_AT(T, p, off) (*(T*)((U8*)(p) + (off)))

static inline Unk_TargetSpot* SpotOf(Unk_476f30* p)
{
    return (Unk_TargetSpot*)p->m_0d0;
}

static inline Unk_Vec4& VelocityOf(Unk_476f30* p)
{
    return *(Unk_Vec4*)p->pad_0c0;
}

// @func 0x00476f30
Unk_476f30::Unk_476f30()
{
    _mm256_storeu_ps((float*)m_0d0, _mm256_setzero_ps());
    m_0f0 = 0;
    m_0f1 = 0xff;
    m_100.m_pRec = NULL;
    m_100.m_id = 0;
    m_114 = 0xc0000000;
}

// @func 0x00476f90 sym=_ZN12Unk_476f30ExC2ERK10BoundFrameb
// Fixed frame.  (The base constructor stores 0xc0000000 in m_114 where the original first stores 0.)
Unk_476f30Ex::Unk_476f30Ex(const BoundFrame& frame, bool b)
{
    m_114 = 0;
    m_000 = frame;
    m_114 = 0xc0000000;
    m_110 = b;
}

// @func 0x00477020 sym=_ZN12Unk_476f30ExC2ERK14Unk_TargetSpotPK7Processb
// Attach point of process p: evaluated once, with zero velocity.
Unk_476f30Ex::Unk_476f30Ex(const Unk_TargetSpot& spot, const Process* p, bool b)
{
    m_114 = 0;
    // Q14: both handle words are chosen first and stored once [V 0x47704f: xor eax; mov ecx, 0].
    decltype(m_100.m_pRec) rec = NULL;
    U32 id = 0;
    if (p) {
        rec = p->m_pHandle;
        id = p->field_8c;
    }
    m_100.m_pRec = rec;
    m_100.m_id = id;
    SpotOf(this)->m_pos = spot.m_pos;
    SpotOf(this)->m_prevPos = spot.m_prevPos;
    UNK_AT(U16, this, 0xf0) = UNK_AT(const U16, &spot, 0x20);
    sub_0477110();
    m_060 = m_000;
    VelocityOf(this).m = _mm_setzero_ps();
    m_110 = b;
}

// @func 0x00477110
// Update once per frame: move the target spot with its process (while it exists), rebind the
// frame to that process, and derive the velocity from the two positions.
void Unk_476f30::sub_0477110()
{
    if (m_114 == (U32)sub_0a74fc0()->m_frame)
        return;
    m_060 = m_000;
    const float dt = (float)(I32)(sub_0a74fc0()->m_frame - m_114) / 300.0f;
    m_114 = sub_0a74fc0()->m_frame;
    Process* p = Unk_ProcessFromHandle(m_100.m_pRec, m_100.m_id);
    if (p != NULL) {
        Unk_TargetSpot* pSpot = SpotOf(this);
        pSpot->sub_07b0c20(sub_07e05f0(p));
        m_000.sub_0a7c150(((NdLocatableObject*)p)->sub_07cdf80());
        const Unk_Vec4 pos = pSpot->m_pos;
        m_000.sub_0a7c000(pos);
        m_000.GetLocatorWs();   // result not used
    }
    if (dt > 0.0f) {
        const Locator now = m_000.GetLocatorWs();
        const Locator before = m_060.GetLocatorWs();
        VelocityOf(this).m = _mm_mul_ps(_mm_sub_ps(now.m_pos.m, before.m_pos.m), UnkV_RecipNR(_mm_set1_ps(dt)));
    } else {
        VelocityOf(this).m = _mm_setzero_ps();
    }
}

// @func 0x004772f0
Unk_Vec4 Unk_476f30Ex::sub_04772f0() const
{
    return *(const Unk_Vec4*)pad_0c0;
}
