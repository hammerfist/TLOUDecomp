// TU 653, 0x066ece0..0x0670a79, 52 functions. No source path string.
// game/vehicle inferred from neighbouring units. Reconstructed by gplead.
#include "unk/vehicle-probes.h"
using namespace Unk_Vehicle;

#include "unk/game-skill.h"
#include "unk/game-vehicle.h"
#include "unk/game-ai.h"
#include <float.h>
inline void* operator new(size_t,void* p) noexcept { return p; }

// RailVehicleSkill [N]. Offsets from the constructor and the four state callbacks.
// The base is abstract. Refer to its complete ABI entry point for in-place construction.
extern void sub_0253780(Unk_Skill*,const char*) asm("_ZN9Unk_SkillC2EPKc");
void sub_065ace0(RailVehicle*,const Unk_CatmullRom*);
float sub_0c6f700();
Unk_Vec4 sub_0c6e230(const Unk_Vec4&,const Unk_Vec4&,bool);
extern void *vt_014cb020[],*vt_014981e0[],*vt_014cb120[],*vt_014cb178[],*vt_014cb1d0[],*vt_014cb228[];
extern Unk_SkillStateDesc g_1601838, g_1601850, g_1601868, g_1601880;
extern int g_1601828,g_160182c,g_1601830,g_1601834;

namespace Unk_RailSkill {
using V=Unk_Vec4;
using Path=Unk_CatmullRom;
inline void* owner(void* state) { return at<void*>(state,8); }
inline void* npc(void* skill) { return at<void*>(skill,0x68); }
inline Process* resolve(void* actor,int offset) {
    auto& h=at<Unk_ProcessHandle>(actor,offset);
    return Unk_ProcessFromHandle(h);
}
inline RailVehicle* rail(void* actor) { return (RailVehicle*)resolve(actor,0x1090); }
inline Unk_AiEntity* target(void* actor) {
    auto* p=resolve(actor,0x1080);
    return p ? sub_009c740((Character*)p) : nullptr;
}
inline int age(Unk_AiEntity* e) {
    return sub_020c9f0(e,sub_020b3c0(e,-1)).m_value;
}
inline bool next(void* p,Unk_SkillStateDesc& desc) {
    return at<Unk_Fsm_14f2948>(p,8).SetupNextState((Unk_FsmStateDesc*)&desc,nullptr,0);
}
inline float distance3(V a,V b) {
    auto d=a.m-b.m;
    return UnkV_SafeSqrt(UnkV_Dot3(d,d))[0];
}
inline Locator world(void* n) { return at<BoundFrame>(n,0xd0).GetLocatorWs(); }
inline Unk_SkillState* create(const Unk_SkillStateDesc* d,void** vt) {
    auto p=(Unk_SkillState*)::operator new(0x20);
    at<int>(p,24)=0;
    at<void**>(p,0)=vt+2;
    at<const Unk_SkillStateDesc*>(p,16)=d;
    return p;
}
inline void assign(RailVehicle* r,Path* path,float speed,bool reverse) {
    sub_065ace0(r,path);
    r->sub_065b1c0(speed);
    auto& flags=at<U16>(r,0x840);
    flags=(flags&~1)|reverse;
}
inline float sample(Path* path,const V* pos,int& hint,V& point,V& direction) {
    float arc=sub_0788d20(path,pos,&hint);
    auto u=sub_0787200(path,nullptr,arc);
    V tangent;
    EvaluateLocal(path,u.m_segment,u.m_t,&point,&direction,&tangent);
    return arc;
}
}
using namespace Unk_RailSkill;
Path* sub_066fa00(void*,const V*,const V*,bool*);
Path* sub_0670380(void*,const V*,const V*,const V*,bool*);


// @func 0x0066ece0
void sub_066ece0(void* p) {
    sub_0253780((Unk_Skill*)p,"RailVehicleSkill");
    at<void**>(p,0)=vt_014cb020+2;
    at<bool>(p,0x90)=false;
    at<int>(p,0x94)=2400;
}

// @func 0x0066ed20
const char* sub_066ed20(void* p) {
    auto state=at<void*>(p,0x18);
    auto name=state ? at<const char*>(at<void*>(state,16),8) : nullptr;
    return name ? name : "<no state>";
}

// @func 0x0066ed50
bool sub_066ed50(void*,void* n) { return rail(n)!=nullptr; }

// @func 0x0066ede0
void sub_066ede0(void* p,void* n) {
    auto control=at<void*>(at<void*>(at<void*>(n,0x610),8),0x60);
    // Q14: the vtable slot is read before the rail argument is resolved [V 0x66ee05].
    auto fn=(*(void (***)(void*,RailVehicle*))control)[0x90/8];
    fn(control,rail(n));
    next(p,g_1601838);
}

// @func 0x0066eeb0
void sub_066eeb0(void* p) { next(p,g_1601838); }

// @func 0x0066eed0
bool sub_066eed0(void* p,V* out) {
    if (at<U8>(p,0x90)) *out=at<V>(p,0x80);
    else {
        auto e=target(npc(p));
        if (!e) return false;
        auto pos=sub_020cc60(e);
        *out=sub_020b6c0(e,pos);
    }
    return true;
}

// @func 0x0066efe0
bool sub_066efe0(void* p) {
    if (at<U8>(p,0x90)) return false;
    auto e=target(npc(p));
    return e && sub_020c9f0(e,at<Unk_AiFrame>(e,0x28)).m_value>=at<int>(p,0x94)
             && age(e)>at<int>(p,0x94);
}

// @func 0x0066f0f0
bool sub_066f0f0(void* p) {
    auto n=npc(p);
    if (at<U8>(p,0x90)) return distance3(at<V>(p,0x80),world(n).m_pos)<10;
    auto e=target(n);
    if (!e) return false;
    float threshold=sub_020d100(e) ? 15 : 5;
    auto aim=sub_020b6c0(e,sub_020cc60(e));
    return distance3(aim,world(n).m_pos)<threshold;
}

// @func 0x0066f3b0
void sub_066f3b0(void* p) { at<bool>(p,0x90)=false; }

// @func 0x0066f3c0
void sub_066f3c0(void*) {}

// @func 0x0066f3d0
void sub_066f3d0(void*) {}

// @func 0x0066f3e0
bool sub_066f3e0(Unk_Skill* p,void* n) { return rail(n) && p->sub_0253a80(); }

// @func 0x0066f480
Unk_SkillState* sub_066f480(const Unk_SkillStateDesc* d,void*) {
    return create(d,vt_014cb120);
}

// @func 0x0066f4c0
Unk_SkillState* sub_066f4c0(const Unk_SkillStateDesc* d,void*) {
    return create(d,vt_014cb178);
}

// @func 0x0066f520
Unk_SkillState* sub_066f520(const Unk_SkillStateDesc* d,void*) {
    return create(d,vt_014cb1d0);
}

// @func 0x0066f580
Unk_SkillState* sub_066f580(const Unk_SkillStateDesc* d,void*) {
    return create(d,vt_014cb228);
}

// @func 0x0066f500
void sub_066f500(void* p) { next(p,g_1601850); }

// @func 0x0066f560
void sub_066f560(void* p) { next(p,g_1601868); }

// @func 0x0066f5c0
void sub_066f5c0(void* p) { next(p,g_1601880); }

// @func 0x0066f5e0
void sub_066f5e0(void* p) {
    at<void**>(p,0)=vt_014981e0+2;
    at<Unk_Fsm_14f2948>(p,8).Unk_Fsm_14f2948::~Unk_Fsm_14f2948();
}

// @func 0x0066f600
void sub_066f600(void* p) { sub_066f5e0(p); ::operator delete(p); }

// @func 0x0066f630
int sub_066f630(void*) { return 0; }

// @func 0x0066f640
int sub_066f640(void*) { return 0xa0; }

// @func 0x0066f650
void sub_066f650(void* p,const V* v) { at<V>(p,0x80)=*v; at<bool>(p,0x90)=true; }

// @func 0x0066f670
void sub_066f670(void* p) { at<bool>(p,0x90)=false; }

// @func 0x0066f680
bool sub_066f680(void* p) { return at<bool>(p,0x90); }

// @func 0x0066f690
void sub_066f690(void* p,const int* v) { at<int>(p,0x94)=*v; }

// @func 0x0066f6a0
void sub_066f6a0(void*) {}

// @func 0x0066f6b0
void sub_066f6b0(void* p) { ::operator delete(p); }

// @func 0x0066f6c0
void sub_066f6c0(void* s) {
    auto n=npc(owner(s));
    bool reverse=false;
    V pos=world(n).m_pos,dir=forward(world(n).m_rot.m);
    auto path=sub_066fa00(s,&pos,&dir,&reverse);
    auto r=rail(n);
    if (r && path) assign(r,path,3,reverse);
}

// @func 0x0066f850
void sub_066f850(void*) {}

// @func 0x0066f860
bool sub_066f860(void* s) {
    auto p=owner(s),n=npc(p);
    // Patrol assumes the vehicle is still bound. No process id test at this call site.
    auto r=at<Unk_ProcessHandleRec*>(n,0x1090)->m_pProcess;
    if (g_177157b || g_177157c) CheckProcessAccessConflict(r);
    if (g_177157d) RecordProcessAccess(r,"",0,"");
    _mm_lfence();
    r->field_46=1;
    _mm_sfence();
    if (slot<bool>(r,0x680)) next(p,g_1601850);
    if (slot<bool>(p,0xe0) && !slot<bool>(p,0xc8)) next(p,g_1601868);
    else {
        auto e=target(n);
        if (e && (at<U8>(e,0x1fd)&1) && sub_020d100(e)) next(p,g_1601880);
    }
    return true;
}

// @func 0x0066f9e0
void sub_066f9e0(void*) {}

// @func 0x0066f9f0
void sub_066f9f0(void*) {}

// @func 0x0066fa00
Path* sub_066fa00(void*,const V* pos,const V* dir,bool* reverse) {
    Path* paths[32]={};
    auto count=sub_07827b0(&g_1643670,*pos,paths,32,0xd2867c7,0,5);
    float best=FLT_MAX;
    Path* chosen=nullptr;
    for (U32 i=0;i<count;++i) {
        auto path=paths[i];
        if (!path) continue;
        int hint=-1;
        V here,direction;
        sample(path,pos,hint,here,direction);
        auto d=here.m-pos->m;
        float score=UnkV_Dot3(d,d)[0]+2*sub_0c6f700();
        if (score<best) {
            chosen=path;
            sub_0785ea0(path);
            auto v=direction.m;
            auto normal=UnkV_NormalizeOr(v,UnkV_Dot3(v,v),_mm_setzero_ps());
            best=score;
            *reverse=UnkV_Dot3(normal,dir->m)[0]>0;
        }
    }
    return chosen;
}

// @func 0x0066fc50
void sub_066fc50(void*) {}

// @func 0x0066fc60
void sub_066fc60(void* p) { ::operator delete(p); }

// @func 0x0066fc70
void sub_066fc70(void* s) {
    auto r=rail(npc(owner(s)));
    bool flip=!r->vf_690();
    auto& flags=at<U16>(r,0x840);
    flags=(flags&~2)|(flip<<1);
    V dir=_mm_setzero_ps()-forward(world(r).m_rot.m);
    V up=rotate(world(r).m_rot.m,_mm_setr_ps(0,1,0,0));
    r->sub_07cded0(sub_0c6e230(dir,up,true));
}

// @func 0x0066fe50
void sub_066fe50(void*) {}

// @func 0x0066fe60
bool sub_066fe60(void* s) { next(owner(s),g_1601838); return true; }

// @func 0x0066fe80
void sub_066fe80(void*) {}

// @func 0x0066fe90
void sub_066fe90(void* p) { ::operator delete(p); }

// @func 0x0066fea0
void sub_066fea0(void* s) {
    auto p=owner(s),n=npc(p);
    V dest;
    if (!sub_066eed0(p,&dest)) return;
    bool reverse=false;
    V pos=world(n).m_pos,dir=forward(world(n).m_rot.m);
    auto path=sub_0670380(s,&pos,&dest,&dir,&reverse);
    auto r=rail(n);
    if (r && path) assign(r,path,5,reverse);
}

// @func 0x00670050
void sub_0670050(void* s) { slot<void>(owner(s),0xd8); }

// @func 0x00670060
bool sub_0670060(void* s) {
    auto p=owner(s),n=npc(p);
    auto r=rail(n);
    V dest;
    Path* path=nullptr;
    if (r && sub_066eed0(p,&dest)) {
        bool reverse=false;
        V pos=world(n).m_pos,dir=forward(world(n).m_rot.m);
        path=sub_0670380(s,&pos,&dest,&dir,&reverse);
        if (path && path!=r->sub_065b1b0() && reverse!=r->vf_688())
            assign(r,path,5,reverse);
        if (slot<bool>(p,0xc8)) next(p,g_1601880);
    }
    if (auto e=target(n)) {
        if (sub_020d100(e)) next(p,g_1601880);
        if (!path && age(e)>2400) next(p,g_1601838);
    }
    return true;
}

// @func 0x00670380
Path* sub_0670380(void* s,const V* pos,const V* dest,const V*,bool* reverse) {
    auto r=rail(npc(owner(s)));
    Path* paths[32]={};
    auto count=sub_07827b0(&g_1643670,*pos,paths,32,0xd2867c7,0,5);
    float bestDistance=FLT_MAX,bestDelta=FLT_MAX;
    Path* chosen=nullptr;
    for (U32 i=0;i<count;++i) {
        auto path=paths[i];
        if (!path) continue;
        int hint=-1;
        V point,dir;
        float from=sample(path,pos,hint,point,dir);
        float to=sample(path,dest,hint,point,dir);
        float distance=distance3(point,*dest);
        float delta=from-to;
        if (path==r->sub_065b1b0()) delta-=5;
        if (distance<bestDistance-5 || (delta<bestDelta-10 && distance<bestDistance+15)) {
            *reverse=to>from;
            bestDistance=distance;
            bestDelta=delta;
            chosen=path;
        }
    }
    return bestDelta<5 ? nullptr : chosen;
}

// @func 0x00670770
void sub_0670770(void*) {}

// @func 0x00670780
void sub_0670780(void* p) { ::operator delete(p); }

// @func 0x00670790
void sub_0670790(void* s) {
    if (auto r=rail(npc(owner(s)))) r->sub_065b1c0(0);
}

// @func 0x00670830
void sub_0670830(void*) {}

// @func 0x00670840
bool sub_0670840(void* s) {
    auto p=owner(s),n=npc(p);
    if (slot<bool>(p,0xe0) && !slot<bool>(p,0xc8)) next(p,g_1601868);
    else if (auto actor=resolve(n,0x1080)) {
        auto e=sub_009c740((Character*)actor);
        if (e && !sub_020d100(e) && (at<U8>(e,0x1fd)&1) && age(e)<2400) next(p,g_1601868);
        else if (!e || !sub_020d100(e)) next(p,g_1601838);
    }
    if (slot<bool>(p,0xc0)) next(p,g_1601838);
    return true;
}

// @func 0x006709d0
void sub_06709d0() {
    g_1601828=0;
    g_160182c=150;
    g_1601830=g_1601834=300;
    new (&g_1601838) Unk_SkillStateDesc(sub_066f480,"Patrol",3);
    new (&g_1601850) Unk_SkillStateDesc(sub_066f4c0,"Reverse",3);
    new (&g_1601868) Unk_SkillStateDesc(sub_066f520,"Chase",3);
    new (&g_1601880) Unk_SkillStateDesc(sub_066f580,"Stop",3);
}
