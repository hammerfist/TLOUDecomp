// TU 649, 0x066b230..0x066d65d, 15 functions. No source path string.
// game/vehicle inferred from neighbouring units. Reconstructed by gplead.
#include "unk/vehicle-probes.h"
using namespace Unk_Vehicle;

#include "unk/assert.h"
#include "unk/level.h"
#include "unk/gamelib-player.h"
#include "unk/startup.h"

void* operator new(size_t);
void* sub_06573f0();
void* sub_0658630();
void* sub_06642b0();
void* sub_06652d0();
bool sub_08359e0(void*,StringId32);
float sub_0667b10(Process*);
Character* sub_06691a0(Process*,I32);
bool sub_0669ef0(Process*);
void* sub_066a0c0(Process*);
void* sub_0becb50(const Unk_BoxedValue*);
Clock* sub_0a74fc0();
Unk_Vec4 sub_0c6e230(const Unk_Vec4&,const Unk_Vec4&,bool);
extern void* vt_014cb280[];
extern void* vt_014cb2b8[];
extern void* vt_014cb2f0[];

namespace Unk_HorseInput {
using V=Unk_Vec4;
struct Command {
    V direction;
    bool field_10,pressed,field_12,field_13,field_14,field_15;
    float scale;
};
struct Motion {
    void* start;
    void* current;
    void* end;
    U8 arena[0x88];
    void* input;
    void* overrideInput;
    bool enabled;
    Process* owner;
    void* turn;
    void* anim;
    void* probes;
    void* extra;
    void* path;
    Command command;
    V flat;
    V facing;
    float speed,vertical,yaw;
    U32 pad;
    U32 frames;
    I32 lastPress,lastDecay;
    U32 presses;
    Locator pose() { return at<BoundFrame>(owner,0xd0).GetLocatorWs(); }
    void* install(void** table,U32 bytes) {
        auto p=(U8*)(((uintptr_t)start+15)&~uintptr_t(15));
        current=p+bytes;
        RECON_ASSERT(current<=end,"m_current <= m_last","../../shared/src\\ndlib/memory/arena.h","AllocateLocal",0x2a);
        at<void**>(p,0)=table+2;
        at<Unk_ProcessHandleRec*>(p,8)=owner->m_pHandle;
        at<U32>(p,16)=owner->field_8c;
        input=p;
        return p;
    }
    void reset() { at<U32>(install(vt_014cb280,0x20),24)=128; }
    void* layer() {
        auto ac=sub_07dcc00((NdGameObject*)owner);
        return ac ? sub_09fade0(ac) : nullptr;
    }
};
static_assert(offsetof(Motion,command)==0xf0 && offsetof(Motion,presses)==0x14c,"motion offsets");
inline I32 ticks() { return at<I32>(sub_0a74fc0(),0x10); }
inline float dot3(__m128 a,__m128 b) { return _mm_cvtss_f32(UnkV_Dot3(a,b)); }
inline float magnitude(__m128 v) { return sqrtf(dot3(v,v)); }
inline float bound(float v,float limit) { return v>limit ? limit : v<-limit ? -limit : v; }
inline __m128 normalized(__m128 v,__m128 fallback) { return UnkV_NormalizeOr(v,UnkV_Dot3(v,v),fallback); }
}
using namespace Unk_HorseInput;


// @func 0x0066b230
void sub_066b230(void* obj,Process* h)
{
    auto m=(Motion*)obj;
    m->start=(U8*)m+0x20;
    m->end=(U8*)m+0xa0;
    m->overrideInput=nullptr;
    m->enabled=true;
    m->turn=m->probes=m->extra=m->path=nullptr;
    m->command={_mm_setzero_ps(),false,false,false,false,true,false,1};
    m->frames=0xffffff;
    m->lastPress=m->lastDecay=-0x40000000;
    m->presses=0;
    m->owner=h;
    m->reset();
    m->flat=_mm_setzero_ps();
    m->speed=m->vertical=m->yaw=0;
    m->pad=0;
    m->facing=forward(m->pose().m_rot.m);
    if (!sub_0669ef0(h)) m->turn=sub_06642b0();
    m->anim=sub_06573f0();
    m->probes=sub_0658630();
    slot<void>(m->probes,0x10,h,sub_0669ef0(h));
    m->path=sub_06652d0();
    slot<void>(m->path,0x10,h);
    if (sub_08359e0(g_164a780,0xc2f2eba)) {
        auto p=operator new(0x28);
        at<void**>(p,0)=vt_014cb2f0+2;
        at<Unk_ProcessHandleRec*>(p,8)=h->m_pHandle;
        at<U32>(p,16)=h->field_8c;
        at<bool>(p,0x18)=true;
        at<U32>(p,0x1c)=at<U32>(p,0x20)=0;
        at<bool>(p,0x24)=false;
        m->overrideInput=p;
    }
}

// @func 0x0066b4c0
void sub_066b4c0(void* obj)
{
    auto m=(Motion*)obj;
    // The pointer is cleared whether or not it was set [V 0x66b4d3 skips only the call].
    if (m->turn) slot<void>(m->turn,8);
    m->turn=nullptr;
}

// @func 0x0066b4f0
bool sub_066b4f0(void* obj)
{
    auto m=(Motion*)obj;
    auto layer=m->layer();
    return layer && slot<bool>(m->anim,0x18,layer);
}

// @func 0x0066b540
bool sub_066b540(void* obj)
{
    auto m=(Motion*)obj;
    if (!m->turn) return false;
    auto layer=m->layer();
    return layer && slot<bool>(m->turn,0x18,layer);
}
void sub_066b7a0(Motion*);
void sub_066bbe0(Motion*,const Command*);
void sub_066c2a0(Motion*);

// @func 0x0066b5a0
void sub_066b5a0(void* obj)
{
    auto m=(Motion*)obj;
    ++m->frames;
    if (ticks()-m->lastDecay>=901) {
        m->presses=m->frames<=2 && m->presses ? m->presses-1 : 0;
        m->lastDecay=ticks();
    } else if (ticks()-m->lastPress>=151) {
        m->presses=0;
        m->lastDecay=ticks();
    }
    if (m->probes) slot<void>(m->probes,0x28);
    slot<void>(m->anim,0x38);
    if (m->extra) slot<void>(m->extra,0x28);
    if (sub_0669ef0(m->owner) && m->anim && m->path)
        slot<void>(m->path,0x50,sub_066b4f0(m) ? 0.f : slot<float>(m->anim,0x40));
    if (m->path) slot<void>(m->path,0x20);
    auto pose=m->pose();
    slot<void>(m->anim,0x28,&pose);
    sub_066b7a0(m);
    sub_066bbe0(m,&m->command);
    sub_066c2a0(m);
    if (m->probes) slot<void>(m->probes,0x20);
    if (m->extra) slot<void>(m->extra,0x20);
    if (m->probes) slot<void>(m->probes,0x30);
    pose=m->pose();
    slot<void>(m->anim,0x30,&pose);
}

// @func 0x0066b7a0
void sub_066b7a0(Motion* m)
{
    Command cmd={_mm_setzero_ps(),false,false,false,false,true,false,1};
    if (m->input) {
        cmd=slot<Command>(m->input,0x18);
        if (cmd.field_13) m->reset();
    }
    if (cmd.field_12 && m->overrideInput && m->enabled)
        cmd=slot<Command>(m->overrideInput,0x18);
    if (cmd.field_10 && magnitude(cmd.direction.m)<.01f) {
        auto f=forward(m->pose().m_rot.m);
        cmd.direction.m=normalized(_mm_blend_ps(f,_mm_setzero_ps(),10),_mm_setzero_ps());
    }
    if (m->extra) cmd=slot<Command>(m->extra,0x38,&cmd);
    if (m->probes && cmd.field_14) {
        auto old=cmd.direction;
        float len=magnitude(old.m);
        cmd.direction=slot<V>(m->probes,0x48,&old);
        cmd.scale=len>.01f ? magnitude(cmd.direction.m)/len : 1;
    }
    m->flat.m=_mm_blend_ps(cmd.direction.m,_mm_setzero_ps(),10);
    m->command=cmd;
}

// @func 0x0066bbd0
void sub_066bbd0(void*) {}

// @func 0x0066cda0
bool sub_066cda0(void* obj,V* out)
{
    auto m=(Motion*)obj;
    V v;
    if (!m->path || !slot<bool>(m->path,0x58,&v)) return false;
    *out=v;
    return true;
}

// @func 0x0066cde0
bool sub_066cde0(void* obj,Unk_Event* event)
{
    auto m=(Motion*)obj;
    auto n=event->m_numParams;
    auto a=n>0 ? event->m_params : &g_17697c0;
    auto b=n>1 ? event->m_params+1 : &g_17697c0;
    switch (event->m_message) {
    case 0xe5ba6c56:
        m->reset();
        event->m_response={1,0,1};
        break;
    case 0x8be0e736:
        if (m->path) slot<void>(m->path,0x48);
        break;
    case 0x9b10d1dc:
        if (m->anim) slot<void>(m->anim,0x20,(bool)(U8)a->m_value);
        break;
    case 0x21354d29:
        if (n==2) {
            auto params=sub_0becb50(b);
            if (params) {
                auto p=m->install(vt_014cb2b8,0x50);
                at<V>(p,0x20)=*(V*)a->m_value;
                memcpy((U8*)p+0x30,params,12);
                at<float>(p,0x3c)=0;
                at<bool>(p,0x40)=false;
            }
            event->m_response={(U64)(params!=nullptr),0,1};
            break;
        }
        // fall through
    case 0x66cfa72c: {
        auto params=sub_0becb50(b);
        auto p=m->install(vt_014cb2f0,0x28);
        at<bool>(p,0x18)=false;
        at<U32>(p,0x1c)=(U32)a->m_value;
        at<U32>(p,0x20)=at<U32>(params,0);
        at<U8>(p,0x24)=at<U8>(params,4);
        break;
    }
    case 0x2ff1f51e: m->enabled=(U8)a->m_value; break;
    case 0x80d9115e:
        event->m_response={0,0,6};
        memcpy(&event->m_response.m_value,&m->speed,4);
        break;
    case 0x89ee82d7:
        if (n!=2) return false;
        if (m->path) slot<void>(m->path,0x38,at<float>(a,0),at<float>(b,0));
        break;
    case 0x1718bfac:
        if (m->extra) slot<void>(m->extra,0x30,at<float>(a,0));
        break;
    case 0xf5a5e464:
        if (m->path) slot<void>(m->path,0x40,at<float>(a,0));
        break;
    default: return false;
    }
    return true;
}

// @func 0x0066d270
void sub_066d270(void* obj,I64 delta,uintptr_t lo,uintptr_t hi)
{
    auto m=(Motion*)obj;
    auto adjust=[&](void*& p,int offset) {
        // Q14: Skip null virtual targets and check the reloaded byte pointer against both bounds.
        if (offset) {
            if (!p) return;
            slot<void>(p,offset,delta,lo,hi);
        }
        char* q=(char*)p;
        if (q && q >= (char*)lo && q < (char*)hi) p=q+delta;
    };
    relocate(at<void*>(m,0xb8),delta,lo,hi);
    adjust(m->turn,0x10);
    adjust(m->anim,0x10);
    adjust(m->start,0);
    adjust(m->current,0);
    adjust(m->end,0);
    adjust(m->input,0x10);
    adjust(m->overrideInput,0x10);
    adjust(m->probes,0x18);
    adjust(m->extra,0x18);
    adjust(m->path,0x18);
}

// @func 0x0066d4a0
void sub_066d4a0(void* obj)
{
    auto m=(Motion*)obj;
    m->facing=forward(m->pose().m_rot.m);
    m->yaw=0;
}

// @func 0x0066d550
void sub_066d550(void* obj)
{
    auto m=(Motion*)obj;
    if (m->input) slot<void>(m->input,0x20);
    if (m->frames>2 && ticks()-m->lastPress<150) {
        m->presses=m->presses!=~0u;
        m->lastDecay=ticks();
    }
    m->frames=0;
    m->lastPress=ticks();
}

// @func 0x0066d5e0
V sub_066d5e0(void* obj,const V* from,const V* to)
{
    auto m=(Motion*)obj;
    return !sub_066b4f0(m) && m->probes ? slot<V>(m->probes,0x38,from,to) : *to;
}


// @func 0x0066bbe0
void sub_066bbe0(Motion* m,const Command* cmd)
{
    auto values=(float*)sub_066a0c0(m->owner);
    if (!values) return;
    auto ac=sub_07dcc00((NdGameObject*)m->owner);
    if (!ac) return;
    auto layer=sub_09fad80(ac);
    if (!layer) return;
    float minimum=values[0];
    auto rot=m->pose().m_rot;
    float reverse=0;
    V desired=m->path ? slot<V>(m->path,0x28,&m->flat,&reverse) : m->flat;
    I32 elapsed=at<I32>(at<void*>(m->owner,0xb0),0x1c);
    float strength=magnitude(m->flat.m);
    if (m->turn) {
        auto rider=sub_06691a0(m->owner,0);
        if (!rider || sub_07be4e0(&at<Unk_PlayerJoypad>(rider,0x1cb0),0xc8e948bc,false)) {
            auto right=UnkQ_Rotate(rot.m,_mm_setr_ps(1,0,0,0));
            float side=-dot3(right,desired.m);
            float along=dot3(forward(rot.m),desired.m);
            auto q=m->pose().m_rot;
            slot<void>(m->turn,0x20,&q,&desired,layer,along,side,strength);
        }
        auto q=m->pose().m_rot;
        auto time=elapsed;
        slot<void>(m->turn,0x28,&q,&desired,layer,&time);
    }
    bool extended=sub_0669ef0(m->owner);
    slot<void>(m->anim,0x48,layer,cmd,extended,sub_06691a0(m->owner,0)!=nullptr);
    float t=powf(strength,1.3f);
    if (fabsf(t)<.1f) t=0;
    bool boost=cmd->scale>.8f && cmd->field_10;
    U32 presses=m->presses>(U32)cmd->field_15 ? m->presses : (U32)cmd->field_15;
    float requested=boost ? values[3]+presses*values[4] : -99999.f;
    float normal=(1-t)*values[1]+t*values[2];
    float target=reverse*values[0]+(1-reverse)*(normal>requested ? normal : requested);
    float previous=m->speed;
    float diff=target-previous;
    float accel=0;
    if (fabsf(diff)>=.001f) {
        if (diff>=0) accel=boost ? values[8] : (1-t)*values[6]+t*values[7];
        else accel=cmd->scale>.8f ? -((1-t)*values[9]+t*values[10]) : -999;
    }
    auto speed=previous+bound(accel*at<float>(g_156a480,12),fabsf(diff));
    m->speed=speed>minimum ? speed : minimum;
    auto current=sub_09fbd50(layer);
    if (current && current->sub_09e2b40()==0xdc393874) m->speed=values[3];
    float ratio=previous ? m->speed/previous : 0;
    m->vertical*=ratio<1.2f ? ratio : 1.2f;
    auto local=UnkQ_InvRotate(m->pose().m_rot.m,desired.m);
    float angle=wrap(atan2f(local[0],local[2])*57.29578f);
    m->yaw+=bound(angle*values[11]-m->yaw,elapsed/300.f*400);
}

// @func 0x0066c2a0
void sub_066c2a0(Motion* m)
{
    auto owner=m->owner;
    float weight=sub_0667b10(owner);
    float dt=GetProcessDeltaTime();
    float step=dt*weight;
    auto old=m->facing.m;
    auto distance=step*m->speed;
    V rotation=_mm_setr_ps(0,0,0,1);
    if (m->turn) {
        if (auto layer=m->layer()) rotation=slot<V>(m->turn,0x30,layer);
    }
    float half=dt*m->yaw*.0174532925f*.5f;
    V turn=_mm_setr_ps(0,sinf(half),0,cosf(half));
    V blend=_mm_set1_ps(sub_066b540(m) ? 0 : weight);
    auto q=sub_0cd19b0(at<V>(owner,0x570),turn,blend);
    auto forwardDir=UnkQ_Rotate(UnkQ_Mul(rotation.m,q.m),m->facing.m);
    V dir=normalized(_mm_blend_ps(forwardDir,_mm_setzero_ps(),10),old);
    bool active=sub_066b4f0(m);
    if (m->path) {
        V target=slot<V>(m->path,0x30,&dir);
        if (sub_0669ef0(owner) && !active && m->probes) {
            auto safe=slot<V>(m->probes,0x40,&target);
            target.m=normalized(safe.m,target.m);
        }
        float dot=dot3(target.m,dir.m);
        float rate=90;
        if (sub_0669ef0(owner) && dot<=.75f)
            rate=dot<.5f ? 270 : 270-720*(dot-.5f);
        auto delta=sub_0cd1ad0(dir,target).m;
        auto axis=_mm_blend_ps(delta,_mm_setzero_ps(),8);
        float angle=2*atan2f(magnitude(axis),delta[3]);
        float halfStep=bound(angle,rate*.0174532925f*dt)*.5f;
        auto correction=normalized(axis,_mm_set1_ps(1))*_mm_set1_ps(sinf(halfStep));
        correction[3]=cosf(halfStep);
        dir.m=UnkQ_Rotate(correction,dir.m);
    }
    float phase=0;
    if (active) {
        auto ac=sub_07dcc00((NdGameObject*)m->owner);
        phase=sub_09fbd50(sub_09fad80(ac))->sub_09e2e50();
        if (!sub_0669ef0(owner)) {
            auto facing=forward(m->pose().m_rot.m);
            dir.m=normalized(_mm_blend_ps(facing,_mm_setzero_ps(),10),dir.m);
        }
    }
    auto ground=at<void*>(m->owner,0x6a0);
    Locator desired,out;
    V up=_mm_setr_ps(0,1,0,0);
    desired.m_pos.m=m->pose().m_pos.m+old*_mm_set1_ps(distance)+up.m*_mm_set1_ps(step*m->vertical);
    if (!active) desired.m_rot=sub_0c6e230(dir,up,true);
    else if (sub_0669ef0(owner)) {
        up.m=UnkQ_Rotate(m->pose().m_rot.m,up.m);
        desired.m_rot=sub_0c6e230(dir,up,true);
    } else desired.m_rot=m->pose().m_rot;
    if (active && phase<.6f) out=desired;
    else slot<bool>(ground,0x18,&desired,&out);
    if (dt>1e-5f) m->vertical=bound((out.m_pos.m[1]-m->pose().m_pos.m[1])/dt,5);
    m->facing=dir;
    ((NdGameObject*)m->owner)->sub_07cdd90(out);
}
