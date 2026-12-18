// Reconstruction of TU 103 (0x92aa0..0x92c71, 8 functions) by o55-weap-1.
// No source-path string; the TU precedes ai/agent/game-character.cpp (TU 104).  Module: game/ai
// (tu_modules.csv, neighbour interpolation, low).
//
// An action pack of type 0xac710204 (Unk_ActionPack::kPerchActionPack, string evidence for the
// kind only; the class name stays a placeholder): vtable 0x147e830 (31 slots), 0xc0 bytes (the
// creator sub_0092630 allocates 0xc0, then sets +0xb0).  Overrides: destructor pair, vf_20 empty,
// vf_70 (the frame's parent-space position raised by 2 m), vf_e0 empty (AdjustGameTime).  Plus a
// facing test (1 - cos of the angle between the pack's forward axis and the flat direction to a
// point) and a setter of +0xb8.  The rest of the vtable is the base's (action-pack.cpp) and TU 99.
#include <stddef.h>
#include <stdint.h>

#include "unk/simd-vec.h"
#include "unk/bound-frame.h"   // BoundFrame, Locator
#include "unk/nav.h"           // Unk_ActionPack

void  operator delete(void* p) noexcept;

class Unk_ActionPack_147e830 : public Unk_ActionPack
{
public:
    Unk_ActionPack_147e830(const BoundFrame& frame, class Level* pLevel);
    virtual ~Unk_ActionPack_147e830();
    virtual void vf_20();
    virtual Unk_Vec4 vf_70() const;
    virtual void vf_e0(const uint32_t* p);

    float sub_0092b00(const Unk_Vec4* pPos);
    void  sub_0092c10(uint32_t v);

    uint32_t field_b8;   // +0xb8 [V 0x92c10]
};   // 0xc0 [V 0x926fb]

// @func 0x00092aa0 sym=_ZN22Unk_ActionPack_147e830C2ERK10BoundFrameP5Level
// Registration offset (0, 0, -0.1) [V 0x1095f40]; spawner id 0.
Unk_ActionPack_147e830::Unk_ActionPack_147e830(const BoundFrame& frame, class Level* pLevel)
    : Unk_ActionPack(kPerchActionPack, Unk_Vec4(_mm_setr_ps(0.0f, 0.0f, -0.1f, 0.0f)), frame, pLevel, 0)
{
}

// @func 0x00092af0 sym=_ZN22Unk_ActionPack_147e8305vf_20Ev
void Unk_ActionPack_147e830::vf_20()
{
}

// @func 0x00092b00 sym=_ZN22Unk_ActionPack_147e83011sub_0092b00EPK8Unk_Vec4
// 1 - dot(forward axis, normalized flat direction to *pPos).  The direction is normalized
// without a zero-length guard.
float Unk_ActionPack_147e830::sub_0092b00(const Unk_Vec4* pPos)
{
    Locator loc = m_frame.GetLocatorWs();
    __m128 zero = _mm_setzero_ps();
    __m128 d = _mm_blend_ps(_mm_sub_ps(pPos->m, loc.m_pos.m), zero, 2);
    // Q14: swapped-pair sums (vaddps operand order, 0x92b41/0x92bf4).
    d = _mm_mul_ps(d, UnkV_RsqrtNR(UnkV_Dot3P(d, d)));
    __m128 q = loc.m_rot.m;
    __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    __m128 sq = _mm_mul_ps(q, q);
    __m128 a = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    __m128 b = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    __m128 c = _mm_sub_ps(zero, _mm_add_ps(UnkV_Splat0(sq), UnkV_Splat1(sq)));
    __m128 fwd = _mm_unpackhi_ps(_mm_unpackhi_ps(a, c), b);
    fwd = _mm_add_ps(_mm_add_ps(fwd, fwd), _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
    return 1.0f - _mm_cvtss_f32(UnkV_HSum3P(_mm_mul_ps(fwd, d)));
}

// @func 0x00092c10 sym=_ZN22Unk_ActionPack_147e83011sub_0092c10Ej
void Unk_ActionPack_147e830::sub_0092c10(uint32_t v)
{
    field_b8 = v;
}

// @func 0x00092c20 sym=_ZNK22Unk_ActionPack_147e8305vf_70Ev
Unk_Vec4 Unk_ActionPack_147e830::vf_70() const
{
    return _mm_add_ps(m_frame.m_loc.m_pos.m, _mm_setr_ps(0.0f, 2.0f, 0.0f, 2.0f));
}

// @func 0x00092c40 sym=_ZN22Unk_ActionPack_147e830D2Ev
Unk_ActionPack_147e830::~Unk_ActionPack_147e830()
{
}

// @func 0x00092c50 sym=_ZN22Unk_ActionPack_147e830D0Ev
// (deleting destructor)

// @func 0x00092c70 sym=_ZN22Unk_ActionPack_147e8305vf_e0EPKj
void Unk_ActionPack_147e830::vf_e0(const uint32_t*)
{
}
