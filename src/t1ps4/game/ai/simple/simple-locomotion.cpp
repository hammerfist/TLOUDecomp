// TU 114, game/ai/simple, 0xe5180..0xec9f0, 112 functions. pending4.

#include "unk/simple-move.h"
using namespace SimpleMove;

Unk_FsmStateDesc g_1575600,g_1575618,g_1575630,g_1575648,g_1575660;
U32 g_1575570;
U8 g_1575574[12];
U32 g_1575580;
__m128 g_1575590[2],g_15755b0[2],g_15755d0,g_15755e0,g_15755f0;


// @func 0x000e5180
V sub_00e5180(const float* angle)
{
    float a=*angle*.5f;
    float s=sub_1085fb0(a,0,0);
    float c=sub_1085fb0(a,1,0);
    __m128 q=_mm_setr_ps(0,s,0,c);
    return V(forward(q*UnkV_RsqrtNR(UnkV_Dot4(q,q))));
}

// @func 0x000e5290
void sub_00e5290(Polar* out,const V* direction,float speed)
{
    auto d=direction->m;
    out->heading=UnkV_Dot3(d,d)[0]>1e-30f?atan2f(d[0],d[2]):0;
    out->speed=speed;
}

// @func 0x000e5310
void sub_00e5310(Polar* out,const V* delta,const V* fallback)
{
    auto d=delta->m;
    d[1]=0;
    V dir(UnkV_NormalizeOr(d,UnkV_Dot3(d,d),fallback->m));
    sub_00e5290(out,&dir,length(d));
}

// @func 0x000e5400
U32 sub_00e5400(void*) {return 0x38;}

// @func 0x000e5410
void sub_00e5410(void* p,U32 id)
{
    memset(p,0,0x70);
    at<void**>(p,0)=vt_1480608+2;
    at<void**>(p,8)=vt_1480680+2;
    new((U8*)p+0xb0) AnimAction();
    at<Unk_ProcessHandle>(p,0xd0)={};
    at<Unk_ScriptPointer>(p,0xe0)={nullptr,-1,0,nullptr};
    at<U32>(p,0x12c)=0;
    memset((U8*)p+0xf8,0,0x18);
    new((U8*)p+0x138) Unk_AnimTrack();
    new((U8*)p+0x158) Unk_AnimTrack();
    at<U32>(p,0x110)=id?id:0x41c84248;
}
static void defaultMove114(void* p,Character* n)
{
    auto obj=Unk_ScriptPointerGet(&at<Unk_ScriptPointer>(n,0x3e0));
    Unk_ScriptPointer ref={nullptr,-1,at<U32>(obj,0xd0),nullptr};
    sub_002e8f0(&ref);
    at<Unk_ScriptPointer>(p,0xe0)=ref;
    at<U8>(p,0x184)&=~0x10;
}

// @func 0x000e5530
void sub_00e5530(void* p,Character* n)
{
    init(p,n);
    defaultMove114(p,n);
    action(p).Reset();
    at<float>(p,0x114)=1;
    at<I32>(p,0x130)=-0x40000000;
    at<I32>(p,0x178)=at<I32>(p,0x17c)=-1;
    at<I32>(p,0x180)=0;
    auto rot=at<BoundFrame>(n,0xd0).GetLocatorWs().m_rot;
    V dir(forward(rot.m));
    sub_00e5290(&at<Polar>(p,0xf8),&dir,0);
    at<Polar>(p,0x100)=at<Polar>(p,0xf8);
    at<float>(p,0x108)=at<float>(p,0x10c)=0;
    at<float>(p,0x118)=at<float>(p,0x11c)=1;
    at<float>(p,0x120)=0;
    at<float>(p,0x124)=__FLT_MAX__;
    at<U8>(p,0x184)&=0xf0;
    at<U64>(p,0x128)=0;
    at<Unk_AnimTrack>(p,0x138).Set(0x791687e5);
    at<Unk_AnimTrack>(p,0x158).Set(0xe68905b4);
}

void sub_00e5800(void*,U32);
void sub_00e5980(void*,U32,float);

// @func 0x000e57d0
void sub_00e57d0(void* p)
{
    sub_00e5800(p,0x85510166);
    sub_00e5980(p,at<U32>(p,0x110),0.f);
}

// @func 0x000e6240
float sub_00e6240(void* p,U32 id,float* duration)
{
    auto anim=control(p);
    auto rec=sub_09b4c20((const Unk_AnimTreeKeySource*)sub_09fa7c0(anim),id);
    auto entry=rec?sub_09f99e0(anim,at<U32>((void*)rec,0x20)):nullptr;
    if(entry && at<void*>(entry,0x28)){
        if(auto channel=sub_09f2960(entry,0x76655cc5)){
            Unk_AnimChannelRequest req={0,entry,0x76655cc5,1};
            Unk_AnimJointSqt value;
            sub_09f2c40(&req,channel,&value);
            auto data=at<void*>(entry,0x28);
            if(duration)*duration=at<float>(data,0x28)*at<float>(data,0x2c);
            return length(value.m_trans.m);
        }
    }
    if(duration)*duration=0;
    return 0;
}

// @func 0x000e5800
void sub_00e5800(void* p,U32 id)
{
    float duration;
    float dist=sub_00e6240(p,id,&duration);
    float speed=duration>1.f/120?dist/duration:0;
    at<float>(p,0x120)=speed;
    at<float>(p,0x124)=speed>0?1/speed:__FLT_MAX__;
}

// @func 0x000e5e40
void sub_00e5e40(void* p,U32 id,bool keep)
{
    Unk_ScriptPointer ref={nullptr,-1,id,nullptr};
    sub_002e8f0(&ref);
    if(Unk_ScriptPointerGet(&ref)){
        at<Unk_ScriptPointer>(p,0xe0)=ref;
        at<U8>(p,0x184)=(at<U8>(p,0x184)&~16)|(keep?16:0);
    }else defaultMove114(p,owner(p));
}

// @func 0x000e5f90
float sub_00e5f90(void* p,U32 id)
{
    auto obj=Unk_ScriptPointerGet(&at<Unk_ScriptPointer>(p,0xe0));
    float value=1;
    if(obj){
        if(id==0x2b4b4e4e)value=at<float>(obj,0x20);
        else if(id==0xfbe30bd8)value=at<float>(obj,0x24);
        else if(id==0x82129f67)value=at<float>(obj,0x28);
    }
    return value;
}

// @func 0x000e6020
U32 sub_00e6020(void* p)
{
    // Q14: the case order reproduces the original compare chain; the cases are exclusive.
    switch(stateId(p)){
    case 0xab2104b9:return 0x41c84248;
    case 0xe1939f43:return 0xb7ad9b2;
    case 0x9eaa6b0f:return 0x229993e;
    case 0x8d4d694e:return 0xbe5169ed;
    case 0x9553c7eb:return 0xb5efbdc1;
    default:return 0;
    }
}

// @func 0x000e6080
bool sub_00e6080(void* p) {return machine(p).SetupNextState(&g_1575630,nullptr,0);}

// @func 0x000e60a0
bool sub_00e60a0(void* p) {return machine(p).SetupNextState(&g_1575648,nullptr,0);}

// @func 0x000e60c0
bool sub_00e60c0(void* p) {return machine(p).SetupNextState(&g_1575618,nullptr,0);}

// @func 0x000e60e0
bool sub_00e60e0(void* p) {return machine(p).SetupNextState(&g_1575600,nullptr,0);}

// @func 0x000e9830
bool sub_00e9830(void* p) {return machine(p).SetupNextState(&g_1575660,nullptr,0);}

// @func 0x000e6100
void sub_00e6100(void* p) {clear(p);}

// @func 0x000e6110
void sub_00e6110(void* p) {reset(p);action(p).Reset();}

// @func 0x000e6140
void sub_00e6140(void* p) {stop(p);}

// @func 0x000e6150
void sub_00e6150(void* p,intptr_t delta,uintptr_t lo,uintptr_t hi) {relocate(p,delta,lo,hi);}

// @func 0x000e6160
bool sub_00e6160(void* p) {return sub_00f09d0(owner(p))!=at<U32>(p,0x12c);}

// @func 0x000e6190
void sub_00e6190(void* p) {at<U32>(p,0x12c)=sub_00f09d0(owner(p));}

// @func 0x000e61c0
void sub_00e61c0(void* p,float x) {at<float>(p,0x118)=x;}

// @func 0x000e61d0
void sub_00e61d0(void* p,float x) {at<float>(p,0x11c)=x;}

// @func 0x000e61e0
float sub_00e61e0(void* p,float x) {return at<float>(p,0x124)!=__FLT_MAX__?at<float>(p,0x124)*x:0;}

// @func 0x000e6200
float sub_00e6200(void* p,float x) {return x*at<float>(p,0x120);}

// @func 0x000e6210
bool sub_00e6210(void*,float x) {return x<.5f;}

// @func 0x000e6220
bool sub_00e6220(void* p,float x) {return x<.5f*at<float>(p,0x120);}

// @func 0x000e6380
void sub_00e6380(void* p)
{
    auto n=owner(p);
    if(auto state=sub_09f9630(sub_07dcc00((NdGameObject*)n))){
        if(sub_00f2d90(n))at<float>(state,0xa0)=1;
        at<float>(state,0xac)=at<float>(state,0x98)*at<float>(state,0xa4)*at<float>(p,0x114);
    }
}

// @func 0x000e63f0
U32 sub_00e63f0(void*) {return 0xe68905b4;}

// @func 0x000e6920
void sub_00e6920(void*) {}

// @func 0x000e71d0
void sub_00e71d0(void* p,I32 value) {at<I32>(p,0x178)=value;}

// @func 0x000e71e0
bool sub_00e71e0(void* p)
{
    bool active=at<I32>(p,0x17c)!=-1;
    auto dict=slot<FactDictionary*>(owner(p),0x208);
    if(dict)if(auto v=sub_077c4c0(g_1643645,0x464c2386,dict))if(v->m_type){
        U32 id=sub_0bed100(Unk_AsBoxed(v),0);
        if(id && id!=0x41c84248 && id!=0xd03ced12)active=true;
    }
    return !active || g_1575e50[0x14];
}

// @func 0x000e7270
void sub_00e7270(void* p,I32 value)
{
    if(value!=-1 || at<I32>(p,0x17c)!=-1)if(auto d=slot<FactDictionary*>(owner(p),0x208)){
        FactEntry e(0xe1e4a4a7,{value!=-1,0,1});
        sub_0007480(d,&e);
    }
    at<I32>(p,0x17c)=value;
}

// @func 0x000e7dc0
bool sub_00e7dc0(void* p) {return at<float>(p,0x104)==0 || stateId(p)==0xe1939f43 || g_1575574[11];}

// @func 0x000e7e10
void sub_00e7e10(void* p,float x) {at<float>(p,0x104)=x;}

// @func 0x000e7e20
void sub_00e7e20(void* p,I32 a,I32 b,I32 c)
{
    at<I32>(p,0x130)=at<Clock*>(owner(p),0xb0)->m_frame;
    if(b==3){
        at<U8>(p,0x184)|=8;
        sub_00e5800(p,0x85510166);
    }
    if(auto state=machine(p).m_pState) slot<void>(state,0x40,a,b,c);
}

// @func 0x000e7ea0
char* sub_00e7ea0(void* p,char* dest,size_t size)
{
    // File-local view of the flag byte +0x184: bits 1..3 [V test al,2/4/8], named by the strings
    // they select.  Bit 0 and bits 4..7 UNRESOLVED.
    struct Flags { U8 bit0:1; U8 inTrans:1; U8 moveMove180:1; U8 idleMove180:1; U8 rest:4; };
    const Flags flags=at<Flags>(p,0x184);
    snprintf(dest,size,"%s%s%s",flags.inTrans?"(in-trans) ":"",flags.moveMove180?"(move^move-180) ":"",flags.idleMove180?"(idle^move-180) ":"");
    return dest;
}

static State* make114(const Desc* d,size_t size,void** vt)
{
    auto s=(State*)::operator new(size);
    s->m_startTime=0;   // Q14: stored first, as in the original
    at<void**>(s,0)=vt+2;
    s->m_pDesc=d;
    return s;
}

// @func 0x000e96c0
State* sub_00e96c0(const Desc* d,void*) {return make114(d,0x20,vt_14806f8);}

// @func 0x000e9730
State* sub_00e9730(const Desc* d,void*) {return make114(d,0x20,vt_1480750);}

// @func 0x000e9770
State* sub_00e9770(const Desc* d,void*) {return make114(d,0x28,vt_14807a8);}

// @func 0x000e97b0
State* sub_00e97b0(const Desc* d,void*) {return make114(d,0x20,vt_1480800);}

// @func 0x000e97f0
State* sub_00e97f0(const Desc* d,void*) {return make114(d,0x38,vt_1480858);}

// @func 0x000e9700
void sub_00e9700(Desc* d,Unk_BehaviorStateFactoryFn fn,const char* name,I32 priority)
{
    at<Unk_BehaviorStateFactoryFn>(d,0)=fn;
    at<const char*>(d,8)=name;
    at<U32>(d,0x10)=StringToStringId(name,true);
    d->priority=priority;
}

// @func 0x000e9850
void sub_00e9850(void* p,Process* obj)
{
    auto& h=at<Unk_ProcessHandle>(p,0xd0);
    Unk_ProcessHandleRec* const handleRec = obj ? obj->m_pHandle : nullptr;
    const U32 handleId = obj ? obj->field_8c : 0;
    h.m_pRec = handleRec;
    h.m_id = handleId;
}

// @func 0x000e9be0
void sub_00e9be0(void* p,U32 id,const BoundFrame* frame,bool flag,float phase)
{
    auto n=owner(p);
    auto anim=sub_07dcc00((NdGameObject*)n);
    sub_09f9630(anim);
    sub_09fa7a0(anim);
    sub_09fad80(anim);
    sub_0107320((Process*)n,id,0,0,flag);
    action(p).sub_09c80f0(anim,0x9c690f1c,phase,frame,false,false,.25f,.25f,2,2,0);
}

// @func 0x000e9ca0
void sub_00e9ca0(void* p) {destroy(p);}

// @func 0x000e9cb0
void sub_00e9cb0(void* p) {destroy(p);::operator delete(p);}

// @func 0x000e9cd0
void sub_00e9cd0(Unk_Fsm_14f2948* p) {p->Unk_Fsm_14f2948::~Unk_Fsm_14f2948();}

// @func 0x000e9ce0
void sub_00e9ce0(Unk_Fsm_14f2948* p) {sub_00e9cd0(p);::operator delete(p);}

// @func 0x000e9d00
void sub_00e9d00(void* p) {::operator delete(p);}

// @func 0x000e9d10
Locator sub_00e9d10(void* p) {return at<Locator>(p,0x10);}

// @func 0x000ea2b0
void sub_00ea2b0(State*) {}

// @func 0x000eab50
void sub_00eab50(State*) {}

// @func 0x000eab60
void sub_00eab60(State*) {}

// @func 0x000eb2f0
void sub_00eb2f0(State*) {}

// @func 0x000ebbf0
void sub_00ebbf0(State*) {}

// @func 0x000ec220
void sub_00ec220(State*) {}

// @func 0x000ec9e0
void sub_00ec9e0(State*) {}

// @func 0x000ea2c0
void sub_00ea2c0(State* p) {::operator delete(p);}

// @func 0x000eab70
void sub_00eab70(State* p) {::operator delete(p);}

// @func 0x000eb300
void sub_00eb300(State* p) {::operator delete(p);}

// @func 0x000ebc00
void sub_00ebc00(State* p) {::operator delete(p);}

// @func 0x000ec230
void sub_00ec230(State* p) {::operator delete(p);}

// @func 0x000ea2d0
void Unk_BehaviorFsmState::vf_10(intptr_t delta,uintptr_t lo,uintptr_t hi)
{
    auto addr=(uintptr_t)m_pSelf;
    if(addr && addr>=lo && addr<hi)m_pSelf=(BehaviorFsm*)(addr+delta);
}

// @func 0x000ea3c0
void sub_00ea3c0(State* s)
{
    auto p=s->m_pSelf;
    at<I32>(p,0x178)=-1;
    if(at<U8>(p,0x184)&16) sub_00e5e40(p,0,false);
}

// @func 0x000ea3f0
void sub_00ea3f0(State* s)
{
    auto self=s->m_pSelf;   // read once [V 0xea3fa]
    RECON_ASSERT(self,"pSelf","../../shared/src\\ndlib/util/finite-state-machine.h","LatchStartTime",0x61);
    auto c=clockOf(self);
    RECON_ASSERT(c,"pClock","../../shared/src\\ndlib/util/finite-state-machine.h","LatchStartTime",0x63);
    s->m_startTime=c->m_frame;
}

// @func 0x000ec9f0
void sub_00ec9f0()
{
    g_1575570=0;
    memset(g_1575574,0,12);
    g_1575590[0]=_mm_setr_ps(0,0,1,1);
    g_1575590[1]=_mm_setr_ps(0,1,1,1);
    g_15755b0[0]=_mm_setr_ps(0,1,0,1);
    g_15755b0[1]=_mm_setr_ps(1,1,0,1);
    g_15755d0=_mm_setr_ps(1,1,1,1);
    g_15755e0=_mm_setr_ps(0,1,1,1);
    g_15755f0=_mm_setr_ps(1,.5f,0,1);
    sub_00e9700(&g_1575600,sub_00e96c0,"Idle",3);
    sub_00e9700(&g_1575618,sub_00e9730,"IdleToMove",3);
    sub_00e9700(&g_1575630,sub_00e9770,"Move",3);
    sub_00e9700(&g_1575648,sub_00e97b0,"MoveToIdle",3);
    sub_00e9700(&g_1575660,sub_00e97f0,"Scripted",3);
}
static struct Init114 {Init114(){sub_00ec9f0();}} init114;


// @func 0x000e8b30
Locator sub_00e8b30(Unk_AnimLayerLocatorVisitor* visitor,const Unk_AnimStateLayer* layer,const Locator* initLoc)
{
    Locator result=*initLoc;
    if(!layer)return result;
    for(U32 i=0;i<layer->m_numTracks;i++){
        auto track=layer->m_ppTracks[layer->m_numTracks-1-i];
        if(!track)continue;
        Locator mix=result;
        U32 count=at<U16>(track,0x12);
        for(U32 k=0;k<count;k++){
            auto instance=track->sub_09b7380(count-k-1);
            Locator sample;
            if(instance && visitor->vf_18(instance,&sample)){
                float a=k?at<float>(instance,0x148):1;
                float b=k?at<float>(instance,0x154):1;
                mix=slot<Locator>(visitor,0x20,&mix,&sample,b<a?b:a,a,b);
            }
        }
        float weight=i?track->sub_09b7760():1;
        float start=i?track->sub_09b7790():1;
        float end=i?track->sub_09b77c0():1;
        result=slot<Locator>(visitor,0x20,&result,&mix,weight,start,end);
    }
    return result;
}

// @func 0x000e8d80
void sub_00e8d80(void*) {}
static Process* subject114(void* p)
{
    auto h=at<Unk_ProcessHandle>(p,0x30);
    return Unk_ProcessFromHandleNoMark(h.m_pRec,h.m_id);
}
static Locator relative114(const Locator& a,const Locator& b)
{
    return Locator(UnkQ_InvRotate(a.m_rot.m,b.m_pos.m-a.m_pos.m),UnkQ_Mul(UnkQ_Conj(a.m_rot.m),b.m_rot.m));
}
extern U8 g_15207a0[];

// @func 0x000e9d30
bool sub_00e9d30(Unk_14eb280* p,Unk_AnimStateInstance* inst,Locator* out)
{
    Locator sample(_mm_setzero_ps(),_mm_setr_ps(0,0,0,1));
    if(!p->Unk_14eb280::vf_18(inst,&sample))return false;
    at<BoundFrame>(subject114(p),0xd0).GetParentSpace();
    *out=at<U32>(g_15207a0,0x18)?sample:p->m_10;
    ++at<U32>(p,0x44);
    return true;
}

// @func 0x000e9e30
Locator sub_00e9e30(Unk_14eb280* p,const Locator& a,const Locator& b,float x,float y,float z)
{
    return p->Unk_14eb280::vf_20(a,b,x,y,z);
}

// @func 0x000e9e50
Locator sub_00e9e50(void* p,Unk_AnimStateInstance* inst)
{
    auto parent=at<BoundFrame>(subject114(p),0xd0).GetParentSpace();
    auto loc=const_cast<BoundFrame&>(inst->sub_09e2d40()).GetLocatorWs();
    return relative114(*parent,loc);
}

// @func 0x000e9fe0
float sub_00e9fe0(void* p) {subject114(p);return 1.f;}

// @func 0x000ea060
bool sub_00ea060(Unk_AnimStateInstance* inst,Unk_AnimStateLayer*,void* ctx)
{
    auto pair=(const Locator*)ctx;
    if(at<U8>(inst,0xf8)&8){
        auto world=const_cast<BoundFrame&>(inst->sub_09e2d40()).GetLocatorWs();
        auto delta=relative114(pair[0],world);
        auto q=UnkQ_Mul(pair[1].m_rot.m,delta.m_rot.m);
        Locator target(pair[1].m_pos.m+UnkQ_Rotate(pair[1].m_rot.m,delta.m_pos.m),q*UnkV_RsqrtNR(UnkV_Dot4(q,q)));
        BoundFrame frame(inst->sub_09e2d40());
        frame.SetLocatorWs(target);
        inst->sub_09e2cc0(frame);
    }
    return true;
}

static void notify114(Character* n,U32 id)
{
    auto p=(Process*)n;
    Unk_BoxedValue result,params[4]={{id,0,3}};
    sub_0a71ca0(&result,nullptr,0,0x92bef5e,p?p->m_pHandle:nullptr,p?p->field_8c:0,
                params,params+1,params+2,params+3);
}

// @func 0x000ea2f0
void sub_00ea2f0(State* s)
{
    auto p=s->m_pSelf;
    at<float>(p,0xfc)=0;
    sub_00e6190(p);
    at<U8>(p,0x184)&=~2;
    notify114(owner(p),0x41c84248);
}

// @func 0x000eab80
void sub_00eab80(State* s)
{
    sub_00e6190(s->m_pSelf);
    notify114(owner(s->m_pSelf),0x229993e);
}

// @func 0x000ebc10
void sub_00ebc10(State* s)
{
    sub_00e6190(s->m_pSelf);
    notify114(owner(s->m_pSelf),0xbe5169ed);
}
static void face114(void* p,Character* n)
{
    V vec(forward(at<BoundFrame>(n,0xd0).GetLocatorWs().m_rot.m));
    V fallback(forward(at<BoundFrame>(owner(p),0xd0).GetLocatorWs().m_rot.m));
    vec.m[1]=0;
    V heading(UnkV_NormalizeOr(vec.m,UnkV_Dot3(vec.m,vec.m),fallback.m));
    sub_00e5290(&at<Polar>(p,0x100),&heading,1.f);
    at<float>(p,0xf8)=at<float>(p,0x100);
}
static void leave114(void* p)
{
    at<I32>(p,0x178)=-1;
    if(at<U8>(p,0x184)&16) sub_00e5e40(p,0,false);
}

// @func 0x000eac40
void sub_00eac40(State* s)
{
    auto p=s->m_pSelf;
    auto n=owner(p);
    if(at<U8>(p,0x184)&12)face114(p,n);
    at<U8>(p,0x184)&=~14;
    leave114(p);
}

// @func 0x000ebcd0
void sub_00ebcd0(State* s)
{
    auto p=s->m_pSelf;
    auto n=owner(p);
    if(at<U8>(p,0x184)&4)face114(p,n);
    else at<U8>(p,0x184)&=~2;
    leave114(p);
}

// @func 0x000eb310
void sub_00eb310(State* s)
{
    at<float>(s,0x1c)=0;
    at<I32>(s,0x20)=-1;
    at<I32>(s,0x24)=0;
    auto p=s->m_pSelf;
    sub_00e6190(p);
    auto n=owner(p);
    sub_07dcc00((NdGameObject*)n);
    at<U8>(p,0x184)&=~2;
    notify114(n,0xb7ad9b2);
}

// @func 0x000eb400
void sub_00eb400(State* s)
{
    auto p=s->m_pSelf;
    at<I32>(p,0x178)=-1;
    sub_00e7270(p,-1);
    if(at<U8>(p,0x184)&16) sub_00e5e40(p,0,false);
}

// @func 0x000ebb50
void sub_00ebb50(State* s,U32 id,I32 b,I32 c)
{
    at<I32>(s,0x20)=b;
    at<I32>(s,0x24)=c;
    at<float>(s,0x1c)=sub_00e5f90(s->m_pSelf,id);
}

// @func 0x000ec240
void sub_00ec240(State* s)
{
    auto p=s->m_pSelf;
    auto n=owner(p);
    at<U32>(s,0x30)=0;
    at<float>(s,0x1c)=sub_00e61e0(p,length(at<V>(n,0x230).m));
    at<U32>(s,0x2c)=1;
    notify114(n,0xb5efbdc1);
}

// @func 0x000eb2b0
void sub_00eb2b0(State* s)
{
    auto anim=control(s->m_pSelf);
    action(s->m_pSelf).Update(anim);
}

// @func 0x000ec1e0
void sub_00ec1e0(State* s)
{
    auto anim=control(s->m_pSelf);
    action(s->m_pSelf).Update(anim);
}

// @func 0x000ea8a0
void sub_00ea8a0(State* s)
{
    auto p=s->m_pSelf;
    action(p).Update(control(p));
    if(at<I32>(p,0xcc)!=1) sub_00e7270(p,-1);
}

// @func 0x000ebab0
void sub_00ebab0(State* s) {sub_00ea8a0(s);}

// @func 0x000ea940
void sub_00ea940(State* s,U32 id,I32 overlay,I32 mode)
{
    auto p=s->m_pSelf;
    RECON_ASSERT(!at<void*>(p,0x20),"!self.HasNewState()","c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/simple/simple-locomotion.cpp","OnOverlayChange",0x58e);
    if(!overlay)return;
    auto n=owner(p);
    auto anim=sub_07dcc00((NdGameObject*)n);
    float phase=0;
    if(mode==1)if(auto inst=sub_09fbd50(sub_09fa100(anim,0x7339d08c)))phase=inst->sub_09e2e50();
    sub_00e7270(p,-1);
    float blend=sub_00e5f90(p,id);
    action(p).sub_09c80f0(anim,(mode==1 || mode==2)?0xdeeb2dce:0x5d2424dc,phase,
                        &at<BoundFrame>(n,0xd0),false,false,blend,blend,0,2,0);
}

static void layer114(void* anim,Unk_AnimTrack& track,bool secondary)
{
    auto layer=sub_09f9d20(anim,secondary?0xd7d78739:0x2dcf3713);
    U32 old=track.d;
    if(secondary){
        auto inst=sub_09b5ef0(layer);
        old=inst?at<U32>(inst,0x68):0;
        track.Set(0xe68905b4);
    }
    auto next=sub_09f9790(anim,track);
    if(next.d!=old){
        bool played=false;
        float duration=secondary?.2f:.1f;
        if((!secondary || next.d) && at<void*>(&next,0x10)){
            Unk_AnimSimplePlayParams params;
            params.m_08=duration;
            if(secondary){params.m_14=1;params.m_00=3;}
            played=sub_09e1050(layer,next.d,&params);
        }
        sub_09f5120((AnimLayer*)layer, played?1.f:0.f, duration, secondary?3:1);
    }
    track=next;
}

// @func 0x000e6400
void sub_00e6400(void* p)
{
    sub_00e6380(p);
    update(p);
    auto n=owner(p);
    auto anim=sub_07dcc00((NdGameObject*)n);
    if(at<U8>(n,0x3ba)&8)layer114(anim,at<Unk_AnimTrack>(p,0x138),false);
    if(at<U8>(n,0x3ba)&16)layer114(anim,at<Unk_AnimTrack>(p,0x158),true);
}

// @func 0x000e6780
void sub_00e6780(void* p)
{
    update2(p);
    auto& h=at<Unk_ProcessHandle>(p,0xd0);
    if(auto proc=Unk_ProcessFromHandle(h.m_pRec,h.m_id)){
        _mm_lfence();
        at<U8>(proc,0x46)=1;
        _mm_sfence();
        Unk_BoxedValue result,params[4]={};
        sub_0a71ca0(&result,nullptr,0,0x226084b1,h.m_pRec,h.m_id,params,params+1,params+2,params+3);
    }
}

// @func 0x000e68a0
bool sub_00e68a0(void* p)
{
    action(p).GetAnimPhase(control(p));
    auto h=at<Unk_ProcessHandle>(p,0xd0);
    return at<I32>(p,0xcc)==1 || at<I32>(p,0x17c)!=-1 || Unk_ProcessFromHandleUnchecked(h);
}
static V facing114(void* p)
{
    return V(forward(at<BoundFrame>(owner(p),0xd0).GetLocatorWs().m_rot.m));
}
static void sync114(void* p)
{
    at<Polar>(p,0xf8)=at<Polar>(p,0x100);
    at<float>(p,0x108)=0;
}

// @func 0x000e6930
void sub_00e6930(void* p,const V* velocity)
{
    V fallback=facing114(p);
    sub_00e5310(&at<Polar>(p,0x100),velocity,&fallback);
}

// @func 0x000e6aa0
void sub_00e6aa0(void* p,const V* dir,float speed)
{
    sub_00e6930(p,dir);
    at<float>(p,0x104)=speed;
}

// @func 0x000e6bf0
void sub_00e6bf0(void* p,const V* dir,float speed)
{
    sub_00e6aa0(p,dir,speed);
    at<float>(p,0xf8)=at<float>(p,0x100);
}

// @func 0x000e6d90
void sub_00e6d90(void* p,const V* dir,float speed)
{
    sub_00e6aa0(p,dir,speed);
    sync114(p);
}

// @func 0x000e6f00
void sub_00e6f00(void* p)
{
    V f=facing114(p);
    sub_00e5290(&at<Polar>(p,0xf8),&f,0);
    at<Polar>(p,0x100)=at<Polar>(p,0xf8);
    at<float>(p,0x108)=at<float>(p,0x10c)=0;
}

// @func 0x000e7050
void sub_00e7050(void* p,const V* velocity)
{
    sub_00e6930(p,velocity);
    sync114(p);
    at<float>(p,0x10c)=0;
}

// @func 0x000e72f0
void sub_00e72f0(void* p,I32 mode)
{
    V f=facing114(p);
    float speed=(mode==0 || mode==2 || mode==22 || mode==23)?1.f:0.f;
    sub_00e5290(&at<Polar>(p,0x100),&f,speed);
    at<float>(p,0xf8)=at<float>(p,0x100);
    switch(mode){
    case 0: at<I32>(p,0x128)=5;break;
    case 1: at<I32>(p,0x128)=1;break;
    case 22:case 23:case 24:at<I32>(p,0x128)=mode-20;break;
    default:at<I32>(p,0x128)=0;
    }
}
V sub_0c6e230(const V&,const V&,bool);

// @func 0x000e7b30
void sub_00e7b30(void* p,const V* pos,const V* dir,float speed)
{
    Locator world(pos->m,sub_0c6e230(*dir,V(_mm_setr_ps(0,1,0,0)),true).m);
    auto n=owner(p);
    RECON_ASSERT(n,"pSNpc","c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/simple/simple-locomotion.cpp","SetDesiredAlignWs",0x338);
    auto parent=at<BoundFrame>(n,0xd0).GetParentSpace();
    sub_00e5290(&at<Polar>(p,0x100),dir,speed);
    at<float>(p,0xf8)=at<float>(p,0x100);
    if(sub_00e7dc0(p)){
        at<Locator>(p,0x70)=relative114(*parent,world);
        at<U8>(p,0x184)|=1;
    }
}

static void* settings114(Character* n)
{
    return Unk_ScriptPointerGet(&at<Unk_ScriptPointer>(n,0x3e0));
}
static void* blends114(void* p)
{
    return Unk_ScriptPointerGet(&at<Unk_ScriptPointer>(p,0xe0));
}
struct Motion114 {
    void* p;
    Character* npc;
    void* anim;
    explicit Motion114(void* self):p(self),npc(owner(p)),anim(sub_07dcc00((NdGameObject*)npc)){}
    void play(U32 id,float phase,float a,float b,U32 finish)
    {
        action(p).sub_09c80f0(anim,id,phase,&at<BoundFrame>(npc,0xd0),false,false,a,b,finish,2,0);
    }
    bool change(void* blends,int i,U32 finish)
    {
        static const U32 ids[]={0x5d2424dc,0x85510166,0x3daee117,0x2c3b883d};
        static Desc* const states[]={&g_1575600,&g_1575630,&g_1575618,&g_1575648};
        if(i>=2)at<U8>(p,0x184)|=2;
        play(ids[i],0,at<float>(blends,i*8),at<float>(blends,i*8+4),finish);
        return machine(p).SetupNextState(states[i],nullptr,0);
    }
    bool scripted()
    {
        action(p).Reset();
        return sub_00e9830(p);
    }
    bool overlay(bool moving,bool transition,void* blends=nullptr)
    {
        auto& pending=at<I32>(p,0x178);
        if(pending==-1 || !sub_00e71e0(p))return false;
        static const U32 ids[2][3]={{0x6bd4d5df,0xf2432832,0x916d139a},{0x7e962d28,0xe701d0c5,0x6b6493da}};
        if((U32)pending>=3){pending=-1;return false;}
        U32 id=ids[moving][pending];
        sub_00e7270(p,pending);
        if(transition)pending=-1;
        sub_0107320((Process*)npc,id,0,0,false);
        if(!blends)blends=blends114(p);
        play(moving?0x65e72b19:0x1ff9eb5c,0,at<float>(blends,0x2c),0,3);
        if(!transition)pending=-1;
        return true;
    }
};

// @func 0x000e5980
void sub_00e5980(void* p,U32 id,float blend)
{
    Motion114 m(p);
    auto settings=settings114(m.npc);
    auto& frame=at<BoundFrame>(m.npc,0xd0);
    V dir(forward(frame.GetLocatorWs().m_rot.m));
    bool start=id==0x229993e,stopMove=id==0xbe5169ed;
    bool transition=(start || stopMove) && at<U8>(settings,0xe8);
    bool moving=id==0xb7ad9b2 || start;
    if(transition)at<U8>(p,0x184)|=2;
    m.play(moving!=transition?0x85510166:0x5d2424dc,0,blend,blend,1);
    if(transition)action(p).Request(m.anim,start?0xb7ad9b2:0x41c84248,1,&frame,-1);
    sub_00e5290(&at<Polar>(p,0xf8),&dir,(moving || transition)?1:0);
    at<Polar>(p,0x100)=at<Polar>(p,0xf8);
    if(transition)at<float>(p,0x104)=0;
    Desc* next=transition?(start?&g_1575618:&g_1575648):(moving?&g_1575630:&g_1575600);
    machine(p).SetupNextState(next,nullptr,0);
    machine(p).sub_0c02960();
}

// @func 0x000e9880
void sub_00e9880(void* p,const V* direction)
{
    auto n=owner(p);
    if(!n)return;
    auto settings=settings114(n);
    auto options=settings?at<void*>(settings,0x100):nullptr;
    if(!options)return;
    auto& frame=at<BoundFrame>(n,0xd0);
    auto front=norm(_mm_blend_ps(forward(frame.GetLocatorWs().m_rot.m),_mm_setzero_ps(),10));
    auto d=_mm_blend_ps(_mm_setzero_ps()-direction->m,_mm_setzero_ps(),10);
    auto back=UnkV_NormalizeOr(d,UnkV_Dot3(d,d),front);
    float dot=UnkV_Dot3(front,back)[0];
    U32 mask=dot>=.707f?1:dot<=-.707f?4:front[2]*back[0]-front[0]*back[2]>=.707f?2:8;
    for(I32 i=0;i<at<I32>(options,0);++i){
        auto entry=at<U8*>(options,8)+16*i;
        if(!(at<U32>(entry,0)&mask))continue;
        auto list=at<void*>(entry,8);
        if(!list || !at<U32>(list,0))return;
        U32 index=sub_0c6f800()%at<U32>(list,0);
        U32 id=at<U32*>(list,8)[index];
        if(id)sub_00e9be0(p,id,&frame,false,0);
        return;
    }
}

// @func 0x000ea490
bool sub_00ea490(State* s)
{
    auto p=s->m_pSelf;
    Motion114 m(p);
    auto cfg=settings114(m.npc);
    if(sub_00f2d90(m.npc))return m.scripted();
    bool transition=cfg && at<U8>(cfg,0xe8);
    if(at<float>(p,transition?0x104:0xfc)>=.01f)return m.change(blends114(p),transition?2:1,1);
    return m.overlay(false,false);
}

// @func 0x000eae50
bool sub_00eae50(State* s)
{
    auto p=s->m_pSelf;
    Motion114 m(p);
    if(sub_00f2d90(m.npc))return m.scripted();
    if((at<U8>(p,0x184)&4) && action(p).GetAnimPhase(m.anim)>.5f){
        face114(p,m.npc);
        at<U8>(p,0x184)&=~4;
    }
    if(at<I32>(p,0xcc)!=1 || m.overlay(true,true))return sub_00e6080(p);
    return false;
}

// @func 0x000ebee0
bool sub_00ebee0(State* s)
{
    auto p=s->m_pSelf;
    Motion114 m(p);
    if(sub_00f2d90(m.npc))return m.scripted();
    if(at<U8>(p,0x184)&4){
        if(action(p).GetAnimPhase(m.anim)>.95f){
            m.play(0x3daee117,0,.1f,.1f,1);
            return sub_00e60c0(p);
        }
    }else if(at<I32>(p,0xcc)!=1)return sub_00e60e0(p);
    return m.overlay(false,true) && sub_00e60e0(p);
}

// @func 0x000eb4a0
bool sub_00eb4a0(State* s)
{
    auto p=s->m_pSelf;
    Motion114 m(p);
    auto cfg=settings114(m.npc);
    auto blends=blends114(p);
    if(sub_00f2d90(m.npc))return m.scripted();
    auto& mode=at<I32>(s,0x20);
    auto& kind=at<I32>(s,0x24);
    float speed=at<float>(p,0xfc),desired=at<float>(p,0x104);
    if(cfg && at<U8>(cfg,0xe8)){
        if(desired<.5f)return m.change(blends,3,2);
        I32 frame=at<I32>(p,0x130);
        if(mode>=2 && mode<=4 && sub_00f0370(m.npc,(const Unk_AiFrame*)&frame)){
            if(mode==4){
                at<U8>(p,0x184)|=4;
                return m.change(blends,3,2);
            }
            m.play(0x5d2424dc,0,at<float>(blends,0),at<float>(blends,4),1);
            at<U8>(p,0x184)=(at<U8>(p,0x184)&~8)|(mode==3?8:0);
            return sub_00e60e0(p);
        }
    }else if(speed<.5f && speed>desired){
        at<float>(p,0xfc)=0;
        return m.change(blends,0,1);
    }
    if(mode==1){
        float phase=0;
        U32 id=0x25eace9c;
        if(kind==3)phase=sub_0c6f700();
        else if(kind!=2){
            id=0x85510166;
            auto inst=sub_09fbd50(sub_09fa100(m.anim,0x7339d08c));
            if(inst)phase=inst->sub_09e2e50();
        }
        m.play(id,phase,at<float>(s,0x1c),at<float>(s,0x1c),0);
        sub_00e6190(p);
    }else m.overlay(true,false,blends);
    if(mode<2 || mode>4)mode=-1;
    kind=0;
    at<I32>(p,0x178)=-1;
    return false;
}

// @func 0x000ec390
void sub_00ec390(State* s)
{
    auto p=s->m_pSelf;
    V front=facing114(p);
    sub_00e6d90(p,&front,at<float>(p,0x104));
    at<I32>(p,0x180)=0;
    leave114(p);
}

// @func 0x000ec5b0
bool sub_00ec5b0(State* s)
{
    auto p=s->m_pSelf;
    Motion114 m(p);
    auto cfg=settings114(m.npc);
    auto& index=at<U32>(s,0x30);
    auto& count=at<U32>(s,0x2c);
    auto samples=&at<float>(s,0x1c);
    index=(index+1)&3;
    samples[index]=sub_00e61e0(p,length(at<V>(m.npc,0x230).m));
    if(count<4)count++;
    if(sub_00f2d90(m.npc))return false;
    auto blends=blends114(p);
    float total=0;
    for(U32 i=0;i<count;++i)total+=samples[i];
    int mode=at<I32>(p,0x128);
    if(cfg && at<U8>(cfg,0xe8)){
        if(!mode){
            bool desired=at<float>(p,0x104)>=.01f;
            bool moving=total/count>=.01f;
            mode=desired?(moving?2:3):(moving?4:1);
        }
        if(mode<1 || mode>4)return false;
        return m.change(blends,mode-1,1);
    }
    if(at<float>(p,0xfc)>=.01f || mode==2 || mode==3)return m.change(blends,1,1);
    at<float>(p,0xfc)=0;
    return m.change(blends,0,1);
}

extern void* vt_14806a8[];
bool sub_001b080(StringIdSelection*,Unk_ProcessHandleRec*,U32);
float sub_0bf7940(float*,float,float,float,float);
static const char file114[]="c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/simple/simple-locomotion.cpp";

static Locator compose114(const Locator& a,const Locator& b)
{
    return Locator(a.m_pos.m+UnkQ_Rotate(a.m_rot.m,b.m_pos.m),UnkQ_Mul(a.m_rot.m,b.m_rot.m));
}
static __m128 unit114(__m128 q) {return q*UnkV_RsqrtNR(UnkV_Dot4(q,q));}

// @func 0x000e8210
bool sub_00e8210(Unk_AnimStateInstance* inst,Unk_AnimStateLayer*,void* context)
{
    if(!context)return false;
    if(at<float>(at<Clock*>(context,0xb0),0x18)<=0)return true;
    auto p=sub_00eda50((Process*)context);
    auto& ref=const_cast<BoundFrame&>(inst->sub_09e2d40());
    auto& root=at<BoundFrame>(context,0xd0);
    auto base=at<Locator>(&root,0x40);
    auto delta=relative114(base,at<Locator>(&ref,0x40));
    auto direction=sub_00e5180(&at<float>(p,0xf8));
    auto to=UnkQ_InvRotate(root.GetParentSpace()->m_rot.m,direction.m);
    auto xz=_mm_blend_ps(forward(base.m_rot.m),_mm_setzero_ps(),10);
    auto from=UnkV_NormalizeOr(xz,UnkV_Dot3(xz,xz),to);
    float dot=UnkV_Dot3(from,to)[0];
    float weight=1;
    if(at<U8>(p,0x184)&8){
        if(dot<.707f)return true;
        weight=__builtin_fminf(1,(dot-.707f)/.243f);
    }
    __m128 identity=_mm_setr_ps(0,0,0,1);
    __m128 turn=identity;
    if(dot<.999999f){
        auto axis=_mm_setr_ps(from[1]*to[2]-from[2]*to[1],from[2]*to[0]-from[0]*to[2],
                              from[0]*to[1]-from[1]*to[0],0);
        float len=length(axis);
        if(len>1e-5f){
            turn=axis*_mm_set1_ps(__builtin_sqrtf(__builtin_fmaxf(0,.5f-.5f*dot))/len);
            turn[3]=__builtin_sqrtf(__builtin_fmaxf(0,.5f+.5f*dot));
        }else if(dot<0)turn=_mm_setr_ps(0,1,0,0);
    }
    turn=unit114(identity+_mm_set1_ps(weight)*(turn-identity));
    BoundFrame target(ref);
    at<Locator>(&target,0x40)=compose114(base,compose114(Locator(_mm_setzero_ps(),turn),delta));
    target.sub_0a7c0a0(V(unit114(target.GetLocatorWs().m_rot.m)));
    auto check=target.GetLocatorWs();
    bool finite=true;
    for(int i=0;i<4;i++)finite &= (i==3 || __builtin_isfinite(check.m_pos.m[i])) && __builtin_isfinite(check.m_rot.m[i]);
    RECON_ASSERT(finite,"IsFinite(procApRef)",file114,"WalkApplyProcApRot",0x413);
    RECON_ASSERT(sub_0c6e5d0(at<Locator>(&target,0x40).m_rot),"IsNormal(procApRef.GetRotationPs())",file114,"WalkApplyProcApRot",0x414);
    inst->sub_09e2cc0(target);
    if(g_1575574[4]){ref.GetLocatorWs();root.GetLocatorWs();root.GetLocatorWs();}
    return true;
}

// @func 0x000e7f00
void sub_00e7f00(void* p,bool flag)
{
    at<U8>(p,0x184)&=~1;
    auto n=owner(p);
    RECON_ASSERT(n,"pSNpc",file114,"ExtractMotionFromAnimation",0x428);
    auto& root=at<Locator>(n,0x110);
    auto oldRotation=root.m_rot.m;
    auto anim=sub_07dcc00((NdGameObject*)n);
    auto layer=sub_09fad80(anim);
    auto source=sub_09fad80(anim);
    if((at<U8>(p,0x184)&6)==2)sub_09fe530(layer,sub_00e8210,n);
    auto proc=(Process*)n;
    struct alignas(16) Visitor {
        void** vtable;
        float scale;
        Locator initial;
        Unk_ProcessHandle subject;
        bool enabled;
        U32 count;
    };
    Visitor visitor={vt_14806a8+2,slot<float>(n,0x1a0),root,{proc->m_pHandle,proc->field_8c},flag && g_1575e50[0x1d],0};
    auto next=sub_00e8b30((Unk_AnimLayerLocatorVisitor*)&visitor,source,&root);
    at<Locator>(p,0x70)=next;
    auto delta=next.m_pos.m-root.m_pos.m;
    at<V>(p,0x90)=V(delta);
    float step=g_1575574[9]?length(delta):__builtin_fmaxf(0,UnkV_Dot3(forward(oldRotation),delta)[0]);
    at<V>(p,0xa0)=V(_mm_set1_ps(step>=150?0:step));
    if(g_1575574[0] && sub_001b080(sub_0a73e90(),proc->m_pHandle,proc->field_8c))at<BoundFrame>(n,0xd0).GetParentSpace();
}

static void smooth114(void* p,void* cfg,float dt)
{
    auto& current=at<Polar>(p,0xf8);
    auto& desired=at<Polar>(p,0x100);
    float turn=at<float>(cfg,0xf0)*at<float>(p,0x118)*at<float>(p,0x11c);
    current.heading=sub_0bf7940(&at<float>(p,0x108),current.heading,desired.heading,dt,turn);
    float omega=at<float>(cfg,0xec);
    float x=omega*dt;
    float decay=1/(1+x+.48f*x*x+.235f*x*x*x);
    auto& velocity=at<float>(p,0x10c);
    float error=current.speed-desired.speed;
    float temp=dt*(velocity+omega*error);
    velocity=decay*(velocity-omega*temp);
    current.speed=__builtin_fmaxf(0,desired.speed+decay*(error+temp));
}

// @func 0x000e8d90
Locator sub_00e8d90(void* p,bool skip)
{
    auto n=owner(p);
    RECON_ASSERT(n,"pSNpc",file114,"UpdateAlignFromAnimationPs",0x47b);
    float dt=GetProcessDeltaTime();
    auto& frame=at<BoundFrame>(n,0xd0);
    auto parent=frame.GetParentSpace();
    auto origin=frame.GetLocatorWs().m_pos;
    auto cfg=settings114(n);
    auto proc=(Process*)n;
    if(!skip){
        smooth114(p,cfg,dt);
        if(g_1575574[2] || g_1575e50[0x1f]){
            auto sel=sub_0a73e90();
            auto live=Unk_ProcessFromHandleUnchecked(proc->m_pHandle,proc->field_8c);
            auto shot=live?(ProcessSnapshot*)live->field_80:nullptr;
            if(shot && sub_0a73a90(shot) && sub_0a73940(shot) && sel->sub_0bead10(shot->field_20)){
                char label[256];
                snprintf(label,sizeof(label),"yaw r=%.2f, c=%.2f",at<float>(p,0x100),at<float>(p,0xf8));
                frame.GetLocatorWs();
                frame.GetLocatorWs();
                sub_00e5180(&at<float>(p,0x100));
                sub_00e5180(&at<float>(p,0xf8));
            }
        }
    }
    Locator local=at<Locator>(p,0x70);
    struct Align {
        Locator oldWorld,newWorld;
        Unk_AnimStateInstance* current;
    } align;
    align.oldWorld=compose114(*parent,local);
    align.newWorld=align.oldWorld;
    if(!skip){
        U8 flags=at<U8>(p,0x184);
        at<float>(p,0x114)=(flags&2)?1:at<float>(p,0xfc);
        if((flags&3) || !sub_00e7dc0(p))++g_1575580;
        else {
            auto dir=sub_00e5180(&at<float>(p,0xf8));
            auto pos=origin.m+dir.m*at<V>(p,0xa0).m;
            pos[1]=align.oldWorld.m_pos.m[1];
            pos[3]=1;
            V q=sub_0c6e230(dir,V(_mm_setr_ps(0,1,0,0)),true);
            Unk_Mat44 m;
            for(int i=0;i<3;i++){
                __m128 axis=_mm_setzero_ps();
                axis[i]=1;
                m.row[i]=V(UnkQ_Rotate(q.m,axis));
            }
            m.row[3]=V(pos);
            align.newWorld.m_pos=m.row[3];
            sub_0cd1060(&align.newWorld.m_rot,m);
            local=relative114(*parent,align.newWorld);
        }
    }
    if(g_1575574[1])sub_001b080(sub_0a73e90(),proc?proc->m_pHandle:nullptr,proc?proc->field_8c:0);
    if(!g_1575574[5]){
        auto layer=sub_09fad80(sub_07dcc00((NdGameObject*)n));
        align.current=sub_09fbd50(layer);
        sub_09fe530(layer,sub_00ea060,&align);
    }
    return local;
}
