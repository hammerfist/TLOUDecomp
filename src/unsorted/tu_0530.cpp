// TU 530, 0x51eaa0..0x51ecc7, 3 functions. No source path.
// Between bow-aim-control.cpp and player-move-scripted.cpp. Player::Player
// calls the constructor directly. History layout inferred from the copies.
#include "unk/player-joypad-history.h"

namespace {
template<typename T> T& field(void* obj,int off) {return *(T*)((U8*)obj+off);}
void disable(void* self,const U32 (&ids)[6])
{
    U32 port=field<U32>(self,0x10);
    auto* cfg=field<U8*>(&g_1524a70,0x18);
    DisableCommands((Unk_Joypad*)(cfg+0x830+port*0x310),port,2,1,ids,6);
}
}

// @func 0x0051eaa0
void sub_051eaa0(void* self)
{
    sub_07bd720(self);
    *(void***)self=vt_014bd4b0+2;
    __builtin_memset((U8*)self+0xe0,0,0x60);
}

// @func 0x0051eae0
void sub_051eae0(void* self)
{
    if(auto* p=GetPlayer(field<I32>(self,0xc))) {
        void* control=field<void*>(p,0x1170);
        if(((bool(*)(void*))(*(void***)control)[0x248/8])(control)) {
            U32 ids[]={0x42f684d3,0xcace5954,0x10eae94d,0x73409198,0x34c6c9de,0xdc5af37c};
            disable(self,ids);
            sub_0c84610(2);
            sub_0c84640("Disabling commands because of melee");
        }
        if(sub_0a7f180(p,0x9a3985af) ||
           (sub_0a7f180(p,0xf60bc7de) && sub_0a7f1b0(p,0x9a3985af) && p->vf_b0().m_value<=299)) {
            U32 ids[]={0x187bb094,0x9f2d0daa,0x6898857c,0x34c51705,0xee1dac26,0xfda33c8a};
            disable(self,ids);
        }
    }
    U64 previous=field<U64>(self,0x120);
    for(int i=1;i<=3;++i) field<U64>(self,0x120+8*i)=previous;
    field<U64>(self,0x120)=field<U64>(self,0x18);
    auto prior=_mm_loadu_ps((float*)((U8*)self+0xe0));
    for(int i=1;i<=3;++i) _mm_storeu_ps((float*)((U8*)self+0xe0+16*i),prior);
    __builtin_memcpy((U8*)self+0xe0,(U8*)self+0x70,16);
}

// @func 0x0051ec80
void sub_051ec80(void* self)
{
    field<U64>(self,0x140)=0;
    float inv=1.f/field<float>(g_156a480,0x138);
    for(int off=0;off<8;off+=4)
        field<float>(self,0x140+off)=(field<float>(self,0x18+off)-field<float>(self,0x120+off))*inv;
}
