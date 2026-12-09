// t1ps4/src/game/player/player-face.cpp (TU 534, 0x521540..0x521bff, 10 functions).
// Reconstruction by opus55-speech-1.  Path from the assert strings.
//
// Player face controller (0x160 bytes, vtable 0x14bd620, address point 0x14bd630), built
// by sub_0521580 (caller sub_049d6b0) and kept at player +0x10f0.  It derives from the
// same controller base as player-hands.cpp (constructor 0x7f4ad0 in
// gamelib/player/moveactioncontroller.cpp, vtable 0x14e3a80, member at +0x10 named
// "Player Move Action Controller" and destroyed by 0xc7ea10, owner at +0x118).
//
// It plays a facial animation state on the owner's animation layer 0xf574416b: an
// override (g_1520284, -1 = none), 0xa797591b when the owner's slot 0x6c0 is true,
// 0x9bf43792 in two other owner states, else the value set through slot 7 (or, while that
// value is older than the current animation instance, a value from sub_04a0d90).
//
// Names with image evidence: Enable (assert function name, expression 'pLayer', line
// 0x75), GetPlayer (DB).  Class names are placeholders; the base class is declared here
// as in player-hands.cpp (UNRESOLVED: no shared header for it yet).
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/bound-frame.h"

typedef uint8_t  U8;
typedef uint16_t U16;
typedef uint32_t U32;
typedef int32_t  I32;
typedef uint64_t U64;
typedef uint32_t StringId32;

#define PLAYER_FACE_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/player-face.cpp"

#define UNK_VCALL(R, obj, off, ...) \
    ((R(*)(void*, ##__VA_ARGS__))((*(void***)(obj))[(off) / 8]))
#define UNK_AT(T, p, off) (*(T*)((U8*)(p) + (off)))

void* operator new(size_t size);
void  operator delete(void* p);

// ---------------------------------------------------------------------------
// External functions (signatures from the call sites; roles [I]).
// ---------------------------------------------------------------------------
struct Unk_Player;                                   // player process (opaque here)
Unk_Player* GetPlayer();                             // 0x49c630 [DB name]
const U8*   sub_0a74fc0();                           // clock; +0x10 frame counter
void* sub_07dcc00(Unk_Player* pObj);                 // anim control
void* sub_09fa7a0(void* pAnimControl);
void* sub_09fa100(void* pAnimControl, StringId32 layer);   // find layer
void* sub_09f9540(void* pAnimControl, StringId32 layer, I32 blendMode, U32 priority);   // create layer
void* sub_09fad80(void* pAnimControl);
void  sub_09fb640(void* pAnimControl, StringId32 layer, I32 a, float fadeTime);   // fade layer out [I]
void  sub_09f5120(float target, float time, void* pLayer, bool b);
U32   sub_09cd890(void* pLayer);                     // current state id [I]
void* sub_09fbd50(void* pLayer);                     // current instance of a layer
void* sub_09e2cf0(void* pInstance);
void* sub_09e2d20(void* pInstance);
void* sub_04a0d90(Unk_Player* pPlayer);
Unk_Player* sub_05d51e0(void* p);

// 0x20-byte record kept at +0x138 and refreshed by sub_09f9790 (anim system TU 1114,
// which inlines the same constructor and Set).  Clear = sub_09bb010 (zeroes 32 bytes).
struct Unk_AnimTrack
{
    Unk_AnimTrack()
    {
        c = 0;
        a = 0;
        b = 0;
        Clear();
    }
    void Clear();                                    // 0x9bb010

    void Set(U32 id)
    {
        if (a != id) {
            Clear();
            if (a != id) {
                c = 0;
                a = id;
                b = id;
            }
            d = id;
        }
    }

    U32 a;              // +0x00 [V]
    U32 b;              // +0x04 [V]
    U32 c;              // +0x08 [V]
    U32 d;              // +0x0c [V] compared with instance +0x108
    U8  field_10[16];   // +0x10 [V] copied as one 16-byte block
};
Unk_AnimTrack sub_09f9790(void* pAnimControl, const Unk_AnimTrack& cur);

// Fade-to-state parameters of sub_09cd0d0 (as Unk_FadeToStateParams in ss-animate.cpp;
// 0xd0 bytes).  The inline constructor shown here: identity matrix, zero times, flag
// byte 1 and the low 10 flag bits cleared. [V offsets]
struct Unk_FaceFadeParams
{
    Unk_FaceFadeParams()
        : m_startPhase(0.0f), m_fadeIn(0.0f), m_blendTime(0.0f), m_apChannel(0), field_c0(0),
          field_c8(1)
    {
        m_mat[0] = 1.0f; m_mat[1] = 0.0f;  m_mat[2] = 0.0f;  m_mat[3] = 0.0f;
        m_mat[4] = 0.0f; m_mat[5] = 1.0f;  m_mat[6] = 0.0f;  m_mat[7] = 0.0f;
        m_mat[8] = 0.0f; m_mat[9] = 0.0f;  m_mat[10] = 1.0f; m_mat[11] = 0.0f;
        m_mat[12] = 0.0f; m_mat[13] = 0.0f; m_mat[14] = 0.0f; m_mat[15] = 1.0f;
        field_b0[0] = 0; field_b0[1] = 0; field_b0[2] = 0; field_b0[3] = 0;
        m_flag0 = 0; m_flag1 = 0; m_flag2 = 0; m_flag3 = 0; m_flag4 = 0;
        m_flag5 = 0; m_flag6 = 0; m_flag7 = 0; m_flag8 = 0; m_flag9 = 0;
    }

    BoundFrame m_apRef;        // +0x00
    float      m_mat[16];      // +0x60 identity
    float      m_startPhase;   // +0xa0
    float      m_fadeIn;       // +0xa4
    float      m_blendTime;    // +0xa8
    StringId32 m_apChannel;    // +0xac
    U32        field_b0[4];    // +0xb0
    U64        field_c0;       // +0xc0
    U8         field_c8;       // +0xc8 1
    U16        m_flag0 : 1;    // +0xc9 bits 0..9 cleared (and 0xfc00)
    U16        m_flag1 : 1;
    U16        m_flag2 : 1;
    U16        m_flag3 : 1;
    U16        m_flag4 : 1;
    U16        m_flag5 : 1;
    U16        m_flag6 : 1;
    U16        m_flag7 : 1;
    U16        m_flag8 : 1;
    U16        m_flag9 : 1;
};
U32 sub_09cd0d0(void* pLayer, StringId32 stateId, const Unk_FaceFadeParams* pParams);

// Member of the base at +0x10 (constructor 0xc7e9d0, destructor 0xc7ea10).
struct Unk_CtrlBaseMember
{
    ~Unk_CtrlBaseMember();
    U8 data[8];
};

// Controller base (gamelib/player/moveactioncontroller.cpp, TU 829).
class Unk_CtrlBase
{
public:
    Unk_CtrlBase();                     // 0x7f4ad0
    virtual ~Unk_CtrlBase() {}
    virtual void vf_10(Unk_Player* pOwner, void* p);   // 0x7f4b10 sets +0x118, +0x120, +0x110 = -2
    virtual void vf_18(long delta, uintptr_t lo, uintptr_t hi);   // 0x7f4f90 relocates +0x118, +0x120

    U8                 pad_08[8];
    Unk_CtrlBaseMember m_10;            // +0x10
    U8                 pad_18[0xf8];
    I32                field_110;       // +0x110
    U32                pad_114;
    Unk_Player*        m_pOwner;        // +0x118 [V]
    void*              field_120;       // +0x120
};

class Unk_PlayerFace : public Unk_CtrlBase
{
public:
    Unk_PlayerFace() : m_frame(0)
    {
        m_enabled = false;
        m_frame = 0;
        m_value = 0xe68905b4;
        m_134 = -1;
    }
    virtual ~Unk_PlayerFace();
    virtual void vf_18(long delta, uintptr_t lo, uintptr_t hi);
    virtual void vf_20();               // 0x7f4b30 (empty)
    virtual void vf_28();               // 0x439ac0 (empty)
    virtual void Update();
    virtual void SetValue(StringId32 value);
    virtual void Enable();
    virtual void Disable();

    StringId32 GetDesiredState();

    bool          m_enabled;            // +0x128 [V]
    U8            pad_129[3];
    I32           m_frame;              // +0x12c [V] frame of the last SetValue
    StringId32    m_value;              // +0x130 [V]
    I32           m_134;                // +0x134 [V] -1
    Unk_AnimTrack m_track;              // +0x138 [V]
    U8            pad_158[8];
};

extern I32 g_1520284;   // forced face state (-1 = none); data, INFERRED debug override

static const StringId32 kFaceLayer = 0xf574416b;

// ===========================================================================

// @func 0x00521540
// Forwards a face state to the player's face controller (player +0x10f0) slot 7.
// Caller sub_04d8a70.
void sub_0521540(void* unused, StringId32 value)
{
    Unk_PlayerFace* pFace = UNK_AT(Unk_PlayerFace*, GetPlayer(), 0x10f0);
    if (pFace)
        pFace->SetValue(value);
}

// @func 0x00521580
// Factory; caller sub_049d6b0.
Unk_PlayerFace* sub_0521580()
{
    return new Unk_PlayerFace;
}

// @func 0x00521600 sym=_ZN14Unk_PlayerFaceD2Ev
Unk_PlayerFace::~Unk_PlayerFace()
{
}

// @func 0x00521620 sym=_ZN14Unk_PlayerFaceD0Ev

// @func 0x00521650
// Slot 3: the base implementation.
void Unk_PlayerFace::vf_18(long delta, uintptr_t lo, uintptr_t hi)
{
    Unk_CtrlBase::vf_18(delta, lo, hi);
}

// @func 0x00521660
// Slot 6: per-frame update.  Stamps the frame into the anim control's record, then
// either disables the controller (no state) or enables it and fades the layer to the
// desired state (fade 0.1 s) unless that state is already playing and in step.
void Unk_PlayerFace::Update()
{
    void* pAc = sub_07dcc00(m_pOwner);
    I32 frame = *(const I32*)(sub_0a74fc0() + 0x10);
    UNK_AT(I32, sub_09fa7a0(pAc), 4) = frame;
    StringId32 state = GetDesiredState();
    if (state == 0) {
        Disable();
        return;
    }
    Enable();
    void* pLayer = sub_09fa100(pAc, kFaceLayer);
    if (pLayer == NULL)
        return;
    StringId32 cur = sub_09cd890(pLayer);
    if (cur != 0 && state == cur) {
        void* pInst = sub_09fbd50(pLayer);
        m_track.Set(UNK_AT(U32, sub_09e2cf0(pInst), 0x20));
        m_track = sub_09f9790(pAc, m_track);
        if (m_track.d == UNK_AT(U32, pInst, 0x108))
            return;
        Unk_FaceFadeParams params;
        params.m_fadeIn = 0.1f;
        params.m_blendTime = 0.1f;
        sub_09cd0d0(pLayer, state, &params);
        return;
    }
    Unk_FaceFadeParams params;
    params.m_fadeIn = 0.1f;
    params.m_blendTime = 0.1f;
    sub_09cd0d0(pLayer, state, &params);
}

// @func 0x00521920
// Slot 7: stores a state with the current frame.
void Unk_PlayerFace::SetValue(StringId32 value)
{
    m_frame = *(const I32*)(sub_0a74fc0() + 0x10);
    m_value = value;
}

// @func 0x00521950
// Name: Enable [string-evidence: assert function name, expression 'pLayer', line 0x75].
// Slot 8: creates the face layer (blend mode 1) and fades it in (1.0 over 0.2 s), then
// fades to the desired state when the base layer's state differs.
void Unk_PlayerFace::Enable()
{
    if (m_enabled)
        return;
    StringId32 cur = sub_09cd890(sub_09fad80(sub_07dcc00(m_pOwner)));
    StringId32 state = GetDesiredState();
    if (!m_enabled) {
        m_enabled = true;
        void* pLayer = sub_09f9540(sub_07dcc00(m_pOwner), kFaceLayer, 1, 0);
        RECON_ASSERT(pLayer, "pLayer", PLAYER_FACE_FILE, "Enable", 0x75);
        sub_09f5120(1.0f, 0.2f, pLayer, true);
    }
    if (cur == state)
        return;
    void* pLayer = sub_09fa100(sub_07dcc00(m_pOwner), kFaceLayer);
    Unk_FaceFadeParams params;
    sub_09cd0d0(pLayer, state, &params);
}

// @func 0x00521ae0
// Slot 9: fades the face layer out over 0.2 s.
void Unk_PlayerFace::Disable()
{
    if (!m_enabled)
        return;
    m_enabled = false;
    sub_09fb640(sub_07dcc00(m_pOwner), kFaceLayer, 1, 0.2f);
}

// @func 0x00521b20
// Desired face state; see the file comment.  Callers Update and Enable.
StringId32 Unk_PlayerFace::GetDesiredState()
{
    if (g_1520284 != -1)
        return g_1520284;
    if (UNK_VCALL(bool, m_pOwner, 0x6c0)(m_pOwner))
        return 0xa797591b;
    void* p = UNK_VCALL(void*, m_pOwner, 0x7f8)(m_pOwner);
    if (p && m_pOwner == sub_05d51e0(p))
        return 0x9bf43792;
    void* pObj = UNK_AT(void*, m_pOwner, 0x1100);
    if (UNK_VCALL(bool, pObj, 0x78)(pObj))
        return 0x9bf43792;
    void* pInst = sub_09e2d20(sub_09fbd50(sub_09fad80(sub_07dcc00(m_pOwner))));
    void* pOther = sub_04a0d90(m_pOwner);
    if (pOther && m_frame < UNK_AT(I32, pInst, 4))
        return UNK_AT(StringId32, pOther, 0x3c);
    return m_value;
}
