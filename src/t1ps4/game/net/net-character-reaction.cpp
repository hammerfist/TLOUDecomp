// t1ps4/src/game/net/net-character-reaction.cpp (TU 404, 0x394530..0x394a8a, 10 functions).
// Reconstruction by opus55-speech-1.  Path, StartAdditivePartialReaction, StartKnockDown
// and 'pLayer' come from the assert strings.
//
// The hit-reaction controller of a net character: a 0x18-byte polymorphic object
// (vtable 0x14b0450, nine slots) created by sub_0394530 for net-character.cpp.  It
// drives two animation layers of the owner: an additive partial-reaction layer
// (0xb63345d6) and a knock-down layer (0xd0585b29).  The class name is INFERRED.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/bound-frame.h"   // BoundFrame
#include "unk/process.h"

// 0x9f5120 (tu_1111), as declared in unk/anim-layer.h.
class AnimLayer;
void sub_09f5120(AnimLayer* pLayer, float target, float time, uint8_t mode);

#define NET_CHARACTER_REACTION_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/net/net-character-reaction.cpp"

static const StringId32 kPartialLayer   = 0xb63345d6;
static const StringId32 kKnockDownLayer = 0xd0585b29;

// ---------------------------------------------------------------------------
// Animation (anim-control.cpp / anim-layer, provisional; as in player-face.cpp).
// ---------------------------------------------------------------------------
void* sub_07dcc00(Process* pObj);                                           // anim control
U8*   sub_09fa7b0(void* pAnimControl);                                      // script info block
U8*   sub_09fa7a0(void* pAnimControl);                                      // second info block [I]
void* sub_09fa100(void* pAnimControl, StringId32 layer);                    // find layer
void* sub_09f9540(void* pAnimControl, StringId32 layer, I32 blendMode, U32 priority);   // create layer
void  sub_09fb640(void* pAnimControl, StringId32 layer, I32 a, float fadeTime);         // fade layer out [I]
U32   sub_09cd890(void* pLayer);                                            // current state id [I]
void* sub_09fbd50(void* pLayer);                                            // current instance
float sub_09e2e50(void* pInstance);                                         // phase of the instance [I]

// Layer callbacks installed on the partial layer (+0x520): two pointers kept in relro
// by the anim layer TU 1136 (0xa1bcc0 and 0xa1bd10) [V].
extern void* const g_1512c00;
extern void* const g_1512c10;

// A matrix row (unaligned 16-byte copies [V]).
struct Unk_Row
{
    Unk_Row() {}
    Unk_Row(float x_, float y_, float z_, float w_) { __m128 v = _mm_setr_ps(x_, y_, z_, w_); _mm_storeu_ps(&x, v); }
    float x, y, z, w;
};

// Fade-to-state parameters of sub_09cd0d0 (0xd0 bytes; the block of player-face.cpp).
struct Unk_FadeParams
{
    Unk_FadeParams()
        : m_startPhase(0.0f), m_fadeIn(0.0f), m_blendTime(0.0f), m_apChannel(0), field_c0(0),
          field_c8(1)
    {
        m_mat[0] = Unk_Row(1.0f, 0.0f, 0.0f, 0.0f);
        m_mat[1] = Unk_Row(0.0f, 1.0f, 0.0f, 0.0f);
        m_mat[2] = Unk_Row(0.0f, 0.0f, 1.0f, 0.0f);
        m_mat[3] = Unk_Row(0.0f, 0.0f, 0.0f, 1.0f);
        field_b0[0] = 0; field_b0[1] = 0; field_b0[2] = 0; field_b0[3] = 0;
        m_flag0 = 0; m_flag1 = 0; m_flag2 = 0; m_flag3 = 0; m_flag4 = 0;
        m_flag5 = 0; m_flag6 = 0; m_flag7 = 0; m_flag8 = 0; m_flag9 = 0;
    }

    BoundFrame m_apRef;        // +0x00
    Unk_Row    m_mat[4];       // +0x60 identity, written row by row [V]
    float      m_startPhase;   // +0xa0
    float      m_fadeIn;       // +0xa4
    float      m_blendTime;    // +0xa8
    StringId32 m_apChannel;    // +0xac
    U32        field_b0[4];    // +0xb0
    U64        field_c0;       // +0xc0
    U8         field_c8;       // +0xc8 1
    U16        m_flag0 : 1;    // +0xc9 bits 0..9 cleared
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
U32 sub_09cd0d0(void* pLayer, StringId32 stateId, const Unk_FadeParams* pParams);

// ---------------------------------------------------------------------------
// Hit reactions (player-hit-reaction.cpp, net-game-manager.cpp; provisional).
// ---------------------------------------------------------------------------
struct Unk_HitReactionEntry
{
    StringId32 m_anim;       // +0x00 [V]
    U8         pad_04[6];
    U8         m_kind;       // +0x0a [V] 2 = additive partial reaction
    U8         pad_0b[0xd];
    float      m_blend;      // +0x18 [V]
    U32        pad_1c;
    bool       m_mirror;     // +0x20 [V] [I role]
};
struct Unk_HitReactionCtx { U8 data[0x38]; };   // built by sub_053d9b0 [I]
void sub_053d9b0(Unk_HitReactionCtx* pCtx, Process* pOwner, const void* pHit, U64 a);
const Unk_HitReactionEntry* sub_053f170(Unk_HitReactionCtx* pCtx, const void* pHit, StringId32 tableId);
bool sub_05ed970(Process* pOwner);   // the owner cannot react [I]
extern U8 g_15d5d40[];               // net game manager
bool sub_03eb200(void* pMgr);

// Owner virtuals used here (slot offsets [V]).
static inline bool Unk_OwnerSlot(Process* p, U32 offset)
{
    typedef bool (*Fn)(Process*);
    return (*(Fn* const*)p)[offset / 8](p);
}

class Unk_NetCharacterReaction
{
public:
    Unk_NetCharacterReaction() : field_10(0) {}
    virtual ~Unk_NetCharacterReaction();
    virtual void Init(Process* pOwner);
    virtual void Relocate(intptr_t delta, uintptr_t lo, uintptr_t hi);
    virtual void Update();
    virtual void OnHit(const void* pHit);
    virtual void StartAdditivePartialReaction(StringId32 anim, float blend, bool mirror);
    virtual void StartKnockDown(U32 arg);
    virtual void StopKnockDown();

    Process* m_pOwner;   // +0x08 [V]
    U32      field_10;   // +0x10 [V]
    U32      field_14;   // +0x14 [V]
};

// @func 0x00394530
// Factory (caller sub_03a87e0).
Unk_NetCharacterReaction* sub_0394530()
{
    return new Unk_NetCharacterReaction;
}

// @func 0x00394560 sym=_ZN24Unk_NetCharacterReactionD2Ev
Unk_NetCharacterReaction::~Unk_NetCharacterReaction()
{
}

// @func 0x00394570 sym=_ZN24Unk_NetCharacterReactionD0Ev

// @func 0x00394580
void Unk_NetCharacterReaction::Init(Process* pOwner)
{
    m_pOwner = pOwner;
    field_10 = 0;
    field_14 = 0;
}

// @func 0x00394590
void Unk_NetCharacterReaction::Relocate(intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    char* q = (char*)m_pOwner;
    if (q < (char*)hi && q >= (char*)lo && q)
        m_pOwner = (Process*)(q + delta);
}

// @func 0x003945b0
// Fades each layer out once its animation is nearly done.
void Unk_NetCharacterReaction::Update()
{
    void* pAc = sub_07dcc00(m_pOwner);
    if (void* pLayer = sub_09fa100(pAc, kPartialLayer))
        if (void* pInst = sub_09fbd50(pLayer))
            if (sub_09e2e50(pInst) >= 0.9f)
                sub_09fb640(pAc, kPartialLayer, 1, 0.1f);
    if (void* pLayer = sub_09fa100(pAc, kKnockDownLayer))
        if (void* pInst = sub_09fbd50(pLayer))
            if (sub_09e2e50(pInst) >= 1.0f)
                sub_09fb640(pAc, kKnockDownLayer, 1, 0.5f);
}

// @func 0x00394670
// A hit: play the additive partial reaction its table entry names (table chosen by the
// net game manager's mode).
void Unk_NetCharacterReaction::OnHit(const void* pHit)
{
    if (sub_05ed970(m_pOwner))
        return;
    Unk_HitReactionCtx ctx;
    sub_053d9b0(&ctx, m_pOwner, pHit, 0);
    StringId32 tableId = sub_03eb200(g_15d5d40) ? 0x1791e4fd : 0x64326fb4;
    const Unk_HitReactionEntry* pEntry = sub_053f170(&ctx, pHit, tableId);
    if (pEntry && pEntry->m_kind == 2)
        StartAdditivePartialReaction(pEntry->m_anim, pEntry->m_blend, pEntry->m_mirror);
}

// @func 0x00394700
// StartAdditivePartialReaction (string-evidence, assert 'pLayer' line 0x67).
void Unk_NetCharacterReaction::StartAdditivePartialReaction(StringId32 anim, float blend, bool mirror)
{
    void* pAc = sub_07dcc00(m_pOwner);
    U8* pInfo = sub_09fa7b0(pAc);
    U8* pInfo2 = sub_09fa7a0(pAc);
    *(StringId32*)(pInfo + 0x54) = anim;
    *(U32*)(pInfo2 + 4) = mirror;
    void* pLayer = sub_09fa100(pAc, kPartialLayer);
    if (!pLayer) {
        pLayer = sub_09f9540(pAc, kPartialLayer, 2, 0x12);
        void** pCallbacks = (void**)((U8*)pLayer + 0x520);
        pCallbacks[0] = g_1512c00;
        pCallbacks[1] = g_1512c10;
        if (!pLayer) {
            RECON_ASSERT(false, "pLayer", NET_CHARACTER_REACTION_FILE, "StartAdditivePartialReaction", 0x67);
            return;
        }
    }
    sub_09f5120((AnimLayer*)pLayer, blend, 0.1f, true);
    Unk_FadeParams params;
    params.m_fadeIn = 0.1f;
    params.m_blendTime = 0.1f;
    sub_09cd0d0(pLayer, 0xecbdae3e, &params);
}

// @func 0x003948a0
// StartKnockDown (string-evidence, assert 'pLayer' line 0x80): unless the owner refuses
// (slots 0x6c8 / 0x6c0) or the knock-down state 0xe5a7cde7 is already playing.
void Unk_NetCharacterReaction::StartKnockDown(U32 arg)
{
    if (Unk_OwnerSlot(m_pOwner, 0x6c8) || Unk_OwnerSlot(m_pOwner, 0x6c0))
        return;
    void* pAc = sub_07dcc00(m_pOwner);
    void* pLayer = sub_09fa100(pAc, kKnockDownLayer);
    if (pLayer) {
        if (sub_09cd890(pLayer) == 0xe5a7cde7)
            return;
    } else {
        pLayer = sub_09f9540(pAc, kKnockDownLayer, 1, 0x11);
        if (!pLayer) {
            RECON_ASSERT(false, "pLayer", NET_CHARACTER_REACTION_FILE, "StartKnockDown", 0x80);
            return;
        }
    }
    *(U32*)(sub_09fa7b0(pAc) + 0x60) = arg;
    sub_09f5120((AnimLayer*)pLayer, 1.0f, 0.1f, true);
    Unk_FadeParams params;
    params.m_fadeIn = 0.1f;
    params.m_blendTime = 0.1f;
    sub_09cd0d0(pLayer, 0x5c8274db, &params);
}

// @func 0x00394a40
void Unk_NetCharacterReaction::StopKnockDown()
{
    void* pAc = sub_07dcc00(m_pOwner);
    if (sub_09fa100(pAc, kKnockDownLayer))
        sub_09fb640(pAc, kKnockDownLayer, 1, 0.1f);
}
