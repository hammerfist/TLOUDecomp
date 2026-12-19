#include <math.h>
// TU 241, game/ai/joint-modifiers, 0x201b10..0x205910, 55 functions. pending4.
#include "unk/ai-leg-241.h"
#include "unk/render.h"


// @func 0x00202410
void* sub_0202410(Base* p){
    auto n=resolve(p,0x30);
    return at<void*>(slot<void*>(n,0x308),0x40);
}


// @func 0x002024a0
void sub_02024a0(Base* p,const V* a,const V* b){
    auto n=(Character*)resolve(p,0x30);
    auto ray=slot<Ray*>(p,0x68);
    sub_07bb580(ray);
    sub_07bb8b0(ray,at<bool>(p,0x1c));
    sub_07bb740(ray,a,b);
    U8 state=slot<U8>(n,0x6a8);
    sub_07bc360(ray,n,state==27||state==28||state==41);
}


// @func 0x002025b0
I32 sub_02025b0(Base*,U32* ids,U32 cap){
    RECON_ASSERT(cap>=10,"maxJointIdsOut >= 10",LEG_FILE,"CollectRequiredEndEffectors",0x183);
    const U32 joints[]={0x6051b77f,0x9ac23022,0xf273a70c,0xd4d0e3f2,0xce1363b3,
        0xd9c305d,0xaf33bec5,0xc00a46f7,0xe1216d15,0xfbe2ed54};
    __builtin_memcpy(ids,joints,sizeof(joints));
    return 10;
}


// @func 0x00202620
void sub_0202620(Base* p){
    p->Unk_JointModifierBase::vf_40();
    at<bool>(p,0x4e0)=true;
}


// @func 0x00202640
void sub_0202640(Base* p){
    p->Unk_JointModifierBase::vf_48();
    auto n=Unk_ProcessFromHandleNoCheck(at<Unk_ProcessHandleRec*>(p,0x30));
    if(auto flags=at<U8*>(slot<void*>(n,0x308),0x40))*flags&=~8;
    at<bool>(p,0x4e0)=false;
}


// @func 0x002026d0
void sub_02026d0(Base* p,intptr_t delta,uintptr_t lo,uintptr_t hi){
    auto record=at<void*>(p,8);
    auto data=at<void*>(record,8);
    relocate(data,8,delta,lo,hi);
    relocate(data,16,delta,lo,hi);
    relocate(record,8,delta,lo,hi);
    p->Unk_JointModifierBase::vf_10(delta,lo,hi);
}


// @func 0x00202730
void sub_0202730(Base*){}


// @func 0x00202740
float sub_0202740(Base* p){return at<float>(p,0x14);}


// @func 0x00203340
void sub_0203340(Base*){}


// @func 0x002035e0
void sub_02035e0(Base*){}


// @func 0x002042c0
void sub_02042c0(Base*){}


// @func 0x00204590
Ray* sub_0204590(Base* p){return (Ray*)((U8*)p+0x40);}


// @func 0x002045a0
const Ray* sub_02045a0(const Base* p){return (const Ray*)((const U8*)p+0x40);}


// @func 0x002045b0
const char* sub_02045b0(Base*,I32 state){
    switch(state){
    case 0: return "disabled";
    case 1: return "stopped";
    case 2: return "moving";
    case 3: return "melee";
    }
    return "<unknown>";
}


// @func 0x002045d0
float sub_02045d0(const Unk_14eb030* blender,const Layer* layer,float init){
    if(!layer)return init;
    U32 count=at<U32>(layer,0x4c0);
    for(U32 i=count;i>0;--i){
        auto track=at<Unk_AnimStateInstanceTrack**>(layer,0x4b8)[i-1];
        if(!track)continue;
        float result=init;
        U32 len=at<U16>(track,0x12);
        for(U32 j=len;j>0;--j){
            auto inst=track->sub_09b7380(j-1);
            float value;
            if(!inst||!blender->vf_18(inst,&value))continue;
            float a=j==len?1.f:at<float>(inst,0x148);
            float b=j==len?1.f:at<float>(inst,0x154);
            result=blender->vf_20(result,value,b<a?b:a,a,b);
        }
        float x=1,y=1,z=1;
        if(i!=count){
            x=track->sub_09b7760();
            y=track->sub_09b7790();
            z=track->sub_09b77c0();
        }
        init=blender->vf_20(init,result,x,y,z);
    }
    return init;
}


// @func 0x00204770
void sub_0204770(Base*){}


// @func 0x00204e10
void* sub_0204e10(Process* n,Unk_JointModRecord* record){
    return make(n,record,g_1495690,0x4f0);
}


// @func 0x00204eb0
void* sub_0204eb0(Process* n,Unk_JointModRecord* record){
    auto p=make(n,record,g_1495760,0x530);
    at<Vec>(p,0x4f0)=at<Vec>(p,0x510)=_mm_setzero_ps();
    at<I32>(p,0x520)=0;
    at<V>(p,0x500)=at<BoundFrame>(n,0xd0).GetLocatorWs().m_pos;
    at<I32>(p,0x520)=0;
    at<U8>(p,0x524)=0;
    return p;
}


// @func 0x00204fa0
void sub_0204fa0(Base* p){destroy(p);}


// @func 0x00204fe0
void sub_0204fe0(Base* p){destroy(p);::operator delete(p);}


// @func 0x00205020
void sub_0205020(Base*){}


// @func 0x00205030
void sub_0205030(Base* p,bool flag){at<bool>(p,0x1c)=flag;}


// @func 0x00205040
bool sub_0205040(Base* p){
    // Both legs must have reached state 2 (0x20505f jae, then 0x20506e seta).
    if (at<U8>(p,0x2c)|g_15761d0[0xbe]) return false;
    if (at<U8>(p,0x440)<2) return false;
    return at<U8>(p,0x490)>=2;
}


// @func 0x00205080
void sub_0205080(Base* p,float weight){
    at<bool>(p,0x24)=true;
    at<float>(p,0x28)=weight;
}


// @func 0x00205090
void sub_0205090(Base* p){__builtin_memset((U8*)p+0x440,0,0xa0);}


// @func 0x002050c0
void sub_02050c0(Base* p,const V* matrix){
    for(I32 i=0;i<2;++i){
        auto feet=&at<V>(p,0x450+i*0x50);
        feet[0].m=transform(matrix,feet[0].m)+matrix[3].m;
        feet[1].m=transform(matrix,feet[1].m);
        feet[2].m=transform(matrix,feet[2].m)+matrix[3].m;
    }
}


// @func 0x00205230
void sub_0205230(Base* p){at<bool>(p,0x2c)=true;}


// @func 0x00205240
void sub_0205240(Base* p){destroy(p);}


// @func 0x00205280
void sub_0205280(Base* p){destroy(p);::operator delete(p);}


// @func 0x002052c0
void sub_02052c0(Base* p){destroy(p);}


// @func 0x00205300
void sub_0205300(Base* p){destroy(p);::operator delete(p);}


// @func 0x00205340
void sub_0205340(void* p){::operator delete(p);}


// @func 0x00205350
V sub_0205350(void*){return V(_mm_setr_ps(0,1,0,0));}


// @func 0x00205360
bool sub_0205360(void*,Inst* inst,V* out){
    alignas(16) U8 result[48];
    if(!evaluate(inst,0x1ac7bf35,result))return false;
    auto q=at<Vec>(result,16);
    out->m=_mm_setr_ps(2*(q[0]*q[1]-q[3]*q[2]),1-2*(q[0]*q[0]+q[2]*q[2]),2*(q[1]*q[2]+q[3]*q[0]),0);
    return true;
}


// @func 0x00205450
V sub_0205450(void*,const V& a,const V& b,float,float t,float){
    float dot=UnkV_Dot3(a.m,b.m)[0];
    float angle=__builtin_acosf(dot<-1?-1:dot>1?1:dot);
    float sine=sinf(angle);
    if(sine<__FLT_MIN__){
        Vec blend=a.m*_mm_set1_ps(1-t)+b.m*_mm_set1_ps(t);
        return UnkV_Dot3(blend,blend)[0]>0?V(norm(blend)):b;
    }
    return V((a.m*_mm_set1_ps(sinf((1-t)*angle))+b.m*_mm_set1_ps(sinf(t*angle)))/_mm_set1_ps(sine));
}


// @func 0x002055f0
void sub_02055f0(void* p){::operator delete(p);}


// @func 0x00205600
Feet sub_0205600(void*){
    Feet value;
    value.flags=0;
    return value;
}


// @func 0x00205610
bool sub_0205610(void* blender,Inst* inst,Feet*){
    alignas(16) U8 a[48],b[48];
    bool left=evaluate(inst,0xc1297b51,a);
    bool right=evaluate(inst,0xb1b6002b,b);
    resolve(blender,8);
    return left||right;
}


// @func 0x00205730
Feet sub_0205730(void*,const Feet& a,const Feet& b,float,float,float t){
    Feet result;
    result.flags=a.flags|b.flags;
    result.left.m=a.left.m+(b.left.m-a.left.m)*_mm_set1_ps(t);
    result.right.m=a.right.m+(b.right.m-a.right.m)*_mm_set1_ps(t);
    return result;
}


// @func 0x00205780
void sub_0205780(void* p){::operator delete(p);}


// @func 0x00205790
float sub_0205790(void*){return 0;}


// @func 0x002058f0
float sub_02058f0(void*,const float& a,const float& b,float,float t,float){
    return (1-t)*a+t*b;
}


// @func 0x00205910
float sub_0205910(void* blender){
    auto n=(Character*)resolve(blender,8);
    if(!n)return 1;
    auto control=at<void*>(n,0x610);
    if(!control)return 1;
    auto modifier=slot<void*>(control,0x68);
    if(!modifier)return 1;
    auto layer=sub_09fab20(sub_07dcc00(n),0x4f0cff90);
    float cap=1;
    if(layer&&sub_07c0330(n))cap-=slot<float>((void*)layer,8);
    float amount=slot<float>(modifier,0x90);
    return amount<cap?amount:cap;
}


// @func 0x002057a0
bool sub_02057a0(void* blender,Inst* inst,float* out){
    float result=1;
    switch(inst->sub_09e2b40()){
    case 0x8fb0e754:case 0x9c690f1c:
        result=sub_0205910(blender);
        break;
    case 0x91eff8b1:case 0xb7e27e70:case 0x1dcb7e8d:case 0xe5dfb0f0:
        if(auto n=Unk_ProcessFromHandleNoMark(at<Unk_ProcessHandleRec*>(blender,8),at<U32>(blender,0x10))){
            if(auto control=at<void*>(n,0x610)){
                if(auto modifier=slot<void*>(control,0x58))result=slot<float>(modifier,0x108);
            }
        }
        break;
    default:
        result=(at<U32>(inst,0xf8)&0xe000000)?1.f:0.f;
    }
    *out=result;
    return true;
}


// @func 0x00201b10
V sub_0201b10(const V& normal){
    Vec up=_mm_setr_ps(0,1,0,0);
    float y=normal.m[1];
    if(!(y>.1f&&y<.999999f))return V(up);
    Vec axis=_mm_setr_ps(normal.m[2],0,-normal.m[0],0);
    float len=length(axis);
    if(!(len>1.e-5f))return V(up);
    float angle=__builtin_atan2f(__builtin_sqrtf((1-y)*.5f),__builtin_sqrtf((1+y)*.5f));
    if(angle>.3926990926f)angle=.3926990926f;
    return V(up*_mm_set1_ps(cosf(2*angle))+
             _mm_setr_ps(normal.m[0],0,normal.m[2],0)*_mm_set1_ps(sinf(2*angle)/len));
}


// @func 0x00203160
V sub_0203160(void* blender,const Layer* layer,const V& init){
    return blend(blender,layer,init);
}


// @func 0x00203350
Feet sub_0203350(void* blender,const Layer* layer,const Feet& init){
    return blend(blender,layer,init);
}


// @func 0x00204780
Heights sub_0204780(Base* p){
    Heights result;
    result.valid=false;
    if(at<I32>(p,0x20)!=3)return result;
    auto data=legData(p);
    if(!data||!(at<U8>(data,0)&8))return result;
    result.valid=true;
    float height=at<BoundFrame>(resolve(p,0x30),0xd0).GetLocatorWs().m_pos.m[1];
    for(I32 i=0;i<5;++i)result.heights[i]=height+at<float>(data,0x3e4+4*i);
    return result;
}


// @func 0x002048d0
I32 sub_02048d0(Base* p,float* transition){
    auto n=(Character*)resolve(p,0x30);
    auto layer=sub_09fad80(sub_07dcc00(n));
    auto previous=at<I32>(p,0x20);
    *transition=.2f;
    auto other=at<void*>(at<void*>(at<void*>(n,0x610),8),0x30);
    if(other&&slot<bool>(other,0x118)&&slot<bool>(other,0x120))return 0;
    if(sub_07c0330(n))return 0;
    I32 state=previous;
    if(auto inst=sub_09fbd30(layer)){
        if(at<U8>(n,0x5f1)&2)state=2;
        else{
            U32 flags=at<U32>(inst,0xf8);
            if(sub_09df4d0(layer,0x2000000,0)>.9999f)state=1;
            else if(flags&0x8000000)state=3;
            else state=(flags>>25)&2;
        }
        *transition=at<float>(inst,0x144);
    }
    if(state==1)return 2;
    if(state||!previous)return state;
    if(sub_0870fc0(n))return at<float>(p,0x14)>0?2:0;
    if(slot<I32>(layer,0x18))return 2;
    if(previous!=1)return 0;
    I32 duration=I32(*transition*300);
    I32 start=at<I32>(p,0x10);
    return !sub_0a7de20(n,&duration,&start);
}


// @func 0x00204af0
I32 sub_0204af0(Base* p){
    auto n=resolve(p,0x30);
    auto& frame=at<BoundFrame>(n,0xd0);
    auto& previous=at<Vec>(p,0x500);
    Vec target=(frame.GetLocatorWs().m_pos.m-previous)/_mm_set1_ps(GetProcessDeltaTime());
    previous=frame.GetLocatorWs().m_pos.m;
    float dt=GetProcessDeltaTime();
    float x=dt*30;
    Vec decay=_mm_set1_ps(1/(1+x+.48f*x*x+.235f*x*x*x));
    auto& speed=at<Vec>(p,0x4f0);
    auto& value=at<Vec>(p,0x510);
    Vec diff=value-target;
    Vec step=(speed+diff*_mm_set1_ps(30))*_mm_set1_ps(dt);
    speed=(speed-step*_mm_set1_ps(30))*decay;
    value=target+(diff+step)*decay;
    if(sub_0a7f240(n)!=0x87280dbf&&sub_0a7f240(n)!=0xea3f5816&&sub_0a7f240(n)!=0x25d76468
       &&length(value)<.2f&&length(target)<.01f&&at<U8>(n,0xc231)){
        at<bool>(p,0x524)=true;
        if(at<U8>(n,0xc231)!=2)return 2;
        return at<I32>(sub_0a74fc0(),16)-at<I32>(p,0x520)<90?2:1;
    }
    at<bool>(p,0x524)=false;
    return 0;
}


// @func 0x00201e40
void sub_0201e40(Base* p){
    auto n=(Character*)resolve(p,0x30);
    p->Unk_JointModifierBase::Init();
    auto ray=sub_0204590(p);
    sub_07bb1f0(ray);
    setCharacter241(ray,n);
    at<I32>(p,16)=0;
    sub_0205090(p);
    slot<Ray*>(p,0x68);
    auto data=legData(p);
    if(!data)return;
    Vec up=_mm_setr_ps(0,1,0,0);
    at<U8>(data,0x254)=0;
    at<Vec>(data,0x1c0)=up;
    auto cache=(Unk_AnimDataSub28*)sub_09f88d0(sub_07dcc00(n));
    U32 ids[10];
    sub_02025b0(p,ids,10);
    auto joints=&at<I16>(data,0x220);
    for(I32 i=0;i<10;++i)joints[i]=sub_07e00e0(n,ids[i]);
    float scale=at<float>(sub_09f6900(cache),0);
    for(I32 i=0;i<2;++i){
        Unk_Mat44 mat;
        sub_09f6ee0(cache,&mat,joints[2+i*5]);
        at<float>(data,0x190+4*i)=scale*at<float>(&mat,0x34);
        at<bool>(data,0x121+i)=at<float>(&mat,0x24)<0;
    }
    for(I32 i=0;i<2;++i){
        Unk_Mat44 mat;
        sub_09f6e60(cache,&mat,joints[5*i]);
        Vec axis=-at<Vec>(&mat,32);
        axis[3]=0;
        at<Vec>(data,0x1a0+16*i)=axis;
        auto& probe=at<Probe>(data,0x130+0x30*i);
        probe.flags=0;
        probe.pos.m=_mm_setzero_ps();
        probe.normal.m=up;
    }
    at<bool>(data,0x255)=true;
    at<bool>(p,0x1c)=(at<U8>(n,0x494)&2)!=0;
    at<float>(p,0x14)=1;
    at<float>(p,0x18)=100;
    at<I32>(p,0x20)=0;
    at<bool>(p,0x24)=at<bool>(p,0x2c)=false;
    auto param=at<U8*>(sub_07dcc00(n),0x18)+0xb0;
    auto record=at<void*>(p,8);
    auto payload=sub_0c81090(32,4);
    at<U32>(record,0)=0xae0f63db;
    at<void*>(record,8)=payload;
    at<U32>(record,16)=32;
    at<U8>(record,20)|=1;
    at<bool>(p,0x4e0)=true;
    V a=*sub_09f6a80(cache,joints[2]);
    V b=*sub_09f6a80(cache,joints[7]);
    auto parent=at<BoundFrame>(n,0xd0).GetParentSpace();
    a=local241(parent,a);
    b=local241(parent,b);
    sub_02024a0(p,&a,&b);
    at<void*>(payload,8)=at<void*>(slot<void*>(n,0x308),0x40);
    at<void*>(payload,16)=param;
    at<I32>(payload,24)=1;
    at<U8>(data,0)&=~8;
}


// @func 0x002042d0
void sub_02042d0(Base* p){
    if(!slot<bool>(p,0x50))return;
    auto n=(Character*)resolve(p,0x30);
    slot<Ray*>(p,0x68);
    auto data=legData(p);
    if(!data)return;
    if((at<U8>(data,0)&8)&&at<bool>(data,0x255))at<bool>(data,0x255)=false;
    auto cache=(const Unk_AnimDataSub28*)sub_09f8930(sub_07dcc00(n));
    float dt=GetProcessDeltaTime()==0?1.f/30:GetProcessDeltaTime();
    Vec offset=at<Vec>(n,0x230)*_mm_set1_ps(dt);
    V a(sub_09f6a80(cache,at<I16>(data,0x224))->m+offset);
    V b(sub_09f6a80(cache,at<I16>(data,0x22e))->m+offset);
    auto& frame=at<BoundFrame>(n,0xd0);
    a.m[1]=b.m[1]=frame.GetLocatorWs().m_pos.m[1];
    auto parent=frame.GetParentSpace();
    a=local241(parent,a);
    b=local241(parent,b);
    sub_02024a0(p,&a,&b);
}


// @func 0x00202cb0
void sub_0202cb0(Base* p){
    auto n=(Character*)resolve(p,0x30);
    float duration=.2f;
    I32 next=slot<I32>(p,0xb8,&duration);
    auto nav=(Unk_NavCharacter*)sub_0866f30(n);
    auto& speed=at<float>(p,0x18);
    auto& state=at<I32>(p,0x20);
    if(nav&&(sub_0869260(nav)||slot<bool>(nav,0x6c0))){
        duration=.2f;
        speed=5;
    }
    if(next!=state){
        speed=duration>0?1/duration:100;
        I32 old=state;
        state=next;
        at<I32>(p,16)=n->field_b0->m_frame;
        if(!next||!old){
            auto data=legData(p);
            if(data&&next==1){
                at<BoundFrame>(n,0xd0).GetLocatorWs();
                auto cache=(Unk_AnimDataSub28*)sub_09f88d0(sub_07dcc00(n));
                at<V>(data,0x200)=*sub_09f6a80(cache,at<I16>(data,0x224));
                at<V>(data,0x210)=*sub_09f6a80(cache,at<I16>(data,0x22e));
            }
        }
    }
    float target=1;
    if(nav&&slot<bool>(nav,0x880)&&sub_0867170(nav)){
        speed=5;
        if(auto anim=sub_07dcc00((NdGameObject*)nav)){
            target=1-at<float>(sub_09f9630(anim),0xd8);
            target=target<0?0:target>1?1:target;
        }
    }
    auto& weight=at<float>(p,0x14);
    float step=at<float>(n->field_b0,0x18)*speed;
    if(step<0)step=0;
    auto layerLimit=[&](float start){
        Blender b(g_14958a0,(Process*)nav);
        return sub_02045d0((const Unk_14eb030*)&b,sub_09fad80(sub_07dcc00(n)),start);
    };
    bool fade=state&&nav&&sub_0870fc0((Process*)nav);
    if(!state||fade)target=0;
    else if(nav){
        float limit=layerLimit(1);
        if(limit<target)target=limit;
    }
    float delta=target-weight;
    weight+=delta<-step?-step:delta>step?step:delta;
    if(fade){
        float limit=layerLimit(weight);
        if(limit<weight)weight=limit;
    }
    if(auto anim=sub_07dcc00(n)){
        if(auto layer=sub_09fab20(anim,0x4f0cff90)){
            float limit=1-slot<float>((void*)layer,8);
            if(limit<weight)weight=limit;
        }
    }
}


// Length() of a translation in the range asserts: all four lanes, as d*rsqrt(d), 0 below FLT_MIN.
static inline float length4(__m128 v){ return _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot4(v,v))); }

// @func 0x002035f0
void sub_02035f0(Base* p,bool reset,const V* probe,Unk_AiFrame frame,const Locator* ps,const Locator* ws,
                         void*,const U8* hit,bool fresh,CachedProbe* cache,Probe* out){
    const char* fn="UpdateLegProbeResults";
    RECON_ASSERTF(length4(ps->m_pos.m)<100000,"Length(alignPs.GetTranslation()) < 100000.0f",LEG_FILE,fn,0x3cd,
        "align ps translation out of range: %s",[&]{ Unk_Vec4 pos=ps->m_pos; return sub_0983ad0(&pos,0); }());
    RECON_ASSERTF(length4(ws->m_pos.m)<100000,"Length(alignWs.GetTranslation()) < 100000.0f",LEG_FILE,fn,0x3ce,
        "align ws translation out of range: %s",[&]{ Unk_Vec4 pos=ws->m_pos; return sub_0983ad0(&pos,0); }());
    RECON_ASSERTF(length4(probe->m)<100000,"Length(probePosPs) < 100000.0f",LEG_FILE,fn,0x3cf,
        "probe pos translation out of range: %s",sub_0983ad0((const Unk_Vec4*)probe,0));
    V projected=*probe;
    auto& normal=cache->normal.m;
    if(!reset){
        Vec offset=probe->m-cache->pos.m;
        projected.m[1]=cache->pos.m[1]-(normal[0]*offset[0]+normal[2]*offset[2])/normal[1];
        float age=(frame.m_value-cache->frame)/150.f;
        age=age<0?0:age>1?1:age;
        Vec d=probe->m-cache->probe.m;
        float limit=.15f*(1-age)+.01f*age;
        reset=__builtin_sqrtf(d[0]*d[0]+d[2]*d[2])>limit||__builtin_fabsf(d[1])>.25f;
    }
    if(reset){
        __builtin_memset(cache,0,sizeof(*cache));
        projected.m=_mm_setzero_ps();
    }else if(cache->count<100)++cache->count;
    if(!(hit[0]&&fresh)&&cache->count>=2&&!g_15761d0[0xbe]&&!at<U8>(p,0x2c)){
        out->flags=cache->flags;
        out->pos=local241(ps,projected);
        out->normal.m=UnkQ_InvRotate(ps->m_rot.m,normal);
        return;
    }
    if(!hit[0]){
        out->flags=0;
        return;
    }
    out->flags|=1;
    auto& point=at<BoundFrame>(hit,16);
    RECON_ASSERTF(length4(point.GetLocatorWs().m_pos.m)<100000,
        "Length(rayCasterResults.m_point.GetTranslation()) < 100000.0f",LEG_FILE,fn,fresh?0x3e0:0x418,
        "raycaster result translation out of range: %s",[&]{ Unk_Vec4 pos=point.GetLocatorWs().m_pos; return sub_0983ad0(&pos,0); }());
    out->pos=local241(ws,point.GetLocatorWs().m_pos);
    Vec direction=forward241(point.GetLocatorWs().m_rot.m);
    out->normal=sub_0201b10(V(UnkQ_InvRotate(ws->m_rot.m,direction)));
    out->flags=(out->flags&~6u)|(hit[2]?2:0)|(hit[1]?4:0);
    cache->probe=*probe;
    cache->flags=out->flags;
    cache->pos.m=ps->m_pos.m+UnkQ_Rotate(ps->m_rot.m,out->pos.m);
    normal=UnkQ_Rotate(ps->m_rot.m,out->normal.m);
    cache->frame=frame.m_value;
    cache->fresh=fresh;
}


// @func 0x00202750
void sub_0202750(Base* p){
    if(g_15761d0[0xc0]){
        p->Unk_JointModifierBase::vf_48();
        if(auto flags=(U8*)legData(p))*flags&=~8;
    }else if(at<bool>(p,0x4e0))p->Unk_JointModifierBase::vf_40();
    auto n=(Character*)resolve(p,0x30);
    auto data=legData(p);
    if(!data||!slot<bool>(p,0x50))return;
    sub_0202cb0(p);
    auto ray=slot<Ray*>(p,0x68);
    auto& flags=at<U32>(data,0);
    bool active=flags&8;
    flags=(flags&~8u)|(at<bool>(ray,0x15)?8:0);
    at<U8>(data,0x254)=0;
    V pos=slot<V>(n,0x7d8);
    struct Params { U64 values[3]; };
    auto params=slot<Params>(n,0x690);
    __builtin_memcpy((U8*)data+0x23c,&params,24);
    at<U8>(data,0x120)=at<U8>(p,0x20);
    at<float>(data,0x124)=at<float>(p,0x14);
    at<float>(data,0x198)=active?pos.m[1]:0;
    Blender axis(g_1495830,n),feet(g_1495868,n);
    at<V>(data,0x1c0)=sub_0203160(&axis,sub_09fad80(sub_07dcc00(n)),V(_mm_setr_ps(0,1,0,0)));
    at<Feet>(data,0x1d0)=sub_0203350(&feet,sub_09fad80(sub_07dcc00(n)),Feet{});
    at<float>(data,0x3c0)=GetProcessDeltaTime();
    at<bool>(data,0x234)=at<bool>(p,0x24);
    at<bool>(p,0x24)=false;
    at<float>(data,0x238)=at<float>(p,0x28);
    auto ws=at<BoundFrame>(n,0xd0).GetLocatorWs();
    auto& ps=at<Locator>(n,0x110);
    V probe[2]={ps.m_pos,ps.m_pos};
    sub_07bb760(ray,probe,probe+1);
    U32 bit=at<U32>(g_167af58,0x14);
    bool reset=((at<U64>(at<void*>(n,0x38),32+8*(bit>>6))>>(bit&63))&1)&&sub_0869260((Unk_NavCharacter*)n);
    Unk_AiFrame frame;
    frame.m_value=n->field_b0->m_frame;
    for(I32 i=0;i<2;++i){
        auto hit=sub_07bb780(ray,i,-1);
        sub_02035f0(p,reset,probe+i,frame,&ps,&ws,nullptr,hit,at<bool>(ray,0x200+i*0x80),
                    &at<CachedProbe>(p,0x440+i*0x50),&at<Probe>(data,0x130+i*0x30));
    }
    sub_07bb3c0(ray);
}
