#pragma once
#include "unk/nd-frame-state.h"
#include "unk/process-handle.h"

namespace frame60 {
struct RandomPad {
    bool enabled=false;
    U32 mask=0xffff;
    U8 left=true,right=true;
    float interval=.5f;
    U32 buttons=0;
    float sticks[4]={};
    float elapsed=0;
};
static_assert(sizeof(RandomPad)==0x28,"pad stride");
}
struct Unk_GameFrameState : Unk_NdFrameState {
    bool paused, muted;
    I32 start,end;
    float source,target,value,exponent;
    Unk_ProcessHandle owner;
    U32 message;
    Unk_ProcessHandle receiver;
    frame60::RandomPad random[6];
    bool cycle[6];
    Unk_GameFrameState();
    ~Unk_GameFrameState() override;
    bool vf_30() override;
    bool vf_10() override;
    void vf_20() override;
    void vf_28(const Unk_PadState*,Unk_Joypad*,I32,float) override;
    void notify() {
        Process* p=Unk_ProcessFromHandle(receiver.m_pRec,receiver.m_id);
        if (!p || !message) return;
        Unk_BoxedValue result,args[4]={};
        sub_0a71ca0(&result,nullptr,0,message,p->m_pHandle,p->field_8c,args,args+1,args+2,args+3);
        message=0;
        receiver.m_pRec=nullptr;
        receiver.m_id=0;
    }
};
