// t1ps4/src/game/ai/reaction/hit-reaction.cpp (TU 263, 0x235f40..0x237dd8, 5 functions).
// Reconstruction by opus-night.  Path from the assert file string (function 'DoHitReaction',
// expression 'false', with 'Unknown attack type %d').
//
// NPC hit reactions.  sub_0237800 computes the NPC's hit-reaction state bits (decoded by the debug
// formatter sub_0235f40: 0x1 additive-only, 0x2 spawning, 0x4 normal, ... 0x100000 turret,
// 0x8000000 melee-down); sub_02379a0 builds a hit-reaction request from a hit (file-local view
// Unk_HitInfo) and hands it to the NPC's hit-reaction controller (npc +0x610 slot +0x60, slot
// +0x88); sub_0237d80 forwards to that controller's slot +0xb0.
//
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "unk/process.h"           // Process, Unk_ProcessFromHandle
#include "unk/bound-frame.h"
#include "unk/simd-vec.h"
#include "unk/game-object.h"       // Character, sub_07dcc00, sub_07bf8f0, sub_0870fc0
#include "unk/game-ai.h"           // g_15761d0
#include "unk/ai-controller.h"     // Unk_NavCharacter, sub_0869260, sub_08692f0
#include "unk/nav.h"               // Unk_ActionPack, CinematicActionPack
#include "unk/anim-layer.h"        // sub_09fa100
#include "unk/gamelib-anim.h"      // sub_09f9630
#include "unk/game-player.h"       // sub_05edb80

template <typename Fn>
static inline Fn Unk_Slot(const void* p, size_t offset)
{
    return (*(Fn* const*)p)[offset / sizeof(void*)];
}
template <typename T>
static inline T Unk_At(const void* p, size_t offset)
{
    return *(const T*)((const U8*)p + offset);
}

// The NPC's controller holder at +0x610 (polymorphic; slots +0x38 locomotion [I], +0x40, +0x58,
// +0x60 hit-reaction controller [I]; +0x08 a block of sub-controllers).  File-local access only.
static inline void* Unk_Controllers(const Character* pNpc) { return Unk_At<void*>(pNpc, 0x610); }
static inline void* Unk_CtrlCall(void* pObj, size_t slot)
{
    return Unk_Slot<void* (*)(void*)>(pObj, slot)(pObj);
}
// Slot +0x80 of a sub-controller: its hit-reaction state bits [I].
static inline U32 Unk_CtrlStateBits(void* pObj)
{
    return Unk_Slot<U32 (*)(void*)>(pObj, 0x80)(pObj);
}

// A hit (file-local view [I]; built by the caller 0xa2e50 in npc.cpp).
struct Unk_HitInfo
{
    U8                    pad_00[8];
    Unk_ProcessHandleRec* m_pAttackerRec;   // +0x08 [V 0x237a0a] attacker handle
    U32                   m_attackerId;     // +0x10 [V]
    U8                    pad_14[0x90];
    I32                   m_a4;             // +0xa4 [V] non-zero: no request
    U8                    pad_a8[0x18];
    Unk_Vec4              m_c0;             // +0xc0 [V] copied to the request
    Unk_Vec4              m_dir;            // +0xd0 [V] normalised into the request
    U8                    pad_e0[0x800];
    I32                   m_8e0;            // +0x8e0 [V] 1, 2, 3 -> request bits 2, 4, 8
    U8                    pad_8e4[0xd0];
    U8                    m_9b4;            // +0x9b4 [V] bit 0 -> request +0x45
};

// The request passed to the controller's slot +0x88 (0x60 bytes, zeroed). [V 0x237aa7]
struct Unk_HitReactionRequest
{
    U16      m_flags;      // +0x00 [V]
    U8       pad_02[0xe];
    Unk_Vec4 m_dir;        // +0x10 [V] hit direction, (1,0,0,0) when degenerate
    Unk_Vec4 m_20;         // +0x20 [V] Unk_HitInfo::m_c0
    float    m_30;         // +0x30 [V] same value as m_34
    float    m_34;         // +0x34 [V]
    float    m_distance;   // +0x38 [V] distance to the attacker, -1 without one
    U32      m_stateBits;  // +0x3c [V] sub_0237800
    U8       pad_40[4];
    bool     m_44;         // +0x44 [V] 1
    bool     m_45;         // +0x45 [V]
    U8       pad_46[0x1a];
};

// @func 0x00235f40
// Debug text of the state bits ("npc state: " plus one word per bit); built in a local buffer
// and dropped (the print is compiled out).  The first argument is unused.  sprintf with the
// buffer as both target and argument, as in the original.
void sub_0235f40(Character* pNpc, U32 bits)
{
    char text[0x100];
    __builtin_memcpy(text, "npc state: ", 12);
    if (bits & 0x1) sprintf(text, "%s additive-only", text);
    if (bits & 0x2) sprintf(text, "%s spawning", text);
    if (bits & 0x4) sprintf(text, "%s normal", text);
    if (bits & 0x8) sprintf(text, "%s moving", text);
    if (bits & 0x10) sprintf(text, "%s walking", text);
    if (bits & 0x20) sprintf(text, "%s running", text);
    if (bits & 0x40) sprintf(text, "%s sprinting", text);
    if (bits & 0x80) sprintf(text, "%s cover-high-left", text);
    if (bits & 0x100) sprintf(text, "%s cover-high-right", text);
    if (bits & 0x200) sprintf(text, "%s cover-low-left", text);
    if (bits & 0x400) sprintf(text, "%s cover-low-right", text);
    if (bits & 0x800) sprintf(text, "%s cover-high-left-aim", text);
    if (bits & 0x1000) sprintf(text, "%s cover-high-right-aim", text);
    if (bits & 0x2000) sprintf(text, "%s cover-low-left-aim", text);
    if (bits & 0x4000) sprintf(text, "%s cover-low-right-aim", text);
    if (bits & 0x8000) sprintf(text, "%s cover-high-left-hide", text);
    if (bits & 0x10000) sprintf(text, "%s cover-high-right-hide", text);
    if (bits & 0x20000) sprintf(text, "%s cover-low-left-hide", text);
    if (bits & 0x40000) sprintf(text, "%s cover-low-right-hide", text);
    if (bits & 0x80000) sprintf(text, "%s climbing", text);
    if (bits & 0x100000) sprintf(text, "%s turret", text);
    if (bits & 0x400000) sprintf(text, "%s armor", text);
    if (bits & 0x800000) sprintf(text, "%s armor-destroyed", text);
    if (bits & 0x1000000) sprintf(text, "%s armor-master-destroyed", text);
    if (bits & 0x200000) sprintf(text, "%s combat-wildfire", text);
    if (bits & 0x8000000) sprintf(text, "%s melee-down", text);
}

// @func 0x00237800
// The NPC's hit-reaction state bits (see sub_0235f40): 0 without the controllers or the
// locomotion controller; 2 when slot +0x9c0; in the action-pack states (sub_08692f0) from the
// controller's +0x58 sub-controller (sub_0869260) or the action pack's type (cinematic: 4 when
// its def's +0x18 is set, turret: 0x100000, 0xac710204: 1 or 4 by slot +0x6c0, 0xac710200: from
// the sub-controller +8 -> +8); else from the +8 sub-controllers +0x60 / +0xa0 or the locomotion
// controller.  0x8000000 overrides everything when sub_05edb80.
U32 sub_0237800(Character* pNpc)
{
    sub_09fa100(sub_07dcc00(pNpc), 0x7339d08c);   // result unused
    Unk_CtrlCall(Unk_Controllers(pNpc), 0x60);     // result unused
    void* pCtrls = Unk_Controllers(pNpc);
    if (pCtrls == NULL)
        return 0;
    void* pLoco = Unk_CtrlCall(pCtrls, 0x38);
    if (pLoco == NULL)
        return 0;
    void* pSub = Unk_At<void*>(pCtrls, 8);
    void* pSub60 = Unk_At<void*>(pSub, 0x60);
    void* pSubA0 = Unk_At<void*>(pSub, 0xa0);

    U32 bits;
    if (Unk_Slot<bool (*)(Character*)>(pNpc, 0x9c0)(pNpc)) {
        bits = 2;
    } else if (sub_08692f0((const Unk_NavCharacter*)pNpc)) {
        if (sub_0869260((const Unk_NavCharacter*)pNpc)) {
            bits = Unk_CtrlStateBits(Unk_CtrlCall(pCtrls, 0x58));
        } else {
            const Unk_ActionPack* pAp = Unk_Slot<const Unk_ActionPack* (*)(Character*)>(pNpc, 0x850)(pNpc);
            bits = 1;
            if (pAp) {
                // Q14: 0xac710200 tested first: its body is laid out right after the compare chain (0x237923).
                U32 type = pAp->m_type;
                if (type == 0xac710200) {
                    bits = Unk_CtrlStateBits(Unk_At<void*>(Unk_At<void*>(pCtrls, 8), 8));
                } else if (type == 0xac710204) {
                    bits = Unk_Slot<bool (*)(Character*)>(pNpc, 0x6c0)(pNpc) * 3 + 1;
                } else if (type == 0xac710203) {
                    bits = 0x100000;
                } else if (type == 0xac710202) {
                    bits = 1;
                    if (Unk_At<U8>(((const CinematicActionPack*)pAp)->GetDef(), 0x18))
                        bits = 4;
                }
            }
        }
    } else if (pSub60 && sub_07bf8f0(pNpc)) {
        bits = Unk_CtrlStateBits(pSub60);
    } else if (pSubA0 && (bits = Unk_CtrlStateBits(pSubA0)) != 0) {
    } else {
        bits = Unk_CtrlStateBits(pLoco);
    }
    return sub_05edb80((Process*)pNpc) ? 0x8000000 : bits;
}

// @func 0x002379a0
// Start a hit reaction for pHit.  True at once when sub_0870fc0; without m_a4 the sub-controller
// +8 -> +0x18 (slot +0xb8) must accept the attacker first.  The request carries the flags from
// m_8e0, the normalised hit direction, m_c0, the distance to the attacker, a blend value (1 without
// npc +0x1040; else by g_15761d0 dword +0xcc: 1 -> slot +0x108 of npc +0x3e8, 4 -> 0.1, other ->
// 0.9) and the state bits.  False when m_a4 is set (after building part of the request).
bool sub_02379a0(Character* pNpc, const Unk_HitInfo* pHit)
{
    void* pHitCtrl = Unk_CtrlCall(Unk_Controllers(pNpc), 0x60);
    sub_09f9630(sub_07dcc00(pNpc));   // result unused
    if (sub_0870fc0((Process*)pNpc))
        return true;

    if (pHit->m_a4 == 0) {
        void* pCtrl = Unk_At<void*>(Unk_At<void*>(Unk_Controllers(pNpc), 8), 0x18);
        if (!Unk_Slot<bool (*)(void*, Process*, I32)>(pCtrl, 0xb8)(
                pCtrl, Unk_ProcessFromHandle(pHit->m_pAttackerRec, pHit->m_attackerId), 0))
            return false;
    }

    Unk_HitReactionRequest req = Unk_HitReactionRequest();
    req.m_distance = -1.0f;
    if (Process* pAttacker = Unk_ProcessFromHandle(pHit->m_pAttackerRec, pHit->m_attackerId)) {
        Unk_Vec4 attackerPos = ((Character*)pAttacker)->m_boundFrame.GetLocatorWs().m_pos;
        Unk_Vec4 npcPos = pNpc->m_boundFrame.GetLocatorWs().m_pos;
        __m128 d = _mm_sub_ps(npcPos.m, attackerPos.m);
        req.m_distance = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d, d)));
    }
    if (pHit->m_a4 != 0)
        return false;

    __m128 dir = pHit->m_dir.m;
    req.m_dir = UnkV_NormalizeOr(dir, UnkV_Dot3(dir, dir), _mm_set_ss(1.0f));
    req.m_20 = pHit->m_c0;
    req.m_45 = pHit->m_9b4 & 1;
    float blend;
    if (Unk_At<void*>(pNpc, 0x1040) == NULL) {
        blend = 1.0f;
    } else {
        I32 mode = Unk_At<I32>(g_15761d0, 0xcc);
        if (mode == 1) {
            void* pObj = Unk_At<void*>(pNpc, 0x3e8);
            blend = Unk_Slot<float (*)(void*)>(pObj, 0x108)(pObj);
        } else if (mode == 4) {
            blend = 0.1f;
        } else {
            blend = 0.9f;
        }
    }
    req.m_34 = blend;
    req.m_30 = blend;
    switch (pHit->m_8e0) {
    case 1: req.m_flags = 2; break;
    case 2: req.m_flags = 4; break;
    case 3: req.m_flags = 8; break;
    }
    U32 bits = sub_0237800(pNpc);
    req.m_stateBits = bits;
    req.m_44 = true;
    sub_0235f40(pNpc, bits);
    return Unk_Slot<bool (*)(void*, Unk_HitReactionRequest*)>(pHitCtrl, 0x88)(pHitCtrl, &req);
}

// @func 0x00237d80
// Slot +0xf8 of the controllers' +0x40 object (result unused), then slot +0xb0 of the hit-reaction
// controller with (id, p).  The second argument is unused.  Callers 0xa1e40, 0x24b540
// (0x76e465f6, NULL).
void sub_0237d80(Character* pNpc, I32 unused, U32 id, void* p)
{
    void* pObj = Unk_CtrlCall(Unk_Controllers(pNpc), 0x40);
    Unk_CtrlCall(pObj, 0xf8);
    void* pHitCtrl = Unk_CtrlCall(Unk_Controllers(pNpc), 0x60);
    Unk_Slot<void (*)(void*, U32, void*)>(pHitCtrl, 0xb0)(pHitCtrl, id, p);
}

#include "unk/assert.h"
#include "unk/common-audio.h"
#include "unk/facts.h"
#include "unk/script.h"
struct Unk_NetAttack;
struct Unk_ArmorDamageList;
extern U8 g_15207a0[];
void* sub_07e05f0(Process*);
extern ConversationHandle g_16207d0;
bool sub_04ad150(U32);
U8 sub_0062b50(I32);
U64 sub_0104f80(NdGameObject*,NdGameObject*);
void RequestVox(Character*,U32,const void*);
const Unk_ProcessHandle* sub_03f5870(void*,U32);
U32 sub_0907650(const RigidBody*);
RigidBody* sub_0a6c290(RigidBody*);
float sub_0870f40(Process*,bool);
bool sub_0a053b0(void*,void*,U32);
void sub_0017270(void*,U32,const U8*,const FactDictionary*,const ConversationHandle*,void*);
struct Unk_SsManager;
extern Unk_SsManager g_1642b90;
void sub_0777390(Unk_SsManager*,U32,const Unk_BoxedValue*,const Unk_BoxedValue*,const Unk_BoxedValue*,const Unk_BoxedValue*);
template<class R,class... Args> static R call263(void* p,int off,Args... args) {
    return Unk_Slot<R(*)(void*,Args...)>(p,off)(p,args...);
}
template<class T> static T& field263(void* p,int offset){return *(T*)((U8*)p+offset);}
static void fact263(FactDictionary& facts,U32 key,U32 value) {
    FactEntry entry(key,{value,0,3});
    sub_0007480(&facts,&entry);
}


// @func 0x00236290
bool sub_0236290(Character* npc,Unk_NetAttack* attack,Unk_ArmorDamageList* damage)
{
    bool screen=sub_04ad150(0);
    bool friendly=g_1645f10.sub_07ce520(npc->field_178,sub_0062b50(0));
    auto ctrl=Unk_CtrlCall(Unk_Controllers(npc),0x60);
    auto subController=[&](){return Unk_At<void*>(Unk_At<void*>(Unk_Controllers(npc),8),0x18);};
    if(!Unk_At<U8>(damage,12) && call263<bool>(npc,0xd50))
        if(auto c=Unk_CtrlCall(Unk_Controllers(npc),0x40)) call263<void>(c,0xf8);
    sub_09f9630(sub_07dcc00((NdGameObject*)npc));
    auto& h=field263<Unk_ProcessHandle>(attack,8);
    auto source=Unk_ProcessFromHandle(h.m_pRec,h.m_id);
    auto layer=sub_09fa100(sub_07dcc00((NdGameObject*)npc),0x7339d08c);
    auto type=Unk_At<U32>(attack,0xa4);
    auto finishEarly=[&](){
        call263<void>(ctrl,0xb8);
        call263<void>(ctrl,0xc0);
        return true;
    };
    auto stats=Unk_At<void*>(npc,0x3e8);
    if(!g_15207a0[0x1d] && !type && sub_09cd010(layer,0xfb60470a)) {
        auto info=call263<U8*>(stats,0xb8);
        call263<void>(npc,0xa98,info+0x64,Unk_At<U32>(attack,0xa4)==2);
        return finishEarly();
    }
    bool dead=call263<bool>(npc,0x6c0);
    if(dead && sub_09fbd70(layer) && (Unk_At<U8>(sub_09fbd70(layer),0x6a)&4)) return finishEarly();
    auto skill=sub_0276670(Unk_At<void*>(npc,0xf10),0);
    bool filtered=skill && (Unk_At<U8>(skill,0x7e)&1);
    if(type!=1) {
        if(sub_0870fc0(npc) && filtered) return true;
        if(!type && !call263<bool>(subController(),0xb8,source,dead)) return false;
        if(type==2 && !call263<bool>(subController(),0xc0,source,dead)) return false;
    }
    U32 bits;
    if(g_15dee08[0x32] && !(Unk_At<U32>(npc,0xcd0)&0x4000)) {
        auto record=sub_03f5870(g_15d5d40,npc->field_a8);
        bits=record?Unk_At<U32>(record,0x80):0;
    } else bits=sub_0237800(npc);
    bool special=type==1 && (Unk_At<U8>(attack,0x889)&2);
    Unk_HitReactionRequest req={};
    req.m_distance=-1;
    field263<U8>(&req,0x47)=special;
    auto attacker=Unk_ProcessFromHandle(h.m_pRec,h.m_id);
    field263<U8>(&req,0x48)=attacker && Unk_TypeRecordIsA(attacker->field_38,g_156feb0);
    field263<U32>(&req,0x4c)=Unk_At<U32>(attack,0xb0);
    field263<U32>(&req,0x50)=Unk_At<U32>(attack,0x840);
    auto& material=field263<U32>(&req,0x40);
    req.m_20=npc->m_boundFrame.GetLocatorWs().m_pos;
    for(U32 i=0;i<Unk_At<U32>(attack,0xb4);++i) {
        auto body=field263<RigidBodyHandle>(attack,0xf0+i*0x50).ToBody();
        if(body && (body=sub_0a6c290(body)) && (material=sub_0907650(body))) break;
    }
    if(source) {
        auto origin=field263<BoundFrame>(source,0xd0).GetLocatorWs().m_pos;
        auto d=npc->m_boundFrame.GetLocatorWs().m_pos.m-origin.m;
        req.m_distance=UnkV_SafeSqrt(UnkV_Dot3(d,d))[0];
    }
    auto strength=[&](){
        I32 mode=Unk_At<I32>(g_15761d0,0xcc);
        return mode==1?call263<float>(stats,0x108):mode==4?.1f:.9f;
    };
    auto direction=[&](){
        auto d=Unk_At<Unk_Vec4>(attack,0xd0).m;
        req.m_dir=UnkV_NormalizeOr(d,UnkV_Dot3(d,d),_mm_set_ss(1));
    };
    auto attached=[&](){
        Unk_AttachIndex index(0xff);
        if(sub_0a053b0(sub_07e05f0(npc),&index,0x8e1d5eef))
            req.m_20=GetLocator(sub_07e05f0(npc),index).m_pos;
    };
    auto submit=[&](){
        sub_0235f40(npc,req.m_stateBits);
        return call263<bool>(ctrl,0x88,&req);
    };
    auto onDeath=[&](){
        if(!special) call263<void>(subController(),0x100);
        call263<void>(ctrl,0xa8,&req);
    };
    auto kind=Unk_At<U32>(attack,0x8e0);
    bool handled=false;
    req.m_stateBits=bits;
    req.m_30=Unk_At<float>(damage,16);
    switch(type) {
    case 0:
        if(!material) material=0x4f62cd9d;
        direction();
        req.m_20=Unk_At<Unk_Vec4>(attack,0xc0);
        req.m_45=Unk_At<U8>(attack,0x9b4)&1;
        field263<U8>(&req,0x46)=Unk_At<U8>(attack,0x9b5)&1;
        req.m_34=Unk_At<U32>(npc,0x1040)?strength():1.f;
        if(kind>=1 && kind<=3) req.m_flags=1<<kind;
        else if(kind==5) req.m_flags=1;
        else if(kind==4) {
            req.m_flags=0x400;
            Unk_BoxedValue victim={npc->field_a8,0,3},other={source?source->field_a8:0,0,3},empty={};
            sub_0777390(&g_1642b90,0xe1335d6e,&victim,&other,&empty,&empty);
        }
        if(Unk_At<U32>(attack,0xa0)==0xb46b5641) req.m_flags=0x10;
        if(Unk_At<U8>(damage,13) || Unk_At<I32>(npc,0xfb4)==GetContextProcess()->field_b0->m_frame) {
            req.m_stateBits|=0x800000;
            if(Unk_At<I32>(npc,0xc94)==GetContextProcess()->field_b0->m_frame) req.m_stateBits|=0x1000000;
        } else if(Unk_At<U8>(damage,12)) req.m_stateBits|=0x400000;
        if(Unk_At<U8>(attack,0x9b5)&2) req.m_flags=0x2000;
        if(dead) onDeath();
        else {
            handled=submit();
            if(!(screen && friendly)) {
                if(kind==4) {
                    FactEntry entries[16];
                    FactDictionary facts{entries,16,0};
                    fact263(facts,0xb01c028e,npc->field_a8);
                    fact263(facts,0xcec1933b,Unk_At<U32>(attack,0xa0));
                    sub_0016fc0(g_1565d90,0x8493e8b5,&facts,&g_16207d0,nullptr);
                } else {
                    NpcAndNearestAlly selector(npc,0,0,0);
                    sub_00173a0(g_1565d90,0xb7612e02,&selector,nullptr,nullptr);
                }
            }
        }
        break;
    case 1:
        direction();
        attached();
        req.m_20.m-=req.m_dir.m*_mm_set1_ps(sub_0870f40(npc,false));
        req.m_34=strength();
        req.m_flags=0x800;
        if(dead) onDeath();
        else handled=submit();
        break;
    case 2: {
        attached();
        U32 mode=Unk_At<U32>(attack,0x8f0);
        auto pos=mode==4?Unk_At<Unk_Vec4>(attack,0x880):field263<BoundFrame>(attack,0x890).GetLocatorWs().m_pos;
        auto d=req.m_20.m-pos.m;
        req.m_dir=UnkV_NormalizeOr(d,UnkV_Dot3(d,d),_mm_setzero_ps());
        req.m_20.m-=req.m_dir.m*_mm_set1_ps(sub_0870f40(npc,false));
        U32 level=Unk_At<U32>(attack,0x8f4);
        if(level<2) break;
        auto settings=LookupPointer(Unk_At<U32>(attack,0x87c));
        bool strong=settings && Unk_At<U8>(settings,24);
        if(level>=3 && level<=5) {
            if(mode==1) sub_0017270(g_1565d90,0x1c5d208b,(const U8*)npc,nullptr,&g_16207d0,nullptr);
            req.m_flags=strong?0x100:0x40;
        } else req.m_flags=strong?0x200:0x80;
        req.m_34=strength();
        if(dead) {
            onDeath();
            if(Unk_At<U8>(npc,0xcd0)&0x80) {
                FactEntry entries[16];
                FactDictionary facts{entries,16,0};
                fact263(facts,0x733d2dc2,Unk_At<U32>(npc,0x4384));
                NpcAndNearestAlly selector(npc,16,0,0);
                sub_00173a0(g_1565d90,0xbe04f4fb,&selector,&facts,nullptr);
            }
        } else {
            handled=submit();
            if(!(screen && friendly))
                RequestVox(npc,0x9772e20b,(const void*)sub_0104f80((NdGameObject*)npc,(NdGameObject*)source));
        }
        break;
    }
    case 3:
        req.m_flags=0x1000;
        direction();
        req.m_20=Unk_At<Unk_Vec4>(attack,0xc0);
        req.m_34=strength();
        handled=submit();
        break;
    default:
        RECON_ASSERTF(false,"false","c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/reaction/hit-reaction.cpp","DoHitReaction",0x1eb,"Unknown attack type %d\n",Unk_At<U32>(attack,0xa4));
        if(!special) call263<void>(subController(),0x100);
    }
    I32 frame=npc->field_b0->m_frame;
    call263<void>(Unk_CtrlCall(Unk_Controllers(npc),0x60),0x120,&frame);
    return dead || handled;
}
