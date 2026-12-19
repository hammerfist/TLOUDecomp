// t1ps4/src/game/ai/controller/locomotion-controller.cpp (TU 191).
// Reconstructed by pending2. State names from the factory table at 0x18abf0.
// Virtual slots verified against the state tables. Signatures and roles inferred.
#include "unk/ai-anim-controllers.h"
#include "unk/ndlib-util.h"
#include "unk/interaction-math.h"
using namespace Unk_Ctrl;

class Unk_LocoBase;
class Unk_LocoMachine : public Unk_Fsm_14f2948 {
public:
    ~Unk_LocoMachine() override;
};

// @func 0x0018ab30 sym=_ZN15Unk_LocoMachineD2Ev


// @func 0x0018ab40 sym=_ZN15Unk_LocoMachineD0Ev
Unk_LocoMachine::~Unk_LocoMachine() {}

using LocoOwner=Unk_AnimActionController;
using LocoDesc=Unk_FsmStateDesc;
void sub_00e9700(LocoDesc*,Unk_LocoBase* (*)(const LocoDesc*,void*),const char*,I32)
    __asm__("_Z11sub_00e9700P16Unk_FsmStateDescPFP20Unk_BehaviorFsmStatePKS_PvEPKci");
bool sub_0175e70(LocoOwner*,void*,void*,bool,const Unk_Vec4*);
bool sub_0174120(LocoOwner*,bool);
void sub_017a5a0(LocoOwner*);
bool sub_017a2c0(LocoOwner*);
void sub_01896d0(Unk_LocoBase*);
U32 sub_0874db0(Unk_NavCharAnimNotify*,NdGameObject*);
float sub_0107390(Unk_NavCharacter*,float,float,float);
#define LOCO_MACHINE_FILE "../../shared/src\\ndlib/util/finite-state-machine.h"
static Unk_LocoMachine& machine(void* c) { return at<Unk_LocoMachine>(c,0x18); }
template<class T> static T* stateArg(void* c)
{
    auto& m=machine(c);
    RECON_ASSERT(m.m_pArg,"m_pArgBuf",LOCO_MACHINE_FILE,"GetStateArg",0x9b);
    RECON_ASSERT(m.m_argSize>=sizeof(T),"sizeof(T) <= m_stateArgSize",LOCO_MACHINE_FILE,"GetStateArg",0x9c);
    return (T*)m.m_pArg;
}

extern LocoDesc g_157dd20;   // Stopped
extern LocoDesc g_157dc78;   // StartingLocomotion
extern LocoDesc g_157dc90;   // CustomStartAnim
extern LocoDesc g_157dd80;   // Locomoting
extern LocoDesc g_157dc60;   // LocomotingBlind
extern LocoDesc g_157dc30;   // PreparingToStop
extern LocoDesc g_157dca8;   // StoppingLocomotion
extern LocoDesc g_157dd38;   // ChangingDemeanor
extern LocoDesc g_157dd50;   // ChangingWeaponUpDown
extern LocoDesc g_157dcd8;   // StartingAStep
extern LocoDesc g_157dcc0;   // Stepping
extern LocoDesc g_157dcf0;   // EndingAStep
extern LocoDesc g_157dd98;   // TurningInPlace
extern LocoDesc g_157ddc8;   // MoveToMove
extern LocoDesc g_157ddb0;   // PlayingGivenAnimation
extern LocoDesc g_157dd08;   // Interrupted
extern LocoDesc g_157dd68;   // Handoff
extern LocoDesc g_157dc48;   // RefreshingDistInfo
extern U32 g_157dc2c;


// vtable 0x14930e8
class Unk_LocoBase {
public:
    virtual ~Unk_LocoBase();
    virtual void vf_10(intptr_t,uintptr_t,uintptr_t) __asm__("_ZN20Unk_BehaviorFsmState5vf_10Elmm");
    virtual void OnEnter();
    virtual void OnExit() __asm__("_ZN20Unk_BehaviorFsmState6OnExitEv");
    virtual void LatchStartTime();
    virtual void vf_30();
    virtual void vf_38();
    virtual void vf_40();
    virtual void vf_48();
    virtual void vf_50();
    virtual float vf_58();
    virtual bool vf_60();
    virtual bool vf_68(void* path,void* request,bool flag,const Unk_Vec4* dir);
    virtual bool vf_70();
    virtual bool vf_78();
    virtual bool vf_80(Unk_AnimStateInstance* inst);
    LocoOwner* owner;     // +0x08
    const LocoDesc* desc; // +0x10
    I32 started=0;        // +0x18
    void change(const LocoDesc* d) { machine(owner).SetupNextState(d,nullptr,0); }
};

// @func 0x0018a5f0 sym=_ZN12Unk_LocoBaseD2Ev


// @func 0x0018a600 sym=_ZN12Unk_LocoBaseD0Ev
Unk_LocoBase::~Unk_LocoBase() {}

// vtable 0x1493180
class Unk_LocoStopped : public Unk_LocoBase {
public:
    virtual ~Unk_LocoStopped();
    virtual void vf_30();
    virtual bool vf_60();
    virtual bool vf_68(void* path,void* request,bool flag,const Unk_Vec4* dir);
    virtual bool vf_70();
};

// @func 0x0018a740 sym=_ZN15Unk_LocoStoppedD2Ev


// @func 0x0018a750 sym=_ZN15Unk_LocoStoppedD0Ev
Unk_LocoStopped::~Unk_LocoStopped() {}

// vtable 0x1493218
class Unk_LocoStartingLocomotion : public Unk_LocoBase {
public:
    virtual ~Unk_LocoStartingLocomotion();
    virtual void OnEnter();
    virtual void vf_30();
    virtual void vf_38();
    virtual bool vf_60();
    virtual bool vf_68(void* path,void* request,bool flag,const Unk_Vec4* dir);
    virtual bool vf_70();
    virtual bool vf_78();
    Unk_AnimActionEx action;
};

// @func 0x0018a770 sym=_ZN26Unk_LocoStartingLocomotionD2Ev


// @func 0x0018a780 sym=_ZN26Unk_LocoStartingLocomotionD0Ev
Unk_LocoStartingLocomotion::~Unk_LocoStartingLocomotion() {}

// vtable 0x14932b0
class Unk_LocoCustomStartAnim : public Unk_LocoStartingLocomotion {
public:
    virtual ~Unk_LocoCustomStartAnim();
    virtual void OnEnter();
    virtual void vf_38();
    Unk_AnimActionEx custom; // +0xc0
};

// @func 0x0018a7b0 sym=_ZN23Unk_LocoCustomStartAnimD2Ev


// @func 0x0018a7c0 sym=_ZN23Unk_LocoCustomStartAnimD0Ev
Unk_LocoCustomStartAnim::~Unk_LocoCustomStartAnim() {}

// vtable 0x1493348
class Unk_LocoLocomoting : public Unk_LocoBase {
public:
    virtual ~Unk_LocoLocomoting();
    virtual void vf_30();
    virtual bool vf_68(void* path,void* request,bool flag,const Unk_Vec4* dir);
    virtual bool vf_70();
    virtual bool vf_78();
};

// @func 0x0018a7d0 sym=_ZN18Unk_LocoLocomotingD2Ev


// @func 0x0018a7e0 sym=_ZN18Unk_LocoLocomotingD0Ev
Unk_LocoLocomoting::~Unk_LocoLocomoting() {}

// vtable 0x14933e0
class Unk_LocoLocomotingBlind : public Unk_LocoBase {
public:
    virtual ~Unk_LocoLocomotingBlind();
    virtual void vf_30();
    virtual void vf_40();
    virtual bool vf_70();
};

// @func 0x0018a820 sym=_ZN23Unk_LocoLocomotingBlindD2Ev


// @func 0x0018a830 sym=_ZN23Unk_LocoLocomotingBlindD0Ev
Unk_LocoLocomotingBlind::~Unk_LocoLocomotingBlind() {}

// vtable 0x1493478
class Unk_LocoPreparingToStop : public Unk_LocoBase {
public:
    virtual ~Unk_LocoPreparingToStop();
    virtual void OnEnter();
    virtual void vf_30();
    virtual void vf_38();
    virtual void vf_40();
    virtual void vf_48();
    virtual bool vf_68(void* path,void* request,bool flag,const Unk_Vec4* dir);
    virtual bool vf_70();
    virtual bool vf_78();
    virtual bool vf_80(Unk_AnimStateInstance* inst);
    Unk_AnimActionEx action;
    U8 tail[16];
};

// @func 0x0018a850 sym=_ZN23Unk_LocoPreparingToStopD2Ev


// @func 0x0018a860 sym=_ZN23Unk_LocoPreparingToStopD0Ev
Unk_LocoPreparingToStop::~Unk_LocoPreparingToStop() {}

// vtable 0x1493510
class Unk_LocoStoppingLocomotion : public Unk_LocoBase {
public:
    virtual ~Unk_LocoStoppingLocomotion();
    virtual void OnEnter();
    virtual void vf_30();
    virtual void vf_38();
    virtual void vf_40();
    virtual bool vf_60();
    virtual bool vf_68(void* path,void* request,bool flag,const Unk_Vec4* dir);
    virtual bool vf_70();
    Unk_AnimActionEx action;
    bool field_c0;   // +0xc0 [V] set by vf_38, cleared by OnEnter
    U8 tail[15];
};

// @func 0x0018a890 sym=_ZN26Unk_LocoStoppingLocomotionD2Ev


// @func 0x0018a8a0 sym=_ZN26Unk_LocoStoppingLocomotionD0Ev
Unk_LocoStoppingLocomotion::~Unk_LocoStoppingLocomotion() {}

// vtable 0x14935a8
class Unk_LocoChangingDemeanor : public Unk_LocoBase {
public:
    virtual ~Unk_LocoChangingDemeanor();
    virtual void OnEnter();
    virtual void vf_38();
    virtual void vf_40();
    virtual void vf_48();
    virtual bool vf_78();
    virtual void vf_88();
    AnimAction simple; // +0x1c
};

// @func 0x0018a8e0 sym=_ZN24Unk_LocoChangingDemeanorD2Ev


// @func 0x0018a8f0 sym=_ZN24Unk_LocoChangingDemeanorD0Ev
Unk_LocoChangingDemeanor::~Unk_LocoChangingDemeanor() {}

// vtable 0x1493648
class Unk_LocoStartingAStep : public Unk_LocoBase {
public:
    virtual ~Unk_LocoStartingAStep();
    virtual void vf_38();
    virtual bool vf_60();
    virtual bool vf_70();
    virtual bool vf_78();
};

// @func 0x0018a910 sym=_ZN21Unk_LocoStartingAStepD2Ev


// @func 0x0018a920 sym=_ZN21Unk_LocoStartingAStepD0Ev
Unk_LocoStartingAStep::~Unk_LocoStartingAStep() {}

// vtable 0x14936e0
class Unk_LocoStepping : public Unk_LocoBase {
public:
    virtual ~Unk_LocoStepping();
    virtual void vf_38();
    virtual bool vf_60();
    virtual bool vf_70();
    virtual bool vf_78();
};

// @func 0x0018a960 sym=_ZN16Unk_LocoSteppingD2Ev


// @func 0x0018a970 sym=_ZN16Unk_LocoSteppingD0Ev
Unk_LocoStepping::~Unk_LocoStepping() {}

// vtable 0x1493778
class Unk_LocoEndingAStep : public Unk_LocoBase {
public:
    virtual ~Unk_LocoEndingAStep();
    virtual void vf_38();
    virtual bool vf_60();
    virtual bool vf_70();
    virtual bool vf_78();
};

// @func 0x0018a9b0 sym=_ZN19Unk_LocoEndingAStepD2Ev


// @func 0x0018a9c0 sym=_ZN19Unk_LocoEndingAStepD0Ev
Unk_LocoEndingAStep::~Unk_LocoEndingAStep() {}

// vtable 0x1493810
class Unk_LocoTurningInPlace : public Unk_LocoBase {
public:
    virtual ~Unk_LocoTurningInPlace();
    virtual void OnEnter();
    virtual void vf_38();
    virtual bool vf_60();
    Unk_AnimActionEx action;
};

// @func 0x0018aa00 sym=_ZN22Unk_LocoTurningInPlaceD2Ev


// @func 0x0018aa10 sym=_ZN22Unk_LocoTurningInPlaceD0Ev
Unk_LocoTurningInPlace::~Unk_LocoTurningInPlace() {}

// vtable 0x14938a8
class Unk_LocoMoveToMove : public Unk_LocoBase {
public:
    virtual ~Unk_LocoMoveToMove();
    virtual void OnEnter();
    virtual void vf_30();
    virtual void vf_38();
    virtual void vf_40();
    virtual bool vf_60();
    virtual bool vf_68(void* path,void* request,bool flag,const Unk_Vec4* dir);
    virtual bool vf_78();
    Unk_AnimActionEx action;
};

// @func 0x0018aa30 sym=_ZN18Unk_LocoMoveToMoveD2Ev


// @func 0x0018aa40 sym=_ZN18Unk_LocoMoveToMoveD0Ev
Unk_LocoMoveToMove::~Unk_LocoMoveToMove() {}

// vtable 0x1493940
class Unk_LocoInterrupted : public Unk_LocoBase {
public:
    virtual ~Unk_LocoInterrupted();
    virtual void vf_30();
    virtual void vf_40();
    virtual void vf_48();
    virtual bool vf_60();
};

// @func 0x0018aa70 sym=_ZN19Unk_LocoInterruptedD2Ev


// @func 0x0018aa80 sym=_ZN19Unk_LocoInterruptedD0Ev
Unk_LocoInterrupted::~Unk_LocoInterrupted() {}

// vtable 0x14939d8
class Unk_LocoHandoff : public Unk_LocoBase {
public:
    virtual ~Unk_LocoHandoff();
    virtual void OnEnter();
    virtual void vf_30();
    virtual bool vf_60();
    virtual bool vf_68(void* path,void* request,bool flag,const Unk_Vec4* dir);
    virtual bool vf_78();
    virtual bool vf_80(Unk_AnimStateInstance* inst);
    virtual bool vf_88(Unk_AnimStateInstance* inst);
};

// @func 0x0018aaa0 sym=_ZN15Unk_LocoHandoffD2Ev


// @func 0x0018aab0 sym=_ZN15Unk_LocoHandoffD0Ev
Unk_LocoHandoff::~Unk_LocoHandoff() {}

// vtable 0x1493a78
class Unk_LocoRefreshingDistInfo : public Unk_LocoBase {
public:
    virtual ~Unk_LocoRefreshingDistInfo();
    virtual void OnEnter();
    virtual void vf_30();
    virtual void vf_40();
    virtual void vf_48();
    virtual void vf_50();
    virtual bool vf_60();
    bool interrupted;
};

// @func 0x0018aad0 sym=_ZN26Unk_LocoRefreshingDistInfoD2Ev


// @func 0x0018aae0 sym=_ZN26Unk_LocoRefreshingDistInfoD0Ev
Unk_LocoRefreshingDistInfo::~Unk_LocoRefreshingDistInfo() {}

// vtable 0x1493b38
class Unk_LocoChangingWeaponUpDown : public Unk_LocoChangingDemeanor {
public:
    virtual ~Unk_LocoChangingWeaponUpDown();
    virtual float vf_58();
};

// @func 0x0018ab60 sym=_ZN28Unk_LocoChangingWeaponUpDownD2Ev


// @func 0x0018ab70 sym=_ZN28Unk_LocoChangingWeaponUpDownD0Ev
Unk_LocoChangingWeaponUpDown::~Unk_LocoChangingWeaponUpDown() {}

// vtable 0x1493bd8
class Unk_LocoPlayingGivenAnimation : public Unk_LocoBase {
public:
    virtual ~Unk_LocoPlayingGivenAnimation();
};

// @func 0x0018abd0 sym=_ZN29Unk_LocoPlayingGivenAnimationD2Ev


// @func 0x0018abe0 sym=_ZN29Unk_LocoPlayingGivenAnimationD0Ev
Unk_LocoPlayingGivenAnimation::~Unk_LocoPlayingGivenAnimation() {}

// @func 0x00184330
Unk_LocoBase* sub_0184330(const LocoDesc* desc,void*)
{
    static_assert(sizeof(Unk_LocoStopped)==0x20,"state size");
    auto state=new Unk_LocoStopped;
    state->desc=desc;
    return state;
}

// @func 0x00184a90
Unk_LocoBase* sub_0184a90(const LocoDesc* desc,void*)
{
    static_assert(sizeof(Unk_LocoStartingLocomotion)==0xc0,"state size");
    auto state=new Unk_LocoStartingLocomotion;
    state->desc=desc;
    return state;
}

// @func 0x00184d00
Unk_LocoBase* sub_0184d00(const LocoDesc* desc,void*)
{
    static_assert(sizeof(Unk_LocoCustomStartAnim)==0x160,"state size");
    auto state=new Unk_LocoCustomStartAnim;
    state->desc=desc;
    return state;
}

// @func 0x00185110
Unk_LocoBase* sub_0185110(const LocoDesc* desc,void*)
{
    static_assert(sizeof(Unk_LocoLocomoting)==0x20,"state size");
    auto state=new Unk_LocoLocomoting;
    state->desc=desc;
    return state;
}

// @func 0x00185180
Unk_LocoBase* sub_0185180(const LocoDesc* desc,void*)
{
    static_assert(sizeof(Unk_LocoLocomotingBlind)==0x20,"state size");
    auto state=new Unk_LocoLocomotingBlind;
    state->desc=desc;
    return state;
}

// @func 0x00185d80
Unk_LocoBase* sub_0185d80(const LocoDesc* desc,void*)
{
    static_assert(sizeof(Unk_LocoPreparingToStop)==0xd0,"state size");
    auto state=new Unk_LocoPreparingToStop;
    state->desc=desc;
    return state;
}

// @func 0x00187420
Unk_LocoBase* sub_0187420(const LocoDesc* desc,void*)
{
    static_assert(sizeof(Unk_LocoStoppingLocomotion)==0xd0,"state size");
    auto state=new Unk_LocoStoppingLocomotion;
    state->desc=desc;
    return state;
}

// @func 0x00187660
Unk_LocoBase* sub_0187660(const LocoDesc* desc,void*)
{
    static_assert(sizeof(Unk_LocoChangingDemeanor)==0x40,"state size");
    auto state=new Unk_LocoChangingDemeanor;
    state->desc=desc;
    return state;
}

// @func 0x001876b0
Unk_LocoBase* sub_01876b0(const LocoDesc* desc,void*)
{
    static_assert(sizeof(Unk_LocoChangingWeaponUpDown)==0x40,"state size");
    auto state=new Unk_LocoChangingWeaponUpDown;
    state->desc=desc;
    return state;
}

// @func 0x00187a10
Unk_LocoBase* sub_0187a10(const LocoDesc* desc,void*)
{
    static_assert(sizeof(Unk_LocoStartingAStep)==0x20,"state size");
    auto state=new Unk_LocoStartingAStep;
    state->desc=desc;
    return state;
}

// @func 0x00187be0
Unk_LocoBase* sub_0187be0(const LocoDesc* desc,void*)
{
    static_assert(sizeof(Unk_LocoStepping)==0x20,"state size");
    auto state=new Unk_LocoStepping;
    state->desc=desc;
    return state;
}

// @func 0x00187c20
Unk_LocoBase* sub_0187c20(const LocoDesc* desc,void*)
{
    static_assert(sizeof(Unk_LocoEndingAStep)==0x20,"state size");
    auto state=new Unk_LocoEndingAStep;
    state->desc=desc;
    return state;
}

// @func 0x001890f0
Unk_LocoBase* sub_01890f0(const LocoDesc* desc,void*)
{
    static_assert(sizeof(Unk_LocoTurningInPlace)==0xc0,"state size");
    auto state=new Unk_LocoTurningInPlace;
    state->desc=desc;
    return state;
}

// @func 0x00189610
Unk_LocoBase* sub_0189610(const LocoDesc* desc,void*)
{
    static_assert(sizeof(Unk_LocoMoveToMove)==0xc0,"state size");
    auto state=new Unk_LocoMoveToMove;
    state->desc=desc;
    return state;
}

// @func 0x00189660
Unk_LocoBase* sub_0189660(const LocoDesc* desc,void*)
{
    static_assert(sizeof(Unk_LocoPlayingGivenAnimation)==0x20,"state size");
    auto state=new Unk_LocoPlayingGivenAnimation;
    state->desc=desc;
    return state;
}

// @func 0x00189bf0
Unk_LocoBase* sub_0189bf0(const LocoDesc* desc,void*)
{
    static_assert(sizeof(Unk_LocoInterrupted)==0x20,"state size");
    auto state=new Unk_LocoInterrupted;
    state->desc=desc;
    return state;
}

// @func 0x0018a2d0
Unk_LocoBase* sub_018a2d0(const LocoDesc* desc,void*)
{
    static_assert(sizeof(Unk_LocoHandoff)==0x20,"state size");
    auto state=new Unk_LocoHandoff;
    state->desc=desc;
    return state;
}

// @func 0x0018a380
Unk_LocoBase* sub_018a380(const LocoDesc* desc,void*)
{
    static_assert(sizeof(Unk_LocoRefreshingDistInfo)==0x20,"state size");
    auto state=new Unk_LocoRefreshingDistInfo;
    state->desc=desc;
    return state;
}

// @func 0x0018abf0
void sub_018abf0()
{
    g_157dc2c=0;
    sub_00e9700(&g_157dd20,sub_0184330,"Stopped",3);
    sub_00e9700(&g_157dc78,sub_0184a90,"StartingLocomotion",3);
    sub_00e9700(&g_157dc90,sub_0184d00,"CustomStartAnim",3);
    sub_00e9700(&g_157dd80,sub_0185110,"Locomoting",3);
    sub_00e9700(&g_157dc60,sub_0185180,"LocomotingBlind",3);
    sub_00e9700(&g_157dc30,sub_0185d80,"PreparingToStop",3);
    sub_00e9700(&g_157dca8,sub_0187420,"StoppingLocomotion",3);
    sub_00e9700(&g_157dd38,sub_0187660,"ChangingDemeanor",3);
    sub_00e9700(&g_157dd50,sub_01876b0,"ChangingWeaponUpDown",3);
    sub_00e9700(&g_157dcd8,sub_0187a10,"StartingAStep",3);
    sub_00e9700(&g_157dcc0,sub_0187be0,"Stepping",3);
    sub_00e9700(&g_157dcf0,sub_0187c20,"EndingAStep",3);
    sub_00e9700(&g_157dd98,sub_01890f0,"TurningInPlace",3);
    sub_00e9700(&g_157ddc8,sub_0189610,"MoveToMove",3);
    sub_00e9700(&g_157ddb0,sub_0189660,"PlayingGivenAnimation",3);
    sub_00e9700(&g_157dd08,sub_0189bf0,"Interrupted",2);
    sub_00e9700(&g_157dd68,sub_018a2d0,"Handoff",3);
    sub_00e9700(&g_157dc48,sub_018a380,"RefreshingDistInfo",3);
}

// @func 0x00183dd0
void Unk_LocoBase::OnEnter() {  }

// @func 0x00183de0
void Unk_LocoBase::vf_50()
{
    auto& m=machine(owner);
    m.SetupNextState(&g_157dd08,nullptr,0);
    m.sub_0c02960();
}

// @func 0x00183e10
bool Unk_LocoStopped::vf_60()
{
    auto ch=owner->GetCharacter();
    auto inst=sub_09fbd30((Unk_AnimStateLayer*)sub_09fade0(anim(ch)));
    bool noMask=!inst || !(at<U8>((void*)inst,0xfc)&0x20);
    U64 filter[2];
    filter[0]=0;
    filter[1]=0x20;
    return !(slot<bool>(ch,0x9b8,filter,1) || noMask);
}

// @func 0x00183e90
bool Unk_LocoStopped::vf_68(void* path,void* request,bool flag,const Unk_Vec4* dir) { return sub_0175e70(owner,path,request,flag,dir); }

// @func 0x00184720
bool Unk_LocoStartingLocomotion::vf_68(void* path,void* request,bool flag,const Unk_Vec4* dir) { return sub_0175e70(owner,path,request,flag,dir); }

// @func 0x00184730
void Unk_LocoStartingLocomotion::vf_30()
{
    auto dir=at<__m128>(owner,0x1e0);
    at<U32>(owner,0x1508)=0;
    at<__m128>(owner,0x1510)=unit(dir,_mm_setr_ps(1,0,0,0));
}

// @func 0x00184a80
bool Unk_LocoStartingLocomotion::vf_70() { return at<U32>(owner,0xe0)==1; }

// @func 0x00184c80
void Unk_LocoCustomStartAnim::vf_38()
{
    auto o=owner;
    auto ac=anim(o->GetCharacter());
    custom.Update(ac);
    if (custom.m_1c!=1 && custom.sub_09c94e0(ac)) machine(o).SetupNextState(&g_157dd80,nullptr,0);
}

// @func 0x00185150
void Unk_LocoLocomotingBlind::vf_40() { change(&g_157dd80); }

// @func 0x00185170
void Unk_LocoLocomotingBlind::vf_30() { sub_017a5a0(owner); }

// @func 0x00185540
void Unk_LocoPreparingToStop::vf_40()
{
    auto o=owner;
    auto ch=o->GetCharacter();
    auto ac=anim(ch);
    action.Request(ac,0xb7ad9b2,0,&at<BoundFrame>(ch,0xd0),-1);
    action.sub_09c9120();
    at<bool>(o,0x7c)=true;
    machine(o).SetupNextState(&g_157dd80,nullptr,0);
}

// @func 0x001855c0
void Unk_LocoPreparingToStop::vf_48()
{
    at<bool>(owner,0x7c)=true;
    change(&g_157dd80);
}

// @func 0x001855e0
bool Unk_LocoPreparingToStop::vf_68(void* path,void* request,bool flag,const Unk_Vec4* dir) { return at<U32>(request,0x10)!=at<U32>(owner,0xe0); }

// @func 0x00185d60
bool Unk_LocoPreparingToStop::vf_80(Unk_AnimStateInstance* inst) { return inst && (at<U8>(inst,0xf9)&1); }

// @func 0x00185fb0
void Unk_LocoStoppingLocomotion::vf_40() { change(&g_157dd20); }

// @func 0x00185fd0
void Unk_LocoStoppingLocomotion::vf_30()
{
    auto o=owner;
    if (at<bool>(o,0x88)) sub_017a5a0(o);
    auto ch=o->GetCharacter();
    auto& value=at<float>(sub_09f9630(anim(ch)),0xf8);
    value=sub_0107390(ch,value,1,.5f);
}

// @func 0x00187470
void Unk_LocoChangingDemeanor::OnEnter()
{
    auto o=owner;
    auto ac=anim(o->GetCharacter());
    auto id=*stateArg<U32>(o);
    simple.Request(ac,id,1,nullptr,-1);
    at<bool>(o,0xa1)=true;
}

// @func 0x00187540
void Unk_LocoChangingDemeanor::vf_38()
{
    simple.Update(anim(owner->GetCharacter()));
    if (simple.m_1c==1) return;
    auto prev=at<LocoDesc*>(owner,0x38);
    if (!prev || prev==&g_157dd08 || prev==&g_157dd68) prev=&g_157dd20;
    change(prev);
    at<bool>(owner,0x9d)=true;
    at<float>(owner,0x208)=at<float>(owner,0x200)=1;
    at<U32>(owner,0x120)=0;
    at<__m128>(owner,0xf0)=_mm_setzero_ps();
    at<__m128>(owner,0x100)=_mm_setr_ps(0,0,0,1);
    at<U64>(owner,0x110)=0;
    at<U32>(owner,0x128)=0;
    at<U32>(owner,0x1500)=0;
    at<float>(owner,0x1504)=-1;
}

// @func 0x00187620
void Unk_LocoBase::vf_38() {  }

// @func 0x00187630
void Unk_LocoChangingDemeanor::vf_40() { vf_88(); }

// @func 0x00187640
void Unk_LocoChangingDemeanor::vf_48() { vf_88(); }

// @func 0x00187650
void Unk_LocoChangingDemeanor::vf_88() { simple.Reset(); }

// @func 0x00189340
void Unk_LocoMoveToMove::vf_40()
{
    auto o=owner;
    auto ch=o->GetCharacter();
    auto ac=anim(ch);
    action.Request(ac,0xddd0db46,0,&at<BoundFrame>(ch,0xd0),-1);
    machine(o).SetupNextState(&g_157dd80,nullptr,0);
}

// @func 0x001893b0
bool Unk_LocoMoveToMove::vf_68(void* path,void* request,bool flag,const Unk_Vec4* dir) { return sub_0175e70(owner,path,request,flag,dir); }

// @func 0x001895c0
void Unk_LocoMoveToMove::vf_38()
{
    auto o=owner;
    auto ac=anim(o->GetCharacter());
    action.Update(ac);
    if (action.m_1c!=1) machine(o).SetupNextState(&g_157dd80,nullptr,0);
}

// @func 0x001896c0
void Unk_LocoInterrupted::vf_40() { sub_01896d0(this); }

// @func 0x001898d0
void Unk_LocoInterrupted::vf_48() { sub_01896d0(this); }

// @func 0x00189ba0
void Unk_LocoInterrupted::vf_30()
{
    auto o=owner;
    o->GetCharacter();
    if (!sub_017a2c0(o)) {
        auto mode=slot<U32>(o,0x238,true);
        slot<void>(o,0x240,mode);
    }
}

// @func 0x00189d50
bool Unk_LocoHandoff::vf_68(void* path,void* request,bool flag,const Unk_Vec4* dir) { return true; }

// @func 0x0018a040
bool Unk_LocoHandoff::vf_78() { return stateArg<Unk_NavCharAnimNotify>(owner)->m_mode!=3; }

// @func 0x0018a0d0
bool Unk_LocoHandoff::vf_80(Unk_AnimStateInstance* inst)
{
    auto ch=owner->GetCharacter();
    auto args=stateArg<Unk_NavCharAnimNotify>(owner);
    // Q14: Check the instance ID before testing the notification flag and frame.
    if (inst && at<U32>(inst,0x164)==sub_0874db0(args,(NdGameObject*)ch)) {
        if ((at<U8>(inst,0xf8)&8) && args->field_04>=0 && inst->sub_09e2e50()>=args->field_04)
            return true;
    }
    return false;
}

// @func 0x0018a1c0
bool Unk_LocoHandoff::vf_88(Unk_AnimStateInstance* inst)
{
    auto o=owner;
    auto args=stateArg<Unk_NavCharAnimNotify>(o);
    if (inst && inst->sub_09e2e50()>=args->field_08) return true;
    auto prod=at<__m128>(o,0x1e0)*at<__m128>(o,0x1510);
    auto d=_mm_cvtss_f32(UnkV_Splat0(prod)+UnkV_Splat2(prod));
    return acosf(d<=1?(d>-1?d:-1):1)*57.29578f>15;
}

// @func 0x0018a310
void Unk_LocoRefreshingDistInfo::OnEnter() { interrupted=false; }

// @func 0x0018a320
void Unk_LocoRefreshingDistInfo::vf_30()
{
    auto self=owner;   // read once, before the call [V 0x18a32c]
    if (sub_0174120(self,sub_0bc8b20(0)>.5f))
        machine(self).SetupNextState(interrupted?&g_157dd08:&g_157dd20,nullptr,0);
}

// @func 0x0018a610
void Unk_LocoBase::LatchStartTime()
{
    auto self=owner;   // read once [V 0x18a61a]
    RECON_ASSERT(self,"pSelf",LOCO_MACHINE_FILE,"LatchStartTime",0x61);
    auto clock=at<void*>(self->GetCharacter(),0xb0);
    RECON_ASSERT(clock,"pClock",LOCO_MACHINE_FILE,"LatchStartTime",0x63);
    started=at<I32>(clock,0x10);
}

// @func 0x0018a6b0
void Unk_LocoBase::vf_30() {  }

// @func 0x0018a6c0
void Unk_LocoBase::vf_40() {  }

// @func 0x0018a6d0
void Unk_LocoBase::vf_48() {  }

// @func 0x0018a6e0
float Unk_LocoBase::vf_58() { return 1; }

// @func 0x0018a6f0
bool Unk_LocoBase::vf_60() { return true; }

// @func 0x0018a700
bool Unk_LocoBase::vf_68(void* path,void* request,bool flag,const Unk_Vec4* dir) { return false; }

// @func 0x0018a710
bool Unk_LocoBase::vf_70() { return false; }

// @func 0x0018a720
bool Unk_LocoBase::vf_78() { return false; }

// @func 0x0018a730
bool Unk_LocoBase::vf_80(Unk_AnimStateInstance* inst) { return false; }

// @func 0x0018a760
bool Unk_LocoStopped::vf_70() { return true; }

// @func 0x0018a790
bool Unk_LocoStartingLocomotion::vf_60() { return false; }

// @func 0x0018a7a0
bool Unk_LocoStartingLocomotion::vf_78() { return true; }

// @func 0x0018a7f0
bool Unk_LocoLocomoting::vf_68(void* path,void* request,bool flag,const Unk_Vec4* dir) { return true; }

// @func 0x0018a800
bool Unk_LocoLocomoting::vf_70() { return true; }

// @func 0x0018a810
bool Unk_LocoLocomoting::vf_78() { return true; }

// @func 0x0018a840
bool Unk_LocoLocomotingBlind::vf_70() { return true; }

// @func 0x0018a870
bool Unk_LocoPreparingToStop::vf_70() { return true; }

// @func 0x0018a880
bool Unk_LocoPreparingToStop::vf_78() { return true; }

// @func 0x0018a8b0
bool Unk_LocoStoppingLocomotion::vf_60() { return field_c0; }

// @func 0x0018a8c0
bool Unk_LocoStoppingLocomotion::vf_68(void* path,void* request,bool flag,const Unk_Vec4* dir) { return field_c0; }

// @func 0x0018a8d0
bool Unk_LocoStoppingLocomotion::vf_70() { return field_c0; }

// @func 0x0018a900
bool Unk_LocoChangingDemeanor::vf_78() { return at<bool>(owner,0x7c); }

// @func 0x0018a930
bool Unk_LocoStartingAStep::vf_60() { return false; }

// @func 0x0018a940
bool Unk_LocoStartingAStep::vf_70() { return true; }

// @func 0x0018a950
bool Unk_LocoStartingAStep::vf_78() { return true; }

// @func 0x0018a980
bool Unk_LocoStepping::vf_60() { return false; }

// @func 0x0018a990
bool Unk_LocoStepping::vf_70() { return true; }

// @func 0x0018a9a0
bool Unk_LocoStepping::vf_78() { return true; }

// @func 0x0018a9d0
bool Unk_LocoEndingAStep::vf_60() { return false; }

// @func 0x0018a9e0
bool Unk_LocoEndingAStep::vf_70() { return true; }

// @func 0x0018a9f0
bool Unk_LocoEndingAStep::vf_78() { return true; }

// @func 0x0018aa20
bool Unk_LocoTurningInPlace::vf_60() { return false; }

// @func 0x0018aa50
bool Unk_LocoMoveToMove::vf_60() { return action.m_1c!=1; }

// @func 0x0018aa60
bool Unk_LocoMoveToMove::vf_78() { return true; }

// @func 0x0018aa90
bool Unk_LocoInterrupted::vf_60() { return true; }

// @func 0x0018aac0
bool Unk_LocoHandoff::vf_60() { return true; }

// @func 0x0018aaf0
void Unk_LocoRefreshingDistInfo::vf_40() { interrupted=false; }

// @func 0x0018ab00
void Unk_LocoRefreshingDistInfo::vf_48() { interrupted=false; }

// @func 0x0018ab10
void Unk_LocoRefreshingDistInfo::vf_50() { interrupted=true; }

// @func 0x0018ab20
bool Unk_LocoRefreshingDistInfo::vf_60() { return false; }

// @func 0x0018ab80
float Unk_LocoChangingWeaponUpDown::vf_58()
{
    auto ac=anim(owner->GetCharacter());
    auto inst=simple.GetTransitionDestInstance((const void*)ac);
    return inst?at<float>((void*)inst,0x148):1;
}
#include <float.h>
#include <string.h>
#define LOCO_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/controller/locomotion-controller.cpp"

bool npcMpAllocate(void*,U32) __asm__("_ZN19Unk_MovePerformance13AllocateCacheEj");
bool npcMpDisable(void*,NdGameObject*,U32) __asm__("_ZN19Unk_MovePerformance11sub_01cc1d0EP12NdGameObjectj");
void npcMpRelocate(void*,I64,uintptr_t,uintptr_t) __asm__("_ZN19Unk_MovePerformance11sub_01cbea0Elmm");
U32 sub_08682b0(const Unk_NavCharacter*);
const U8* sub_09e2d30(Unk_AnimStateInstance*) __asm__("_Z11sub_09e2d30PK21Unk_AnimStateInstance");
bool sub_0874e60(Unk_NavCharAnimNotify*,NdGameObject*,Unk_NavCharAnimNotify*);

struct alignas(16) Unk_LocoRequest {
    U32 flags,kind;
    U8 pad8[8];
    I32 count;
    U8 pad14[12];
    Unk_Vec4 points[64];
    Unk_Vec4 goal;
    U8 extra[9];
    U8 pad439[7];
    U8 option;
    U8 pad441[3];
    float distance;
    U32 data[4];
    U8 end[9];
    Unk_LocoRequest& operator=(const Unk_LocoRequest& o) {
        memcpy(&flags,&o.flags,8);          // flags, kind: one 8-byte copy [V 0x1717b6]
        count=o.count;
        for (int i=0;i<64;i++) points[i]=o.points[i];
        goal=o.goal;
        memcpy(extra,o.extra,9);
        option=o.option;
        memcpy(&distance,&o.distance,8);    // distance, data[0]: one 8-byte copy [V 0x171821]
        for (int i=1;i<4;i++) data[i]=o.data[i];
        memcpy(end,o.end,9);
        return *this;
    }
};
static_assert(sizeof(Unk_LocoRequest)==0x470,"request stride");

void sub_0172c00(LocoOwner*,Unk_LocoRequest*);
bool sub_0173400(LocoOwner*,Unk_LocoRequest*);
void sub_0171de0(LocoOwner*,Unk_LocoRequest*);

class Unk_LocomotionCtrl : public LocoOwner {
public:
    Unk_LocomotionCtrl();
    ~Unk_LocomotionCtrl() override;
    void Init(Unk_NavCharacter*,Unk_NavControl*) override;
    void CtrlVf20() override;
    void CtrlVf28() override;
    void Relocate(I64,uintptr_t,uintptr_t) override;
    void CtrlVf38() override;
    void UpdateStatus() override;
    void CtrlVf50() override;
    void CtrlVf58() override;
    bool CtrlVf60() const override;
    U32 CtrlVf80() override;
    virtual U32 vf_90(void*);
    virtual U32 vf_98(void*);
    virtual bool vf_a0();
    virtual bool vf_a8();
    virtual bool vf_b0();
    virtual bool vf_b8();
    virtual bool vf_c0(U32);
    virtual bool CanStrafe(I32);
    virtual void vf_d0(void*,void*,I32,I32);
    virtual void vf_d8(const Unk_Vec4&);
    virtual void vf_e0();
    virtual void vf_e8(const Unk_Vec4&);
    virtual void vf_f0(U32,float);
    virtual void vf_f8(U32);
    virtual U32 vf_100();
    virtual U32 vf_108();
    virtual U32 vf_110();
    virtual void vf_118(U32);
    virtual U32 vf_120();
    virtual void ApplyDemeanor(I32);
    virtual bool vf_130();
    virtual bool vf_138();
    virtual bool vf_140();
    virtual bool vf_148();
    virtual bool vf_150();
    virtual bool vf_158();
    virtual U32 vf_160();
    virtual bool vf_168(void*);
    virtual void vf_170();
    virtual bool vf_178();
    virtual bool vf_180(Unk_AnimStateInstance*,const Locator*,Locator*);
    virtual bool CalculateProceduralApRef(Unk_AnimStateInstance*);
    virtual float vf_190(Unk_AnimStateInstance*);
    virtual U32 CollectPotentialApEntryStates(I32,void*,U32);
    virtual float vf_1a0(void*,I32);
    virtual float vf_1a8(void*,I32);
    virtual U32 RestrictMotionType(I32,bool,U32,bool,bool,float);
    virtual void vf_1b8(Unk_NavCharAnimNotify*);
    virtual float vf_1c0();
    virtual float vf_1c8(U32,bool);
    virtual float vf_1d0();
    virtual float vf_1d8();
    virtual float vf_1e0();
    virtual bool vf_1e8(const Unk_Vec4*,I32);
    virtual bool vf_1f0();
    virtual bool vf_1f8(U32,U32);
    virtual bool vf_200(U32);
    virtual bool vf_208(U32);
    virtual bool vf_210();
    virtual bool vf_218(void*);
    virtual void vf_220(U32);
    virtual Unk_Vec4 vf_228();
    virtual void vf_230(U32);
    virtual U32 vf_238(bool);
    virtual bool vf_240(U32);
    virtual U32 vf_248(const Unk_LocoRequest*);
    virtual U32 vf_250();
    virtual U32 vf_258();
    virtual void vf_260();

    Unk_LocoMachine fsm; // +0x18
    U8 modes[0xc8]; // +0x78
    Unk_AnimActionEx action; // +0x140
    U8 motion[0x50];
    BoundFrame ref; // +0x230
    U8 path[0x428];
    U32 status,serial;
    Unk_LocoRequest requests[3]; // pending, active, previous
    Unk_NavCharAnimNotify notify[8];
    U8 blend[0x50];
    U8 performance[0x190];
    void* types[3];
    U32 overlay[3],ids[3];
    uintptr_t binding;
    Unk_AnimTrack tracks[3];

    Unk_LocoBase* state() const { return (Unk_LocoBase*)fsm.m_pState; }
    const LocoDesc* current() const { return state()?state()->desc:nullptr; }
    void resetMotion();
    void change(const LocoDesc* desc) {
        fsm.SetupNextState(desc,nullptr,0);
        fsm.sub_0c02960();
    }
};
using Locomotion=Unk_LocomotionCtrl;
static_assert(sizeof(Locomotion)==0x1750,"controller size");
static_assert(__builtin_offsetof(Locomotion,requests)==0x6c0,"request offset");
static_assert(__builtin_offsetof(Locomotion,tracks)==0x16e8,"track offset");


// @func 0x00171070
LocoOwner* sub_0171070() { return new Locomotion; }

// @func 0x001710a0 sym=_ZN18Unk_LocomotionCtrlC2Ev
Unk_LocomotionCtrl::Unk_LocomotionCtrl()
{
    auto identity=_mm_setr_ps(0,0,0,1);
    auto zero=_mm_setzero_ps();
    at<U32>(this,0x78)=0;
    at<U32>(this,0x80)=at<U32>(this,0x84)=3;
    at<U32>(this,0x8c)=at<U32>(this,0x90)=3;
    at<U16>(this,0x7c)=at<U16>(this,0x88)=0;
    memset((U8*)this+0x98,0,9);
    at<U32>(this,0xa8)=0;
    at<__m128>(this,0xf0)=at<__m128>(this,0x120)=zero;
    at<__m128>(this,0x100)=identity;
    at<__m128>(this,0x110)=_mm_setr_ps(0,0,0,-1);
    at<U32>(this,0x130)=0;
    auto x=_mm_setr_ps(1,0,0,0);
    at<__m128>(this,0x1e0)=at<__m128>(this,0x1f0)=x;
    at<float>(this,0x200)=at<float>(this,0x208)=1;
    at<float>(this,0x204)=0;
    at<__m128>(this,0x210)=zero;
    at<U32>(this,0x2a0)=0;
    memset(requests,0,sizeof(requests));
    at<__m128>(this,0x14d0)=at<__m128>(this,0x1510)=x;
    at<U64>(this,0x14e0)=0;
    at<U32>(this,0x14e8)=0;
    at<__m128>(this,0x14f0)=zero;
    at<float>(this,0x1500)=0;
    at<float>(this,0x1504)=-1;
    at<U32>(this,0x1508)=0;
    npcMpInit(performance);
    at<U32>(this,0x6b4)=0;
    at<__m128>(this,0xb0)=at<__m128>(this,0xd0)=identity;
    at<U64>(this,0xc0)=at<U64>(this,0xe0)=0x100000000ull;
    at<U8>(this,0xc8)|=1;
    at<U8>(this,0xe8)=at<U8>(this,0xc8);
    at<U8>(this,0xa1)=0;
    binding=0;
    at<U32>(this,0xa4)=0;
    memset(&status,0,0xd58);
    memset(types,0,sizeof(types));
}

// @func 0x0018a530 sym=_ZN18Unk_LocomotionCtrlD2Ev


// @func 0x0018a580 sym=_ZN18Unk_LocomotionCtrlD0Ev
Unk_LocomotionCtrl::~Unk_LocomotionCtrl()
{
    npcMpJobEnd(performance+0x90);
}

struct Unk_LocoOverlays {
    U32 up,down,none;
    explicit Unk_LocoOverlays(Unk_NavCharacter* ch) {
        auto prefix=slot<const char*>(ch,0xa80);
        up=sub_0108c90(prefix,"weapon-up-down","up");
        down=sub_0108c90(prefix,"weapon-up-down","down");
        none=sub_0108c90(prefix,"weapon-up-down","no-weapon");
    }
    U32 forMode(U32 mode) const { return mode==1?up:mode==2?down:none; }
};

// @func 0x001715d0
void Unk_LocomotionCtrl::Init(Unk_NavCharacter* ch,Unk_NavControl* control)
{
    LocoOwner::Init(ch,control);
    at<U32>(this,0xa8)=0;
    at<U32>(this,0x94)=3;
    at<__m128>(this,0x1e0)=_mm_setr_ps(0,0,1,0);
    at<__m128>(this,0x1f0)=_mm_setr_ps(0,0,1,0);
    at<U32>(this,0x78)=sub_08682a0(ch);
    at<U32>(this,0xa4)=0;
    status=0;
    at<U32>(this,0x2a0)=0;
    at<U32>(this,0x14e0)=0;
    at<U32>(this,0x14e4)=0;
    memset(requests,0,sizeof(requests));
    npcMpAllocate(performance,16);
    Unk_LocoOverlays sets(ch);
    if (LookupPointerOrDefault(sets.up,nullptr) && LookupPointerOrDefault(sets.down,nullptr) &&
        LookupPointerOrDefault(sets.none,nullptr)) at<bool>(this,0x9f)=true;
    for (auto& key:overlay) key=0x9b322e40;
    for (auto& id:ids) id=0;
    fsm.InitRaw(this,0x220,0x140);
    change(&g_157dc48);
}

// @func 0x00171770
void** sub_0171770(LocoOwner* c)
{
    return (void**)((U8*)c->GetCharacter()+0x998);
}

// @func 0x00171790
U32 sub_0171790(LocoOwner* c) { return sub_08682b0(c->GetCharacter()); }

// @func 0x001717b0
U32 Unk_LocomotionCtrl::vf_248(const Unk_LocoRequest* request)
{
    ++serial;
    requests[0]=*request;
    status=1;
    return serial;
}

// @func 0x00171880
U32 Unk_LocomotionCtrl::vf_250() { return status; }

// @func 0x00171890
U32 Unk_LocomotionCtrl::vf_258() { return serial; }

// @func 0x001718a0
U32 sub_01718a0(LocoOwner*) { return 0; }

static float locoDistance(Unk_NavCharacter* ch,float distance)
{
    float minValue=at<float>(sub_086a4d0((Character*)ch),0x54);
    return distance>minValue?distance:minValue;
}

// @func 0x001718b0
U32 Unk_LocomotionCtrl::vf_90(void* p)
{
    auto ch=GetCharacter();
    Unk_LocoRequest req;
    memset(&req,0,sizeof(req));
    req.kind=2;
    req.count=at<I32>(p,0);
    memcpy(req.points,(U8*)p+16,0x400);
    req.goal=at<Unk_Vec4>(p,0x410);
    memcpy(req.extra,(U8*)p+0x420,9);
    memcpy(&req.distance,(U8*)p+0x434,8);   // distance, data[0]: one 8-byte copy [V 0x171931]
    for (int i=1;i<4;i++) req.data[i]=at<U32>(p,0x438+i*4);
    memcpy(req.end,(U8*)p+0x448,9);
    req.option=at<U8>(p,0x430);
    req.distance=locoDistance(ch,req.distance);
    return vf_248(&req);
}

// @func 0x001719c0
U32 Unk_LocomotionCtrl::vf_98(void* p)
{
    auto ch=GetCharacter();
    Unk_LocoRequest req;
    memset(&req,0,sizeof(req));
    req.kind=1;
    req.goal=at<Unk_Vec4>(p,0);
    memcpy(req.extra,(U8*)p+16,9);
    req.distance=locoDistance(ch,at<float>(p,0x20));
    return vf_248(&req);
}

// @func 0x00171a60
U32 Unk_LocomotionCtrl::CtrlVf80()
{
    if (!vf_130() && current()!=&g_157dc60) return 4;
    if (vf_138()) return 4;
    switch (at<I32>(this,0x84)) {
    case 0: return 16;
    case 1: return 32;
    case 2: return 64;
    default: return 8;
    }
}

// @func 0x00171ad0
bool sub_0171ad0(Locomotion* c) { return c->vf_130() || c->current()==&g_157dc60; }

// @func 0x00171b10
void Unk_LocomotionCtrl::vf_1b8(Unk_NavCharAnimNotify* p)
{
    auto obj=(NdGameObject*)GetCharacter();
    int slot=-1;
    for (int i=0;i<8;++i)
        if (sub_0874e60(&notify[i],obj,p)) {
            slot=i;
            break;
        }
    if (slot>=0) {
        notify[slot]=*p;
        return;
    }
    for (int i=7;i>0;--i) notify[i]=notify[i-1];
    notify[0]=*p;
}

// @func 0x001733e0
bool Unk_LocomotionCtrl::vf_a0() { return state() && state()->vf_60(); }

// @func 0x001737e0
void Unk_LocomotionCtrl::vf_260()
{
    auto req=&requests[0];
    switch (req->kind) {
    case 1: sub_0172c00(this,req); break;
    case 2:
        if (!sub_0173400(this,req)) sub_0171de0(this,req);
        break;
    }
    status=2;
    requests[2]=requests[1];
    requests[1]=requests[0];
    memset(req,0,sizeof(*req));
}

// @func 0x00173bf0
void Unk_LocomotionCtrl::vf_118(U32 index)
{
    auto& previous=at<U32>(this,0x78);
    if (at<bool>(this,0xa0) || previous==index) return;
    GetCharacter();
    previous=index;
}

// @func 0x00173d80
void* sub_0173d80(LocoOwner*,void* list,U32 key,U32* out)
{
    struct Entry { U32 id; void* value; };
    void* fallback=nullptr;
    const U32 count=at<U32>(list,8);
    const Entry* entries=at<const Entry*>(list,0);
    for (U32 i=0;i<count;++i) {
        const U32 id=entries[i].id;
        if (id==key) {
            void* value=entries[i].value;
            *out=key;
            return value;
        }
        if (!fallback) {
            fallback=entries[i].value;
            *out=id;
        }
    }
    return fallback;
}

// @func 0x00175720
bool sub_0175720(LocoOwner* c) { return at<I32>(c,0xa4)==2; }

// @func 0x001757b0
U32 Unk_LocomotionCtrl::vf_120() { return at<U32>(this,0x78); }

// @func 0x001757c0
void Unk_LocomotionCtrl::vf_f8(U32 mode)
{
    if (at<U32>(this,0x8c)!=mode) {
        at<U32>(this,0x8c)=mode;
        at<U32>(this,0x90)=3;
    }
}

// @func 0x001757e0
U32 Unk_LocomotionCtrl::vf_100() { return at<U32>(this,0x8c); }

// @func 0x001757f0
U32 Unk_LocomotionCtrl::vf_108() { return at<bool>(this,0x7c)?at<U32>(this,0x84):3; }

// @func 0x00175810
U32 Unk_LocomotionCtrl::vf_110()
{
    auto i=at<U32>(this,0x84);
    return i==3?0:ids[i];
}

// @func 0x00175830
bool Unk_LocomotionCtrl::vf_a8() { return state() && state()->vf_70(); }

// @func 0x00175850
bool Unk_LocomotionCtrl::vf_130() { return state() && state()->vf_78(); }

// @func 0x00175870
bool Unk_LocomotionCtrl::vf_138() { return current()==&g_157dc78 || current()==&g_157dc90; }

// @func 0x001758a0
bool Unk_LocomotionCtrl::vf_140() { return current()==&g_157dca8; }

// @func 0x001758c0
bool Unk_LocomotionCtrl::vf_150()
{
    return current()==&g_157dcc0 || current()==&g_157dcd8 || current()==&g_157dcf0;
}

// @func 0x00175900
bool Unk_LocomotionCtrl::vf_158() { return current()==&g_157dd08; }

// @func 0x00175920
bool sub_0175920(Locomotion* c)
{
    auto d=c->current();
    if (d==&g_157dd20) return true;
    if (d==&g_157dca8) return c->state()->vf_60();
    // Q14: Query the current state at each movement test.
    if (c->current()==&g_157dd08 || c->current()==&g_157dd38 ||
        c->current()==&g_157dd50 || c->current()==&g_157dd68)
        return !at<bool>(c,0x7c);
    return false;
}

// @func 0x00175990
void Unk_LocomotionCtrl::vf_e8(const Unk_Vec4& dir)
{
    if (GetCharacter()) {
        auto flat=_mm_blend_ps(_mm_setzero_ps(),dir.m,5);
        at<__m128>(this,0x1f0)=unit(flat,_mm_setr_ps(1,0,0,0));
    }
}

// @func 0x00175e50
bool sub_0175e50(Locomotion* c,void* path,void* request,bool flag,const Unk_Vec4* dir)
{
    return c->state() && c->state()->vf_68(path,request,flag,dir);
}
static I32 locoPointCount(void* path)
{
    RECON_ASSERT(at<U32>(path,0)<=64,"m_count >= 0 && m_count <= kMaxCount",
                 "../../shared/src\\gamelib/gameplay/nav/path-waypoints.h","GetWaypointCount",0x26);
    return at<I32>(path,0);
}

// @func 0x00176080
void Unk_LocomotionCtrl::vf_d8(const Unk_Vec4& point)
{
    if (status!=2) return;
    auto points=&at<Unk_PathWaypoints>(this,0x2a0);
    auto count=locoPointCount(points);
    if (count>=2 && count<=64u) points->sub_0897210(point);
}

// @func 0x00176100
void Unk_LocomotionCtrl::vf_e0()
{
    if (status==2 && at<bool>(this,0x9e)) at<bool>(this,0x9e)=false;
}

// @func 0x00176860
bool sub_0176860(LocoOwner* c,U32 id)
{
    auto entry=sub_09f99e0(anim(c->GetCharacter()),id);
    return entry && sub_09f2960(entry,0x76655cc5);
}

// @func 0x00177120
float sub_0177120(LocoOwner*,U32 id)
{
    if (!id) return 0;
    auto map=(Unk_DcMap*)LookupPointerOrDefault(0x649caad0,nullptr);
    auto value=map?(float*)sub_0bc4820(map,id):nullptr;
    return value?*value:0;
}
void Unk_LocomotionCtrl::resetMotion()
{
    at<U32>(this,0x80)=3;
    at<U32>(this,0x84)=3;
    at<bool>(this,0x7c)=false;
    at<bool>(this,0x7d)=false;
    at<U32>(this,0x8c)=3;
    at<U32>(this,0x90)=3;
    at<bool>(this,0x88)=false;
    at<bool>(this,0x89)=false;
    at<bool>(this,0x9b)=false;
    at<bool>(this,0x9a)=false;
    at<bool>(this,0x98)=false;
    at<bool>(this,0x9e)=false;
    at<U32>(this,0x120)=0;
    at<U32>(this,0x128)=0;
    at<U64>(this,0x12c)=0;   // one 8-byte store [V 0x17733e]
    action.Reset();
    at<U32>(this,0x14e0)=0;
    at<U32>(this,0x14e4)=0;
    at<U32>(this,0x2a0)=0;
    status=0;
    at<U32>(this,0x1508)=0;
    memset(requests,0,sizeof(requests));
    at<U32>(this,0x94)=3;
}

// @func 0x00177170
void Unk_LocomotionCtrl::CtrlVf20()
{
    resetMotion();
    if (current()!=&g_157dc48 && current()!=&g_157dd08) change(&g_157dd20);
}

// @func 0x001772c0
void Unk_LocomotionCtrl::CtrlVf28()
{
    resetMotion();
    if (state()) state()->vf_50();
    else change(&g_157dd08);
}



// @func 0x00179cd0
U32 Unk_LocomotionCtrl::vf_238(bool check)
{
    auto ch=GetCharacter();
    auto controllers=at<void*>(ch,0x610);
    auto active=slot<void*>(controllers,0x48);
    if (!active || !at<bool>(this,0x9f) || slot<U32>(active,0xa0)!=1 || !slot<bool>(ch,0x748)) return 0;
    bool force=false;
    if (auto info=slot<void*>(ch,0x850)) {
        auto controller=slot<void*>(controllers,0x18,at<U32>(info,8));
        if (controller && check) force=slot<bool>(controller,0xf0);
    }
    return slot<bool>(active,0x118) || force?1:2;
}

// @func 0x00179db0
bool Unk_LocomotionCtrl::vf_240(U32 mode)
{
    auto ch=GetCharacter();
    auto ac=ch?anim(ch):nullptr;
    auto layers=ac?at<Unk_AnimOverlays*>(ac,0x48):nullptr;
    if (!layers || !at<bool>(this,0x9f)) return false;
    Unk_LocoOverlays sets(ch);
    float weight=0;
    // Q14: the tests are written in the reverse of the compared order (2, 1, 0).
    if (mode==0) layers->sub_09ee180(sets.none,false);
    else if (mode==1) {
        layers->sub_09ee180(sets.up,false);
        weight=1;
    } else if (mode==2) layers->sub_09ee180(sets.down,false);
    auto controller=slot<void*>(at<void*>(ch,0x610),0x40);
    if (controller) slot<void>(controller,0x130,0.f,weight);
    return true;
}
static float directionAngle(const __m128& dir,__m128 forward);
// Z axis of a rotation quaternion (x, y, z, w), operation for operation as inlined: the squares
// come from one packed product (vmulps q,q) rather than from the splats.
static __m128 axisZq(__m128 q)
{
    __m128 x=UnkV_Splat0(q),y=UnkV_Splat1(q),z=UnkV_Splat2(q),w=UnkV_Splat3(q);
    __m128 qq=_mm_mul_ps(q,q);
    __m128 a=_mm_add_ps(_mm_mul_ps(x,z),_mm_mul_ps(w,y));
    __m128 c=_mm_sub_ps(_mm_mul_ps(y,z),_mm_mul_ps(w,x));
    __m128 b=_mm_sub_ps(_mm_setzero_ps(),_mm_add_ps(UnkV_Splat0(qq),UnkV_Splat1(qq)));
    __m128 fwd=_mm_unpackhi_ps(_mm_unpackhi_ps(a,b),c);
    return _mm_add_ps(_mm_add_ps(fwd,fwd),_mm_setr_ps(0,0,1,0));
}
static U32 motionSector(Unk_NavCharacter* ch,const Unk_Vec4& dir)
{
    // Same inline angle computation as sub_0177d00 (0x17a09c..0x17a1a5).
    float angle=directionAngle(dir.m,axisZq(at<__m128>(ch,0x120)));
    U32 sector=0;
    if (fabsf(angle)<=45) sector=0;
    else if (fabsf(angle)>135) sector=3;
    else if (angle< -45) sector=2;
    else if (angle>45) sector=1;
    return sector;
}
// Distances of a motion type: one per sector from +4, and a common addend at +0x14.
struct Unk_LocoSectorDistances {
    float m_00;
    float sector[4];
    float extra;
};
static float* motionDistances(void* type)
{
    return type?at<float*>(type,0x20):nullptr;
}

// @func 0x0017a060
bool Unk_LocomotionCtrl::vf_1e8(const Unk_Vec4* dir,I32 index)
{
    if (index>2) return true;
    auto type=types[U32(index)];
    if (!type) return true;
    auto ch=GetCharacter();
    if (!ch) return true;
    U32 sector=motionSector(ch,*dir);
    auto d=at<const Unk_LocoSectorDistances*>(type,0x20);
    float limit=d?d->sector[sector]+d->extra:0;
    // The length gets FLT_EPSILON added before the compare (constant 0x34000000 at 0x17a26f).
    return limit>=_mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(dir->m,dir->m)))+FLT_EPSILON;
}

// @func 0x0017a290
float sub_017a290(LocoOwner*,void* type,bool alt,U32 index)
{
    auto d=motionDistances(type);
    if (!d) return 0;
    // index is zero-extended and scaled in 64 bits (0x17a2a2..0x17a2ab), not added in 32 bits.
    const U64 i=index;
    return *(!alt?&d[1+i]:&d[6+i])+d[5];
}

// @func 0x0017a2c0
bool sub_017a2c0(LocoOwner* c)
{
    if (!at<bool>(c,0x9f)) return true;
    auto ch=c->GetCharacter();
    auto ac=ch?anim(ch):nullptr;
    if (!ac) return true;
    auto layers=at<Unk_AnimOverlays*>(ac,0x48);
    auto layer=sub_09fade0(ac);
    if (!layers) return true;
    if (layer) {
        auto mask=at<U64>(layer,0x4d0);
        auto available=~mask&(mask+1);
        const U64 count=at<U32>(layer,0x4d8);
        U64 free=63-_lzcnt_u64(available);
        if (!available) free=~U64(0);
        if (free>=count) return true;
    }
    Unk_LocoOverlays sets(ch);
    U32 mode=((Locomotion*)c)->vf_238(true);
    // Q14: the tests are written in the reverse of the compared order (2, 1, 0).
    if (mode==0) return layers->IsOverlaySet(sets.none);
    if (mode==1) return layers->IsOverlaySet(sets.up);
    if (mode==2) return layers->IsOverlaySet(sets.down);
    return true;
}
bool sub_0108c00(Unk_NavMesh*);

// @func 0x0017a410
U32 sub_017a410(LocoOwner* c)
{
    auto ch=c->GetCharacter();
    auto handle=(Unk_NavMeshHandle*)c->GetNavControl();
    auto type=at<void*>(ch,0x9a8);
    auto mesh=sub_08990d0(handle);
    return type && sub_0108c00(mesh)?2:at<U32>(c,0x78);
}

// @func 0x0017a460
void Unk_LocomotionCtrl::vf_220(U32 id)
{
    auto ch=GetCharacter();
    at<bool>(this,0xa0)=true;
    sub_086a250(ch,id,~0u);
    at<bool>(this,0xa0)=false;
}

// @func 0x0017a530
bool sub_017a530(Locomotion* c)
{
    auto ch=c->GetCharacter();
    auto ac=ch?anim(ch):nullptr;
    auto layers=ac?at<Unk_AnimOverlays*>(ac,0x48):nullptr;
    if (layers && at<I32>(c,0x80)==at<I32>(c,0x8c) && at<I32>(c,0x80)==at<I32>(c,0x84) && at<I32>(c,0x84)<=2) {
        auto type=c->types[at<U32>(c,0x80)];
        if (type && !layers->IsOverlaySet(at<U32>(type,0x18))) return false;
    }
    return true;
}

// @func 0x0017ae50
bool Unk_LocomotionCtrl::vf_1f8(U32 key,U32 value)
{
    return npcMpAdd(performance,(NdGameObject*)GetCharacter(),key,value);
}

// @func 0x0017ae90
bool Unk_LocomotionCtrl::vf_200(U32 key)
{
    return npcMpRemove(performance,(NdGameObject*)GetCharacter(),key);
}

// @func 0x0017aec0
bool Unk_LocomotionCtrl::vf_208(U32 key)
{
    return npcMpDisable(performance,(NdGameObject*)GetCharacter(),key);
}

// @func 0x0017b1b0
void sub_017b1b0(LocoOwner* c)
{
    auto ch=c->GetCharacter();
    auto& value=at<float>(sub_09f9630(anim(ch)),0xf8);
    value=sub_0107390(ch,value,1,.5f);
}

// @func 0x0017b200
void sub_017b200(LocoOwner*) {}

static void* childMoveSet(void* node,U32 index)
{
    auto list=at<void*>(node,8);
    RECON_ASSERT(index<at<U32>(list,8),"i < m_count && \"out of range\"",
        "c:/build/discbot02/code/t1ps4final-1.11/t1ps4/ps4/final/dch/shared/src\\ndlib/script/h/dc-builtins.h","at",0x3d);
    return at<void**>(list,0)[index];
}

// @func 0x0017b210
void* PickMoveSetToRefreshDistInfo(void* node)
{
    if (!node) return nullptr;
    switch (at<U32>(node,0)) {
    case 0xabb79147:
        for (U32 i=0;i<at<U32>(node,16);i++)
            if (auto result=PickMoveSetToRefreshDistInfo(childMoveSet(node,i))) return result;
        break;
    case 0xb173a6c8:
        // Q14: Test for a zero info byte before selecting the node.
        if (auto info=at<U8*>(node,0x20)) return *info == 0 ? node : nullptr;
        break;
    default:
        RECON_ASSERTF(false,"false",LOCO_FILE,"PickMoveSetToRefreshDistInfo",0xefa,
                      "Unknown npc-move-set-container type '%s'","");
    }
    return nullptr;
}

// @func 0x0017b360
void* sub_017b360(void* list)
{
    struct Entry { U32 id; void* set; };
    for (U32 i=0;i<at<U32>(list,8);i++)
        if (auto node=PickMoveSetToRefreshDistInfo(at<Entry*>(list,0)[i].set)) return node;
    return nullptr;
}

// @func 0x0017e770
bool Unk_LocomotionCtrl::CtrlVf60() const
{
    auto s=state();
    if (!s) return true;
    auto d=s->desc;
    // Q14: the tests are written in the reverse of the compared order (dd20 first, dd50 last).
    if (d==&g_157dd38 || d==&g_157dd50 || d==&g_157dd68 || d==&g_157dc60 ||
        d==&g_157dd08 || d==&g_157dd80 || d==&g_157dd20) return false;
    return d!=&g_157dca8 || !s->vf_60();
}

// @func 0x0017e7e0
bool Unk_LocomotionCtrl::vf_210()
{
    auto s=state();
    if (!s) return false;
    auto d=s->desc;
    if (d==&g_157dd20) return requests[0].kind==2 || requests[1].kind==2;
    return d==&g_157dc78 || d==&g_157dc90;
}

// @func 0x0017e830
bool Unk_LocomotionCtrl::vf_b0() { return status==3; }

// @func 0x0017e840
bool Unk_LocomotionCtrl::vf_b8() { return status==4; }

// @func 0x0017ffd0
float sub_017ffd0(LocoOwner*,void* type)
{
    auto d=motionDistances(type);
    return d?d[5]:0;
}

// @func 0x0017fff0
Unk_Vec4 Unk_LocomotionCtrl::vf_228()
{
    return Unk_Vec4(sub_0171ad0(this)?at<__m128>(this,0x1510):_mm_setzero_ps());
}

// @func 0x00180040
void Unk_LocomotionCtrl::vf_230(U32 value)
{
    if (at<U32>(this,0x94)!=value)
        at<U32>(this,0x94)=value;
    vf_f8(value);   // called whether or not the value changed [V 0x18004e]
}

// @func 0x00180060
void Unk_LocomotionCtrl::vf_170() {}

// @func 0x00180070
bool Unk_LocomotionCtrl::vf_178() { return current()==&g_157ddb0; }

// @func 0x00180370
bool Unk_LocomotionCtrl::vf_148() { return at<I32>(this,0xa8)==2; }

// @func 0x00182080
float Unk_LocomotionCtrl::vf_190(Unk_AnimStateInstance* inst)
{
    if (!inst || !(at<U8>(inst,0xfc)&16)) return 1;
    return *(const float*)(sub_09e2d30(inst)+0x54);
}

// @func 0x00182320
void Unk_LocomotionCtrl::vf_f0(U32 id,float value)
{
    at<U32>(this,0x12c)=id;
    at<float>(this,0x130)=value;
}

// @func 0x00182330
void Unk_LocomotionCtrl::Relocate(I64 delta,uintptr_t lo,uintptr_t hi)
{
    LocoOwner::Relocate(delta,lo,hi);
    npcMpRelocate(performance,delta,lo,hi);
    if (binding && binding>=lo && binding<hi) binding+=delta;
    fsm.sub_0c028a0(delta,(void*)lo,(void*)hi);
}

// @func 0x00182d40
float Unk_LocomotionCtrl::vf_1c0()
{
    if (current()!=&g_157dd80 && current()!=&g_157dc30) return 1;
    I32 count=locoPointCount((U8*)this+0x2a0);
    bool moving=at<U32>(this,0xe0)==1 || at<U32>(this,0xc0)==1;
    if (count!=2 || !moving) return 1;
    auto front=axisZq(at<__m128>(GetCharacter(),0x120));
    auto delta=at<__m128>(this,0x2c0)-at<__m128>(this,0x2b0);
    // Q14: swapped-pair horizontal sums (vaddps operand order of the original).
    auto sq=UnkV_Dot3P(delta,delta);
    float d=UnkV_Dot3P(UnkV_NormalizeOr(delta,sq,front),front)[0];
    float angle=acosf(d<=1?(d>-1?d:-1):1);
    // The length reuses the reciprocal square root of the normalisation and is taken after acosf.
    float len=_mm_cvtss_f32(UnkV_SafeSqrt(sq));
    float value=(angle/(len>FLT_MIN?len:FLT_MIN)-3.5f)/1.5f;
    float clamped=value>0?value:0;
    float t=clamped<1?clamped:1;
    // Q14: 1-t is taken into a local so the final add keeps the original's operand order.
    float r=1-t;
    return t*.5f+r;
}

// @func 0x00182f80
float Unk_LocomotionCtrl::vf_1a0(void* v,I32 i)
{
    if (i>2) return -1;
    auto type=types[U32(i)];
    if (!type) return -1;
    auto ch=GetCharacter();
    if (!ch) return -1;
    auto sector=motionSector(ch,at<Unk_Vec4>(v,0));
    auto d=at<const Unk_LocoSectorDistances*>(type,0x20);
    return d?d->sector[sector]:0;
}

// @func 0x00183150
float sub_0183150(LocoOwner*,void* type,bool alt,U32 index)
{
    auto d=motionDistances(type);
    if (!d) return 0;
    // index is zero-extended and scaled in 64 bits (0x183162..0x18316b).
    const U64 i=index;
    return *(!alt?&d[1+i]:&d[6+i]);
}

// @func 0x00183180
float Unk_LocomotionCtrl::vf_1a8(void* v,I32 i)
{
    if (i>2) return -1;
    auto type=types[U32(i)];
    if (!type) return -1;
    auto ch=GetCharacter();
    if (!ch) return -1;
    auto sector=motionSector(ch,at<Unk_Vec4>(v,0));
    auto d=at<const Unk_LocoSectorDistances*>(type,0x20);
    return d?d->sector[sector]+d->extra:0;
}

// @func 0x00183350
float Unk_LocomotionCtrl::vf_1c8(U32 mt,bool alt)
{
    auto type=types[mt];
    if (!type) return 0;
    auto d=at<const float*>(type,0x20);
    float result=0;
    for (U32 i=0;i<4;i++) {
        float test=0;
        if (alt) {
            if (d) test=d[5]+d[6+i];
        } else if (d) test=d[5]+d[1+i];
        result=test>result?test:result;
    }
    return result;
}

// @func 0x001833e0
float Unk_LocomotionCtrl::vf_1d0() { return at<float>(this,0x110)-at<float>(this,0x114); }

// @func 0x00183400
float Unk_LocomotionCtrl::vf_1d8() { return at<float>(this,0x110); }

// @func 0x00183410
float Unk_LocomotionCtrl::vf_1e0()
{
    auto f=at<float>(this,0x11c);
    return f<0?FLT_MAX:f;
}

// @func 0x00183440
bool Unk_LocomotionCtrl::vf_168(void* p) { return at<U32>(p,0x10)==at<U32>(this,0xe0); }

// @func 0x00183450
U32 Unk_LocomotionCtrl::vf_160() { return at<U32>(this,0xe0); }

// @func 0x00183460
U64 sub_0183460(LocoOwner*,U32 id)
{
    auto map=(Unk_DcMap*)LookupPointerOrDefault(0x5551c9e4,nullptr);
    if (map) return sub_0bc4820(map,id);
    return 0;
}

// @func 0x00183930
bool Unk_LocomotionCtrl::vf_c0(U32 mt) { return types[mt]!=nullptr; }

// @func 0x00183940
bool Unk_LocomotionCtrl::CanStrafe(I32 mt)
{
    RECON_ASSERT(mt<3,"mt < kMotionTypeMax",LOCO_FILE,"CanStrafe",0x1a11);
    auto type=types[U32(mt)];
    return type && at<U8>(type,0x1c);
}

// @func 0x00183da0
void Unk_LocomotionCtrl::CtrlVf58() {}

// @func 0x00183db0
void sub_0183db0(LocoOwner*) {}

// @func 0x00183dc0
void sub_0183dc0(LocoOwner*) {}

// @func 0x00189ae0
bool sub_0189ae0(Unk_LocoBase* s)
{
    auto layer=(Unk_AnimStateLayer*)sub_09fade0(anim(s->owner->GetCharacter()));
    auto id=sub_09cd890(layer);
    bool r=false;
    switch (id) {
    case 0x85510166: case 0xa2a8fae2: case 0xdd679d05: case 0xc07520cf: r=true; break;
    }
    return r;
}

// @func 0x00189b40
bool sub_0189b40(Unk_LocoBase* s)
{
    auto layer=(Unk_AnimStateLayer*)sub_09fade0(anim(s->owner->GetCharacter()));
    auto id=sub_09cd890(layer);
    bool r=false;
    switch (id) {
    case 0xcc4fba57: case 0x5d2424dc: case 0x1f824c34: case 0x8b3c0a12: case 0xb2e7b0b5: r=true; break;
    }
    return r;
}

// @func 0x0018a3e0
void ForEachMoveSet(void* node,void (*callback)(void*,void*),void* context)
{
    if (!node) return;
    switch (at<U32>(node,0)) {
    case 0xabb79147:
        for (U32 i=0;i<at<U32>(node,16);i++) ForEachMoveSet(childMoveSet(node,i),callback,context);
        break;
    case 0xb173a6c8:
        callback(node,context);
        break;
    default:
        RECON_ASSERTF(false,"false",LOCO_FILE,"ForEachMoveSet",0x242a,
                      "Unknown npc-move-set-container type '%s'","");
    }
}

// @func 0x0018a520
void sub_018a520(LocoOwner*) {}

// @func 0x0018a5d0
bool Unk_LocomotionCtrl::vf_1f0() { return current()==&g_157ddc8; }

// @func 0x001772a0
bool sub_01772a0(LocoOwner* c)
{
    return machine(c).SetupNextState(&g_157dd20,nullptr,0);
}

// @func 0x001773e0
bool sub_01773e0(LocoOwner* c)
{
    return machine(c).SetupNextState(&g_157dd08,nullptr,0);
}

// @func 0x001782d0
bool sub_01782d0(LocoOwner* c)
{
    return machine(c).SetupNextState(&g_157dd80,nullptr,0);
}

// @func 0x00178600
bool sub_0178600(LocoOwner* c)
{
    return machine(c).SetupNextState(&g_157dcd8,nullptr,0);
}

// @func 0x00178620
bool sub_0178620(LocoOwner* c)
{
    return machine(c).SetupNextState(&g_157dcc0,nullptr,0);
}

// @func 0x00179940
bool sub_0179940(LocoOwner* c)
{
    return machine(c).SetupNextState(&g_157dd98,nullptr,0);
}

// @func 0x00179960
bool sub_0179960(LocoOwner* c)
{
    return machine(c).SetupNextState(&g_157dc30,nullptr,0);
}

// @func 0x00179980
bool sub_0179980(LocoOwner* c,const void* arg)
{
    return machine(c).SetupNextState(&g_157dc90,arg,0xe0);
}

// @func 0x001799a0
bool sub_01799a0(LocoOwner* c)
{
    return machine(c).SetupNextState(&g_157dc78,nullptr,0);
}

// @func 0x00179cb0
bool sub_0179cb0(LocoOwner* c,const void* arg)
{
    return machine(c).SetupNextState(&g_157dd38,arg,4);
}

// @func 0x0017a040
bool sub_017a040(LocoOwner* c,const void* arg)
{
    return machine(c).SetupNextState(&g_157dd50,arg,4);
}

// @func 0x0017e750
bool sub_017e750(LocoOwner* c)
{
    return machine(c).SetupNextState(&g_157dc60,nullptr,0);
}

// @func 0x001850f0
bool sub_01850f0(LocoOwner* c,const void* arg)
{
    return machine(c).SetupNextState(&g_157ddc8,arg,0x140);
}

// @func 0x00185d40
bool sub_0185d40(LocoOwner* c)
{
    return machine(c).SetupNextState(&g_157dca8,nullptr,0);
}

// @func 0x001879f0
bool sub_01879f0(LocoOwner* c)
{
    return machine(c).SetupNextState(&g_157dcf0,nullptr,0);
}

// @func 0x001896a0
bool sub_01896a0(LocoOwner* c)
{
    return machine(c).SetupNextState(&g_157ddb0,nullptr,0);
}

// @func 0x00189ac0
bool sub_0189ac0(LocoOwner* c,const void* arg)
{
    return machine(c).SetupNextState(&g_157dd68,arg,0x18);
}

// @func 0x0018a3c0
bool sub_018a3c0(LocoOwner* c)
{
    return machine(c).SetupNextState(&g_157dc48,nullptr,0);
}

bool sub_0874cd0(Unk_NavCharAnimNotify*,NdGameObject*);
void sub_0172ea0(LocoOwner*,void*,bool,I32);
struct Unk_LocoMode { bool active,strafe; U16 pad; U32 requested,selected; };
Unk_LocoMode sub_0178640(LocoOwner*,const Unk_LocoMode*,const Unk_LocoMode*,bool);
extern float g_151a130;

static float locoLength(__m128 v)
{
    return _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(v,v)));
}
// Q14: the same length with the swapped-pair add order, for callers whose final vaddps has its
// operands commuted.
static float locoLengthP(__m128 v)
{
    return _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3P(v,v)));
}
static float locoTurnRate(Unk_NavCharacter* ch)
{
    float configured=at<float>(g_15761d0,0x260);
    return configured>0?configured:at<float>(sub_086a4d0((Character*)ch),0xac);
}

// Body of vf_218; the original inlines it again in sub_0173400 (0x173515..0x1737c0).
static inline bool locoPointReachable(Unk_LocomotionCtrl* self,const void* point)
{
    auto ch=self->GetCharacter();
    if (!ch) return false;
    float rate=locoTurnRate(ch);
    if (rate<=0) return false;
    auto pos=at<__m128>(ch,0x110);
    auto velocity=slot<Unk_Vec4>(ch,0x660);
    auto front=at<__m128>(self,0x1510);
    auto side=_mm_setr_ps(_mm_cvtss_f32(UnkV_Splat2(front)),0,-_mm_cvtss_f32(front),0);
    side=unit(side,axisX(at<__m128>(ch,0x120)));
    float radius=360/rate*locoLength(velocity.m)/6.283185307f+.25f;
    auto d=side*_mm_set1_ps(radius);
    auto target=*(const __m128*)point;
    return radius>=locoLength(target-(pos+d)) || radius>=locoLength(target-(pos-d));
}

// @func 0x00180090
bool Unk_LocomotionCtrl::vf_218(void* point) { return locoPointReachable(this,point); }

// @func 0x001820b0
Unk_Vec4 sub_01820b0(float* velocity,Unk_NavCharacter* ch,const Unk_Vec4* from,
                            const Unk_Vec4* to,float dt)
{
    if (!ch || dt<=0) return *from;
    auto yaw=[](__m128 v) {
        return atan2f(_mm_cvtss_f32(v),_mm_cvtss_f32(UnkV_Splat2(v)))*57.29578f;
    };
    float rate=locoTurnRate(ch);
    float reciprocal=1/dt;
    float angle=yaw(from->m);
    float diff=wrap(yaw(to->m)-angle);
    auto clamp=[](float x,float a,float b) { return x>b?b:x<a?a:x; };
    float desired=clamp(diff*reciprocal,-rate,rate);
    float speed=*velocity+(desired-*velocity)*clamp(g_151a130*dt,0,1);
    float step=clamp(speed*dt,-fabsf(diff),fabsf(diff));
    float result=wrap(angle+step)*.01745329252f;
    *velocity=step*reciprocal;
    return Unk_Vec4(_mm_setr_ps(sinf(result),0,cosf(result),0));
}

static void scaleStep(Locomotion* c,Unk_AnimStateInstance* inst)
{
    slot<Unk_Vec4>(c->GetCharacter(),0x890);
    float s=(at<float>(c,0x200)-1)+1;
    Unk_Mat44 m;
    m.row[0].m=_mm_setr_ps(s,0,0,0);
    m.row[1].m=_mm_setr_ps(0,1,0,0);
    m.row[2].m=_mm_setr_ps(0,0,s,0);
    m.row[3].m=_mm_setr_ps(0,0,0,1);
    inst->GetSnapshot()->sub_09d0110(m);
}

// @func 0x00187700
void Unk_LocoStartingAStep::vf_38()
{
    auto c=(Locomotion*)owner;
    auto ch=c->GetCharacter();
    auto ac=anim(ch);
    auto layer=sub_09fad80(ac);
    auto data=sub_09f9630(ac);
    auto& action=c->action;
    action.Update(ac);
    if (action.sub_09c8910()) {
        if (auto inst=action.GetTransitionDestInstance(ac)) {
            float speed=at<float>(data,0xf8);
            float phase=inst->sub_09e2e50();
            float left=(1-phase)*inst->sub_09b6c90()/speed;
            auto preset=(Unk_AnimActionBlend*)sub_0183460(c,inst->sub_09b6a20());
            Unk_AnimActionBlend blend={phase,left,3};
            if (preset) {
                blend=*preset;
                if (blend.m_00<phase) blend.m_00=phase;
                if (blend.m_00>1) blend.m_00=1;
                if (left<blend.m_04) blend.m_04=left;
            }
            action.sub_09c9210(&blend);
            at<bool>(c,0x1d2)=true;
            scaleStep(c,inst);
        }
    }
    if (action.m_1c==1) return;
    sub_09ce110(layer,255);
    action.sub_09c9120();
    auto& count=at<float>(c,0x204);
    if (count<.5f) {
        action.Request(ac,0x41c84248,1,&at<BoundFrame>(ch,0xd0),-1);
        change(&g_157dcf0);
    } else {
        count-=1;
        action.Request(ac,0xed2325dd,0,nullptr,-1);
        change(&g_157dcc0);
    }
}

// @func 0x00187a50
void Unk_LocoStepping::vf_38()
{
    auto c=(Locomotion*)owner;
    auto ac=anim(c->GetCharacter());
    auto& action=c->action;
    action.Update(ac);
    if (action.sub_09c8910())
        if (auto inst=action.GetTransitionDestInstance(ac)) scaleStep(c,inst);
    if (action.m_1c==1) return;
    auto& count=at<float>(c,0x204);
    if (count<.5f) {
        action.Request(ac,0x41c84248,1,nullptr,-1);
        change(&g_157dcf0);
    } else {
        count-=1;
        action.Request(ac,0xed2325dd,0,nullptr,-1);
    }
}

// @func 0x00189140
void Unk_LocoMoveToMove::OnEnter()
{
    auto arg=stateArg<U8[0x140]>(owner);
    auto ch=owner->GetCharacter();
    auto data=sub_09f9630(anim(ch));
    sub_0107320((Process*)ch,at<U32>(arg,4),0,0,false);
    at<float>(data,0xf8)=at<float>(arg,0x130);
    bool finish=!(at<U8>(at<void*>(arg,0x138),0x20)&1);
    action.sub_09c80f0(anim(ch),0xcb7bc958,0,&at<BoundFrame>(arg,0x70),false,false,.4f,.1f,finish,2,0);
    auto& blend=at<Unk_AnimActionBlend>(arg,0x60);
    if (blend.m_00>=0) action.sub_09c9150(&blend,at<BoundFrame>(arg,0xd0),true);
    Unk_BoxedValue ret,p0={at<U32>(arg,4),0,3},p1={},p2={},p3={};
    sub_0a71ca0(&ret,nullptr,0,0x7b16eafd,ch?at<Unk_ProcessHandleRec*>(ch,0x78):nullptr,
                 ch?at<U32>(ch,0x8c):0,&p0,&p1,&p2,&p3);
}

// @func 0x001893c0
void Unk_LocoMoveToMove::vf_30()
{
    auto ch=owner->GetCharacter();
    auto& value=at<float>(sub_09f9630(anim(ch)),0xf8);
    value=sub_0107390(ch,value,1,.5f);
    auto v=slot<Unk_Vec4>(ch,0x660);
    auto dir=unit(_mm_blend_ps(_mm_setzero_ps(),v.m,5),at<__m128>(owner,0x1e0));
    at<float>(owner,0x1508)=0;
    at<__m128>(owner,0x1510)=unit(dir,_mm_setr_ps(1,0,0,0));
    auto& target=at<BoundFrame>(this,0x50);
    BoundFrame ref(target),ground;
    if (slot<bool>(ch,0x2f0,&ground)) {
        auto pos=ref.GetLocatorWs().m_pos;
        pos.m=_mm_blend_ps(pos.m,ground.GetLocatorWs().m_pos.m,2);
        ref.sub_0a7c000(pos);
        target=ref;
    }
}

// @func 0x001898e0
Unk_NavCharAnimNotify sub_01898e0(Unk_LocoBase* s)
{
    auto ch=(NdGameObject*)s->owner->GetCharacter();
    auto& list=((Locomotion*)s->owner)->notify;
    for (int i=0;i<8;i++) {
        if (!sub_0874cd0(list+i,ch)) continue;
        auto found=list[i];
        for (int j=i;j<7;j++) list[j]=list[j+1];
        list[7]=Unk_NavCharAnimNotify();
        return found;
    }
    return Unk_NavCharAnimNotify();
}

// @func 0x001896d0
void sub_01896d0(Unk_LocoBase* s)
{
    auto c=(Locomotion*)s->owner;
    auto ch=c->GetCharacter();
    sub_09fade0(anim(ch));
    auto args=sub_01898e0(s);
    auto index=sub_08682a0(ch);
    auto next=sub_017a410(c);
    if (index!=next) {
        at<bool>(c,0xa0)=true;
        sub_086a250(ch,next,~0u);
        at<bool>(c,0xa0)=false;
    }
    if (at<bool>(c,0x9d)) {
        sub_0172ea0(c,(U8*)c+0xb0,false,3);
        at<bool>(c,0x9d)=false;
    }
    if (sub_0874cd0(&args,(NdGameObject*)ch)) sub_0189ac0(c,&args);
    else if (sub_0189ae0(s)) {
        at<bool>(c,0x7c)=true;
        auto count=locoPointCount((U8*)c+0x2a0);
        if (count>=2 && count<=64u) machine(c).SetupNextState(&g_157dd80,nullptr,0);
        else machine(c).SetupNextState(&g_157dc60,nullptr,0);
    } else {
        sub_0189b40(s);
        machine(c).SetupNextState(&g_157dd20,nullptr,0);
    }
}

// @func 0x00189c30
void Unk_LocoHandoff::OnEnter()
{
    auto ch=(NdGameObject*)owner->GetCharacter();
    auto o=owner;
    auto args=stateArg<Unk_NavCharAnimNotify>(o);
    RECON_ASSERT(sub_0874cd0(args,ch),"handoffDesc.IsValid(pNavChar)",LOCO_FILE,"OnEnter",0x2369);
    if (!sub_0874cd0(args,ch)) machine(o).SetupNextState(&g_157dd20,nullptr,0);
}

// @func 0x00189d60
void Unk_LocoHandoff::vf_30()
{
    auto ch=owner->GetCharacter();
    auto ac=ch?anim(ch):nullptr;
    auto layer=ac?sub_09fad80(ac):nullptr;
    auto inst=layer?sub_09fbd50(layer):nullptr;
    if (!inst) return change(&g_157dd20);
    auto args=stateArg<Unk_NavCharAnimNotify>(owner);
    if (inst->sub_09e2e50()>=args->field_04 && args->field_04>=0) {
        auto character=owner->GetCharacter();
        auto& rate=at<float>(owner,0x1508);
        auto& dir=at<Unk_Vec4>(owner,0x1510);
        auto& goal=at<Unk_Vec4>(owner,0x1e0);
        float dt=at<float>(at<void*>(character,0xb0),0x18);
        auto next=sub_01820b0(&rate,character,&dir,&goal,dt);
        dir.m=unit(_mm_blend_ps(_mm_setzero_ps(),next.m,5),goal.m);
        auto mask=_mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
        if (_mm_movemask_ps(_mm_cmpeq_ps(_mm_and_ps(dir.m,mask),mask))&7) {
            rate=0;
            dir=goal;
        }
        dir.m=unit(dir.m,_mm_setr_ps(1,0,0,0));
    }
    if (!sub_0874cd0(args,(NdGameObject*)ch)) return change(&g_157dd20);
    if (vf_88(inst)) {
        auto mode=args->m_mode;
        Unk_LocoMode start={mode!=3,false,0,mode,mode};
        at<Unk_LocoMode>(owner,0x7c)=sub_0178640(owner,&start,&at<Unk_LocoMode>(owner,0x88),true);
    }
}

static float directionAngle(const __m128& dir,__m128 forward)
{
    // side = cross(up, forward), evaluated as the full SIMD cross product (0x177e58..0x177e72),
    // so zero components keep the sign the products give them. It is computed before the angle.
    __m128 side=Unk_Interaction::cross(Unk_Interaction::up(),forward);
    // Q14: swapped-pair horizontal sums (vaddps operand order of the original).
    float cosine=UnkV_Dot3P(dir,forward)[0];
    // vmaxss with -1, then vcmpnless against 1: a NaN cosine clamps to 1 (0x177dd8..0x177ded).
    float degrees=acosf(cosine<=1?(cosine>-1?cosine:-1):1)*57.29578f;
    // The side test is the sign bit of the splatted dot product (vmovmskps at 0x177e22), so a
    // dot of -0.0 also negates.
    __m128 d=UnkV_HSum3P(_mm_mul_ps(side,dir));
    return _mm_movemask_ps(_mm_shuffle_ps(d,d,0))?-degrees:degrees;
}
static U32 currentLayerState(Unk_NavCharacter* ch)
{
    auto ac=ch?anim(ch):nullptr;
    auto layer=ac?(Unk_AnimStateLayer*)sub_09fade0(ac):nullptr;
    return layer?sub_09cd890(layer):0;
}

// @func 0x00177740
bool sub_0177740(Unk_NavCharacter* ch)
{
    switch (currentLayerState(ch)) {
    case 0x85510166: case 0xa2a8fae2: case 0xc07520cf:
    case 0xe07dccd: case 0x1a571a93: case 0x379b613e:
    case 0xcee86081: case 0xdd679d05: case 0xfc91817a:
    case 0x3daee117: case 0x65987d74: case 0x788ac0be: return true;
    default: return false;
    }
}

// @func 0x00177800
bool sub_0177800(Unk_NavCharacter* ch)
{
    switch (currentLayerState(ch)) {
    case 0x15a735ce: case 0x2d3d9d53: case 0x40f01a71:
    case 0xa2a8fae2: case 0xc07520cf: case 0xecd43471:
    case 0xacaa310: case 0xdd679d05: case 0xdeadd58a: return true;
    default: return false;
    }
}
static __m128 waypoint(Locomotion* c,int i) { return at<__m128>(c,0x2b0+i*16); }
// Q14: a U32 waypoint index (zero-extended, scaled as a 64-bit offset) for callers that index
// with an unsigned count.
static __m128 waypointU(Locomotion* c,U32 i) { return *(const __m128*)((U8*)c+(U64)i*16+0x2b0); }
// Q14: unit() with the swapped-pair add order in its length sum.
static __m128 unitP(__m128 a,__m128 b) { return UnkV_NormalizeOr(a,UnkV_Dot3P(a,a),b); }
// Q14: dot() with the swapped-pair add order.
static float dotP(__m128 a,__m128 b) { return _mm_cvtss_f32(UnkV_Dot3P(a,b)); }

// @func 0x00177400
Unk_Vec4 sub_0177400(Locomotion* c)
{
    auto ch=c->GetCharacter();
    bool moving=sub_0171ad0(c) || sub_0177740(ch);
    bool starting=!at<bool>(c,0x99) && c->requests[0].kind==2;
    bool strafe=c->vf_148();
    bool close=false;
    if (!(at<U8>(c,0xe8)&1) && at<bool>(c,0x9e)) {
        auto n=locoPointCount((U8*)c+0x2a0);
        if (n>=2 && n<=64) {
            auto delta=waypoint(c,n-1)-at<__m128>(ch,0x110);
            float threshold=at<float>(sub_086a4d0((Character*)ch),0x30);
            close=threshold*threshold>dot(delta,delta);
            if ((!moving || strafe) && close) return Unk_Vec4(axisZ(at<__m128>(c,0xd0)));
        }
    }
    if (moving || starting) {
        if (!strafe) return at<Unk_Vec4>(c,0x1510);
        if (close) return Unk_Vec4(axisZ(at<__m128>(c,0xd0)));
    }
    return at<Unk_Vec4>(c,0x1f0);
}

// @func 0x00173b40
Unk_Vec4 sub_0173b40(Locomotion* c)
{
    auto parent=at<BoundFrame>(c->GetCharacter(),0xd0).GetParentSpace();
    auto direction=sub_0177400(c);
    return Unk_Vec4(UnkQ_Rotate(parent->m_rot.m,direction.m));
}

// @func 0x001739d0
bool sub_01739d0(Locomotion* c)
{
    auto rotation=at<BoundFrame>(c->GetCharacter(),0xd0).GetLocatorWs().m_rot;
    auto forward=axisZ(rotation.m);
    auto d=dot(sub_0173b40(c).m,forward);
    return acosf(d>1?1:d< -1?-1:d)*57.29578f<=5;
}

// @func 0x00173c20
void* PickMoveSetFromContainer(LocoOwner*,void* data,void* node)
{
    while (node) {
        auto type=at<U32>(node,0);
        if (type==0xb173a6c8) return LookupPointerOrDefault(at<U32>(node,0x18),nullptr)?node:nullptr;
        if (type!=0xabb79147) {
            RECON_ASSERTF(false,"false",LOCO_FILE,"PickMoveSetFromContainer",0x5dd,
                          "Unknown npc-move-set-container type '%s'","");
            return nullptr;
        }
        if (at<I32>(node,16)<=0) return nullptr;
        U32 value=at<U8>(node,20)?at<U32>(data,0xa8):sub_0c6f800();
        node=childMoveSet(node,value%at<U32>(node,16));
    }
    return nullptr;
}

// @func 0x00175590
bool sub_0175590(Locomotion* c,I32 mt)
{
    c->GetCharacter();
    // Both operands of each test are evaluated (and, 0x1755c3, 0x1755dd).
    bool allowed=c->CanStrafe(mt) & !g_15207a0[0x1f];
    bool active=c->vf_148();
    bool done=(allowed & (at<U32>(c,0xa4)==2))==active;
    if (!done) {
        if (allowed) at<U32>(c,0xa8)=at<U32>(c,0xa4)==2?2:0;
        else at<U32>(c,0xa8)=0;
    }
    return done;
}

// @func 0x00175730
bool ApplyMoveSet(LocoOwner* c,void* set)
{
    RECON_ASSERT(set,"pMoveSet",LOCO_FILE,"ApplyMoveSet",0x677);
    auto ch=c->GetCharacter();
    auto ac=ch?anim(ch):nullptr;
    auto layers=ac?at<Unk_AnimOverlays*>(ac,0x48):nullptr;
    return layers->sub_09ee180(at<U32>(set,0x18),false);
}

// @func 0x00175610
U32 SetMoveModeOverlay(Locomotion* c,I32 mt)
{
    RECON_ASSERT(mt<3,"mt < kMotionTypeMax",LOCO_FILE,"SetMoveModeOverlay",0x9b1);
    auto& set=c->types[U32(mt)];
    RECON_ASSERT(set,"m_pCurMoveSets[mt]",LOCO_FILE,"SetMoveModeOverlay",0x9b2);
    ApplyMoveSet(c,set);
    return at<U32>(set,0x18);
}

static float horizontalLength(__m128 v)
{
    auto sq=v*v;
    return _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Splat0(sq)+UnkV_Splat2(sq)));
}

// @func 0x00175e70
bool sub_0175e70(LocoOwner* owner,void* path,void* request,bool flag,const Unk_Vec4* dir)
{
    auto c=(Locomotion*)owner;
    if (dotP(dir->m,at<__m128>(c,0x14d0))<.9f || at<bool>(c,0x9e)!=flag) return true;
    U32 n=locoPointCount(path);
    if (n>64) n=0;
    U32 old=locoPointCount((U8*)c+0x2a0);
    if (old>64) old=0;
    if (n!=old) return true;
    // Q14: the last point addressed as index n-1 (U32, zero-extended) past the +0x10 header.
    if (n>=2 && (horizontalLength(*(const __m128*)((U8*)path+(U64)(n-1)*16+16)-waypointU(c,n-1))>.001f ||
                 horizontalLength(at<__m128>(path,16)-waypoint(c,0))>.001f)) return true;
    return at<U32>(request,0x10)!=at<U32>(c,0xe0);
}

// @func 0x00176720
bool sub_0176720(Locomotion* c)
{
    auto ch=c->GetCharacter();
    sub_086a4d0((Character*)ch);
    if (c->requests[1].kind==1) return true;
    auto n=locoPointCount((U8*)c+0x2a0);
    if (n<2 || n>64) return true;
    auto delta=at<__m128>(ch,0x110)-waypoint(c,n-1);
    if (fabsf(_mm_cvtss_f32(UnkV_Splat1(delta)))>2) return false;
    float limit=c->requests[1].distance;
    return !(horizontalLength(delta)>(limit>.3f?limit:.3f));
}

// @func 0x001778a0
Unk_Vec4 sub_01778a0(Locomotion* c)
{
    auto rotation=at<__m128>(c->GetCharacter(),0x120);
    if (sub_0171ad0(c) || (!at<bool>(c,0x99) && c->requests[0].kind==2)) return at<Unk_Vec4>(c,0x1510);
    return Unk_Vec4(axisZ(rotation));
}

// @func 0x00177d00
float sub_0177d00(LocoOwner* c)
{
    auto ch=c->GetCharacter();
    // The forward axis is the closed-form quaternion Z column (0x177d1e..0x177d8a), not a
    // general rotation of (0,0,1).
    return ch?directionAngle(at<__m128>(c,0x1510),axisZq(at<__m128>(ch,0x120))):0;
}

// @func 0x00177e40
float sub_0177e40(LocoOwner*,const Unk_Vec4* dir,const Unk_Vec4* from)
{
    return directionAngle(dir->m,from->m);
}
static inline U32 directionalOverlay(LocoOwner* c,float angle,const char* name,const char* front,
                              const char* back,const char* right,const char* left)
{
    auto ch=c->GetCharacter();
    auto ac=ch?anim(ch):nullptr;
    auto layers=ac?at<Unk_AnimOverlays*>(ac,0x48):nullptr;
    if (!layers) return 0;
    auto key=fabsf(angle)<=45?front:fabsf(angle)>135?back:angle< -45?right:angle>45?left:nullptr;
    if (!key) return 0;
    auto id=sub_0108c90(slot<const char*>(ch,0xa80),name,key);
    layers->sub_09ee180(id,false);
    return id;
}

// @func 0x00177f00
U32 sub_0177f00(LocoOwner* c,float angle)
{
    return directionalOverlay(c,angle,"idle^move","idle^move-fw","idle^move-bw","idle^move-rt","idle^move-lt");
}

// @func 0x00177fe0
U32 sub_0177fe0(LocoOwner* c,float angle)
{
    return directionalOverlay(c,angle,"move^idle","move^idle-fw","move^idle-bw","move^idle-rt","move^idle-lt");
}

// @func 0x001780c0
U32 sub_01780c0(LocoOwner* c,float angle)
{
    return directionalOverlay(c,angle,"step","fw","bw","rt","lt");
}

// @func 0x001781a0
void sub_01781a0(Locomotion* c,const Unk_LocoMode* mode)
{
    auto ch=c->GetCharacter();
    auto ac=anim(ch);
    sub_09fa7b0(ac);
    SetMoveModeOverlay(c,mode->selected);
    sub_0175590(c,mode->selected);
    c->action.Request(ac,0xb7ad9b2,0,&at<BoundFrame>(ch,0xd0),-1);
    // The global tested here is the Handoff state (pointer slot 0x1512c98): with no state nothing happens.
    if (c->state() && c->state()->desc==&g_157dd68) sub_01782d0(c);
}

// @func 0x0017a4a0
bool sub_017a4a0(Locomotion* c)
{
    bool r=true;
    if (sub_0171ad0(c) && c->current()!=&g_157dc30) {
        auto mt=at<I32>(c,0x80);
        if (mt!=at<I32>(c,0x8c)) r=false;
        else if (mt<=2) {
            bool moving=at<I32>(c,0xa4)==2;   // Q14: plain load hoisted; fixes the compare's register order
            if (at<I32>(c,0x90)>2 || at<bool>(c,0x89)!=moving) r=false;
        }
    }
    return r;
}

// @func 0x0017ce60
void sub_017ce60(Locomotion* c)
{
    auto ch=c->GetCharacter();
    auto ac=anim(ch);
    auto ctrl=slot<void*>(at<void*>(ch,0x610),0x40);
    if (!ctrl) return;
    auto layers=at<Unk_AnimOverlays*>(ac,0x48);
    auto id=sub_0108c90(slot<const char*>(ch,0xa80),"weapon-up-down","up");
    // Q14: Select the overlay weight in separate set and unset paths.
    float active;
    if (layers->IsOverlaySet(id)) active = 1;
    else active = 0;
    slot<void>(ctrl,0x130,c->state()->vf_58(),active);
}

// @func 0x0017cf20
Unk_Mat44 sub_017cf20(LocoOwner* c)
{
    slot<Unk_Vec4>(c->GetCharacter(),0x890);
    float s=(at<float>(c,0x200)-1)+1;
    Unk_Mat44 m;
    m.row[0].m=_mm_setr_ps(s,0,0,0);
    m.row[1].m=_mm_setr_ps(0,1,0,0);
    m.row[2].m=_mm_setr_ps(0,0,s,0);
    m.row[3].m=_mm_setr_ps(0,0,0,1);
    return m;
}

// @func 0x0017cfd0
bool sub_017cfd0(LocoOwner* c)
{
    auto ch=c->GetCharacter();
    auto dir=at<__m128>(c,0x1e0);
    auto vel=slot<Unk_Vec4>(ch,0x660);
    // vucomiss 0.85, dot; setbe (0x17d0ef): true when the dot is at least 0.85 or unordered.
    // The fallback forward is the closed-form quaternion Z column (0x17d004..0x17d069).
    return !(.85f>dot(unit(vel.m,Unk_Interaction::axisZ(at<__m128>(ch,0x120))),dir));
}

bool sub_008e8a0(StringId32*,U32);
bool sub_001b080(StringIdSelection*,Unk_ProcessHandleRec*,U32);


// @func 0x00181d00
float sub_0181d00(LocoOwner* c,U32 id,U32 mt)
{
    auto ch=c->GetCharacter();
    if (auto map=(Unk_DcMap*)LookupPointerOrDefault(0x76d181d2,nullptr)) {
        auto frame=(float*)sub_0bc4820(map,id);
        if (frame) return *frame;
    }
    auto map=(Unk_DcMap*)LookupPointerOrDefault(0xd224cc7e,nullptr);
    if (map) {
        union { U32 id; U64 raw; } key;   // Q14: the id lives in an 8-byte slot [V 0x181d5f]
        key.id=0;
        sub_008e8a0(&key.id,sub_08682a0(ch));
        auto values=(float*)sub_0bc4820(map,key.id);
        if (!values) values=(float*)sub_0bc4820(map,0xf19e22dc);
        if (values) {
            switch (mt) {
            case 0: return values[0];
            case 1: return values[1];
            case 2: return values[2];
            }
        }
    }
    return 1;
}

// @func 0x00181dd0
float sub_0181dd0(Locomotion* c)
{
    auto n=locoPointCount((U8*)c+0x2a0);
    if (n>64 || n<2) return 0;
    float distance=at<float>(c,0x11c);
    if (n<3 || distance<=0) return distance;
    auto segment=[c](int i) {
        auto flat=_mm_blend_ps(_mm_setzero_ps(),waypoint(c,i+1)-waypoint(c,i),5);
        return unit(flat,_mm_setzero_ps());
    };
    float angles=0;
    auto prev=segment(0);
    for (int i=1;i<n-1;i++) {
        auto next=segment(i);
        float d=dot(prev,next);
        angles+=acosf(d>1?1:d< -1?-1:d);
        prev=next;
    }
    float t=angles*57.29578f/180;
    t=t>1?1:t>0?t:0;
    float scale=(1-t)+t*(at<U32>(c,0x84)<3?1.5f:1.f);
    if (!at<U32>(c,0x120)) return distance*scale;
    float delta=at<float>(c,0x110)-at<float>(c,0x114);
    return delta+scale*(distance>delta?distance-delta:0);
}
struct Unk_LocoDistanceCache {
    U32 keys[128];
    float distances[128];

    int find(U32 id) const {
        for (int i=0;i<128;i++) if (keys[i]==id) return i;
        return -1;
    }
    void store(U32 id,float value) {
        int i=find(id);
        if (i>=0 && value>distances[i]) distances[i]=value;
        i=find(0);
        if (i>=0) {
            keys[i]=id;
            distances[i]=value;
        }
    }
};
static void locoCheckSelected(LocoOwner* c)
{
    auto selection=sub_0a73e90();
    auto ch=c->GetCharacter();
    sub_001b080(selection,ch?at<Unk_ProcessHandleRec*>(ch,0x78):nullptr,ch?at<U32>(ch,0x8c):0);
}

// @func 0x001834a0
float sub_01834a0(Unk_LocoDistanceCache* cache,const Unk_9f99e0_Entry* entry,U32 skel,U32 mt,LocoOwner* c)
{
    if (!entry) return 0;
    auto id=at<U32>((void*)entry,0x18);
    int hit=cache->find(id);
    if (hit>=0) return cache->distances[hit];
    float frame=sub_0181d00(c,id,mt);
    float phase=sub_09dc0e0(at<Unk_9f99e0_Clip*>((void*)entry,0x28),frame);
    Locator loc(_mm_setzero_ps(),_mm_setr_ps(0,0,0,1));
    sub_09dc5f0(skel,entry,0x76655cc5,&loc,false,false,0,phase);
    float value=locoLength(loc.m_pos.m);
    locoCheckSelected(c);
    locoCheckSelected(c);
    cache->store(id,value);
    return value;
}

// @func 0x00183690
float sub_0183690(Unk_LocoDistanceCache* cache,const Unk_9f99e0_Entry* entry,U32 skel,LocoOwner* c)
{
    if (!entry) return 0;
    auto id=at<U32>((void*)entry,0x18);
    int hit=cache->find(id);
    if (hit>=0) return cache->distances[hit];
    float phase=sub_0177120(c,id);
    Locator a(_mm_setzero_ps(),_mm_setr_ps(0,0,0,1)),b(a);
    sub_09dc5f0(skel,entry,0x76655cc5,&a,false,false,0,phase);
    sub_09dc5f0(skel,entry,0x76655cc5,&b,false,false,0,1);
    float value=locoLength(b.m_pos.m)-locoLength(a.m_pos.m);
    locoCheckSelected(c);
    cache->store(id,value);
    return value;
}

// @func 0x0017b3b0
float sub_017b3b0(LocoOwner* c,U32 mt,U32* best,bool all,Unk_LocoDistanceCache* cache)
{
    auto ch=c->GetCharacter();
    auto ac=anim(ch);
    auto skel=Unk_NavCharSkeletonId(ch);
    U32 ids[]={0x59e0e883,0x7e191307,0x1d674e0,0x1cc4c92a};
    *best=0;
    float maximum=0;
    for (int i=0;i<(all?4:1);++i) {
        auto entry=sub_09f99e0(ac,ids[i]);
        if (!entry) continue;
        float value=sub_01834a0(cache,entry,skel,mt,c);
        if (value>maximum) {
            maximum=value;
            *best=at<U32>(entry,0x18);
        }
    }
    return maximum;
}

// @func 0x0017b490
float sub_017b490(LocoOwner* c,U32,U32* best,bool all,Unk_LocoDistanceCache* cache)
{
    auto ch=c->GetCharacter();
    auto ac=anim(ch);
    auto skel=Unk_NavCharSkeletonId(ch);
    U32 ids[]={0x487581a9,0x889a3de5,0xbae3dc1e,0x71e93c5a};
    *best=0;
    float maximum=0;
    for (int i=0;i<(all?4:1);++i) {
        float angles[]={0,90,-90,180};
        for (float angle:angles) {
            sub_0177fe0(c,angle);
            auto entry=sub_09f99e0(ac,ids[i]);
            if (!entry) continue;
            float value=sub_0183690(cache,entry,skel,c);
            if (value>maximum) {
                maximum=value;
                *best=at<U32>(entry,0x18);
            }
        }
    }
    return maximum;
}

// @func 0x001839b0
U32 Unk_LocomotionCtrl::CollectPotentialApEntryStates(I32 mt,void* output,U32 count)
{
    RECON_ASSERT(output,"pMovingStates",LOCO_FILE,"CollectPotentialApEntryStates",0x1af2);
    if (mt>2 || !output || count<4) return 0;
    auto mode=RestrictMotionType(mt,false,0,false,false,-1);
    if (mode>2 || !types[mode]) return 0;
    auto data=sub_0869610((Character*)GetCharacter());
    float minimum=2*at<float>(data,0x54);
    auto dist=motionDistances(types[mode]);
    float offsets[4];
    for (int i=0;i<4;i++) {
        float d=dist?dist[i+1]:0;
        offsets[i]=d>minimum?d:minimum;
    }
    Unk_Vec4 up(_mm_setr_ps(0,1,0,0));
    Unk_Vec4 dirs[]={_mm_setr_ps(0,0,1,0),_mm_setr_ps(1,0,0,0),
                     _mm_setr_ps(-1,0,0,0),_mm_setr_ps(0,0,-1,0)};
    auto states=(Unk_Vec4*)output;
    for (int i=0;i<4;i++) {
        states[3*i]=dirs[i].m*_mm_set1_ps(offsets[i]);
        states[3*i+1]=sub_0c6e230(dirs[i],up,true);
        states[3*i+2]=_mm_setr_ps(0,0,2,0);
    }
    return 4;
}

// @func 0x00183cc0
Unk_AnimActionBlend sub_0183cc0(LocoOwner* c,Unk_AnimStateInstance* inst,float end,float speed)
{
    if (!inst) return {0,0,1};
    float current=inst->sub_09e2e50();
    float remaining=(end-current)*inst->sub_09b6c90()/speed;
    auto preset=(Unk_AnimActionBlend*)sub_0183460(c,inst->sub_09b6a20());
    if (!preset) return {current,remaining,3};
    auto blend=*preset;
    if (blend.m_00<current) blend.m_00=current;
    if (preset->m_00>end) blend.m_00=end;
    if (remaining<blend.m_04) blend.m_04=remaining;
    return blend;
}

I32 sub_0866ed0(U32);
void* sub_08682c0(const Unk_NavCharacter*);
U32 sub_0872360(const Unk_NavCharacter*);
Unk_Vec4 sub_086a770(const Unk_NavCharacter*);
Unk_9f99e0_Entry* sub_09f9a10(void*,U32);
U32 sub_01768b0(Locomotion*,bool);
struct Unk_LocoGoal {
    Unk_Vec4 rotation;
    U32 kind,mode;
    U8 flags;
};
static void copyGoal(Unk_LocoGoal& dst,const Unk_LocoGoal& src)
{
    dst.rotation=src.rotation;
    dst.kind=src.kind;
    dst.mode=src.mode;
    dst.flags=src.flags;
}

// @func 0x00175a30
void sub_0175a30(Locomotion* c,Unk_PathWaypoints* src)
{
    auto& count=at<I32>(c,0x2a0);
    count=0;
    U32 n=locoPointCount(src);
    if (n>64) n=0;
    auto first=at<__m128>(src,16);
    at<__m128>(c,0x2b0)=first;
    count=1;
    for (U32 i=1;i<n;i++) {
        if (count>63) continue;
        auto delta=at<__m128>(src,16+i*16)-first;
        at<__m128>(c,0x2b0+count*16)=first+_mm_blend_ps(delta,_mm_setzero_ps(),10);
        count++;
    }
    if (n!=3) return;
    c->GetNavControl();
    auto a=waypoint(c,1)-waypoint(c,0);
    auto b=waypoint(c,2)-waypoint(c,1);
    float lenA=locoLength(a),lenB=locoLength(b);
    if (lenA<.01f || lenB<.01f || dot(unit(a,_mm_setzero_ps()),unit(b,_mm_setzero_ps()))>.99f) {
        count=2;
        at<__m128>(c,0x2c0)=waypoint(c,2);
    }
}

// @func 0x00175c70
Unk_Vec4 sub_0175c70(Locomotion* c,const Unk_Vec4* pos,U32 index)
{
    auto start=waypointU(c,index);
    auto end=waypointU(c,index+1);
    bool strafe=c->vf_148();
    float radius=sub_0870f40((Process*)c->GetCharacter(),false);
    if (!strafe) radius*=.25f;
    if (radius>horizontalLength(start-end))
        end=at<Unk_PathWaypoints>(c,0x2a0).sub_0897b70(radius).m;
    auto fallback=_mm_setr_ps(1,0,0,0);
    auto delta=end+unitP(end-start,fallback)-pos->m;
    return Unk_Vec4(unitP(_mm_blend_ps(delta,_mm_setzero_ps(),2),fallback));
}

// @func 0x00172210
void sub_0172210(Locomotion* c,Unk_PathWaypoints* path)
{
    I32 n=locoPointCount(path);
    if (n<2 || n>64) return;
    sub_0175a30(c,path);
    at<U32>(c,0x6b0)=0;
    auto data=sub_086a4d0((Character*)c->GetCharacter());
    auto threshold=at<float>(data,0x54);
    if (at<Unk_PathWaypoints>(c,0x2a0).sub_08975f0()>threshold || at<I32>(c,0xe0)==1) {
        Unk_Vec4 first(waypoint(c,0));
        at<Unk_Vec4>(c,0x1e0)=sub_0175c70(c,&first,at<U32>(c,0x6b0));
    }
}

// @func 0x001724a0
void sub_01724a0(Locomotion* c,Unk_LocoGoal* goal,Unk_PathWaypoints* path,Unk_LocoRequest* request)
{
    if (!goal || goal->kind!=1 || c->vf_148() || locoPointCount(path)!=2) return;
    auto pos=at<BoundFrame>(c->GetCharacter(),0xd0).GetLocatorWs().m_pos;
    auto gap=at<__m128>(path,0x20)-pos.m;
    if (request->distance>=horizontalLength(gap)) return;
    auto facing=goal->flags&1?at<__m128>(c,0x1f0):axisZ(goal->rotation.m);
    if (dot(facing,unit(gap,facing))>=cosf(1.30899694f)) return;
    goal->kind=0;
    if (!at<U8>(request,0)) at<U8>(request,0)=1;
}

// @func 0x001726f0
void sub_01726f0(LocoOwner* c,const Unk_Vec4* target,bool snap)
{
    auto& rate=at<float>(c,0x1508);
    auto& dir=at<Unk_Vec4>(c,0x1510);
    if (snap) {
        dir=*target;
        rate=0;
    } else {
        auto ch=c->GetCharacter();
        float dt=at<float>(at<void*>(ch,0xb0),0x18);
        dir=sub_01820b0(&rate,ch,&dir,target,dt);
        dir.m=unit(_mm_blend_ps(dir.m,_mm_setzero_ps(),10),target->m);
        auto mask=_mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
        if (_mm_movemask_ps(_mm_cmpeq_ps(_mm_and_ps(dir.m,mask),mask))&7) {
            rate=0;
            dir=*target;
        }
    }
    dir.m=unit(dir.m,_mm_setr_ps(1,0,0,0));
}

// @func 0x00172890
void sub_0172890(Locomotion* c,void* demeanor)
{
    if (!demeanor) return;
    auto ch=c->GetCharacter();
    for (int i=0;i<3;i++) {
        sub_0866ed0(i);
        auto list=at<U8*>(demeanor,0x30)+16*i;
        auto node=sub_0173d80(c,list,c->overlay[i],&c->ids[i]);
        auto selected=PickMoveSetFromContainer(c,ch,node);
        if (selected!=c->types[i]) c->types[i]=selected;
    }
}

// @func 0x00172a60
Unk_Vec4 sub_0172a60(LocoOwner* c,const float* maxDistance)
{
    auto ch=c->GetCharacter();
    auto nav=sub_08693c0(ch);
    auto pos=at<__m128>(ch,0x110);
    if (*maxDistance<=0) return Unk_Vec4(pos);
    auto delta=(pos+UnkQ_Rotate(at<__m128>(ch,0x120),at<__m128>(c,0xf0)))-pos;
    auto len=locoLength(delta);
    auto step=unit(delta,_mm_setzero_ps())*_mm_set1_ps(len<*maxDistance?len:*maxDistance);
    Unk_Bitmap2dRay ray;
    _mm_storeu_ps(ray.origin,pos);
    _mm_storeu_ps(ray.dir,step);
    nav->sub_089fa60(&ray);
    U32 result=ray.result&127;
    return Unk_Vec4(result>=2 && result<=4?_mm_loadu_ps(ray.hitPos):pos);
}

// @func 0x00171de0
void sub_0171de0(LocoOwner* owner,Unk_LocoRequest* request)
{
    auto c=(Locomotion*)owner;
    auto ch=c->GetCharacter();
    auto path=&at<Unk_PathWaypoints>(request,16);
    sub_0172210(c,path);
    c->vf_f8(request->data[0]);
    at<bool>(c,0x88)=true;
    at<bool>(c,0x9b)=at<bool>(c,0x99)=at<bool>(c,0x9c)=at<bool>(c,0x98)=false;
    at<U32>(c,0x6b0)=0;
    auto& goal=at<Unk_LocoGoal>(c,0xb0);
    copyGoal(goal,at<Unk_LocoGoal>(request,0x420));
    at<bool>(c,0x9d)=true;
    sub_01724a0(c,&goal,path,request);
    at<U8>(c,0x9e)=request->option;
    U32 mode=at<U32>(request,0x45c);
    at<U32>(c,0xa4)=mode==~0u?sub_0872360(ch):mode;
    at<float>(c,0x1504)=-1;
    at<float>(c,0x1500)=0;
    at<U32>(c,0x6b4)=0;
    c->overlay[request->data[0]]=request->data[1]?request->data[1]:0x9b322e40;
    c->ids[request->data[0]]=0;
    if (!sub_0171ad0(c)) sub_01726f0(c,&at<Unk_Vec4>(c,0x1e0),true);
    sub_0172890(c,sub_08682c0(ch));
    if (c->state()) slot<void>(c->state(),0x40,request);
    sub_09fad80(anim(ch));
}

// @func 0x00172c00
void sub_0172c00(LocoOwner* owner,Unk_LocoRequest* request)
{
    auto c=(Locomotion*)owner;
    auto ch=c->GetCharacter();
    auto& goal=at<Unk_LocoGoal>(c,0xb0);
    copyGoal(goal,at<Unk_LocoGoal>(request,0x420));
    goal.kind=0;
    auto previous=at<U32>(c,0x120);
    sub_0172ea0(c,&goal,true,3);
    at<bool>(c,0x9d)=false;
    float distance=at<float>(c,0x11c);
    if (!(at<bool>(c,0x9e) && distance>0 && distance>request->distance &&
          previous==at<U32>(c,0x120) && c->current()==&g_157dc30)) {
        at<bool>(c,0x9c)=at<bool>(c,0x88)=at<bool>(c,0x9b)=false;
        at<bool>(c,0x99)=at<bool>(c,0x9e)=true;
        if (c->state()) slot<void>(c->state(),0x48,request);
        at<Unk_Vec4>(c,0x14f0)=sub_0172a60(c,&request->distance);
    }
    sub_09fad80(anim(ch));
}

// @func 0x00172ea0
void sub_0172ea0(LocoOwner* owner,void* input,bool immediate,I32 mt)
{
    auto c=(Locomotion*)owner;
    auto ch=c->GetCharacter();
    auto pos=at<__m128>(ch,0x110);
    auto& goal=at<Unk_LocoGoal>(c,0xd0);
    copyGoal(goal,*(Unk_LocoGoal*)input);
    auto points=(U8*)c+0x2a0;
    if (mt<=2 && !immediate && !at<bool>(c,0x99) && locoPointCount(points)==2) {
        Unk_Vec4 gap(_mm_blend_ps(waypoint(c,1)-pos,_mm_setzero_ps(),10));
        immediate=c->vf_1e8(&gap,mt);
    }
    if (goal.flags&1) {
        auto n=locoPointCount(points);
        if (n>0 && n<=64) {
            auto target=sub_086a770(ch);
            auto end=immediate || at<bool>(c,0x99)?at<BoundFrame>(ch,0xd0).GetLocatorWs().m_pos.m:waypoint(c,n-1);
            Unk_Vec4 dir(unit(target.m-end,_mm_setr_ps(0,0,1,0)));
            goal.rotation=sub_0c6e0b0(dir);
        }
    }
    auto& id=at<U32>(c,0x120);
    auto selected=sub_01768b0(c,immediate);
    if (selected!=id) {
        id=selected;
        at<float>(c,0x118)=sub_0177120(c,selected);
    }
    auto entry=sub_09f9a10(anim(ch),id);
    auto& loc=at<Locator>(c,0xf0);
    auto& end=at<float>(c,0x110);
    auto& start=at<float>(c,0x114);
    if (entry && id && sub_0176860(c,id)) {
        slot<void>(ch,0x1a0);
        auto skel=Unk_NavCharSkeletonId(ch);
        Locator a,b;
        sub_09dc5f0(skel,entry,0x76655cc5,&a,false,false,0,1);
        sub_09dc5f0(skel,entry,0x76655cc5,&b,false,false,0,at<float>(c,0x118));
        loc=a;
        end=locoLength(a.m_pos.m);
        start=locoLength(b.m_pos.m);
        if (end-start>at<float>(sub_0869610((Character*)ch),0)) {
            at<BoundFrame>(ch,0xd0).GetLocatorWs();
            slot<void>(ch,0x30);
        }
    } else {
        loc=Locator(_mm_setzero_ps(),_mm_setr_ps(0,0,0,1));
        end=start=0;
        at<U32>(c,0x128)=0;
    }
}

// @func 0x00173400
bool sub_0173400(LocoOwner* owner,Unk_LocoRequest* request)
{
    auto c=(Locomotion*)owner;
    if (c->status!=2 || c->requests[1].kind!=request->kind ||
        at<U32>(c,0x8c)!=request->data[0]) return false;
    if (locoPointCount(&request->count)!=2 || locoPointCount((U8*)c+0x2a0)!=2) return false;
    auto point=request->points[1];
    auto delta=waypoint(c,1)-point.m;
    return dot(delta,delta)<=.1f && locoPointReachable(c,&point);
}


// @func 0x001779a0
void sub_01779a0(Locomotion* c)
{
    auto ch=c->GetCharacter();
    auto ac=ch?anim(ch):nullptr;
    auto data=ac?sub_09fa7b0(ac):nullptr;
    if (!data) return;
    auto from=sub_01778a0(c);
    auto to=sub_0177400(c);
    auto angle=sub_0177d00(c);
    auto dir=at<__m128>(c,0x1510);
    at<float>(data,4)=angle;
    at<float>(data,0x30)=directionAngle(to.m,from.m);
    at<float>(data,0x54)=at<float>(c,0x208);
    at<float>(data,0x58)=atan2f(_mm_cvtss_f32(dir),_mm_cvtss_f32(UnkV_Splat2(dir)))*57.29578f;
}

// @func 0x001782f0
void sub_01782f0(Locomotion* c,bool start,float scale)
{
    auto ch=c->GetCharacter();
    auto ac=anim(ch);
    auto parameters=sub_09f9630(ac);
    auto angle=at<float>(sub_09fa7b0(ac),4);
    float remainder=fmodf(fabsf(angle)+45,90)-45;
    float half=(angle<0?-remainder:remainder)*.01745329252f*.5f;
    auto turn=_mm_setr_ps(0,sinf(half),0,cosf(half));
    turn*=UnkV_RsqrtNR(UnkV_Dot4(turn,turn));
    auto rotation=UnkQ_Mul(at<__m128>(ch,0x120),turn);
    auto& frame=at<BoundFrame>(ch,0xd0);
    BoundFrame ref(frame);
    at<__m128>(&ref,0x50)=rotation;
    at<float>(parameters,0xf8)=at<float>(sub_0869610((Character*)ch),0x80);
    at<float>(c,0x208)=at<float>(c,0x200)=scale>10?10:scale>0?scale:0;
    c->action.sub_09c9120();
    if (start) {
        c->action.Request(ac,0xed2325dd,3,&frame,-1);
        c->action.sub_09c9150(nullptr,ref,false);
        sub_0178600(c);
    } else {
        c->action.Request(ac,0xed2325dd,1,&ref,-1);
        sub_0178620(c);
        at<float>(c,0x204)-=1;
    }
}

// @func 0x00179060
bool sub_0179060(Locomotion* c,const Unk_Vec4* delta,I32 mt,bool force)
{
    if (!sub_0175920(c) || at<I32>(c,0xe0)!=0 ||
        (!at<bool>(c,0x9e) && !force) || locoPointCount((U8*)c+0x2a0)!=2) return false;
    auto flags=at<U16>(g_15761d0,0x21c);
    if (flags&255) return true;
    if (flags>255 || !c->vf_1e8(delta,mt)) return false;
    auto pos=at<Unk_Vec4>(c->GetCharacter(),0x110);
    auto nav=c->GetNavControl();
    auto mesh=sub_08990d0((Unk_NavMeshHandle*)nav);
    if (!mesh) return true;
    Unk_NavMeshMove move;
    move.m_pStartPoly=sub_08991d0(&at<NavPolyHandle>(nav,8));
    move.m_start=pos;
    move.m_move=*delta;
    sub_089d550(mesh,&move);
    return !move.m_hit;
}

// @func 0x00179220
bool sub_0179220(LocoOwner* c,const Unk_Vec4* direction)
{
    if (at<U32>(c,0xe0)!=0) return true;
    auto ch=c->GetCharacter();
    // Only the unsigned angle is taken here (no side test at 0x1792ec).
    float cosine=UnkV_Dot3P(direction->m,axisZq(at<__m128>(ch,0x120)))[0];
    float angle=acosf(cosine<=1?(cosine>-1?cosine:-1):1)*57.29578f;
    auto data=sub_086a4d0((Character*)ch);
    return !(fabsf(angle)>=at<float>(data,8));
}

// @func 0x001799c0
bool sub_01799c0(Locomotion* c,U32 oldId,U32 newId,bool keepOverlay)
{
    if (oldId==newId) return true;
    auto count=sub_0171790(c);
    if (oldId>=count || newId>=count) return false;
    auto ch=c->GetCharacter();
    auto ac=ch?anim(ch):nullptr;
    auto layer=ac?sub_09fad80(ac):nullptr;
    if (!layer || sub_09cd840(layer)) return false;
    U32 next=0xddd0db46;
    if (!sub_09ccfd0(layer,next)) return false;
    if (!keepOverlay) {
        U32 mode=c->vf_238(true);
        c->vf_240(mode);
    }
    U32 id=0;
    sub_008e8a0(&id,newId);
    auto key=sub_0be8610(id,"-demeanor-change",true);
    auto entry=sub_0171ad0(c)?nullptr:sub_09f99e0(ac,key);
    at<bool>(c,0xa0)=true;
    sub_086a250(ch,newId,~0u);
    at<bool>(c,0xa0)=false;
    if (!sub_0171ad0(c)) {
        if (entry) {
            sub_0107320((Process*)ch,at<U32>(entry,0x18),0,0,false);
            if (sub_09ccfd0(layer,0x20a08878)) next=0x20a08878;
        }
    } else {
        auto& pending=at<Unk_LocoMode>(c,0x88);
        pending.selected=c->RestrictMotionType(pending.requested,at<U32>(c,0xa4)==2,0,false,false,-1);
        SetMoveModeOverlay(c,pending.selected);
        sub_0175590(c,pending.selected);
        pending.strafe=c->vf_148();
        at<Unk_LocoMode>(c,0x7c)=pending;
    }
    sub_0179cb0(c,&next);
    return true;
}

// File-local: the 4-byte state argument sits in an 8-byte slot [V rbp-0x28 at 0x179f90].
// The placement of a class object: INFERRED a 4-byte wrapper; UNRESOLVED: the original type.
struct Unk_LocoStateArgSlot
{
    U32 m_value;
};

// @func 0x00179f00
bool sub_0179f00(Locomotion* c)
{
    auto ch=c->GetCharacter();
    auto ac=ch?anim(ch):nullptr;
    auto layer=ac?sub_09fad80(ac):nullptr;
    if (!layer || sub_09cd840(layer)) return false;
    if (!slot<void*>(at<void*>(ch,0x610),0x40)) return true;
    auto mode=c->vf_238(true);
    Unk_LocoStateArgSlot state;
    state.m_value=0xddd0db46;
    if (slot<void*>(ch,0x850)) return c->vf_240(mode);
    if (!sub_09ccfd0(layer,state.m_value))
        return sub_0870fc0((Process*)ch) && c->vf_240(mode);
    if (!c->vf_240(mode)) return false;
    if (at<bool>(c,0x98)) at<bool>(c,0x98)=false;
    sub_017a040(c,&state.m_value);
    return true;
}

// @func 0x0017ab80
Unk_Vec4 sub_017ab80(Locomotion* c,const Unk_Vec4* pos,Unk_Vec4* projection,I32* segment)
{
    Unk_Vec4 distance(_mm_setzero_ps());
    U32 count=locoPointCount((U8*)c+0x2a0);
    I32 index=segment?*segment:at<I32>(c,0x6b0);
    float best=FLT_MAX,along=0;
    if (count<=64) for (I32 i=0;i<I32(count)-1;i++) {
        auto start=waypoint(c,i);
        auto edge=waypoint(c,i+1)-start;
        auto delta=pos->m-start;
        float len2=dot(edge,edge);
        float t=0;
        auto nearest=start;
        if (len2>=FLT_EPSILON) {
            float ratio=dot(edge,delta)/len2;
            t=ratio<0?0:ratio>1?1:ratio;
            delta-=edge*_mm_set1_ps(t);
            nearest=pos->m-delta;
        }
        float error=locoLength(delta);
        float length=locoLength(edge);
        if (i>=index && error<best) {
            if (projection) projection->m=nearest;
            best=error;
            index=i;
            distance.m=_mm_set1_ps(along+t*length);
        }
        along+=length;
    }
    if (segment) *segment=index;
    return distance;
}

// @func 0x0017aef0
bool sub_017aef0(Locomotion* c)
{
    if (c->current()!=&g_157dd80) return false;
    auto ch=c->GetCharacter();
    auto nav=c->GetNavControl();
    if (!ch || !nav) return false;
    auto& path=at<Unk_PathWaypoints>(c,0x2a0);
    int n=locoPointCount(&path);
    if (n<2 || n>64) return false;
    auto pos=at<Unk_Vec4>(ch,0x110);
    auto next=waypoint(c,1);
    if (sub_0870f40((Process*)ch,true)>horizontalLength(next-pos.m) || path.sub_08976f0()<7.5f) return false;
    auto dir=at<__m128>(c,0x1510);
    auto goal=at<__m128>(c,0x1e0);
    if (fabsf(directionAngle(dir,goal))<45) return false;
    float d=.5f*horizontalLength(slot<Unk_Vec4>(ch,0x660).m);
    auto step=_mm_set1_ps(d>.3f?d:.3f);
    Unk_Vec4 a(pos.m+step*dir),b(pos.m+step*goal);
    return !nav->sub_089f670(pos,a) && nav->sub_089f670(pos,b);
}

// @func 0x0017cc20
void Unk_LocomotionCtrl::UpdateStatus()
{
    auto ch=GetCharacter();
    anim(ch);
    if (slot<bool>(ch,0x6c0)) return;
    sub_017ce60(this);
    if (state()) state()->vf_38();
    fsm.sub_0c02960();
    if (at<bool>(this,0xa1)) {
        sub_01779a0(this);
        at<bool>(this,0xa1)=false;
    }
    if (at<U32>(this,0x120)) at<float>(this,0x1500)=at<float>(this,0x110);
    else {
        at<float>(this,0x1500)=0;
        at<float>(this,0x1504)=-1;
    }
    auto d=current();
    if (d==&g_157dd80 || d==&g_157dc30 || d==&g_157dca8) {
        auto inst=sub_09fbd50(sub_09fad80(anim(ch)));
        if (inst) scaleStep(this,inst);
    }
}


// @func 0x0017f9c0
U32 Unk_LocomotionCtrl::RestrictMotionType(I32 requested,bool strafe,U32 sector,bool explicitGoal,bool allowNone,float distance)
{
    U32 mask=0;
    for (U32 i=0;i<3;i++) if (types[i]) mask|=1u<<i;
    U32 allowed=mask;
    if (distance>0 && !at<U32>(this,0xe0) && !explicitGoal) {
        for (U32 i=0;i<3;i++) if (types[i]) {
            bool lateral=strafe && CanStrafe(i);
            bool moving=vf_130();
            auto d=motionDistances(types[i]);
            float minimum=d?d[5]+(moving?0:d[sector+(lateral?6:1)]):0;
            if (minimum<0 || minimum>=distance) allowed&=~(1u<<i);
        }
    }
    if (!allowed && allowNone) return 3;
    if (!allowed) allowed=mask;
    const char* expr="m_pCurMoveSets[restrictedMotionType]";
    if (!allowed) {
        RECON_ASSERT(types[requested],expr,LOCO_FILE,"RestrictMotionType",0x13b6);
        return requested;
    }
    U32 lower=allowed&((1u<<((requested+1)&31))-1);
    if (lower) {
        U32 mt=31-__builtin_clz(lower);
        RECON_ASSERT(types[mt],expr,LOCO_FILE,"RestrictMotionType",0x13a1);
        return mt;
    }
    U32 mt=__builtin_ctz(allowed);
    if (mt<3) {
        RECON_ASSERT(types[mt],expr,LOCO_FILE,"RestrictMotionType",0x13a9);
        return mt;
    }
    RECON_ASSERTF(false,"false",LOCO_FILE,"RestrictMotionType",0x13ad,
                  "Should not happen '%s' 0x%.8x 0x%.8x req: %d",slot<const char*>(GetCharacter(),0x30),mask,allowed,requested);
    return 0;
}
static U32 locoSector(float angle)
{
    U32 sector=0;
    if (fabsf(angle)<=45) sector=0;
    else if (fabsf(angle)>135) sector=3;
    else if (angle<-45) sector=2;
    else if (angle>45) sector=1;
    return sector;
}

// @func 0x001752a0
Unk_LocoMode sub_01752a0(Locomotion* c,const Unk_LocoMode* mode,bool force)
{
    auto result=*mode;
    if (!result.active) return result;
    bool strafe=at<U32>(c,0xa4)==2;
    if (!force && (I32(result.requested)>2 || result.requested==result.selected ||
                   (I32(result.selected)<=2 && result.strafe==strafe))) return result;
    U32 sector=locoSector(sub_0177d00(c));
    auto& path=at<Unk_PathWaypoints>(c,0x2a0);
    int count=locoPointCount(&path);
    float d=at<float>(c,0x11c);
    if (!(d>=0)) d=path.sub_08976f0();
    result.selected=c->RestrictMotionType(result.requested,strafe,sector,at<U32>(c,0xe0)==1,false,count==2?d:-1);
    result.strafe=strafe && c->CanStrafe(result.selected);
    return result;
}


// @func 0x00180960
U32 sub_0180960(Locomotion*,Unk_AnimStateInstance* inst)
{
    if (!inst) return 0;
    switch (inst->sub_09e2b40()) {
    case 0x85510166: case 0xe13b9a71: case 0xe07dccd: case 0x2c3b883d: case 0x3daee117:
        return 0x9f5a741e;
    case 0xa2a8fae2: case 0xcee86081: case 0xecd43471: case 0x1a571a93: case 0x40f01a71:
        return 0xb8a38f9a;
    case 0xdd679d05: case 0xdeadd58a: case 0xfc91817a: case 0x2d3d9d53: case 0x65987d74:
        return 0xc76ce87d;
    case 0xc07520cf: case 0xacaa310: case 0x15a735ce: case 0x379b613e: case 0x788ac0be:
        return 0xda7e55b7;
    default: return sub_09b6a20(inst);
    }
}

// @func 0x001810e0
float sub_01810e0(Locomotion* c,void* step)
{
    auto entry=at<void*>(step,8);
    if (!entry) return -1;
    float d=at<float>(step,0x2c)-at<float>(step,0x24);
    float alternative=d-(d<0?-1.f:d==0?0.f:1.f);
    float distance=at<float>(step,0x20);
    if (distance>0) {
        auto animData=at<void*>(entry,0x28);
        float span=at<float>(animData,0x28)*at<float>(animData,0x2c);
        auto cost=[&](float phase) {
            float diff=(at<float>(step,0x38)-phase*span)*at<float>(step,0x34);
            float ratio=diff>0?diff/distance:0;
            return ratio*ratio;
        };
        d=cost(d);
        alternative=cost(alternative);
    }
    float high=d>alternative?d:alternative,low=d<alternative?d:alternative;
    float result=high-1<=1-low-.6f?high:low;
    c->GetCharacter();
    return result>1?1:result>.6f?result:.6f;
}

// @func 0x00181210
float sub_0181210(Locomotion* c,U32 skeleton,const Unk_9f99e0_Entry* entry,float phase)
{
    Locator begin,mid,end;
    U32 channel=0x76655cc5;
    g_1721c50.TryCacheAnim(entry,channel,0,1);
    ReadCachedChannel(&g_1721c50,skeleton,entry,channel,&begin,0);
    ReadCachedChannel(&g_1721c50,skeleton,entry,channel,&mid,phase);
    ReadCachedChannel(&g_1721c50,skeleton,entry,channel,&end,1);
    return locoLengthP(mid.m_pos.m-begin.m_pos.m)+at<float>(c,0x200)*locoLengthP(end.m_pos.m-mid.m_pos.m);
}

// @func 0x00184ae0
void Unk_LocoCustomStartAnim::OnEnter()
{
    auto self=owner;
    auto arg=stateArg<U8[0xe0]>(self);
    if (at<bool>(arg,0)) {
        auto ch=owner->GetCharacter();
        auto ac=anim(ch);
        sub_0107320((Process*)ch,at<U32>(arg,4),0,0,false);
        custom.sub_09c80f0(ac,0x8f0dfc32,0,&at<BoundFrame>(arg,0x10),false,false,.4f,.4f,1,2,0);
        custom.sub_09c9150(at<Unk_AnimActionBlend*>(arg,0xd0),at<BoundFrame>(arg,0x70),true);
    } else {
        RECON_ASSERT(at<U32>(self,0x84)!=3,"pSelf->m_motionState.m_actualMotionType != kMotionTypeMax",LOCO_FILE,"OnEnter",0x1d8a);
        machine(self).SetupNextState(&g_157dc78,nullptr,0);
    }
}

// @func 0x00185dd0
void Unk_LocoStoppingLocomotion::OnEnter()
{
    auto ch=owner->GetCharacter();
    auto ac=anim(ch);
    sub_09fa7b0(ac);
    auto layer=sub_09fad80(ac);
    auto inst=sub_09fbd50(layer);
    action.sub_09c9120();
    auto ref=!inst || !(at<U64>(inst,0xf8)&0x8000000028ull)?&at<BoundFrame>(ch,0xd0):nullptr;
    if (sub_09ccfd0(layer,0x2339d231)) action.Request(ac,0x2339d231,1,ref,-1);
    else if (sub_09ccfd0(layer,0x41c84248)) action.Request(ac,0x41c84248,1,ref,-1);
    else {
        Unk_AnimFadeParams fade;
        fade.m_a0=fade.m_a4=0;
        fade.m_hasApRef=0;
        fade.m_c8=1;
        action.sub_09c7ff0(ac,0x5d2424dc,&fade,2);
    }
    field_c0=false;
}

U32 npcMpLookup(void*,U32) __asm__("_ZN19Unk_MovePerformance11sub_01cc100Ej");

// @func 0x00173dd0
void Unk_LocomotionCtrl::ApplyDemeanor(I32 id)
{
    auto ch=GetCharacter();
    auto def=(&at<void*>(GetCharacter(),0x998))[(I64)id];   // movsxd
    RECON_ASSERT(def,"pDemeanorDef",LOCO_FILE,"ApplyDemeanor",0x604);
    sub_0172890(this,def);
    if (current()!=&g_157dc48) {
        bool finished=sub_0174120(this,true);
        RECON_ASSERT(finished,"finished",LOCO_FILE,"ApplyDemeanor",0x612);
    }
    at<bool>(this,0x98)=false;
    auto& mode=at<Unk_LocoMode>(this,0x7c);
    auto& pending=at<Unk_LocoMode>(this,0x88);
    if (at<bool>(this,0xa0)) {
        pending.selected=3;
        mode.selected=RestrictMotionType(mode.requested,at<U32>(this,0xa4)==2,0,false,false,-1);
    } else {
        mode=sub_01752a0(this,mode.active==pending.active?&pending:&mode,true);
        if (mode.active) {
            RECON_ASSERT(I32(mode.selected)<3,"m_motionState.m_actualMotionType < kMotionTypeMax",LOCO_FILE,"ApplyDemeanor",0x62d);
            sub_0175590(this,mode.selected);
            SetMoveModeOverlay(this,mode.selected);
        }
        mode.strafe=vf_148();
    }
    if (mode.active) {
        RECON_ASSERT(I32(mode.selected)<3,"m_motionState.m_actualMotionType < kMotionTypeMax",LOCO_FILE,"ApplyDemeanor",0x648);
        ApplyMoveSet(this,types[mode.selected]);
    }
    U32 key=0xf4e3f217;
    if (npcMpLookup(performance,key)!=at<U32>(def,0x40)) {
        npcMpRemove(performance,(NdGameObject*)ch,key);
        npcMpAdd(performance,(NdGameObject*)ch,key,at<U32>(def,0x40));
    }
}

// @func 0x0017a5a0
void sub_017a5a0(LocoOwner* owner)
{
    auto c=(Locomotion*)owner;
    auto ch=c->GetCharacter();
    U32 oldId=sub_08682a0(ch);
    auto& active=at<Unk_LocoMode>(c,0x7c);
    auto& pending=at<Unk_LocoMode>(c,0x88);
    bool blocked=c->current()==&g_157dc60 && at<bool>(c,0x99);
    bool check=c->vf_130()?c->current()!=&g_157dc30:c->current()==&g_157dc60;
    bool refresh=check && (active.requested!=pending.requested ||
        (I32(active.requested)<=2 && (I32(pending.selected)>2 || pending.strafe!=(at<U32>(c,0xa4)==2))));
    auto character=c->GetCharacter();
    auto ac=character?anim(character):nullptr;
    auto layer=ac?at<Unk_AnimOverlays*>(ac,0x48):nullptr;
    if (layer && active.requested==pending.requested && active.requested==active.selected &&
        active.selected<=2 && c->types[active.selected] && !layer->IsOverlaySet(at<U32>(c->types[active.selected],0x18)))
        refresh=true;
    U32 newId=sub_017a410(c);
    auto actor=c->GetCharacter();
    sub_086a4d0((Character*)actor);
    bool far=false;
    auto& path=at<Unk_PathWaypoints>(c,0x2a0);
    if (c->requests[1].kind!=1) {
        int n=locoPointCount(&path);
        if (n>=2 && n<=64) {
            auto d=at<__m128>(actor,0x110)-waypoint(c,n-1);
            float threshold=at<float>(c,0xf74);
            far=fabsf(_mm_cvtss_f32(_mm_shuffle_ps(d,d,0x55)))>2 || horizontalLength(d)>(threshold>.3f?threshold:.3f);
        }
    }
    bool aligned=c->vf_130()==pending.active || (c->current()==&g_157dc30 && !pending.active);
    bool valid=sub_017a2c0(c);
    auto& ready=at<bool>(c,0x9b);
    if (!refresh && oldId==newId && valid && aligned && !blocked) {
        if (!ready) ready=true;
        else if (!at<bool>(c,0x98)) {
            if (I32(active.selected)<=2) sub_0175590(c,active.selected);
        } else if (at<bool>(c,0x9e) || at<bool>(c,0x99)) {
            if (c->current()==&g_157dd20 && !c->CtrlVf60()) {
                sub_0172ea0(c,(U8*)c+0xb0,false,3);
                sub_01779a0(c);
                c->fsm.SetupNextState(&g_157dd98,nullptr,0);
            }
            at<bool>(c,0x98)=false;
        }
        return;
    }
    if (refresh || !aligned || blocked) {
        auto data=sub_0869610((Character*)ch);
        bool delay=pending.active && !at<bool>(c,0x9e) && at<float>(data,0)>path.sub_08976f0() && at<U32>(c,0x6b4)<=2;
        if (delay) at<U32>(c,0x6b4)++;
        if (!pending.active || far) {
            if (!delay) {
                at<U32>(c,0x6b4)=0;
                active=sub_0178640(owner,&active,&pending,false);
                ready=true;
            }
        } else ready=true;
    }
    bool busy=c->CtrlVf60();
    if ((oldId==newId && valid) || busy || c->current()==&g_157dd38 || c->current()==&g_157dd50) return;
    if (c->current()==&g_157dc60) return;
    if (oldId!=newId) sub_01799c0(c,oldId,newId,valid);
    else if (!valid) sub_0179f00(c);
}


// @func 0x0017c490
void sub_017c490(Locomotion* c)
{
    auto ac=anim(c->GetCharacter());
    auto layer=sub_09fad80(ac);
    auto simple=sub_09f9d20(ac,0x35727510);
    if (!simple) return;
    float weight=sub_09df4d0(layer,0x100000000ull,1);
    float current=slot<float>(simple,8);
    auto& track=c->tracks[0];
    Unk_9f99e0_Entry* entry=nullptr;
    if (c->vf_130()) {
        track.Set(0x35727510);
        track=sub_09f9790(ac,track);
        entry=(Unk_9f99e0_Entry*)track.m_10;
    }
    auto fade=[&] {
        float step=GetProcessDeltaTime()/.2f;
        step=step>0?step:0;
        float delta=-current;
        sub_09f5120((AnimLayer*)simple, current+(delta< -step?-step:delta>step?step:delta), 0, 1);
    };
    if (!entry || !(at<U8>(entry,0x24)&2)) {
        fade();
        return;
    }
    auto playing=[&] { return at<U32>(sub_09b5ef0(simple),0x68)==at<U32>(entry,0x18); };
    if (sub_09b5ef0(simple) && !playing()) fade();
    if (weight>0 && (!sub_09b5ef0(simple) || !playing())) {
        Unk_AnimSimplePlayParams params;
        params.m_14=1;
        sub_09e10a0(simple,entry,&params);
        sub_09f5120((AnimLayer*)simple, weight, 0, 1);
    }
}
static void smoothLoco(float& value,float& velocity,float target,float rate,float dt)
{
    float t=rate*dt;
    float decay=1/(1+t+.48f*t*t+.235f*t*t*t);
    float delta=value-target;
    float move=dt*(velocity+delta*rate);
    velocity=decay*(velocity-move*rate);
    value=target+decay*(delta+move);
}

// @func 0x0017c760
void sub_017c760(Locomotion* c)
{
    auto ch=c->GetCharacter();
    auto pos=at<__m128>(ch,0x110);
    auto ac=anim(ch);
    auto params=sub_09f9630(ac);
    auto data=sub_09fa7b0(ac);
    float dt=at<float>(at<void*>(ch,0xb0),0x18);
    U32 count=locoPointCount((U8*)c+0x2a0);
    float speed=1;
    if (c->vf_130() && count<=64 && count>=3) {
        auto saturate=[](float v){ return v>1?1:v>0?v:0; };
        for (U32 i=1;i+1<count;i++) {
            auto point=waypoint(c,i);
            auto before=unit(waypoint(c,i-1)-point,_mm_setzero_ps());
            auto after=unit(point-waypoint(c,i+1),_mm_setzero_ps());
            float d=dot(before,after);
            float angle=acosf(d>1?1:d< -1?-1:d)*57.29578f;
            float fraction=saturate((angle-90)/-75);
            float weight=saturate(2.5f-locoLength(pos-point));
            speed*=(fraction+(1-fraction)*.45f)*weight+(1-weight);
        }
        speed=speed>1?1:speed>.8f?speed:.8f;
    }
    auto& current=at<float>(params,0xa8);
    smoothLoco(current,at<float>(c,0x14e0),speed,speed>current?7:5,dt);
    at<float>(params,0xc0)=0;
    smoothLoco(at<float>(data,0x5c),at<float>(c,0x14e4),at<float>(c,0x1508),10,dt);
}
void sub_017ba10(Locomotion*);
void npcMpRefresh(void*,NdGameObject*) __asm__("_ZN19Unk_MovePerformance11sub_01cbe50EP12NdGameObject");

// @func 0x0017b690
void Unk_LocomotionCtrl::CtrlVf38()
{
    auto ch=GetCharacter();
    auto ac=anim(ch);
    auto layer=sub_09fad80(ac);
    if (slot<bool>(ch,0x6c0)) return;
    U32 n=locoPointCount((U8*)this+0x2a0);
    if ((n>64 || n<=1) && current()!=&g_157dc60) {
        auto dir=axisZ(at<__m128>(ch,0x120));
        at<__m128>(this,0x1e0)=dir;
        at<float>(this,0x1508)=0;
        at<__m128>(this,0x1510)=unit(dir,_mm_set_ss(1));
    }
    npcMpRefresh(performance,(NdGameObject*)ch);
    auto& requested=at<U32>(this,0x94);
    if (requested!=3 && current()!=&g_157dd08) {
        bool interrupt=CtrlVf60() || vf_150();
        if (at<U32>(this,0x80)==requested) requested=3;
        else if (interrupt && current()!=&g_157dd20 && current()!=&g_157dd08 && current()!=&g_157dc48) {
            at<bool>(this,0x7c)=false;
            action.sub_09c80f0(ac,0x5d2424dc,0,nullptr,false,false,.4f,.4f,0,4,0);
            action.sub_09c9120();
            requested=3;
            fsm.SetupNextState(&g_157dd20,nullptr,0);
            return;
        }
    }
    if (!sub_09cd840(layer)) {
        if (status==1 && vf_a0()) vf_260();
        fsm.sub_0c02960();
        if (state()) state()->vf_30();
    }
    if (current()!=&g_157dd98 && !sub_0869230((Character*)ch)) {
        sub_01779a0(this);
    }
    sub_017ba10(this);
    sub_017c490(this);
    sub_017c760(this);
}


// @func 0x00182a20
float sub_0182a20(Locomotion*,Unk_9f99e0_Entry* entry,float distance,float stride,float start,float end,float reference,float scale)
{
    if (!entry) return distance;
    auto& cache=g_1721c50;
    U32 channel=0x76655cc5;
    cache.TryCacheAnim(entry,channel,start,end);
    U32 skeleton=at<U32>(entry,0x40);
    auto sample=[&](float phase) {
        Locator loc;
        ReadCachedChannel(&cache,skeleton,entry,channel,&loc,phase);
        return locoLength(loc.m_pos.m)*scale;
    };
    float ref=sample(reference);
    float previous=ref-sample(end);
    float step=stride*at<float>(at<void*>(entry,0x28),0x24);
    float best=start,error=FLT_MAX;
    for (float phase=end-step;phase>=start;) {
        float value=ref-sample(phase);
        float lo=previous<value?previous:value,hi=previous>value?previous:value;
        float hit=distance<lo?lo:distance>hi?hi:distance;
        float delta=fabsf(distance-hit);
        if (error>=delta) {
            error=delta;
            float t=(hit-previous)/(value-previous);
            t=t>1?1:t>0?t:0;
            best=(1-t)*end+t*phase;
        }
        if (phase==start) break;
        end=phase;
        previous=value;
        phase=phase-step<start?start:phase-step;
    }
    return best;
}
void MsgSetThreadChannel(I32);
void sub_0c84640(const char*,...);

// @func 0x0017de60
void sub_017de60(Locomotion* c)
{
    auto ch=c->GetCharacter();
    U32 skeleton=slot<U32>(ch,0x2c0,0);
    auto& path=at<float>(c,0x11c);
    auto& phase=at<float>(c,0x1504);
    auto& remaining=at<float>(c,0x1500);
    U32 id=at<U32>(c,0x120);
    if (!at<bool>(c,0x9e) || path<=0 || c->current()!=&g_157dd80 || !id) return;
    auto entry=sub_09f99e0(anim(ch),id);
    if (!entry) return;
    float scale=at<float>(c,0x200);
    float total=scale*at<float>(c,0x110);
    auto& frame=at<BoundFrame>(ch,0xd0);
    if (path>=total) {
        phase=0;
        remaining=total;
    } else if (path<=0) {
        phase=at<float>(c,0x118);
        remaining=total-scale*at<float>(c,0x114);
    } else {
        Locator sample,end;
        U32 channel=0x76655cc5;
        g_1721c50.TryCacheAnim(entry,channel,0,1);
        phase=sub_0182a20(c,entry,path,1,0,at<float>(c,0x118),1,at<float>(c,0x200));
        ReadCachedChannel(&g_1721c50,skeleton,entry,channel,&sample,phase);
        ReadCachedChannel(&g_1721c50,skeleton,entry,channel,&end,1);
        auto factor=_mm_set1_ps(at<float>(c,0x200));
        auto pos=factor*sample.m_pos.m;
        remaining=locoLength(factor*end.m_pos.m-pos);
        frame.GetLocatorWs();
        if (g_15207a0[0x6b]) {
            MsgSetThreadChannel(2);
            sub_0c84640("ratio = %0.3f (%0.3f)\n",locoLength(pos)/locoLength(sample.m_pos.m),at<float>(c,0x200));
        }
    }
    if (g_15207a0[0x6b]) {
        for (int i=0;i<3;i++) frame.GetLocatorWs();
        MsgSetThreadChannel(2); sub_0c84640("phase %f\n",phase);
        MsgSetThreadChannel(2); sub_0c84640("dist %f\n",remaining);
        MsgSetThreadChannel(2); sub_0c84640("path %f\n",path);
    }
}
struct Unk_LocoStep {
    U32 skeleton;
    Unk_9f99e0_Entry *current,*next;
    float total,tail,distance,currentPhase,targetPhase,phase,delta,speed,time;
    U8 flags[4];
};
struct Unk_PhaseMatch { float phase,delta; };
bool sub_0181390(Locomotion*,Unk_LocoStep*);
Unk_PhaseMatch sub_0180380(Locomotion*,Unk_LocoStep*);
extern float g_151a12c;

// @func 0x0017e260
void sub_017e260(Locomotion* c)
{
    at<bool>(c,0x9c)=false;
    auto ch=c->GetCharacter();
    auto ac=anim(ch);
    auto layer=ac?(Unk_AnimStateLayer*)sub_09fade0(ac):nullptr;
    auto inst=layer?sub_09fbd30(layer):nullptr;
    bool enabled=inst && (at<U8>((void*)inst,0xfc)&2);
    bool explicitGoal=at<U32>(c,0xe0)==1;
    auto id=at<U32>(c,explicitGoal?0x12c:0x120);
    auto& track=c->tracks[2];
    track.Set(id);
    float target=1;
    auto& scale=at<float>(c,0x200);
    auto state=c->current();
    if (state==&g_157dc30 || state==&g_157dca8 || state==&g_157ddc8) target=scale;
    else if (state==&g_157dd80 && at<float>(c,0x11c)>=0 && id && enabled) {
        float phase=at<float>(c,0x1504);
        Unk_LocoStep step={};
        step.targetPhase=explicitGoal?at<float>(c,0x130):phase>0?phase:0;
        step.skeleton=slot<U32>(ch,0x2c0,0);
        step.total=sub_0181dd0(c);
        step.tail=explicitGoal?0:at<float>(c,0x1500);
        step.distance=explicitGoal?step.total:step.total>step.tail?step.total-step.tail:0;
        track=sub_09f9790(ac,track);
        step.next=(Unk_9f99e0_Entry*)track.m_10;
        if (sub_0181390(c,&step)) {
            auto match=sub_0180380(c,&step);
            step.phase=match.phase;
            step.delta=match.delta;
            if (match.phase>=0) {
                float value=sub_01810e0(c,&step);
                target=value>0?value:1;
                if (sub_09dc0a0(at<Unk_9f99e0_Clip*>(step.current,0x28),fabsf(match.delta))>5) at<bool>(c,0x9c)=true;
            }
        }
        if (g_15761d0[0x220]) target=.6f;
    }
    float t=GetProcessDeltaTime()*g_151a12c;
    scale+=(target-scale)*(t>1?1:t>0?t:0);
}

float sub_09e7ec0(void*,void*,void*);
// Query layout from the two pose matching callers and ss-animate.cpp.
struct Unk_LocoPoseQuery {
    alignas(16) U8 bytes[0x400];
    void setup(Unk_NavCharacter* ch,float scale,float start,const Locator& left,const Locator& right) {
        memset(bytes,0,sizeof(bytes));
        at<float>(bytes,0)=start;
        at<float>(bytes,4)=1;
        bytes[12]=bytes[16]=1;
        at<U16>(bytes,0x12)=300;
        at<__m128>(bytes,0x40)=_mm_setr_ps(0,0,0,1);
        at<__m128>(bytes,0x50)=_mm_setr_ps(scale,0,0,0);
        at<__m128>(bytes,0x60)=_mm_setr_ps(0,1,0,0);
        at<__m128>(bytes,0x70)=_mm_setr_ps(0,0,scale,0);
        at<__m128>(bytes,0x80)=_mm_setr_ps(0,0,0,1);
        auto loc=at<BoundFrame>(ch,0xd0).GetLocatorWs();
        auto up=slot<Unk_Vec4>(ch,0x890);
        at<__m128>(bytes,0x20)=UnkQ_InvRotate(loc.m_rot.m,up.m);
        bytes[0x90]=bytes[0xc0]=1;
        at<U32>(bytes,0x94)=0x14643f16;
        at<U32>(bytes,0xc4)=0x2195b1f1;
        auto factor=_mm_setr_ps(scale,1,scale,0);
        at<__m128>(bytes,0xa0)=factor*left.m_pos.m;
        at<__m128>(bytes,0xd0)=factor*right.m_pos.m;
    }
};

// @func 0x00180380
Unk_PhaseMatch sub_0180380(Locomotion* c,Unk_LocoStep* step)
{
    auto ch=c->GetCharacter();
    if (ch) anim(ch);
    if (!step->next) return {-1,0};
    auto& cache=g_1721c50;
    float phase=step->targetPhase;
    bool a=cache.TryCacheAnim(step->next,0x14643f16,phase,phase);
    bool b=cache.TryCacheAnim(step->next,0x2195b1f1,phase,phase);
    if (!a || !b) return {-1,0};
    Locator left,right;
    ReadCachedChannel(&cache,step->skeleton,step->next,0x14643f16,&left,phase);
    ReadCachedChannel(&cache,step->skeleton,step->next,0x2195b1f1,&right,phase);
    slot<Unk_Vec4>(c->GetCharacter(),0x890);
    Unk_LocoPoseQuery query;
    query.setup(ch,at<float>(c,0x200),step->flags[0]?step->currentPhase:0,left,right);
    at<float>(query.bytes,8)=1.01f;
    struct { U32 capacity; float values[256]; U32 count; } candidates;
    candidates.capacity=0x40000000;
    candidates.count=0;
    float best=sub_09e7ec0(step->current,&query,&candidates);
    auto difference=[&](float p) {
        float d=fabsf(step->currentPhase-p);
        return d<1-d?d:1-d;
    };
    float delta=difference(best);
    for (U32 i=0;i<candidates.count;i++) {
        float d=difference(candidates.values[i]);
        if (d<delta) { best=candidates.values[i]; delta=d; }
    }
    return {best,delta};
}
static float wrapPhase(float f) { return f-floorf(f); }
static float clampPhase(float f) { return f>1?1:f>=0?f:0; }
static Unk_9f99e0_Clip* locoClip(Unk_9f99e0_Entry* entry) { return at<Unk_9f99e0_Clip*>(entry,0x28); }

// @func 0x00180a90
float sub_0180a90(Locomotion* c,U32 skeleton,const Unk_AnimStateInstance* inst,Unk_9f99e0_Entry* next,
                          float speed,float,float distance,float phase)
{
    auto ch=c->GetCharacter();
    auto ac=ch?anim(ch):nullptr;
    if (speed<0 || !inst || !ac || !next) return 0;
    float current=sub_09e2e70(inst);
    if (sub_09b6a20(inst)==next->field_18) return current;
    auto entry=sub_09f99e0(ac,sub_09b6a20(inst));
    auto& cache=g_1721c50;
    Locator left,right;
    if (!cache.TryCacheAnim(entry,0x14643f16,phase,phase) || !cache.TryCacheAnim(entry,0x2195b1f1,phase,phase) ||
        !ReadCachedChannel(&cache,skeleton,entry,0x14643f16,&left,phase) ||
        !ReadCachedChannel(&cache,skeleton,entry,0x2195b1f1,&right,phase)) return current;
    Unk_LocoPoseQuery query;
    slot<Unk_Vec4>(c->GetCharacter(),0x890);
    query.setup(ch,at<float>(c,0x200),0,left,right);
    float match=sub_09e7ec0(next,&query,nullptr);
    if (match<0) return 0;
    auto clip=locoClip(next);
    return wrapPhase(match-distance/speed*clip->field_1c*clip->field_24);
}

// @func 0x00181390
bool sub_0181390(Locomotion* c,Unk_LocoStep* step)
{
    auto ch=c->GetCharacter();
    auto ac=ch?anim(ch):nullptr;
    auto layer=ac?(Unk_AnimStateLayer*)sub_09fade0(ac):nullptr;
    auto inst=layer?sub_09fbd30(layer):nullptr;
    if (!inst) return false;
    U32 skeleton=step->skeleton;
    float distance=step->distance;
    auto& track=c->tracks[1];
    track.Set(sub_0180960(c,(Unk_AnimStateInstance*)inst));
    track=sub_09f9790(ac,track);
    auto entry=(Unk_9f99e0_Entry*)track.m_10;
    auto current=(Unk_9f99e0_Entry*)sub_09b6a30(inst);
    if (!entry || !current) return false;
    auto clip=locoClip(current);
    float end=clampPhase(1-.4f*clip->field_24*clip->field_1c);
    float phase=sub_09e2e70(inst);
    auto& cache=g_1721c50;
    U32 channel=0x76655cc5;
    auto read=[&](Unk_9f99e0_Entry* e,float p,Locator& loc) {
        return ReadCachedChannel(&cache,skeleton,e,channel,&loc,p);
    };
    cache.TryCacheAnim(current,channel,phase<end?phase:end,phase>end?phase:end);
    Locator start,finish;
    if (!read(current,phase,start) || !read(current,end,finish)) return false;
    float remaining=locoLength(finish.m_pos.m-start.m_pos.m)*at<float>(c,0x200);
    if (entry->field_18!=current->field_18 && remaining>distance) {
        float offset=locoLength(start.m_pos.m);
        float frame=sub_0181d00(c,current->field_18,at<U32>(c,0x84));
        float first=clampPhase(frame/(clip->field_2c*30*clip->field_28));
        if (first>end) first=end;
        sub_0181210(c,skeleton,current,first);
        float target=ComputePhaseToMatchDistance(current,channel,distance/at<float>(c,0x200)+offset,1,phase>first?phase:first,end);
        float time=(target-phase)/clip->field_24*clip->field_2c;
        float from=clampPhase(target-clip->field_24),to=clampPhase(target+clip->field_24);
        cache.TryCacheAnim(current,channel,from,to);
        read(current,from,start);
        read(current,to,finish);
        float duration=(to-from)/clip->field_24*clip->field_2c;
        step->current=current;
        step->currentPhase=target;
        step->flags[0]=1;
        step->time=time;
        step->speed=duration>0?locoLength(finish.m_pos.m-start.m_pos.m)/duration:0;
        return true;
    }
    cache.TryCacheAnim(entry,channel,0,1);
    read(entry,0,start);
    read(entry,1,finish);
    clip=locoClip(entry);
    float duration=clip->field_28*clip->field_2c;
    if (duration<=0) return false;
    float length=locoLength(finish.m_pos.m-start.m_pos.m);
    if (length<0 || distance<0) return false;
    float speed=length/duration*at<float>(c,0x200);
    if (speed<0) return false;
    float time=distance/speed;
    float base=sub_0180a90(c,skeleton,inst,entry,speed,time,remaining,end);
    step->current=entry;
    step->currentPhase=wrapPhase(base+wrapPhase(time/duration));
    step->flags[0]=0;
    step->time=time;
    step->speed=speed;
    return true;
}


// @func 0x00183ea0
void Unk_LocoStopped::vf_30()
{
    auto c=(Locomotion*)owner;
    auto ac=anim(c->GetCharacter());
    auto layer=ac?sub_09fad80(ac):nullptr;
    auto id=layer?sub_09cd890(layer):0;
    if (id==0x80a8e87e || id==0xafb98eb || id==0xf1cf4349) {
        c->action.sub_09c80f0(ac,0x5d2424dc,0,nullptr,false,false,.4f,.4f,0,2,0);
        return;
    }
    auto& active=at<Unk_LocoMode>(c,0x7c);
    auto& pending=at<Unk_LocoMode>(c,0x88);
    active.selected=3;
    RECON_ASSERT(!active.active,"!pSelf->m_motionState.m_moving",LOCO_FILE,"RequestAnimations",0x1c95);
    active.active=false;
    pending.selected=3;
    if (at<bool>(c,0x9d)) {
        sub_0172ea0(c,(U8*)c+0xb0,false,3);
        at<bool>(c,0x9d)=false;
    }
    if (at<float>(c,0x11c)>=0) at<float>(c,0x11c)=-1;
    auto& request=c->requests[1];
    bool arrived=true;
    if (request.kind==2) {
        auto ch=c->GetCharacter();
        sub_086a4d0((Character*)ch);
        if (request.kind!=1) {
            U32 n=locoPointCount((U8*)c+0x2a0);
            if (n>=2 && n<=64) {
                auto delta=at<__m128>(ch,0x110)-waypoint(c,n-1);
                float y=_mm_cvtss_f32(_mm_shuffle_ps(delta,delta,0x55));
                float threshold=request.distance;
                if (fabsf(y)>2 || horizontalLength(delta)>(threshold>.3f?threshold:.3f)) arrived=false;
            }
        }
    }
    if (at<bool>(c,0x99) && c->status==2 && request.kind==2 && !pending.active && !arrived) {
        pending.active=true;
        at<bool>(c,0x9b)=false;
    }
    at<bool>(c,0x99)=false;
    if (at<bool>(c,0x9e) && c->status==2 && at<bool>(c,0x9b)) {
        auto dir=sub_0177400(c);
        bool turn=false;
        if (!at<U32>(c,0xe0)) {
            auto ch=c->GetCharacter();
            float d=dot(axisZ(at<__m128>(ch,0x120)),dir.m);
            float angle=acosf(d>1?1:d< -1?-1:d)*57.29578f;
            turn=fabsf(angle)>=at<float>(sub_086a4d0((Character*)ch),8);
        }
        if (turn) {
            pending.active=false;
            at<bool>(c,0x98)=true;
        } else if (arrived) {
            pending.active=false;
            c->status=3;
            at<U32>(c,0x2a0)=0;
        } else if (!pending.active) {
            at<bool>(c,0x98)=false;
            c->status=4;
            locoPointCount((U8*)c+0x2a0);
        }
    }
    if (pending.active) at<bool>(c,0x9d)=true;
    sub_017a5a0(c);
}

// @func 0x00184370
void Unk_LocoStartingLocomotion::OnEnter()
{
    auto c=(Locomotion*)owner;
    auto ch=c->GetCharacter();
    auto ac=anim(ch);
    auto data=sub_09fa7b0(ac);
    sub_09fa7a0(ac);
    float angle=at<float>(data,4);
    float offset=fmodf(fabsf(angle)+45,90)-45;
    float half=(angle<0?-offset:offset)*.01745329252f*.5f;
    auto turn=_mm_setr_ps(0,sinf(half),0,cosf(half));
    turn*=UnkV_RsqrtNR(UnkV_Dot4(turn,turn));
    auto rotation=UnkQ_Mul(at<__m128>(ch,0x120),turn);
    auto& frame=at<BoundFrame>(ch,0xd0);
    BoundFrame ref(frame);
    at<__m128>(&ref,0x50)=rotation;
    SetMoveModeOverlay(c,at<I32>(c,0x84));
    sub_0177f00(c,at<float>(data,4));
    sub_0175590(c,at<I32>(c,0x84));
    at<float>(c,0x208)=at<float>(c,0x200)=1;
    action.Request(ac,0xb7ad9b2,1,&frame,-1);
    action.sub_09c9150(nullptr,ref,false);
}

// @func 0x001847c0
void Unk_LocoStartingLocomotion::vf_38()
{
    auto c=(Locomotion*)owner;
    auto ac=anim(c->GetCharacter());
    auto layer=sub_09fad80(ac);
    auto inst=sub_09fbd50(layer);
    if (inst && sub_09e39c0(inst,0x7ff1eeb5,(void*)sub_09fa790(ac))) {
        float frame=inst->sub_09b6bb0();
        if (frame>=sub_0181d00(c,sub_09b6a20(inst),at<U32>(c,0x84))) {
            sub_09cd8e0(layer,0x7ff1eeb5,nullptr,-1);
            if (!action.sub_09c94e0(ac)) action.sub_09c9120();
        }
    }
    action.Update(ac);
    inst=action.GetTransitionDestInstance(ac);
    if (action.sub_09c8910() && inst && (at<U8>(inst,0xf8)&2)) {
        float end=sub_0181d00(c,sub_09b6a20(inst),at<U32>(c,0x84));
        float maxFrame=inst->sub_09b6c50();
        end=maxFrame>0?end/maxFrame:1;
        Unk_Mat44 identity;
        identity.row[0].m=_mm_setr_ps(1,0,0,0);
        identity.row[1].m=_mm_setr_ps(0,1,0,0);
        identity.row[2].m=_mm_setr_ps(0,0,1,0);
        identity.row[3].m=_mm_setr_ps(0,0,0,1);
        inst->GetSnapshot()->sub_09d0110(identity);
        float phase=inst->sub_09e2e50();
        float left=(end-phase)*inst->sub_09b6c90();
        Unk_AnimActionBlend blend={phase,left,3};
        if (auto info=(Unk_AnimActionBlend*)sub_0183460(c,sub_09b6a20(inst))) {
            blend=*info;
            if (blend.m_00>end) blend.m_00=end;
            else if (blend.m_00<phase) blend.m_00=phase;
            if (blend.m_04>left) blend.m_04=left;
        }
        action.sub_09c9210(&blend);
        at<bool>(this,0xb2)=true;
    }
    if (action.m_1c!=1) c->fsm.SetupNextState(&g_157dd80,nullptr,0);
}

static void updateLocoHeading(Locomotion* c)
{
    auto& goal=at<Unk_Vec4>(c,0x1e0);
    auto& dir=at<Unk_Vec4>(c,0x1510);
    auto& rate=at<float>(c,0x1508);
    if (c->vf_148()) {
        dir=goal;
        rate=0;
    } else {
        auto ch=c->GetCharacter();
        float dt=at<float>(at<void*>(ch,0xb0),0x18);
        auto next=sub_01820b0(&rate,ch,&dir,&goal,dt);
        dir.m=unit(_mm_blend_ps(_mm_setzero_ps(),next.m,5),goal.m);
        auto mask=_mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
        if (_mm_movemask_ps(_mm_cmpeq_ps(_mm_and_ps(dir.m,mask),mask))&7) {
            rate=0;
            dir=goal;
        }
    }
    dir.m=unit(dir.m,_mm_set_ss(1));
}
bool npcMpPick(void*,NdGameObject*,const void*,const void*,I32,void*)
    __asm__("_ZN19Unk_MovePerformance11sub_01d00a0EP12NdGameObjectPKvS3_iP17Unk_MpPerformance");

// @func 0x00184d60
void Unk_LocoLocomoting::vf_30()
{
    auto c=(Locomotion*)owner;
    auto ch=c->GetCharacter();
    sub_0869610((Character*)ch);
    updateLocoHeading(c);
    auto& path=at<Unk_PathWaypoints>(c,0x2a0);
    auto& active=at<Unk_LocoMode>(c,0x7c);
    auto& pending=at<Unk_LocoMode>(c,0x88);
    auto tryPerformance=[&] {
        struct { U8 data[0x70]; BoundFrame a,b; U8 tail[16]; } performance;
        if (!npcMpPick(c->performance,(NdGameObject*)ch,&path,(U8*)c+0x1510,active.selected,&performance)) return false;
        c->fsm.SetupNextState(&g_157ddc8,&performance,sizeof(performance));
        return true;
    };
    if (at<bool>(c,0x9e) && at<bool>(c,0x9d)) {
        sub_0172ea0(c,(U8*)c+0xb0,at<bool>(c,0x99),active.selected);
        at<bool>(c,0x9d)=false;
        if (sub_017aef0(c)) {
            if (tryPerformance()) return;
            pending.active=false;
            at<bool>(c,0x99)=true;
            at<__m128>(c,0x14f0)=at<__m128>(ch,0x110);
        }
    }
    sub_017a5a0(c);
    if (!(path.sub_08976f0()>.5f)) return;
    bool check=c->vf_130()?c->current()!=&g_157dc30:c->current()==&g_157dc60;
    if (check && (active.requested!=pending.requested ||
        (I32(active.requested)<=2 && (I32(pending.selected)>2 || pending.strafe!=(at<U32>(c,0xa4)==2))))) return;
    if (pending.active && !slot<bool>(ch,0x880)) tryPerformance();
}
float sub_01823b0(Locomotion*);

// @func 0x001851c0
void Unk_LocoPreparingToStop::OnEnter()
{
    auto c=(Locomotion*)owner;
    auto ch=c->GetCharacter();
    auto ac=anim(ch);
    auto params=sub_09f9630(ac);
    auto skel=slot<U32>(ch,0x2c0,0);
    sub_017de60(c);
    float phase=sub_01823b0(c);
    BoundFrame ref(at<BoundFrame>(ch,0xd0));
    auto& scale=at<float>(params,0xf8);
    scale=1;
    auto entry=sub_09f99e0(ac,at<U32>(c,0x120));
    Locator a,b;
    auto sample=[&](Locator& out,float p) { return sub_09dc5f0(skel,entry,0x76655cc5,&out,false,false,0,p); };
    if (sample(a,phase)) {
        float step=clampPhase(phase+3*locoClip(entry)->field_24)-phase;
        if (step>0 && sample(b,phase+step)) {
            float duration=sub_09dc500(entry)*step;
            if (duration>0) {
                auto vel=UnkQ_Rotate(at<__m128>(ch,0x120),(b.m_pos.m-a.m_pos.m)/_mm_set1_ps(duration));
                auto current=slot<Unk_Vec4>(ch,0x660);
                float speed=locoLength(vel);
                auto project=current.m*unit(vel,_mm_setzero_ps());
                float ratio=speed>0?(_mm_cvtss_f32(project)+_mm_cvtss_f32(UnkV_Splat2(project)))/speed:1;
                scale=ratio>1?1:ratio>.5f?ratio:.5f;
            }
        }
    }
    action.Request(ac,0x41c84248,2,&ref,phase);
    action.sub_09c9120();
    tail[0]=0;
}

// @func 0x00185600
void Unk_LocoPreparingToStop::vf_30()
{
    auto c=(Locomotion*)owner;
    updateLocoHeading(c);
    auto& mode=at<Unk_LocoMode>(c,0x7c);
    if (at<bool>(c,0x9e) && at<bool>(c,0x9d) && !at<bool>(c,0x99)) {
        bool forced=at<U32>(c,0xc0)==1;
        float d=at<float>(c,0x11c);
        if (d<0 || forced || d>at<float>(c,0x110)-at<float>(c,0x114)) {
            U32 id=at<U32>(c,0x120);
            sub_0172ea0(c,(U8*)c+0xb0,false,mode.selected);
            at<bool>(c,0x9d)=false;
            if (id!=at<U32>(c,0x120) && !forced) {
                mode.active=true;
                mode=sub_01752a0(c,&mode,false);
                RECON_ASSERT(mode.selected!=3,"pSelf->m_motionState.m_actualMotionType != kMotionTypeMax",LOCO_FILE,"RequestAnimations",0x1e9d);
                c->fsm.SetupNextState(&g_157dc78,nullptr,0);
                return;
            }
        }
    }
    if (I32(mode.selected)<=2) sub_0175590(c,mode.selected);
    sub_017a5a0(c);
    auto ch=c->GetCharacter();
    auto& scale=at<float>(sub_09f9630(anim(ch)),0xf8);
    scale=sub_0107390(ch,scale,1,.5f);
}

static __m128 locoTurn(__m128 initial,__m128 next)
{
    float cosine=dot(initial,next);
    auto turn=_mm_setr_ps(0,0,0,1);
    if (cosine<.999999f) {
        auto axis=_mm_shuffle_ps(initial,initial,0xc9)*_mm_shuffle_ps(next,next,0xd2)
                 -_mm_shuffle_ps(initial,initial,0xd2)*_mm_shuffle_ps(next,next,0xc9);
        float length=locoLength(axis);
        if (length>1e-5f) {
            float s=sqrtf((1-cosine)*.5f)/length;
            float w=cosine> -1?sqrtf((1+cosine)*.5f):0;
            turn=_mm_blend_ps(axis*_mm_set1_ps(s),_mm_set1_ps(w),8);
        } else if (cosine<0) turn=_mm_setr_ps(0,1,0,0);
    }
    return turn;
}
Unk_Vec4 sub_0c700f0(const Unk_Vec4&,const Unk_Vec4&,const Unk_Vec4&);

// @func 0x001859b0
void Unk_LocoPreparingToStop::vf_38()
{
    auto c=(Locomotion*)owner;
    auto ch=c->GetCharacter();
    auto ac=anim(ch);
    sub_09fbd50(sub_09fad80(ac));
    action.Update(ac);
    auto dest=action.GetTransitionDestInstance(ac);
    if (dest && !tail[0]) {
        auto skel=slot<U32>(ch,0x2c0,0);
        auto entry=dest->sub_09b6a30();
        Locator loc;
        if (sub_09dc5f0(skel,entry,0x76655cc5,&loc,false,false,0,dest->sub_09e2e50())) {
            BoundFrame frame(at<BoundFrame>(ch,0xd0)),predicted(frame);
            float dt=at<float>(at<void*>(ch,0xb0),0x18);
            auto move=sub_0c700f0(Unk_Vec4(at<__m128>(ch,0x230)*_mm_set1_ps(dt)),Unk_Vec4(_mm_setzero_ps()),Unk_Vec4(_mm_set1_ps(.5f)));
            predicted.sub_0a7c000(Unk_Vec4(predicted.GetLocatorWs().m_pos.m+move.m));
            auto inverse=UnkQ_Conj(loc.m_rot.m);
            auto offset=UnkQ_Rotate(inverse,_mm_set1_ps(-at<float>(c,0x200))*loc.m_pos.m);
            auto rot=at<__m128>(&predicted,0x50);
            at<__m128>(&frame,0x40)=at<__m128>(&predicted,0x40)+UnkQ_Rotate(rot,offset);
            at<__m128>(&frame,0x50)=UnkQ_Mul(rot,inverse);
            dest->sub_09e2cc0(frame);
        }
        tail[0]=1;
    }
    if (!at<bool>(c,0x99)) {
        if (at<U32>(c,0xe0)==1) {
            auto& pending=at<Unk_LocoMode>(c,0x88);
            auto& mode=at<Unk_LocoMode>(c,0x7c);
            pending.active=true;
            mode=sub_0178640(c,&mode,&pending,false);
            return;
        }
        if (action.m_1c==1 && !(action.GetAnimPhase(ac)>=at<float>(c,0x118))) return;
    }
    c->fsm.SetupNextState(&g_157dca8,nullptr,0);
}

// @func 0x00188460
void Unk_LocoTurningInPlace::OnEnter()
{
    auto c=(Locomotion*)owner;
    action.Reset();
    auto ch=owner->GetCharacter();
    auto ac=anim(ch);
    auto layer=sub_09fad80(ac);
    sub_0177f00(c,at<float>(sub_09fa7b0(ac),4));
    if (!sub_09ccfd0(layer,0xdbeef61e)) {
        c->fsm.SetupNextState(&g_157dd20,nullptr,0);
        return;
    }
    auto dir=sub_0177400(c);
    auto& frame=at<BoundFrame>(ch,0xd0);
    float angle=directionAngle(dir.m,axisZ(at<__m128>(ch,0x120)));
    float offset=fmodf(fabsf(angle)+45,90)-45;
    auto rot=frame.GetLocatorWs().m_rot;
    float half=(angle<0?-offset:offset)*.01745329252f*.5f;
    auto turn=_mm_setr_ps(0,sinf(half),0,cosf(half));
    turn*=UnkV_RsqrtNR(UnkV_Dot4(turn,turn));
    BoundFrame ref(frame);
    ref.sub_0a7c0a0(Unk_Vec4(UnkQ_Mul(rot.m,turn)));
    at<__m128>(c,0x220)=dir.m;
    at<__m128>(c,0x210)=_mm_setzero_ps();
    c->ref=ref;
    at<__m128>(c,0x290)=dir.m;
    action.Request(ac,0xdbeef61e,1,&frame,-1);
    action.sub_09c9150(nullptr,ref,false);
}

// @func 0x00188940
void Unk_LocoTurningInPlace::vf_38()
{
    auto c=(Locomotion*)owner;
    auto ch=c->GetCharacter();
    if (!ch) return;
    auto ac=anim(ch);
    action.Update(ac);
    auto inst=action.GetTransitionDestInstance(ac);
    bool finished=false;
    if (inst && !at<bool>(this,0xb1)) {
        U32 skeleton=slot<U32>(ch,0x2c0,0);
        auto entry=inst->sub_09b6a30();
        auto& cache=g_1721c50;
        U32 channel=0x76655cc5;
        cache.TryCacheAnim(entry,channel,0,1);
        Locator a,b;
        if (ReadCachedChannel(&cache,skeleton,entry,channel,&a,inst->sub_09e2e50()) &&
            ReadCachedChannel(&cache,skeleton,entry,channel,&b,1))
            finished=locoLength(b.m_pos.m-a.m_pos.m)<.1f && _mm_cvtss_f32(UnkV_Dot4(a.m_rot.m,b.m_rot.m))>.999f;
    }
    if (action.m_1c!=1 || finished) {
        c->fsm.SetupNextState(&g_157dd20,nullptr,0);
        return;
    }
    if (action.sub_09c8910() && inst) {
        float phase=inst->sub_09e2e50();
        float left=(1-phase)*inst->sub_09b6c90();
        Unk_AnimActionBlend blend={phase,left,3};
        if (auto info=(Unk_AnimActionBlend*)sub_0183460(c,sub_09b6a20(inst))) {
            blend=*info;
            if (blend.m_00>1) blend.m_00=1;
            else if (blend.m_00<phase) blend.m_00=phase;
            if (blend.m_04>left) blend.m_04=left;
        }
        action.sub_09c9210(&blend);
        at<bool>(this,0xb2)=true;
    }
    auto data=sub_086a4d0((Character*)ch);
    if (!at<bool>(data,0x94)) return;
    BoundFrame out;
    if (!action.sub_09c8e80(ac,&out)) return;
    float dt=at<float>(at<void*>(ch,0xb0),0x18);
    float rate=at<float>(data,0x98);
    float t=rate*dt;
    auto decay=_mm_set1_ps(1/(1+t+.48f*t*t+.235f*t*t*t));
    auto& velocity=at<__m128>(c,0x210);
    auto goal=at<__m128>(c,0x1f0);
    auto error=at<__m128>(c,0x220)-goal;
    auto move=_mm_set1_ps(dt)*(velocity+error*_mm_set1_ps(rate));
    velocity=decay*(velocity-move*_mm_set1_ps(rate));
    auto smoothed=goal+decay*(error+move);
    auto initial=at<__m128>(c,0x290);
    auto yaw=[](__m128 v){ return atan2f(_mm_cvtss_f32(v),_mm_cvtss_f32(UnkV_Splat2(v))); };
    float base=yaw(initial);
    float d=fmodf(yaw(smoothed)-base,6.283185307f);
    if (d< -3.141592654f) d+=6.283185307f;
    if (d>3.141592654f) d-=6.283185307f;
    float limit=at<float>(data,0x9c)*.01745329252f;
    float angle=fmodf((base+(d>limit?limit:d< -limit?-limit:d))*57.29578f,360);
    if (angle< -180) angle+=360;
    if (angle>180) angle-=360;
    angle*=.01745329252f;
    auto next=_mm_setr_ps(sinf(angle),0,cosf(angle),0);
    auto turn=locoTurn(initial,next);
    BoundFrame ref(c->ref);
    at<__m128>(&ref,0x50)=UnkQ_Mul(turn,at<__m128>(c,0x280));
    if (action.sub_09c8f10(ac,ref)) at<__m128>(c,0x220)=next;
}


// @func 0x001823b0
float sub_01823b0(Locomotion* c)
{
    auto& end=at<float>(c,0x118);
    auto& id=at<U32>(c,0x120);
    if (end<=0 || !id) return 0;
    auto ch=c->GetCharacter();
    auto entry=sub_09f99e0(anim(ch),id);
    auto& stopping=at<bool>(c,0x99);
    auto& total=at<float>(c,0x110);
    auto& scale=at<float>(c,0x200);
    if (stopping && entry && at<float>(c,0xf74)>total*scale && end>0) {
        slot<U32>(ch,0x2c0,0);
        g_1721c50.TryCacheAnim(entry,0x14643f16,0,end);
        g_1721c50.TryCacheAnim(entry,0x2195b1f1,0,end);
        slot<Unk_Vec4>(c->GetCharacter(),0x890);
        Unk_LocoPoseQuery query;
        Locator a={},b={};
        query.setup(ch,scale,0,a,b);
        at<float>(query.bytes,4)=end;
        for (int i=0;i<2;i++) {
            U8* joint=query.bytes+0x90+i*0x30;
            joint[1]=1;
            at<__m128>(joint,0x10)=at<__m128>(ch,0xa00+i*16);
            at<__m128>(joint,0x20)=at<__m128>(ch,0xa20+i*16);
        }
        float phase=sub_09e7ec0(entry,&query,nullptr);
        if (phase>=0) return phase;
    }
    float phase=at<float>(c,0x1504);
    if (!entry || (!stopping && !(phase<0))) return phase>end?end:phase>0?phase:0;
    auto goal=stopping?at<__m128>(c,0x14f0):waypoint(c,locoPointCount((U8*)c+0x2a0)-1);
    float d=locoLength(at<__m128>(ch,0x110)-goal);
    if (d>total) return 0;
    if (d<total-at<float>(c,0x114)) return end;
    return sub_0182a20(c,entry,d,1,0,end,1,scale);
}

// @func 0x00179320
bool sub_0179320(Locomotion* c,const Unk_Vec4* movement)
{
    auto ch=c->GetCharacter();
    auto tuning=sub_0869610((Character*)ch);
    auto ac=anim(ch);
    auto layer=ac?sub_09fad80(ac):nullptr;
    auto settings=ac?(void*)sub_09fa790(ac):nullptr;
    auto overlays=ac?at<void*>(ac,0x48):nullptr;
    auto data=sub_09fa7b0(ac);
    if (!overlays) return false;
    sub_0177f00(c,at<float>(data,4));
    sub_01780c0(c,at<float>(at<void*>(settings,0x10),4));
    if (!sub_09ccfd0(layer,0xed2325dd)) {
        sub_09cd890(layer);
        at<BoundFrame>(ch,0xd0).GetLocatorWs();
        char error[256];
        sub_006dc00(error,"Can't find step transition in state '%s'\n","");
        return false;
    }
    auto begin=sub_09f99e0(ac,0xe4706551);
    auto cycle=sub_09f99e0(ac,0xed2325dd);
    auto end=sub_09f99e0(ac,0x6e2315c4);
    U32 skel=slot<U32>(ch,0x2c0,0);
    float distance=locoLength(UnkQ_InvRotate(at<__m128>(ch,0x120),_mm_blend_ps(_mm_setzero_ps(),movement->m,5)));
    Unk_AnimJointSqt sample;
    auto read=[&](Unk_9f99e0_Entry* entry){ return sub_09dc5a0(skel,entry,0x76655cc5,&sample,false,false,0,1); };
    read(cycle);
    auto stride=locoLength(sample.m_trans.m);
    bool start=read(begin);
    auto transitions=start?sample.m_trans.m:_mm_setzero_ps();
    if (read(end)) transitions+=sample.m_trans.m;
    auto& count=at<float>(c,0x204);
    count=0;
    if (stride<.01f) stride=1;
    float length=locoLength(transitions);
    float maxScale=at<float>(tuning,0x7c);
    maxScale=maxScale>1?maxScale:1;
    while (distance>maxScale*(length+stride*count)) ++count;
    float scale=distance/(length+stride*count);
    sub_01782f0(c,start,scale>maxScale?maxScale:scale>.5f?scale:.5f);
    return true;
}


// @func 0x00176120
void Unk_LocomotionCtrl::vf_d0(void* pathData,void* request,I32 mode,I32 flag)
{
    if (status!=2) return;
    auto ch=GetCharacter();
    auto forward=axisZ(at<__m128>(ch,0x120));
    Unk_Vec4 dir(vf_130() || current()==&g_157dc60?at<__m128>(this,0x1510):forward);
    if (!state() || !state()->vf_68(pathData,request,bool(U8(flag)),&dir)) return;
    at<I32>(this,0xa4)=mode;
    at<Unk_Vec4>(this,0x14d0)=dir;
    slot<void>(ch,0xae8,(U8*)this+0x2a0,pathData);
    sub_0172210(this,(Unk_PathWaypoints*)pathData);
    if (U8(flag)==at<U8>(this,0x9e)) {
        if (current()==&g_157dd80) {
            auto& pending=at<Unk_LocoMode>(this,0x88);
            pending=sub_01752a0(this,&pending,false);
        }
    } else {
        locoPointCount(pathData);
        at<U8>(this,0x9e)=flag;
    }
    auto& active=requests[1];
    if (current()==&g_157dc30) {
        auto actor=GetCharacter();
        sub_086a4d0((Character*)actor);
        if (active.kind==1) return;
        int n=locoPointCount((U8*)this+0x2a0);
        if (n<2 || n>64) return;
        auto delta=at<__m128>(actor,0x110)-waypoint(this,n-1);
        if (!(fabsf(_mm_cvtss_f32(_mm_shuffle_ps(delta,delta,0x55)))>2) &&
            !(horizontalLength(delta)>(active.distance>.3f?active.distance:.3f))) return;
    }
    memcpy((U8*)this+0xb0,request,25);
    at<bool>(this,0x9d)=true;
    if (at<U32>(this,0xc0)!=1 || vf_148() || locoPointCount(pathData)!=2) return;
    auto pos=at<BoundFrame>(GetCharacter(),0xd0).GetLocatorWs().m_pos;
    auto delta=at<__m128>(pathData,0x20)-pos.m;
    if (active.distance>=horizontalLength(delta)) return;
    auto facing=(at<U8>(this,0xc8)&1)?at<__m128>(this,0x1f0):axisZ(at<__m128>(this,0xb0));
    if (!(dot(unit(delta,facing),facing)>=cosf(1.30899694f))) {
        at<U32>(this,0xc0)=0;
        if (!at<U8>(&active,0)) at<U8>(&active,0)=1;
    }
}
#include "unk/msg.h"
U32 locoMaxNodeSize(const Unk_AnimNodeLibrary*) __asm__("_ZNK19Unk_AnimNodeLibrary14GetMaxNodeSizeEv");

// @func 0x001768b0
U32 sub_01768b0(Locomotion* c,bool immediate)
{
    if (at<U32>(c,0xe0)==1) return 0;
    U32 n=locoPointCount((U8*)c+0x2a0);
    if (n>64) n=0;
    if (n<=1 && !immediate) return 0;
    auto ch=c->GetCharacter();
    auto ac=ch?anim(ch):nullptr;
    auto overlays=ac?at<Unk_AnimOverlay**>(ac,0x48):nullptr;
    if (!overlays) return 0;
    auto settings=(const Unk_AnimStateDesc*)sub_09fa790(ac);
    if (!settings || !settings->m_10) return 0;
    auto inst=sub_09fbd30(sub_09fad80(ac));
    auto pos=at<__m128>(ch,0x110);
    auto target=sub_086a770(ch);
    auto goal=at<__m128>(c,0x1f0);
    auto point=pos;
    if (!immediate) {
        point=waypoint(c,n-1);
        goal=unit(target.m-point,goal);
    }
    auto forward=axisZ(at<__m128>(ch,0x120));
    bool close=n==2 && at<float>(c,0xf74)>locoLength(pos-point);
    auto path=immediate?forward:point-waypoint(c,n-2);
    auto facing=c->vf_148()?goal:unit(close?forward:path,at<__m128>(c,0x1510));
    if (immediate) facing=forward;
    float angle=atan2f(_mm_cvtss_f32(facing),_mm_cvtss_f32(UnkV_Splat2(facing)))*57.29578f;
    auto& previous=at<float>(c,0x128);
    if (at<U32>(c,0x120) && fabsf(angle-previous)<5) angle=previous;
    auto radians=angle*.01745329252f;
    auto dir=_mm_setr_ps(sinf(radians),0,cosf(radians),0);
    if (!(at<U8>(c,0xe8)&1)) goal=axisZ(at<__m128>(c,0xd0));
    float diff=directionAngle(goal,dir);
    auto id=sub_0177fe0(c,diff);
    at<U32>(c,0x124)=id;
    previous=angle;
    auto desc=*settings;
    alignas(16) U8 local[0x70];
    memcpy(local,settings->m_10,sizeof(local));
    at<float>(local,0x30)=diff;
    desc.m_10=(const Unk_AnimStateDescSub*)local;
    auto transition=sub_09e39c0(inst,0x41c84248,&desc);
    if (!transition) return 0;
    auto record=at<Unk_AnimTreeKeyRecord*>((void*)transition,0x20);
    if (!record || !(at<U8>(record,0x68)&2)) return 0;
    ScopedTempAllocator temp("",0,"");
    Unk_AnimStateSnapshot snapshot;
    at<U64>(&snapshot,0x70)=0;
    at<U8>(&snapshot,0x9c)=0;
    U32 size=locoMaxNodeSize(&g_172a850)<<7;
    auto memory=::operator new[](size);
    Unk_SnapshotNodeHeap heap;
    heap.Init(memory,size,64,0x4d2);
    memset(&snapshot,0,0x70);
    snapshot.m_pHeap=&heap;
    auto table=(const Unk_AnimTable*)sub_09f9640(ac);
    auto tree=(const Unk_AnimTreeTable*)sub_09f9660(ac);
    snapshot.SnapshotAnimState(record,tree,*overlays,nullptr,table,settings);
    return at<U32>(&snapshot,0x78);
}

const char* sub_0874c40(U32,bool);

// @func 0x00178640
Unk_LocoMode sub_0178640(LocoOwner* owner,const Unk_LocoMode* previous,const Unk_LocoMode* pending,bool force)
{
    auto c=(Locomotion*)owner;
    auto ch=c->GetCharacter();
    auto ac=anim(ch);
    auto layer=sub_09fad80(ac);
    auto data=sub_09fa7b0(ac);
    auto mode=sub_01752a0(c,pending,false);
    U32 mt=mode.selected;
    bool sameOverlay=true,sameStrafe=true;
    if (mode.active) {
        RECON_ASSERT(mt!=3,"resultingMotionState.m_actualMotionType != kMotionTypeMax",LOCO_FILE,"ChangeMotionState",0xa7b);
        RECON_ASSERTF(c->types[mt],"m_pCurMoveSets[resultingMotionState.m_actualMotionType]",LOCO_FILE,"ChangeMotionState",0xa7c,
                      "[%s] No valid move set for for motion type '%s'",slot<const char*>(ch,0x30),sub_0874c40(mt,false));
        auto overlays=ac?at<Unk_AnimOverlays*>(ac,0x48):nullptr;
        if (overlays) sameOverlay=overlays->IsOverlaySet(at<U32>(c->types[mt],0x18));
        ApplyMoveSet(c,c->types[mt]);
        Unk_Vec4 delta(_mm_setr_ps(0,0,1,0));
        int n=locoPointCount((U8*)c+0x2a0);
        if (n>=2 && n<=64) delta.m=_mm_blend_ps(waypoint(c,n-1)-at<__m128>(ch,0x110),_mm_setzero_ps(),10);
        if (sub_0179060(c,&delta,mt,force)) {
            sub_0172ea0(c,(U8*)c+0xb0,false,mt);
            at<bool>(c,0x9d)=false;
            at<float>(c,0x1508)=0;
            at<__m128>(c,0x1510)=unit(at<__m128>(c,0x1e0),_mm_set_ss(1));
            sub_01779a0(c);
            auto dir=sub_0177400(c);
            if (!at<U32>(c,0xe0)) {
                auto actor=c->GetCharacter();
                float d=dot(axisZ(at<__m128>(actor,0x120)),dir.m);
                float angle=acosf(d>1?1:d< -1?-1:d)*57.29578f;
                if (fabsf(angle)>=at<float>(sub_086a4d0((Character*)actor),8)) {
                    mode.active=false;
                    c->fsm.SetupNextState(&g_157dd98,nullptr,0);
                    return mode;
                }
            }
            SetMoveModeOverlay(c,mt);
            mode.active=sub_0179320(c,&delta);
            at<bool>(c,0x9b)=true;
            return mode;
        }
        sameStrafe=sub_0175590(c,mt);
    }
    if (!force && previous->requested==mode.requested && previous->selected==mt &&
        sameOverlay && previous->active==mode.active && sameStrafe) return mode;
    mode.strafe=mode.active && at<U32>(c,0xa4)==2 && c->CanStrafe(mt);
    if (!sub_09ccfd0(layer,mode.active?0xb7ad9b2:0x41c84248)) return *previous;
    if (mode.active) SetMoveModeOverlay(c,mt);
    sub_0177f00(c,at<float>(data,4));
    auto& goal=at<Unk_Vec4>(c,0x1e0);
    auto& direction=at<Unk_Vec4>(c,0x1510);
    auto& rate=at<float>(c,0x1508);
    if (previous->active) {
        auto actor=c->GetCharacter();
        float dt=at<float>(at<void*>(actor,0xb0),0x18);
        auto next=sub_01820b0(&rate,actor,&direction,&goal,dt);
        direction.m=unit(_mm_blend_ps(_mm_setzero_ps(),next.m,5),goal.m);
        auto mask=_mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
        if (_mm_movemask_ps(_mm_cmpeq_ps(_mm_and_ps(direction.m,mask),mask))&7) {
            rate=0;
            direction=goal;
        }
    } else {
        direction=goal;
        rate=0;
    }
    direction.m=unit(direction.m,_mm_set_ss(1));
    sub_01779a0(c);
    struct {
        bool valid;
        U32 id;
        BoundFrame from,to;
        Unk_AnimActionBlend* blend;
    } custom={};
    static_assert(sizeof(custom)==0xe0,"custom start argument size");
    if (!mode.active) {
        int n=locoPointCount((U8*)c+0x2a0);
        sub_0172ea0(c,(U8*)c+0xd0,n<2 || n>64,mt);
        c->fsm.SetupNextState(&g_157dc30,nullptr,0);
    } else if (previous->active) {
        sub_0172ea0(c,(U8*)c+0xd0,c->requests[1].kind==1,mt);
        sub_01781a0(c,&mode);
    } else if (slot<bool>(ch,0xa00,(U8*)c+0x2a0,mt,c->vf_148(),&custom) && custom.valid) {
        c->fsm.SetupNextState(&g_157dc90,&custom,sizeof(custom));
    } else {
        RECON_ASSERT(mt!=3,"resultingMotionState.m_actualMotionType != kMotionTypeMax",LOCO_FILE,"ChangeMotionState",0xaed);
        c->fsm.SetupNextState(&g_157dc78,nullptr,0);
    }
    return mode;
}

Unk_Vec4 sub_0cd19b0(const Unk_Vec4&,const Unk_Vec4&,const Unk_Vec4&);
bool sub_0c6e5d0(const Unk_Vec4&);
extern float g_151a128;
static __m128 locoBlendTurn(__m128 adjustment,float dt)
{
    Unk_Vec4 identity(_mm_setr_ps(0,0,0,1));
    return sub_0cd19b0(identity,Unk_Vec4(adjustment),Unk_Vec4(_mm_set1_ps(clampPhase(dt*g_151a128)))).m;
}
static __m128 locoFacing(const U8* data,__m128 rotation)
{
    float angle=at<float>((void*)data,0x58)*.01745329252f;
    return UnkQ_InvRotate(rotation,_mm_setr_ps(sinf(angle),0,cosf(angle),0));
}

// @func 0x0017e850
bool Unk_LocomotionCtrl::vf_180(Unk_AnimStateInstance* inst,const Locator* base,Locator* out)
{
    auto ch=GetCharacter();
    if (!inst || !ch) return false;
    auto data=sub_09e2d30(inst);
    if (!data || !vf_130() || (at<U16>(inst,0xf8)&0x8038)) return false;
    auto skeleton=slot<U32>(ch,0x2c0,0);
    auto entry=inst->sub_09b6a30();
    bool flag=at<U8>(inst,0x12c)&1;
    float start=sub_09e2e70(inst),end=inst->sub_09e2e50();
    auto sample=[&](U32 channel,Locator& loc,float phase){
        return sub_09dc5f0(skeleton,entry,channel,&loc,flag,false,0,phase);
    };
    Locator a,b,first,last;
    __m128 motion;
    if (sample(0xdaed7278,a,start) && sample(0xdaed7278,b,end) &&
        sample(0x76655cc5,first,start) && sample(0x76655cc5,last,end)) {
        auto from=first.m_pos.m+UnkQ_Rotate(first.m_rot.m,a.m_pos.m);
        auto to=last.m_pos.m+UnkQ_Rotate(last.m_rot.m,b.m_pos.m);
        motion=UnkQ_InvRotate(UnkQ_Mul(first.m_rot.m,a.m_rot.m),to-from);
    } else motion=UnkQ_InvRotate(base->m_rot.m,out->m_pos.m-base->m_pos.m);
    auto desired=locoFacing(data,base->m_rot.m);
    auto turn=locoTurn(unit(motion,desired),desired);
    float dt=at<float>(at<void*>(ch,0xb0),0x18);
    auto q=UnkQ_Mul(base->m_rot.m,locoBlendTurn(turn,dt));
    auto local=UnkQ_InvRotate(base->m_rot.m,out->m_pos.m-base->m_pos.m);
    auto rot=UnkQ_Mul(UnkQ_Conj(base->m_rot.m),out->m_rot.m);
    out->m_pos.m=base->m_pos.m+UnkQ_Rotate(q,local);
    out->m_rot.m=UnkQ_Mul(q,rot);
    return true;
}

// @func 0x0017f110
bool Unk_LocomotionCtrl::CalculateProceduralApRef(Unk_AnimStateInstance* inst)
{
    if (!inst) return true;
    auto data=sub_09e2d30(inst);
    if (!data) return false;
    if (!state()->vf_80(inst)) return true;
    auto ch=GetCharacter();
    if (!ch) return false;
    auto& frame=inst->sub_09e2d40();
    auto rotation=at<__m128>((void*)&frame,0x50);
    auto chRot=at<__m128>(ch,0x120);
    auto offset=at<__m128>((void*)&frame,0x40)-at<__m128>(ch,0x110);
    auto motion=sub_09e6500(inst).m_pos.m;
    U32 id=0xdaed7278;
    Unk_AnimEvalResult result;
    if (inst->sub_09b6a50(&id,1,&result,false,nullptr,false)&1)
        motion=axisZ(inst->sub_09b6d40(id).m_rot.m);
    auto desired=_mm_blend_ps(locoFacing(data,rotation),_mm_setzero_ps(),10);
    auto turn=locoTurn(unit(_mm_blend_ps(motion,_mm_setzero_ps(),10),desired),desired);
    float dt=at<float>(at<void*>(ch,0xb0),0x18);
    if (dt<=0) return true;
    auto local=UnkQ_InvRotate(chRot,offset);
    auto relative=UnkQ_Mul(UnkQ_Conj(chRot),rotation);
    auto q=UnkQ_Mul(locoBlendTurn(turn,dt),at<__m128>(ch,0x120));
    q*=UnkV_RsqrtNR(UnkV_Dot4(q,q));
    BoundFrame adjusted(frame);
    at<__m128>(&adjusted,0x40)=at<__m128>(ch,0x110)+UnkQ_Rotate(q,local);
    at<__m128>(&adjusted,0x50)=UnkQ_Mul(q,relative);
    auto world=adjusted.GetLocatorWs().m_rot.m;
    adjusted.sub_0a7c0a0(Unk_Vec4(world*UnkV_RsqrtNR(UnkV_Dot4(world,world))));
    auto final=adjusted.GetLocatorWs();
    auto bad=[](__m128 v){
        auto mask=_mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
        return _mm_movemask_ps(_mm_cmpeq_ps(_mm_and_ps(v,mask),mask));
    };
    RECON_ASSERT(!(bad(final.m_pos.m)&7) && !bad(final.m_rot.m),"IsFinite(procApRef)",LOCO_FILE,"CalculateProceduralApRef",0x1359);
    RECON_ASSERT(sub_0c6e5d0(at<Unk_Vec4>(&adjusted,0x50)),"IsNormal(procApRef.GetRotationPs())",LOCO_FILE,"CalculateProceduralApRef",0x135a);
    inst->sub_09e2cc0(adjusted);
    return true;
}

static Unk_AnimActionBlend stepBlend(Locomotion* c,Unk_AnimStateInstance* inst,float speed)
{
    float phase=inst->sub_09e2e50();
    float left=(1-phase)*inst->sub_09b6c90()/speed;
    Unk_AnimActionBlend blend={phase,left,3};
    if (auto info=(Unk_AnimActionBlend*)sub_0183460(c,sub_09b6a20(inst))) {
        blend=*info;
        if (blend.m_00>1) blend.m_00=1;
        else if (blend.m_00<phase) blend.m_00=phase;
        if (blend.m_04>left) blend.m_04=left;
    }
    return blend;
}

// @func 0x00187c60
void Unk_LocoEndingAStep::vf_38()
{
    auto c=(Locomotion*)owner;
    auto ch=c->GetCharacter();
    auto ac=anim(ch);
    auto skeleton=slot<U32>(ch,0x2c0,0);
    auto params=sub_09f9630(ac);
    auto& action=c->action;
    action.Update(ac);
    if (action.sub_09c8910()) {
        auto inst=action.GetTransitionDestInstance(ac);
        auto entry=inst?inst->sub_09b6a30():nullptr;
        if (!entry) action.Reset();
        else {
            Unk_AnimJointSqt start,end;
            sub_09dc5a0(skeleton,entry,0x76655cc5,&start,false,false,0,inst->sub_09e2e50());
            sub_09dc5a0(skeleton,entry,0x76655cc5,&end,false,false,0,1);
            auto offset=UnkQ_InvRotate(start.m_rot.m,end.m_trans.m-start.m_trans.m);
            auto relative=UnkQ_Mul(UnkQ_Conj(start.m_rot.m),end.m_rot.m);
            auto inverse=UnkQ_Conj(end.m_rot.m);
            auto correction=UnkQ_Rotate(inverse,_mm_setzero_ps()-end.m_trans.m);
            auto rotation=at<__m128>(ch,0x120);
            auto point=at<__m128>(ch,0x110)+UnkQ_Rotate(rotation,offset);
            auto finalRot=UnkQ_Mul(rotation,relative);
            auto target=sub_086a770(ch);
            auto desired=sub_0c6e0b0(Unk_Vec4(target.m-at<__m128>(ch,0x110)));
            auto makeFrame=[&](BoundFrame& frame,__m128 q) {
                at<__m128>(&frame,0x40)=point+UnkQ_Rotate(q,correction);
                at<__m128>(&frame,0x50)=UnkQ_Mul(q,inverse);
            };
            BoundFrame goal(at<BoundFrame>(ch,0xd0)),natural(at<BoundFrame>(ch,0xd0));
            makeFrame(goal,desired.m);
            makeFrame(natural,finalRot);
            auto loc=natural.GetLocatorWs();
            auto bad=[](__m128 v){
                auto mask=_mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
                return _mm_movemask_ps(_mm_cmpeq_ps(_mm_and_ps(v,mask),mask));
            };
            RECON_ASSERT(!(bad(loc.m_pos.m)&7) && !bad(loc.m_rot.m),"IsFinite(naturalApRef)",LOCO_FILE,"UpdateStatus",0x2135);
            RECON_ASSERT(sub_0c6e5d0(at<Unk_Vec4>(&natural,0x50)),"IsNormal(naturalApRef.GetRotationPs())",LOCO_FILE,"UpdateStatus",0x2136);
            inst->sub_09e2cc0(natural);
            auto blend=stepBlend(c,inst,at<float>(params,0xf8));
            action.sub_09c9150(&blend,goal,true);
        }
    }
    if (action.m_1c!=1) {
        at<bool>(c,0x7c)=false;
        at<float>(c,0x204)=0;
        c->fsm.SetupNextState(&g_157dd20,nullptr,0);
    }
}

struct Unk_LegRaycaster;
const U8* sub_07bb780(Unk_LegRaycaster*,U32,float);
void sub_09e2e60(Unk_AnimStateInstance*,float);
static float locoApproach(float current,float target,float step)
{
    float delta=target-current;
    return current+(delta< -step?-step:delta>step?step:delta);
}

// @func 0x0017ba10
void sub_017ba10(Locomotion* c)
{
    auto ch=c->GetCharacter();
    auto rays=slot<Unk_LegRaycaster*>(ch,0x680);
    if (!rays || sub_0870fc0((Process*)ch)) return;
    auto ac=anim(ch);
    auto data=sub_09fa7b0(ac);
    bool grounded=slot<bool>(ch,0x880);
    auto normal=slot<Unk_Vec4>(ch,0x890);
    auto foot=[&](U32 i) {
        auto hit=sub_07bb780(rays,i,-1);
        return at<BoundFrame>((void*)hit,0x10).GetLocatorWs().m_rot;
    };
    auto left=foot(0),right=foot(1);
    auto up=_mm_setr_ps(0,1,0,0);
    float y=dot(normal.m,up);
    bool slope=y<=.99f || dot(axisZ(left.m),up)<=.99f || dot(axisZ(right.m),up)<=.99f;
    bool moving=c->vf_130();
    auto control=anim(ch);
    auto layer=control?(Unk_AnimStateLayer*)sub_09fade0(control):nullptr;
    bool blocked=false;
    if (layer) {
        switch (sub_09cd890(layer)) {
        case 0x15a735ce: case 0x2d3d9d53: case 0x40f01a71:
        case 0xa2a8fae2: case 0xc07520cf: case 0xecd43471:
        case 0xacaa310: case 0xdd679d05: case 0xdeadd58a:
            blocked=true;
        }
    }
    U32 id=0;
    Unk_9f99e0_Entry* entry=nullptr;
    auto& frame=at<BoundFrame>(ch,0xd0);
    if (grounded && slope && moving && !blocked && !g_15761d0[0xc7]) {
        auto uphill=unit(_mm_blend_ps(normal.m*_mm_set1_ps(-y),_mm_setzero_ps(),10),up);
        auto forward=axisZ(at<BoundFrame>(c->GetCharacter(),0xd0).GetLocatorWs().m_rot.m);
        auto params=sub_09f9630(ac);
        auto& amount=at<float>(params,0xd4);
        auto& direction=at<float>(params,0xd8);
        if (fabsf(dot(forward,uphill))>.7f) {
            amount=locoApproach(amount,1,.1f);
            auto parent=at<BoundFrame>(c->GetCharacter(),0xd0).GetParentSpace();
            float d=dot(UnkQ_Rotate(parent->m_rot.m,at<__m128>(c,0x1e0)),uphill);
            direction=d<0?-1:d==0?0:1;
            id=direction>0?0x96a909b7:0x4637df7b;
            entry=sub_09f99e0(ac,id);
            if (!entry) id=0;
        } else {
            amount=locoApproach(amount,0,.1f);
            direction=locoApproach(direction,0,.1f);
        }
    }
    float incline=0;
    if (!entry && moving) {
        frame.GetParentSpace();
        auto local=UnkQ_InvRotate(frame.GetLocatorWs().m_rot.m,normal.m);
        incline=asinf(_mm_cvtss_f32(UnkV_Splat2(local)))*57.29578f;
    }
    auto& angle=at<float>(data,0x60);
    float t=2*GetProcessDeltaTime();
    angle=(1-t)*angle+t*incline;
    auto simple=sub_09f9d20(ac,0x1c72996e);
    if (!simple) return;
    auto& weight=at<float>(c,0x14e8);
    weight=slot<float>(simple,8);
    auto inst=sub_09b5ef0(simple);
    bool start=!(entry && inst);
    bool change=!start && at<U32>(inst,0x68)!=entry->field_18;
    float target=start?0:1;
    float step=(target>weight?5:3)*GetProcessDeltaTime();
    weight=locoApproach(weight,target,step>0?step:0);
    if (sub_09c6e50((AnimLayer*)simple)!=weight) {
        if (inst && slot<float>(simple,8)>=1 && target<=0 && c->current()==&g_157dd80) {
            float phase=sub_09e0140(inst);
            auto main=ac?sub_09fad80(ac):nullptr;
            if (auto active=main?sub_09fbd50(main):nullptr) sub_09e2e60(active,phase);
        }
        sub_09f5120((AnimLayer*)simple, weight, 0, 1);
    }
    if (entry && ((start && weight==0) || change)) {
        Unk_AnimSimplePlayParams params;
        params.m_14=1;
        if (change) params.m_08=.5f;
        sub_09e1050(simple,id,&params);
        if (start) sub_09f5120((AnimLayer*)simple, 0, 0, 1);
    }
}

void npcMpKick(void*,NdGameObject*,const Unk_Vec4&)
    __asm__("_ZN19Unk_MovePerformance19KickContactRayCastsEP12NdGameObjectRK8Unk_Vec4");
static float locoDotXZ(__m128 a,__m128 b)
{
    auto product=a*b;
    return _mm_cvtss_f32(product)+_mm_cvtss_f32(UnkV_Splat2(product));
}
// PostRootLocatorUpdate: project onto the path without backing up to an earlier segment.

// @func 0x0017d100
void Unk_LocomotionCtrl::CtrlVf50()
{
    auto ch=GetCharacter();
    auto pos=at<Unk_Vec4>(ch,0x110);
    auto previous=at<__m128>(ch,0x950);
    auto& points=at<Unk_PathWaypoints>(this,0x2a0);
    U32 n=locoPointCount(&points);
    if (n>64) n=0;
    auto& remaining=at<float>(this,0x11c);
    if (at<bool>(this,0x9e) && n>=2) {
        auto& segment=at<I32>(this,0x6b0);
        float along=0,best=FLT_MAX,progress=0;
        int count=locoPointCount(&points);
        for (I32 i=0;i+1<count && count<=64;i++) {
            auto start=waypoint(this,i);
            auto delta=waypoint(this,i+1)-start;
            auto offset=pos.m-start;
            float sq=dot(delta,delta);
            float t=sq<FLT_EPSILON?0:clampPhase(dot(offset,delta)/sq);
            float distance=locoLength(offset-delta*_mm_set1_ps(t));
            float length=locoLength(delta);
            if (i>=segment && distance<best) {
                best=distance;
                progress=along+length*t;
                segment=i;
            }
            along+=length;
        }
        float length=points.sub_08976f0();
        remaining=length-progress;
        if (length>at<float>(sub_086a4d0((Character*)ch),0x54))
            at<Unk_Vec4>(this,0x1e0)=sub_0175c70(this,&pos,segment);
    } else remaining=-1;
    if (!vf_150()) {
        sub_017de60(this);
        sub_017e260(this);
    }
    auto state=current();
    if ((state==&g_157dc78 || state==&g_157dc90 || state==&g_157dd80) && n>=2 && at<bool>(this,0x9e)) {
        npcMpKick(performance,(NdGameObject*)ch,at<Unk_Vec4>(this,0x1510));
        Unk_Vec4 goal(waypoint(this,n-1));
        auto delta=goal.m-pos.m;
        auto velocity=slot<Unk_Vec4>(ch,0x660);
        bool reachable=!Unk_LocomotionCtrl::vf_218(&goal);
        bool turning=vf_138() || reachable;
        bool stalled=n==2 && !(locoDotXZ(delta,velocity.m)>.1f);
        bool stop=stalled && !turning;
        auto& pending=at<Unk_LocoMode>(this,0x88);
        auto threshold=at<float>(this,0xf74);
        if (at<U32>(this,0xe0)) {
            if (n==2) {
                auto travel=unit(pos.m-previous,_mm_setzero_ps());
                if (locoDotXZ(goal.m-previous,travel)!=0 && locoDotXZ(delta,travel)<.05f && threshold>remaining)
                    stop=true;
                if (stop) {
                    if (status==2) {
                        at<U32>(this,0x12c)=0;
                        at<float>(this,0x130)=0;
                        status=3;
                        at<U32>(this,0x2a0)=0;
                    }
                    if (!at<bool>(this,0x7c))
                        RECON_ASSERT(false,"false",LOCO_FILE,"PostRootLocatorUpdate",0x1216);
                    fsm.SetupNextState(&g_157dc60,nullptr,0);
                }
            }
        } else {
            float last=locoLength(goal.m-waypoint(this,n-2));
            float limit=(at<float>(this,0x110)-at<float>(this,0x114))*at<float>(this,0x200);
            float brake=at<float>(this,0x1500)+.015f;
            if (limit-threshold>last) {
                if (n>2) return;
                brake=limit;
            }
            if (limit>=remaining) pending.active=false;
            else if (brake>=remaining && !slot<bool>(ch,0x880)) {
                auto actor=GetCharacter();
                auto dir=at<__m128>(this,0x1e0);
                auto v=slot<Unk_Vec4>(actor,0x660);
                if (at<bool>(this,0x9c)) at<bool>(this,0x9c)=false;
                else if (stop || (n<3 && dot(dir,unit(v.m,axisZ(at<__m128>(actor,0x120))))>=.85f))
                    pending.active=false;
            }
            if (!turning && stalled && pending.active) {
                at<bool>(this,0x99)=true;
                at<Unk_Vec4>(this,0x14f0)=pos;
                pending.active=false;
            }
        }
    }
    fsm.sub_0c02960();
    at<bool>(this,0x9c)=false;
}

U32 sub_0866ec0(U32);
Unk_AnimOverlay* sub_09f8ac0(void*);

// @func 0x00174120 sym=_Z11sub_0174120P24Unk_AnimActionControllerb
bool sub_0174120(LocoOwner* owner,bool all)
{
    auto c=(Locomotion*)owner;
    auto ch=c->GetCharacter();
    auto ac=anim(ch);
    auto layers=at<Unk_AnimOverlays*>(ac,0x48);
    U32 count=sub_08682b0(ch);
    for (;;) {
        void* set=nullptr;
        U32 type=0,index=0;
        for (;index<count;index++) {
            auto def=at<U8*>(ch,0x998+index*8);
            auto group=def?at<U8*>(def,0x30):nullptr;
            if (!group) continue;
            for (type=0;type<3;type++) {
                set=sub_017b360(group+type*16);
                if (set) break;
            }
            if (set) break;
        }
        if (!set) return true;
        U32 mt=sub_0866ec0(type);
        float* distances=motionDistances(set);
        if (!distances) return true;
        auto def=at<U8*>(ch,0x998+index*8);
        StringId32 id=0;
        sub_008e8a0(&id,index);
        U32 skel=slot<U32>(ch,0x2c0,0);
        Unk_LocoDistanceCache cache={};
        ScopedTempAllocator temp("",0,"");
        auto overlay=sub_09f8ac0(ac);
        Unk_AnimOverlay* saved=nullptr;
        if (overlay) {
            saved=new Unk_AnimOverlay;
            saved->sub_09edde0(at<U8>(overlay,0x18),at<U8>(overlay,0x1a)&1);
            saved->sub_09eedc0(overlay);
            for (U32 i=0;i<at<U8>(overlay,0x18);i++) overlay->sub_09ee4d0(i,nullptr);
        }
        for (U32 i=0;i<at<U32>(def,0x28);i++) layers->sub_09ee180(at<U32*>(def,0x20)[i],false);
        ApplyMoveSet(c,set);
        slot<void>(ch,0xa90,layers);
        Unk_LocoOverlays variants(ch);
        if (!sub_09f99e0(ac,0x9f5a741e)) {
            if (saved) overlay->sub_09eedc0(saved);
            return true;
        }
        bool changed=false;
        float angles[]={0,90,-90,180};
        // Sections 1..4 and 6..9 cache the ordinary and strafe starts.
        auto measure=[&](bool stop,bool strafe) {
            auto sample=[&] {
                U32 best=0;
                if (stop) return sub_017b490(c,mt,&best,at<bool>(set,0x1c),&cache);
                return sub_017b3b0(c,mt,&best,strafe,&cache);
            };
            if (!at<bool>(c,0x9f)) return sample();
            float values[3];
            U32 ids[]={variants.up,variants.down,variants.none};
            for (int i=0;i<3;i++) {
                layers->sub_09ee180(ids[i],false);
                values[i]=sample();
                if (!strafe || i==2) layers->ClearLayer(0x4b96b2c7);
            }
            if (values[0]>values[1] && values[0]>values[2]) return values[0];
            if (values[1]>values[0] && values[1]>values[2]) return values[1];
            return values[2];
        };
        auto refreshStarts=[&](U32 base,bool strafe) {
            for (int i=0;i<4;i++) if (distances[base+i]<0) {
                sub_0177f00(c,angles[i]);
                distances[base+i]=measure(false,strafe);
                changed=true;
                if (!all) break;
            }
        };
        refreshStarts(1,false);
        if (distances[5]<0) {
            distances[5]=measure(true,false);
            changed=true;
        }
        refreshStarts(6,true);
        for (int i=0;i<4;i++) if (!(distances[10+i]>=0)) {
            sub_01780c0(c,angles[i]);
            float length=0;
            U32 ids[]={0xe4706551,0x6e2315c4};
            for (U32 key:ids) if (auto entry=sub_09f99e0(ac,key)) {
                Locator loc(_mm_setzero_ps(),_mm_setr_ps(0,0,0,1));
                sub_09dc5f0(skel,entry,0x76655cc5,&loc,false,false,0,1);
                length+=locoLength(loc.m_pos.m);
            }
            distances[10+i]=length;
            changed=true;
            if (!all) break;
        }
        if (saved) overlay->sub_09eedc0(saved);
        if ((!changed || all) && !at<U8>(distances,0)) {
            auto selection=sub_0a73e90();
            sub_001b080(selection,ch?at<Unk_ProcessHandleRec*>(ch,0x78):nullptr,ch?at<U32>(ch,0x8c):0);
            at<U8>(distances,0)=1;
        }
        if (!all) return false;
    }
}


// @func 0x00186040
void Unk_LocoStoppingLocomotion::vf_38()
{
    auto c=(Locomotion*)owner;
    auto ch=c->GetCharacter();
    auto ac=anim(ch);
    auto params=sub_09f9630(ac);
    sub_09fbd50(sub_09fad80(ac));
    U32 skel=slot<U32>(ch,0x2c0,0);
    action.Update(ac);
    auto dest=action.GetTransitionDestInstance(ac);
    U32 channel=0x76655cc5;
    if (action.sub_09c8910() && dest) {
        auto entry=dest->sub_09b6a30();
        if (!entry) {
            at<BoundFrame>(ch,0xd0).GetLocatorWs();
            char error[256];
            sub_006dc00(error,"Trying to play missing stop animation '%s'!\n","");
            c->fsm.SetupNextState(&g_157dd20,nullptr,0);
            return;
        }
        auto& current=dest->sub_09e2d40();
        auto goal=at<bool>(c,0x99)?at<__m128>(c,0x14f0):waypoint(c,locoPointCount((U8*)c+0x2a0)-1);
        auto facing=axisZ(at<__m128>(c,0xd0));
        if (at<U8>(c,0xe8)&1) facing=unit(sub_086a770(ch).m-goal,facing);
        Unk_AnimJointSqt start,end;
        sub_09dc5a0(skel,entry,channel,&start,false,false,0,sub_09e2e70(dest));
        sub_09dc5a0(skel,entry,channel,&end,false,false,0,1);
        auto scale=_mm_set1_ps(at<float>(c,0x200));
        auto delta=UnkQ_InvRotate(start.m_rot.m,scale*(end.m_trans.m-start.m_trans.m));
        auto rot=at<__m128>(ch,0x120);
        auto inverse=UnkQ_Conj(end.m_rot.m);
        auto offset=UnkQ_Rotate(inverse,_mm_setzero_ps()-scale*end.m_trans.m);
        sub_0c6e0b0(Unk_Vec4(facing));
        auto point=at<__m128>(ch,0x110)+UnkQ_Rotate(rot,delta);
        bool snap=!at<bool>(c,0x99) && locoPointCount((U8*)c+0x2a0)==2 &&
                  .5f*locoLength(delta)>locoLength(goal-point);
        BoundFrame base(current),adjusted(base);
        __m128 finalRot;
        if (snap) {
            point+=goal-point;
            finalRot=sub_0c6e0b0(Unk_Vec4(facing)).m;
        } else {
            auto relative=UnkQ_Mul(UnkQ_Conj(start.m_rot.m),end.m_rot.m);
            auto natural=UnkQ_Mul(rot,relative);
            auto forward=axisZ(natural);
            if (at<U8>(c,0xe8)&1) facing=unit(sub_086a770(ch).m-point,forward);
            facing=unit(_mm_blend_ps(facing,_mm_setzero_ps(),10),forward);
            auto turn=locoTurn(forward,facing);
            auto axis=unit(turn,_mm_set_ss(1));
            float angle=2*atan2f(locoLength(turn),_mm_cvtss_f32(_mm_shuffle_ps(turn,turn,0xff)));
            float half=.5f*(angle>.785398163f?.785398163f:angle<-.785398163f?-.785398163f:angle);
            auto limited=_mm_blend_ps(axis*_mm_set1_ps(sinf(half)),_mm_set1_ps(cosf(half)),8);
            limited*=UnkV_RsqrtNR(UnkV_Dot4(limited,limited));
            finalRot=UnkQ_Mul(natural,limited);
        }
        at<__m128>(&adjusted,0x40)=point+UnkQ_Rotate(finalRot,offset);
        at<__m128>(&adjusted,0x50)=UnkQ_Mul(finalRot,inverse);
        auto blend=stepBlend(c,dest,at<float>(params,0xf8));
        action.sub_09c9150(&blend,adjusted,true);
    }
    if (dest && !at<bool>(this,0xb1)) at<U8>(dest,0xfa)|=2;
    if (action.m_1c!=1 && action.sub_09c94e0(ac) && !slot<U32>(sub_09fad80(ac),0x18)) {
        at<float>(c,0x208)=at<float>(c,0x200)=1;
        c->fsm.SetupNextState(&g_157dd20,nullptr,0);
    }
    if (!dest || field_c0 || !(at<U8>(dest,0xf8)&2)) return;
    auto entry=dest->sub_09b6a30();
    auto& cache=g_1721c50;
    cache.TryCacheAnim(entry,channel,0,1);
    Locator start,end;
    if (!ReadCachedChannel(&cache,skel,entry,channel,&start,dest->sub_09e2e50()) ||
        !ReadCachedChannel(&cache,skel,entry,channel,&end,1) ||
        !(_mm_cvtss_f32(UnkV_Dot4(start.m_rot.m,end.m_rot.m))>.99f) ||
        !(locoLength(end.m_pos.m-start.m_pos.m)<.1f)) return;
    field_c0=true;
    auto actor=c->GetCharacter();
    sub_086a4d0((Character*)actor);
    bool far=false;
    if (c->requests[1].kind!=1) {
        int n=locoPointCount((U8*)c+0x2a0);
        if (n>=2 && n<=64) {
            auto delta=at<__m128>(actor,0x110)-waypoint(c,n-1);
            float threshold=c->requests[1].distance;
            far=fabsf(_mm_cvtss_f32(_mm_shuffle_ps(delta,delta,0x55)))>2 ||
                horizontalLength(delta)>(threshold>.3f?threshold:.3f);
        }
    }
    auto dir=sub_0177400(c);
    bool turn=false;
    if (!at<U32>(c,0xe0)) {
        auto character=c->GetCharacter();
        float d=dot(axisZ(at<__m128>(character,0x120)),dir.m);
        float angle=acosf(d>1?1:d< -1?-1:d)*57.29578f;
        turn=fabsf(angle)>=at<float>(sub_086a4d0((Character*)character),8);
    }
    if (c->status!=2) return;
    if (turn || far) c->fsm.SetupNextState(&g_157dd20,nullptr,0);
    else {
        c->status=3;
        at<U32>(c,0x2a0)=0;
    }
}
