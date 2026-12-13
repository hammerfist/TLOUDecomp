// TU 456, 0x4399a0..0x439cf0, 27 functions. No path string.
// Between net-event-player.cpp and cover-ap-tracker.cpp. State name at 0x10d92e7.
// Empty callbacks are single ret instructions. Unused arguments remain provisional.
#include "unk/player-state-456.h"

U32 g_15df2fc;
Unk_StateRecord g_15df300;

// @func 0x004399a0
MoveActionController* sub_04399a0()
{
    void* memory=operator new(0x130);
    __builtin_memset(memory,0,0x130);
    auto* controller=new(memory) MoveActionController;
    *(void***)controller=vt_014b49e0+2;
    return controller;
}

// @func 0x00439a20
Unk_ProcessStateObj* sub_0439a20(const Unk_StateRecord* record,void*)
{
    auto* state=(Unk_ProcessStateObj*)operator new(0x18);
    *(void***)state=vt_014b4a60+2;
    state->m_pRecord=record;
    return state;
}

// @func 0x00439a50
bool sub_0439a50(Process* owner) {return sub_0a802a0(owner,&g_15df300);}

// @func 0x00439a60
bool sub_0439a60(Character*) {return false;}

// @func 0x00439a70
void sub_0439a70(MoveActionController* self)
{
    *(void***)self=vt_014e3a80+2;
    sub_0c7ea10((Unk_Allocator*)((U8*)self+0x10));
}

// @func 0x00439a90
void sub_0439a90(MoveActionController* self)
{
    sub_0439a70(self);
    operator delete(self);
}

// @func 0x00439ac0
void MoveActionController::vf_28() {}

// @func 0x00439ad0
bool sub_0439ad0(MoveActionController*) {return false;}

// @func 0x00439ae0
void sub_0439ae0(MoveActionController*) {}

// @func 0x00439af0
bool sub_0439af0(MoveActionController*) {return false;}

// @func 0x00439b00
void sub_0439b00(MoveActionController*) {}

// @func 0x00439b10
void sub_0439b10(MoveActionController*) {}

// @func 0x00439b20
void sub_0439b20(MoveActionController*) {}

// @func 0x00439b30
void sub_0439b30(MoveActionController*) {}

// @func 0x00439b40
void sub_0439b40(MoveActionController*) {}

// @func 0x00439b50
void sub_0439b50(Unk_PlayerStateBase* state) {sub_0a7d4a0(state);}

// @func 0x00439b60
void sub_0439b60(Unk_PlayerStateBase* state)
{
    sub_0a7d4a0(state);
    operator delete(state);
}

namespace {
void* component(Process* p,int offset=0x11e0) {return *(void**)((U8*)p+offset);}
template<typename R,typename... A> R slot(void* obj,int off,A... args)
{
    return ((R(*)(void*,A...))(*(void***)obj)[off/8])(obj,args...);
}
}

// @func 0x00439b80
void sub_0439b80(Unk_PlayerStateBase* state)
{
    slot<void>(component(state->m_pOwner),0x50);
}

// @func 0x00439ba0
void sub_0439ba0(Unk_PlayerStateBase* state)
{
    auto* player=state->m_pOwner;
    slot<void>(component(player),0x60);
    if(!slot<bool>(component(player),0x30)) {
        slot<void>(component(player,0x1088),0x3e0,0x18a76844u,0,0);
        if(slot<bool>(component(player),0x40)) slot<void>(player,0xa18);
        else slot<void>(player,0xac0);
    }
    sub_054ca70(state);
}

// @func 0x00439c20
void Unk_PlayerStateBase::vf_38() {}

// @func 0x00439c30
void Unk_PlayerStateBase::vf_40() {}

// @func 0x00439c40
void sub_0439c40(Unk_PlayerStateBase* state)
{
    slot<void>(component(state->m_pOwner),0x68);
}

// @func 0x00439c60 sym=_ZN19Unk_PlayerStateBase5vf_70Ev
bool sub_0439c60(Unk_PlayerStateBase*) {return false;}

// @func 0x00439c70 sym=_ZN19Unk_PlayerStateBase5vf_78Ev
bool sub_0439c70(Unk_PlayerStateBase*) {return false;}

// @func 0x00439c80 sym=_ZN19Unk_PlayerStateBase5vf_80Ev
bool sub_0439c80(Unk_PlayerStateBase*) {return true;}

// @func 0x00439c90
bool Unk_PlayerStateBase::vf_90() {return false;}

// @func 0x00439ca0
void sub_0439ca0()
{
    g_15df2fc=0;
    const char* name="PlaceMine";
    sub_001b9a0(&g_15df300,"Player",name,sub_0439a20,StringToStringId(name,true),6);
}
