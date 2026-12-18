// t1ps4/src/game/interactable/carry-object-ladder-plank-utils.cpp (TU 358)
// Reconstructed by gp2. Field roles inferred from carry-object.cpp and placement probes.
#include "unk/game-interactable.h"
#include "unk/game-ai.h"
#include "unk/game-net.h"
#include "unk/game-player.h"
#include "unk/anim-layer.h"
#include "unk/nav.h"
#include "unk/ndphys.h"
#include "unk/level.h"
#include "unk/spline.h"
#include "unk/interaction-math.h"

using namespace Unk_Interaction;

const U8* sub_04b19a0(U32);
void sub_02ce960(CarryObject*);
void sub_02cf020(CarryObject*);
bool sub_02cfac0(CarryObject*,Process*,Unk_ProcessHandleRec*,U32);

namespace {
inline Locator blank() { return Locator(zero(),identity()); }
inline float distance2(V a,V b) { return dot(a-b,a-b); }
inline float nearest(Unk_CatmullRom* spline,Unk_Vec4& pos)
{
    float splineParam=sub_0787b80(spline,&pos,-1,nullptr);
    auto p=sub_0786e20(spline,splineParam);
    return distance2(sub_0786340(spline,p.m_segment,p.m_t).m,pos.m);
}
inline Locator extreme(CarryObject* o,bool high)
{
    Locator best=blank();
    float limit=high ? -__FLT_MAX__ : __FLT_MAX__;
    for (U32 i=0;i<o->m_numGrabJoints;++i) {
        Locator joint=o->sub_02c23a0(o->m_grabJoints[i]);
        float height=y(joint.m_pos.m);
        if (high ? height>limit : height<limit) {
            limit=height;
            best=joint;
        }
    }
    return best;
}
}

// @func 0x002cd3b0
bool CarryObject::sub_02cd3b0(Unk_ActionPack** a,Unk_ActionPack** b)
{
    auto* spawner=slot<void*>(this,0x138);
    if (!spawner) return false;
    *a=at<Unk_ActionPack*>(spawner,0x70);
    if (*a) *b=slot<Unk_ActionPack*>(*a,0x40);
    return *a && *b;
}

// @func 0x002cd400
bool sub_02cd400(CarryObject* o,Unk_ActionPack** a,Unk_ActionPack** b)
{
    return !(at<U8>(o,0x522)&2) && o->sub_02cd3b0(a,b);
}

// @func 0x002cd470
Unk_Vec4 sub_02cd470(Process* p)
{
    auto* o=(CarryObject*)p;
    if (at<U8>(o,0x522)&2) return _mm_setr_ps(0,0,5.5f,0);
    Unk_ActionPack *a,*b;
    return o->sub_02cd3b0(&a,&b) ? at<V>(a,0x150) : zero();
}

// @func 0x002cd4e0
void CarryObject::sub_02cd4e0()
{
    Unk_ActionPack *a,*b;
    if (sub_02cd3b0(&a,&b)) {
        if (sub_0877980(a)) slot<void>(a,0x50);
        if (sub_0877980(b)) slot<void>(b,0x50);
        at<U8>(this,0x521)&=~1;
    }
}

// @func 0x002cd560
void CarryObject::sub_02cd560()
{
    if (!(at<U8>(this,0x522)&2)) sub_02cd4e0();
}

// @func 0x002cd5f0
bool sub_02cd5f0(CarryObject* o,Process* who,Unk_Vec4* from,Unk_Vec4* to)
{
    if (!(o->vf_3e0() || o->vf_3e8())) return false;
    Process* p=sub_049c990(who);
    Locator start=world(p), a=blank(), b=blank();
    U32 first=0,second=0;
    U64 s[4]={};
    if (!slot<bool>(ptr(p,0x11a0),0x1b8,o,p,1,&first,&second,s+3,s+2,s+1,s,&a,&b)) return false;
    V offset=up()*splat(1.5f);
    *from=offset+start.m_pos.m;
    *to=offset+b.m_pos.m;
    return true;
}

// @func 0x002cd740
I32 CarryObject::sub_02cd740()
{
    static const float steep=cosf(0.436332313f);
    // Q14: Dot3P reproduces the original's add operand order.
    float tilt=fabsf(x(UnkV_Dot3P(axisY(at<V>(this,0x120)),up())));
    if (tilt>steep) return 2;
    static const float shallow=cosf(1.13446403f);
    return shallow>tilt;
}

// @func 0x002ce080
float CarryObject::sub_02ce080()
{
    if (!(at<U8>(this,0x520)&0x80) && vf_3e8()) return 5;
    auto* cache=(Unk_AnimDataSub28*)sub_09f88d0(sub_07dcc00((NdGameObject*)this));
    auto* root=sub_09f6a80(cache,0u);
    U32 count=m_numGrabJoints>16 ? 16 : m_numGrabJoints;
    float height=0;
    if (count) {
        V origin=root[0].m, axis=axisY(root[1].m);
        for (U32 i=0;i<count;++i) {
            // Q14: Dot3P reproduces the original's add operand order.
            float h=x(UnkV_Dot3P(sub_02c23a0(m_grabJoints[i]).m_pos.m-origin,axis));
            if (h>height) height=h;
        }
    }
    return height;
}

// @func 0x002ce1f0
void sub_02ce1f0(CarryObject* o,Unk_Vec4* a,Unk_Vec4* b)
{
    Locator first=o->sub_02c23a0(0x19cff361);
    Locator second=o->sub_02c23a0(0x2f9103e8);
    *a=first.m_pos;
    *b=second.m_pos;
}

// @func 0x002ce250
bool CarryObject::sub_02ce250(I32 kind,float dy)
{
    if (!vf_3e0() && !vf_3e8()) return dy>-.5f && dy<1.5f;
    I32 pose=sub_02cd740();
    if (pose==2) return dy>-.7f && dy<2.6f;
    return dy>-.7f && pose==1 && dy<(kind==1 ? 4.f : 1.7f);
}

// @func 0x002ce850
bool sub_02ce850(Process* p,Locator* loc)
{
    auto* o=(CarryObject*)p;
    if (!o->field_d40) return false;
    *loc=o->sub_02c23a0(o->field_d40);
    return true;
}

// @func 0x002ce8a0
bool sub_02ce8a0(Process* p,Locator* loc)
{
    auto* o=(CarryObject*)p;
    if (!o->field_d44) return false;
    *loc=o->sub_02c23a0(o->field_d44);
    return true;
}

// @func 0x002ce8f0
void CarryObject::sub_02ce8f0()
{
    auto* body=(RigidBody*)((U8*)this+0x3e0);
    sub_0908d70(body,2);
    sub_0909670(body,3);
    if (vf_3e0()) sub_02ce960(this);
    if (vf_3e8()) sub_02cf020(this);
}

// @func 0x002cf960
Locator CarryObject::sub_02cf960() { return extreme(this,true); }

// @func 0x002cfa10
Locator CarryObject::sub_02cfa10() { return extreme(this,false); }

// @func 0x002d0200
bool CarryObject::sub_02d0200(Process* player)
{
    if (!(at<U8>(this,0x521)&1)) return false;
    I32 pose=sub_02cd740();
    if (!(vf_3e8() && pose==1) && !(vf_3e0() && pose==2)) return false;
    Unk_NpcManagerAccess2 access;
    U32 count=at<U32>(access.m_pMgr);
    for (U32 i=0;i<count;++i) {
        auto h=sub_00d1380(access.m_pMgr,i);
        auto* p=valid(&h,0);
        if (!p) continue;
        sub_0a73a90(at<ProcessSnapshot*>(p,0x80));
        U32 bit=at<U32>(sub_00c6a30(),0x14);
        auto* snap=ptr(p,0x80);
        if (!(at<U64>(ptr(snap,8),32+8*(bit>>6)) & (1ull<<(bit&63)))) snap=nullptr;
        if (!(at<U8>(snap,0x129)&2) && at<U8>(snap,0x7ce) &&
            sub_02cfac0(this,player,h.m_pRec,h.m_id)) return true;
    }
    return false;
}

// @func 0x002d0500
bool CarryObject::sub_02d0500(Process* player,I32 kind,U32 a)
{
    if (kind!=2 || a!=2) return false;
    auto pos=world(player).m_pos;
    Unk_CatmullRom* splines[32];
    U32 n=sub_07827b0(&g_1643670,pos,splines,32,0x8870dc26,0,3);
    for (U32 i=0;i<n;++i) {
        float d=nearest(splines[i],pos);
        float threshold=at<float>(g_15f5110,0x2ac);
        if (threshold*threshold>d) return true;
    }
    return false;
}

// @func 0x002d0640
bool CarryObject::sub_02d0640(Process* player,I32 kind,U32 a,const Unk_Vec4* pos)
{
    if (kind!=2 || a!=1) return false;
    V low=sub_02c23a0(field_d40).m_pos.m, high=sub_02c23a0(field_d44).m_pos.m;
    if (y(high)<y(low)) { V v=low; low=high; high=v; }
    V dir=unit(high-low);
    if (acosf(dot(dir,up()))*57.29578f>5 && dot(unit(flat(dir)),unit(pos->m-low))>.5f) return true;
    return dot(unit(flat(low-world(player).m_pos.m)),dir)<0;
}

// @func 0x002d0950
bool CarryObject::sub_02d0950(Process* player,const Locator* loc)
{
    void* spawner=slot<void*>(this,0x138);
    if (!spawner) return false;
    auto* level=at<Level*>(spawner,0x58);
    Unk_FindNavMeshParams q={};
    q.m_pos=loc->m_pos;
    q.m_radius=q.m_yThreshold=.5f;
    sub_089a6e0(g_1520860,&q);
    if (q.m_pMesh && q.m_pPoly)
        level=sub_079f680(g_1524a70.field_48,at<U32>(q.m_pMesh,0x30));
    if (!level) return false;
    Unk_FindNavMeshParams local={};
    local.m_pos=loc->m_pos;
    local.m_yThreshold=1;
    sub_0799390(level,&local);
    if (!local.m_pMesh || !local.m_pPoly) return false;
    Unk_Vec4 pos=world(player).m_pos;
    Unk_CatmullRom* splines[32];
    U32 n=sub_07827b0(&g_1643670,pos,splines,32,0xa9dc1a56,0,2);
    float threshold=distance2(loc->m_pos.m,pos.m);
    for (U32 i=0;i<n;++i)
        if (threshold>nearest(splines[i],pos)) return false;
    return true;
}

// @func 0x002d0bd0
Locator CarryObject::sub_02d0bd0(U32 id,const Locator* loc)
{
    Locator current=world(this), joint=sub_02c23a0(id);
    V relative=rotate(conjugate(joint.m_rot.m),current.m_pos.m-joint.m_pos.m);
    V rotation=product(conjugate(joint.m_rot.m),current.m_rot.m);
    return Locator(rotate(loc->m_rot.m,relative)+loc->m_pos.m,product(loc->m_rot.m,rotation));
}

// @func 0x002d0db0
float CarryObject::sub_02d0db0(U32 settingsId)
{
    if (!settingsId) return 5;
    float duration=at<float>(sub_04b19a0(settingsId),0x14);
    return duration>0 ? 1/duration : 0;
}

// @func 0x002d12f0
Unk_Vec4 CarryObject::sub_02d12f0(Unk_ProcessHandleRec*,U32,bool* ok)
{
    V a=sub_02c23a0(field_d40).m_pos.m;
    V b=sub_02c23a0(field_d44).m_pos.m;
    *ok=true;
    return (a+b)*UnkV_RecipNR(splat(2));
}

// @func 0x002d1380
void CarryObject::sub_02d1380(Locator* loc,U32 settingsId)
{
    if (settingsId && sub_04b19a0(settingsId)[0x10])
        loc->m_rot=product(loc->m_rot.m,up());
}

// @func 0x002d13f0
void CarryObject::sub_02d13f0()
{
    at<U32>(this,0x51c)=3;
    at<U8>(this,0x521)&=~0x10;
}

// @func 0x002d1410
void CarryObject::sub_02d1410()
{
    at<U32>(this,0x51c)=4;
    field_6a0=world(this);
    field_d80=at<Unk_Vec4>(this,0x230);
    field_d90=sub_02c23a0(field_d38);
    field_db0=0;
    at<U16>(this,0x520)|=0x1004;
}

// @func 0x002d1c10
void sub_02d1c10(CarryObject* o,bool both,float amount)
{
    if (amount>0) {
        o->field_db4=amount;
        if (both) o->field_db8=amount;
    }
}

// Both callbacks consist solely of ret. Their argument types are unknown.
// @func 0x002d1c30
void sub_02d1c30() {}

// @func 0x002d1c40
void sub_02d1c40() {}

// @func 0x002cd8a0
bool sub_02cd8a0(Process* self,const Locator* loc,U32* mode,U32* start,U32* end)
{
    auto* o=(CarryObject*)self;
    *mode=0;
    *start=0;
    *end=0;
    int pose=o->sub_02cd740();
    if (!pose) return false;
    Locator joints[16];
    U32 ids[16];
    Unk_Vec4 origin=loc->m_pos;
    int count=o->sub_02c20d0(joints,ids,16,&origin);
    if (!count) return false;
    float closest=__FLT_MAX__;
    U32 selected=0;
    V pos=loc->m_pos.m;
    if (pose==2) {
        if (count<2) return false;
        int index=-1;
        V facing=axisY(loc->m_rot.m);
        for (int i=0;i<count;++i) {
            float d=distance2(joints[i].m_pos.m,pos);
            if (d<closest) { closest=d; selected=ids[i]; index=i; }
        }
        if (dot(facing,axisY(joints[index].m_rot.m))<0) {
            U32 opposite=0;
            for (int i=0;i<count;++i) {
                V q=joints[i].m_rot.m;
                if (dot(facing,axisY(q))>0 &&
                    dot(axisZ(q),unit(flat(joints[i].m_pos.m-pos),facing))>0)
                    opposite=ids[i];
            }
            *mode=2;
            *start=opposite;
            *end=selected;
            return opposite && selected;
        }
        *mode=3;
    } else {
        bool filter=g_15f5110[0x2d2]!=0;
        bool front=false;
        for (int i=0;i<count;++i) {
            if (filter && (ids[i]==0x22d22531 || ids[i]==0x2f9103e8)) continue;
            V d=joints[i].m_pos.m-pos;
            V axis=axisY(joints[i].m_rot.m);
            float len2=dot(d,d);
            if (dot(d,axis)>0) {
                selected=ids[i];
                closest=len2;
                front=true;
            } else if (!front) {
                if (filter) {
                    if (len2<closest) selected=ids[i];
                } else {
                    if (dot(cross(axis,d),up())>0) selected=ids[i];
                    else if (!(len2<closest)) continue;
                }
                closest=len2;
            }
        }
        *mode=1;
    }
    if (!selected) { *mode=0; return false; }
    *start=*end=selected;
    return true;
}

// @func 0x002ce440
BoundFrame sub_02ce440(Process* self,const Locator* loc,U32 mode,U32 joint)
{
    auto* o=(CarryObject*)self;
    int pose=o->sub_02cd740();
    BoundFrame out(world(o),Unk_Binding());
    Locator grab=o->sub_02c23a0(joint);
    V dir=pose==2 ? axisZ(grab.m_rot.m) : pose==1 ? axisY(grab.m_rot.m) : zero();
    out.sub_0a7c0a0(sub_0c6e230(dir,up(),true));
    out.sub_0a7c000(grab.m_pos);
    if (mode==2) {
        V pos=_mm_blend_ps(out.GetLocatorWs().m_pos.m,loc->m_pos.m,2);
        out.sub_0a7c000(pos+axisZ(grab.m_rot.m)*splat(at<float>(g_15f5110,0x2a0)));
    }
    return out;
}

namespace {
inline Level* anchorLevel(Unk_ActionPack* pack,Level* fallback)
{
    Unk_FindNavMeshParams q={};
    q.m_radius=.5f;
    q.m_yThreshold=2.5f;
    q.m_pos=at<BoundFrame>(pack,0x20).GetLocatorWs().m_pos;
    sub_089a6e0(g_1520860,&q);
    return q.m_pMesh && q.m_pPoly ?
        sub_079f680(g_1524a70.field_48,at<U32>(q.m_pMesh,0x30)) : fallback;
}
inline void registerPair(CarryObject* o,Unk_ActionPack* a,Unk_ActionPack* b,
                         const Locator& first,const Locator& second,bool ladder)
{
    at<BoundFrame>(a,0x20)=BoundFrame(first,Unk_Binding());
    at<BoundFrame>(b,0x20)=BoundFrame(second,Unk_Binding());
    void* spawner=slot<void*>(o,0x138);
    Level* level=spawner ? at<Level*>(spawner,0x58) : nullptr;
    if (!level) return;
    auto* la=anchorLevel(a,level);
    auto* lb=anchorLevel(b,level);
    Unk_ApRegisterParams pa;
    pa.pLevel=la;
    pa.m_offset=at<Unk_Vec4>(a,0x10);
    Unk_ApRegisterParams pb;
    pb.pLevel=lb;
    pb.m_offset=at<Unk_Vec4>(b,0x10);
    bool okA=slot<bool>(a,0x58,&pa);
    bool okB=slot<bool>(b,0x58,&pb);
    if (okA!=okB) {
        slot<void>(okA ? a : b,0x50);
        if (ladder) at<U8>(o,0x2f0)|=2;
    }
    at<U8>(o,0x521)=(at<U8>(o,0x521)&~1)|(okA && okB);
}
inline void detachPair(Unk_ActionPack* a,Unk_ActionPack* b)
{
    if (sub_0877980(a)) slot<void>(a,0x50);
    if (sub_0877980(b)) slot<void>(b,0x50);
}
}

// @func 0x002ce960
void sub_02ce960(CarryObject* o)
{
    Unk_ActionPack *a,*b;
    bool pair=o->sub_02cd3b0(&a,&b);
    at<U8>(o,0x2f0)&=~2;
    at<U8>(o,0x521)&=~1;
    if (!pair) return;
    detachPair(a,b);
    if (o->sub_02cd740()!=2 || (at<U8>(o,0x521)&8)) {
        if (!(at<U8>(o,0x521)&0x20)) at<U8>(o,0x2f0)|=2;
    } else if (!(at<U8>(o,0x522)&2)) {
        at<float>(a,0x154)=at<float>(o,0x550);
        at<float>(b,0x154)=-at<float>(o,0x550);
        Locator first=o->field_d50;
        V q=first.m_rot.m;
        Locator second(first.m_pos.m+rotate(q,at<V>(a,0x150)-at<V>(a,0x160)),product(q,up()));
        registerPair(o,a,b,first,second,true);
    }
    o->field_d50=blank();
    at<float>(o,0x550)=0;
    at<U8>(o,0x521)&=~12;
}

void sub_02cf510(CarryObject*,Locator*,Locator*);

// @func 0x002cf020
void sub_02cf020(CarryObject* o)
{
    Unk_ActionPack *a,*b;
    bool pair=sub_02cd400(o,&a,&b);
    at<U8>(o,0x521)&=~1;
    if (!pair) return;
    detachPair(a,b);
    if (o->sub_02cd740()==1 && (at<U8>(o,0x521)&2)) {
        Locator first=blank(), second=blank();
        sub_02cf510(o,&first,&second);
        registerPair(o,a,b,first,second,false);
        at<U8>(o,0x521)&=~2;
    }
}

// @func 0x002cf510
void sub_02cf510(CarryObject* o,Locator* a,Locator* b)
{
    Locator loc=world(o);
    V q=loc.m_rot.m;
    if (y(axisZ(q))<0) q=product(q,up());
    float angle=.7853981634f;
    V turn=_mm_setr_ps(sinf(angle),0,0,cosf(angle));
    turn*=UnkV_RsqrtNR(UnkV_Dot4(turn,turn));
    V rot=product(product(q,up()),turn);
    *a=Locator(loc.m_pos.m,rot);
    V span=_mm_setr_ps(0,0,o->sub_02ce080(),0);
    *b=Locator(loc.m_pos.m+rotate(rot,span),product(rot,up()));
}

void* sub_0898540(void*);

namespace {
ProcessSnapshot* snapshotFor(Process* p,bool character)
{
    if (!p) return nullptr;
    auto* snap=at<ProcessSnapshot*>(p,0x80);
    if (!snap || !sub_0a73a90(snap)) return nullptr;
    U32 bit=character ? at<U32>(sub_00c6a30(),0x14) : at<U32>(sub_07dc960(),0x14);
    snap=at<ProcessSnapshot*>(p,0x80);
    return at<U64>(ptr(snap,8),32+8*(bit>>6)) & (1ull<<(bit&63)) ? snap : nullptr;
}

bool occupied(Unk_ActionPack* a)
{
    return slot<bool>(a,0xa8) || (at<U32>(a,0xc0) && ((TraversalActionPack*)a)->sub_08926c0()>0);
}
}

// @func 0x002cfac0
bool sub_02cfac0(CarryObject* o,Process* player,Unk_ProcessHandleRec* rec,U32 id)
{
    if (!rec || !id || !rec->m_pProcess || rec->m_pProcess->field_8c!=id) return false;
    auto* snap=snapshotFor(rec->m_pProcess,true);
    Unk_ActionPack *a=nullptr,*b=nullptr;
    if (o->vf_3e0() || (o->vf_3e8() && !(at<U8>(o,0x522)&2))) {
        auto* spawner=slot<void*>(o,0x138);
        if (spawner) a=at<Unk_ActionPack*>(spawner,0x70);
        if (a) {
            b=slot<Unk_ActionPack*>(a,0x40);
            if (occupied(a) || (b && occupied(b))) return true;
        }
    }
    V origin=at<BoundFrame>(snap,0x60).GetLocatorWs().m_pos.m;
    V goal=world(player).m_pos.m;
    U32 handles[32];
    for (U32& h:handles) h=~0u;
    U32 count=0;
    for (int step=0;step<5;++step) {
        Unk_FindNavMeshParams q={};
        q.m_radius=.5f;
        q.m_yThreshold=2;
        q.m_pos=origin;
        sub_089a6e0(g_1520860,&q);
        if (!q.m_pPoly || !q.m_pMesh) return false;
        Locator parent=at<Locator>(q.m_pMesh,0x80);
        Unk_Vec4 from=rotate(conjugate(parent.m_rot.m),origin-parent.m_pos.m);
        Unk_Vec4 to=rotate(conjugate(parent.m_rot.m),goal-parent.m_pos.m);
        Process* npc=Unk_ProcessFromHandle(rec,id);
        auto* ctrl=sub_08681a0((Character*)npc);
        auto path=sub_089faf0(ctrl,parent,npc,from,to,NavPolyHandle(nullptr),NavPolyHandle(nullptr));
        at<U32>(&path,0x284)=0;
        at<NavPolyHandle>(&path,0x40)=NavPolyHandle(q.m_pPoly);
        sub_08990b0(&at<Unk_NavMeshHandle>(&path,0x48),q.m_pMesh);
        at<U8>(&path,0x282)&=~6;
        auto* results=BeginStaticPathFind(at<Unk_StaticPathFindParams>(&path),"",0,"",3);
        if (!results) return false;
        sub_0899850(results);
        if (!at<U8>(results,0x421) || at<U32>(results)-1>63) return false;
        U32* h=&at<U32>(results,0x410);
        if (!sub_0898540(h)) break;
        auto* pack=(Unk_ActionPack*)sub_0898540(h);
        if (at<U32>(pack,8)!=0xac710201) break;
        handles[count++]=*h;
        RECON_ASSERT(count<=32,"*numTaps <= maxNumTaps","c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/interactable/carry-object-ladder-plank-utils.cpp","FindTapsAlongPath",909);
        origin=((TraversalActionPack*)pack)->sub_0891040().m;
        at<BoundFrame>(pack,0x20).GetLocatorWs();
    }
    for (U32 i=0;i<count;++i) {
        auto* tap=sub_0898540(&handles[i]);
        if (tap && (tap==a || tap==b)) return true;
    }
    return false;
}

// @func 0x002d0df0
Locator sub_02d0df0(CarryObject* o,Unk_ProcessHandleRec* rec,U32 id)
{
    U32 pose=o->sub_02cd740();
    if (pose==2) {
        auto* p=rec && id ? rec->m_pProcess : nullptr;
        auto* snap=snapshotFor(p && p->field_8c==id ? p : nullptr,false);
        Locator loc=at<BoundFrame>(snap,0x60).GetLocatorWs();
        U32 mode=0,start=0,end=0;
        if (sub_02cd8a0((Process*)o,&loc,&mode,&start,&end)) {
            if (mode==2) {
                auto j=o->sub_02c23a0(end);
                if (o->vf_3e8()) j.m_pos=j.m_pos.m+rotate(j.m_rot.m,_mm_setr_ps(0,.5f,0,.5f));
                return j;
            }
            if (mode==3 && (at<U8>(o,0x522)&2)) {
                auto j=o->sub_02c23a0(end);
                j.m_pos=j.m_pos.m+rotate(j.m_rot.m,_mm_setr_ps(0,1.5f,0,1.5f));
                return j;
            }
        }
    } else if (pose==1 && o->field_d40 && o->field_d44) {
        V p=o->sub_02c23a0(o->field_d40).m_pos.m;
        V q=o->sub_02c23a0(o->field_d44).m_pos.m;
        Locator loc=world(o);
        loc.m_pos=(p+q)*UnkV_RecipNR(splat(2));
        return loc;
    }
    Locator loc=world(o);
    loc.m_pos=at<V>(sub_0acf4e0(sub_07e0050((Process*)o)));
    return loc;
}

// @func 0x002d14b0
void CarryObject::sub_02d14b0()
{
    if (vf_3e8()) slot<void>(this,sub_02cd740()==1 ? 0x680 : 0x58);
    else if (vf_3e0()) slot<void>(this,sub_02cd740()==2 ? 0x678 : 0x58);
}

// @func 0x002d1780
void CarryObject::sub_02d1780()
{
    V t=splat(at<float>(this,0xdb0)+=GetProcessDeltaTime());
    V velocity=_mm_blend_ps(zero(),field_d80.m*splat(.3f),10);
    V pos=field_d90.m_pos.m+t*(velocity+_mm_setr_ps(0,-4,0,-4)*t);
    V floor=at<V>(this,0x560);
    bool done=y(pos)<y(floor);
    if (done) pos=_mm_blend_ps(pos,floor,2);
    Locator target(pos,field_d90.m_rot.m);
    sub_07cdd90(sub_02d0bd0(field_d38,&target));
    if (done) {
        at<U32>(this,0x51c)=3;
        field_db0=0;
        at<U8>(this,0x521)&=~0x10;
    }
}
