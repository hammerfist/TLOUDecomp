// t1ps4/src/game/player/player-prone.cpp (TU 546, 0x5421e0..0x5445e6, 25 functions; 20 here).
// Reconstruction by o55-gply-6.  Path from the unique source path string of the TU.
//
// The player's prone mode: a move action controller (placeholder Unk_14bde30, named after its
// vtable; 0x130 bytes, factory 0x5424b0) derived from the move action controller of
// gamelib/player/moveactioncontroller.cpp (TU 829; constructor 0x7f4ad0, vtable 0x14e3a80,
// AllocatorHeap at +0x10, owner at +0x118), whose class is file-local there: this file keeps its
// own view of it (as player-flame.cpp, player-pickup.cpp and player-hands.cpp do).  And the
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
// Not reconstructed (claims released, UNRESOLVED):
//   0x5425b0 (565 bytes, controller slot +0x30): starts a move action and an animation request
//            (0x70-byte request with bit fields, 0x9cd0d0) whose layout is not declared anywhere.
//   0x5429e0 (1639 bytes, controller slot +0x58) and 0x543320 (4579 bytes, the state's Update):
//            too large for this batch.
//   0x543250 (state Exit): needs the aim settings g_15ea780 / Unk_AimSettings, which are
//            file-local to in-game-player-aim-settings.cpp (proposal: move them to a header).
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
#include "../../../shared/corelib/memory/allocator-heap.h"   // AllocatorHeap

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
    U32        field_08;   // +0x08 [V 0x54270b] (slot +0x30, not reconstructed)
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
};

static inline const Unk_ProneSettings* Unk_GetProneSettings(const void* pPlayer)
{
    return (const Unk_ProneSettings*)LookupPointerOrDefault(UNK_AT(U32, pPlayer, 0x1bb0), NULL);
}

// View of MoveActionController (moveactioncontroller.cpp, TU 829): only what this TU uses.  The
// destructor is inline: the derived destructors store the base vtable and destroy the heap
// [V 0x542550].
class Unk_ProneCtrlBase
{
public:
    Unk_ProneCtrlBase();                                                  // 0x7f4ad0
    virtual ~Unk_ProneCtrlBase() {}
    virtual void vf_10(void* a1, void* pSequencer);                       // +0x10 0x7f4b10
    virtual void vf_18(intptr_t delta, uintptr_t lo, uintptr_t hi);       // +0x18 0x7f4f90 relocate
    virtual void vf_20();                                                 // +0x20 0x7f4b30
    virtual void vf_28();                                                 // +0x28 0x439ac0

    U64           field_08;
    AllocatorHeap m_heap;      // +0x010
    U64           pad_108;
    I32           field_110;
    U32           pad_114;
    NdGameObject* m_pOwner;    // +0x118 [V] the player
    void*         field_120;
};

class Unk_14bde30 : public Unk_ProneCtrlBase
{
public:
    virtual ~Unk_14bde30();
    virtual void     vf_18(intptr_t delta, uintptr_t lo, uintptr_t hi);
    virtual void     vf_30(const BoundFrame* pFrame);   // +0x30 0x5425b0 (not reconstructed)
    virtual void     vf_38();                           // +0x38
    virtual void     vf_40();                           // +0x40
    virtual float    vf_48();                           // +0x48
    virtual Unk_Vec4 vf_50();                           // +0x50
    virtual void     vf_58();                           // +0x58 0x5429e0 (not reconstructed; signature UNRESOLVED)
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
    virtual void     Exit();                       // +0x20 0x543250 (not reconstructed)
    virtual void     Update();                     // +0x28 0x543320 (not reconstructed)
    virtual void     vf_40();                      // +0x40
    virtual void     vf_48();                      // +0x48
    virtual Unk_Vec4 vf_50();                      // +0x50
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);

    U8         pad_18[8];
    BoundFrame m_frame20;   // +0x20 [V 0x542519] (used by the Update, not reconstructed)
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
// Factory of the prone controller (one caller, not reconstructed).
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
    Unk_ProneCtrlBase::vf_18(delta, lo, hi);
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
    return pSettings == NULL || pSettings->field_68 == 0;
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
