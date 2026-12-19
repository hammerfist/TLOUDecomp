// t1ps4/src/game/player/player-prone.cpp (TU 546, 0x5421e0..0x5445e6, 25 functions; 25 here).
// Reconstruction by o55-gply-6 and player9.  Path from the unique source path string of the TU.
//
// The player's prone mode: a move action controller (placeholder Unk_14bde30, named after its
// vtable; 0x130 bytes, factory 0x5424b0) derived from the move action controller of
// gamelib/player/moveactioncontroller.cpp (TU 829; constructor 0x7f4ad0, vtable 0x14e3a80,
// AllocatorHeap at +0x10, owner at +0x118), whose class is declared in
// unk/gamelib-player.h (MoveActionController; moved there by o55-gmac-1).  And the
// Player state "Prone" (record g_15f7638 registered as 'Player' / 'Prone', priority 4; state
// object Unk_PlayerProne, 0xf0 bytes, vtable 0x14bdeb0) on the Player state base of
// unk/game-player.h.  Both read the prone settings record looked up by the player's settings id
// (player +0x1bb0, Unk_ProneSettings below).
//
// Controller vtable 0x14bde30 (14 slots): D1 0x542550, D0 0x542570, 0x7f4b10 (base), relocate
// 0x5425a0, 0x7f4b30 (base), 0x439ac0 (empty, other TU), 0x5425b0, 0x5427f0, 0x542800, 0x542810,
// 0x542840, 0x5429e0, 0x543050, 0x543080.
// State vtable 0x14bdeb0 (19 slots): D1 0x5430c0, D0 0x5430d0, OnEvent 0x5430f0, Enter
// 0x5431d0, Exit 0x543250, Update 0x543320, Relocate 0xa7d4d0, then the Player state slots of
// Unk_PlayerStateBase with 0x544510 / 0x544520 / 0x544560 at +0x40 / +0x48 / +0x50.
//
// Names with evidence: Player / Prone (state registration strings; the DB names of 0x5424f0,
// 0x5430c0 and 0x5430d0 come from them).  Other names are placeholders.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/process.h"          // Process, Unk_Event, Unk_ProcessFrames, sub_0a7f1b0
#include "unk/game-object.h"      // NdGameObject, Unk_ProcessStateObj, Unk_StateRecord, sub_001b9a0
#include "unk/bound-frame.h"      // BoundFrame, Locator, UnkQ_Rotate, UnkQ_Mul
#include "unk/anim-layer.h"       // sub_09fad80, sub_09ce820
#include "unk/camera.h"           // sub_074a020, sub_074f8c0
#include "unk/script.h"           // LookupPointerOrDefault
#include "unk/ndlib-util.h"       // StringToStringId
#include "unk/game-player.h"      // Unk_PlayerStateBase, sub_05421e0, g_15f7638, sub_0510ec0
#include "unk/gamelib-player.h"   // MoveActionController (moveactioncontroller.cpp, TU 829)

void* operator new(size_t size);

#define UNK_VCALL(R, obj, off, ...) \
    ((R(*)(void*, ##__VA_ARGS__))((*(void***)(obj))[(off) / 8]))
#define UNK_AT(T, p, off) (*(T*)((U8*)(p) + (off)))

// Y and Z axes of a rotation quaternion (same sequences as nd-script-funcs.cpp's local copies).
static inline __m128 Unk_QuatAxisY(__m128 q)
{
    __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    __m128 sq = _mm_mul_ps(q, q);
    __m128 a = _mm_sub_ps(_mm_mul_ps(x, y), _mm_mul_ps(w, z));
    __m128 b = _mm_add_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    __m128 c = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat0(sq), UnkV_Splat2(sq)));
    __m128 v = _mm_unpackhi_ps(_mm_unpackhi_ps(a, b), c);
    v = _mm_add_ps(v, v);
    return _mm_add_ps(v, _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
}
static inline __m128 Unk_QuatAxisZ(__m128 q)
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

// Prone settings record (LookupPointerOrDefault of the player's +0x1bb0 id).  Only the fields
// this TU reads; roles [I].  File-local view.
struct Unk_ProneSettings
{
    U8         pad_00[8];
    U32        field_08;   // +0x08 [V 0x54270b] (slot +0x30)
    StringId32 field_0c;   // +0x0c [V 0x54312a] response to event 0xf8a92fa7
    U8         pad_10[0x10];
    StringId32 field_20;   // +0x20 [V 0x543163] camera shake animation on event 0xcf1e6407
    U8         pad_24[0x30];
    float      field_54;   // +0x54 [V 0x54282d]
    U8         pad_58[9];
    bool       field_61;   // +0x61 [V 0x542600]
    U8         pad_62[2];
    float      field_64;   // +0x64 [V 0x542914] camera distance limit
    U8         field_68;   // +0x68 [V 0x54306d] compared as a byte (cmp 0; sete)
    bool       field_69;   // +0x69 [V 0x5426f5]
    U8         pad_6a;
    U8         field_6b;   // +0x6b [V 0x5430a1] compared as a byte (cmp 0; setne)
    U8         field_6c;
    U8         field_6d;
};

static inline const Unk_ProneSettings* Unk_GetProneSettings(const void* pPlayer)
{
    return (const Unk_ProneSettings*)LookupPointerOrDefault(UNK_AT(U32, pPlayer, 0x1bb0), NULL);
}

class Unk_14bde30 : public MoveActionController
{
public:
    virtual ~Unk_14bde30();
    virtual void     vf_18(intptr_t delta, uintptr_t lo, uintptr_t hi);
    virtual void     vf_30(const BoundFrame* pFrame);   // +0x30 0x5425b0
    virtual void     vf_38();                           // +0x38
    virtual void     vf_40();                           // +0x40
    virtual float    vf_48();                           // +0x48
    virtual Unk_Vec4 vf_50();                           // +0x50
    virtual void     vf_58();                           // +0x58 0x5429e0
    virtual bool     vf_60();                           // +0x60
    virtual bool     vf_68();                           // +0x68

    U64 pad_128;   // sizeof 0x130 [V 0x5424b6]
};

class Unk_PlayerProne : public Unk_PlayerStateBase
{
public:
    virtual ~Unk_PlayerProne();
    virtual void     OnEvent(Unk_Event* pEvent);   // +0x10
    virtual void     Enter();                      // +0x18
    virtual void     Exit();                       // +0x20 0x543250
    virtual void     Update();                     // +0x28 0x543320
    virtual void     vf_40();                      // +0x40
    virtual void     vf_48();                      // +0x48
    virtual Unk_Vec4 vf_50();                      // +0x50
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);

    U8         pad_18[8];
    BoundFrame m_frame20;   // +0x20 [V 0x542519] (used by the Update)
    BoundFrame m_frame80;   // +0x80 [V 0x542525]
    bool       m_e0;        // +0xe0 [V] cleared by Enter
    bool       m_e1;        // +0xe1 [V] set once vf_48 has called slot +0x58 of player +0x1160
    bool       m_e2;        // +0xe2 [V] set by Enter when it called slot +0x38 of player +0x1160
    bool       m_e3;        // +0xe3 [V] cleared by Enter
    U8         pad_e4[0xc]; // sizeof 0xf0 [V 0x5424fa]
};

Unk_StateRecord g_15f7638;

// @func 0x005421e0
// The object's frame moved by the locator of its animation's channel 0x306c3455 (identity
// when the channel is not valid), then rotated to look along its -Z with its Y as up, and its
// position set again (to itself).  Roles [I].
BoundFrame sub_05421e0(NdGameObject* pObj)
{
    bool valid = false;
    Locator align = sub_09ce820(sub_09fad80(sub_07dcc00(pObj)), 0x306c3455, &valid, NULL, NULL);
    if (!valid)
        align = Locator(_mm_setzero_ps(), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));

    BoundFrame frame(pObj->m_boundFrame);
    const Locator loc = frame.GetLocatorWs();
    frame.SetLocatorWs(Locator(_mm_add_ps(UnkQ_Rotate(loc.m_rot.m, align.m_pos.m), loc.m_pos.m),
                               UnkQ_Mul(loc.m_rot.m, align.m_rot.m)));
    const Unk_Vec4 fwd(_mm_sub_ps(_mm_setzero_ps(), Unk_QuatAxisZ(frame.GetLocatorWs().m_rot.m)));
    const Unk_Vec4 up(Unk_QuatAxisY(frame.GetLocatorWs().m_rot.m));
    frame.sub_0a7c0a0(sub_0c6e230(fwd, up, true));
    frame.GetLocatorWs();   // result unused [V 0x54246e]
    frame.sub_0a7c000(frame.GetLocatorWs().m_pos);
    return frame;
}

// @func 0x005424b0
// Factory of the prone controller (one caller).
Unk_14bde30* sub_05424b0()
{
    return new Unk_14bde30;
}

// @func 0x005424f0 sym=_ZN15Unk_PlayerProne12StateFactoryEPK15Unk_StateRecordPv
Unk_ProcessStateObj* Unk_PlayerProne::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Unk_PlayerProne* s = new Unk_PlayerProne;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x00542540
bool sub_0542540(Process* p)
{
    return sub_0a802a0(p, &g_15f7638);
}

// @func 0x00542550 sym=_ZN11Unk_14bde30D1Ev
Unk_14bde30::~Unk_14bde30()
{
}

// @func 0x00542570 sym=_ZN11Unk_14bde30D0Ev

// @func 0x005425a0
void Unk_14bde30::vf_18(intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    MoveActionController::vf_18(delta, lo, hi);
}

// @func 0x005427f0
void Unk_14bde30::vf_38()
{
}

// @func 0x00542800
void Unk_14bde30::vf_40()
{
}

// @func 0x00542810
// Settings +0x54, or 1 without settings.
float Unk_14bde30::vf_48()
{
    const Unk_ProneSettings* pSettings = Unk_GetProneSettings(m_pOwner);
    if (pSettings != NULL)
        return pSettings->field_54;
    return 1.0f;
}

// @func 0x00542840
// The aim target of the player's aim object (+0x1090), replaced by a point 4 m along the camera's
// Z axis when the camera is nearer to it than settings +0x64.  Roles [I].
Unk_Vec4 Unk_14bde30::vf_50()
{
    NdGameObject* pPlayer = m_pOwner;
    U64 aimOut = 0;
    Unk_Vec4 target = sub_0510ec0(UNK_AT(void*, pPlayer, 0x1090), &aimOut);
    const __m128 d = _mm_sub_ps(sub_074a020(UNK_AT(I32, pPlayer, 0x27d4)).m_pos.m, target.m);
    const Unk_ProneSettings* pSettings = Unk_GetProneSettings(m_pOwner);
    if (pSettings != NULL && pSettings->field_64 > _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d, d)))) {
        const __m128 camPos = sub_074a020(UNK_AT(I32, pPlayer, 0x27d4)).m_pos.m;
        const __m128 camZ = Unk_QuatAxisZ(sub_074a020(UNK_AT(I32, pPlayer, 0x27d4)).m_rot.m);
        target.m = _mm_add_ps(_mm_mul_ps(camZ, _mm_set1_ps(4.0f)), camPos);
    }
    return target;
}

// @func 0x00543050
// Not settings +0x68 (true without settings).
bool Unk_14bde30::vf_60()
{
    const Unk_ProneSettings* pSettings = Unk_GetProneSettings(m_pOwner);
    // Q14: Match the branch order at the return.
    if (pSettings == NULL || pSettings->field_68 == 0) return true;
    return false;
}

// @func 0x00543080
// Settings +0x6b (false without settings).
bool Unk_14bde30::vf_68()
{
    const Unk_ProneSettings* pSettings = Unk_GetProneSettings(m_pOwner);
    return pSettings != NULL && pSettings->field_6b != 0;
}

// @func 0x005430c0 sym=_ZN15Unk_PlayerProneD1Ev
Unk_PlayerProne::~Unk_PlayerProne()
{
}

// @func 0x005430d0 sym=_ZN15Unk_PlayerProneD0Ev

// @func 0x005430f0
// Event 0xcf1e6407: camera shake 0x4fd780a2 with the settings' animation +0x20 (when set), and
// not passed on.  Event 0xf8a92fa7: the settings' +0x0c (when set) becomes the response (type 3).
// Everything else goes to the Player state base.  Roles [I].
void Unk_PlayerProne::OnEvent(Unk_Event* pEvent)
{
    Process* pPlayer = m_pOwner;
    switch (pEvent->m_message) {
    case 0xcf1e6407: {
        const Unk_ProneSettings* pSettings = Unk_GetProneSettings(pPlayer);
        if (pSettings != NULL && pSettings->field_20 != 0) {
            Unk_ProcessFrames fade;
            fade.m_value = 0;
            Unk_ProcessFrames hold;
            hold.m_value = 0;
            sub_074f8c0(UNK_AT(I32, pPlayer, 0x27d4), 0x4fd780a2, 0x4fd780a2, pSettings->field_20, fade, hold,
                        1.0f, 0.0f, 1.0f, false, true, false);
        }
        return;
    }
    case 0xf8a92fa7: {
        const Unk_ProneSettings* pSettings = Unk_GetProneSettings(pPlayer);
        if (pSettings != NULL && pSettings->field_0c != 0) {
            // INFERRED: a 32-bit boxed value (type 3) written field by field [V 0x543131].
            UNK_AT(U32, &pEvent->m_response, 0) = pSettings->field_0c;
            pEvent->m_response.m_type = 3;
        }
        break;
    }
    }
    Unk_PlayerStateBase::OnEvent(pEvent);
}

// @func 0x005431d0
// Unless the player is in state 0x6074763 (sub_0a7f1b0), calls slot +0x38 of the player's
// +0x1160 object and remembers it (m_e2); then slot +0x328 of the +0x1088 object when its slot
// +0x2f8 says so.  Roles [I].
void Unk_PlayerProne::Enter()
{
    Process* pPlayer = m_pOwner;
    m_e2 = false;
    m_e3 = false;
    if (!sub_0a7f1b0(pPlayer, 0x6074763)) {
        void* p1160 = UNK_AT(void*, pPlayer, 0x1160);
        UNK_VCALL(void, p1160, 0x38)(p1160);
        m_e2 = true;
    }
    m_e0 = false;
    m_e1 = false;
    void* p1088 = UNK_AT(void*, pPlayer, 0x1088);
    if (UNK_VCALL(bool, p1088, 0x2f8)(p1088)) {
        p1088 = UNK_AT(void*, pPlayer, 0x1088);
        UNK_VCALL(void, p1088, 0x328)(p1088);
    }
}

// @func 0x00544510
void Unk_PlayerProne::vf_40()
{
}

// @func 0x00544520
// Once: slot +0x58 of the player's +0x1160 object.
void Unk_PlayerProne::vf_48()
{
    if (!m_e1) {
        void* p1160 = UNK_AT(void*, m_pOwner, 0x1160);
        UNK_VCALL(void, p1160, 0x58)(p1160);
        m_e1 = true;
    }
}

// @func 0x00544560
// Position of the player's screen camera.
Unk_Vec4 Unk_PlayerProne::vf_50()
{
    return sub_074a020(UNK_AT(I32, m_pOwner, 0x27d4)).m_pos;
}

// @func 0x005445a0 sym=_GLOBAL__sub_I_player_prone.cpp
static void RegisterStates()
{
    sub_001b9a0(&g_15f7638, "Player", "Prone", Unk_PlayerProne::StateFactory, StringToStringId("Prone", true), 4);
}
static struct Unk_Init546 { Unk_Init546() { RegisterStates(); } } s_init546;

#include "unk/player-prone-update.h"

static Unk_AimSettings* ProneAim(Process* p)
{
    return (Unk_AimSettings*)(g_15ea780 + 0x50 * (U64)UNK_AT(U32, p, 0x27d4));
}

// [V] 0x1085fb0 is called twice per angle with selectors 0,1. [I] sine and cosine.
static __m128 ProneTurn(__m128 axis, float radians)
{
    const float h = radians * 0.5f;
    __m128 xyz = _mm_mul_ps(axis, _mm_set1_ps(sub_1085fb0(h, 0, 0)));
    __m128 q = _mm_blend_ps(xyz, _mm_set1_ps(sub_1085fb0(h, 1, 0)), 8);
    return _mm_mul_ps(q, UnkV_RsqrtNR(UnkV_Dot4(q, q)));
}
static __m128 ProneRotate(__m128 v, __m128 axis, float radians)
{
    return UnkQ_Rotate(ProneTurn(axis, radians), v);
}

// As in TU543, from the two successive look directions.
static inline __m128 ProneArc(__m128 from, __m128 to)
{
    __m128 q = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    float dot = _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(from, to)));
    if (0.999999f > dot) {
        __m128 c = _mm_sub_ps(_mm_mul_ps(from, _mm_permute_ps(to, 9)), _mm_mul_ps(_mm_permute_ps(from, 9), to));
        __m128 cSq = UnkV_Splat0(UnkV_HSum3(_mm_permute_ps(_mm_mul_ps(c, c), 9)));
        float len = _mm_cvtss_f32(UnkV_SafeSqrt(cSq));
        if (len > 1e-5f) {
            float h = dot * 0.5f;
            float cw2 = h + 0.5f;
            float cw = cw2 <= 0.0f ? 0.0f : sqrtf(cw2);
            float sw2 = 0.5f - h;
            float sw = sw2 <= 0.0f ? 0.0f : sqrtf(sw2);
            __m128 v = _mm_mul_ps(_mm_permute_ps(c, 9), _mm_set1_ps(sw / len));
            __m128 p = _mm_castpd_ps(_mm_blend_pd(_mm_castps_pd(v),
                                                  _mm_castps_pd(_mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f)), 2));
            __m128 v4 = _mm_shuffle_ps(p, _mm_shuffle_ps(v, p, 0xf6), 0x84);
            __m128 cwv = _mm_permute_ps(_mm_set_ss(cw), 0x24);
            q = _mm_shuffle_ps(v4, _mm_shuffle_ps(cwv, v4, 0xe7), 0x24);
        } else if (0.0f > dot) {
            q = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
        }
    }
    return q;
}

static void ProneLookAt(CameraControl* camera, BoundFrame& frame, const Unk_ProneSettings* s,
                        const Unk_Vec4& up, const Unk_Vec4& forward)
{
    __m128 right = UnkQ_Rotate(frame.GetLocatorWs().m_rot.m, _mm_setr_ps(1,0,0,0));
    float r = sub_0c6f700();
    float pitch = UNK_AT(float, s, 0x44) + r * (UNK_AT(float, s, 0x48) - UNK_AT(float, s, 0x44));
    r = sub_0c6f700();
    float lo = UNK_AT(float, s, 0x4c);
    float yaw = r * (UNK_AT(float, s, 0x50) - lo);
    yaw += sub_0c6f700() < 0.5f ? -lo : lo;
    __m128 fwd = forward.m;
    fwd = ProneRotate(fwd, right, pitch * -0.017453292f);
    fwd = ProneRotate(fwd, up.m, yaw * 0.017453292f);
    Unk_Vec4 at = _mm_add_ps(_mm_mul_ps(fwd, _mm_set1_ps(100)), frame.GetLocatorWs().m_pos.m);
    UNK_VCALL(void, camera, 0x290, const Unk_Vec4&, int, int, int)(camera, at, 1, 1, 0);
}

// @func 0x005425b0
void Unk_14bde30::vf_30(const BoundFrame* pFrame)
{
    auto* controller = UNK_AT(void*, m_pOwner, 0x1090);
    UNK_VCALL(void, controller, 0x50)(controller);
    auto* settings = Unk_GetProneSettings(m_pOwner);
    float phase = 0;
    if (settings && settings->field_61)
        phase = sub_09fbd50(sub_09fad80(sub_07dcc00(m_pOwner)))->sub_09e2e50();
    CreateAction(0);
    auto* action = new Unk_14b9260(new Unk_14b9008);
    action->ValidatePointers();
    sub_07f4cd0(0, action);
    if (!settings->field_68) {
        auto* slots = UNK_AT(void*, m_pOwner, 0x1088);
        UNK_VCALL(void, slots, 0xd8, int)(slots, 1);
    }
    auto* layer = sub_09fad80(sub_07dcc00(m_pOwner));
    U32 id = settings->field_69 ? 0xe027c728 : 0x056246cc;
    Unk_AnimFadeParams params;
    params.m_60.row[0].m = _mm_setr_ps(1, 1, 300, 1);
    params.m_a0 = phase;
    params.m_a4 = params.m_a8 = UNK_AT(float, settings, 8);
    params.m_c8 = 2;
    if (pFrame)
        params.m_apRef = *pFrame;
    params.m_hasApRef = pFrame != nullptr;
    params.m_c9_9 = 0;
    sub_09cd0d0(layer, id, &params);
}

// @func 0x005429e0
void Unk_14bde30::vf_58()
{
    auto* s = Unk_GetProneSettings(m_pOwner);
    if (!s) {
        sub_0776d40(&g_1642b90, "Couldn't find prone settings %s\n", "");
        return;
    }
    if (UNK_AT(U8, s, 0x60))
        return;
    BoundFrame frame = sub_05421e0(m_pOwner);
    alignas(16) U8 params[0x70];
    sub_02a5cb0(params, 11, &frame, UNK_VCALL(void*, m_pOwner, 0x718)(m_pOwner));
    if (UNK_AT(float, s, 0x5c) > 0)
        UNK_AT(float, params, 0xc) = UNK_AT(float, s, 0x5c);
    void* config = g_158a9b0;
    U64 time = (U64(2) << 32) | U32(I32(UNK_AT(float, s, 0x58) * 300.0f));
    sub_028c780(UNK_AT(U32, m_pOwner, 0x27d4), &config, 0, &time, params);
    const auto* key = (const Unk_CameraConfig*)g_158a9b0;
    auto* camera = sub_028c7d0(UNK_AT(I32, m_pOwner, 0x27d4), &key);
    if (!camera)
        return;
    if (UNK_AT(float, s, 0x5c) > 0)
        UNK_VCALL(void, camera, 0x2c8, float)(camera, UNK_AT(float, s, 0x5c));

    __m128 right = UnkQ_Rotate(frame.GetLocatorWs().m_rot.m, _mm_setr_ps(1,0,0,0));
    Unk_Vec4 up = Unk_QuatAxisY(frame.GetLocatorWs().m_rot.m);
    float r = sub_0c6f700();
    float pitch = UNK_AT(float, s, 0x44) + r * (UNK_AT(float, s, 0x48) - UNK_AT(float, s, 0x44));
    r = sub_0c6f700();
    float lo = UNK_AT(float, s, 0x4c);
    float yaw = r * (UNK_AT(float, s, 0x50) - lo);
    yaw += sub_0c6f700() < 0.5f ? -lo : lo;
    __m128 fwd = Unk_QuatAxisZ(frame.GetLocatorWs().m_rot.m);
    fwd = ProneRotate(fwd, right, pitch * -0.017453292f);
    fwd = ProneRotate(fwd, up.m, yaw * 0.017453292f);
    Unk_Vec4 at = _mm_add_ps(_mm_mul_ps(fwd, _mm_set1_ps(100)), frame.GetLocatorWs().m_pos.m);
    UNK_VCALL(void, camera, 0x290, const Unk_Vec4&, int, int, int)(camera, at, 1, 1, 0);
    UNK_VCALL(void, camera, 0x298, const Unk_Vec4&)(camera, up);
    frame.GetLocatorWs();
    auto* aim = ProneAim(m_pOwner); // [V] relptr 0x1512e00 -> 0x15ea780
    sub_04ba4c0(aim);
    sub_04ba5a0(aim);
}

// @func 0x00543250
void Unk_PlayerProne::Exit()
{
    Process* p = m_pOwner;
    sub_04ba4c0(ProneAim(p));
    sub_04ba5a0(ProneAim(p));
    Unk_ProcessFrames fade;
    fade.m_value = 60;
    sub_074fa70(UNK_AT(I32, p, 0x27d4), 0x552b736b, fade);
    if (sub_0a7f1e0(p, 0x6074763))
        return;
    UNK_AT(Unk_14bde30*, p, 0x1160)->vf_40();
    auto* controller = UNK_AT(void*, p, 0x1090);
    UNK_VCALL(void, controller, 0x78)(controller);
    U32 id = sub_04b0070("prone", "default");
    auto* overlay = (Unk_DcAnimOverlaySet*)LookupPointerOrDefault(id, nullptr);
    if (overlay) {
        void* anim = sub_07dcc00((NdGameObject*)p);
        UNK_AT(Unk_AnimOverlays*, anim, 0x48)->SetOverlaySet(overlay, false);
    }
}

// @func 0x00543320
void Unk_PlayerProne::Update()
{
    auto* p = (Character*)m_pOwner;
    U8 on = 1, off = 0;
    I32 duration = 30;
    sub_0bcb980(g_15f5110 + 0x170, &on);
    sub_0bca420(0x056246cc, g_15f5110 + 0x170, &off, 100, &duration, 1.0f);
    auto* s = Unk_GetProneSettings(p);
    if (!s)
        return;
    if (UNK_AT(U8, s, 0x60))
        m_e1 = true;
    auto& screen = UNK_AT(I32, p, 0x27d4);
    if (UNK_AT(U32, s, 0x14) && m_e1 && g_15198f8.sub_00727f0()) {
        Unk_ProcessFrames fade, hold;
        fade.m_value = 60;
        hold.m_value = 30000;
        sub_074f8c0(screen, 0x552b736b, 0x552b736b, UNK_AT(U32, s, 0x14), fade, hold,
                    UNK_AT(float, s, 0x18), 0, UNK_AT(float, s, 0x1c), false, true, false);
    }
    auto& slots = UNK_AT(void*, p, 0x1088);
    if (!s->field_68) {
        auto* pad = (Unk_PlayerJoypad*)((U8*)p + 0x1cb0);
        if (sub_07be4e0(pad, 0x85b15733, false) ||
            (UNK_VCALL(bool, slots, 0x2e0)(slots) && sub_07be4e0(pad, 0x4f2051e6, false))) {
            void* component = UNK_AT(void*, p, 0x1098);
            UNK_VCALL(void, component, 0x58, int)(component, 0);
        }
        UNK_AT(U8, p, 0x2780) = 1;
    }

    if (sub_09cd8b0(sub_09fad80(sub_07dcc00(p))) == 0x056246cc) {
        if (UNK_AT(U8, s, 0x6d)) {
            __m128 view = Unk_QuatAxisZ(sub_074a020(screen).m_rot.m);
            BoundFrame ref;
            sub_09ce530(sub_09fad80(sub_07dcc00(p)), &ref);
            if (!m_e3) {
                m_frame20 = ref;
                m_e3 = true;
            }
            ref.sub_0a7c0a0(sub_0c6e230(Unk_Vec4(_mm_sub_ps(_mm_setzero_ps(), view)),
                                          Unk_Vec4(_mm_setr_ps(0,1,0,0)), true));
            sub_09ce640(sub_09fad80(sub_07dcc00(p)), &ref);
        }
        BoundFrame frame = sub_05421e0(p);
        Unk_Vec4 forward = Unk_QuatAxisZ(frame.GetLocatorWs().m_rot.m);
        alignas(16) U8 params[0x70];
        sub_02a5cb0(params, 11, &frame, UNK_VCALL(void*, p, 0x718)(p));
        if (UNK_AT(float, s, 0x5c) > 0)
            UNK_AT(float, params, 0xc) = UNK_AT(float, s, 0x5c);
        void* config = g_158a9b0;
        U64 time = (U64(2) << 32) | U32(I32(UNK_AT(float, s, 0x58) * 300.0f));
        sub_028c780(screen, &config, 0, &time, params);
        const auto* key = (const Unk_CameraConfig*)g_158a9b0;
        sub_028c7d0(screen, &key);
        Unk_Vec4 up = Unk_QuatAxisY(frame.GetLocatorWs().m_rot.m);
        sub_02f4080(g_158bf10, up);
        if (auto* camera = sub_028c7d0(screen, &key)) {
            if (UNK_AT(float, s, 0x5c) > 0)
                UNK_VCALL(void, camera, 0x2c8, float)(camera, UNK_AT(float, s, 0x5c));
            UNK_VCALL(void, camera, 0x260, int, BoundFrame*)(camera, 11, &frame);
            if (!m_e1 && m_e2)
                ProneLookAt(camera, frame, s, up, forward);
            UNK_VCALL(void, camera, 0x298, const Unk_Vec4&)(camera, up);
            m_e1 = true;
            m_e2 = false;
            auto* aim = ProneAim(p);
            sub_04ba4c0(aim);
            sub_04ba5a0(aim);
            __m128 rot = frame.GetLocatorWs().m_rot.m;
            if (UNK_AT(U8, s, 0x6d))
                rot = m_frame20.GetLocatorWs().m_rot.m;
            __m128 dir = _mm_blend_ps(Unk_QuatAxisZ(rot), _mm_setzero_ps(), 0xa);
            dir = UnkV_NormalizeOr(dir, UnkV_Dot3(dir, dir), _mm_setr_ps(0,0,1,0));
            if (UNK_AT(U8, s, 0x6d))
                dir = _mm_sub_ps(_mm_setzero_ps(), dir);
            Unk_Vec4 facing = sub_0c6e230(Unk_Vec4(dir), up, true);
            float left = UNK_AT(float, s, 0x24), right = UNK_AT(float, s, 0x28);
            Unk_Vec4 center = UnkQ_Mul(facing.m, ProneTurn(up.m, (left - right) * 0.5f * 0.017453292f));
            OverideHorizontalAngularConstraints(aim, (left + right) * 0.5f, (const Unk_Float4&)center, 0);
            OverideVerticalAngularConstraints(aim, UNK_AT(float, s, 0x38), UNK_AT(float, s, 0x34));
            if (m_e0 && !UNK_AT(U8, s, 0x6d)) {
                __m128 prev = Unk_QuatAxisZ(m_frame80.GetLocatorWs().m_rot.m);
                __m128 curr = Unk_QuatAxisZ(frame.GetLocatorWs().m_rot.m);
                Unk_Vec4 turn = ProneArc(prev, curr);
                UNK_VCALL(void, camera, 0x308, const Unk_Vec4&)(camera, turn);
            }
            m_e0 = true;
            m_frame80 = frame;
        }

        auto look = UNK_AT(Unk_14bde30*, p, 0x1160)->vf_50();
        U32 point = UNK_VCALL(int, slots, 0x2a0)(slots) ? 0x3411880a : 0x879756d8;
        U8 index = FindAttachPoint(p, point);
        float a = UNK_AT(float, s, 0x3c), b = UNK_AT(float, s, 0x40);
        auto pos = GetLocator(sub_07e05f0(p), index).m_pos;
        auto* component = UNK_AT(void*, p, 0x1090);
        float x = UNK_AT(float, s, 0x2c), y = UNK_AT(float, s, 0x30);
        UNK_VCALL(void, component, 0x58, Unk_Vec4*, Unk_Vec4*, Unk_Vec4*, int, U8, float, float, float, float)(
            component, &pos, &look, &forward, 0, s->field_68, x > 0 ? x : UNK_AT(float, s, 0x24),
            y > 0 ? y : UNK_AT(float, s, 0x28), b, a);
    } else {
        Unk_CameraAnimIterator it;
        it.m_pAnimControl = sub_07dcc00(p);
        it.m_frame = p->m_boundFrame;
        it.m_index = 0;
        Unk_CameraAnimParams params;
        U64 fade = 0;
        if (it.sub_0740520(&params)) {
            void* config = &g_162d360;
            sub_028c780(screen, &config, 0, &fade, nullptr);
            const auto* key = &g_162d360;
            if (auto* camera = (CameraControlAnimated*)sub_028c7d0(screen, &key))
                camera->sub_0740ed0(params, 2, 0);
        } else {
            void* config = g_158ad80;
            sub_028c780(screen, &config, 0, &fade, nullptr);
        }
    }
    if (UNK_AT(U8, s, 0x6a))
        sub_04a5c90(p, true);
    sub_04a62c0(p);
    Unk_Vec4 target = sub_0573ef0(p);
    U8* control = (U8*)p + 0x1240;
    UNK_AT(U64, control, 0x28) = 0;
    UNK_AT(U32, control, 0x30) = 0;
    control[0x38] = 0xff;
    UNK_AT(I32, control, 0x3c) = -1;
    _mm_storeu_ps((float*)(control + 0x48), _mm_setzero_ps());
    UNK_AT(__m128, control, 0x10) = target.m;
    control[0x20] = 0;
    UNK_VCALL(void, control, 0, Character*, Unk_Vec4*)(control, p, &target);
    sub_054ca70(this);
    if (UNK_AT(U8, s, 0x6c)) {
        void* state = UNK_AT(void*, p, 0x1170);
        if (UNK_VCALL(bool, state, 0xf0)(state))
            RECON_ASSERT(false, "false", "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/player-prone.cpp",
                         "Update", 0x22b);
    }
}
