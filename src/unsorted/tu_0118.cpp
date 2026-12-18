// TU 118, game/ai/simple, 0xff3d0..0x104aa0, 32 functions. pending4.

#include "unk/simple-steering.h"
using namespace Steering118;
U32 g_1575ff0,g_1576010;
// TU-private: the original addresses it with direct [rip] operands.
static __m128 g_1576000;
namespace Steering118 {
inline bool valid(Vec v){return _mm_movemask_ps(_mm_cmpeq_ps(v,g_1576000))!=15;}
}


// @func 0x000ff3d0
void sub_00ff3d0(void* target)
{
    at<Unk_ProcessHandle>(target,0).m_pRec = nullptr;
    at<Unk_ProcessHandle>(target,0).m_id = 0;
    vec(target,0x10)=zero();
    at<U32>(target,0x20)=0;
    at<float>(target,0x24)=-1;
    at<float>(target,0x28)=0;
    at<U16>(target,0x2c)=0;
    vec(target,0x70)=g_1576000;
}

// @func 0x000ff410
void sub_00ff410(void* p,const V* goal,U32 id,float a,float b)
{
    vec(p,0x10)=goal->m;
    at<U32>(p,0x20)=id;
    at<float>(p,0x24)=a;
    at<float>(p,0x28)=b;
}

// @func 0x000ff570
Process* sub_00ff570(void* p)
{
    return Unk_ProcessFromHandle(at<Unk_ProcessHandle>(p,0));
}

// @func 0x000ff430
V sub_00ff430(void* p,U32 mode)
{
    auto proc=sub_00ff570(p);
    if(proc && mode==4)return at<BoundFrame>(proc,0xd0).GetLocatorWs().m_pos;
    return at<V>(p,0x10);
}

// @func 0x000ff4f0
void sub_00ff4f0(void* p,U32 user,U32 id,float a,float b)
{
    Process* proc = nullptr;
    if (user) proc = (Process*)sub_07dbfd0(sub_0a7a3d0(&g_1769bb0,user));
    // Q14: Resolve the complete process handle before writing either field.
    auto* record = proc ? proc->m_pHandle : nullptr;
    const U32 processId = proc ? proc->field_8c : 0;
    auto& h=at<Unk_ProcessHandle>(p,0);
    h.m_pRec = record;
    h.m_id = processId;
    at<U32>(p,0x20)=id;
    at<float>(p,0x24)=a;
    at<float>(p,0x28)=b;
}

// @func 0x000ff5f0
void sub_00ff5f0(void* p){vec(p,0x20)=g_1576000;}

// @func 0x000ff600
void sub_00ff600(void* p){vec(p,0x20)=g_1576000;}

// @func 0x000ff610
bool sub_00ff610(void* p){return valid(vec(p,0x20));}

// @func 0x000ff630
void sub_00ff630(void*){}

// @func 0x000ff640
void sub_00ff640(void* edge)
{
    vec(edge,0x40)=g_1576000;
    at<I32>(edge,0x60)=-1;
    at<U32>(edge,0x64)=0;
    at<void*>(edge,0x68)=nullptr;
    at<I32>(edge,0x70)=-1;
    at<U32>(edge,0x74)=0;
}

// @func 0x000ff670
bool sub_00ff670(void* a,void* b)
{
    if(!valid(vec(a,0x40)) || !valid(vec(b,0x40)))return false;
    if(a==b)return true;
    if(at<U32>(a,0x64)!=at<U32>(b,0x64))return false;
    if(at<U32>(a,0x64))return at<U32>(a,0x74)==at<U32>(b,0x74);
    return at<void*>(a,0x68)==at<void*>(b,0x68) && at<I32>(a,0x70)==at<I32>(b,0x70);
}

// @func 0x000ff6d0
void sub_00ff6d0(void* edge,const V* position)
{
    Vec delta=xz(position->m-vec(edge,0));
    Vec segment=xz(vec(edge,0x10)-vec(edge,0));
    float size=length(segment);
    float t=dot(delta,norm(segment))*(size>1e-6f?1/size:__FLT_MAX__);
    float distance=t<0?length(delta):t>1?length(xz(position->m-vec(edge,0x10))):dot(delta,vec(edge,0x30));
    vec(edge,0x40)=fill(distance);
}

// @func 0x000ff8d0
void sub_00ff8d0(){}

// @func 0x000ff8e0
void sub_00ff8e0(){}

// @func 0x000ff8f0
void sub_00ff8f0(){}

// @func 0x000ff900
V sub_00ff900(const V* a,const V* b)
{
    // Q14: swapped-pair dot form (vaddps operand order, 0xff923).
    Vec d=b->m+a->m;   // Q14: b is loaded first (vaddps xmm0,[rsi] after [rdx]) [V 0xff90b].
    return V(UnkV_NormalizeOr(d,UnkV_Dot3P(d,d),_mm_setzero_ps()));
}

// @func 0x000ff980
V sub_00ff980(const V* a,const V* b){return V(_mm_min_ps(_mm_max_ps(a->m+b->m,zero()),fill(1.1f)));}

// @func 0x000ff9a0
void sub_00ff9a0(void* out,void* input,const V* axis,bool reverse)
{
    auto cfg=at<void*>(input,0x10);
    auto dir=reverse?zero()-axis->m:axis->m;
    vec(out,0x10)=dir;
    float width=at<float>(cfg,0x88);
    vec(out,0)=vec(input,0x9d0)-fill(width)*dir;
    vec(out,0x30)=zero();
    vec(out,0x40)=fill(width-at<float>(cfg,0x84));
    float dist=dot(vec(input,0x940)-vec(out,0),dir);
    vec(out,0x20)=dist<0?g_1576000:fill(dist);
}

// @func 0x000ffa40
void sub_00ffa40(void* out,void* input,const V* fallback,void* probes,I32 count,const I32* indices,const float* weights)
{
    auto cfg=at<void*>(input,0x10);
    vec(out,0x20)=g_1576000;
    vec(out,0x30)=fill(at<float>(cfg,0x68));
    vec(out,0x40)=fill(at<float>(cfg,0x6c));
    Vec normal=zero();
    bool found=false;
    float closest=__FLT_MAX__;
    for(int i=0;i<count;++i){
        auto ray=(U8*)probes+indices[i]*0x70;
        if(!at<U8>(ray,0x6c))continue;
        if(i==count-1 && closest==__FLT_MAX__)break;
        Vec hit=vec(ray,0x20),n=vec(ray,0x30);
        float d=dot(n,vec(input,0x940)-hit);
        if(d<0)d=__FLT_MAX__;
        if(i<count-1 && d<closest){
            closest=d;
            vec(out,0)=hit;
        }
        normal+=fill(weights[i])*n;
        found=true;
    }
    if(!found)return;
    Vec dir=unit(normal,fallback->m);
    vec(out,0x10)=dir;
    if(dot(dir,fallback->m)>=.707f){
        float dist=dot(vec(input,0x940)-vec(out,0),dir);
        if(dist>=0)vec(out,0x20)=fill(dist);
    }
}

// @func 0x001020d0
void sub_01020d0(Process* self)
{
    at<float>(self,0x6d8)=0;
    sub_00e7e10(sub_00eda50(self),0);
}

// @func 0x00104aa0
void sub_0104aa0()
{
    g_1575ff0=0;
    g_1576000=fill(__FLT_MAX__);
}
static struct Init118 {Init118(){sub_0104aa0();}} init118;

extern float g_1519acc,g_1519ad0,g_1519ad4;


// @func 0x000ffc80
void sub_00ffc80(void* out,void* input,void* probes,bool spline,bool corridor)
{
    auto right=(U8*)out+0x50;
    sub_00ff600(out);
    sub_00ff600(right);
    Vec tangent=vec(input,0x9e0);
    V side(_mm_setr_ps(tangent[2],tangent[1],-tangent[0],tangent[1]));
    if(spline && corridor){
        sub_00ff9a0(out,input,&side,true);
        sub_00ff9a0(right,input,&side,false);
    }
    if(g_1575e50[0x33] || !at<float>(at<void*>(input,0x10),0x64))return;
    if(!spline)side.m=vec(input,0x980);
    for(int k=0;k<2;k++){
        V fallback(k?side.m:zero()-side.m);
        I32 indices[3]={k?5:3,k?6:4,k?2:0};
        float weights[3]={g_1519acc,g_1519ad0,g_1519ad4};
        alignas(16) U8 plane[0x50];
        sub_00ffa40(plane,input,&fallback,probes,3,indices,weights);
        void* dst=k?right:out;
        if(vec(plane,0x20)[0]<vec(dst,0x20)[0])memcpy(dst,plane,sizeof(plane));
    }
}

// @func 0x00100350
void sub_0100350(void* out,void* input,void* probes)
{
    alignas(16) U8 side[0x80],center[0x80];
    vec(out,0x40)=g_1576000;
    at<I32>(out,0x60)=-1;
    sub_00ff640(side);
    sub_00ff640(center);
    float limit=at<float>(at<void*>(input,0x10),0x78);
    Vec pos=vec(input,0x940);
    for(int i=0;i<3;i++){
        auto edge=i==1?center:side;
        auto ray=(U8*)probes+i*0x70;
        if(!at<U8>(ray,0x6c))continue;
        float dist=length(vec(ray,0x20)-vec(ray,0));
        if(dist>limit || dist>=vec(edge,0x40)[0])continue;
        vec(edge,0)=_mm_blend_ps(vec(ray,0x40),pos,2);
        vec(edge,0x10)=_mm_blend_ps(vec(ray,0x50),pos,2);
        at<I32>(edge,0x60)=i;
        at<void*>(edge,0x68)=at<void*>(ray,0x60);
        at<I32>(edge,0x70)=at<I32>(ray,0x68);
        Vec d=norm(xz(vec(edge,0x10)-vec(edge,0)));
        vec(edge,0x20)=d;
        vec(edge,0x30)=_mm_setr_ps(d[2],d[1],-d[0],d[1]);
        vec(edge,0x50)=vec(ray,0x20);
        sub_00ff6d0(edge,&at<V>(input,0x940));
    }
    bool adjacent=false;
    if(at<I32>(side,0x60)!=-1 && at<I32>(center,0x60)!=-1){
        for(int i=0;i<=16;i+=16)for(int j=0;j<=16;j+=16){
            auto d=vec(side,i)-vec(center,j);
            adjacent|=dot(d,d)<.0001f;
        }
    }
    if(valid(vec(center,0x40)) && (adjacent || vec(side,0x40)[0]>=vec(center,0x40)[0]))
        memcpy(out,center,0x78);
    else if(valid(vec(side,0x40)))memcpy(out,side,0x78);
}

// @func 0x001008a0
void sub_01008a0(void* out,void* input,void*,bool debug)
{
    if(debug)++g_1576010;
    auto self=at<Process*>(input,0);
    auto move=sub_00eda50(self);
    if(sub_00e6210(move,at<float>(input,0xa18)))return;
    float limit=at<float>(at<void*>(input,0x10),0xa4);
    Vec velocity=vec(self,0x230);
    float cosine=sub_1085fb0(1.8325957f,1,0);
    U32 hostile=at<U32>(input,0x930);
    U32 count=hostile+at<U32>(input,0x934);
    for(U32 i=0;i<count;i++){
        auto obj=(U8*)input+0x30+i*0x30;
        Vec pos=vec(input,0x940);
        Vec otherVelocity=xz(vec(obj,0x10));
        float approach=dot(otherVelocity-velocity,vec(input,0x970));
        sub_00e61e0(move,approach);
        if(approach>-2.5f)continue;
        float radius=at<float>(obj,0x28);
        Vec predicted=_mm_blend_ps(vec(obj,0),pos,2)+norm(otherVelocity)*fill(length(otherVelocity)*GetProcessDeltaTime());
        Vec normal=norm(pos-predicted);
        if(dot(normal,vec(input,0x970))>=cosine)continue;
        float d=length(pos-predicted)-radius;
        if(d<=0 || d>limit || d>=vec(out,0x40)[0])continue;
        Vec tangent=_mm_setr_ps(-normal[2],normal[1],normal[0],normal[1]);
        Vec point=predicted+normal*fill(radius);
        vec(out,0)=point-tangent*fill(radius);
        vec(out,0x10)=point+tangent*fill(radius);
        vec(out,0x20)=tangent;
        vec(out,0x30)=normal;
        vec(out,0x40)=fill(d);
        vec(out,0x50)=predicted-normal*fill(radius);
        at<I32>(out,0x60)=-1;
        at<I32>(out,0x64)=i<hostile?2:1;
        at<void*>(out,0x68)=nullptr;
        at<I32>(out,0x70)=-1;
        at<U32>(out,0x74)=at<U32>(obj,0x20);
    }
}


// @func 0x00103670
void sub_0103670(void* out,void* input,const V* range,const V* nearDist,const V* weight)
{
    if(at<U8>(input,0xd41) && g_1575e50[0x2b])++g_1576010;
    U32 start=at<U32>(input,0x930);
    U32 end=start+at<U32>(input,0x934);
    float ahead=0,behind=0,peak=0;
    for(U32 i=start;i<end;++i){
        Vec delta=xz(vec(input,0x940)-vec(input,0x30+i*0x30));
        float distance=length(delta);
        if(distance>range->m[0])continue;
        Vec dir=norm(delta);
        float threshold=sub_1085fb0(.5235988f,1,0);
        Vec front=vec(input,0x970);
        float alignment=dot(dir,front);
        float side=.2f+.8f*clamp(1-__builtin_fabsf(alignment),0,1);
        float approach=__builtin_fmaxf(0,-alignment-threshold)/threshold;
        float retreat=__builtin_fmaxf(0,alignment-threshold)/threshold;
        float falloff=clamp(1-distance/nearDist->m[0],0,1);
        float amount=falloff*weight->m[0];
        if(!(amount>0))amount=.25f*weight->m[0]*clamp((distance-range->m[0])/(nearDist->m[0]-range->m[0]),0,1);
        vec(out,0)+=fill(side*amount)*norm(dir-front*fill(alignment))*vec(input,0x9a0);
        ahead=__builtin_fmaxf(ahead,approach*amount);
        behind=__builtin_fmaxf(behind,retreat*amount);
        peak=__builtin_fmaxf(peak,falloff*weight->m[0]);
        vec(out,0x30)=_mm_max_ps(vec(out,0x30),fill(amount));
    }
    vec(out,0x10)=fill(behind<ahead?ahead:-behind);
    vec(out,0x30)=vec(out,0x40)=fill(peak);
}

// @func 0x00103ab0
void sub_0103ab0(Process* self,Process* other,void* input)
{
    auto move=sub_00eda50(self);
    auto world=at<BoundFrame>(other,0xd0).GetLocatorWs();
    Vec relative=xz(vec(other,0x230)-vec(self,0x230));
    Vec delta=xz(vec(input,0x940)-world.m_pos.m);
    V dir(norm(delta));
    if(at<I32>(move,0x17c)!=-1)return;
    float distance=length(delta);
    if(distance<1.5f && dot(relative,dir.m)>0){
        float facing=dot(dir.m,vec(input,0x950));
        if(facing>.5f || facing<=-.5f){
            int side=facing>.5f?1:dot(dir.m,vec(input,0x960))<0?0:2;
            sub_00e71d0(move,side);
            if(auto player=sub_049c950(other))slot<void>(at<void*>(player,0x1178),0xe8,&dir);
        }
    }
    if(g_1575e50[0x25] && distance<8){
        char text[128];
        snprintf(text,sizeof(text),"distToTarget = %.2f",distance);
    }
}
struct Unk_156a488_target;
extern Unk_156a488_target* g_156a488;
static void testEllipse118(void* out,Process* candidate)
{
    auto pos=at<BoundFrame>(candidate,0xd0).GetLocatorWs().m_pos;
    auto d=UnkQ_InvRotate(vec(out,0x50),pos.m-vec(out,0x40))-vec(out,0x60);
    auto scaled=vec(out,0)*fill(d[0])+vec(out,0x10)*fill(d[1])+vec(out,0x20)*fill(d[2]);
    float sq=dot(scaled,scaled);
    if(sq<vec(out,0x80)[0]){
        vec(out,0x80)=fill(sq);
        at<U32>(out,0x90)=at<U32>(candidate,0xa8);
        vec(out,0x70)=pos.m;
    }
}

// @func 0x00104690
void sub_0104690(void* out,const Locator* origin,U32 mode,float major,float minor)
{
    at<Locator>(out,0x40)=*origin;
    vec(out,0x60)=_mm_setr_ps(0,0,__builtin_sqrtf(__builtin_fabsf(major*major-minor*minor)),0);
    vec(out,0)=_mm_setr_ps(1/minor,0,0,0);
    vec(out,0x10)=_mm_setr_ps(0,1,0,0);
    vec(out,0x20)=_mm_setr_ps(0,0,1/major,0);
    vec(out,0x30)=_mm_setr_ps(0,0,0,1);
    at<U32>(out,0x90)=0;
    vec(out,0x80)=fill(1);
    if(auto player=slot<Process*>(g_156a488,0x60,0))testEllipse118(out,player);
    if(!mode){
        Unk_NpcManagerAccess access;
        U32 count=at<U32>(access.m_pMgr,0);
        for(U32 i=0;i<count && !at<U32>(out,0x90);++i){
            if(auto candidate=sub_00c9250(access.m_pMgr,i))testEllipse118(out,candidate);
        }
    }
}

static float sq118(Vec d) {return dot(d,d);}
static float ramp118(float v,float from,float to){return clamp((v-from)/(to-from),0,1);}
static int side118(void* edge,void* input,bool spline,bool chase,Vec target)
{
    Vec first=vec(edge,0),last=vec(edge,0x10),tangent=vec(edge,0x20);
    float forwardDot=dot(tangent,vec(input,0x950));
    int pick=forwardDot>0;
    if(spline){
        Vec origin=vec(input,0x9b0);
        if(__builtin_fminf(sq118(first-origin),sq118(last-origin))<=64){
            Vec goal=vec(input,0x9f0);
            pick=sq118(last-goal)<sq118(first-goal);
        }
    }else if(chase)pick=dot(target-vec(input,0x940),tangent)>=0;
    if(__builtin_fabsf(forwardDot)>sub_1085fb0(.78539816f,0,0))pick=forwardDot>=0;
    return pick;
}
static bool crosses118(void* edge,Vec target)
{
    Unk_SnpcNavSegment segment={V(vec(edge,0)),V(vec(edge,0x10)),V(zero()-vec(edge,0x30))};
    Vec pos=vec(edge,0x50);
    Vec move=xz(target-pos);
    Vec extend=norm(move)*fill(.02f);
    return sub_00fbd80(&segment,V(pos-extend),V(move+extend),nullptr);
}

// @func 0x00100c80
void sub_0100c80(void* out,void* input,void* probes,bool corridor)
{
    vec(out,0)=vec(out,0x30)=zero();
    vec(out,0x20)=fill(1);
    auto self=at<Character*>(input,0);
    U32 mode=sub_00f0360(self);
    bool spline=sub_00ed100(mode),chase=mode==3 || mode==4;
    bool debug=at<U8>(input,0xd41) && (g_1575e50[0x28] || g_1575e50[0x29] || g_1575e50[0x2a]);
    if(debug)++g_1576010;
    alignas(16) U8 edge[0x80],walls[0xa0];
    sub_00ff640(edge);
    sub_00ff600(walls);
    sub_00ff600(walls+0x50);
    auto cfg=at<void*>(input,0x10);
    if(at<void*>(input,0x18))sub_00ffc80(walls,input,probes,spline,corridor);
    if(!g_1575e50[0x32] && at<float>(cfg,0x70))sub_0100350(edge,input,probes);
    if(!g_1575e50[0x35] && !chase && at<float>(cfg,0x94))
        sub_01008a0(edge,input,nullptr,at<U8>(input,0xd41) && g_1575e50[0x2c]);
    auto previous=(U8*)self+0x8f0;
    Vec pos=vec(input,0x940),front=vec(input,0x970);
    Vec steering=zero();
    float urgency=0;
    if(valid(vec(edge,0x40))){
        auto target=chase?vec(self,0x8d0):zero();
        float nearDist=at<float>(cfg,0x74),farDist=at<float>(cfg,0x78);
        int pick=sub_00ff670(edge,previous)?at<int>(self,0x980):side118(edge,input,spline,chase,target);
        float dist=vec(edge,0x40)[0];
        urgency=ramp118(dist,farDist,nearDist);
        if(chase && !crosses118(edge,target))
            urgency*=1-ramp118(length(xz(target-pos)),at<float>(cfg,0xb8),at<float>(cfg,0xb4));
        if(urgency>0){
            Vec away=norm(vec(edge,0x30)+vec(edge,0x20)*fill(pick?1:-1));
            float offset=.75f*(1+ramp118(dist,nearDist,0));
            Vec aim=vec(edge,pick*16)+away*fill(offset)-pos;
            steering=(unit(aim,front)-front)*fill(urgency);
            if(dot(away,steering)<0)steering=zero();
            vec(out,0)=steering*vec(input,0x9a0);
            vec(out,0x30)=fill(urgency);
            memcpy(previous,edge,0x78);
            at<I32>(self,0x980)=pick;
            vec(self,0x970)=_mm_setr_ps(pick?away[2]:-away[2],0,pick?-away[0]:away[0],0);
        }
    }
    if(valid(vec(previous,0x40))){
        Vec d=vec(previous,16*at<int>(self,0x980))-pos;
        float projection=dot(d,vec(self,0x970));
        if(projection<=0)vec(previous,0x40)=g_1576000;
        else if(g_1575e50[0x22]){
            char msg[64];
            snprintf(msg,sizeof(msg),"dts=%.2f",projection);
        }
    }
    Vec intended=unit(front+steering,front);
    float weights[2]={};
    for(int i=0;i<2;++i){
        auto wall=walls+0x50*i;
        if(!sub_00ff610(wall))continue;
        float weight=ramp118(vec(wall,0x20)[0],vec(wall,0x40)[0],vec(wall,0x30)[0]);
        weights[i]=weight;
        Vec normal=vec(wall,0x10);
        float approach=__builtin_fmaxf(0,-dot(intended,normal));
        vec(out,0x30)=_mm_max_ps(vec(out,0x30),fill(weight));
        vec(out,0)+=normal*fill(.95f*approach+.05f)*fill(weight)*vec(input,0x9a0)*fill(1-urgency);
    }
    vec(out,0x20)+=vec(out,0x30)*fill(at<float>(cfg,0xf4));
    if(debug){
        char msg[512];
        auto distance=[](Vec v){return valid(v)?v[0]:-1.f;};
        snprintf(msg,sizeof(msg),"forward:    urg/dst: %.2f / %.1f\nside:       urgency: L %.2f R %.2f /\n"
                 "            dist:    L %.1f R %.1f\nTOTAL       urgency: %.2f  turn rate: %.2f",
                 urgency,distance(vec(edge,0x40)),weights[0],weights[1],distance(vec(walls,0x20)),
                 distance(vec(walls,0x70)),vec(out,0x30)[0],vec(out,0x20)[0]);
    }
}

// @func 0x00101b80
void sub_0101b80(Process* self)
{
    auto& flags=at<U16>(self,0x3b8);
    if(flags&0x8000)return;
    auto cfg=Unk_ScriptPointerGet(&at<Unk_ScriptPointer>(self,0x3e0));
    auto& frame=at<BoundFrame>(self,0xd0);
    auto origin=frame.GetLocatorWs();
    alignas(16) U8 ellipse[0xa0];
    sub_0104690(ellipse,&origin,1,at<float>(cfg,0x1c),at<float>(cfg,0x20));
    U32 id=at<U32>(ellipse,0x90);
    if(id){
        if(auto poly=sub_08991d0(&at<NavPolyHandle>(self,0x868))){
            Unk_NavMeshMoveEx move={};
            move.m_iEdge=-1;
            move.m_pStartPoly=poly;
            Vec start=frame.GetLocatorWs().m_pos.m;
            Vec dir=vec(ellipse,0x70)-start;
            Vec extend=norm(dir)*fill(.01f);
            move.m_start=V(start-extend);
            move.m_move=V(dir+extend);
            auto mesh=at<Unk_NavMeshHandle>(poly,0x58);
            sub_00fc2f0(&move,sub_08990d0(&mesh),at<U32>(self,0x420));
            if(move.m_hit)id=0;
        }
    }
    if(id){
        if((flags&0x1000) && !at<U8>(cfg,0x19))return;
        flags|=0x1000;
    }else{
        if(!(flags&0x1000))return;
        flags&=~0x1000;
    }
    Unk_BoxedValue params[4]={{at<U32>(self,0xa8),0,3},{id,0,3}};
    sub_0777390(&g_1642b90,id?0x22c87751:0x1c80d844,params,params+1,params+2,params+3);
}

struct SteeringResult118 {
    Vec delta,speed,turn,urgency,weight;
    SteeringResult118():delta(zero()),speed(zero()),turn(fill(1)),urgency(zero()),weight(zero()){}
};
static void separate118(SteeringResult118& result,void* input)
{
    auto cfg=at<void*>(input,0x10);
    if(!g_1575e50[0x34] && at<float>(cfg,0x50)){
        V range(fill(at<float>(cfg,0x54))),nearDist(fill(at<float>(cfg,0x58))),weight(fill(at<float>(cfg,0x50)));
        sub_0103670(&result,input,&range,&nearDist,&weight);
    }
}
static Vec correct118(void* input,Vec target,float degrees,float strength)
{
    Vec front=vec(input,0x970);
    float threshold=sub_1085fb0(degrees*.017453293f,1,0);
    return dot(front,target)<threshold?(target-front)*vec(input,0x9a0)*fill(strength):zero();
}
static Vec spline118(void* input,bool flock)
{
    auto cfg=at<void*>(input,0x10);
    float weight=at<float>(cfg,flock?0x3c:0x24);
    if(g_1575e50[0x2f] || !weight)return zero();
    if(at<U8>(input,0xd41) && g_1575e50[0x26])++g_1576010;
    return correct118(input,vec(input,0x9e0),at<float>(cfg,flock?0x40:0x34),weight);
}
static Vec corridor118(void* input,Vec& urgency,Vec weight=fill(1))
{
    if(at<U8>(input,0xd41) && g_1575e50[0x27])++g_1576010;
    Vec pos=vec(input,0x940),dir=vec(input,0x9c0);
    Vec offset=xz(vec(input,0x9b0)-pos);
    Vec lateral=offset-dir*fill(dot(dir,offset));
    Vec distance=UnkV_SafeSqrt(UnkV_Dot3(lateral,lateral));
    Vec width=_mm_max_ps(vec(input,0xa00)*fill(.25f),fill(.5f));
    Vec ratio=_mm_max_ps(distance,zero())*UnkV_RecipNR(width);
    urgency=_mm_min_ps(_mm_max_ps(ratio,zero()),fill(1))+zero();
    return (weight*urgency)*xz(vec(input,0x9f0)-pos);
}
static void apply118(void* move,void* input,Vec steering,float speed)
{
    Vec dir=sub_00e5180(&at<float>(move,0xf8)).m;
    V result(norm(dir+steering/vec(input,0x9a0)));
    sub_00e6aa0(move,&result,speed);
}
static Vec damp118(Vec current,Vec target,Vec& velocity,float rate)
{
    float dt=GetProcessDeltaTime(),x=dt*rate;
    Vec decay=fill(1/(1+x+.48f*x*x+.235f*x*x*x));
    Vec error=current-target;
    Vec inc=fill(dt)*(velocity+fill(rate)*error);
    velocity=decay*(velocity-fill(rate)*inc);
    return target+decay*(error+inc);
}
static void event118(Process* self,U32 message,U32 target)
{
    Unk_BoxedValue args[4]={{at<U32>(self,0xa8),0,3},{target,0,3}};
    sub_0777390(&g_1642b90,message,args,args+1,args+2,args+3);
}

// @func 0x001020f0
void sub_01020f0(Process* self,void* input)
{
    auto spline=at<Unk_CatmullRom*>(input,0x18);
    if(!spline)return;
    auto move=sub_00eda50(self);
    auto cfg=at<void*>(input,0x10);
    float speed=at<float>(self,0x6d8);
    if(speed>.5f && !at<U8>(cfg,0x18)){
        auto world=at<BoundFrame>(self,0xd0).GetLocatorWs();
        alignas(16) U8 ellipse[0xa0];
        sub_0104690(ellipse,&world,0,at<float>(cfg,0x1c),at<float>(cfg,0x20));
        U32 target=at<U32>(ellipse,0x90);
        float desired=at<float>(move,0x104);
        if(target){
            if(desired>.5f)event118(self,0xb190970b,target);
            speed=0;
        }else if(desired<=.5f)event118(self,0x953068f0,0);
    }
    if(speed<=0)sub_00e6aa0(move,&at<V>(input,0x9e0),speed);
    else if(!at<U8>(cfg,0)){
        Vec delta=spline118(input,false);
        if(!g_1575e50[0x30] && at<float>(cfg,0x38)){
            Vec urgency;
            delta+=corridor118(input,urgency,fill(at<float>(cfg,0x38)));
        }
        apply118(move,input,delta,speed);
        // Direct steering clears both velocity accumulators used by the damped path.
        auto proc=at<Process*>(input,0);
        vec(proc,0x870)=vec(proc,0x880)=_mm_setzero_ps();
    }else{
        auto proc=at<Process*>(input,0);
        V target=at<V>(input,0x9d0),dir=at<V>(input,0x9e0);
        if(!(at<U16>(self,0x3b8)&8)){
            float t=ramp118(at<float>(input,0xa00),at<float>(cfg,4),at<float>(cfg,8));
            float rate=(1-t)*at<float>(cfg,0xc)+t*at<float>(cfg,0x10);
            auto world=at<BoundFrame>(proc,0xd0).GetLocatorWs();
            target.m=damp118(world.m_pos.m,target.m,vec(proc,0x870),rate);
        }else{
            int age=at<Clock*>(self,0xb0)->m_frame-at<I32>(self,0x6e4);
            if(age<=1050 && !(at<U8>(move,0x184)&8)){
                float rate=2+73*clamp(age/300.f/3,0,1);
                auto& frame=at<BoundFrame>(proc,0xd0);
                target.m=damp118(frame.GetLocatorWs().m_pos.m,target.m,vec(proc,0x870),rate);
                Vec current=forward(frame.GetLocatorWs().m_rot.m);
                dir.m=unit(damp118(current,dir.m,vec(proc,0x880),rate),dir.m);
            }
        }
        sub_00e7b30(move,&target,&dir,speed);
    }
    if(at<U8>(input,0xd41) && (g_1575e50[0x26] || g_1575e50[0x27] || g_1575e50[0x28]))sub_0789f20(spline,nullptr);
}
static float match118(Process* self,void* move,void* input,Unk_SplineTracker* tracker,
                      Process* other,Unk_SplineTracker* mover)
{
    float arc;
    if(mover && mover->sub_07c65c0()==tracker->sub_07c65c0())arc=mover->sub_07c61c0();
    else{
        I32 hint=at<I32>(tracker,0x48);
        auto spline=tracker->sub_07c6560();
        auto pos=at<BoundFrame>(other,0xd0).GetLocatorWs().m_pos;
        arc=sub_0788d20(spline,&pos,&hint);
    }
    auto cfg=at<void*>(input,0x10);
    if(at<U8>(input,0xd41) && g_1575e50[0x28])++g_1576010;
    float speed=sub_00e61e0(sub_00eda50(at<Process*>(input,0)),length(xz(vec(other,0x230))));
    float change=speed-at<float>(input,0xa1c);
    float strength=at<float>(cfg,0x7c);
    float urgency=strength*ramp118(__builtin_fabsf(change),at<float>(cfg,0x8c),at<float>(cfg,0x90));
    float accel=change*urgency;
    float gap=arc-at<float>(input,0xa10);
    float catchUp=strength*ramp118(__builtin_fabsf(gap),at<float>(cfg,0x84),at<float>(cfg,0x88));
    float correction=(gap<0?-.8f:.8f)*catchUp;
    if(g_1575e50[0x28]){
        at<BoundFrame>(other,0xd0).GetLocatorWs();
        if(at<U8>(input,0xd41)){
            char msg[256];
            snprintf(msg,sizeof(msg),"speed pct: cur: %.2f  mover: %.2f  delta: %.2f\ndist to mover:  %.1f\n"
                     "match accel:    %.2f (urgency %.2f)\ncatch up accel: %.2f (urgency %.2f)\n",
                     at<float>(input,0xa1c),speed,change,gap,accel,urgency,correction,catchUp);
        }
    }
    return accel+catchUp*(correction-accel);
}

// @func 0x00102b20
void sub_0102b20(Process* self,void* input)
{
    auto spline=at<Unk_CatmullRom*>(input,0x18);
    if(!spline)return;
    auto move=sub_00eda50(self);
    auto tracker=slot<Unk_SplineTracker*>(self,0x440);
    auto other=sub_00ff570((U8*)self+0x8c0);
    auto cfg=at<void*>(input,0x10);
    bool follow=false;
    Unk_SplineTracker* mover=nullptr;
    if(other){
        auto pos=at<BoundFrame>(other,0xd0).GetLocatorWs().m_pos;
        mover=slot<Unk_SplineTracker*>(other,0x440);
        auto path=mover?mover->sub_07c6560():nullptr;
        float range=3*at<float>(cfg,0x88);
        follow=!g_1575e50[0x31] && path && at<float>(cfg,0x7c) && sq118(pos.m-vec(input,0x940))<range*range;
    }
    Vec steer=spline118(input,true);
    float accel=follow?match118(self,move,input,tracker,other,mover):at<float>(self,0x6d8)-at<float>(input,0xa1c);
    SteeringResult118 avoidance,separation;
    if(at<U8>(input,0xd40))sub_0100c80(&avoidance,input,(U8*)input+0xa30,follow);
    else{
        avoidance.delta=corridor118(input,avoidance.urgency);
    }
    separate118(separation,input);
    float desired=clamp((separation.speed[0]+accel)+at<float>(input,0xa18),0,1.1f);
    float dt=GetProcessDeltaTime();
    float reciprocal=_mm_rcp_ps(fill(dt))[0];
    reciprocal+=reciprocal*(0.f-(dt*reciprocal-1.f));
    float actual=sub_00e61e0(move,reciprocal*at<float>(input,0x990));
    Vec delta=zero();
    if(!sub_00e6210(move,actual))
        delta=avoidance.delta+(fill(1)-avoidance.urgency)*steer+(fill(1)-avoidance.urgency)*separation.delta;
    apply118(move,input,delta,desired);
    sub_00e61c0(move,avoidance.turn[0]);
    if(at<U8>(input,0xd41) && (g_1575e50[0x26] || g_1575e50[0x27]))sub_0789f20(spline,nullptr);
    if(at<U8>(cfg,0xe9) && !g_1575e50[0x37]){
        auto player=slot<Process*>(g_156a488,0x60,0);
        auto partner=sub_00fd210(g_1575e50,0x83b7e09d);
        if(player)sub_0103ab0(self,player,input);
        if(partner)sub_0103ab0(self,(Process*)partner,input);
    }
}

// @func 0x00103d10
void sub_0103d10(Process* self,void* input)
{
    auto move=sub_00eda50(self);
    auto proc=at<Process*>(input,0);
    SteeringResult118 avoidance,separation;
    if(at<U8>(input,0xd40))sub_0100c80(&avoidance,input,(U8*)input+0xa30,false);
    separate118(separation,input);
    Vec delta=sub_00ff430((U8*)proc+0x8c0,at<U32>(input,0xa20)).m-vec(input,0x940);
    if(delta[1]>-2 && delta[1]<2)delta[1]=0;
    auto cfg=at<void*>(input,0x10);
    float accel=0;
    Vec steer=zero();
    if(!g_1575e50[0x36] && at<float>(cfg,0xa8)){
        float tolerance=at<float>(proc,0x8e4);
        if(tolerance<0)tolerance=at<float>(cfg,0xb0);
        U32 flags=at<U32>(proc,0x8e0);
        if(at<U8>(proc,0x8ed)){
            if(!(flags&3))accel=-__FLT_MAX__;
        }else{
            if(at<U8>(input,0xd41) && g_1575e50[0x2d])++g_1576010;
            steer=correct118(input,norm(xz(delta)),at<float>(cfg,0xac),at<float>(cfg,0xa8));
            if(avoidance.urgency[0]>0 && !sub_00e6210(sub_00eda50(proc),at<float>(input,0xa18)))steer=zero();
            accel=at<float>(self,0x6d8)-at<float>(input,0xa1c);
            float along=length(delta);
            float lateral=0;
            if(flags&4){
                auto front=vec(input,0x950);
                along=dot(delta,front);
                auto projected=front*fill(along);
                if(delta[1]==0)projected=xz(projected);
                lateral=length(delta-projected);
            }
            float step=at<float>(input,0x990);
            if(!(flags&3) && along-at<float>(proc,0x8e8)<=step && lateral<=tolerance){
                accel=-__FLT_MAX__;
                at<U8>(proc,0x8ec)=1;
            }
            bool reached=flags&4?(along<=step && lateral<=tolerance):along<=tolerance;
            if(reached || (at<U8>(proc,0x8ec) && stateId(move)==0xab2104b9)){
                at<U8>(proc,0x8ed)=1;
                Unk_BoxedValue args[4]={{at<U32>(proc,0xa8),0,3}};
                sub_0777390(&g_1642b90,0x59a21fa2,args,args+1,args+2,args+3);
            }
        }
    }
    float speed=0;
    if(accel>-__FLT_MAX__)speed=clamp(accel+separation.speed[0]+at<float>(input,0xa18),0,1.1f);
    else sub_00e6f00(move);
    Vec correction=zero();
    if(!sub_00e6210(move,speed))
        correction=avoidance.delta+(fill(1)-avoidance.urgency)*separation.delta+(fill(1)-avoidance.urgency)*steer;
    apply118(move,input,correction,speed);
    sub_00e61c0(move,avoidance.turn[0]);
}
