// TU 60. Game clock settings, pause transitions and synthetic pad input.
// Derived layouts inferred from vtables 0x147a1b0 and 0x147a1f8.
#include "unk/nd-frame-state.h"
#include "unk/nd-message-manager.h"
#include "unk/process-handle.h"
#include "unk/save.h"
#include "unk/sfx-process.h"
#include "unk/simd-vec.h"

extern U8 g_17152a7,g_17152a8,g_17152a9,g_158d680[],g_158bf10[],g_15dee08[],g_15d5d40[];
extern U8 g_15f5110[],g_172db10[];


extern U32 g_172e190,g_172e194,g_172e198;
extern float g_15204fc;
extern SaveManager g_16477d0;
void sub_0bba720(Unk_ScriptObserver*);
void sub_0bcbaa0(float*,const float*);
void sub_0bca190(float*,const float*,U32,void*,float);
bool sub_03145e0(const void*);
bool sub_0314600(const void*);
bool sub_0314620(const void*);
bool sub_02f0ba0(const void*) __asm__("_Z11sub_02f0ba0Pv");
float sub_0c6f700();
U32 sub_0c6f800();
float sub_1085fb0(float,I32,I32);
void sub_07219a0(void*,U32);
void sub_07219b0(void*,U32);
void sub_07239f0(void*);
void sub_0723a00(void*);
void sub_0723a10(void*);
void sub_0723a20(void*);

namespace frame60 {
template<class T> T& at(void* p,U32 off) { return *reinterpret_cast<T*>((U8*)p+off); }
}
#include "unk/game-frame-state.h"
using namespace frame60;
struct Unk_PadObserver : Unk_ScriptObserver {
    using Unk_ScriptObserver::Unk_ScriptObserver;
    ~Unk_PadObserver() override;
    void vf_10(U32,U32,U32,void*,uint64_t,Unk_ScriptObserverArg) override;
    void vf_30(U32,Unk_ScriptObserverArg,I64,uintptr_t,uintptr_t) override;
};
extern Unk_PadObserver g_15195e8;
static_assert(__builtin_offsetof(Unk_GameFrameState,random)==0x1b98,"random pad offset");

// @func 0x000552f0 sym=_ZN15Unk_PadObserverD2Ev


// @func 0x00056650 sym=_ZN15Unk_PadObserverD0Ev
Unk_PadObserver::~Unk_PadObserver() {}

// @func 0x00056660
void Unk_PadObserver::vf_10(U32,U32 map,U32,void*,uint64_t,Unk_ScriptObserverArg)
{
    reinterpret_cast<Unk_NdFrameState*>(g_156a480)->sub_09b4700(map);
}

// @func 0x00056680
void Unk_PadObserver::vf_30(U32,Unk_ScriptObserverArg,I64,uintptr_t,uintptr_t) {}

// @func 0x00055300
Unk_GameFrameState::Unk_GameFrameState()
    : paused(false), muted(false), start(0), end(0), cycle{}
{
    owner.m_pRec=receiver.m_pRec=nullptr;
    owner.m_id=receiver.m_id=0;
}

// @func 0x00056620 sym=_ZN18Unk_GameFrameStateD2Ev


// @func 0x00056630 sym=_ZN18Unk_GameFrameStateD0Ev
Unk_GameFrameState::~Unk_GameFrameState() {}

// @func 0x000554c0
bool Unk_GameFrameState::vf_30() { return at<I32>(&g_179f820,0)!=1; }

// @func 0x000554d0
bool Unk_GameFrameState::vf_10()
{
    if (Unk_NdFrameState::vf_10()) return true;
    sub_0bba720(&g_15195e8);
    start=end=0;
    source=target=value=exponent=1.f;
    owner.m_pRec=receiver.m_pRec=nullptr;
    owner.m_id=receiver.m_id=0;
    message=0;
    const float initial=1.f;
    sub_0bcbaa0(&g_15204fc,&initial);
    return false;
}

static inline void setMute(U32& reasons,U32 bit,U32 channels,bool enable,
                           void (*pause)(void*),void (*resume)(void*))
{
    if (enable) {
        if (!reasons) {
            sub_07219a0(&g_1622210,channels);
            if (pause) pause(&g_1622210);
        }
        reasons|=bit;
    } else if (!(reasons&=~bit)) {
        sub_07219b0(&g_1622210,channels);
        if (resume) resume(&g_1622210);
    }
}

// @func 0x00055570
void sub_0055570(void*,bool enable)
{
    setMute(g_172e190,2,0xffff1fd5,enable,sub_07239f0,sub_0723a10);
    setMute(g_172e194,2,2,enable,sub_0723a00,sub_0723a20);
    setMute(g_172e198,2,0x28,enable,nullptr,nullptr);
}

// @func 0x00055680
void sub_0055680(void*,bool enable)
{
    setMute(g_172e190,4,0xffff1fd5,enable,sub_07239f0,sub_0723a10);
}

// @func 0x000556f0
void sub_00556f0(void* frame,float scale,float seconds,float,U32 id,U32 event,Unk_ProcessHandle owner)
{
    auto& f=*static_cast<Unk_GameFrameState*>(frame);
    f.notify();
    f.start=at<I32>(&f,0xe8);
    f.end=f.start+I32(seconds*300.f);
    f.source=f.value=at<float>(&f,0x90);
    f.target=scale;
    f.owner.m_pRec=owner.m_pRec;
    f.owner.m_id=owner.m_id;
    f.message=event;
    Process* p=sub_0a7a3d0(&g_1769bb0,id);
    f.receiver.m_pRec=p?p->m_pHandle:nullptr;
    f.receiver.m_id=p?p->field_8c:0;
}

// @func 0x00055900
void Unk_GameFrameState::vf_20()
{
    sub_09b3e70((g_17152a8||g_17152a9)&&g_17152a7);
    Unk_NdFrameState::vf_20();
    if (start||end) {
        I32 elapsed=at<I32>(this,0xe8)-start,duration=end-start;
        bool done=elapsed>=duration;
        if (done) notify();
        else {
            float t=((elapsed+I32(U32(elapsed)>>31))/300.f)/(duration/300.f);
            t=!(t>0)?0:t>1?1:t;
            value=source*(1-t)+target*t;
            if (exponent!=1 && value<=1) value=__builtin_powf(value,exponent);
        }
        auto apply=[&](float* ptr) {
            sub_0bca190(ptr,done?&target:&value,230,Unk_ProcessFromHandle(owner.m_pRec,owner.m_id),1.f);
        };
        apply(&at<float>(this,0x90));
        apply(&at<float>(this,0x48));
        apply(&g_15204fc);
        if (done) {
            start=end=0;
            owner={};
        }
    }
    sub_0055680(this,at<float>(this,0x60)==0||at<float>(this,0xa8)==0);
    bool oldPause=paused,oldMute=muted;
    bool menu=sub_03145e0(g_158d680),allow=sub_0314600(g_158d680),alt=sub_0314620(g_158d680);
    void* device=at<void*>(&g_1524a70,0x48);
    bool busy=at<I32>(device,0x104)||at<I32>(device,0x108);
    bool special=!(field_1b28&1)&&!at<U8>(g_156a488,0x2e7d)&&at<U8>(at<void*>(&g_1524a70,0),0x2e9a);
    paused=!g_1524a60||special||menu||busy||field_08||(sub_02f0ba0(g_158bf10)&&g_158bf10[0xd8]);
    muted=true;
    if (g_1524a60&&!menu&&!busy&&(allow||!field_08)) {
        bool photo=sub_02f0ba0(g_158bf10);
        muted=(photo&&g_158bf10[0xd8])||(allow&&alt);
    }
    if (g_15dee08[0x32]) {
        if (!at<I32>(g_15d5d40,0x57a8)&&oldPause&&!paused) sub_09b3f50(false);
        return;
    }
    if (oldPause!=paused) {
        sub_09b3f50(paused);
        if (paused&&field_08&&g_16477d0.sub_0809f10())
            g_16477d0.Request(3,g_1647abc,-1,0,0,-1,false);
    }
    if (oldMute!=muted) sub_0055570(this,muted);
}

static void inject(Unk_PadState* s,Unk_Joypad* pad,I32 index,const float* stick,U64 buttons)
{
    for (int i=0;i<4;i++) s->m_stick[i]=s->m_stick2[i]=stick[i];
    s->field_20[0]=s->field_20[2]=s->field_2c=0;
    s->field_20[1]=-1;
    U64 previous=s->m_buttons;
    at<U64>(s,0x520)=previous;
    s->m_buttons=buttons;
    at<U64>(s,0x508)=buttons&~previous;
    at<U64>(s,0x510)=previous&~buttons;
    __builtin_memset((U8*)s+0x4e8,0,32);
    sub_0a46570(pad,s,index);
}

// @func 0x000562f0
void sub_00562f0(bool* cycle,Unk_PadState* s,Unk_Joypad* pad,I32 index)
{
    g_15f5110[0x39]=1;
    float angle=at<I32>(g_156a480,0xa0)/300.f;
    float v=at<float>(g_172db10,0x264);
    float t=__builtin_fminf(1.f,__builtin_fabsf(v));
    float y=(1-t)*.6f+t;
    if (s->m_buttons&0x2000) *cycle=false;
    float stick[]={sub_1085fb0(angle,1,0),sub_1085fb0(angle,0,0),.5f,v>0?y:-y};
    inject(s,pad,index,stick,(s->m_buttons&0xfffffaffu)|0x500);
}

// @func 0x00056470
void sub_0056470(RandomPad* random,Unk_PadState* s,Unk_Joypad* pad,I32 index,float dt)
{
    if ((random->elapsed+=dt)>random->interval) {
        random->elapsed=0;
        for (int i=0;i<2;++i) {
            float* v=random->sticks+2*i;
            if (i?random->right:random->left) {
                do {
                    v[0]=2*sub_0c6f700()-1;
                    v[1]=2*sub_0c6f700()-1;
                } while (_mm_cvtss_f32(_mm_sqrt_ss(_mm_set_ss(v[0]*v[0]+v[1]*v[1])))>1);
            } else v[0]=v[1]=0;
        }
        do random->buttons=sub_0c6f800()&random->mask&0xffff;
        while ((random->buttons&0xa00)==0xa00);
    }
    inject(s,pad,index,random->sticks,random->buttons);
}

// @func 0x00056200
void Unk_GameFrameState::vf_28(const Unk_PadState* state,Unk_Joypad* pad,I32 index,float)
{
    if ((index|1)==3) {
        void* options=at<void*>(&g_1524a70,0x20);
        if ((at<float>(at<void*>(&g_1524a70,0x18),0x60)==0||at<U8>(options,0x17))
            && !at<U8>(options,0x1a)) return;
    }
    auto* s=const_cast<Unk_PadState*>(state);
    if (cycle[index]) sub_00562f0(cycle+index,s,pad,index);
    if (random[index].enabled) sub_0056470(random+index,s,pad,index,field_0c);
    else sub_0a46570(pad,state,index);
}
