// TU 367, DynamicTap [type and state registration at 0x2eeba0].
// Layout and virtual names inferred from the constructor and both vtables.
// No source filename recovered. Reconstruction by gp2.
#include "unk/game-interactable.h"
#include "unk/interaction-math.h"
#include "unk/nav.h"
#include "unk/ndphys.h"
#include "unk/feature.h"
#include "unk/level.h"
using namespace Unk_Interaction;

void* operator new(size_t size);
void operator delete(void* p) noexcept;
inline void* operator new(size_t,void* p) noexcept { return p; }
bool sub_0891170(TraversalActionPack* pack);

Unk_TypeRecord g_158bd60;
Unk_StateRecord g_158bdf0;
class DynamicTap : public NdLocatableObject
{
public:
    class Active : public Unk_ProcessStateObj {
    public:
        ~Active() override;
        void Enter() override;
        void Update() override;
        static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord*,void*);
    };

    struct alignas(16) Job {
        U8 bytes[0xd0];
        Job() { sub_0936f00((Unk_CastJob*)bytes); }
        ~Job() { sub_0927c10((Unk_CastJob*)bytes); }
    } job;
    struct OwnerHandle : Unk_ProcessHandle {
        OwnerHandle() { m_pRec=nullptr; m_id=0; }
    } owner;
    bool enabled, busy;
    U8 pad222[2];
    float range,offset,scale;
    Unk_FeatureEdgeRef edge;
    U8 tail[0x18];

    DynamicTap():edge(nullptr,nullptr) {}
    ~DynamicTap() override;
    void vf_10(I64,uintptr_t,uintptr_t) override;
    void vf_58() override;
    I32 vf_60(Unk_ProcessSpawnInfo*) override;
    void vf_158() override;
    virtual void vf_1d0();
    TraversalActionPack* sub_02ec630();
    TraversalActionPack* sub_02ec8e0();
    bool sub_02ec750(Unk_Vec4*,Unk_Vec4*);
    Unk_Vec4 sub_02ec9b0(const Unk_Vec4&);
    Unk_Vec4 sub_02ecbc0(const Unk_Vec4&);
    U32 sub_02ed280();
    void sub_02ed310();
};
static_assert(sizeof(DynamicTap)==0x260,"DynamicTap");

// @func 0x002ec1a0
static void* DynamicTap_Factory(void*,void* storage)
{
    if (!storage) storage=operator new(sizeof(DynamicTap));
    return new(storage) DynamicTap;
}

// @func 0x002ec280
DynamicTap* sub_02ec280(Process* p)
{
    return p && Unk_TypeRecordIsA(p->field_38,&g_158bd60) ? (DynamicTap*)p : nullptr;
}

// @func 0x002ec2c0
const DynamicTap* sub_02ec2c0(const Process* p)
{
    return p && Unk_TypeRecordIsA(p->field_38,&g_158bd60) ? (const DynamicTap*)p : nullptr;
}

namespace {
TraversalActionPack* selectTap(TraversalActionPack* first)
{
    auto* other=slot<TraversalActionPack*>(first,0x40);
    if (!other) return first;
    V delta=at<V>(first,0x150)-at<V>(first,0x160);
    Locator frame=at<BoundFrame>(first,0x20).GetLocatorWs();
    return y(rotate(frame.m_rot.m,delta))>0 ? first : other;
}

TraversalActionPack* primary(DynamicTap* obj)
{
    return at<TraversalActionPack*>(slot<void*>(obj,0x138),0x70);
}

Unk_FeatureEdgeRef* topEdge(TraversalActionPack* tap)
{
    auto& e=at<Unk_FeatureEdgeRef>(tap,0x240);
    return e.sub_06ecd90(up(),splat(.707f)) ? &e : nullptr;
}
}

// @func 0x002ec300
I32 DynamicTap::vf_60(Unk_ProcessSpawnInfo* info)
{
    I32 result=NdLocatableObject::vf_60(info);
    if (result>0) return result;
    sub_0a802f0(this,info->GetNameId(at<U32>(this,0xa8)));
    auto* spawner=slot<void*>(this,0x138);
    if (!spawner) return 0xcf10002;
    auto* tap=sub_02ec630();
    if (!tap) {
        sub_0a7f2f0(this,"No action pack, or AP is of wrong type.");
        return 0xcf10002;
    }
    if (!sub_0891170(tap) || !topEdge(tap) || !topEdge(tap)->m_pSrcEdge) {
        sub_0a7f2f0(this,"Boost couldn't associate with an edge.");
        return 0xcf10002;
    }
    auto* e=topEdge(tap);
    new(&edge) Unk_FeatureEdgeRef(e->m_handle.ToBody(),e->m_pSrcEdge);
    at<U32>(edge.m_pSrcEdge,0x30)|=0x200;
    at<U8>(edge.m_pSrcEdge,0x3d)|=2;
    auto lookup=[&](U32 key){return sub_079ea80(at<Unk_EntityDbTable*>(spawner,0x68),key);};
    auto number=[&](U32 key,float def){
        auto* v=lookup(key);
        return v ? sub_079ebe0(v,&def) : def;
    };
    bool def=false;
    auto* flag=lookup(0x72e44afb);
    enabled=flag && sub_079eb50(flag,&def);
    range=number(0xf06c27fb,3);
    offset=number(0x063a32b2,.4f);
    scale=number(0xd8dd5bad,1.2f);
    busy=false;
    return 0;
}

// @func 0x002ec630
TraversalActionPack* DynamicTap::sub_02ec630()
{
    auto* tap=primary(this);
    return tap ? selectTap(tap) : nullptr;
}

// @func 0x002ec710
void DynamicTap::vf_10(I64 delta,uintptr_t lo,uintptr_t hi)
{
    Process::vf_10(delta,lo,hi);
}

// @func 0x002ec720
void DynamicTap::vf_158()
{
    Process::vf_158();
    if (edge.m_pSrcEdge) {
        at<U8>(edge.m_pSrcEdge,0x31)&=~2;
        at<U8>(edge.m_pSrcEdge,0x3d)&=~2;
    }
}

// @func 0x002ec750
bool DynamicTap::sub_02ec750(Unk_Vec4* a,Unk_Vec4* b)
{
    auto* tap=sub_02ec8e0();
    auto* e=tap ? topEdge(tap) : nullptr;
    if (!e || !e->m_pSrcEdge) return false;
    auto* v=(const float*)e->m_pSrcEdge;
    *a=_mm_setr_ps(v[0],v[1],v[2],v[1]);
    *b=_mm_setr_ps(v[3],v[4],v[5],v[4]);
    return true;
}

// @func 0x002ec8e0
TraversalActionPack* DynamicTap::sub_02ec8e0()
{
    return selectTap(primary(this));
}

namespace {
V projectAtTap(V a,V b,V anchor,V pos)
{
    V delta=b-a;
    V inv=UnkV_RecipNR(_mm_max_ps(UnkV_Dot3(delta,delta),splat(1.17549435e-38f)));
    auto closest=[&](V v){
        V t=UnkV_Dot3(delta,v-a)*inv;
        return a+delta*_mm_max_ps(_mm_min_ps(t,splat(1)),zero());
    };
    return closest(pos)+_mm_blend_ps(anchor-closest(anchor),zero(),10);
}
}

// @func 0x002ec9b0
Unk_Vec4 DynamicTap::sub_02ec9b0(const Unk_Vec4& pos)
{
    auto* tap=sub_02ec8e0();
    Unk_Vec4 a,b,c,d;
    tap->GetEdgeVerts(&a,&b,&c,&d,offset);
    auto loc=at<BoundFrame>(tap,0x1d0).GetLocatorWs();
    return projectAtTap(a.m,b.m,loc.m_pos.m,pos.m);
}

// @func 0x002ecbc0
Unk_Vec4 DynamicTap::sub_02ecbc0(const Unk_Vec4& pos)
{
    auto* tap=sub_02ec8e0();
    auto* other=slot<TraversalActionPack*>(tap,0x40);
    Unk_Vec4 a,b,c,d;
    tap->GetEdgeVerts(&a,&b,&c,&d,offset);
    auto loc=at<BoundFrame>(other,0x1d0).GetLocatorWs();
    return projectAtTap(c.m,d.m,loc.m_pos.m,pos.m);
}

// @func 0x002ed280
U32 DynamicTap::sub_02ed280()
{
    auto* p=resolve(&owner,0);
    return p ? at<U32>(p,0xa8) : 0;
}

// @func 0x002ee940
void DynamicTap::vf_1d0() {} // bare ret at vtable +0x1d0

// @func 0x002ee950
Unk_ProcessStateObj* DynamicTap::Active::StateFactory(const Unk_StateRecord* record,void*)
{
    auto* state=new Active;
    state->m_pRecord=record;
    return state;
}

// @func 0x002ee980
void DynamicTap::vf_58()
{
    sub_0a802a0(this,&g_158bdf0);
}

// @func 0x002ee9d0 sym=_ZN10DynamicTapD0Ev
// @func 0x002ee990 sym=_ZN10DynamicTapD1Ev
DynamicTap::~DynamicTap() {}

// @func 0x002eea20 sym=_ZN10DynamicTap6ActiveD0Ev
// @func 0x002eea10 sym=_ZN10DynamicTap6ActiveD1Ev
DynamicTap::Active::~Active() {}

// @func 0x002eea40
void DynamicTap::Active::Enter()
{
    auto* tap=((DynamicTap*)m_pOwner)->sub_02ec630();
    slot<void>(tap,0xc8,false);
    auto* other=slot<TraversalActionPack*>(tap,0x40);
    if (other && at<U32>(other,8)==0xac710201) slot<void>(other,0xc8,false);
}

// @func 0x002eeb60
void DynamicTap::Active::Update()
{
    auto* self=(DynamicTap*)m_pOwner;
    if (self->enabled && !self->busy) self->sub_02ed310();
    self->vf_1d0();
}

// @func 0x002eeba0 sym=_GLOBAL__sub_I_tu_0367.cpp
static struct Unk_Init367 {
    Unk_Init367() {
        static const char name[]="DynamicTap";
        auto id=StringToStringId(name,true);
        sub_0beb8e0(&g_158bd60,(void*)name,id,DynamicTap_Factory,0x10000,StringToStringId("NdLocatableObject",true));
        __cxa_atexit((void (*)(void*))sub_0bebaa0,&g_158bd60,g_1520448);
        sub_001b9a0(&g_158bdf0,name,"Active",DynamicTap::Active::StateFactory,StringToStringId("Active",true),6);
    }
} s_init367;

#include "unk/state-script.h"
#include "unk/ndlib-util.h"

namespace {
Unk_BoxedValue boxTap(V& v,U32 kind)
{
    Unk_BoxedValue arg={};
    at<U32>(&arg,12)=kind;
    sub_0becb40(&at<void*>(&arg),&v);
    return arg;
}

Unk_BoxedValue tapMsg(Process* target,U32 msg,Unk_BoxedValue a={},Unk_BoxedValue b={},Unk_BoxedValue c={})
{
    Unk_BoxedValue ret={},nil={};
    sub_0a71ca0(&ret,nullptr,0,msg,target->m_pHandle,target->field_8c,&a,&b,&c,&nil);
    return ret;
}
}

// @func 0x002ecde0
void sub_02ecde0(DynamicTap* obj,PushObject* owner,Locator* a,Locator* b,float height)
{
    auto* tap=obj->sub_02ec8e0();
    auto frame=tap->sub_0891390();
    V pos=frame.GetLocatorWs().m_pos.m-_mm_setr_ps(0,1,0,1)*splat(fabsf(height));
    auto& from=at<BoundFrame>(tap,0x20);
    V p=owner ? obj->sub_02ec9b0(world(owner).m_pos).m : from.GetLocatorWs().m_pos.m;
    *a=Locator(_mm_blend_ps(p,pos,2),from.GetLocatorWs().m_rot.m);
    auto& to=at<BoundFrame>(slot<void*>(tap,0x40),0x20);
    p=owner ? obj->sub_02ecbc0(world(owner).m_pos).m : to.GetLocatorWs().m_pos.m;
    p=_mm_blend_ps(p,frame.GetLocatorWs().m_pos.m,2);
    *b=Locator(p,to.GetLocatorWs().m_rot.m);
}

// @func 0x002ee020
bool sub_02ee020(DynamicTap* obj,PushObject* owner,TraversalActionPack* tap,
                 const Locator* a,const Locator* b,float height)
{
    if (owner) {
        V dir=axisZ(at<BoundFrame>(tap,0x1d0).GetLocatorWs().m_rot.m);
        auto answer=tapMsg(owner,0x5b20ef2d,boxTap(dir,11));
        if (at<U32>(&answer,12) && !sub_0becf20((BoxedValue*)&answer,false)) return false;
    }
    auto* other=slot<TraversalActionPack*>(tap,0x40);
    auto level=[](Process* p){return at<Level*>(slot<void*>(p,0x138),0x58);};
    auto* local=level(owner ? (Process*)owner : (Process*)obj);
    if (!local) return false;
    auto params=[](TraversalActionPack* ap,Level* level,U32 id) {
        Unk_ApRegisterParams q;
        q.pLevel=level;
        q.m_bindSpawnerId=id;
        q.field_0c=q.field_0d=1;
        q.m_radius=.25f+.05f;
        q.m_yThreshold=1;
        q.m_offset=at<V>(ap,0x10);
        q.field_30=at<V>(ap,0x150);
        return q;
    };
    BoundFrame from(*a,at<Unk_Binding>(tap,0x20));
    Unk_NavPoly* poly=nullptr;
    auto q=params(tap,local,obj->sub_02ed280());
    if (!sub_08935a0(q,&from,&poly)) return false;
    auto install=[](TraversalActionPack* ap,const Locator& loc,V offset,Unk_ApRegisterParams& q) {
        if (sub_0877980(ap)) ap->vf_50();
        ap->sub_08918a0(loc,offset);
        q.m_radius=.25f;
        return ap->TryRegisterSelf(q);
    };
    bool ok;
    if (other) {
        auto* handle=&at<NavPolyHandle>(other,0x90);
        U32 id=0;
        if (sub_08991d0(handle)) {
            auto h=at<Unk_NavMeshHandle>(sub_08991d0(handle),0x58);
            id=at<U32>(sub_08990d0(&h),0x34);
        }
        auto back=params(other,level(obj),id);
        BoundFrame to(*b,Unk_Binding());
        Unk_NavPoly* target=nullptr;
        if (!sub_08935a0(back,&to,&target)) return false;
        ok=install(tap,*a,splat(height),q);
        ok&=install(other,*b,splat(height),back);
    } else ok=install(tap,*a,splat(height),q);
    if (!ok || !owner) return false;
    if (at<U8>(tap,0xb4)&1) slot<void>(tap,0xc8,true);
    if (other && (at<U8>(other,0xb4)&1)) slot<void>(other,0xc8,true);
    auto clear=[](TraversalActionPack* ap) {
        if (topEdge(ap)) {
            auto* edge=topEdge(ap)->m_pSrcEdge;
            at<U32>(edge,0x30)&=~0x200;
            at<U8>(edge,0x3d)&=~2;
        }
    };
    clear(tap);
    if (other) clear(other);
    at<U8>(tap,0x1a5)&=0x7f;
    if (other) at<U8>(other,0x1a5)&=0x7f;
    tapMsg(owner,0x1efe8dfa);
    return true;
}

// @func 0x002ed310 sym=_ZN10DynamicTap11sub_02ed310Ev
void DynamicTap::sub_02ed310()
{
    auto* cast=(Unk_CastJob*)&job;
    bool pending=sub_0937210(cast);
    if (pending) ((ICollCastJob*)cast)->sub_0927f80();
    auto* tap=sub_02ec630();
    if (!tap) {
        sub_0937230(cast);
        return;
    }
    Unk_Vec4 a,b,c,d;
    bool found=tap->GetEdgeVerts(&a,&b,&c,&d,0);
    BoundFrame frame=at<BoundFrame>(tap,0x1d0);
    V rot=frame.GetLocatorWs().m_rot.m;
    V pos=frame.GetLocatorWs().m_pos.m;
    V dest=tap->sub_0891c20().m;
    at<BoundFrame>(tap,0x20).GetLocatorWs();
    tap->sub_0891040();
    float height=y(dest-pos);
    V drop=splat(-height)*up();
    a=c.m+drop;
    b=d.m+drop;
    if (pending) {
        U32 n=at<U32>(cast,0x50);
        auto hit=[&](U32 i)->Process* {
            if (!sub_09377f0(cast,i) || !sub_0937810(cast,i,0)) return nullptr;
            auto h=sub_0937b40(cast,i,0);
            return resolve(&h,0);
        };
        PushObject* obj=nullptr;
        for (U32 i=0;i<n;++i) {
            auto* p=hit(i);
            if (p && i<n-1) obj=sub_02da010(p);
        }
        if (obj && hit(n-1)==obj) {
            V point=sub_0937a60(cast,n-1,0).m;
            point+=sub_0937c30(cast,n-1,0).m;
            height=y(tap->sub_0891c20().m-point);
        }
        sub_0937230(cast);
        if (obj && !busy && height>0 && height<range) {
            Locator start(zero(),identity()),end(zero(),identity());
            sub_02ecde0(this,obj,&start,&end,height);
            V anchor=start.m_pos.m,dir=axisZ(start.m_rot.m);
            busy=sub_02ee020(this,obj,tap,&start,&end,height);
            Unk_BoxedValue id={},nil={};
            at<U32>(&id)=at<U32>(this,0xa8);
            at<U32>(&id,12)=3;
            if (busy) {
                sub_0777390(&g_1642b90,0xf4f963a2,&id,&nil,&nil,&nil);
                tapMsg(obj,0xd4ae2339);
                tapMsg(obj,0x6d2e2b30);
            } else tapMsg(obj,0xa0b77669,boxTap(anchor,10),boxTap(dir,11),id);
        }
        owner.m_pRec=obj ? obj->m_pHandle : nullptr;
        owner.m_id=obj ? obj->field_8c : 0;
    }
    if (!found) return;
    V delta=b.m-a.m;
    V sq=UnkV_Dot3(delta,delta);
    V inv=UnkV_RsqrtNR(sq);
    float len=x(sq)>=1.17549435e-38f ? x(sq*inv) : 0;
    int count=(int)x(_mm_ceil_ps(splat(len*scale)));
    if (count<1) return;
    sub_0936fc0(cast,count+1,1,0,6,nullptr,0);
    V back=(zero()-axisZ(rot))*splat(4.5f)*splat(.35f);
    V dir=x(sq)>1e-30f ? delta*inv : zero();
    V step=count>1 ? UnkV_RecipNR(splat(float(count-1)))*splat(len) : zero();
    auto probe=[&](int i,V pos) {
        Unk_Vec4 from=pos-drop,to=pos;
        sub_0937240(cast,i,&from,&to);
        sub_09372b0(cast,i,.35f);
        Unk_ProcessHandle ignore={};
        sub_09373f0(cast,i,0x100018,0,&ignore);
    };
    V dist=zero();
    for (int i=0;i<count;++i,dist=dist+step) probe(i,a.m+dist*dir+back);
    V last=back+a.m;
    if (auto* p=resolve(&owner,0)) last=_mm_blend_ps(world(p).m_pos.m,last,2);
    probe(count,last);
    sub_09370e0(cast,"",0,"",0);
}
