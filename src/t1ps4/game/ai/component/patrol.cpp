// t1ps4/src/game/ai/component/patrol.cpp (TU 225, 0x1c8780..0x1cb543, 23 functions;
// 23 reconstructed).  Reconstruction by o55-gaic-1.  Path from the assert strings.
//
// The NPC patrol component (0x70 bytes [I]; embedded in BehaviorPatrol, constructed by
// BehaviorPatrol::BehaviorPatrol): a state (0..4, names in g_1495180), a weak reference to
// the patrol route spline (Unk_CatmullRomHandle, unk/spline.h), the current control point,
// a wait timer and the travel direction.
//
// Names with image evidence: Init (assert function, 0x1c88a0), AdvanceAlongSegment (DB
// name, assert function), kPatrolRepeatLooping / OneShot / PingPong (assert text),
// GetConfiguration / m_pConfiguration (npc.h assert inlined in 0x1c9620).  The class name
// Unk_Patrol is a placeholder.
//
// Pending functions reconstructed by pending2 from the route, tag and movement call sites.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/game-object.h"   // Character, sub_07dcc00
#include "unk/spline.h"        // Unk_CatmullRomHandle, sub_0782cd0, Unk_CatmullRom
#include "unk/level.h"         // sub_07a3700, sub_07a3730
#include "unk/gamelib-anim.h"  // sub_09f9630
#include "unk/game-ai.h"

#define NPC_H ".\\game/ai/agent/npc.h"

class Unk_Patrol
{
public:
    I32                  m_state;       // +0x00 [V] 0..4 (4 = idle after construction)
    U32                  pad_04;
    Unk_CatmullRomHandle m_route;       // +0x08 [V]
    U32                  pad_18;
    I32                  m_point;       // +0x1c [V] current control point, -1 none
    U32                  field_20;      // +0x20 [V]
    float                m_waitTime;    // +0x24 [V] compared with m_timer
    U32                  field_28;      // +0x28 [V] default of 0x1cab60
    U32                  field_2c;      // +0x2c [V] 0x465f77e5 at construction
    float                m_timer;       // +0x30 [V] accumulates the process delta time
    U8                   pad_34[0x1c];
    float                field_50;      // +0x50 [V] 1.0
    float                field_54;      // +0x54 [V] 1.0
    float                field_58;      // +0x58 [V] 1.0
    U8                   field_5c;      // +0x5c [V]
    U8                   pad_5d[3];
    U64                  field_60;      // +0x60 [V] 0xffffffff
    U8                   m_reverse;     // +0x68 [V] 1 when travelling backwards [I]
    U8                   m_paused;      // +0x69 [V] stops the wait timer
    U8                   pad_6a[2];
    U32                  field_6c;      // +0x6c [V]

    Unk_Patrol();
    bool Init(Character*,const void*);
    void sub_01c9f30(Character*);
    void sub_01ca2b0(Character*);
    Unk_Vec4 sub_01ca600(U32);
    float sub_01ca7b0(const Unk_CatmullRom*);
    Unk_Vec4 AdvanceAlongSegment(Character*,const Unk_CatmullRom*);
    bool sub_01cabc0(Character*);
    bool sub_01cad80(Character*,const Unk_Vec4&,const Unk_Vec4&,BoundFrame*);
    void sub_01c8810();
    void sub_01c8b80(Character* pNpc, const Unk_CatmullRom* pRoute);
    void sub_01c8d90(Character* pNpc);
    void sub_01c9620(Character* pNpc);
    const char* sub_01c9700() const;
    bool sub_01c9720(Character* pNpc);
    bool sub_01c97a0(Character* pNpc);
    bool sub_01c9d90(Character* pNpc);
    bool sub_01c9ed0(Character* pNpc);
    void sub_01c9f20();
    I32  sub_01cab50() const;
    U32  sub_01cab60() const;
    void sub_01cad00(Character* pNpc);
    bool sub_01cb4a0() const;

    // The route spline when the reference is still valid (inlined).
    const Unk_CatmullRom* GetRoute() const
    {
        U32 index = m_route.m_index;
        if (index == 0xffffffff)
            return NULL;
        if (sub_0782cd0(&g_1643670)[index].m_spline.m_pData != m_route.m_pData)
            return NULL;
        return &sub_0782cd0(&g_1643670)[m_route.m_index].m_spline;
    }

    // Field reset shared by the constructor and 0x1c8810 (inlined).
    void Reset()
    {
        m_state = 4;
        Unk_CatmullRomHandle none;
        sub_078aff0(&none);
        m_route = none;
        m_point = -1;
        field_20 = 0;
        m_reverse = 0;
        m_waitTime = 0.0f;
        field_28 = 0;
        m_timer = 0.0f;
        m_paused = 0;
        field_2c = 0x465f77e5;
        field_5c = 0;
        field_58 = 1.0f;
        field_50 = 1.0f;
        field_54 = 1.0f;
        field_60 = 0xffffffff;
        field_6c = 0;
    }
};

// ===========================================================================

// @func 0x001c8780
// Constructor.  Caller BehaviorPatrol::BehaviorPatrol.
Unk_Patrol::Unk_Patrol()
{
    sub_078aff0(&m_route);
    Reset();
}

// @func 0x001c8810
// The constructor's reset without constructing the reference.  No callers found.
void Unk_Patrol::sub_01c8810()
{
    Reset();
}

// @func 0x001c9620
// Stops patrolling: idle state, no route, repeat field 1; clears the NPC flag (sub_00aca60),
// bit 0x20 of its configuration byte +2, sets 1.0 at +0xa0 of the anim control's +0x40
// object and calls sub_00c0bf0(npc, 0).  Callers sub_01120b0, Init.
void Unk_Patrol::sub_01c9620(Character* pNpc)
{
    m_state = 4;
    Unk_CatmullRomHandle none;
    sub_078aff0(&none);
    m_route = none;
    m_point = -1;
    field_20 = 0;
    m_reverse = 0;
    m_waitTime = 0.0f;
    field_28 = 1;
    m_timer = 0.0f;
    sub_00aca60(pNpc, false);
    // npc.h GetConfiguration (assert line 0x303), inlined.
    U8* pConfig = *(U8**)((U8*)pNpc + 0xf30);
    RECON_ASSERT(pConfig, "m_pConfiguration", NPC_H, "GetConfiguration", 0x303);
    pConfig = *(U8**)((U8*)pNpc + 0xf30);
    pConfig[2] &= 0xdf;
    void* p = sub_09f9630(sub_07dcc00((NdGameObject*)pNpc));
    if (p != NULL)
        *(float*)((U8*)p + 0xa0) = 1.0f;
    sub_00c0bf0(pNpc, 0);
}

// @func 0x001c9700
// Name of the state ('<unknown>' out of range).  No callers found (debug).
const char* Unk_Patrol::sub_01c9700() const
{
    // The switch is lowered to the relro name table g_1495180.
    switch (m_state) {
    case 0: return "kStateMovingToCtrlPoint";
    case 1: return "kStateMovingToInterpPoint";
    case 2: return "kStateCheckingCorner";
    case 3: return "kStateWait";
    case 4: return "kStateDone";
    default: return "<unknown>";
    }
}

// @func 0x001c9720
// Per-frame update by state: 0 and 1 move (0x1c97a0), 2 (0x1c9d90), 3 waits (as 0x1c9ed0);
// other states return true.  Caller sub_0112080.
bool Unk_Patrol::sub_01c9720(Character* pNpc)
{
    U32 state = (U32)m_state;
    if (state < 2)
        return sub_01c97a0(pNpc);
    if (state == 2)
        return sub_01c9d90(pNpc);
    if (state != 3)
        return true;
    if (m_paused)
        return false;
    m_timer = GetProcessDeltaTime() + m_timer;
    if (m_timer > m_waitTime)
        sub_01c8d90(pNpc);
    return true;
}

// @func 0x001c9ed0
// Wait state: false while paused; otherwise advances the timer and moves on to the next
// point (0x1c8d90) when the wait is over.  No callers found.
bool Unk_Patrol::sub_01c9ed0(Character* pNpc)
{
    if (m_paused)
        return false;
    m_timer = GetProcessDeltaTime() + m_timer;
    if (m_timer > m_waitTime)
        sub_01c8d90(pNpc);
    return true;
}

// @func 0x001c9f20
// Empty.  No callers found.
void Unk_Patrol::sub_01c9f20()
{
}

// @func 0x001cab50
// Index of the next control point in the travel direction (m_point + 1 forwards, m_point
// backwards [I]).  No callers found.
I32 Unk_Patrol::sub_01cab50() const
{
    return (I32)(m_reverse ^ 1) + m_point;
}

// @func 0x001cab60
// Point-data value 0xc3a0a758 of point m_point + m_reverse of the route (default 4); values
// above 2 are replaced by field_28.  The record index is used without checking the
// reference (original code).  No callers found.
U32 Unk_Patrol::sub_01cab60() const
{
    CatmullRomManager::SplineRecord* pRecords = sub_0782cd0(&g_1643670);
    U32 index = m_route.m_index;
    pRecords = sub_0782cd0(&g_1643670);
    U32 value = sub_078b590(pRecords[index].m_spline.m_pData, 0xc3a0a758, m_point + m_reverse, 4);
    if (value > 2)
        value = field_28;
    return value;
}

// @func 0x001cad00
// Restarts on the route: start point (0x1c8b80) then next point (0x1c8d90).  No callers
// found.
void Unk_Patrol::sub_01cad00(Character* pNpc)
{
    sub_01c8b80(pNpc, GetRoute());
    sub_01c8d90(pNpc);
}

// @func 0x001cb4a0
// Whether the route's tag 0xa1a5898a is a non-zero integer.  No callers found.
bool Unk_Patrol::sub_01cb4a0() const
{
    I32 value = 0;
    const Unk_CatmullRom* pRoute = GetRoute();
    if (pRoute != NULL) {
        value = 0;
        const Unk_CatmullRomData* pData = pRoute->m_pData;
        if (pData != NULL) {
            const Unk_ParamEntry* e = sub_07a3700(0xa1a5898a, pData->m_numTags, pData->m_tags);
            if (e != NULL)
                value = *sub_07a3730(e, &value);
        }
    }
    return value != 0;
}

#include "unk/ai-anim-controllers.h"
using namespace Unk_Ctrl;
#define PATROL_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/component/patrol.cpp"
void sub_0c84610(U32);
void sub_0c84a70(const char*,...);
float sub_078b780(const Unk_CatmullRomData*,U32,U32,float);
void sub_086b570(Unk_NavCharacter*,U32);
void sub_086b390(Character*,const char*,U32,const char*,const Unk_Vec4*,I32);
U32 sub_0872360(const Unk_NavCharacter*);
U32 sub_086a300(const Unk_NavCharacter*);

static const Unk_ParamEntry* patrolTag(const Unk_CatmullRom* route,U32 id)
{
    auto* data=route->m_pData;
    return data?sub_07a3700(id,data->m_numTags,data->m_tags):nullptr;
}


// @func 0x001c88a0
bool Unk_Patrol::Init(Character* p,const void* args)
{
    Reset();
    U32 id=at<U32>((void*)args,0);
    if (!id) {
        sub_0c84610(6);
        sub_0c84a70("Ai[%s] - Patrol Init Failed: Can't find route %s\n",slot<const char*>(p,0x30),"");
        return false;
    }
    auto* route=sub_07824a0(&g_1643670,id,0);
    if (!route) return false;
    I32 repeat=field_28;
    if (auto* e=patrolTag(route,0xc3a0a758)) repeat=*sub_07a3730(e,&repeat);
    RECON_ASSERT((U32)repeat<=2,"repeatType == kPatrolRepeatLooping || repeatType == kPatrolRepeatOneShot || repeatType == kPatrolRepeatPingPong",PATROL_FILE,"Init",0x95);
    field_28=repeat;
    if (auto* e=patrolTag(route,0x973bde14)) field_2c=*sub_07a3830(e,&field_2c);
    sub_00c0b60(p,field_2c,0);
    I32 mode=1;
    if (auto* e=patrolTag(route,0x47dd87a8)) mode=*sub_07a3730(e,&mode);
    pad_18=mode;
    if (!mode && !sub_0785810(route)) {
        slot<const char*>(p,0x30);
        pad_18=2;
    }
    U32 n=sub_0785870(route);
    I32 first=at<I32>((void*)args,8);
    m_reverse=0;
    if (first<0 || (U32)first>=n) sub_01c8b80(p,route);
    else if ((U32)first==n-1) {
        m_point=n-2;
        at<float>(this,0x20)=.99f;
        at<float>(this,0x6c)=1;
    } else {
        m_point=first;
        field_20=field_6c=0;
    }
    sub_078b000(&m_route,route);
    if (m_point==-1) { sub_01c9620(p); return false; }
    m_state=3;
    sub_01c8d90(p);
    return true;
}


// @func 0x001c8b80
void Unk_Patrol::sub_01c8b80(Character* p,const Unk_CatmullRom* route)
{
    auto pos=at<BoundFrame>(p,0xd0).GetLocatorWs().m_pos;
    float t=sub_0787b80((Unk_CatmullRom*)route,&pos,-1,nullptr);
    auto& phase=at<float>(this,0x20);
    if (t==0) { m_point=0; phase=0; m_reverse=0; return; }
    if (t==1) {
        phase=1;
        U32 n=sub_0785870(route);
        m_point=n?n-2:-1;
        m_reverse=pad_18==2;
        at<float>(this,0x6c)=m_reverse;
        return;
    }
    auto param=sub_0786e20(route,t);
    U32 i=param.m_segment;
    if (m_reverse && param.m_t<=.2f) {
        phase=fmodf(param.m_t-.2f+1,1);
        m_point=pad_18?(i?i-1:0):(i-1)%(sub_0785870(route)-1);
        if (!i && pad_18==2) { m_reverse=0; phase=1-phase; }
    } else if (!m_reverse && param.m_t+.2f>=1) {
        phase=fmodf(param.m_t+.2f,1);
        U32 last=sub_0785870(route)-2;
        m_point=pad_18?(i+1<last?i+1:last):(i+1)%(last+1);
        if (pad_18==2 && i==last) { m_reverse=1; phase=1-phase; at<float>(this,0x6c)=1; }
    } else {
        m_point=i;
        phase=param.m_t+.2f;
    }
}

// Q14: `departing` is a template argument so that each caller gets its own copy of the body, as the
// originals do (0x1c9f30 and 0x1ca2b0 each hold the full body).
template<bool departing>
static void patrolEvent(Unk_Patrol* patrol,Character* p)
{
    auto* route=patrol->GetRoute();
    if (!route || !route->m_pData) return;
    U32 n=sub_0785870(route);
    U32 index=departing?patrol->m_point:(U32)patrol->field_60;
    if (!n || index>=n-1) return;
    index=(index+(departing?patrol->m_reverse:!patrol->m_reverse))%n;
    U32 msg=sub_078b590(route->m_pData,departing?0x1cddfc91:0xf498ff3,index,0);
    U32 id=sub_078b590(route->m_pData,0x6f688f0e,index,0);
    if (!msg) return;
    if (!departing && g_15761d0[0x32]) sub_07855e0(route,index);
    Unk_BoxedValue actor={at<U32>(p,0xa8),0,3},empty[3]={};
    if (id) {
        auto* target=id==0xffb75566?(Process*)p:sub_0a7a3d0(&g_1769bb0,id);
        if (target) {
            Unk_BoxedValue result;
            sub_0a71ca0(&result,nullptr,0,msg,target->m_pHandle,target->field_8c,&actor,empty,empty+1,empty+2);
            return;
        }
        sub_07855e0(route,index);
    }
    sub_0777390(&g_1642b90,msg,&actor,empty,empty+1,empty+2);
}


// @func 0x001c9f30
void Unk_Patrol::sub_01c9f30(Character* p) { patrolEvent<false>(this,p); }

// @func 0x001ca2b0
void Unk_Patrol::sub_01ca2b0(Character* p) { patrolEvent<true>(this,p); }


// @func 0x001ca600
Unk_Vec4 Unk_Patrol::sub_01ca600(U32 index)
{
    auto* route=GetRoute();
    if (!route || !route->m_pData || index>=sub_0785870(route)) return _mm_setr_ps(0,0,1,0);
    float t=sub_078b780(route->m_pData,0xea68570b,index,0)*.5f;
    return axisZ(_mm_setr_ps(0,sinf(t),0,cosf(t)));
}


// @func 0x001ca7b0
float Unk_Patrol::sub_01ca7b0(const Unk_CatmullRom* route)
{
    float count=floorf(__builtin_fmaxf(1,sub_0785ff0(route,m_point)*.5f));
    if (count==1) return m_reverse?0:1;
    float step=1/count;
    bool direct=false;
    if (auto* e=patrolTag(route,0xd474e22)) if (*sub_07a3770(e,&direct)) step=1;
    float t=at<float>(this,0x20)+(m_reverse?-step:step);
    return t>.99f?1:t<.01f?0:t;
}


// @func 0x001ca8b0
Unk_Vec4 Unk_Patrol::AdvanceAlongSegment(Character* p,const Unk_CatmullRom* route)
{
    float t=sub_01ca7b0(route);
    auto result=sub_0786340(route,m_point,t);
    Unk_FindNavMeshParams query{};
    query.m_pos=result;
    query.m_yThreshold=.5f;
    query.m_bindSpawnerId=g_1133080;
    sub_089a6e0(g_1520860,&query);
    if (!query.m_pMesh) {
        t=m_reverse?0:1;
        result=sub_0786340(route,m_point,t);
    }
    at<float>(this,0x20)=t;
    m_state=t>=1 || t<=0?0:1;
    U32 index=m_point+!m_reverse;
    RECON_ASSERT(index<sub_0785870(route),"nextCtrlPointIndex < pSpline->GetControlPointCount()",PATROL_FILE,"AdvanceAlongSegment",0x29e);
    m_waitTime=route->m_pData?sub_078b780(route->m_pData,0xaaf39867,index,0):0;
    auto* nav=(Unk_NavCharacter*)p;
    auto pos=at<Unk_Vec4>(p,0x110).m;
    if (m_waitTime>0 && !m_state) {
        auto target=pos+sub_01ca600(index).m*_mm_set1_ps(100);
        sub_086a680(nav,target);
        Unk_Vec4 eye=target+_mm_setr_ps(0,1.4f,0,1.4f);
        sub_086b390(p,"",0,"",&eye,0);
    } else {
        DisableLookAt(nav,0);
        sub_086b570(nav,0);
        if (!sub_0872360(nav)) sub_086a680(nav,result.m+(result.m-pos)*_mm_set1_ps(100));
    }
    return result;
}


// @func 0x001cabc0
bool Unk_Patrol::sub_01cabc0(Character* p)
{
    auto* nav=(Unk_NavCharacter*)p;
    auto diff=at<Unk_Vec4>(this,0x40).m-at<Unk_Vec4>(p,0x110).m;
    if (m_state==1) return dot(diff,diff)<1;
    if (m_state!=0) return false;
    if (!sub_086b7d0(nav)) return true;
    auto mode=sub_086a300(nav);
    return m_waitTime==0 && mode==1 && sqrtf(dot(diff,diff))<at<float>(sub_0869610(p),0x54);
}

#include "unk/behavior.h"
#include "unk/text.h"
extern "C" int snprintf(char*,size_t,const char*,...);
extern "C" int sprintf(char*,const char*,...);
U32 sub_0785970(const Unk_CatmullRom*,I32);

static U32 patrolGait(const Unk_CatmullRom* route,U32 index,U32 fallback)
{
    U32 gait=sub_078b590(route->m_pData,0xc3a0a758,index,4);
    return gait<=2?gait:fallback;
}


// @func 0x001c8d90
void Unk_Patrol::sub_01c8d90(Character* p)
{
    auto* route=GetRoute();
    if (!route) { sub_01c9620(p); return; }
    bool debug=false;
    if (g_15761d0[0x4b]) {
        auto* selection=sub_0a73e90();
        auto* obj=(Process*)p;
        if (obj && obj->m_pHandle && obj->field_8c) {
            auto* target=obj->m_pHandle->m_pProcess;
            if (target && target->field_8c==obj->field_8c) {
                auto* snap=at<ProcessSnapshot*>(target,0x80);
                debug=snap && sub_0a73a90(snap) && sub_0a73940(snap) && selection->sub_0bead10(snap->field_20);
            }
        }
    }
    auto& t=at<float>(this,0x20);
    U32 n=sub_0785870(route);
    switch (pad_18) {
    case 0:
        if (t==1) {
            m_point=(m_point+1)%(n-1);
            t=0;
            sub_01ca2b0(p);
        }
        break;
    case 1:
        if (m_state==4) return;
        if ((U32)m_point==n-2 && t==1) { m_waitTime=10000; m_state=4; return; }
        if (t==1) {
            ++m_point;
            t=0;
            sub_01ca2b0(p);
        }
        break;
    case 2:
        if (m_reverse?t==0:t==1) {
            m_point+=m_reverse?-1:1;
            if ((U32)m_point>=n-1) {
                m_point=m_reverse?0:n-2;
                m_reverse=!m_reverse;
                at<float>(this,0x6c)=m_reverse;
            }
            t=m_reverse?1:0;
            sub_01ca2b0(p);
        }
        break;
    default: return;
    }
    auto target=AdvanceAlongSegment(p,route);
    auto* parent=at<BoundFrame>(p,0xd0).GetParentSpace();
    auto& pos=at<Unk_Vec4>(this,0x40);
    pos=UnkQ_InvRotate(parent->m_rot.m,target.m-parent->m_pos.m);
    bool stop=(m_waitTime>0 && m_state==0) || (pad_18==1 && (U32)m_point==n-2 && t==1);
    U32 gait=patrolGait(route,m_point+m_reverse,field_28);
    Unk_NavMoveParams params{};
    params.m_00=1;
    params.m_04=gait;
    params.m_0c=!stop;
    sub_0869710(p,&pos,&params);
    if (debug) {
        char buf[128];
        static const char* const names[]={"walk","run","sprint"};
        snprintf(buf,sizeof(buf),"%s (%s)",gait<=2?names[gait]:"???",stop?"stop":"continue");
    }
}


// @func 0x001c9d90
bool Unk_Patrol::sub_01c9d90(Character* p)
{
    auto* behavior=at<Behavior*>(p,0xf00);
    auto* child=at<void*>(behavior,0x28);
    if (child && !(at<U32>(child,8)&2)) return true;
    if (m_paused) return false;
    behavior->DestroyChildBehavior((Unk_Npc*)p);
    if (auto* route=GetRoute()) {
        auto pos=at<BoundFrame>(p,0xd0).GetLocatorWs().m_pos;
        at<float>(this,0x6c)=sub_0787b80((Unk_CatmullRom*)route,&pos,-1,nullptr);
    }
    sub_01c8b80(p,GetRoute());
    sub_01c8d90(p);
    return true;
}


// @func 0x001c97a0
bool Unk_Patrol::sub_01c97a0(Character* p)
{
    if (m_paused) return false;
    auto* route=GetRoute();
    if (!route) return false;
    bool ok=true;
    if (sub_01cabc0(p)) {
        if (m_state==0) {
            sub_01c9f30(p);
            m_timer=0;
            if (m_paused) ok=false;
            else if (m_waitTime!=0) m_state=3;
            else sub_01c8d90(p);
        } else sub_01c8d90(p);
    } else if (sub_086b8b0(p).m_value/300.f>1) sub_01c8d90(p);
    else if (!sub_086b7d0((Unk_NavCharacter*)p) && !slot<bool>(slot<void*>(at<void*>(p,0x610),0x30),0x68)) {
        sub_01c8b80(p,GetRoute());
        sub_01c8d90(p);
    }
    auto pos=at<BoundFrame>(p,0xd0).GetLocatorWs().m_pos;
    sub_0785ea0(route);
    float routeT=sub_0787b80((Unk_CatmullRom*)route,&pos,-1,nullptr);
    auto param=sub_0786e20(route,routeT);
    sub_0786340(route,param.m_segment,param.m_t);
    param=sub_0786e20(route,routeT);
    at<Unk_CatmullRomParam>(this,0x60)=param;
    auto* info=sub_09f9630(anim(p));
    if (!info) return ok;
    U32 prev=sub_0785970(route,param.m_segment+(m_reverse?2:-1));
    U32 curr=sub_0785970(route,param.m_segment+m_reverse);
    U32 next=sub_0785970(route,param.m_segment+1);
    field_58=sub_078b780(route->m_pData,0x1af5251c,prev,1);
    field_50=sub_078b780(route->m_pData,0x1af5251c,curr,1);
    field_54=sub_078b780(route->m_pData,0x1af5251c,next,1);
    U32 gait=patrolGait(route,curr,field_28);
    if (gait!=patrolGait(route,next,field_28)) field_54=field_50;
    field_5c=patrolGait(route,prev,field_28)!=gait;
    float t=param.m_t;
    float from=field_50,to=field_54;
    if (field_5c) {
        if (t<.05f) { from=field_58; to=field_50; t/=.05f; }
        else t=(t-.05f)/.95f;
        t=__builtin_fminf(1,__builtin_fmaxf(0,t));
    }
    at<float>(info,0xa0)=(1-t)*from+t*to;
    return ok;
}


// @func 0x001cad80
bool Unk_Patrol::sub_01cad80(Character* p,const Unk_Vec4& pos,const Unk_Vec4& dir,BoundFrame* out)
{
    auto* route=(Unk_CatmullRom*)GetRoute();
    if (!route) return false;
    auto* nav=sub_08681a0(p);
    if (!nav) return false;
    sub_0785ea0(route);
    float start=sub_0787b80(route,&pos,-1,nullptr);
    Unk_ApSearchParams params{};
    params.m_pos=pos.m+dir.m*_mm_set1_ps(3);
    params.m_radius=3;
    params.m_yThreshold=2;
    params.field_18=1000;
    sub_08990b0(&params.m_hMesh,sub_08990d0((Unk_NavMeshHandle*)nav));
    params.field_38=~0u;
    params.field_3c=1;
    params.field_44=0xffbbbbbb;
    params.m_typeMask=1;
    Unk_ActionPack* packs[100];
    U32 count=sub_0885ef0(packs,100,&params);
    auto* ac=anim(p);
    auto* parent=at<BoundFrame>(p,0xd0).GetParentSpace();
    for (U32 i=0;i<count;i++) {
        auto* pack=packs[i];
        if (g_15761d0[0x25b]) at<BoundFrame>(pack,0x20).GetLocatorWs();
        auto local=slot<Unk_Vec4>(pack,0x88);
        Unk_Vec4 world=parent->m_pos.m+UnkQ_Rotate(parent->m_rot.m,local.m);
        float t=sub_0787b80(route,&world,-1,nullptr);
        if (m_reverse?t>start:t<start) continue;
        auto param=sub_0786e20(route,t);
        Unk_Vec4 point,side,tangent;
        EvaluateLocal(route,param.m_segment,param.m_t,&point,&side,&tangent);
        if (m_reverse) tangent=_mm_setzero_ps()-tangent.m;
        auto axis=unit(point.m-world.m,_mm_setzero_ps());
        float a=acosf(dot(axis,sub_0898e60(pack).m))*57.29578f;
        float b=acosf(dot(tangent.m,sub_0898be0(pack).m))*57.29578f;
        if (g_15761d0[0x25b]) {
            char buf[32];
            sprintf(buf,"%f, %f\n",(double)a,(double)b);
        }
        if (a<135 || b<135) continue;
        auto* controller=at<void*>(at<void*>(at<void*>(p,0x610),8),0x80);
        slot<void>(controller,0xa0,pack,out);
        auto ref=out->GetLocatorWs();
        Locator sampled;
        if (!sub_09dcc40(ac,at<U32>(out,0x90),&ref,&sampled,false)) continue;
        t=sub_0787b80(route,&sampled.m_pos,-1,nullptr);
        param=sub_0786e20(route,t);
        sub_0786340(route,param.m_segment,param.m_t);
        if (m_reverse?t>start:t<start) continue;
        if (nav->sub_089f900(sampled.m_pos)) continue;
        if (g_15761d0[0x25b]) out->GetLocatorWs();
        at<Unk_Vec4>(out,0x60)=UnkQ_InvRotate(parent->m_rot.m,sampled.m_pos.m-parent->m_pos.m);
        at<Unk_Vec4>(out,0x70)=UnkQ_Mul(UnkQ_Conj(parent->m_rot.m),sampled.m_rot.m);
        return true;
    }
    return false;
}
