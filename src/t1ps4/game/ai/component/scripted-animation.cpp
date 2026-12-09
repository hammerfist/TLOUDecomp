// t1ps4/src/game/ai/component/scripted-animation.cpp (TU 223, 0x1c83a0..0x1c85b3, 6 functions).
// Reconstruction by opus55-speech-1.  Path and the names Enter / Exit / RequestStop from
// the assert strings.
//
// The NPC component that plays a scripted animation through the NPC's script animation
// controller (type index 0x18).  Vtable 0x1495140, no virtual destructor.  The class
// name Unk_ScriptedAnimation is INFERRED.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"   // U8, U32

#define SCRIPTED_ANIMATION_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/component/scripted-animation.cpp"

// Script animation controller (animation-controllers.cpp, TU 195); the calls below go to
// ss-animate.cpp.
class Unk_ScriptCtrl;
void sub_075fcd0(Unk_ScriptCtrl* pCtrl);
void sub_075fea0(Unk_ScriptCtrl* pCtrl);
void sub_075f160(Unk_ScriptCtrl* pCtrl, float blend);

class Unk_AnimCtrlNode
{
public:
    virtual void v00(); virtual void v08(); virtual void v10(); virtual void v18();
    virtual void v20(); virtual void v28(); virtual void v30(); virtual void v38();
    virtual void v40(); virtual void v48(); virtual void v50(); virtual void v58();
    virtual void Update();   // +0x60 [I]
};
struct Unk_AnimCtrlInner
{
    U8                pad_00[0x20];
    Unk_AnimCtrlNode* m_p20;   // +0x20 [V]
};
class Unk_AnimationControllers
{
public:
    Unk_ScriptCtrl* GetScriptController(U32 typeIndex);   // 0x1906e0
    U8                 pad_00[8];
    Unk_AnimCtrlInner* m_p08;   // +0x08 [V]
};

struct Unk_Npc
{
    U8                        pad_000[0x5f1];
    U8                        m_flags5f1;      // +0x5f1 [V] bit 0x10 set when the animation ends [I]
    U8                        pad_5f2[0x610 - 0x5f2];
    Unk_AnimationControllers* m_pAnimCtrls;    // +0x610 [V]
};
void DisableLookAt(Unk_Npc* pNpc, bool b);
void sub_08691d0(Unk_Npc* pNpc, const char* a, int b, const char* c);
void sub_0869130(Unk_Npc* pNpc);
void sub_0869210(Unk_Npc* pNpc, const char* a, int b, const char* c);

static inline bool Unk_CtrlSlot90(Unk_ScriptCtrl* pCtrl)
{
    typedef bool (*Fn)(Unk_ScriptCtrl*);
    return (*(Fn* const*)pCtrl)[0x90 / 8](pCtrl);
}

class Unk_ScriptedAnimation
{
public:
    Unk_ScriptedAnimation();
    virtual bool IsActive();
    virtual void Enter(Unk_Npc* pNpc);
    virtual void Update(Unk_Npc* pNpc);
    virtual void Exit(Unk_Npc* pNpc);
    virtual void RequestStop(Unk_Npc* pNpc, float blend);

    bool m_active;   // +0x08 [V]
};

// @func 0x001c83a0 sym=_ZN21Unk_ScriptedAnimationC2Ev
// Caller sub_00940d0.
Unk_ScriptedAnimation::Unk_ScriptedAnimation()
{
    m_active = false;
}

// @func 0x001c83c0
// Enter (string-evidence): look-at off, start the script controller.
void Unk_ScriptedAnimation::Enter(Unk_Npc* pNpc)
{
    m_active = true;
    DisableLookAt(pNpc, false);
    sub_08691d0(pNpc, "", 0, "");
    Unk_ScriptCtrl* pCtrl = pNpc->m_pAnimCtrls->GetScriptController(0x18);
    RECON_ASSERT(pCtrl, "pCtrl", SCRIPTED_ANIMATION_FILE, "Enter", 0x1e);
    sub_075fcd0(pCtrl);
}

// @func 0x001c8450
void Unk_ScriptedAnimation::Update(Unk_Npc* pNpc)
{
    if (m_active && Unk_CtrlSlot90(pNpc->m_pAnimCtrls->GetScriptController(0x18)))
        pNpc->m_flags5f1 |= 0x10;
    pNpc->m_pAnimCtrls->m_p08->m_p20->Update();
}

// @func 0x001c84b0
// Exit (string-evidence).
void Unk_ScriptedAnimation::Exit(Unk_Npc* pNpc)
{
    Unk_ScriptCtrl* pCtrl = pNpc->m_pAnimCtrls->GetScriptController(0x18);
    RECON_ASSERT(pCtrl, "pCtrl", SCRIPTED_ANIMATION_FILE, "Exit", 0x34);
    sub_075fea0(pCtrl);
    sub_0869130(pNpc);
    sub_0869210(pNpc, "", 0, "");
    m_active = false;
}

// @func 0x001c8540
// RequestStop (string-evidence).
void Unk_ScriptedAnimation::RequestStop(Unk_Npc* pNpc, float blend)
{
    Unk_ScriptCtrl* pCtrl = pNpc->m_pAnimCtrls->GetScriptController(0x18);
    RECON_ASSERT(pCtrl, "pCtrl", SCRIPTED_ANIMATION_FILE, "RequestStop", 0x3f);
    sub_075f160(pCtrl, blend);
}

// @func 0x001c85b0
bool Unk_ScriptedAnimation::IsActive()
{
    return m_active;
}
