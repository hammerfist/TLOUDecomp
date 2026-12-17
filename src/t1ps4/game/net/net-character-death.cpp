// t1ps4/src/game/net/net-character-death.cpp (TU 429, 0x402500..0x402b05, 23 functions).
// Reconstruction by opus55-speech-1.  Path, PlayDeathAnimation, Enter / Update and the
// asserts 'animId != INVALID_STRING_ID' / 'self.IsRagdollPhysicalized()' come from the
// strings; NetCharacter, Dead and Ragdoll from the state registration strings.
//
// Death of a net character:
//  * a small death-animation helper (abstract base vtable 0x14b2358, concrete vtable
//    0x14b2390, 0x10 bytes) that plays the death animation on the base layer;
//  * the NetCharacter states "Dead" (priority 3) and "Ragdoll" (priority 0): Dead waits
//    until the death animation passes phase 0.1 with the ragdoll flag set, then goes
//    ragdoll; Ragdoll fades the ragdoll power out;
//  * two NetCharacter slots that enter those states.
// The NetCharacter class itself (net-character.cpp) is not declared here: its fields
// and slots are reached through offsets [V].  Class names other than NetCharacter, Dead
// and Ragdoll are INFERRED.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/bound-frame.h"   // BoundFrame
#include "unk/ndlib-util.h"    // StringToStringId
#include "unk/msg.h"           // sub_0c84ff0
#include "unk/game-object.h"   // Character, IsRagdollPhysicalized, FadeOutRagdollPower, sub_07bfbe0, Unk_ProcessStateObj

void* operator new(size_t size);

#define NET_CHARACTER_DEATH_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/net/net-character-death.cpp"

// ---------------------------------------------------------------------------
// Animation (anim-control.cpp / anim-layer, provisional; as in player-face.cpp).
// ---------------------------------------------------------------------------
void* sub_07dcc00(Process* pObj);                                           // anim control
U8*   sub_09fa7b0(void* pAnimControl);                                      // script info block
void* sub_09fa650(void* pAnimControl, StringId32 layer);                    // find layer [I]
void* sub_09fad80(void* pAnimControl);                                      // base layer [I]
void  sub_09ce110(void* pLayer, U32 mask);                                  // [I]
void  sub_09f5120(float target, float time, void* pLayer, bool b);         // fade layer weight [I]
U32   sub_09cd890(void* pLayer);                                            // current state id [I]
void* sub_09fbd50(void* pLayer);                                            // current instance
float sub_09e2e50(void* pInstance);                                         // phase of the instance [I]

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
// NetCharacter (net-character.cpp; fields and slots by offset [V], roles [I]).
// ---------------------------------------------------------------------------
static const U32 kNcFlags        = 0xcc10;   // U8; bit 1: no ragdoll
static const U32 kNcWantsRagdoll = 0xc230;   // U8
static const U32 kNcPlayerIndex  = 0x1024;   // U32
static const U32 kNcSlotGetAux   = 0x9d8;    // returns an object with a slot +0x30 [I]
static const U32 kNcSlotRagdoll  = 0xa08;    // sub_0402600: enter "Ragdoll"

static inline void* Unk_Slot(void* p, U32 offset)
{
    typedef void* (*Fn)(void*);
    return (*(Fn* const*)p)[offset / 8](p);
}

void sub_07e27c0(Character* self, U32 a);
void sub_03a8300(Character* self);
extern U8 g_15d5d40[];                       // net game manager
void sub_03f1850(void* pMgr, U32 playerIndex);

// Base state of NetCharacter (net-character.cpp): Update 0x3ad260.
class Unk_NetCharacterState : public Unk_ProcessStateObj
{
public:
    virtual void Update();
};

// NetCharacter state records.
Unk_StateRecord g_15dd320;   // "Dead"
Unk_StateRecord g_15dd340;   // "Ragdoll"

// ---------------------------------------------------------------------------
// Death animation helper.
// ---------------------------------------------------------------------------
class Unk_NetDeathAnimationBase
{
public:
    virtual ~Unk_NetDeathAnimationBase();
    virtual void SetOwner(Process* pOwner) = 0;
    virtual void Relocate(intptr_t delta, uintptr_t lo, uintptr_t hi) = 0;
    virtual void PlayDeathAnimation(const BoundFrame& apRef, StringId32 animId) = 0;
};

class Unk_NetDeathAnimation : public Unk_NetDeathAnimationBase
{
public:
    virtual ~Unk_NetDeathAnimation();
    virtual void SetOwner(Process* pOwner);
    virtual void Relocate(intptr_t delta, uintptr_t lo, uintptr_t hi);
    virtual void PlayDeathAnimation(const BoundFrame& apRef, StringId32 animId);

    Process* m_pOwner;   // +0x08 [V]
};

// @func 0x00402500 sym=_ZN25Unk_NetDeathAnimationBaseD2Ev
Unk_NetDeathAnimationBase::~Unk_NetDeathAnimationBase()
{
}

// @func 0x00402510 sym=_ZN25Unk_NetDeathAnimationBaseD0Ev

// @func 0x00402520
// Factory (one caller in net-character.cpp).
Unk_NetDeathAnimationBase* sub_0402520()
{
    return new Unk_NetDeathAnimation;
}

class NetCharacter_Dead : public Unk_NetCharacterState
{
public:
    virtual ~NetCharacter_Dead();
    virtual void OnEvent(Unk_Event* pEvent);
    virtual void Enter();
    virtual void Update();
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);

    bool m_waitRagdoll;   // +0x18 [V] set on entry, cleared once the ragdoll is physical
};

class NetCharacter_Ragdoll : public Unk_NetCharacterState
{
public:
    virtual ~NetCharacter_Ragdoll();
    virtual void OnEvent(Unk_Event* pEvent);
    virtual void Enter();
    virtual void Update();
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);
};

// @func 0x00402540
Unk_ProcessStateObj* NetCharacter_Dead::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    NetCharacter_Dead* s = new NetCharacter_Dead;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x00402570
// NetCharacter slot +0x648: stop the helper objects (slot +0x30), then enter "Dead".
void sub_0402570(Process* self)
{
    void* pHelper = *(void**)((U8*)self + 0x3e8);
    Unk_Slot(pHelper, 0x30);
    if (Unk_Slot(self, kNcSlotGetAux))
        Unk_Slot(Unk_Slot(self, kNcSlotGetAux), 0x30);
    sub_0a802a0(self, &g_15dd320);
}

// @func 0x004025d0
Unk_ProcessStateObj* NetCharacter_Ragdoll::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    NetCharacter_Ragdoll* s = new NetCharacter_Ragdoll;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x00402600
// NetCharacter slot +0xa08: enter "Ragdoll".
void sub_0402600(Process* self)
{
    sub_0a802a0(self, &g_15dd340);
}

// @func 0x00402610 sym=_ZN21Unk_NetDeathAnimationD2Ev
Unk_NetDeathAnimation::~Unk_NetDeathAnimation()
{
}

// @func 0x00402620 sym=_ZN21Unk_NetDeathAnimationD0Ev

// @func 0x00402630
void Unk_NetDeathAnimation::SetOwner(Process* pOwner)
{
    m_pOwner = pOwner;
}

// @func 0x00402640
void Unk_NetDeathAnimation::Relocate(intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    char* q = (char*)m_pOwner;
    if (q < (char*)hi && q >= (char*)lo && q)
        m_pOwner = (Process*)(q + delta);
}

// @func 0x00402660
// PlayDeathAnimation (string-evidence, assert line 0x32): fade layer 0x7efa5a21 out and
// play state 0x230015b3 on the base layer, aligned to apRef.
void Unk_NetDeathAnimation::PlayDeathAnimation(const BoundFrame& apRef, StringId32 animId)
{
    if (animId == 0) {
        RECON_ASSERT(false, "animId != INVALID_STRING_ID", NET_CHARACTER_DEATH_FILE, "PlayDeathAnimation", 0x32);
        return;
    }
    void* pAc = sub_07dcc00(m_pOwner);
    if (void* pLayer = sub_09fa650(pAc, 0x7efa5a21))
        sub_09f5120(0.0f, 0.2f, pLayer, true);
    *(StringId32*)(sub_09fa7b0(pAc) + 0x5c) = animId;
    void* pBase = sub_09fad80(pAc);
    sub_09ce110(pBase, 0xff);
    Unk_FadeParams params;
    params.m_fadeIn = 0.2f;
    params.m_blendTime = 0.2f;
    params.m_apRef = apRef;
    params.m_flag7 = 1;
    params.m_flag9 = 0;
    sub_09cd0d0(pBase, 0x230015b3, &params);
    sub_09f5120(1.0f, 0.2f, pBase, true);
}

// @func 0x004027f0 sym=_ZN17NetCharacter_DeadD2Ev
NetCharacter_Dead::~NetCharacter_Dead()
{
}

// @func 0x00402800 sym=_ZN17NetCharacter_DeadD0Ev

// @func 0x00402820
// Event 0xca049840 is swallowed.
void NetCharacter_Dead::OnEvent(Unk_Event* pEvent)
{
    if (pEvent->m_message == 0xca049840)
        return;
    Unk_ProcessStateObj::OnEvent(pEvent);
}

// @func 0x00402830
// Enter (string-evidence for the Update/Enter pair).
void NetCharacter_Dead::Enter()
{
    Character* self = (Character*)m_pOwner;
    sub_07e27c0(self, 0);
    if (!(((U8*)self)[kNcFlags] & 2))
        sub_07bfbe0(0.2f, self, true, 0);   // 0.2f [V 0x402851 loads 0x10d6430]
    m_waitRagdoll = true;
    sub_03a8300(self);
    sub_03f1850(g_15d5d40, *(U32*)((U8*)self + kNcPlayerIndex));
    sub_0c84ff0(0x16, 1);
    sub_0c84ff0(0x16, 0);
}

// @func 0x004028b0
// Update (string-evidence, assert line 0x7e).
void NetCharacter_Dead::Update()
{
    Character* self = (Character*)m_pOwner;
    Unk_NetCharacterState::Update();
    U8* p = (U8*)self;
    if (p[kNcFlags] & 2)
        return;
    if (void* pAc = sub_07dcc00((Process*)self)) {
        void* pBase = sub_09fad80(pAc);
        if (pBase && sub_09cd890(pBase) == 0x230015b3 && sub_09e2e50(sub_09fbd50(pBase)) > 0.8f)  // 0.8f [V 0x40290f reads 0x10d6434]
            p[kNcWantsRagdoll] = 1;
    }
    if (p[kNcWantsRagdoll] && !m_waitRagdoll) {
        RECON_ASSERT(IsRagdollPhysicalized(self), "self.IsRagdollPhysicalized()", NET_CHARACTER_DEATH_FILE, "Update", 0x7e);
        Unk_Slot(self, kNcSlotRagdoll);
    }
    if (IsRagdollPhysicalized(self))
        m_waitRagdoll = false;
}

// @func 0x004029a0 sym=_ZN20NetCharacter_RagdollD2Ev
NetCharacter_Ragdoll::~NetCharacter_Ragdoll()
{
}

// @func 0x004029b0 sym=_ZN20NetCharacter_RagdollD0Ev

// @func 0x004029d0
void NetCharacter_Ragdoll::OnEvent(Unk_Event* pEvent)
{
    if (pEvent->m_message == 0xca049840)
        return;
    Unk_ProcessStateObj::OnEvent(pEvent);
}

// @func 0x004029e0
// Enter (string-evidence, assert line 0xae).
void NetCharacter_Ragdoll::Enter()
{
    Character* self = (Character*)m_pOwner;
    RECON_ASSERT(IsRagdollPhysicalized(self), "self.IsRagdollPhysicalized()", NET_CHARACTER_DEATH_FILE, "Enter", 0xae);
    FadeOutRagdollPower(0.1f, self);
    sub_03f1850(g_15d5d40, *(U32*)((U8*)self + kNcPlayerIndex));
    sub_0c84ff0(0x16, 1);
    sub_0c84ff0(0x16, 0);
}

// @func 0x00402a70
void NetCharacter_Ragdoll::Update()
{
    Unk_NetCharacterState::Update();
}

struct Unk_Init15dd31c { Unk_Init15dd31c() : m_value(0) {} U32 m_value; };
static Unk_Init15dd31c g_15dd31c;   // cleared first by the static initialiser [V]; role unknown

// @func 0x00402a80 sym=_GLOBAL__sub_I_net_character_death.cpp
static void RegisterStates()
{
    static const char kName[] = "NetCharacter";
    sub_001b9a0(&g_15dd320, kName, "Dead", NetCharacter_Dead::StateFactory,
                StringToStringId("Dead", true), 3);
    sub_001b9a0(&g_15dd340, kName, "Ragdoll", NetCharacter_Ragdoll::StateFactory,
                StringToStringId("Ragdoll", true), 0);
}
static struct Unk_Init429 { Unk_Init429() { RegisterStates(); } } s_init429;
