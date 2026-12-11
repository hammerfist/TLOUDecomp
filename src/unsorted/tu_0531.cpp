// Reconstruction of TU 531 (0x51ecd0..0x51fb50, 14 functions; 13 here): player strafe-move
// helpers.  No source-path string; the TU sits between the pathless TUs 530 and 532, after
// player/bow-aim-control.cpp (TU 527), before player/player-move-scripted.cpp (TU 533).  Its
// callers are t1-player-strafe-state.cpp (TU 520), player.cpp (TU 482) and the strafe ground move
// (TU 543), and its debug strings ('Strafe angle = %f', 'Directional speed scale = %f') are
// strafe prints, so it is a t1ps4 game/player TU of unknown name.
// Reconstruction by o55-gunk-1.  Declarations: unk/game-player.h, unk/anim-layer.h.
//
// Not reconstructed (claim released, UNRESOLVED): 0x51f0b0 (2259 bytes, the strafe speed
// computation with asinf/atan2f/fmodf and the same prints; one caller 0x503910): too large for
// this batch.
//
// Members read through UNK_AT (not yet in the shared layouts, which keep them in padding):
// move settings (sub_04a0890) +0x20 / +0x24 S32; anim data record (sub_09fa7b0) +0x74 byte,
// +0x34c float; move-mode record (sub_0472b10) +0x38 state id, +0xa0 / +0xa4 / +0xdc floats;
// record returned by sub_09e39c0 +0x04 flag word, +0x18 state id, +0x38 float, +0x3c byte.
// Roles [I].
#include <stddef.h>
#include <stdint.h>
#include <math.h>
#include <x86intrin.h>

#include "unk/simd-vec.h"      // Unk_Vec4, UnkV_Dot3, UnkV_SafeSqrt
#include "unk/bound-frame.h"   // BoundFrame, Locator
#include "unk/process.h"       // Process (field_b0 clock), Clock
#include "unk/game-object.h"   // Character, sub_07dcc00
#include "unk/anim-layer.h"    // Unk_AnimStateLayer, Unk_AnimFadeParams, Unk_AnimOverlays, ...
#include "unk/camera.h"        // sub_074a020
#include "unk/startup.h"       // sub_0c84610 (MsgSetThreadChannel)
#include "unk/msg.h"           // sub_0c84640 (PrintToActiveMsgOutput)
#include "unk/game-player.h"   // sub_04a0890, sub_0472b10, sub_0534fe0, g_15f70f8, ...

#define UNK_AT(T, p, off) (*(T*)((uint8_t*)(p) + (off)))
#define UNK_CAT(T, p, off) (*(const T*)((const uint8_t*)(p) + (off)))

// Value returned through a hidden pointer by slot +0x138 of the player's move action controller
// (+0x1190) [V 0x51eed9: rdi = 8-byte stack slot, rsi = controller], compared with the clock
// frame.  The sret return of a 4-byte value needs a non-trivial copy.  INFERRED type.
struct Unk_1190Stamp
{
    int32_t m_value;
    Unk_1190Stamp(const Unk_1190Stamp& o) : m_value(o.m_value) {}
};

// The player's move mode object (+0x2528).
static inline void* MoveMode(Character* pPlayer)
{
    return (uint8_t*)pPlayer + 0x2528;
}

// (1 - t) * a + t * b (inlined).
static inline float LerpF(float a, float b, float t)
{
    return (1.0f - t) * a + t * b;
}

// @func 0x0051ecd0
// Evaluates screen 0's camera locator and drops it.  No callers in the image.
void sub_051ecd0()
{
    (void)sub_074a020(0);   // UNRESOLVED: result unused
}

// @func 0x0051ecf0
// Same body as sub_051ecd0.  Caller 0x291050.
void sub_051ecf0()
{
    (void)sub_074a020(0);   // UNRESOLVED: result unused
}

// @func 0x0051ed10
bool sub_051ed10(Character* pPlayer)
{
    return UNK_CAT(int32_t, sub_04a0890(pPlayer), 0x20) == 1;
}

// @func 0x0051ed30
bool sub_051ed30(Character* pPlayer)
{
    return UNK_CAT(int32_t, sub_04a0890(pPlayer), 0x24) == 1;
}

// @func 0x0051ed50
// Thunk to TU 539's sub_0534fe0 (tail jump).
float sub_051ed50(Character* pPlayer)
{
    return sub_0534fe0(pPlayer);
}

// @func 0x0051ed60
void sub_051ed60(Character* pPlayer, bool b)
{
    UNK_AT(bool, sub_09fa7b0(sub_07dcc00(pPlayer)), 0x74) = b;
}

// @func 0x0051ed80
void sub_051ed80(Character* pPlayer, float f)
{
    UNK_AT(float, sub_09fa7b0(sub_07dcc00(pPlayer)), 0x34c) = f;
}

// @func 0x0051edb0
float sub_051edb0(Character* pPlayer)
{
    return UNK_AT(float, sub_09fa7b0(sub_07dcc00(pPlayer)), 0x34c);
}

// @func 0x0051edd0
// Re-enters the base layer's transition 0x41e9b999 with a blend time from the move mode's table
// for the current overlay index and state: 0.3 for state 0x2bbd8499 when the +0x1140 object's
// slot +0x38 says so, the 0x7bc678c5 entry when the first lookup is negative, and the move-mode
// record's +0xdc when the move action controller's stamp is the current clock frame.  A negative
// time fades to the transition directly (sub_09cd8e0, -1); otherwise the transition record of the
// current instance (sub_09e39c0) supplies the fade parameters and target state.
void sub_051edd0(Character* pPlayer)
{
    void* pMoveMode = MoveMode(pPlayer);
    void* pAnimControl = sub_07dcc00(pPlayer);
    const Unk_AnimOverlays* pOverlays = UNK_AT(Unk_AnimOverlays*, pAnimControl, 0x48);
    Unk_AnimStateLayer* pLayer = sub_09fad80(pAnimControl);
    BoundFrame apRef;
    const bool hasApRef = sub_09ce530(pLayer, &apRef);
    Unk_AnimStateInstanceTrack* pTrack = sub_09fdbf0(pLayer, sub_09fbd30(pLayer));
    const Unk_AnimOverlay* pOverlay = pTrack->m_pOverlay;
    const uint32_t layerIndex = pOverlays->GetLayerIndex(0xb7ad9b2);
    const uint32_t index = sub_0472a20(pMoveMode, pOverlay->m_ppLayers[layerIndex]->m_id);
    const uint32_t stateId = UNK_CAT(uint32_t, sub_0472b10(pMoveMode), 0x38);
    float blend = sub_0473fb0(pMoveMode, index, stateId);
    void* p1140 = UNK_AT(void*, pPlayer, 0x1140);
    if (stateId == 0x2bbd8499 && ((bool (*)(void*))(*(void***)p1140)[0x38 / 8])(p1140))
        blend = 0.3f;
    else if (blend < 0.0f)
        blend = sub_0473fb0(pMoveMode, 0x7bc678c5, stateId);

    void* p1190 = UNK_AT(void*, pPlayer, 0x1190);
    const Unk_1190Stamp stamp = ((Unk_1190Stamp (*)(void*))(*(void***)p1190)[0x138 / 8])(p1190);
    if (stamp.m_value == pPlayer->field_b0->m_frame)
        blend = UNK_CAT(float, sub_0472b10(pMoveMode), 0xdc);

    if (!(blend >= 0.0f)) {
        sub_09cd8e0(pLayer, 0x41e9b999, hasApRef ? &apRef : NULL, -1.0f);
        return;
    }
    const void* pRec = sub_09e39c0(sub_09fbd50(pLayer), 0x41e9b999,
                                   (void*)sub_09fa790(pAnimControl));
    if (pRec == NULL)
        return;
    // The record is read before the parameters are built: +0x38 and +0x3c in one 8-byte load
    // (copy of an 8-byte member [I]), +0x18, +0x04 [V 0x51ef8c..0x51ef94].
    const float recA0 = UNK_CAT(float, pRec, 0x38);
    const uint8_t recC8 = UNK_CAT(uint8_t, pRec, 0x3c);
    const uint32_t target = UNK_CAT(uint32_t, pRec, 0x18);
    const uint16_t recFlags = UNK_CAT(uint16_t, pRec, 0x04);
    Unk_AnimFadeParams params;
    params.m_a0 = recA0;
    params.m_a4 = blend;
    params.m_a8 = blend;
    params.m_c8 = recC8;
    params.m_c9_2 = (recFlags >> 2) & 1;
    params.m_c9_3 = (recFlags >> 3) & 1;
    if (hasApRef) {
        params.m_apRef = apRef;
        params.m_hasApRef = 1;
    } else {
        params.m_hasApRef = 0;
    }
    params.m_c9_9 = 0;
    sub_09cd0d0(pLayer, target, &params);
}

// @func 0x0051f990
// Scales a move direction by the directional speed scale of the strafe angle: from 1 to the
// move-mode record's +0xa0 over |angle| 0..90 degrees, then to its +0xa4 over 90..180 (both
// clamped).  A zero-length direction is returned unchanged.  Prints both values when the debug
// byte g_15f70f8 is set.  No callers in the image.
Unk_Vec4 sub_051f990(Character* pPlayer, const Unk_Vec4& dir, float angle)
{
    Unk_Vec4 result = dir;
    const __m128 v = dir.m;
    const __m128 len = UnkV_SafeSqrt(UnkV_Dot3(v, v));
    if (_mm_cvtss_f32(len) > 0.0f) {
        const float absAngle = fabsf(angle);
        const uint8_t* pRec = sub_0472b10(MoveMode(pPlayer));
        const float scale90 = UNK_CAT(float, pRec, 0xa0);
        float scale;
        if (90.0f >= absAngle) {
            float t = absAngle / 90.0f;
            t = t > 0.0f ? t : 0.0f;
            t = t < 1.0f ? t : 1.0f;
            scale = LerpF(1.0f, scale90, t);
        } else {
            float t = (absAngle - 90.0f) / 90.0f;
            t = t > 0.0f ? t : 0.0f;
            t = t < 1.0f ? t : 1.0f;
            scale = LerpF(scale90, UNK_CAT(float, pRec, 0xa4), t);
        }
        if (g_15f70f8) {
            sub_0c84610(2);
            sub_0c84640("Strafe angle = %f\n", (double)angle);
            sub_0c84610(2);
            sub_0c84640("Directional speed scale = %f\n", (double)scale);
        }
        result.m = _mm_mul_ps(_mm_set1_ps(scale), v);
    }
    return result;
}

// @func 0x0051fb30
// Thunk to the move action controller factory of t1-player-strafe-state.cpp (tail jump).
// Caller 0x49db3b stores the result at player +0x1190.
void* sub_051fb30()
{
    return sub_0500180();
}

// @func 0x0051fb40
// Empty.  Caller 0x518110.
void sub_051fb40()
{
}

// @func 0x0051fb50
// Empty.  Caller 0x4a74e0.
void sub_051fb50()
{
}
