// Skill FSM helpers for game/ai/skill, reconstructed by pending1.
// Not an original header. INFERRED field names and virtual call signatures.
// Offsets are relative to the owning object. See 0x2423a0 and 0x242790.
#pragma once
#include "unk/assert.h"
#include "unk/game-skill.h"
#include "unk/process.h"
#include "unk/game-object.h"
#include "unk/anim-layer.h"
#include "unk/ailib.h"
#include "unk/behavior.h"
#include "unk/game-ai.h"
#include "unk/behavior-params.h"
#include "unk/ai-controller.h"
#include "unk/gamelib-script.h"
#include <string.h>

void* operator new(size_t);
void sub_02326e0(void*,I32);
void sub_01d90c0(void*);
namespace Unk_SkillDetail {
template<class T> inline T& at(void* p,int offset) { return *(T*)((char*)p+offset); }
template<class R,class...A> inline R slot(void* p,int offset,A...args) {
    return at<R(*)(void*,A...)>(*(void**)p,offset)(p,args...);
}
inline Character* chr(Unk_Npc* n) { return Unk_NpcAsCharacter(n); }
inline Behavior* runner(Unk_Npc* n) { return at<Behavior*>(n,0xf00); }
inline Behavior* child(Unk_Npc* n) { return runner(n)->m_pChildBehavior; }
inline bool finished(Behavior* b) {
    if (!b) return false;
    U32 status=at<U32>(b,8)&3;   // 2-bit status: 2 and 3 are the finished values [V 0x26e524]
    return status==2 || status==3;
}
inline int ticks(Unk_Npc* n) { return at<I32>(at<void*>(n,0xb0),0x10); }
inline int now() { return ticks((Unk_Npc*)GetContextProcess()); }
inline void* config(Unk_Npc* n) {
    RECON_ASSERT(at<void*>(n,0xf30),"m_pConfiguration",".\\game/ai/agent/npc.h","GetConfiguration",0x303);
    return at<void*>(n,0xf30);
}
inline void overlay(Unk_Npc* n,const char* category,const char* value) {
    auto id=sub_0108c90(slot<const char*>(n,0xa80),category,value);
    auto anim=sub_07dcc00((NdGameObject*)n);
    at<Unk_AnimOverlays*>(anim,0x48)->sub_09ee180(id,false);
}
inline void transition(Unk_Skill* skill,const Unk_SkillStateDesc& desc) {
    skill->m_fsm.SetupNextState((const Unk_FsmStateDesc*)&desc,nullptr,0);
}
inline const char* stateName(Unk_Skill* skill,const char* fallback) {
    auto st=skill->m_fsm.m_pState;
    auto name=st?((const Unk_SkillStateDesc*)st->field_10)->m_name:nullptr;
    return name?name:fallback;
}
inline void assignPost(Unk_Npc* n,const Unk_AiPostRef& post) {
    Unk_AiPostRef copy;
    sub_06da320(&copy,&post);
    sub_00c2630(chr(n),&copy);
}
inline void moveTo(Unk_Npc* n,BehaviorMoveTo::Params& params) {
    runner(n)->sub_010df00(n);
    auto b=new BehaviorMoveTo(&params);
    runner(n)->ChangeChildBehavior(n,b);
}
}

#include "unk/ai-coordinator.h"
#ifndef UNK_HASHTABLE_H_FILE
#define UNK_HASHTABLE_H_FILE "../../shared/src\\corelib/containers/hashtable.h"
#endif
#include "unk/common-audio.h"
struct Unk_156a488_target;
extern Unk_156a488_target* g_156a488;
bool sub_00a47d0(Unk_Npc*);
bool sub_00a47e0(Unk_Npc*);
namespace Unk_SkillDetail {
inline Process* resolve(void* record,int offset) {
    return Unk_ProcessFromHandle(at<Unk_ProcessHandleRec*>(record,offset),at<U32>(record,offset+8));
}
inline void dialogue(Unk_Npc* n,U32 id) {
    NpcAndNearestAlly selector(chr(n),0,0,0);
    sub_00173a0(g_1565d90,id,&selector,nullptr,nullptr);
}
}

#include "unk/nav.h"
#include "unk/region.h"
void* sub_06bf260(U32);
void* sub_06c1070(void*);

Unk_AiEntity* UpdateCurrentEntity(Unk_Npc*,bool);
void sub_0135bc0(Unk_Npc*,const char*);
bool sub_01373f0(Unk_Npc*,const I32*);
const Unk_AiPostRef* sub_00c2720(Unk_Npc*);
const Unk_ActionPack* sub_06daae0(const Unk_AiPostRef*);
Unk_Vec4 sub_06da8a0(const Unk_AiPostRef*);
Unk_Vec4 sub_02118a0(const Unk_AiEntity*,const Unk_Vec4&);
namespace Unk_SkillDetail {
inline float distanceSq(Unk_Npc* n,Unk_Vec4 p) {
    auto d=at<Unk_Vec4>(n,0x110).m-p.m;
    return UnkV_Dot3(d,d)[0];
}
inline bool recent(Unk_Npc* n,int interval) {
    return (at<U8>(n,0x452d)&2) || sub_01373f0(n,&interval);
}
}

#include "unk/script.h"
bool sub_009a490(Unk_Npc*,I32);
void sub_0237d80(Character*,I32,U32,void*);
void sub_0414680(void*);
float sub_04151c0(void*);
float sub_0414df0(void*);
bool sub_0414dd0(void*);
bool sub_0415070(void*);
void sub_0414900(void*,Character*);
const void* sub_04147f0(const void*);
const Unk_ProcessHandle* sub_03f5870(void*,U32);

bool sub_0135870(Unk_Npc*);
void sub_0137210(Unk_Npc*);

void sub_021eee0(void*,AiThreatGroup*);

#include "unk/state-script.h"
bool sub_01df0c0(Coordinator*,Character*);
void sub_021ef50(void*);
void sub_009e330(Unk_Npc*);
void sub_00c25d0(Unk_Npc*);
bool sub_024ec50(Unk_Npc*);
namespace Unk_SkillDetail {
inline bool specialTarget(Unk_AiEntity* e) {
    if (!resolve(e,0x38)) return false;
    auto p=Unk_ProcessFromHandleNoCheck(at<Unk_ProcessHandleRec*>(e,0x38));
    U32 bit=at<U32>(&g_15790d0,0x14);
    return (at<U64>(at<void*>(p,0x38),0x20+8*(bit>>6))>>(bit&63))&1;
}
inline bool specialCombat(Unk_Npc* n) {
    return at<U8>((void*)GetCombatParams(chr(n)),0x15) || at<U8>((void*)GetCombatParams(chr(n)),0x16);
}
inline int controlAge(Unk_Npc* n) {
    auto clock=at<void*>(n,0xb0);
    auto controller=slot<void*>(at<void*>(n,0x610),0x60);
    return at<int>(clock,0x10)-slot<Unk_AiFrame>(controller,0x118).m_value;
}
inline bool assignRole7(Unk_Npc* n,Coordinator* group,Unk_AiEntity* e) {
    if (!group || !sub_020d100(e)) return false;
    I32 time=0xc0000000;
    if (slot<I32>(group,0x70,n,7,&time)!=1) return false;
    group->sub_01e3080(chr(n),7);
    return true;
}
}

bool sub_086b810(const Unk_NavCharacter*);
void* sub_00ac0e0(Process*);
bool sub_0138050(Unk_Npc*,float,float);
bool sub_0137fd0(Unk_Npc*,U32,U32);
bool sub_0137fb0(Unk_Npc*);
namespace Unk_SkillDetail {
inline bool active(Unk_Npc* n,U32 type) {
    auto b=child(n);
    return b && sub_0bebb00(at<void*>(b,0x18),type) && !finished(b);
}
template<class B> inline void startChild(Unk_Npc* n,typename B::Params& params) {
    runner(n)->sub_010df00(n);
    auto b=new B(&params);
    runner(n)->ChangeChildBehavior(n,b);
}
inline bool silent(Unk_Npc* n) { return slot<bool>(slot<void*>(n,0x370),0xd8); }
}

#include "unk/behavior-controller.h"
void sub_0135c20(Unk_Npc*,const char*);
void sub_00b18f0(Unk_Npc*,I32);
int sub_0137760(Unk_Npc*,Unk_AiEntity*,const int*);
namespace Unk_SkillDetail {
inline void* sleepController(Unk_Npc* n) { return at<void*>(at<void*>(at<void*>(n,0x610),8),0xa0); }
inline void mode(Unk_Npc* n,U32 value) { at<U32>(at<void*>(n,0xf18),0x840)=value; }
inline bool inState(Unk_Skill* s,U32 id) {
    auto state=s->m_fsm.m_pState;
    return state && at<U32>((void*)state->field_10,0x10)==id;
}
inline void notify(Unk_Npc* n,U32 id) {
    // The boxed values are built field by field: +0x08 is never written, and the actor id
    // is a 32-bit store to the low word of the value [V 0x272292..0x2722c6].
    U32 actorId=at<U32>(n,0xa8);
    Unk_BoxedValue actor,a,b,c;
    actor.m_type=3;
    a.m_type=0; b.m_type=0; c.m_type=0;
    a.m_value=0; b.m_value=0; c.m_value=0;
    at<U32>(&actor,0)=actorId;
    sub_0777390(&g_1642b90,id,&actor,&a,&b,&c);
}
}

void sub_06d1f90(Unk_Npc*,const Unk_Vec4*,float);
void sub_019d870(void*,float);
float sub_019f670(void*);
namespace Unk_SkillDetail {
inline void* ctrl8(Unk_Npc* n) { return at<void*>(at<void*>(at<void*>(n,0x610),8),8); }
inline void answer(Unk_Event* event,bool value) {
    at<U8>(&event->m_response,0)=value;
    event->m_response.m_type=1;
}
inline void forward(Unk_Npc* n,Unk_Event* event) {
    if (auto b=child(n)) slot<void>(b,0x20,n,event);
}
inline Unk_Vec4 position(void* p) { return at<BoundFrame>(p,0xd0).GetLocatorWs().m_pos; }
}

bool sub_00ade70(Unk_Npc*);
bool sub_01de680(Coordinator*,Unk_ProcessHandle);
bool sub_01df730(Coordinator*);
bool sub_01be290(void*,U32);
bool sub_00a1120(Unk_Npc*);
namespace Unk_SkillDetail {
inline Coordinator* groupOf(Unk_Npc* n) { return at<Coordinator*>(n,0xec0); }
inline AiThreatGroup* threats(Unk_Npc* n) { return sub_021de90(at<void*>(n,0xf40)); }
inline U8 combatByte(Unk_Npc* n,I32 offset) { return at<U8>((void*)GetCombatParams(chr(n)),offset); }
inline I32 combatInt(Unk_Npc* n,I32 offset) { return at<I32>((void*)GetCombatParams(chr(n)),offset); }
inline Unk_Vec4 predicted(Unk_AiEntity* e) { return sub_020b6c0(e,sub_020cc60(e)); }
inline bool missingPost(Unk_Npc* n,I32 selector) {
    if (!sub_00c2390(chr(n),selector)) return false;
    auto post=GetAssignedPost(chr(n),selector);
    return !sub_06dab00(&post);
}
inline bool request(Coordinator* group,Unk_Npc* n,I32 role) {
    I32 time=0xc0000000;
    return slot<I32>(group,0x70,n,role,&time)==1;
}
inline void endRole(Unk_Npc* n,I32 role) {
    runner(n)->DestroyChildBehavior(n);
    if (auto group=groupOf(n)) group->sub_01e3100(chr(n),role);
}
inline Unk_Vec4 localPost(Unk_Npc* n,const Unk_AiPostRef& post) {
    auto parent=at<BoundFrame>(n,0xd0).GetParentSpace();
    return UnkQ_InvRotate(parent->m_rot.m,sub_06da820(&post).m-parent->m_pos.m);
}
inline void resetView(Unk_Npc* n) {
    float angles[]={-45,20,85,45,-15};
    slot<void>(n,0x778,angles);
}
}

#include "unk/facts.h"
extern ConversationHandle g_16207d0;
bool sub_009f640(Character*);
bool sub_00b19d0(Process*,U32);
Unk_AiFrame sub_00b1630(Unk_Npc*);
void* sub_00c4330();
namespace Unk_SkillDetail {
inline float horizontalSq(Unk_AiEntity* e) {
    auto p=sub_020cc60(e);
    auto d=p.m-position(resolve(e,0x10)).m;
    return d[0]*d[0]+d[2]*d[2];
}
inline float lengthFromSq(float sq) {
    return sq>=1.e-30f?sq*UnkV_RsqrtNR(_mm_set1_ps(sq))[0]:0.f;
}
inline void updateController(Unk_Npc* n) {
    if (!slot<bool>(n,0x748) || !combatByte(n,0x18)) return;
    auto ctrl=at<void*>(n,0x610);
    if (!ctrl) return;
    if (auto sub=slot<void*>(ctrl,0x40)) {
        slot<void>(sub,0xa8,0,0,1);
        sub_01be290(at<void*>(n,0xf28),0x226d348e);
        slot<void>(sub,0x90,1);
    }
}
}

float sub_00bb0f0(Unk_Npc*);
bool sub_00c14a0(Character*);
bool sub_00a0760(Unk_Npc*);
void sub_00af940(Character*,bool,bool);
