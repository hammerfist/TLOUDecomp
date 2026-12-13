// TU 524, 0x514a90..0x516a75, 43 functions. No source path string.
// Between player aim and player-push-object-collision.cpp. ProcessPushEnemiesAway
// and MeleeSwarmed [N type records]. Tables 14bc7a8, 14bc948, 14bc990, 14bc9d8, 14bca48.
#include "unk/player-swarmed.h"

namespace {
using Away=ProcessPushEnemiesAway;
using Vec=Unk_Vec4;
template<typename T> T& at(void* p,size_t offset) {return *(T*)((U8*)p+offset);}
template<typename R,typename... A> R slot(void* p,size_t offset,A... a)
{
    return ((R(*)(void*,A...))(*(void***)p)[offset/8])(p,a...);
}
inline Character* actor(Away* p)
{
    return (Character*)Unk_ProcessFromHandle(at<Unk_ProcessHandleRec*>(p,0xe8),at<U32>(p,0xf0));
}
}

// @func 0x00514a90
void* sub_0514a90(void*,void* memory)
{
    if(!memory) memory=operator new(0x100);
    Away* p=new(memory) Away;
    at<U32>(p,0xe0)=0;
    at<U64>(p,0xe8)=0;
    at<U32>(p,0xf0)=0;
    return p;
}

// @func 0x00514af0
Unk_ProcessStateObj* sub_0514af0(const Unk_StateRecord* record,void*)
{
    auto* state=new Away::Waiting;
    state->m_pRecord=record;
    return state;
}

// @func 0x00514b20
void ProcessPushEnemiesAway::vf_180() {sub_0a802a0(this,&g_15f3e08);}

// @func 0x00514b30
Unk_ProcessStateObj* sub_0514b30(const Unk_StateRecord* record,void*)
{
    auto* state=new Away::Pushing;
    state->m_pRecord=record;
    return state;
}

// @func 0x00514b60
void ProcessPushEnemiesAway::vf_188() {sub_0a802a0(this,&g_15f3e28);}

// @func 0x00514b70
U32 sub_0514b70(Character* p)
{
    if(p) if(auto* control=sub_07dcc00(p))
        if(auto* layer=(Unk_AnimStateLayer*)sub_09fade0(control))
            if(auto* current=sub_09fbd30(layer)) return current->sub_09b6a20();
    return 0;
}

// @func 0x00514be0
Unk_ProcessStateObj* sub_0514be0(const Unk_StateRecord* record,void*)
{
    auto* state=new Unk_MeleeSwarmed;
    state->m_pRecord=record;
    state->frame=state->phase=0;
    return state;
}

// @func 0x00514c20
void sub_0514c20(Process* p) {sub_0a802a0(p,&g_15f3e48);}

// @func 0x005152a0 sym=_ZN22ProcessPushEnemiesAwayD1Ev
// @func 0x005152b0 sym=_ZN22ProcessPushEnemiesAwayD0Ev
ProcessPushEnemiesAway::~ProcessPushEnemiesAway() {}

// @func 0x005152d0
void ProcessPushEnemiesAway::vf_70() {vf_180();}

// @func 0x005152e0 sym=_ZN22ProcessPushEnemiesAway7WaitingD1Ev
// @func 0x005152f0 sym=_ZN22ProcessPushEnemiesAway7WaitingD0Ev
ProcessPushEnemiesAway::Waiting::~Waiting() {}

// @func 0x00515310
void ProcessPushEnemiesAway::Waiting::Update()
{
    auto* p=(Away*)m_pOwner;
    if(sub_0515370(p)) sub_0a7f5a0(p);
    else if(p->vf_b0().m_value>at<I32>(p,0xe0)) p->vf_188();
}

// @func 0x00515370
bool sub_0515370(Away* p)
{
    auto* owner=actor(p);
    if(!owner || !sub_0515430(p)) return true;
    auto* mode=at<void*>(owner,0x2640);
    return !mode || slot<int>(mode,0x18)!=0x12;
}

// @func 0x00515430
bool sub_0515430(Away* p)
{
    auto* owner=actor(p);
    bool a=sub_0a7f180(owner,0x9a3985af);
    bool b=sub_0a7f180(owner,0xf60bc7de);
    if(sub_0a7de90(owner)) return sub_0a7f1e0(owner,0xf60bc7de) && (a||b);
    return a||b;
}

// @func 0x00515510 sym=_ZN22ProcessPushEnemiesAway7PushingD1Ev
// @func 0x00515520 sym=_ZN22ProcessPushEnemiesAway7PushingD0Ev
ProcessPushEnemiesAway::Pushing::~Pushing() {}

// @func 0x00515540
void ProcessPushEnemiesAway::Pushing::Enter()
{
    auto* p=(Away*)m_pOwner;
    sub_0514c30(actor(p),(U8*)p+0xd0,2,1,180);
}

// @func 0x005155f0
void ProcessPushEnemiesAway::Pushing::Update()
{
    auto* p=(Away*)m_pOwner;
    if(sub_0515370(p)) sub_0a7f5a0(p);
    else sub_0514c30(actor(p),(U8*)p+0xd0,1.5f,1,90);
}

// @func 0x005164e0 sym=_ZN16Unk_MeleeSwarmedD1Ev
// @func 0x005164f0 sym=_ZN16Unk_MeleeSwarmedD0Ev
Unk_MeleeSwarmed::~Unk_MeleeSwarmed() {}

// @func 0x00516510
void Unk_MeleeSwarmed::Enter()
{
    auto* p=(Character*)m_pOwner;
    frame=at<U32>(p->field_b0,0x10);
    phase=1;
    sub_07be5c0((Unk_PlayerJoypad*)((U8*)p+0x1cb0),0x30765b5b);
    sub_04724c0((U8*)p+0x2528,0xf5fdd558);
    sub_07bec40(p,9);
    at<U16>(p,0x1018)=1;
    slot<void>(at<void*>(p,0x1088),0x1b8);
    slot<void>(at<void*>(p,0x11d8),0x50);
}

// @func 0x00516590
void Unk_MeleeSwarmed::Exit() {}



namespace {
using Ctrl=Unk_SwarmCtrl;
using History=Unk_SwarmHistory;
void setup(History& h,bool repeats)
{
    for(auto& e:h.storage) {e.frame=0;e.rec=nullptr;e.id=0;}
    h.first=h.next=h.count=0;
    h.data=h.storage;
    h.capacity=8;
    h.repeats=repeats;
}
void queueAction(Ctrl* c,U32 id,float blend)
{
    c->sub_07f4e80(0,true);
    c->CreateAction(0);
    auto* memory=operator new(0x48);
    auto* update=operator new(0x90);
    initPushUpdate(update,id,nullptr,2,blend,.2f);
    auto* move=(void***)operator new(8);
    *move=vt_014b92d0+2;
    auto* action=new(memory) Unk_14b9260(move);
    action->m_pUpdate=update;
    action->ValidatePointers();
    c->sub_07f4cd0(0,action);
}
}

// @func 0x00514bb0
Ctrl* sub_0514bb0() {return new Ctrl;}

// @func 0x005156c0 sym=_ZN13Unk_SwarmCtrlC1Ev
Unk_SwarmCtrl::Unk_SwarmCtrl()
{
    setup(uniqueHits,false);
    setup(hits,true);
    recovering=false;
    sub_003c350(event,1);
    *(void***)event=vt_014b3110+2;
    at<U32>(event,0x87c)=0;
    sub_05e2ff0(event+0x880);
    event[0x888]=0;
    event[0x889]&=0xc0;
}

// @func 0x005159a0 sym=_ZN13Unk_SwarmCtrlD1Ev
// @func 0x005159f0 sym=_ZN13Unk_SwarmCtrlD0Ev
Unk_SwarmCtrl::~Unk_SwarmCtrl() {sub_003c7e0(event);}

// @func 0x00515a40
void Unk_SwarmCtrl::vf_18(intptr_t delta,uintptr_t lo,uintptr_t hi)
{
    auto relocate=[&](History& h) {
        auto ptr=(uintptr_t)h.data;
        if(ptr && ptr>=lo && ptr<hi) h.data=(History::Entry*)(ptr+delta);
    };
    relocate(uniqueHits);
    relocate(hits);
    MoveActionController::vf_18(delta,lo,hi);
}

// @func 0x00515a90
void Unk_SwarmCtrl::vf_30()
{
    recovering=false;
    queueAction(this,0x5c5f4b8a,.2f);
}

// @func 0x00515b70
void Unk_SwarmCtrl::vf_38(const Vec& origin)
{
    Unk_SpawnInfo_14ed1f0 info(0xe06c55d6,m_pOwner);
    at<Process*>(&info,0x10)=m_pOwner;
    if(auto* p=sub_0a80bb0(&info,nullptr)) {
        at<Unk_ProcessHandleRec*>(p,0xe8)=m_pOwner?m_pOwner->m_pHandle:nullptr;
        at<U32>(p,0xf0)=m_pOwner?m_pOwner->field_8c:0;
        at<I32>(p,0xe0)=75;
        at<Vec>(p,0xd0)=origin;
    }
    queueAction(this,0x22056760,.2f);
}

// @func 0x00515d00
void Unk_SwarmCtrl::vf_40()
{
    recovering=true;
    slot<void>(at<void*>(m_pOwner,0x1100),0x58,.2f);
    queueAction(this,0x41c84248,.5f);
}

// @func 0x00516120
void Unk_SwarmCtrl::vf_50()
{
    auto* settings=g_15198f8.sub_0072830();
    if(settings && *(const I32*)(settings+0x48)>0) {
        at<I32>(event,0xb0)=*(const I32*)(settings+0x48);
        sub_003c800(event,m_pOwner?m_pOwner->m_pHandle:nullptr,m_pOwner?m_pOwner->field_8c:0);
    }
}

// @func 0x00516180
bool Unk_SwarmCtrl::vf_58() {return recovering;}

// @func 0x00516190
void sub_0516190(History* h,Character* p,const I32* frame)
{
    if(h->count && !h->repeats) {
        auto& last=h->data[(h->first+h->count-1)%h->capacity];
        if(Unk_ProcessFromHandle(last.rec,last.id)==p) {
            last.frame=*frame;
            return;
        }
    }
    if(h->count==h->capacity) {
        --h->count;
        if(++h->first>=h->capacity) h->first-=h->capacity;
    }
    auto& e=h->data[h->next];
    ++h->count;
    if(++h->next==h->capacity) h->next=0;
    e.frame=*frame;
    e.rec=p?p->m_pHandle:nullptr;
    e.id=p?p->field_8c:0;
}

// @func 0x00516320
void* sub_0516320(void* dest,void* src)
{
    auto copy=[&](int offset,int bytes) {
        __builtin_memcpy((U8*)dest+offset,(U8*)src+offset,bytes);
    };
    copy(8,12);
    copy(0x20,4);
    at<BoundFrame>(dest,0x30)=at<BoundFrame>(src,0x30);
    copy(0x90,12);
    at<U8>(dest,0x9c)=(at<U8>(dest,0x9c)&~3)|(at<U8>(src,0x9c)&3);
    copy(0xa0,8);
    copy(0xb0,8);
    for(int i=0;i<24;++i) copy(0xc0+0x50*i,0x4c);
    copy(0x840,4);
    copy(0x850,0x29);
    return dest;
}



namespace {
inline float horizontal(__m128 v)
{
    auto sq=v*v;
    return UnkV_SafeSqrt(UnkV_Splat0(sq)+UnkV_Splat2(sq))[0];
}
inline bool recent(History& history,void* config,Character* p)
{
    if(!config) return false;
    int index=history.count-at<int>(config,0);
    if(index<0) return false;
    auto& e=history.data[(index+history.first)%history.capacity];
    return at<float>(config,4)>=(at<I32>(p->field_b0,0x10)-e.frame)/300.f;
}
}

// @func 0x00515e10
bool Unk_SwarmCtrl::vf_48(void* incoming)
{
    if(sub_0a7f180(m_pOwner,0x9a3985af)) return false;
    if(sub_0a7f180(m_pOwner,0xf60bc7de)) {
        auto* mode=at<void*>(m_pOwner,0x2640);
        if(mode && slot<int>(mode,0x18)==0x12) return false;
    }
    if(g_15f5110[0x2f2] || g_15f5110[0x2f3] || sub_049e590(m_pOwner)) return false;
    auto* npc=sub_0095ba0(Unk_ProcessFromHandle(at<Unk_ProcessHandleRec*>(incoming,8),at<U32>(incoming,0x10)));
    if(!npc || at<U32>(npc,0x1064)!=0xcd977690) return false;
    I32 now=at<I32>(m_pOwner->field_b0,0x10);
    sub_0516190(&uniqueHits,npc,&now);
    sub_0516190(&hits,npc,&now);
    auto* action=slot<void*>(m_pOwner,0x7f8);
    if(action && sub_05d51c0(action) && sub_05d51e0(action)) return false;
    auto* all=LookupPointerOrDefault(0x84d844e1,nullptr);
    auto* distinct=LookupPointerOrDefault(0xb90d6505,nullptr);
    bool trigger=recent(hits,all,m_pOwner);
    if(!recent(uniqueHits,distinct,m_pOwner) && !trigger) return false;
    sub_0516320(event,incoming);
    at<U32>(event,0x87c)=at<U32>(incoming,0x87c);
    at<U16>(event,0x888)=at<U16>(incoming,0x888);
    at<U64>(event,0x880)=at<U64>(incoming,0x880);
    vf_30();
    return true;
}

// @func 0x005165a0
void Unk_MeleeSwarmed::Update()
{
    auto* p=(Character*)m_pOwner;
    auto* manager=(Unk_NdMessageManager*)g_15ffd10;
    if(phase==1 && I32(at<U32>(p->field_b0,0x10)-frame)>=151) {
        Unk_NdMessage msg={};
        if(sub_0844430(manager,0x69a6c6e8,&msg) && msg.m_count) {
            sub_0841560(manager,0x69a6c6e8);
            phase=0;
        } else phase=2;
    }
    if(phase==2 && I32(at<U32>(p->field_b0,0x10)-frame)>=1201) {
        phase=0;
        sub_0841560(manager,0xf49300a7);
    }
    auto* pad=(Unk_PlayerJoypad*)((U8*)p+0x1cb0);
    if(sub_07be4e0(pad,0x30765b5b,false) && sub_07be490(pad,0)>0) {
        Vec dir=sub_07be3d0(pad,0);
        slot<void>(at<void*>(p,0x11d8),0x38,&dir);
        slot<void>(p,0xac0);
    } else if(sub_04ad700(p)) {
        slot<void>(p,0xa90);
    } else if(sub_0516770(this)) {
        void* camera=g_158ad80;
        U64 params=0x20000003cULL;
        sub_028c780(at<U32>(m_pOwner,0x27d4),&camera,0,&params,nullptr);
    } else {
        slot<void>(at<void*>(p,0x11d8),0x40);
        slot<void>(p,0xac0);
    }
    sub_054ca70(this);
}

// @func 0x00516770
bool sub_0516770(Unk_MeleeSwarmed* s)
{
    auto* p=(Character*)s->m_pOwner;
    Unk_NpcManagerAccess access;
    int count=access.m_pMgr->m_numNpc;
    auto pos=p->m_boundFrame.GetLocatorWs().m_pos.m;
    for(int i=0;i<count;++i) {
        auto* npc=(Character*)sub_00c9250(access.m_pMgr,i);
        if(!npc || slot<bool>(npc,0x6c0)) continue;
        if(!g_1645f10.sub_07ce550(at<U8>(npc,0x178),at<U8>(p,0x178))) continue;
        if(horizontal(npc->m_boundFrame.GetLocatorWs().m_pos.m-pos)<2.5f) return true;
    }
    return false;
}

// @func 0x00514c30
void sub_0514c30(Character* p,void* input,float radius,float height,float degrees)
{
    auto origin=p->m_boundFrame.GetLocatorWs().m_pos.m;
    float cutoff=__builtin_cosf(degrees*0.01745329252f);
    auto forward=((Vec*)input)->m;
    Unk_NpcManagerAccess access;
    int count=access.m_pMgr->m_numNpc;
    forward=UnkV_NormalizeOr(forward,UnkV_Dot3(forward,forward),_mm_setr_ps(0,0,1,0));
    for(int i=0;i<count;i++) {
        auto* npc=(Character*)sub_00c9250(access.m_pMgr,i);
        if(!npc || npc==p) continue;
        auto delta=npc->m_boundFrame.GetLocatorWs().m_pos.m-origin;
        if(!(horizontal(delta)<=radius && __builtin_fabsf(delta[1])<=height)) continue;
        auto dir=UnkV_NormalizeOr(delta,UnkV_Dot3(delta,delta),forward);
        if(!(cutoff<=UnkV_Dot3(forward,dir)[0]) || sub_0514b70(npc)==0x9a286acf) continue;
        alignas(16) U8 event[0x880];
        sub_003c350(event,3);
        *(void***)event=vt_014bcaf0+2;
        auto* source=GetPlayer(0);
        at<Unk_ProcessHandleRec*>(event,8)=source?source->m_pHandle:nullptr;
        at<U32>(event,0x10)=source?source->field_8c:0;
        auto flat=_mm_blend_ps(_mm_setzero_ps(),delta,5);
        auto push=UnkV_NormalizeOr(flat,UnkV_Dot3(flat,flat),_mm_setzero_ps());
        auto axis=((Vec*)input)->m;
        if(UnkV_Dot3(push,axis)[0]>=.707f) {
            float side=push[0]*axis[2]-push[2]*axis[0];
            float angle=(side>=0?1.f:-1.f)*.3926990817f;
            auto q=_mm_setr_ps(0,__builtin_sinf(angle),0,__builtin_cosf(angle));
            q*=UnkV_RsqrtNR(UnkV_Dot4(q,q));
            push=rotate490(axis,q);
        }
        at<Vec>(event,0xd0)=push;
        sub_003c800(event,npc->m_pHandle,npc->field_8c);
        sub_003c7e0(event);
    }
}

// @func 0x00516920 sym=_ZN14Unk_SwarmEventD1Ev
// @func 0x00516930 sym=_ZN14Unk_SwarmEventD0Ev
Unk_SwarmEvent::~Unk_SwarmEvent() {sub_003c7e0(this);}

// @func 0x00516950
void sub_0516950()
{
    g_15f3d70=0;
    const char* type="ProcessPushEnemiesAway";
    U32 id=StringToStringId(type,true);
    U32 parent=StringToStringId("Process",true);
    sub_0beb8e0(&g_15f3d78,(void*)type,id,sub_0514a90,0x10000,parent);
    __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_15f3d78,g_1520448);
    sub_001b9a0(&g_15f3e08,type,"Waiting",sub_0514af0,StringToStringId("Waiting",true),6);
    sub_001b9a0(&g_15f3e28,type,"Pushing",sub_0514b30,StringToStringId("Pushing",true),6);
    sub_001b9a0(&g_15f3e48,"Player","MeleeSwarmed",sub_0514be0,StringToStringId("MeleeSwarmed",true),6);
}
