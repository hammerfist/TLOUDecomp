// TU 1066, ndlib/anim. Reconstruction by pending5. Names and types inferred unless noted.
#include "unk/nd-tu-statics.h"

// @func 0x009b4c60 sym=_ZL11sub_09b4c60PcmPKcz


// @func 0x009b4d20 sym=_ZL11sub_09b4d20PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09b4c60, sub_09b4d20)
#include <math.h>
#include "unk/anim-layer.h"
#include "unk/script.h"
#include "unk/ndlib-util.h"
#include "unk/startup.h"

using Value=Unk_ScriptValue;
using Node=Unk_AnimSnapshotNode;
using Blend=Unk_AnimSnapshotNodeBlend;
using Snap=Unk_AnimStateSnapshot;
float sub_09dfb20(const Unk_9f99e0_Entry*,uint32_t,float);
float sub_09e7ec0(void*,void*,void*);

static inline Value real1066(float x)
{
    Value r={};
    r.m_float=x;
    return r;
}
static inline float wrap1066(float x)
{
    float angle=fmodf(x,360);
    if (angle<-180) return angle+360;
    if (angle>180) return angle-360;
    return angle;
}

// @func 0x009b4e40
void sub_09b4e40() {} // original ret

// @func 0x009b4e50
Value sub_09b4e50(int,Value* v,const void*) {return real1066(wrap1066(v[0].m_float));}

// @func 0x009b4ea0
Value sub_09b4ea0(int,Value* v,const void*) {return real1066(v[0].m_float*v[1].m_float);}

// @func 0x009b4eb0
Value sub_09b4eb0(int,Value* v,const void*)
{
    float a=v[0].m_float;
    float range=v[1].m_float-a;
    float t=(v[4].m_float-a)/range;
    if (!(t>0)) t=0;
    if (!(t<1)) t=1;
    return real1066((1-t)*v[2].m_float+t*v[3].m_float);
}

// @func 0x009b4f00
Value sub_09b4f00(int,Value* v,const void*) {return real1066(sub_09dbeb0(uint8_t(v[1].m_u32),v[0].m_float));}
struct Unk_Key1066 {
    uint32_t name,skel,clip;
    Snap* snapshot;
    Unk_9f99e0_Entry* lookup() const { return sub_09d7100(skel,clip,name,true); }
};
struct Unk_AnkleQuery {
    float begin,end,step;
    bool enabled,mirror;
    uint8_t pad[2];
    bool field10;
    uint8_t pad11;
    uint16_t limit;
    uint8_t pad14[12];
    Unk_Vec4 offset,field30,field40;
    Unk_Mat44 transform;
    struct Joint {
        bool valid,extra;
        uint8_t pad[2];
        uint32_t id;
        Unk_Vec4 pos,vel;
    } joints[16];
};
static_assert(offsetof(Unk_AnkleQuery,joints)==0x90,"query layout");

// @func 0x009b4f20
Value sub_09b4f20(int argc,Value* v,const void*)
{
    if (argc<3) return {};
    auto* anchors=(const Unk_Vec4*)v[0].m_ptr;
    auto* key=(Unk_Key1066*)v[1].m_ptr;
    float fallback=argc>=4 ? v[3].m_float : 0;
    if (!anchors || !key) return real1066(fallback);
    auto* anim=key->lookup();
    if (!anim) return real1066(fallback);
    Unk_AnkleQuery query={};
    query.end=1;
    query.enabled=query.field10=true;
    query.limit=300;
    query.offset=anchors[4];
    query.field40=_mm_set_ps(1,0,0,0);
    auto* s=key->snapshot;
    if (s && (((uint8_t*)s)[0x6c]&2)) query.transform=s->sub_09d00e0();
    else {
        for (int i=0;i<4;++i) {
            query.transform.row[i]=_mm_setzero_ps();
            ((float*)&query.transform.row[i])[i]=1;
        }
    }
    bool flip=((uint8_t*)s)[0x9c]&1;
    for (int i=0;i<2;++i) {
        auto& j=query.joints[i];
        j.valid=true;
        j.extra=v[2].m_i32!=0;
        j.id=(flip!=bool(i)) ? 0x2195b1f1 : 0x14643f16;
        j.pos=anchors[i];
        j.vel=anchors[i+2];
    }
    if (anim->field_28->field_28>60) query.step=2;
    float phase=sub_09e7ec0(anim,&query,nullptr);
    if (phase<0) phase=fallback;
    return real1066(!(phase<=1) ? 1 : (phase>=0 ? phase : 0));
}

// @func 0x009b53b0
Value sub_09b53b0(int argc,Value* v,const void*)
{
    if (argc!=2 || !v[0].m_ptr) return {};
    auto* key=(Unk_Key1066*)v[0].m_ptr;
    auto* anim=key->lookup();
    float phase=((uint8_t*)&g_1524a70)[0xd8] ? 0 : v[1].m_float;
    return real1066(sub_09d88f0(anim,key->name,phase));
}
// Vtable 0x14ea820. Evaluate a scalar over the snapshot's blend tree.
struct Unk_14ea820 {
    virtual ~Unk_14ea820();
    virtual float vf_10();
    virtual bool vf_18(Node*,float*);
    virtual float vf_20(const float*,const float*,Blend*,bool);
    int visits;
    float phase;
    uint32_t skeleton;
    void* arg;
};

// @func 0x009b5480 sym=_ZN11Unk_14ea820D2Ev


// @func 0x009b5680 sym=_ZN11Unk_14ea820D0Ev
Unk_14ea820::~Unk_14ea820() {}

// @func 0x009b5690
float Unk_14ea820::vf_10() {return 0;}

// @func 0x009b56a0
bool Unk_14ea820::vf_18(Node* node,float* out)
{
    *out=0;
    auto* leaf=(Unk_9d96f0_Node*)sub_09d96f0(node);
    if (leaf && leaf->m_pAnim) *out=sub_09dfb20(leaf->m_pAnim,skeleton,phase);
    return true;
}

// @func 0x009b56f0
float Unk_14ea820::vf_20(const float* a,const float* b,Blend* node,bool mirror)
{
    if (node->m_flags&4) return *a;
    float t=node->m_blend;
    if (node->m_pBlendLambda) {
        Value args[3];
        args[0].m_ptr=arg;
        args[1]=Value{};       // cleared, then its low word stored [V 0x9b5721]
        args[1].m_u32=0;
        args[2].m_u64=mirror;
        t=Unk_ScriptEvalChecked(node->m_pBlendLambda,0xcdfc7f1b,3,args).m_float;
    }
    return (1-t)* *a+t* *b;
}

// @func 0x009b57f0
float sub_09b57f0(Unk_14ea820* visitor,Snap* snap,uint32_t index)
{
    auto* node=snap->GetNodeByIndex(index);
    ++visitor->visits;
    if (auto* blend=sub_09c9b40(node)) {
        float a=sub_09b57f0(visitor,snap,blend->m_childA);
        if (blend->m_flags&4) return a;
        float b=sub_09b57f0(visitor,snap,blend->m_childB);
        return visitor->vf_20(&a,&b,blend,((uint8_t*)snap)[0x9c]&1);
    }
    float result;
    return visitor->vf_18(node,&result) ? result : visitor->vf_10();
}

// @func 0x009b5410
Value sub_09b5410(int argc,Value* v,const void*)
{
    if (argc<3 || !v[0].m_ptr || !v[1].m_ptr) return {};
    auto* key=(Unk_Key1066*)v[0].m_ptr;
    Unk_14ea820 visitor;
    visitor.visits=0;
    visitor.phase=v[2].m_float;
    visitor.arg=v[1].m_ptr;
    visitor.skeleton=(*(uint32_t**)visitor.arg)[5];
    return real1066(sub_09b57f0(&visitor,key->snapshot,key->snapshot->m_rootIndex));
}

// @func 0x009b5490
Value sub_09b5490(int argc,Value* v,const void*)
{
    if (argc<4 || !v[0].m_ptr) return {};
    auto* key=(Unk_Key1066*)v[0].m_ptr;
    float f=v[3].m_float;
    return real1066(ComputePhaseToTravelDistance(key->lookup(),argc>=6 && v[5].m_i32,v[1].m_float,
                     f*v[2].m_float,f*(argc>=5 ? v[4].m_float : 0),f));
}

// @func 0x009b5540
Value sub_09b5540(int argc,Value* v,const void*)
{
    if (argc!=3) return {};
    float x=v[0].m_float>v[1].m_float ? v[0].m_float : v[1].m_float;
    return real1066(x<v[2].m_float ? x : v[2].m_float);
}

// @func 0x009b5560
Value sub_09b5560(int argc,Value* v,const void*)
{
    Value r={};
    if (argc==3) r.m_i64=v[0].m_i32<=v[1].m_i32 ? v[0].m_i32 : v[1].m_i32;
    return r;
}

// @func 0x009b5590
Value sub_09b5590(int argc,Value* v,const void*)
{
    return real1066(argc==2 ? wrap1066(wrap1066(v[0].m_float)-wrap1066(v[1].m_float)) : 0);
}

static Unk_ScriptNativeRecord g_1715d70[11];

// @func 0x009b58c0
void sub_09b58c0()
{
    Unk_ScriptNativeFn fn;
    fn=sub_09b4e50; sub_0bc3b70(g_1715d70+0,&fn,StringToStringId("angle-mod",true));
    fn=sub_09b4ea0; sub_0bc3b70(g_1715d70+1,&fn,StringToStringId("from-ups",true));
    fn=sub_09b4eb0; sub_0bc3b70(g_1715d70+2,&fn,StringToStringId("lerp-scale",true));
    fn=sub_09b4f00; sub_0bc3b70(g_1715d70+3,&fn,StringToStringId("make-curve",true));
    fn=sub_09b4f20; sub_0bc3b70(g_1715d70+4,&fn,StringToStringId("calc-ankle-match-phase",true));
    fn=sub_09b53b0; sub_0bc3b70(g_1715d70+5,&fn,StringToStringId("start-for-streaming-anim",true));
    fn=sub_09b5410; sub_0bc3b70(g_1715d70+6,&fn,StringToStringId("get-state-align-speed-from-tree",true));
    fn=sub_09b5490; sub_0bc3b70(g_1715d70+7,&fn,StringToStringId("calc-new-phase-from-speed",true));
    fn=sub_09b5540; sub_0bc3b70(g_1715d70+8,&fn,StringToStringId("minmax",true));
    fn=sub_09b5560; sub_0bc3b70(g_1715d70+9,&fn,StringToStringId("min-int32",true));
    fn=sub_09b5590; sub_0bc3b70(g_1715d70+10,&fn,StringToStringId("angle-diff",true));
}
static struct Unk_Init1066 { Unk_Init1066() {sub_09b58c0();} } s_init1066;
