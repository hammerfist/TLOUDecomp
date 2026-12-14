#pragma once
// Shared embedded voice controller of TU 51 and TU 87. Owner lead.
// Partial overlay: +0x698 in the attachable, +0x410 in the simple actor.
#include "unk/game-object.h"
void sub_0026640(void*);
void sub_0026b40(void*);
void sub_002c090(void*,U32);
void sub_002cf90(void*,Unk_Event*);
void sub_002d1d0(void*,Unk_Event*);
extern void* vt_1477d78[];
struct Unk_SimpleVox {
    void** table;
    U8 storage[0x320];
    template<class R,class... T> R call(int offset,T... args) {
        return ((R(*)(void*,T...))table[offset/8])(this,args...);
    }
    Unk_SimpleVox() {
        sub_0026640(this);
        table=vt_1477d78+2;
        sub_002c090(this,0);
    }
    ~Unk_SimpleVox() { sub_0026b40(this); }
    void bind(Process* p,U32 id) {
        call<void>(0x28,p->m_pHandle,p->field_8c,id);
    }
    bool handle(Unk_Event* event) {
        switch (event->m_message) {
        case 0x9f893922: sub_002d1d0(this,event); break;
        case 0xf5dbfaa7: call<void>(0xf8,false); break;
        case 0x32be7c35: call<void>(0xf8,true); break;
        case 0x13011b9c: sub_002cf90(this,event); break;
        case 0x6f437411: call<void>(0xc8); break;
        case 0x60683ccb: {
            auto& param=event->m_numParams>0 ? event->m_params[0] : g_17697c0;
            call<void>(0xc0,*(float*)&param.m_value);
            break;
        }
        case 0x2fd9036a:
        case 0x71580f30:
            // Only the boolean and type are meaningful. Other payload bytes
            // are indeterminate stack data in the original.
            *(U8*)&event->m_response.m_value=call<bool>(event->m_message==0x2fd9036a?0xd8:0xe8);
            event->m_response.m_type=1;
            break;
        default: return false;
        }
        return true;
    }
};
static_assert(sizeof(Unk_SimpleVox)==0x328,"voice controller allocation");
