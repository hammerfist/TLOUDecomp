// TU 470 (0x477300..0x477803, 14 functions).  Reconstruction by play-7.
// No source-path string of its own; the TU lies between TU 469 and player/player-swim.cpp
// (TU 471).  Module: game/player.
//
// Unk_14b7a18 (unk/game-player.h): wraps a player move stick (player-move-stick.cpp, TU 540) and
// keeps the facing direction derived from the camera, plus the turn angle of the right stick.
// player-push-object.cpp (TU 490) allocates one (0x340 bytes).  Roles in comments are INFERRED.
#include <stddef.h>
#include <stdint.h>

#include "unk/simd-vec.h"
#include "unk/bound-frame.h"
#include "unk/process.h"           // Clock
#include "unk/game-object.h"       // Character
#include "unk/camera.h"            // sub_074a020
#include "unk/joint-modifiers.h"   // sub_0a74fc0
#include "unk/gamelib-player.h"    // sub_07be3d0, sub_07be490
#include "unk/game-player.h"

#define UNK_AT(T, p, off) (*(T*)((U8*)(p) + (off)))

inline void* operator new(size_t, void* p) noexcept { return p; }

// File-local view of the move stick class of player-move-stick.cpp (TU 540), which is not in a
// shared header (proposal: move it to unk/game-player.h).  Only what this TU uses is named.
struct Unk_CastProbe90;
class Unk_14bd870
{
public:
    Unk_14bd870();                                                             // 0x5355a0
    virtual bool  vf_00(void* a1, void* a2, void* a3, void* a4, void* a5);     // 0x5356b0
    virtual bool  vf_08(void* a1, float* pOut, void* a3, const Unk_CastProbe90* p0,
                        const Unk_CastProbe90* p1);                            // 0x537b10
    virtual float vf_10(float x);                                              // 0x536370
    virtual float vf_18();                                                     // 0x5363a0

    void Init(Character* pPlayer, const Unk_Vec4& dir, float f);               // 0x537430
    void SetCurrentStick(Character* pPlayer, Unk_Vec4 dir, float f);           // 0x537550 [N], not reconstructed

    U64      pad_08;
    U8       pad_10[0x60];
    Unk_Vec4 m_direction;      // +0x70 [N]
    float    field_80;         // +0x80 [V] stick magnitude
    U8       pad_84[0x28c];
};
static_assert(sizeof(Unk_14bd870) == 0x310, "Unk_14bd870 size");

// The stick as embedded here: own vtable 0x14b7a60 with the four inherited slots.
class Unk_14b7a60 : public Unk_14bd870
{
};

static inline Unk_14b7a60* StickOf(Unk_14b7a18* p) { return (Unk_14b7a60*)p->m_stick; }
static inline const Unk_14b7a60* StickOf(const Unk_14b7a18* p) { return (const Unk_14b7a60*)p->m_stick; }

// X axis of a rotation (the w lane repeats y).
static inline __m128 QuatAxisX(__m128 q)
{
    const __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    const __m128 sq = _mm_mul_ps(q, q);
    const __m128 a = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat1(sq), UnkV_Splat2(sq)));
    const __m128 b = _mm_add_ps(_mm_mul_ps(x, y), _mm_mul_ps(w, z));
    const __m128 c = _mm_sub_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    const __m128 v = _mm_unpackhi_ps(_mm_unpackhi_ps(a, c), b);
    return _mm_add_ps(_mm_add_ps(v, v), _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f));
}

// Z axis of a rotation (the w lane repeats y).
static inline __m128 QuatAxisZ(__m128 q)
{
    const __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    const __m128 sq = _mm_mul_ps(q, q);
    const __m128 a = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    const __m128 b = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    const __m128 c = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat0(sq), UnkV_Splat1(sq)));
    const __m128 v = _mm_unpackhi_ps(_mm_unpackhi_ps(a, c), b);
    return _mm_add_ps(_mm_add_ps(v, v), _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
}

// @func 0x00477300
Unk_14b7a18::Unk_14b7a18()
{
    new (m_stick) Unk_14b7a60;
    m_320.m = _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f);
    m_330 = 0.0f;
}

// @func 0x00477350
void Unk_14b7a18::sub_0477350(Character* pPlayer, const Unk_Vec4& dir, float f)
{
    const Unk_Vec4 d = dir;
    StickOf(this)->Init(pPlayer, d, f);
    vf_30(pPlayer, dir, f);
}

// @func 0x004773b0
// Feed the left stick to the move stick, refresh the facing direction, and turn by the right
// stick of the player's own joypad (+0x1cb0).
void Unk_14b7a18::sub_04773b0(Character* pPlayer, Unk_PlayerJoypad* pJoypad)
{
    const float f = sub_07be490(pJoypad, 0);
    const Unk_Vec4 dir = sub_07be3d0(pJoypad, 0);
    StickOf(this)->SetCurrentStick(pPlayer, dir, f);
    vf_30(pPlayer, dir, f);
    m_330 = sub_0477520(sub_07be3d0(&UNK_AT(Unk_PlayerJoypad, pPlayer, 0x1cb0), 1), pPlayer);   // inlined
}

// @func 0x00477520
float sub_0477520(Unk_Vec4 dir, const Process* p)
{
    const Locator loc = UNK_AT(BoundFrame, p, 0xd0).GetLocatorWs();
    // Q14: swapped-pair dot form (vaddps operand order, 0x4775b9).
    const __m128 d = UnkV_Dot3P(QuatAxisX(loc.m_rot.m), dir.m);
    const float degrees = _mm_cvtss_f32(d) * 45.0f;
    return degrees * sub_0a74fc0()->m_deltaTime * 0.01745329238f;
}

// @func 0x004775f0
void Unk_14b7a18::sub_04775f0(float f)
{
    m_330 = f;
}

// @func 0x00477600
Unk_Vec4 Unk_14b7a18::vf_08() const
{
    const Unk_14b7a60* pStick = StickOf(this);
    return Unk_Vec4(_mm_mul_ps(_mm_set1_ps(pStick->field_80), pStick->m_direction.m));
}

// @func 0x00477620
float Unk_14b7a18::sub_0477620() const
{
    return StickOf(this)->field_80;
}

// @func 0x00477630
Unk_Vec4 Unk_14b7a18::vf_10() const
{
    return m_320;
}

// @func 0x00477640
// Facing direction: with stick input the horizontal view direction of the player's camera, else the
// Z axis of the player.  dir is not read.
void Unk_14b7a18::vf_30(Character* pPlayer, Unk_Vec4, float f)
{
    if (f > 0.0f) {
        const Locator cam = sub_074a020(UNK_AT(I32, pPlayer, 0x27d4));
        const __m128 v = _mm_blend_ps(QuatAxisZ(cam.m_rot.m), _mm_setzero_ps(), 0xa);
        m_320.m = UnkV_NormalizeOr(v, UnkV_Dot3(v, v), _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
    } else {
        const Locator loc = UNK_AT(BoundFrame, pPlayer, 0xd0).GetLocatorWs();
        m_320.m = QuatAxisZ(loc.m_rot.m);
    }
}

// @func 0x004777c0
float Unk_14b7a18::sub_04777c0() const
{
    return m_330;
}

// @func 0x004777d0
U32 Unk_14b7a18::vf_00() const
{
    return 0x56907cd9;
}

// @func 0x004777e0
I32 Unk_14b7a18::vf_18() const
{
    return 0;
}

// @func 0x004777f0
Unk_Vec4 Unk_14b7a18::vf_20() const
{
    return Unk_Vec4(_mm_setzero_ps());
}

// @func 0x00477800
I32 Unk_14b7a18::vf_28() const
{
    return 0;
}
