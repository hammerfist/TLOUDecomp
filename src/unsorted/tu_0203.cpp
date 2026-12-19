// TU 203, game/ai, 0x1a0bc0..0x1a12d0, 16 functions. pending4.

#include "unk/game-ai.h"
#include "unk/game-object.h"
#include "unk/ai-controller.h"
#include "unk/anim-layer.h"

extern void* vt_1494a88[];
inline void* operator new(size_t,void* p) noexcept {return p;}

template<class T> T& field203(void* p,int offset) {return *(T*)((U8*)p+offset);}
template<class R> R call203(void* p,int slot) {return (*(R(***)(void*))p)[slot/8](p);}
struct Controller203 {
    void** table;
    void* navCharacter;
    void* navControl;
    AnimAction primary,secondary;
    I32 lastSecondary,lastPrimary,delay,field64,grace;
    Controller203():table(vt_1494a88+2),navCharacter(nullptr),navControl(nullptr),
        secondary(0x59809ba6),lastSecondary(0),lastPrimary(0),delay(0),field64(0),grace(0) {}
    Unk_NavCharacter* owner() {
        return ((Unk_AnimActionController*)this)->GetCharacter();
    }
    void* control() {return sub_07dcc00((NdGameObject*)owner());}
    I32 now() {return ((Process*)owner())->field_b0->m_frame;}
};
static_assert(offsetof(Controller203,grace)==0x68,"grace");

// @func 0x001a0bc0
Unk_AnimActionController* sub_01a0bc0()
{
    return (Unk_AnimActionController*)new Controller203;
}
// Trivial non-deleting destructor (ret).

// @func 0x001a0c20
void sub_01a0c20(Controller203*) {}

// @func 0x001a0c30
void sub_01a0c30(Controller203* c) {::operator delete(c);}

// @func 0x001a0c40
void sub_01a0c40(Controller203* c)
{
    c->primary.Reset();
    c->secondary.Reset();
    c->grace=0;
}

// @func 0x001a0c70
void sub_01a0c70(Controller203* c)
{
    bool second=c->secondary.m_1c==1;
    bool active=call203<bool>(c,0x60);
    c->secondary.Update(c->control());
    c->primary.Update(c->control());
    if (c->primary.m_1c==1) {
        auto p=c->owner();
        auto target=call203<Unk_Vec4>(p,0x768);
        auto q=field203<Unk_Vec4>(p,0x120);
        auto dir=target.m-field203<Unk_Vec4>(p,0x110).m;
        dir[1]=dir[3]=0;
        auto forward=UnkQ_Rotate(q.m,_mm_setr_ps(0,0,1,0));
        auto rot=sub_0c6e0b0(Unk_Vec4(UnkV_NormalizeOr(dir,UnkV_Dot3(dir,dir),forward)));
        ((NdLocatableObject*)p)->sub_07cdf00(sub_0cd19b0(q,rot,Unk_Vec4(_mm_set1_ps(.5f))));
    }
    if (active && !call203<bool>(c,0x60)) c->lastPrimary=c->now();
    if (second && c->secondary.m_1c!=1) {
        call203<void>(c,0xb8);
        c->lastSecondary=c->now();
    }
    c->grace=c->grace>0?c->grace-1:0;
}

// @func 0x001a0e90
bool sub_01a0e90(Controller203* c) {return c->grace>0 || c->primary.m_1c==1;}

// @func 0x001a0ea0
bool sub_01a0ea0(Controller203* c)
{
    switch (sub_09cd890(sub_09fad80(c->control()))) {
    case 0x92bde9cd:
    case 0x6c46a0eb:
        return true;
    }
    return false;
}

// @func 0x001a0ee0
bool sub_01a0ee0(Controller203* c)
{
    call203<void>(c,0xb8);
    auto p=c->owner();
    auto control=sub_07dcc00((NdGameObject*)p);
    if (call203<void*>(p,0x718)) return false;
    sub_0107320((Process*)p,sub_0104b10()<.4f?0xcf71f3b2:0xb61d02f6,0,0,false);
    c->primary.sub_09c80f0(control,0x286fd282,0,nullptr,false,false,.5f,.5f,2,2,0);
    Unk_NavCharAnimNotify notify;
    sub_0874e10(&notify,c->primary.m_instanceId);
    sub_0872a20(p,&notify,"",0,"");
    return c->primary.m_1c!=0;
}

// @func 0x001a1000
bool sub_01a1000(Controller203* c,float duration)
{
    if (c->now()-c->lastPrimary<c->delay || !call203<bool>(c,0x90)) return false;
    c->delay=(I32)(duration*300);
    return true;
}

// @func 0x001a1060
bool sub_01a1060(Controller203* c) {return call203<bool>(c,0x60);}

// @func 0x001a1070
void sub_01a1070(Controller203* c)
{
    if (call203<bool>(c,0x60)) c->primary.Request(c->control(),0xaf443dc1,0,nullptr,-1);
}

// @func 0x001a10c0
bool sub_01a10c0(Controller203*) {return false;}

// @func 0x001a10d0
void sub_01a10d0(Controller203* c)
{
    if (auto layer=sub_09f9d20(c->control(),c->secondary.m_layerId))
        sub_09f5120((AnimLayer*)layer, 0, .2f, 1);
}

// @func 0x001a1120
bool sub_01a1120(Controller203* c)
{
    auto layer=(Unk_AnimStateLayer*)sub_09fade0(c->control());
    return sub_09fbd30(layer)->sub_09b6a20()==0xe53be083;
}

// @func 0x001a1160
void sub_01a1160(Controller203* c)
{
    auto p=c->owner();
    auto control=sub_07dcc00((NdGameObject*)p);
    Unk_NavCharAnimNotify notify;
    if (sub_09fbd50(sub_09fad80(control))->sub_09b6a20()==0xe53be083)
        c->primary.sub_09c80f0(control,0x85510166,0,nullptr,false,false,0,0,0,2,0);
    else {
        BoundFrame frame(field203<BoundFrame>(p,0xd0));
        c->primary.sub_09c80f0(control,0x1c0c0612,0,&frame,false,false,.2f,.2f,2,2,0);
        notify.field_0c=0x1c0c0612;
    }
    c->grace=6;
    sub_0874e10(&notify,c->primary.m_instanceId);
    notify.m_mode=field203<U32>(p,0x668);
    notify.field_04=-1;
    notify.field_08=0;
    sub_0872a20(p,&notify,"",0,"");
}

// @func 0x001a12d0
void sub_01a12d0(Controller203* c)
{
    auto p=c->owner();
    c->primary.sub_09c80f0(sub_07dcc00((NdGameObject*)p),0x6c46a0eb,0,nullptr,false,false,.4f,.4f,1,2,0);
    Unk_NavCharAnimNotify notify;
    sub_0874e10(&notify,c->primary.m_instanceId);
    notify.m_mode=3;
    notify.field_04=-1;
    notify.field_08=0;
    notify.field_0c=0x6c46a0eb;
    sub_0872a20(p,&notify,"",0,"");
    call203<void>(call203<void*>(field203<void*>(p,0x610),0x30),0x28);
}
