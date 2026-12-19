// TU 73. Animated camera probe base used by PlayerProbe::State.
// The player specialization replaces the table after 0x6a340.
#include "unk/camera.h"
#include "unk/game-object.h"
#include "unk/anim-layer.h"
#include "unk/ndphys.h"
#include "unk/ndlib-util.h"
#include "unk/sfx-process.h"
#include "unk/startup.h"
inline void* operator new(size_t,void* p) noexcept {return p;}
extern void* const g_147ba58[];
extern U8 g_15f5110[],g_15f8988[];
void sub_0c84640(const char*,...);
U32 sub_0c6f800();
void sub_074a6b0(Unk_CameraManager*);
void sub_0bcac50(void*,void*);
void sub_0bca690(U32,float*,const float*,U32,const I32*,float);
void sub_070d390(Unk_1622210*,I32,int8_t);
bool sub_0bebb00(const Unk_TypeRecord*,U32);
Process* sub_05d53b0(Process*);
namespace {
struct Probe {
    Probe(): table(g_147ba58+2) {}
    void* const* table;
    BoundFrame saved;
    Unk_ProcessHandle camera,owner;
    U32 index;
    I32 screen;
    U32 clip;
    U8 valid;
    alignas(16) U8 storage[0xd0];
    Unk_CastJob* job() {return (Unk_CastJob*)storage;}
};
static_assert(__builtin_offsetof(Probe,storage)==0xa0,"sphere job");
template<class T> T& at(void* p,int n) {return *(T*)((U8*)p+n);}
template<class R,class... A> R slot(void* p,int n,A... args)
{
    return ((R(*)(void*,A...))(*(void***)p)[n/8])(p,args...);
}
Process* get(Unk_ProcessHandle h) {return Unk_ProcessFromHandle(h.m_pRec,h.m_id);}
void assign(Unk_ProcessHandle& h,Process* p)
{
    // Q14: built in a temporary and copied: both handle words are chosen first and stored
    // once [V 0x6a3a2: xor eax; mov ecx, 0].
    Unk_ProcessHandle t;
    t.m_pRec=p?p->m_pHandle:nullptr;
    t.m_id=p?p->field_8c:0;
    h=t;
}
}

// @func 0x0006a340
void sub_006a340(void* storage,Process* owner,U32 screen)
{
    auto s=new(storage) Probe;
    assign(s->camera,nullptr);
    assign(s->owner,nullptr);
    sub_0936f00(s->job());
    assign(s->owner,owner);
    s->valid=false;
    alignas(16) U8 temp[0x60];
    sub_0a7b8e0((BoundFrame*)temp);
    s->saved=*(BoundFrame*)temp;
    s->screen=screen;
    s->index=255;
    s->clip=0;
}

// @func 0x0006a410
bool sub_006a410(void* p)
{
    auto s=(Probe*)p;
    return get(s->camera) || s->index!=255;
}

// @func 0x0006a4a0
U32 sub_006a4a0(void* p,U32 clip)
{
    auto obj=(NdGameObject*)get(((Probe*)p)->owner);
    if(!obj) return 255;
    auto entry=sub_09f99e0(sub_07dcc00(obj),clip);
    if(!entry) return 255;
    U32 n=0;
    while(n<10 && sub_09f2960(entry,sub_0be8750(0x47ca5e64,n+1,true))) ++n;
    return n?sub_0c6f800()%n:255;
}

// @func 0x0006a5c0
bool sub_006a5c0(void* p,Locator* out)
{
    auto s=(Probe*)p;
    if(!s->valid) return false;
    *out=s->saved.GetLocatorWs();
    return true;
}

// @func 0x0006a610
float sub_006a610() {return 0.2f;}

// @func 0x0006a620
void sub_006a620(void* p)
{
    auto s=(Probe*)p;
    auto mgr=sub_0748060(s->screen);
    s->saved.SetLocatorWs(sub_074a020(s->screen));
    s->valid=true;
    Unk_CameraAnimatedStartInfo info;
    info.field_54=s->index;
    info.field_58=0xcde4b742;
    info.m_kind=0x2fffffff;
    Unk_CameraBlend blend;
    blend.m_time.m_value=I32(slot<float>(s,0x28)*300);
    blend.m_curve=2;
    const auto* config=&g_162d490;
    assign(s->camera,sub_0749c20(mgr,&config,&blend,&info));
    slot<void>(s,0x30);
}

// @func 0x0006a790
void sub_006a790(void* p)
{
    auto s=(Probe*)p;
    auto mgr=sub_0748060(s->screen);
    auto camera=(CameraControl*)Unk_ProcessFromHandle(s->camera);
    sub_0bcac50((U8*)g_156a480+0x90,camera);
    if(camera) {
        // Q14: the slot is fetched before the time is stored, as the image does.
        auto blendOut=(void(*)(CameraControl*,const Unk_ProcessFrames&,I32))(*(void***)camera)[0x1c8/8];
        Unk_ProcessFrames frames;
        frames.m_value=300;
        blendOut(camera,frames,3);
        sub_074a6b0(mgr);
    } else s->valid=false;
    assign(s->camera,nullptr);
}

// @func 0x0006a8a0
bool sub_006a8a0(void* p,U32 clip,BoundFrame frame,bool flag,float phase)
{
    auto s=(Probe*)p;
    sub_0748060(s->screen);
    auto owner=(NdGameObject*)get(s->owner);
    if(!owner || s->clip==clip) return false;
    s->clip=clip;
    BoundFrame copy(frame);
    s->index=slot<U32>(s,0x10,clip,&copy,flag,phase);
    auto camera=get(s->camera);
    if(s->index==255?!camera:camera && at<U32>(camera,0x2c4)==s->index) return false;
    U32 channel=sub_0be8750(0x7954bd4d,s->index+1,true);
    Unk_AnimJointSqt result;
    sub_09dc650(sub_07dcc00(owner),clip,channel,&result,false,false,0,0);
    return !(__builtin_fabsf(at<float>(&result,0x20))<0.5f);
}

// @func 0x0006aaf0
void sub_006aaf0(void* p)
{
    auto s=(Probe*)p;
    auto mgr=sub_0748060(s->screen);
    auto owner=(NdGameObject*)get(s->owner);
    if(!owner) {
        Unk_CameraBlend blend;
        blend.m_curve=2;
        sub_074ec40(mgr,0xf0e80b94,blend);
        assign(s->camera,nullptr);
        return;
    }
    Unk_CameraAnimIterator it;
    it.m_pAnimControl=sub_07dcc00(owner);
    it.m_frame=at<BoundFrame>(owner,0xd0);
    it.m_index=s->index;
    it.field_80=slot<U64>(s,0x18);
    it.field_88=slot<U64>(s,0x20);
    it.field_90=(U64)owner;
    Unk_CameraAnimParams anim;
    it.sub_0740520(&anim);
    if(at<U8>(mgr,0xe8)&1) {
        sub_0c84610(2);
        sub_0c84640("Num contributing states: %d (index %d)\n",anim.field_120,s->index);
    }
    bool use=anim.field_120 && !g_15f5110[0x13b] && !(anim.field_134<0.5f);
    auto camera=get(s->camera);
    if(!use) {
        if(camera) sub_006a790(s);
        return;
    }
    if(!camera) sub_006a620(s);
    else {
        auto job=s->job();
        bool hit=false;
        if(sub_0937210(job)) {
            sub_0927f80(job);
            hit=sub_0937810(job,0,0);
            sub_0937230(job);
        }
        sub_0936fc0(job,1,1,64,4,nullptr,0);
        auto end=anim.m_frame0.GetLocatorWs().m_pos;
        auto origin=at<BoundFrame>(owner,0xd0).GetLocatorWs().m_pos;
        Unk_Vec4 start(_mm_add_ps(origin.m,_mm_setr_ps(0,1.4f,0,1.4f)));
        Process* ignore=nullptr;
        if(sub_0bebb00(at<Unk_TypeRecord*>(owner,0x38),0xa5a63e9b))
            if(auto obj=slot<Process*>(owner,0x7f8)) ignore=sub_05d53b0(obj);
        sub_0937240(job,0,&start,&end);
        sub_09372b0(job,0,0.2f);
        Unk_ProcessHandle filter;
        assign(filter,ignore);
        sub_09373f0(job,0,0x78ac0,0x2000,&filter);
        sub_09370e0(job,"",0,"",0);
        if(hit && anim.field_128>20 && at<I32>(g_15f8988,0x58)<0) {
            slot<void>(s,0,true);
            s->index=255;
            sub_006a790(s);
            return;
        }
        if(at<U32>(camera,0x2c4)!=anim.field_11c) {
            sub_006a790(s);
            sub_006a620(s);
        }
    }
    sub_073d540(anim,2,0xcde4b742,s->screen);
    I32 first=0,second=0;
    sub_0bca690(0xa5809ed0,&at<float>(g_156a480,0x90),&anim.field_138,10,&first,1);
    sub_0bca690(0xa5809ed0,&at<float>(g_156a480,0x48),&anim.field_138,10,&second,1);
    if(anim.field_138!=1) sub_070d390(&g_1622210,59,1);
}
// Default hooks in 0x147ba58 are bare returns or xor eax,eax; ret.

// @func 0x0006b0d0
void sub_006b0d0(void*,bool) {}

// @func 0x0006b0e0
void sub_006b0e0(void*,I64,uintptr_t,uintptr_t) {}

// @func 0x0006b0f0
void* sub_006b0f0(void*) {return nullptr;}

// @func 0x0006b100
void* sub_006b100(void*) {return nullptr;}

// @func 0x0006b110
void sub_006b110(void*) {}
