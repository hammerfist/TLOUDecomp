// t1ps4/src/game/player/player-hands.cpp (TU 491, 0x4c7b70..0x4c8007, 8 functions).
// Reconstruction by opus55-nav-1.  Path from the assert strings.
//
// Player hands controller (0x140 bytes, vtable 0x14bae10), derived from MoveActionController
// (unk/gamelib-player.h; constructor 0x7f4ad0, vtable 0x14e3a80).
// It drives the animation layer 0x2eaa36bc of the owner (+0x118).
//
// Names with image evidence: Enable (assert in 0x4c7ea0).  Class names are placeholders.
#include <stddef.h>
#include <stdint.h>

void* operator new(size_t size);
void  operator delete(void* p);
const uint8_t* sub_0a74fc0();   // clock; +0x10 frame counter

#include "unk/gamelib-player.h"   // MoveActionController (moveactioncontroller.cpp, TU 829)

class Unk_PlayerHands : public MoveActionController
{
public:
    Unk_PlayerHands()
    {
        m_enabled = false;
        m_frame = 0;
        m_value = 0x14848c6b;
        m_134 = -1;
    }
    virtual ~Unk_PlayerHands();
    virtual void vf_18(intptr_t delta, uintptr_t lo, uintptr_t hi);
    virtual void vf_30();               // 0x4c7c30
    virtual void vf_38();               // 0x4c7d70
    virtual void SetValue(int32_t value);
    virtual void Enable();              // 0x4c7ea0

    bool    m_enabled;                  // +0x128
    uint8_t pad_129[3];
    int32_t m_frame;                    // +0x12c
    int32_t m_value;                    // +0x130
    int32_t m_134;                      // +0x134
    uint8_t pad_138[8];
};

// @func 0x004c7b70
// Caller sub_049d6b0.
Unk_PlayerHands* sub_04c7b70()
{
    return new Unk_PlayerHands;
}

// @func 0x004c7bd0 sym=_ZN15Unk_PlayerHandsD2Ev
Unk_PlayerHands::~Unk_PlayerHands()
{
}

// @func 0x004c7bf0 sym=_ZN15Unk_PlayerHandsD0Ev

// @func 0x004c7c20
// Slot 3: the base implementation.
void Unk_PlayerHands::vf_18(intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    MoveActionController::vf_18(delta, lo, hi);
}

// @func 0x004c7e70
// Slot 8: stores a value with the current frame.
void Unk_PlayerHands::SetValue(int32_t value)
{
    m_frame = *(const int32_t*)(sub_0a74fc0() + 0x10);
    m_value = value;
}

// Additional reconstruction by player8.
#include "unk/game-object.h"
#include "unk/anim-layer.h"
#include "unk/assert.h"
void* sub_04a0d90(Character*);
void* sub_09fa7c0(void*);
namespace {
inline U32 handsId(Character* owner)
{
    return static_cast<const U32*>(sub_04a0d90(owner))[3];
}
inline bool hasPose(Character* owner, U32 id)
{
    auto* tree = static_cast<Unk_AnimTreeKeySource*>(sub_09fa7c0(sub_07dcc00(owner)));
    return sub_09b4c20(tree,id)!=nullptr;
}
inline void playPose(Unk_AnimStateLayer* layer, U32 id, float duration)
{
    Unk_AnimFadeParams params;
    params.m_a0 = 0.f;
    params.m_a4 = params.m_a8 = duration;
    params.m_c8 = 1;
    params.m_hasApRef = params.m_c9_9 = 0;
    sub_09cd0d0(layer,id,&params);
}
}

// @func 0x0004c7c30
void Unk_PlayerHands::vf_30()
{
    Enable();
    U32 id = handsId(m_pOwner);
    auto* layer = sub_09fa100(sub_07dcc00(m_pOwner),0x2eaa36bc);
    if (!layer) return;
    U32 current = sub_09cd890(layer);
    if (current && (!id || id==current)) return;
    if (hasPose(m_pOwner,id)) playPose(layer,id,.1f);
}

// @func 0x0004c7d70
void Unk_PlayerHands::vf_38()
{
    if (!m_enabled) return;
    auto* layer = sub_09fa100(sub_07dcc00(m_pOwner),0x2eaa36bc);
    if (layer) playPose(layer,handsId(m_pOwner),.1f);
}

// @func 0x0004c7ea0
void Unk_PlayerHands::Enable()
{
    if (m_enabled) return;
    U32 id = handsId(m_pOwner);
    if (!id) return;
    m_enabled = true;
    auto* layer = sub_09f9540(sub_07dcc00(m_pOwner),0x2eaa36bc,1,1);
    RECON_ASSERT(layer,"pLayer","c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/player-hands.cpp","Enable",0x45);
    sub_09f5120(layer, 1.f, .2f, 1);
    if (hasPose(m_pOwner,id)) playPose(static_cast<Unk_AnimStateLayer*>(layer),id,0.f);
}
