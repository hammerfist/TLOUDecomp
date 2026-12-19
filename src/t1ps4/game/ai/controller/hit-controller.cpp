// t1ps4/src/game/ai/controller/hit-controller.cpp, TU 183. Reconstruction by pending2.
// Class layout inferred from the constructor, factory and vtable 0x14927c8.
#include "unk/ai-anim-controllers.h"
using namespace Unk_Ctrl;

#include "unk/state-script.h"
#include <string.h>
extern "C" int sprintf(char*,const char*,...);
const AnimLayer* sub_09fab70(const void*,U32);
void* sub_09f9630(void*);
void sub_0107320(Process*,U32,U32,U32,bool);
Unk_Vec4 sub_0c6e0b0(const Unk_Vec4&);
U8 sub_0062ac0();
U32 sub_08682b0(const Unk_NavCharacter*);
I32 sub_008ee00(U32);
void sub_0c84ff0(U32,I32);
struct Clock;
Clock* sub_0a74fc0();

struct HitRecord { U8 data[0x98]; };
struct HitList { U32 count; HitRecord* items; };
struct HitRequest;
class Unk_HitController: public Unk_AnimActionController {
public:
    Unk_HitController();
    ~Unk_HitController() override;
    void Init(Unk_NavCharacter*,Unk_NavControl*) override;
    void CtrlVf38() override;
    void UpdateStatus() override;
    void CtrlVf58() override;
    bool CtrlVf60() const override;
    bool CtrlVf68() const override;
    U32 CtrlVf70() override;
    U32 CtrlVf88(void*) override;
    virtual float vf_90();
    virtual float vf_98();
    virtual void vf_a0(I64,uintptr_t,uintptr_t);
    virtual void vf_a8(HitRequest*);
    virtual void vf_b0(U32,const BoundFrame*);
    virtual void vf_b8();
    virtual void vf_c0();
    virtual bool vf_c8();
    virtual bool vf_d0(const Unk_Vec4&,I32,U32,bool);
    virtual bool vf_d8();
    virtual bool vf_e0(const Unk_Vec4&,const Unk_Vec4&);
    virtual bool vf_e8(const Unk_Vec4&);
    virtual Unk_AiFrame vf_f0();
    virtual bool vf_f8();
    virtual void vf_100(const Unk_Vec4&);
    virtual bool vf_108();
    virtual bool vf_110();
    virtual Unk_AiFrame vf_118();
    virtual void vf_120(const Unk_AiFrame&);
    virtual bool vf_128(Process*,const Unk_Vec4&,const Unk_Vec4&);
    virtual bool vf_130() const;
    virtual Unk_AiFrame vf_138();
    virtual void vf_140(const Unk_Vec4&);
    virtual void vf_148();
    virtual void vf_150(U32,U32,U32,const Unk_AiFrame&,const BoundFrame*,float);
    virtual void vf_158(U32,U32,U32,const BoundFrame*,bool,float);
    virtual Unk_AiFrame vf_160();
    virtual void vf_168(const BoundFrame*);
    virtual void vf_170();
    virtual void vf_178();
    virtual void vf_180();
    virtual void vf_188();
    virtual void vf_190();
    virtual bool vf_198();
    virtual bool vf_1a0(U32,float);
    virtual void vf_1a8();
    virtual bool vf_1b0();
    AnimAction a18,a38,a58,a78,a98,aB8,aD8;
    Unk_AiFrame last;
    I32 field_fc,start,priority;
    Unk_AiFrame stamp;
    I32 field_10c;
    U32 mode,field_114;
    float phase,weight;
    U32 seed,field_124;
    HitRecord *record,*active;
    U64 pad_138;
    Unk_Vec4 point;
    bool flags[8];
    I32 timers[16];
};
static_assert(sizeof(Unk_HitController)==0x1a0,"factory allocation");
using HC=Unk_HitController;
static Unk_AiFrame hitTick(I32 tick) { Unk_AiFrame f; f.m_value=tick; return f; }
static void* hitAnim(const HC* c) { return anim(c->GetCharacter()); }
static bool hitLayer(void* ac,U32 id) {
    auto* l=(void*)sub_09fab70(ac,id);
    return l && slot<bool>(l,0x20) && slot<float>(l,8)>0;
}
static constexpr I32 kNoHitFrame=0xc0000000;


// @func 0x001631b0 sym=_ZN17Unk_HitControllerC2Ev
Unk_HitController::Unk_HitController():a58(0xa9e90e01),a78(0xdc01ed50)
{
    last.m_value=field_fc=start=priority=stamp.m_value=field_10c=mode=0;
    phase=-1;
    weight=1;
    seed=field_124=0;
    record=active=nullptr;
    point.m=_mm_setzero_ps();
    flags[5]=0;
    at<U32>(this,0x151)=0;
    for (auto& f:timers) f=kNoHitFrame;
}

// @func 0x0016b1f0 sym=_ZN17Unk_HitControllerD2Ev
Unk_HitController::~Unk_HitController() {}

// @func 0x0016b200 sym=_ZN17Unk_HitControllerD0Ev


// @func 0x00169ea0
Unk_AnimActionController* sub_0169ea0() { return new HC; }

// @func 0x001632d0
void sub_01632d0(HC* c) { for (auto& f:c->timers) f=kNoHitFrame; }


// @func 0x001632f0
void Unk_HitController::Init(Unk_NavCharacter* p,Unk_NavControl* control)
{
    Unk_AnimActionController::Init(p,control);
    flags[6]=0;
    flags[7]=0;
    flags[3]=0;
    flags[1]=0;
    flags[2]=0;
    seed=sub_0c6f800()&255;
    priority=0;
    last.m_value=stamp.m_value=field_10c=kNoHitFrame;
    flags[0]=0;
    sub_01632d0(this);
}


// @func 0x001633b0
void Unk_HitController::vf_a0(I64 delta,uintptr_t lo,uintptr_t hi)
{
    char* q=(char*)active;
    if (q<(char*)hi && q>=(char*)lo && q) active=(HitRecord*)(q+delta);
    q=(char*)record;
    if (q<(char*)hi && q>=(char*)lo && q) record=(HitRecord*)(q+delta);
}


// @func 0x00163400
U32 sub_0163400(HC*,HitRequest* h) { return at<U8>(h,0x44)?0xb1cfbb99:at<U32>(h,0x40); }


// @func 0x00163ab0
bool sub_0163ab0(HC*,HitRequest* h,HitRecord* entry)
{
    bool result=false;
    if (h && entry) {
        auto* r=at<I32*>(entry,0x58);
        result=true;
        if (r) {
            if (r[0]>=0 && at<U32>(h,0x4c)<(U32)r[0]) return false;
            if (r[1]>=0 && at<U32>(h,0x4c)>(U32)r[1]) return false;
        }
    }
    return result;
}


// @func 0x00163af0
bool sub_0163af0(HC*,HitRequest* h,HitRecord* entry)
{
    bool result=false;
    if (h && entry) {
        auto* r=at<float*>(entry,0x60);
        result=true;
        if (r) {
            if (r[0]>=0 && at<float>(h,0x50)<r[0]) return false;
            if (r[1]>=0 && at<float>(h,0x50)>r[1]) return false;
        }
    }
    return result;
}


// @func 0x00163b40
bool sub_0163b40(HC*,U32 id,HitRecord* entry)
{
    if (!entry) return false;
    U32 count=at<U32>(entry,0x28);
    if (!count) return true;
    for (U32 i=0;i<count;++i) if (at<U32*>(entry,0x20)[i]==id) return true;
    return false;
}


// @func 0x00163cf0
bool sub_0163cf0(HC*,HitRequest* h,const float* range)
{
    if (!h || !range || range[0]<0 || range[1]<0) return true;
    float value=at<float>(h,0x38);
    // Written as the negated compares of 0x163d24 (jbe) and 0x163d2d (setbe): an unordered
    // (NaN) value counts as inside the range.
    return value<0 || (!(range[0]>value) && !(value>range[1]));
}


// @func 0x00167970
bool Unk_HitController::vf_d8() { return flags[0]; }

// @func 0x00167980
bool Unk_HitController::vf_1b0() { return flags[7] && vf_108(); }

// @func 0x00167ba0
Unk_AiFrame Unk_HitController::vf_f0() { return stamp; }

// @func 0x00167bb0
void Unk_HitController::vf_b8()
{
    auto* ac=hitAnim(this);
    const U32 ids[]={0xf39e5c5f,0xa0e45840,0xdc01ed50,0xa9e90e01};
    for (auto id:ids) if (auto* layer=sub_09fa9e0(ac,id)) sub_09f5120(layer, 0, .1f, 1);
}

// @func 0x00167c80
void Unk_HitController::vf_c0()
{
    flags[6]=0;
    flags[7]=0;
    flags[3]=0;
    flags[1]=0;
    flags[2]=0;
    a18.Reset(); a38.Reset(); a58.Reset(); a78.Reset(); a98.Reset(); aB8.Reset(); aD8.Reset();
    record=nullptr;
    active=nullptr;
    phase=-1;
    flags[5]=0;
    field_124=0;
}


// @func 0x00167d20
Unk_ActionPack* sub_0167d20(Unk_ActionPack* p)
{
    return p && p->m_type==0xac710200?p:nullptr;
}

// @func 0x001689c0
float Unk_HitController::vf_98() { return active && a38.m_1c==1?at<float>(active,0x90):.5f; }


// @func 0x001689f0
bool Unk_HitController::CtrlVf60() const
{
    bool busy=a38.m_1c==1;
    if (phase>=0) {
        float current=const_cast<AnimAction&>(a38).GetAnimPhase(hitAnim(this));
        busy=current>=0 && current<=phase;
    }
    return vf_130() || busy;
}


// @func 0x00168a70
bool Unk_HitController::vf_108()
{
    if (a38.m_1c==1 || a58.m_1c==1 || a78.m_1c==1) return true;
    auto* ac=hitAnim(this);
    // Q14: Match the branch order at the return.
    if (hitLayer(ac,0xa9e90e01) || hitLayer(ac,0xdc01ed50)) return true;
    return false;
}

// @func 0x00168b30
bool Unk_HitController::vf_110() { return a78.m_1c==1; }

// @func 0x00168b40
bool Unk_HitController::CtrlVf68() const { return CtrlVf60() && (flags[2] || vf_130()); }

// @func 0x00168b80
U32 Unk_HitController::CtrlVf70() { return CtrlVf60() && (flags[3] || vf_130()); }


// @func 0x001697a0
Unk_AiFrame Unk_HitController::vf_118() { return last; }

// @func 0x001697b0
void Unk_HitController::vf_120(const Unk_AiFrame& frame) { last=frame; }

// @func 0x00169ba0
bool Unk_HitController::vf_130() const { return a98.m_1c==1; }

// @func 0x0016a510
void Unk_HitController::CtrlVf58() {}


// @func 0x0016a520
void Unk_HitController::vf_140(const Unk_Vec4& pos)
{
    if (auto* p=GetCharacter()) {
        auto* space=at<BoundFrame>(p,0xd0).GetParentSpace();
        flags[5]=1;
        point=UnkQ_InvRotate(space->m_rot.m,pos.m-space->m_pos.m);
    }
}


// @func 0x0016a5c0
void Unk_HitController::vf_148()
{
    if (auto* p=GetCharacter()) {
        BoundFrame ref=at<BoundFrame>(p,0xd0);
        aB8.sub_09c80f0(anim(p),0x215c1791,0,&ref,false,false,.2f,.2f,1,2,0);
    }
}


// @func 0x0016a660
void Unk_HitController::vf_168(const BoundFrame* ref)
{
    if (auto* p=GetCharacter()) aD8.sub_09c80f0(anim(p),0xfb0ce100,0,ref,false,false,.6f,.6f,2,2,0);
}

// Q14: the state id is a template argument so that each caller gets its own copy of the
// body, as the originals do (0x16a6e0..0x16a8e0 each hold the full 114-byte body).
template<U32 id>
static void hitRequestState(HC* c)
{
    auto* p=c->GetCharacter();
    if (p && sub_09cd010(sub_09fa100(anim(p),0x7339d08c),id))
        c->aD8.Request(anim(p),id,0,nullptr,-1);
}

// @func 0x0016a6e0
void Unk_HitController::vf_170() { hitRequestState<0x7ac0a82e>(this); }

// @func 0x0016a760
void Unk_HitController::vf_178() { hitRequestState<0x46f9c993>(this); }

// @func 0x0016a7e0
void Unk_HitController::vf_180() { hitRequestState<0x5d3953aa>(this); }

// @func 0x0016a860
void Unk_HitController::vf_188() { hitRequestState<0x22f6344d>(this); }

// @func 0x0016a8e0
void Unk_HitController::vf_190() { hitRequestState<0xfe2b7d2a>(this); }


// @func 0x0016a960
bool Unk_HitController::vf_198()
{
    U32 id=sub_09cd890((Unk_AnimStateLayer*)sub_09fade0(hitAnim(this)));
    // Q14: Match the branch order at the return.
    if (!(id==0x57037f5f || id==0x70fa84db || id==0x6b3a1ee2 || id==0xfb0ce100 || id==0xf35e33c)) return false;
    return true;
}

// @func 0x0016ad80
Unk_AiFrame Unk_HitController::vf_160() { return hitTick(priority); }

// @func 0x0016ad90
void sub_016ad90() {}

// @func 0x0016ada0
bool Unk_HitController::vf_1a0(U32 id,float target)
{
    auto* ac=hitAnim(this);
    bool started=a78.FadeToAnim(ac,id,2,false,false,0,.1f);
    sub_09f5120((AnimLayer*)sub_09f9d20(ac,0xdc01ed50), target, 0, 1);
    return started;
}

// @func 0x0016ae20
void Unk_HitController::vf_1a8() {}

// @func 0x0016ae30
void sub_016ae30() {}

// @func 0x0016ae40
bool sub_016ae40(U16 direction,U16 bits)
{
    if (!bits || direction==bits) return true;
    switch (direction) {
    case 0x10: return (U16)(bits&0x11)!=0;
    case 0x20: return (U16)(bits&0x22)!=0;
    case 0x40: return (U16)(bits&0x44)!=0;
    case 0x80: return (U16)(bits&0x88)!=0;
    default: return false;
    }
}

// @func 0x0016b1e0
void sub_016b1e0() {}

// @func 0x0016b210
float Unk_HitController::vf_90() { return weight; }

// @func 0x0016b220
bool Unk_HitController::vf_f8() { return flags[6]; }

// @func 0x0016b230
Unk_AiFrame Unk_HitController::vf_138() { return hitTick(at<I32>(sub_0a74fc0(),0x10)-start); }


#define HIT_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/controller/hit-controller.cpp"
U32 sub_00ad620(Character*);


// @func 0x00165fc0
void sub_0165fc0(HC* c,HitRequest* h)
{
    if (!h) return;
    U16 kind=at<U16>(h,0);
    if (kind!=2 && kind!=4 && kind!=8) return;
    for (int i=15;i>0;--i) c->timers[i]=c->timers[i-1];
    c->timers[0]=now(c->GetCharacter());
}

// @func 0x00166070
U32 sub_0166070(HC* c)
{
    auto* ac=hitAnim(c);
    if (c->a38.m_1c!=1 || !c->active) return 0;
    struct Phase { float end; U32 id; };
    if (at<void*>(c->active,0x48) && at<I32>(c->active,0x50)>0) {
        float t=c->a38.GetAnimPhase(ac);
        // Q14: Read the phase table through the active entry after checking its count.
        Phase* const& phases = at<Phase*>(c->active, 0x48);
        for (U32 i=0;i<at<U32>(c->active,0x50);++i)
            if (phases[i].end>=t) return phases[i].id==0xf114b39d?c->field_124:phases[i].id;
    }
    return c->field_124;
}

// @func 0x00166100
HitList* sub_0166100(HC*,U32 map,U32 key)
{
    if (!map) return nullptr;
    auto* table=(const Unk_DcMap*)LookupPointerOrDefault(map,nullptr);
    if (!table) return nullptr;
    if (key) if (auto list=sub_0bc4820(table,key)) return (HitList*)list;
    return (HitList*)sub_0bc4820(table,0xf19e22dc);
}

// @func 0x00166160
bool sub_0166160(HC* c,HitRecord* entry)
{
    if (entry && (at<U8>(entry,0x3c)&1)) return true;
    auto* p=c->GetCharacter();
    if (sub_00ad620((Character*)p)==0x70f1401e) return true;
    if (c->a38.m_1c!=1 || !c->active || !(at<float>(c->active,0x38)>0)) return false;
    float phase=c->a38.GetAnimPhase(anim(p));
    return phase<=at<float>(c->active,0x38);
}


// @func 0x00166200
bool sub_0166200(HC* c,U32 id,const BoundFrame* ref,bool mirror,U8 kind,U32 overrideId,
                        float phase,float duration,float fadeIn,float fadeOut,float speed)
{
    c->flags[6]=c->flags[7]=0;
    auto* p=(Process*)c->GetCharacter();
    auto* ac=anim(p);
    auto* info=sub_09f9630(ac);
    sub_09fa7a0(ac);
    auto* layer=sub_09fad80(ac);
    if (!sub_09f99e0(ac,id)) return false;
    sub_0107320(p,id,0,0,mirror);
    float fade=c->CtrlVf60()?.3f:.4f;
    if (fadeIn<0) fadeIn=fade;
    Unk_BoxedValue out,args[4]={{2,0,2},{0,0,6},{0,0,3},{}};
    sub_0a71ca0(&out,nullptr,0,0xd9cb0c6d,p?p->m_pHandle:nullptr,p?p->field_8c:0,args,args+1,args+2,args+3);
    sub_09ce110(layer,255);
    c->a38.sub_09c80f0(ac,0x8fb0e754,phase,ref,false,false,fadeIn,fadeOut,2,2,0);
    Unk_NavCharAnimNotify notify;
    sub_0874e10(&notify,c->a38.m_instanceId);
    notify.field_08=duration;
    notify.field_04=-1;
    notify.field_0c=0x8fb0e754;
    auto& type=at<U32>(info,0x17c);
    if (!kind) type=0x5da36754;
    else if (kind==1) type=0x1711fcae;
    else if (kind==2) type=0x599b4863;
    notify.m_mode=at<U32>(p,0x668);
    sub_0872a20((Unk_NavCharacter*)p,&notify,"",0,"");
    if (overrideId) type=overrideId;
    at<float>(info,0x180)=speed;
    c->mode=0;
    c->phase=duration;
    return true;
}

static float hitDuration(HC* c)
{
    if (!c->active) return 1;
    float a=at<float>(c->active,0xc), b=at<float>(c->active,0x14);
    return a>b?a:b;
}

static inline void hitDeath(HC* c,U32 id,const BoundFrame* ref,float duration,bool mirror,float phase=0,float speed=1)
{
    auto* p=(Process*)c->GetCharacter();
    auto* ac=anim(p);
    auto* info=sub_09f9630(ac);
    sub_09fa7a0(ac);
    auto* layer=sub_09fad80(ac);
    c->mode=1;
    c->phase=duration;
    sub_0107320(p,id,0,0,mirror);
    at<float>(info,0x180)=speed;
    sub_09ce110(layer,255);
    c->a38.sub_09c80f0(ac,0x9c690f1c,phase,ref,false,false,.25f,.25f,2,2,0);
}


// @func 0x00167260
void Unk_HitController::vf_b0(U32 id,const BoundFrame* ref)
{
    float duration=active?at<float>(active,0xc):1;
    if (!ref) ref=&at<BoundFrame>(GetCharacter(),0xd0);
    hitDeath(this,id,ref,duration,false);
}


// @func 0x00167380
bool Unk_HitController::vf_c8()
{
    auto* ac=hitAnim(this);
    auto play=[&](U32 clip,U32 layerId) {
        if (!sub_09f99e0(ac,clip)) return false;
        auto* layer=sub_09f9d20(ac,layerId);
        if (!layer) return false;
        sub_09f5120((AnimLayer*)layer, 1, 0, 1);
        Unk_AnimSimplePlayParams params;
        params.m_89=1;
        return sub_09e1050(layer,clip,&params);
    };
    bool first=play(0x48370502,0xa9e90e01);
    return play(0xc362d59e,0xdc01ed50) || first;
}


// @func 0x00167520
bool Unk_HitController::vf_d0(const Unk_Vec4& point,I32 index,U32,bool kind)
{
    auto* p=GetCharacter();
    if (!p) return false;
    slot<void>(slot<void*>(at<void*>(p,0x610),0x30),0x108);
    // Table stride 8 and index clamped to 2. Last read overlaps the static guard.
    static const U32 regular[]={0xc87b60cb,0xdabb83d6,0xf6865430,0xf8b2c1b5,
                                0x86192f4a,0x882dbacf,0xb26a5d07,0xba71780d,1};
    static const U32 alt[]={0x4c900734,0x5e50e429,0xb8334019,0xb607d59c,
                            0xc8ac3b63,0xc698aee6,0xf76a47a,0x76d8170,1};
    auto& frame=at<BoundFrame>(p,0xd0);
    auto loc=frame.GetLocatorWs();
    Unk_Vec4 delta=point.m-loc.m_pos.m;
    auto dir=unit(UnkQ_InvRotate(loc.m_rot.m,delta.m),_mm_setr_ps(0,0,1,0));
    float angle=atan2f(dir[0],dir[2])*57.29578f;
    sub_0867170(p);
    int sector=angle>-45 && angle<=45?0:angle>45 && angle<=135?1:angle>-135 && angle<=-45?2:3;
    index=index<0?0:index>2?2:index;
    auto* ids=at<U8>(p,0x178)==sub_0062ac0()?alt:regular;
    U32 id=ids[2*sector+index];
    if (!id) return false;
    BoundFrame ref=frame;
    ref.sub_0a7c0a0(sub_0c6e0b0(delta));
    flags[2]=1;
    flags[3]=0;
    id=at<Unk_AnimOverlays*>(anim(p),0x48)->sub_09eea90(id);
    return sub_0166200(this,id,&ref,false,kind,0,0,.2f,.2f,-1,1);
}


// @func 0x00167870
bool Unk_HitController::vf_e8(const Unk_Vec4& target)
{
    auto* p=GetCharacter();
    if (!p) return false;
    flags[2]=1;
    flags[3]=0;
    active=nullptr;
    auto& frame=at<BoundFrame>(p,0xd0);
    BoundFrame ref=frame;
    ref.sub_0a7c0a0(sub_0c6e0b0(target.m-frame.GetLocatorWs().m_pos.m));
    bool ok=sub_0166200(this,0x3f6f9c2e,&ref,false,0,0x630168ff,0,1,.2f,-1,1);
    flags[7]=1;
    return ok;
}


// @func 0x001679a0
bool Unk_HitController::vf_e0(const Unk_Vec4& forward,const Unk_Vec4& direction)
{
    auto* p=GetCharacter();
    if (!p) return false;
    float d=dot(forward.m,direction.m);
    auto side=unit(_mm_setr_ps(-forward.m[2],0,forward.m[0],0),_mm_setr_ps(0,0,1,0));
    U32 id=d>.707f?0x9fe8be51:d<-.707f?0x6550c8de:dot(side,direction.m)<0?0xb85400ac:0x17a9630e;
    BoundFrame ref=at<BoundFrame>(p,0xd0);
    ref.sub_0a7c0a0(sub_0c6e0b0(forward));
    flags[2]=1;
    flags[3]=0;
    active=nullptr;
    stamp.m_value=now(GetContextProcess());
    bool ok=sub_0166200(this,id,&ref,false,0,0x630168ff,0,1,.2f,-1,1);
    flags[6]=1;
    return ok;
}


// @func 0x00169bb0
bool Unk_HitController::vf_128(Process* other,const Unk_Vec4& pos,const Unk_Vec4& dir)
{
    auto* p=GetCharacter();
    auto* ac=anim(p);
    sub_09f9630(ac);
    BoundFrame ref;
    flags[4]=0;
    if (Unk_TypeRecordIsA(other->field_38,g_156feb0)) return false;
    auto& source=at<BoundFrame>(other,0xd0);
    auto right=axisX(source.GetLocatorWs().m_rot.m);
    auto& frame=at<BoundFrame>(p,0xd0);
    U32 id=dot(axisZ(frame.GetLocatorWs().m_rot.m),dir.m)>0?0x3ab1a687:0xf7537892;
    bool mirror=dot(frame.GetLocatorWs().m_pos.m-pos.m,right)<0;
    sub_0107320((Process*)p,id,0,0,mirror);
    ref=source;
    ref.sub_0a7c0a0(sub_0c6e0b0(dir));
    flags[4]=1;
    a98.sub_09c80f0(ac,0x4f21c69b,0,&ref,false,false,.2f,.2f,2,2,0);
    return true;
}


// @func 0x0016a9c0
void Unk_HitController::vf_150(U32 map,U32 key,U32 index,const Unk_AiFrame& when,const BoundFrame* ref,float t)
{
    auto* p=sub_0095ba0((Process*)GetCharacter());
    if (!p) return;
    auto* list=sub_0166100(this,map,key);
    RECON_ASSERT(list,"pHitList",HIT_FILE,"NetHitReaction",0x973);
    if (!list || index>=list->count) return;
    auto* status=slot<void*>(p,0x7f8);
    if (CtrlVf60() && when.m_value<=priority) return;
    if (status && when.m_value>at<I32>(status,0x374)) return;
    priority=when.m_value;
    flags[2]=1;
    record=&list->items[index];
    if (!at<U8>(record,0x1d)) active=record;
    sub_0166200(this,at<U32>(record,0),ref,at<U32>(record,0x34)&1,at<U8>(record,0x10),0,t,hitDuration(this),-1,-1,1);
    vf_120(hitTick(now(p)));
}


// @func 0x0016aba0
void Unk_HitController::vf_158(U32 map,U32 key,U32 index,const BoundFrame* ref,bool mirror,float t)
{
    if (CtrlVf60() || !sub_0095ba0((Process*)GetCharacter())) return;
    auto* list=sub_0166100(this,map,key);
    RECON_ASSERT(list,"pHitList",HIT_FILE,"NetDeathReaction",0x995);
    if (!list || index>=list->count) return;
    flags[2]=1;
    record=&list->items[index];
    if (!at<U8>(record,0x1d)) active=record;
    hitDeath(this,at<U32>(record,0),ref,t,mirror);
}


#include "unk/startup.h"
struct alignas(16) HitCandidate { const Unk_9f99e0_Entry* clip; HitRecord* entry; U32 index; float phase,blend,error; bool mirror; U8 pad_21[15]; BoundFrame frame; };
struct alignas(16) HitQuery { U8 data[0x400]; };
bool sub_0163d40(HC*,HitRecord*,U32,HitQuery*,bool,HitCandidate*);


// @func 0x00163410
U16 sub_0163410(HC* c,HitRequest* h)
{
    auto dir=at<Unk_Vec4>(h,0x10).m;
    auto rot=at<BoundFrame>(c->GetCharacter(),0xd0).GetLocatorWs().m_rot;
    auto local=UnkQ_InvRotate(rot.m,_mm_blend_ps(dir,_mm_setzero_ps(),2));
    float angle=atan2f(local[0],local[2])*57.29578f;
    U16 quarter=angle<=-135 || angle>=135?0x10:angle<=45 && angle>=-45?0x20:angle<45?0x40:0x80;
    return quarter | (angle>=-90 && angle<=90?2:1) | (angle<0?4:8);
}


// @func 0x00163b70
bool sub_0163b70(HC* c,void* rule)
{
    auto* p=c->GetCharacter();
    if (!rule || !p) return true;
    I32 limit=(I32)(at<float>(rule,4)*300);
    I32 time=now(p);
    U32 n=0;
    while (n<16 && time-c->timers[n]<limit) ++n;
    return n>=at<U32>(rule,0);
}


// @func 0x00163590
U32 sub_0163590(HC* c,HitList* list,HitQuery* query,bool special,bool alternate,HitCandidate* out,U32 max)
{
    U32 mood=sub_08682a0(c->GetCharacter());
    auto* h=at<HitRequest*>(query,0x3f0);
    U32 key=alternate?0x9bfd4222:sub_0163400(c,h);
    U16 direction=sub_0163410(c,h);
    if (!max || !list->count) return 0;
    U32 mask=at<U32>(h,0x3c);
    U32 required=mask&0x60000000?0:mask&0x1000000?0x1000000:mask&0x800000?0x800000:mask&0x400000;
    U32 n=0;
    for (U32 i=0;i<list->count && n<max;++i) {
        auto* e=&list->items[i];
        if (!at<U32>(e,0)) continue;
        I32 filter=at<I32>(e,0x54);
        if (filter>=0 && (U32)filter!=mood) continue;
        U16 dir=at<U16>(e,0x1e);
        if (dir && !(dir&direction)) continue;
        if (!(at<U16>(e,0x30)&at<U16>(h,0))) continue;
        U32 flags=at<U32>(e,0x2c);
        if (!(mask&0xfe3fffff&flags) || special!=(at<U8>(e,0x1d)==2)) continue;
        if (required && !(flags&required)) continue;
        auto* request=at<HitRequest*>(query,0x3f0);
        if (!sub_0163ab0(c,request,e) || !sub_0163af0(c,request,e) || !sub_0163b40(c,key,e) ||
            !sub_0163b70(c,at<void*>(e,0x40))) continue;
        request=at<HitRequest*>(query,0x3f0);
        if (!sub_0163cf0(c,request,at<float*>(e,0x68))) continue;
        if ((at<U8>(e,0x34)&0x40) && at<U8>(request,0x48) && slot<bool>(g_156a488,0x50)) continue;
        if (sub_0163d40(c,e,i,query,at<U32>(e,0x34)&1,out+n)) ++n;
    }
    return n;
}


// @func 0x00167100
HitList* sub_0167100(HC* c,U32 map,U32 key) { return sub_0166100(c,map,key); }

// @func 0x00167160
void sub_0167160(HC* c,U32 id,const BoundFrame* ref,bool mirror,float phase,float duration,float speed)
{
    hitDeath(c,id,ref,duration,mirror,phase,speed);
}


// @func 0x00168740
void Unk_HitController::UpdateStatus()
{
    auto* ac=hitAnim(this);
    if (flags[6] && vf_108()) flags[0]=1;
    else if (flags[0]) flags[0]=0;
    a18.Update(ac); a38.Update(ac); a58.Update(ac); a78.Update(ac);
    a98.Update(ac); aB8.Update(ac); aD8.Update(ac);
    if ((CtrlVf60() || a78.m_1c==1 || a98.m_1c==1) && !vf_d8()) start=at<I32>(sub_0a74fc0(),0x10);
    auto fade=[&](AnimAction& action,U32 id) {
        if (action.m_1c>=2) {
            sub_09f5120((AnimLayer*)sub_09f9d20(ac,id), 0, .1f, 1);
            action.Reset();
        }
    };
    fade(a58,0xa9e90e01);
    fade(a78,0xdc01ed50);
    if (aB8.m_1c>=2) aB8.Reset();
    auto* instance=a38.GetTransitionDestInstance(ac);
    if (active && at<void*>(active,0x70) && a38.m_1c!=0 && instance && a38.m_1c==1) {
        float dt=GetProcessDeltaTime();
        float t=instance->sub_09e2e50();
        auto* range=at<float*>(active,0x70);
        float goal=range[1]>=t && t>=range[0]?1.f:0.f;
        float step=dt*2.5f;
        step=step>0?step:0;
        float diff=goal-weight;
        weight+=diff<0?(diff>-step?diff:-step):(diff<step?diff:step);
    } else {
        float goal=active && (at<U8>(active,0x34)&0x20)?0:1;
        if (weight!=goal) weight=goal;
    }
}


// @func 0x00168bc0
const char* sub_0168bc0(HC*,I32 flags)
{
    static char buf[128];
    buf[0]=0;
    const char* names[]={"Front90 ","Back90 ","Left90 ","Right90 ","Front180 ","Back180 ","Left180 ","Right180 "};
    for (int i=0;i<8;++i)
        if (flags&(1<<((i+4)%8))) __builtin_strcpy(buf+strlen(buf),names[i]);
    if (!*buf) sprintf(buf,"<unknown-dir %d>",flags);
    return buf;
}


// @func 0x00168d40
const char* sub_0168d40(HC*,U32 id)
{
    switch (id) {
    case 1:return "Arrow";
    case 2:return "BulletPistol";
    case 4:return "BulletMg";
    case 8:return "BulletSg";
    case 0x10:return "BulletPistolUber";
    case 0x40:return "ExplosionStrong";
    case 0x80:return "ExplosionWeak";
    case 0x100:return "FireStrong";
    case 0x200:return "FireWeak";
    case 0x400:return "ThrownObject";
    case 0x800:return "Melee";
    case 0x1000:return "Shove";
    case 0x2000:return "Water Gun";
    default:return "<unknown-attack>";
    }
}


// @func 0x001693c0
void Unk_HitController::vf_100(const Unk_Vec4& target)
{
    active=nullptr;
    auto* p=GetCharacter();
    auto* ac=anim(p);
    auto* nav=GetNavControl();
    auto& frame=at<BoundFrame>(p,0xd0);
    auto* parent=frame.GetParentSpace();
    Locator loc=frame.GetLocatorWs();
    BoundFrame ref=frame;
    auto dir=_mm_blend_ps(target.m-ref.GetLocatorWs().m_pos.m,_mm_setzero_ps(),2);
    bool front=dot(dir,axisZ(ref.GetLocatorWs().m_rot.m))>0;
    if (!front) dir=_mm_setzero_ps()-dir;
    U32 id=front?0xe02815de:0x9c2a84f4;
    U32 alt=front?0x40532268:0xf44b246c;
    ref.sub_0a7c0a0(sub_0c6e230(dir,_mm_setr_ps(0,1,0,0),true));
    auto sample=frame.GetLocatorWs();
    bool accepted=false;
    if (sub_09dc710(ac,id,0x76655cc5,&sample,0,0,0,1)) {
        auto pose=ref.GetLocatorWs();
        auto end=UnkQ_Rotate(pose.m_rot.m,sample.m_pos.m)+pose.m_pos.m;
        auto local=UnkQ_InvRotate(parent->m_rot.m,end-parent->m_pos.m);
        accepted=nav->sub_089f670(at<Unk_Vec4>(p,0x110),local);
    }
    if (!accepted) {
            id=alt;
            if (!sub_09dc710(ac,id,0x76655cc5,&sample,0,0,0,1)) return;
    }
    sub_0166200(this,id,&ref,false,0,0,0,hitDuration(this),.3f,-1,1);
    flags[2]=flags[3]=0;
}


// @func 0x0016a440
void sub_016a440(Process* p,U32 id,const BoundFrame* ref)
{
    auto* ctrl=slot<HC*>(at<void*>(p,0x610),0x60);
    auto* other=at<void*>(at<void*>(at<void*>(p,0x610),8),0x18);
    if (auto* object=slot<void*>(other,0xe0)) slot<void>(object,8);
    sub_0107320(p,id,0,0,false);
    ctrl->a98.sub_09c80f0(anim(p),0x4f21c69b,0,ref,false,false,.2f,.2f,2,2,0);
    ctrl->flags[4]=0;
}


// @func 0x0016ae90
void sub_016ae90(HC* c,const char* label,U32 first,U32 last,U32 exclude,U32,void*,HitList* list,U32* ids,U32 count)
{
    auto* p=c->GetCharacter();
    U32 moods=sub_08682b0(p);
    for (U32 bit=first;bit<=last && (I32)bit>=0;bit<<=1) {
        U32 kind=bit&~exclude;
        if (!kind) continue;
        for (U32 i=0;i<moods;++i) {
            I32 mood=sub_008ee00(i);
            if (!at<void*>(p,0x998+i*8)) continue;
            for (U16 dir=0x10;dir<=0x80;dir<<=1)
                for (U32 mode=2;mode<=8;mode*=2)
                    for (U32 j=0;j<count;++j) {
                        U32 id=ids[j];
                        if (!id || (!strcmp(label,"HIT") && !(kind&0x1c00000) && id==0x9c4fb3b0)) continue;
                        bool found=false;
                        for (U32 k=0;k<list->count;++k) {
                            auto* e=&list->items[k];
                            if (!at<U32>(e,0) || (at<I32>(e,0x54)>=0 && at<I32>(e,0x54)!=mood)) continue;
                            if (at<void*>(e,0x40) || at<void*>(e,0x58) || at<void*>(e,0x60) || at<void*>(e,0x68)) continue;
                            if (!(at<U16>(e,0x30)&mode) || (at<U32>(e,0x2c) && !(at<U32>(e,0x2c)&kind))) continue;
                            if (sub_016ae40(dir,at<U16>(e,0x1e)) && sub_0163b40(c,id,e)) { found=true; break; }
                        }
                        if (!found) { sub_0c84ff0(1,1); sub_0c84ff0(1,0); }
                    }
        }
    }
}


#include "unk/ailib.h"
float sub_0870f40(Process*,bool);
void sub_0871f50(Character*);
BoundFrame sub_0197210(const Unk_CoverActionPack*,float);


// @func 0x00168e30
const char* sub_0168e30(HC*,U32 state)
{
    static char buf[512];
    const char* names[]={
        "Additive Only ","Spawning ","Idle ","Moving ","Walking ","Running ","Sprinting ",
        "CoverHighLeft ","CoverHighRight ","CoverLowLeft ","CoverLowRight ",
        "CoverHighLeftAim ","CoverHighRightAim ","CoverLowLeftAim ","CoverLowRightAim ",
        "CoverHighLeftHide ","CoverHighRightHide ","CoverLowLeftHide ","CoverLowRightHide ",
        "Climbing ","Turret ","CombatWildFire ","Armor ","ArmorDestroyed ","ArmorMasterDestroyed ",
        "Perch ","Injured ","MeleeDown ","InfectedSleeping ","InfectedFrenzy ","InfectedMeleeCharge "};
    buf[0]=0;
    for (U32 i=0;i<31;++i) {
        U32 bit=i<27?i:i==27?29:i==28?30:i==29?28:27;
        if (state&(1u<<bit)) __builtin_strcpy(buf+strlen(buf),names[bit]);
    }
    if (!*buf) sprintf(buf,"<unknown-state %d>",state);
    return buf;
}


// @func 0x001697c0
float sub_01697c0(HC* c,void* pack,BoundFrame* out)
{
    auto* p=c->GetCharacter();
    auto& frame=at<BoundFrame>(p,0xd0);
    auto pos=frame.GetLocatorWs().m_pos.m;
    auto& base=at<BoundFrame>(pack,0xd0);
    BoundFrame ref=base;
    auto center=base.GetLocatorWs().m_pos.m;
    auto extent=axisX(base.GetLocatorWs().m_rot.m)*_mm_set1_ps(at<float>(pack,0x140));
    auto a=center+extent;
    auto span=(center-extent)-a;
    float length2=dot(span,span);
    float t=dot(pos-a,span)/(length2>1.17549435e-38f?length2:1.17549435e-38f);
    ref.sub_0a7c000(a+span*_mm_set1_ps(t<0?0:t>1?1:t));
    auto* ac=anim(p);
    U32 id=at<U32>(pack,0x13c);
    const float reject=-3.402823466e38f;
    if (!id) return reject;
    Locator pose(_mm_setzero_ps(),_mm_setr_ps(0,0,0,1));
    auto loc=ref.GetLocatorWs();
    if (!sub_09dcc40(ac,id,&loc,&pose,false)) return reject;
    auto d=pose.m_pos.m-pos;
    float distance=dot(d,d);
    if (distance>1) return reject;
    float alignment=dot(axisZ(pose.m_rot.m),axisZ(frame.GetLocatorWs().m_rot.m));
    if (alignment<.1f) return reject;
    if (out) *out=ref;
    return 10+alignment-distance;
}


// @func 0x00169fd0
void sub_0169fd0(Process* first,Process* second)
{
    auto& a=at<BoundFrame>(first,0xd0);
    auto& b=at<BoundFrame>(second,0xd0);
    auto pos=a.GetLocatorWs().m_pos;
    auto delta=pos.m-b.GetLocatorWs().m_pos.m;
    auto forward=axisZ(a.GetLocatorWs().m_rot.m);
    auto facing=axisZ(b.GetLocatorWs().m_rot.m);
    BoundFrame frameA,frameB;
    frameA=a;
    bool front=dot(forward,delta)<0, same=dot(forward,facing)>0;
    U32 idA=front?(same?0xe27fefc:0x1615ca4e):(same?0xb3f812de:0xb5faa6a7);
    U32 idB=front?(same?0x364d825:0x1b56ec97):(same?0xbebb3407:0xb8b9807e);
    frameA.sub_0a7c0a0(sub_0c6e0b0(_mm_setzero_ps()-delta));
    frameB=frameA;
    sub_016a440(first,idA,&frameA);
    sub_016a440(second,idB,&frameB);
}


// @func 0x001680f0
bool sub_01680f0(Process* p)
{
    if (!p) return false;
    auto& ref=at<BoundFrame>(p,0xd0);
    auto* parent=ref.GetParentSpace();
    auto prev=parent->m_pos.m+UnkQ_Rotate(parent->m_rot.m,at<Unk_Vec4>(p,0x950).m);
    auto start=ref.GetLocatorWs().m_pos.m;
    auto end=start+(start-prev);
    auto span=end-start;
    auto mid=end+(start-end)*_mm_set1_ps(.5f);
    float radius=__builtin_sqrtf(dot(span,span))+sub_0870f40(p,false);
    Unk_AiProcessHandle targets[8];
    Unk_AiVec4 sphere(_mm_blend_ps(mid,_mm_set1_ps(radius),8));
    RECON_ASSERT(g_161f5c0,"s_pAiPotentialTargets","../../shared/src\\ailib/util/potential-targets.h","Get",0x17);
    U32 n=g_161f5c0->sub_06e1800(sphere,targets,8);
    for (U32 i=0;i<n;++i) {
        auto& h=targets[i];
        auto* raw=h.m_pRec?h.m_pRec->m_pProcess:nullptr;
        if (raw && h.m_id && raw->field_8c==h.m_id && h.m_id==p->field_8c) continue;
        auto* other=(Process*)sub_0095ba0(Unk_ProcessFromHandle(h.m_pRec,h.m_id));
        auto& frame=at<BoundFrame>(other,0xd0);
        frame.GetLocatorWs();
        sub_0870f40(other,false);
        auto pos=frame.GetLocatorWs().m_pos.m;
        if (!(dot(frame.GetLocatorWs().m_pos.m-start,_mm_blend_ps(span,_mm_setzero_ps(),10))>0)) continue;
        float t=dot(pos-start,span)/dot(span,span);
        auto delta=pos-(start+span*_mm_set1_ps(t<0?0:t>1?1:t));
        float distance=__builtin_sqrtf(dot(delta,delta));
        float d=sub_0870f40(p,false);
        if (d+sub_0870f40(other,false)>distance) {
            if (!other) return false;
            auto* target=(Process*)sub_0095ba0(Unk_ProcessFromHandle(other->m_pHandle,other->field_8c));
            if (!target || slot<bool>(target,0xa58)) return false;
            sub_0169fd0(target,p);
            return true;
        }
    }
    return false;
}


// @func 0x00167d40
void Unk_HitController::CtrlVf38()
{
    auto* p=GetCharacter();
    auto* ac=anim(p);
    if (flags[1] && a38.m_1c!=1) sub_0871f50((Character*)p);
    if (vf_130() && flags[4]) sub_01680f0((Process*)p);
    if (!active) return;
    auto* dest=a38.GetTransitionDestInstance(ac);
    auto* layer=sub_09fad80(ac);
    auto* current=sub_09fbd30(layer);
    float t=-1;
    if (dest && dest==current && dest->sub_09e2b40()==0x8fb0e754) t=dest->sub_09e2e50();
    else if (a38.m_1c!=1) {
        if (current) current->sub_09e2b40();
        active=nullptr;
        return;
    }
    if (!(t>=at<float>(active,0x14))) {
        auto* window=at<float*>(active,0x88);
        if (!window || !(t>=window[0] && t<=window[1])) return;
        slot<Unk_Vec4>(p,0x660);
        GetNavControl();
        if (!(at<U8>(p,0x5f0)&2)) return;
        a18.sub_09c80f0(ac,0x5d2424dc,0,nullptr,false,false,.5f,.2f,0,4,0);
    } else if (sub_09cd840(layer)) {
        active=nullptr;
        a18.Reset();
        return;
    } else {
        float fade=at<float>(active,0x18);
        U8 kind=at<U8>(active,0x10);
        if (kind==1) {
            a18.sub_09c80f0(ac,0x85510166,0,nullptr,false,false,fade,fade,0,at<U8>(active,0x1c),0);
            Unk_NavCharAnimNotify notify;
            sub_0874e10(&notify,a18.m_instanceId);
            notify.field_08=0;
            notify.m_mode=sub_08671d0(p);
            notify.field_04=0;
            sub_0872a20(p,&notify,"",0,"");
        } else {
            auto* pack=kind==2?sub_0167d20(slot<Unk_ActionPack*>(p,0x850)):nullptr;
            if (pack) {
                auto ref=sub_0197210((Unk_CoverActionPack*)pack,0);
                a18.sub_09c80f0(ac,0xbf143cc0,0,&ref,false,false,fade,fade,0,at<U8>(active,0x1c),0);
            } else a18.sub_09c80f0(ac,0x5d2424dc,0,nullptr,false,false,fade,fade,0,at<U8>(active,0x1c),0);
        }
    }
    active=nullptr;
}

float sub_09e7ec0(void*,void*,void*);
Unk_Vec4 sub_0c6e230(const Unk_Vec4&,const Unk_Vec4&,bool);
extern Unk_SsManager g_1642b90;
void sub_0776d40(Unk_SsManager*,const char*,...);


// @func 0x00164c60
float sub_0164c60(HC* c,U32 skel,const Unk_9f99e0_Entry* clip,const Unk_Vec4* center,const Unk_Vec4* left,const Unk_Vec4* right,bool debug,float phase)
{
    const U32 ids[]={0x19d64d2a,0xee5e647c,0x5dd8baae};
    const Unk_Vec4* pts[]={center,left,right};
    float errors[3];
    for (U32 i=0;i<3;i++) {
        Locator loc;
        if (!sub_09dc5f0(skel,clip,ids[i],&loc,false,false,0,phase)) return -1;
        auto d=pts[i]->m-loc.m_pos.m;
        errors[i]=sqrtf(dot(d,d));
    }
    if (debug) {
        at<BoundFrame>(c->GetCharacter(),0xd0).GetLocatorWs();
        char buf[3][128];
        for (U32 i=0;i<3;i++) sub_01316e0(buf[i],"%0.3f",(double)errors[i]);
    }
    return __builtin_fmaxf(errors[0],__builtin_fmaxf(errors[1],errors[2]));
}


// @func 0x00164f40
Unk_Vec4 sub_0164f40(HC* c,HitCandidate* item,HitRequest* h)
{
    auto* p=c->GetCharacter();
    auto& frame=at<BoundFrame>(p,0xd0);
    auto* parent=frame.GetParentSpace();
    Locator loc=frame.GetLocatorWs();
    if (!item || !item->entry) return loc.m_rot;
    U32 flags=at<U32>(item->entry,0x34);
    if (flags&4) {
        U32 skel=slot<U32>(p,0x2c0,0);
        Locator aligned=loc;
        return sub_09dce40(skel,item->clip,&loc,&aligned,item->mirror,item->phase)?aligned.m_rot:loc.m_rot;
    }
    auto dir=c->flags[5]?parent->m_pos.m+UnkQ_Rotate(parent->m_rot.m,c->point.m)-loc.m_pos.m:at<Unk_Vec4>(h,0x10).m;
    dir=unit(_mm_blend_ps(dir,_mm_setzero_ps(),2),_mm_set_ss(1));
    if (!(flags&2)) dir=_mm_setzero_ps()-dir;
    return sub_0c6e230(dir,_mm_setr_ps(0,1,0,0),true);
}


// @func 0x001651e0
Unk_Vec4 sub_01651e0(HC* c,HitCandidate* item,const Unk_Vec4& rot)
{
    auto* p=c->GetCharacter();
    auto* nav=c->GetNavControl();
    U32 skel=slot<U32>(p,0x2c0,0);
    auto& frame=at<BoundFrame>(p,0xd0);
    auto* parent=frame.GetParentSpace();
    frame.GetLocatorWs();
    Unk_Vec4 local=at<Unk_Vec4>(p,0x110),corrected;
    if (nav->sub_089f900(local) && nav->sub_089f9c0(local,&corrected,1)) local=corrected;
    auto pos=parent->m_pos.m+UnkQ_Rotate(parent->m_rot.m,local.m);
    Locator origin(pos,rot.m),sample=origin;
    sub_09dc800(skel,item->clip,&origin,0xeb87513f,&sample,item->mirror,item->phase);
    Locator base(_mm_setzero_ps(),_mm_setr_ps(0,0,0,1)),offset=base;
    if (sub_09dc800(skel,item->clip,&base,0xeb87513f,&offset,item->mirror,item->phase))
        pos+=UnkQ_Rotate(sample.m_rot.m,UnkQ_InvRotate(offset.m_rot.m,_mm_setzero_ps()-offset.m_pos.m));
    return pos;
}


// @func 0x00163d40
bool sub_0163d40(HC* c,HitRecord* entry,U32 index,HitQuery* query,bool mirror,HitCandidate* out)
{
    if (!entry || !out) return false;
    auto* p=c->GetCharacter();
    auto* ac=anim(p);
    auto* clip=sub_09f99e0(ac,at<U32>(entry,0));
    sub_09f8930(ac);
    if (!clip) {
        sub_0776d40(&g_1642b90,"[%s] Can't find hit anim '%s'\n",slot<const char*>(p,0x30),"");
        return false;
    }
    alignas(16) U8 params[0x390];
    memcpy(params,query->data,0x390);
    float start=at<float>(entry,4),end=at<float>(entry,8);
    at<float>(params,0)=start;
    at<float>(params,4)=end;
    params[0xd]=mirror;
    float phase=start;
    if (end>start) phase=__builtin_fmaxf(start,__builtin_fminf(end,sub_09e7ec0((void*)clip,params,nullptr)));
    float error=sub_0164c60(c,slot<U32>(p,0x2c0,0),clip,&at<Unk_Vec4>(query,0x3d0),&at<Unk_Vec4>(query,0x390),&at<Unk_Vec4>(query,0x3b0),false,phase);
    float t=__builtin_fmaxf(0,__builtin_fminf(1,(error-.1f)/.4f));
    out->clip=clip;
    out->entry=entry;
    out->index=index;
    out->phase=phase;
    out->blend=.1f*(1-t)+.4f*t;
    out->error=error;
    out->mirror=mirror;
    BoundFrame ref=at<BoundFrame>(p,0xd0);
    auto rot=sub_0164f40(c,out,at<HitRequest*>(query,0x3f0));
    auto pos=sub_01651e0(c,out,rot);
    ref.sub_0a7c000(pos);
    ref.sub_0a7c0a0(rot);
    out->frame=ref;
    return true;
}


// @func 0x001654f0
U32 sub_01654f0(HC* c,HitCandidate* items,U32 count)
{
    if (!items || !count) return 0xffff;
    auto* p=c->GetCharacter();
    anim(p);
    slot<U32>(p,0x2c0,0);
    U32 special[256],all[256],n=0,m=0;
    for (U32 i=0;i<count;i++) {
        if (!items[i].entry) continue;
        if (n<256) all[n++]=i;
        if (at<void*>(items[i].entry,0x40) && m<256) special[m++]=i;
    }
    if (m) return special[c->seed++%m];
    return n?all[c->seed++%n]:0xffff;
}


// @func 0x00164280
U32 sub_0164280(HC* c,HitList* list,HitRequest* h,bool special,HitCandidate* out,U32 max)
{
    if (!list || !at<I32>(g_15761d0,0xcc)) return 0;
    auto* p=c->GetCharacter();
    auto* joints=(void*)sub_09f8930(anim(p));
    I32 right=sub_07e00e0((Process*)p,0x43cd3726),left=sub_07e00e0((Process*)p,0x756e4e81);
    if (left<0 || right<0) return 0;
    auto loc=at<BoundFrame>(p,0xd0).GetLocatorWs();
    HitQuery query{};
    query.data[0x10]=1;
    at<U16>(&query,0x12)=300;
    at<Unk_Vec4>(&query,0x20)=at<Unk_Vec4>(&query,0x60)=_mm_setr_ps(0,1,0,0);
    at<Unk_Vec4>(&query,0x40)=at<Unk_Vec4>(&query,0x80)=_mm_setr_ps(0,0,0,1);
    at<Unk_Vec4>(&query,0x50)=_mm_set_ss(1);
    at<Unk_Vec4>(&query,0x70)=_mm_setr_ps(0,0,1,0);
    const I32 indices[]={0,left,right};
    const U32 ids[]={0x19d64d2a,0xee5e647c,0x5dd8baae};
    const U32 offsets[]={0x3d0,0x390,0x3b0};
    for (U32 i=0;i<3;i++) {
        auto joint=*sub_09f6a80(joints,indices[i]);
        U32 off=0x90+i*0x30;
        query.data[off]=1;
        at<U32>(&query,off+4)=ids[i];
        joint.m_pos=UnkQ_InvRotate(loc.m_rot.m,joint.m_pos.m-loc.m_pos.m);
        joint.m_rot=UnkQ_Mul(UnkQ_Conj(loc.m_rot.m),joint.m_rot.m);
        at<Unk_Vec4>(&query,off+0x10)=joint.m_pos;
        at<Locator>(&query,offsets[i])=joint;
    }
    at<HitRequest*>(&query,0x3f0)=h;
    I32 mode=at<I32>(g_15761d0,0xcc);
    if (mode==2) {
        I32 index=at<I32>(g_15761d0,0xd0)%(I32)list->count;
        auto* entry=&list->items[index];
        return sub_0163d40(c,entry,index,&query,at<U32>(entry,0x34)&1,out);
    }
    if (mode!=3) {
        if (at<U8>(h,0x46))
            if (auto n=sub_0163590(c,list,&query,special,true,out,max)) return n;
        U32 n=sub_0163590(c,list,&query,special,false,out,max);
        if (n || special) return n;
        if (at<U8>(h,0x46))
            if (auto count=sub_0163590(c,list,&query,true,true,out,max)) return count;
    }
    return sub_0163590(c,list,&query,true,false,out,max);
}

#include "unk/msg.h"

extern U8 g_15dee08[];
U32 sub_00ad620(Character*);
bool sub_01073e0(Process*,U32,float,float);
void sub_0427fb0(U32,U32,U32,U32,float,float,const Locator*);
void sub_04284d0(U32,U32,U32,U32,float,const Locator*,bool);
static_assert(sizeof(HitCandidate)==0x90,"candidate stride");
struct Unk_DeathHintPtr {
    Unk_DeathHintPtr(): m_pRec(NULL),m_id(0) {}
    Unk_ProcessHandleRec* m_pRec;
    U32 m_id,pad_0c;
};
U32 sub_0235bb0(const Unk_Vec4&,const Unk_Vec4&,Unk_DeathHintPtr*,U32);


// @func 0x00166be0
bool sub_0166be0(HC* c)
{
    auto* p=c->GetCharacter();
    auto* pack=slot<Unk_ActionPack*>(p,0x850);
    if ((pack && pack->m_type!=0xac710204) || sub_0869260(p)) return false;
    auto pos=at<BoundFrame>(p,0xd0).GetLocatorWs().m_pos;
    Unk_DeathHintPtr hints[32];
    U32 n=sub_0235bb0(pos,_mm_set1_ps(5),hints,32);
    BoundFrame ref;
    float best=-__FLT_MAX__;
    void* chosen=nullptr;
    for (U32 i=0;i<n;++i) {
        auto* hint=Unk_ProcessFromHandle(hints[i].m_pRec,hints[i].m_id);
        BoundFrame temp;
        float score=sub_01697c0(c,hint,&temp);
        if (score>best) {
            best=score;
            ref=temp;
            chosen=hint;
        }
    }
    if (!chosen) return false;
    auto* ac=anim(p);
    c->mode=1;
    sub_0107320((Process*)p,at<U32>(chosen,0x13c),0,0,false);
    c->a38.sub_09c80f0(ac,0x9c690f1c,0,&ref,false,false,c->CtrlVf60()?.3f:.1f,1,0,3,0);
    c->phase=1;
    return true;
}

static void hitHistory(HC* c,HitRequest* h)
{
    U16 kind=at<U16>(h,0);
    if (kind!=2 && kind!=4 && kind!=8) return;
    for (int i=15;i>0;--i) c->timers[i]=c->timers[i-1];
    c->timers[0]=now(c->GetCharacter());
}
static float hitStart(HitRecord* entry,float start,float* speed)
{
    auto* range=entry?at<float*>(entry,0x78):nullptr;
    auto* rates=entry?at<float*>(entry,0x80):nullptr;
    *speed=rates?sub_0104c60(rates):1;
    auto clamp=[](float x){ return x<0?0.f:x>1?1.f:x; };
    return sub_0104ae0(clamp(start+(range?range[0]:0)),clamp(start+(range?range[1]:0)));
}
static HitCandidate* chooseHit(HC* c,HitRequest* h,HitList* list,HitList* fallback,bool special,HitCandidate* items,bool remember)
{
    auto select=[&](HitList* src) -> HitCandidate* {
        U32 count=sub_0164280(c,src,h,special,items,src->count);
        U32 i=sub_01654f0(c,items,count);
        return i==0xffff || i>=count?nullptr:items+i;
    };
    HitCandidate* result=select(list);
    if (remember) hitHistory(c,h);
    if (!result && fallback && fallback!=list) result=select(fallback);
    return result;
}


// @func 0x001655f0
U32 Unk_HitController::CtrlVf88(void* context)
{
    auto* h=(HitRequest*)context;
    if (!h || (flags[7] && a38.m_1c==1)) return false;
    auto* p=GetCharacter();
    if (vf_108() && record && at<float>(record,0x3c)>0 &&
        now(p)-field_10c<(I32)(at<float>(record,0x3c)*300)) return false;
    auto* ac=anim(p);
    auto* config=slot<void*>(p,0xa78);
    auto d=at<Unk_Vec4>(h,0x10).m;
    if (sqrtf(dot(d,d))<.001f) { hitHistory(this,h); return false; }
    U32 map=at<U32>(config,0x24),key=sub_0166070(this);
    auto* list=sub_0166100(this,map,key);
    auto* fallback=sub_0166100(this,map,0);
    if (!list || !list->count) list=fallback;
    if (!list || !list->count) { hitHistory(this,h); return false; }
    U32 n=list->count;
    if (fallback && fallback->count>n) n=fallback->count;
    ScopedTempAllocator temp("",0,"");
    auto* items=new HitCandidate[n];
    bool special=(at<U8>(h,0x3c)&1) || sub_00ad620((Character*)p)==0x70f1401e ||
        (a38.m_1c==1 && active && at<float>(active,0x38)>0 && a38.GetAnimPhase(anim(p))<=at<float>(active,0x38));
    auto* item=chooseHit(this,h,list,fallback,special,items,true);
    if (!item) return false;
    if (at<I32>(g_15761d0,0xcc)!=6) record=item->entry;
    float speed;
    float t=hitStart(record,item->phase,&speed);
    U8 layer=at<U8>(record,0x1d);
    if (layer==0) {
        if (Unk_TypeRecordIsA(at<void*>(p,0x38),g_156feb0) && !at<U8>(h,0x47))
            slot<void>(at<void*>(at<void*>(at<void*>(p,0x610),8),0x18),0x100);
        active=item->entry;
        field_124=key;
        flags[5]=0;
        GetNavControl();
        if (sub_08682a0(p)!=1 && g_1645f10.sub_07ce550(at<U8>(p,0x178),sub_0062a50()))
            sub_086a250(p,1,~0u);
        sub_0166200(this,at<U32>(record,0),&item->frame,item->mirror,at<U8>(record,0x10),0,t,hitDuration(this),item->blend,item->blend,speed);
        if (g_15dee08[0x32]) {
            priority=at<I32>(g_156a480,0x250);
            auto loc=item->frame.GetLocatorWs();
            sub_0427fb0(at<U32>(p,0xa8),map,key,item->index,t,speed,&loc);
        }
    } else if (layer==1 || layer==2) {
        (layer==1?a58:a78).FadeToAnim(ac,at<U32>(record,0),2,false,false,0,.1f);
        sub_09f5120((AnimLayer*)sub_09f9d20(ac,layer==1?0xa9e90e01:0xdc01ed50), 1, 0, 1);
    }
    field_10c=now(p);
    if (at<U8>(record,0x34)&0x10) sub_01632d0(this);
    if (at<U8>(record,0x10)==2) { flags[2]=0; flags[3]=1; return false; }
    if (at<U8>(record,0x1d)) return false;
    flags[2]=flags[3]=1;
    return true;
}


// @func 0x00166510
void Unk_HitController::vf_a8(HitRequest* h)
{
    auto* p=GetCharacter();
    Unk_BoxedValue actor={at<U32>(p,0xa8),0,3},empty[3]={};
    sub_0777390(&g_1642b90,0x9f5fb467,&actor,empty,empty+1,empty+2);
    if (sub_0166be0(this)) return;
    anim(p);
    U32 map=at<U32>(slot<void*>(p,0xa78),0x28),key=sub_0166070(this);
    auto* list=sub_0166100(this,map,key);
    auto* fallback=sub_0166100(this,map,0);
    if (!list) list=fallback;
    if (!list) return;
    U32 n=list->count;
    if (fallback && fallback->count>n) n=fallback->count;
    ScopedTempAllocator temp("",0,"");
    auto* item=chooseHit(this,h,list,fallback,false,new HitCandidate[n],false);
    if (!item) {
        if (CtrlVf60()) {
            sub_0871f50((Character*)p);
            FadeOutRagdollPower(.2f,(Character*)p);
        }
        return;
    }
    RECON_ASSERT(item->entry,"pPotentialAnims[animationIndex].m_pDcEntry",HIT_FILE,"Die",0x3ff);
    record=item->entry;
    active=at<U8>(record,0x1d)?nullptr:record;
    float speed;
    float t=hitStart(record,item->phase,&speed);
    bool mirror=at<U32>(record,0x34)&1;
    float duration=active?at<float>(active,0xc):1;
    hitDeath(this,at<U32>(record,0),&item->frame,duration,mirror,t,speed);
    if (!Unk_TypeRecordIsA(at<void*>(p,0x38),&g_15790d0) &&
        (at<U16>(h,0)==0x100 || at<U16>(h,0)==0x200)) sub_01073e0((Process*)p,0,0,10);
    if (g_15dee08[0x32]) {
        auto loc=item->frame.GetLocatorWs();
        sub_04284d0(at<U32>(p,0xa8),map,key,item->index,duration,&loc,mirror);
    }
}
