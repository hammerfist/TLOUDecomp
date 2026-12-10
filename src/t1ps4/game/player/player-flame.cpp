// t1ps4/src/game/player/player-flame.cpp (TU 561, 0x57bdb0..0x57dda8, 17 functions).
// Reconstruction by o55-gply-5.  Path from the assert __FILE__ string in CatchOnFire and
// PlayFlameAnims.
//
// The player's flame controller (placeholder Unk_14bf1c8, named after its vtable; 0x210 bytes,
// allocated by the factory 0x57be70, called from player.cpp 0x49d6b0).  It derives from the
// move action controller of gamelib/player/moveactioncontroller.cpp (TU 829; constructor
// 0x7f4ad0, vtable 0x14e3a80, AllocatorHeap at +0x10, owner at +0x118), whose class is
// file-local there: this file keeps its own view of it, like player-pickup.cpp, player-face.cpp
// and player-hands.cpp (proposal: move MoveActionController into unk/gamelib-player.h).
// Members: a sphere cast job at +0x130 (TU 958, constructor 0x936f00, destructor 0x927c10) and
// the frame stamp of the last CatchOnFire at +0x200.
//
// Each update (slot 0x30) finds the nearest flame source: a spline of type 0x863a2d99
// (catmull-rom manager, within 4 m) and a record of the TU 54 list (within 2 m of its radius),
// keeping the closer one.  With a source the controller plays the 'flinch' animations on four
// anim layers (0x609b42e3 / 0xf099a02f on one side, 0x10043999 / 0x8006db55 on the other),
// casts four spheres around the player and, near enough, switches the overlay set of the hazard
// and plays one of four reaction states (0xa7a5ed49, 0xd079ff37, 0xd73a9633, 0xe103b853) on the
// base layer.  Roles [I]; the anim ids are plain string ids.
//
// Vtable 0x14bf1c8 (13 slots): D1 0x57bec0, D0 0x57bf10, 0x7f4b10 (base), relocate 0x57bf60,
// 0x7f4b30 (base), 0x439ac0 (empty, other TU), 0x57bf70, 0x57c5d0, 0x57c660, 0x57c720,
// 0x57c780, 0x57cc60, 0x57cd40 CatchOnFire.
//
// Names with evidence: CatchOnFire, PlayFlameAnims (assert function names, recorded earlier).
// Class and member names are placeholders.
#include <stddef.h>
#include <stdint.h>
#include <float.h>

#define UNK_HASHTABLE_H_FILE "../../shared/src\\corelib/containers/hashtable.h"

#include "unk/assert.h"
#include "unk/process.h"          // Process, Clock, sub_0a7f240
#include "unk/game-object.h"      // Character, sub_07dcc00, sub_0927c10
#include "unk/bound-frame.h"      // BoundFrame, Locator
#include "unk/simd-vec.h"
#include "unk/anim-layer.h"       // anim layers, Unk_AnimFadeParams, Unk_AnimOverlays
#include "unk/ndphys.h"           // Unk_CastJob, Unk_CastProbe90, Unk_ProbeFilter28
#include "unk/spline.h"           // g_1643670, sub_07827b0, EvaluateLocal
#include "unk/level.h"            // sub_07a3700, sub_07a3830
#include "unk/memory.h"           // sub_0c6f700
#include "unk/common-audio.h"     // g_1565d90
#include "unk/sfx-process.h"      // g_16207d0
#include "unk/game-ai.h"          // sub_0017270
#include "unk/gamelib-player.h"   // Unk_14b9260, Unk_14b93d0, sub_07be490
#include "unk/game-player.h"      // g_15f5110, sub_04b0050, TU 54 list, sub_06c1510
#include "../../../shared/corelib/memory/allocator-heap.h"   // AllocatorHeap

#define PLAYER_FLAME_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/player-flame.cpp"

#define UNK_VCALL(R, obj, off, ...) \
    ((R(*)(void*, ##__VA_ARGS__))((*(void***)(obj))[(off) / 8]))
#define UNK_AT(T, p, off) (*(T*)((U8*)(p) + (off)))

// View of MoveActionController (moveactioncontroller.cpp, TU 829): only what this TU uses.  The
// destructor is inline: the derived destructors store the base vtable and destroy the heap
// [V 0x57bee3].
class Unk_FlameCtrlBase
{
public:
    Unk_FlameCtrlBase();                                                  // 0x7f4ad0
    virtual ~Unk_FlameCtrlBase() {}
    virtual void vf_10(void* a1, void* pSequencer);                       // +0x10 0x7f4b10
    virtual void vf_18(intptr_t delta, uintptr_t lo, uintptr_t hi);       // +0x18 0x7f4f90 relocate
    virtual void vf_20();                                                 // +0x20 0x7f4b30
    virtual void vf_28();                                                 // +0x28 0x439ac0

    void CreateAction(int id);                                            // 0x7f4b40 [N]
    void sub_07f4cd0(int channel, Unk_MoveAction* pAction);               // 0x7f4cd0
    void sub_07f4e80(int channel, bool anyOwner);                         // 0x7f4e80

    U64           field_08;
    AllocatorHeap m_heap;      // +0x010
    U64           pad_108;
    I32           field_110;
    U32           pad_114;
    Character*    m_pOwner;    // +0x118 [V] the player
    void*         field_120;
};

// Overlay record of a hazard type (two guarded statics in 0x57bdb0).  Roles of the bytes [I]
// from their use in 0x57bf70.
struct Unk_FlameHazard
{
    StringId32 m_overlayId;   // +0x00 [V] overlay set switched on near the hazard
    bool       m_4;           // +0x04 [V] may catch fire (random chance)
    bool       m_5;           // +0x05 [V] close range switches the overlay
    bool       m_6;           // +0x06 [V] flinch animations allowed
};

// Nearest flame source (sret of 0x57cfe0; 0x30 bytes, stack slot 0x57bf85).
struct Unk_FlameHit
{
    Unk_Vec4   m_dir;      // +0x00 [V] direction to the source (unit)
    StringId32 m_type;     // +0x10 [V] hazard type (tag 0x1082322d of the spline, default 0x82b205d5)
    float      m_distSq;   // +0x14 [V] squared distance
    bool       m_18;       // +0x18 [V] source on the far side of the spline [I]
    U8         pad_19[7];
    bool       m_valid;    // +0x20 [V]
};

// Fade-out parameters of the flinch layers (packed in one register: time in the low half,
// mode in the high half [V 0x57d304..0x57d37e]).
struct Unk_FlameFade
{
    float m_time;
    U8    m_mode;
};

class Unk_14bf1c8 : public Unk_FlameCtrlBase
{
public:
    Unk_14bf1c8();
    virtual ~Unk_14bf1c8();
    virtual void vf_18(intptr_t delta, uintptr_t lo, uintptr_t hi);
    virtual void vf_30();                  // +0x30 per-frame update
    virtual bool vf_38();                  // +0x38 a flinch layer exists
    virtual bool vf_40();                  // +0x40
    virtual bool vf_48();                  // +0x48 not in a reaction state
    virtual void vf_50(Unk_Vec4 dir);      // +0x50 start a reaction state
    virtual void vf_58();                  // +0x58 fade the fire layers out at their end
    virtual void CatchOnFire();            // +0x60

    Unk_FlameHit sub_057cfe0(StringId32 splineType);
    void         sub_057d2f0();
    void         sub_057d4a0(Unk_Vec4 dir);
    void         sub_057d770(Unk_Vec4 dir);
    void         PlayFlameAnims(StringId32 addLayer, StringId32 partLayer, StringId32 addAnim,
                                StringId32 partAnim, float fadeTime);

    void*         AnimControl() const { return sub_07dcc00(m_pOwner); }
    Unk_CastJob*  Job() { return (Unk_CastJob*)m_job; }
    Unk_FlameFade GetFade();
    void          FadeOutLayers(StringId32 a, StringId32 b);

    U64             pad_128;
    alignas(16) U8  m_job[0xd0];   // +0x130 [V] sphere cast job (TU 958)
    I32             m_200;         // +0x200 [V] clock frame of the last CatchOnFire
};

// The four reaction states of the base layer (set by vf_50).
static inline bool IsFlameReactionState(StringId32 state)
{
    switch (state) {
    case 0xa7a5ed49:
    case 0xd079ff37:
    case 0xd73a9633:
    case 0xe103b853:
        return true;
    default:
        return false;
    }
}

// Z / X axis of a rotation quaternion (x, y, z, w), as inlined (same sequences as
// push-object-taps.cpp and behavior-avoid.cpp).
static inline __m128 QuatAxisZ(__m128 q)
{
    __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    __m128 sq = _mm_mul_ps(q, q);
    __m128 a = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    __m128 c = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    __m128 n = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat0(sq), UnkV_Splat1(sq)));
    __m128 v = _mm_unpackhi_ps(_mm_unpackhi_ps(a, n), c);
    v = _mm_add_ps(v, v);
    return _mm_add_ps(v, _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
}
static inline __m128 QuatAxisX(__m128 q)
{
    __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    __m128 sq = _mm_mul_ps(q, q);
    __m128 a = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat1(sq), UnkV_Splat2(sq)));
    __m128 b = _mm_sub_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    __m128 c = _mm_add_ps(_mm_mul_ps(x, y), _mm_mul_ps(w, z));
    __m128 r = _mm_unpackhi_ps(_mm_unpackhi_ps(a, b), c);
    return _mm_add_ps(_mm_add_ps(r, r), _mm_set_ss(1.0f));
}

// Unit vector of the horizontal perpendicular of v (v x up, (1,0,0) when degenerate), as
// inlined in 0x57cfe0 and 0x57d770.
static inline __m128 HorizontalSide(__m128 v)
{
    const __m128 ex = _mm_set_ss(1.0f);
    __m128 c = _mm_sub_ps(_mm_mul_ps(v, ex), _mm_mul_ps(_mm_permute_ps(v, 9), _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f)));
    __m128 side = _mm_permute_ps(c, 9);
    return UnkV_NormalizeOr(side, UnkV_Splat0(UnkV_HSum3(_mm_mul_ps(side, side))), ex);
}

// Overlay set table of the anim control (+0x48).
static inline Unk_AnimOverlays* Overlays(void* pAnimControl)
{
    return UNK_AT(Unk_AnimOverlays*, pAnimControl, 0x48);
}

// Fade parameters with the a0..a8 floats zero, the given m_c8 and every flag bit clear (one
// AND with 0xfc00 [V 0x57ce4f]).
static inline void InitPlainFade(Unk_AnimFadeParams& params, U8 c8)
{
    params.m_a0 = 0.0f;
    params.m_a4 = 0.0f;
    params.m_a8 = 0.0f;
    params.m_c8 = c8;
    params.m_hasApRef = 0;
    params.m_c9_9 = 0;
}

// @func 0x0057bdb0
// Overlay record of a hazard type: barbed wire for 0x85813f45, flame otherwise.
const Unk_FlameHazard* sub_057bdb0(StringId32 type)
{
    static Unk_FlameHazard s_flame = { sub_04b0050("hazard-type-flame"), false, false, true };
    static Unk_FlameHazard s_barbedWire = { sub_04b0050("hazard-type-barbed-wire"), false, true, false };
    return type == 0x85813f45 ? &s_barbedWire : &s_flame;
}

// @func 0x0057be70
// Factory (caller 0x49d6b0 in player.cpp).
Unk_14bf1c8* sub_057be70()
{
    return new Unk_14bf1c8;
}

Unk_14bf1c8::Unk_14bf1c8()
{
    sub_0936f00(Job());
    m_200 = 0;
}

// @func 0x0057bec0 sym=_ZN11Unk_14bf1c8D1Ev
// @func 0x0057bf10 sym=_ZN11Unk_14bf1c8D0Ev
Unk_14bf1c8::~Unk_14bf1c8()
{
    sub_0927c10(Job());
}

// @func 0x0057bf60
void Unk_14bf1c8::vf_18(intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    Unk_FlameCtrlBase::vf_18(delta, lo, hi);
}

// @func 0x0057bf70
// Per-frame update.
void Unk_14bf1c8::vf_30()
{
    Unk_FlameHit hit = sub_057cfe0(0x863a2d99);

    // Nearest record of the TU 54 list, within 2 m of its radius.
    Unk_Vec4 pos = m_pOwner->m_boundFrame.GetLocatorWs().m_pos;
    Unk_1569520Rec* pRec = sub_004aab0(sub_004abc0(), &pos);
    bool found;
    __m128 dir;
    float distSq;
    if (pRec == NULL) {
        found = false;
    } else {
        __m128 d = _mm_sub_ps(pos.m, sub_0049df0(pRec).m);
        __m128 len = UnkV_SafeSqrt(UnkV_Dot3(d, d));
        Unk_Vec4 sphere = sub_0049db0(pRec);
        float dist = _mm_cvtss_f32(_mm_sub_ps(len, UnkV_Splat3(sphere.m)));
        dist = dist > 0.0f ? dist : 0.0f;
        if (dist <= 2.0f) {
            distSq = dist * dist;
            __m128 v = _mm_sub_ps(sub_0049df0(pRec).m, pos.m);
            dir = UnkV_NormalizeOr(v, UnkV_Dot3(v, v), _mm_set_ss(1.0f));
            found = true;
        } else {
            found = false;
        }
    }
    // A missing or farther result is replaced (an invalid one even when nothing was found,
    // with the uninitialised vector and distance: as compiled).
    if (!hit.m_valid || (found && hit.m_distSq > distSq)) {
        hit.m_dir.m = dir;
        hit.m_type = 0x82b205d5;
        hit.m_distSq = distSq;
        hit.m_18 = false;
        hit.m_valid = found;
    }

    StringId32 state = sub_09cd890(sub_09fad80(AnimControl()));
    float stick = sub_07be490(&UNK_AT(Unk_PlayerJoypad, m_pOwner, 0x1cb0), 0);
    if (IsFlameReactionState(state) && stick == 0.0f && !vf_40()) {
        sub_07f4e80(0, true);
        CreateAction(0);
        Unk_14b9260* pAction = new Unk_14b9260(new Unk_14b93d0);
        pAction->ValidatePointers();
        sub_07f4cd0(0, pAction);
    }
    vf_58();

    if (!hit.m_valid) {
        sub_057d2f0();
    } else {
        const Unk_FlameHazard* pHazard = sub_057bdb0(hit.m_type);
        if (!IsFlameReactionState(state)) {
            if (sub_0a7f240(m_pOwner) == 0xf60bc7de) {
                if (pHazard->m_5 && (hit.m_distSq < 0.25f || (hit.m_distSq < 0.81f && hit.m_18))) {
                    Overlays(AnimControl())->sub_09ee180(pHazard->m_overlayId, false);
                    sub_057d2f0();
                    vf_50(hit.m_dir);
                    if (pHazard->m_4) {
                        // Random chance in [0, 1) (INFERRED: an inlined range helper, min 0).
                        float r = sub_0c6f700() + 0.0f;
                        if (*(float*)(g_15f5110 + 0x5c) > r && sub_0a7f240(m_pOwner) == 0xe1939f43)
                            CatchOnFire();
                    }
                    goto flinch_done;
                }
                void* pWeapon = UNK_VCALL(void*, m_pOwner, 0x718)(m_pOwner);
                if (pHazard->m_6 && !(pWeapon != NULL && sub_06c1510(pWeapon))
                    && !UNK_VCALL(bool, UNK_AT(void*, m_pOwner, 0x1140), 0x38)(UNK_AT(void*, m_pOwner, 0x1140))) {
                    __m128 fwd = QuatAxisZ(m_pOwner->m_boundFrame.GetLocatorWs().m_rot.m);
                    if (_mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(hit.m_dir.m, fwd))) > -0.4f) {
                        sub_057d4a0(hit.m_dir);
                        goto flinch_done;
                    }
                }
            }
            sub_057d2f0();
        }
    flinch_done:
        sub_057d770(hit.m_dir);
    }

    Unk_AnimOverlays* pOverlays = Overlays(AnimControl());
    pOverlays->sub_09ee180(sub_04b0050(vf_38() ? "flame-active" : "flame-default"), false);
}

// @func 0x0057c5d0
bool Unk_14bf1c8::vf_38()
{
    Unk_AnimStateLayer* a = sub_09fa100(AnimControl(), 0x609b42e3);
    Unk_AnimStateLayer* b = sub_09fa100(AnimControl(), 0xf099a02f);
    Unk_AnimStateLayer* c = sub_09fa100(AnimControl(), 0x10043999);
    Unk_AnimStateLayer* d = sub_09fa100(AnimControl(), 0x8006db55);
    return a || b || c || d;
}

// @func 0x0057c660
// In a reaction state with the 'flame-big' overlay set, true during the first 0.3 of it.
bool Unk_14bf1c8::vf_40()
{
    StringId32 state = sub_09cd890(sub_09fad80(AnimControl()));
    if (!IsFlameReactionState(state))
        return false;
    if (!Overlays(AnimControl())->IsOverlaySet(sub_04b0050("flame-big")))
        return false;
    return sub_09fbd50(sub_09fad80(AnimControl()))->sub_09e2e50() < 0.3f;
}

// @func 0x0057c720
bool Unk_14bf1c8::vf_48()
{
    return !IsFlameReactionState(sub_09cd890(sub_09fad80(AnimControl())));
}

// @func 0x0057c780
// Picks the reaction state from the direction of the source (front, back, side) when the
// matching cast of the last frame found no obstacle, and plays it on the base layer at the
// player's frame turned towards dir.
void Unk_14bf1c8::vf_50(Unk_Vec4 dir)
{
    // Original bug kept: the four flags are left uninitialised when the job is not valid
    // (as compiled: they are copied from a scratch register [V 0x57c7ae]).
    bool free0, free1, free2, free3;
    if (sub_0937210(Job())) {
        Unk_CastProbe90 probes[4];
        for (int i = 0; i < 4; i++) {
            probes[i].m_start.m = _mm_setzero_ps();
            probes[i].m_dir.m = _mm_setzero_ps();
            probes[i].m_radius = 0.0f;
            probes[i].field_30 = -1.0f;
            probes[i].field_40.m = _mm_setzero_ps();
            probes[i].field_50.m = _mm_setzero_ps();
            probes[i].field_60.m = _mm_setzero_ps();
            probes[i].field_70.m = _mm_setzero_ps();
            probes[i].field_80 = 0;
        }
        sub_092a5c0(Job(), probes, 4);
        free0 = probes[0].field_30 < 0.0f;
        free1 = probes[1].field_30 < 0.0f;
        free2 = probes[2].field_30 < 0.0f;
        free3 = probes[3].field_30 < 0.0f;
    }

    BoundFrame frame(m_pOwner->m_boundFrame);
    __m128 fwd = QuatAxisZ(m_pOwner->m_boundFrame.GetLocatorWs().m_rot.m);
    __m128 right = QuatAxisX(m_pOwner->m_boundFrame.GetLocatorWs().m_rot.m);
    float fwdDot = _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(dir.m, fwd)));
    __m128 rightDot = UnkV_HSum3(_mm_mul_ps(dir.m, right));
    if (sub_04a0d30(m_pOwner))
        rightDot = _mm_xor_ps(rightDot, _mm_set1_ps(-0.0f));
    float side = _mm_cvtss_f32(rightDot);

    StringId32 state;
    if (fwdDot > 0.70710677f) {
        state = 0xd079ff37;
        if (!free3)
            return;
    } else if (fwdDot < -0.70710677f) {
        state = 0xe103b853;
        if (!free2)
            return;
    } else if (side < 0.0f) {
        state = 0xd73a9633;
        if (!free1)
            return;
    } else {
        if (!free0)
            return;
        state = 0xa7a5ed49;
        if (!(side > 0.0f))
            return;
    }

    Unk_Vec4 up(_mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
    frame.sub_0a7c0a0(sub_0c6e230(dir, up, true));
    Unk_AnimStateLayer* pLayer = sub_09fad80(AnimControl());
    Unk_AnimFadeParams params;
    params.m_a0 = 0.0f;
    params.m_a4 = 0.3f;
    params.m_a8 = 0.3f;
    params.m_c8 = 2;
    params.m_apRef = frame;
    params.m_hasApRef = 1;
    params.m_c9_9 = 0;
    sub_09cd0d0(pLayer, state, &params);
}

// @func 0x0057cc60
// Fades the two fire layers out once their current state is past 0.95.
void Unk_14bf1c8::vf_58()
{
    Unk_AnimStateLayer* pLayer = sub_09fa100(AnimControl(), 0x7f24f808);
    if (pLayer && sub_09fbd50(pLayer)->sub_09e2e50() > 0.95f)
        sub_09fb640(AnimControl(), 0x7f24f808, 1, 0.2f);
    pLayer = sub_09fa100(AnimControl(), 0xd7f74e5b);
    if (pLayer && sub_09fbd50(pLayer)->sub_09e2e50() > 0.95f)
        sub_09fb640(AnimControl(), 0xd7f74e5b, 1, 0.2f);
}

// @func 0x0057cd40
// At most once per 1500 clock ticks (5 s): creates the two fire layers that are missing and
// plays 0x498a36d6 / 0xb78db079 on them.
void Unk_14bf1c8::CatchOnFire()
{
    I32 frame = m_pOwner->field_b0->m_frame;
    if (frame - m_200 <= 1500)
        return;
    m_200 = frame;

    if (!sub_09fa100(AnimControl(), 0x7f24f808)) {
        AnimLayer* pAddLayer = sub_09f9540(AnimControl(), 0x7f24f808, 2, 0x80);
        RECON_ASSERT(pAddLayer, "pAddLayer", PLAYER_FLAME_FILE, "CatchOnFire", 0x162);
        sub_09f5120(pAddLayer, 1, 1.0f, 0.2f);
        Unk_AnimFadeParams params;
        InitPlainFade(params, 2);
        sub_09cd0d0(static_cast<Unk_AnimStateLayer*>(pAddLayer), 0x498a36d6, &params);
    }
    if (!sub_09fa100(AnimControl(), 0xd7f74e5b)) {
        AnimLayer* pPartLayer = sub_09f9540(AnimControl(), 0xd7f74e5b, 1, 0x80);
        RECON_ASSERT(pPartLayer, "pPartLayer", PLAYER_FLAME_FILE, "CatchOnFire", 0x16b);
        sub_09f5120(pPartLayer, 1, 1.0f, 0.2f);
        Unk_AnimFadeParams params;
        InitPlainFade(params, 2);
        sub_09cd0d0(static_cast<Unk_AnimStateLayer*>(pPartLayer), 0xb78db079, &params);
    }
}

// @func 0x0057cfe0
// Nearest spline of the given type within 4 m: direction to its closest point, hazard type
// (tag 0x1082322d) and squared distance.
Unk_FlameHit Unk_14bf1c8::sub_057cfe0(StringId32 splineType)
{
    Unk_FlameHit hit;
    hit.m_valid = false;
    Unk_Vec4 pos = m_pOwner->m_boundFrame.GetLocatorWs().m_pos;
    Unk_CatmullRom* splines[0x20];
    I32 n = sub_07827b0(&g_1643670, pos, splines, 0x20, splineType, 0, 4.0f);
    float best = FLT_MAX;
    for (I32 i = 0; i < n; i++) {
        sub_0787b80(splines[i], &pos, -1, NULL);
        Unk_CatmullRom* pSpline = splines[i];
        Unk_CatmullRomParam param = sub_0786e20(pSpline);
        Unk_Vec4 closest, v1, tangent;
        EvaluateLocal(pSpline, param.m_segment, param.m_t, &closest, &v1, &tangent);
        __m128 d = _mm_sub_ps(closest.m, pos.m);
        float distSq = _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(d, d)));
        if (best > distSq) {
            best = distSq;
            __m128 side = HorizontalSide(tangent.m);
            __m128 dir = UnkV_NormalizeOr(d, _mm_set1_ps(distSq), _mm_set_ss(1.0f));
            float dot = _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(_mm_sub_ps(_mm_setzero_ps(), side), dir)));
            if (dot > 0.0f)
                dir = _mm_sub_ps(_mm_setzero_ps(), dir);
            StringId32 def = 0x82b205d5;
            const StringId32* pType = &def;
            const Unk_CatmullRomData* pData = splines[i]->m_pData;
            if (pData) {
                const Unk_ParamEntry* e = sub_07a3700(0x1082322d, pData->m_numTags, pData->m_tags);
                if (e)
                    pType = sub_07a3830(e, &def);
            }
            hit.m_dir.m = dir;
            hit.m_type = *pType;
            hit.m_distSq = best;
            hit.m_18 = dot > 0.0f;
            hit.m_valid = true;
        }
    }
    return hit;
}

// Fade-out of the flinch layers by the owner's state: 0.5 s in state 0x12d842c0, 1.2 s mode 3
// in state 0xf60bc7de, else 0.1 s; 0.2 s mode 2 whenever the object at owner +0x1140 says so
// (slot 0x38).  Inlined twice per caller.
inline Unk_FlameFade Unk_14bf1c8::GetFade()
{
    Unk_FlameFade fade = { 0.1f, 1 };
    switch (sub_0a7f240(m_pOwner)) {
    case 0xf60bc7de:
        fade.m_time = 1.2f;
        fade.m_mode = 3;
        break;
    case 0x12d842c0:
        fade.m_time = 0.5f;
        break;
    }
    void* p = UNK_AT(void*, m_pOwner, 0x1140);
    if (UNK_VCALL(bool, p, 0x38)(p)) {
        fade.m_time = 0.2f;
        fade.m_mode = 2;
    }
    return fade;
}

inline void Unk_14bf1c8::FadeOutLayers(StringId32 a, StringId32 b)
{
    Unk_FlameFade fade = GetFade();
    sub_09fb640(AnimControl(), a, fade.m_mode, fade.m_time);
    sub_09fb640(AnimControl(), b, fade.m_mode, fade.m_time);
}

// @func 0x0057d2f0
// Fades all four flinch layers out.
void Unk_14bf1c8::sub_057d2f0()
{
    FadeOutLayers(0x609b42e3, 0xf099a02f);
    FadeOutLayers(0x10043999, 0x8006db55);
}

// @func 0x0057d4a0
// Flinch away from dir: the layer pair of the side the source is on plays, the other one fades
// out.  Fade-in time 0.2 s in base-layer state 0x16a1bfe8, else 1 s.
void Unk_14bf1c8::sub_057d4a0(Unk_Vec4 dir)
{
    __m128 right = QuatAxisX(m_pOwner->m_boundFrame.GetLocatorWs().m_rot.m);
    float d = _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(right, dir.m)));
    float fadeTime = sub_09cd890(sub_09fad80(AnimControl())) == 0x16a1bfe8 ? 0.2f : 1.0f;
    if (d < 0.0f) {
        FadeOutLayers(0x10043999, 0x8006db55);
        PlayFlameAnims(0x609b42e3, 0xf099a02f, 0xfeec11d7, 0xcb562dcc, fadeTime);
    } else {
        PlayFlameAnims(0x10043999, 0x8006db55, 0x8e736aad, 0xbbc956b6, fadeTime);
        FadeOutLayers(0x609b42e3, 0xf099a02f);
    }
}

// @func 0x0057d770
// Kicks four sphere casts (radius 0.1) from 0.6 m above the player: both ways along the
// horizontal perpendicular of dir and both ways along 2 * dir (turned to the player's front);
// read back by vf_50 on the next frame.
void Unk_14bf1c8::sub_057d770(Unk_Vec4 dir)
{
    __m128 dir2 = _mm_add_ps(dir.m, dir.m);
    __m128 fwd = QuatAxisZ(m_pOwner->m_boundFrame.GetLocatorWs().m_rot.m);
    float fd = _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(dir2, fwd)));
    __m128 side = HorizontalSide(dir.m);
    Unk_CastProbe90 probes[4];
    for (int i = 0; i < 4; i++) {
        probes[i].m_start.m = _mm_setzero_ps();
        probes[i].m_dir.m = _mm_setzero_ps();
        probes[i].m_radius = 0.0f;
        probes[i].field_30 = -1.0f;
        probes[i].field_40.m = _mm_setzero_ps();
        probes[i].field_50.m = _mm_setzero_ps();
        probes[i].field_60.m = _mm_setzero_ps();
        probes[i].field_70.m = _mm_setzero_ps();
        probes[i].field_80 = 0;
    }
    if (fd < 0.0f)
        dir2 = _mm_sub_ps(_mm_setzero_ps(), dir2);
    __m128 start = _mm_add_ps(m_pOwner->m_boundFrame.GetLocatorWs().m_pos.m, _mm_setr_ps(0.0f, 0.6f, 0.0f, 0.6f));
    probes[0].m_start.m = start;
    probes[0].m_dir.m = side;
    probes[0].m_radius = 0.1f;
    probes[1].m_start.m = start;
    probes[1].m_dir.m = _mm_sub_ps(_mm_setzero_ps(), side);
    probes[1].m_radius = 0.1f;
    probes[2].m_start.m = start;
    probes[2].m_dir.m = dir2;
    probes[2].m_radius = 0.1f;
    probes[3].m_start.m = start;
    probes[3].m_dir.m = _mm_sub_ps(_mm_setzero_ps(), dir2);
    probes[3].m_radius = 0.1f;
    sub_0929d40("", 0, "");
    Unk_ProbeFilter28 filter;
    filter.m_layers = 0x10001a;
    filter.field_08 = 0;
    filter.field_10 = NULL;
    filter.field_18 = 0;
    filter.field_20 = 0;
    sub_092a4f0(Job(), probes, 4, &filter, 0, 1);
}

// @func 0x0057daf0
// Creates the missing layers of a flinch pair (additive 'pAddLayer', partial 'pPartLayer'),
// fades them in over fadeTime and plays the two anims; a new partial layer also requests the
// dialog 0x36679bb5 for the player.
void Unk_14bf1c8::PlayFlameAnims(StringId32 addLayer, StringId32 partLayer, StringId32 addAnim,
                                 StringId32 partAnim, float fadeTime)
{
    if (!sub_09fa100(AnimControl(), addLayer)) {
        AnimLayer* pAddLayer = sub_09f9540(AnimControl(), addLayer, 2, 0x80);
        RECON_ASSERT(pAddLayer, "pAddLayer", PLAYER_FLAME_FILE, "PlayFlameAnims", 0xb6);
        sub_09f5120(pAddLayer, 1, 1.0f, fadeTime);
        Unk_AnimFadeParams params;
        InitPlainFade(params, 5);
        sub_09cd0d0(static_cast<Unk_AnimStateLayer*>(pAddLayer), addAnim, &params);
    }
    if (!sub_09fa100(AnimControl(), partLayer)) {
        AnimLayer* pPartLayer = sub_09f9540(AnimControl(), partLayer, 1, 0x80);
        RECON_ASSERT(pPartLayer, "pPartLayer", PLAYER_FLAME_FILE, "PlayFlameAnims", 0xbf);
        sub_09f5120(pPartLayer, 1, 1.0f, fadeTime);
        Unk_AnimFadeParams params;
        InitPlainFade(params, 5);
        sub_09cd0d0(static_cast<Unk_AnimStateLayer*>(pPartLayer), partAnim, &params);
        sub_0017270(g_1565d90, 0x36679bb5, m_pOwner, NULL, &g_16207d0, NULL);
    }
}
