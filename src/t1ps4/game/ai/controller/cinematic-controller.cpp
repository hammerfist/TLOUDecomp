// t1ps4/src/game/ai/controller/cinematic-controller.cpp (TU 192, 0x18ae30..0x18d985, 30 functions;
// first 23 reconstructed here).  Reconstruction by o55-gctl-2.  Path from the assert strings of
// UpdateStatus (0x18d6e0) and Enter (0x18c3b0).
//
// The NPC cinematic controller (class Unk_CinematicController in unk/ai-controller.h, name
// INFERRED from the file name; vtable vt_1493c70, 38 slots, 0x1b0 bytes).  It plays the
// animations of a cinematic action pack (Unk_ActionPack::kCinematicActionPack) through its action
// (+0x20): four pairs of state names, chosen by whether the pack's DC record needs an apReference
// channel (sub_008fec0 field_08 == 0), and notifies the character (m_notify) once the phase
// reaches field_19c.
//
// Seven remaining animation entry/exit slots reconstructed by pending2.
#include <stddef.h>
#include <stdint.h>

#define UNK_HASHTABLE_H_FILE "../../shared/src\\corelib/containers/hashtable.h"

#include "unk/ai-controller.h"
#include "unk/anim-layer.h"       // Unk_AnimActionEx, Unk_AnimSimplePlayParams, g_1156a40
#include "unk/assert.h"
#include "unk/bound-frame.h"
#include "unk/common-audio.h"     // g_1565d90, sub_0016fc0
#include "unk/facts.h"            // FactDictionary, FactEntry, sub_0007480
#include "unk/game-ai.h"          // sub_008fec0, sub_00900f0, sub_00901d0, sub_0090330, sub_0107320
#include "unk/game-object.h"
#include "unk/gamelib-script.h"   // sub_07dcc00
#include "unk/nav.h"              // Unk_ActionPack
#include "unk/process.h"
#include "unk/sfx-process.h"      // g_16207d0
#include "unk/simd-vec.h"

#define CINEMATIC_CONTROLLER_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/controller/cinematic-controller.cpp"

// NavCharacter slot +0x850: the action pack in use [I] (NULL without one). [V 0x18d269]
static inline const Unk_ActionPack* Unk_NavCharVf850(Unk_NavCharacter* p)
{
    typedef const Unk_ActionPack* (*Fn)(Unk_NavCharacter*);
    return ((Fn)(*(void***)p)[0x850 / 8])(p);
}

// The pack's DC record for the character has field_08 == 0 (its animations need an
// apReference channel [I]).  Inlined into the four state-name helpers.
static inline bool Unk_CinematicNeedsApRef(Unk_NavCharacter* pChar)
{
    bool result = false;
    if (pChar) {
        if (const Unk_ActionPack* pAp = Unk_NavCharVf850(pChar)) {
            if (const Unk_CapAnimDef* pDef = sub_008fec0(pAp, (Character*)(void*)pChar))
                result = pDef->field_08 == 0;
        }
    }
    return result;
}

// Fact of a dictionary set through map-array Set (same idiom as player-pickup.cpp).
static inline void Unk_SetFactU32(FactDictionary* pDict, StringId32 key, U32 value)
{
    Unk_BoxedValue v;
    *(U32*)&v.m_value = value;
    v.m_type = 3;
    FactEntry entry(key, v);
    sub_0007480(pDict, &entry);
}

// @func 0x0018ae30
// Constructor (emitted, no callers: the factory inlines it).  m_notify.m_instanceId is stored
// twice here (0x18aed9, 0x18aeeb, the global reloaded in between), once in the factory.
Unk_CinematicController::Unk_CinematicController()
{
    m_notify.m_instanceId = g_1156a40;
    field_1a0 = false;
    field_1a1 = false;
    field_1a2 = false;
    field_198 = 1;
    field_19c = -1.0f;
}

// @func 0x0018af50
// Slot +0x20: reset the action and the state fields.
void Unk_CinematicController::CtrlVf20()
{
    m_action20.Reset();
    field_1a0 = false;
    field_1a1 = false;
    field_1a2 = false;
    field_198 = 1;
    field_19c = -1.0f;
}

// @func 0x0018af90
// Send dialog event `id` (dialog manager g_1565d90) with the facts 0xb01c028e = the character's
// user id (+0xa8) and 0x7dbc3381 = value.  `this` is not read (callers leave rdi unset).
void Unk_CinematicController::sub_018af90(U32 id, Process* pChar, U32 value) const
{
    FactEntry entries[16];
    FactDictionary facts;
    facts.m_entries = entries;
    facts.m_capacity = 16;
    facts.m_count = 0;
    Unk_SetFactU32(&facts, 0xb01c028e, pChar->field_a8);
    Unk_SetFactU32(&facts, 0x7dbc3381, value);
    sub_0016fc0(g_1565d90, id, &facts, &g_16207d0, NULL);
}

// @func 0x0018b1a0
// Fill *pOut with the character's movement description (as corner-controller.cpp 0x195970, with
// 45 / 30 for the last two floats).  Nothing without pOut or a character.
void Unk_CinematicController::sub_018b1a0(Unk_NavCharMoveRecord* pOut)
{
    Unk_NavCharacter* pChar = GetCharacter();
    Unk_NavCharMoveRecord rec;
    if (!pOut || !pChar)
        return;
    rec.m_frame = Unk_NavCharLocatable(pChar)->m_boundFrame;
    rec.field_e0 = sub_0867170(pChar);
    rec.field_b0 = Unk_NavCharSkeletonId(pChar);
    const Unk_NavCharA78* pA78 = Unk_NavCharVfA78(pChar);
    rec.field_88[0] = 3.0f;
    rec.field_88[1] = pA78->field_14;
    rec.field_88[2] = pA78->field_18;
    rec.field_88[3] = 45.0f;
    rec.field_88[4] = 30.0f;
    rec.field_a0 = sub_07dcc00(Unk_NavCharProcess(pChar));
    rec.field_a8 = sub_08693c0(pChar);
    rec.field_80 = sub_08671d0(pChar);
    rec.field_c0 = Unk_NavCharVf660(pChar);
    *pOut = rec;
}

// @func 0x0018b6d0
// The animation list of the pack's DC record for pNpc, or NULL.  Caller 0xc7100 (npc.cpp).
const Unk_CapAnimList* sub_018b6d0(const Unk_ActionPack* pAp, Character* pNpc)
{
    const Unk_CapAnimRecord* pRec = sub_00900f0(pAp, pNpc);
    const Unk_CapAnimList* pList = NULL;
    if (pRec)
        pList = pRec->m_pList;
    return pList;
}

// @func 0x0018c1e0
// Empty.  UNRESOLVED: no callers or table references; membership and parameters unknown.
void sub_018c1e0()
{
}

// @func 0x0018c320
// Make the frame's rotation yaw-only: keep its y and w, normalised over (y, w); unchanged when
// that length is ~0.  Nothing for NULL.  No callers (inlined into 0x18c3b0).
void Unk_CinematicController::sub_018c320(BoundFrame* pFrame)
{
    if (!pFrame)
        return;
    __m128 rot = pFrame->m_loc.m_rot.m;
    __m128 yaw = _mm_blend_ps(_mm_setzero_ps(), rot, 0xa);
    pFrame->m_loc.m_rot = UnkV_NormalizeOr(yaw, UnkV_Dot4(yaw, yaw), rot);
}

// @func 0x0018cb70
// Slot +0x110: play pAnim's animation on the simple layer 0xa0e45840 (fade 1.0 in 1.0 s), then
// sub_0090330 on the pack.  Nothing without pAnim or when the animation does not exist.
void Unk_CinematicController::vf_110(Unk_ActionPack* pAp, const Unk_CapAnimSimple* pAnim)
{
    if (!pAnim)
        return;
    void* pAc = sub_07dcc00(Unk_NavCharProcess(GetCharacter()));
    Unk_AnimSimpleLayer* pLayer = sub_09f9d20(pAc, 0xa0e45840);
    if (!sub_09f99e0(pAc, pAnim->m_animId))
        return;
    Unk_AnimSimplePlayParams params;
    params.m_89 = 1;
    sub_09e1050(pLayer, pAnim->m_animId, &params);
    sub_09f5120((AnimLayer*)pLayer, 1, 1.0f, 1.0f);
    sub_0090330(pAp);
}

// @func 0x0018cc60
// Slot +0x118: the state layer's current state is one of the controller's ten state names.
bool Unk_CinematicController::vf_118() const
{
    Unk_NavCharacter* pChar = GetCharacter();
    if (!pChar)
        return false;
    void* pAc = sub_07dcc00(Unk_NavCharProcess(pChar));
    if (!pAc)
        return false;
    Unk_AnimStateLayer* pLayer = sub_09fad80(pAc);
    if (!pLayer)
        return false;
    switch ((I32)sub_09cd890(pLayer)) {   // signed compares (0x18cca2)
    case (I32)0xaa0ac736:
    case (I32)0xb2bc6987:
    case (I32)0xffdf456a:
    case (I32)0xeb97db53:
    case (I32)0xa64640df:
    case (I32)0xb20edee6:
    case (I32)0x340b0148:
    case (I32)0x20439f71:
    case (I32)0x67c2ad5e:
    case (I32)0x704939f2:
        return true;
    default:
        return false;
    }
}

// @func 0x0018cd10
// Slot +0x120: field_1a0.
bool Unk_CinematicController::vf_120() const
{
    return field_1a0;
}

// @func 0x0018cd20
// Slot +0x128: field_1a1.
bool Unk_CinematicController::vf_128() const
{
    return field_1a1;
}

// @func 0x0018d250
// State name 0xaa0ac736 when the pack's DC record for the character has field_08 == 0, else
// 0xb2bc6987.  No callers (inlined).
U32 Unk_CinematicController::sub_018d250()
{
    return Unk_CinematicNeedsApRef(GetCharacter()) ? 0xaa0ac736 : 0xb2bc6987;
}

// @func 0x0018d2a0
// As sub_018d250 with 0xffdf456a / 0xeb97db53.  No callers (inlined).
U32 Unk_CinematicController::sub_018d2a0()
{
    return Unk_CinematicNeedsApRef(GetCharacter()) ? 0xffdf456a : 0xeb97db53;
}

// @func 0x0018d2f0
// Slot +0x100: with a pack, run the weighted animation of its record on the character
// (sub_0107320), then fade the action to state sub_018d3f0 (0.4 s).
void Unk_CinematicController::vf_100()
{
    Unk_NavCharacter* pChar = GetCharacter();
    void* pAc = sub_07dcc00(Unk_NavCharProcess(pChar));
    const Unk_ActionPack* pAp = Unk_NavCharVf850(pChar);
    if (!pAp)
        return;
    const Unk_CapWeightedAnim* pAnim = sub_00901d0(pAp, (Character*)(void*)pChar);
    if (!pAnim)
        return;
    sub_0107320(Unk_NavCharProcess(pChar), pAnim->m_animId, 0, 0, false);
    m_action20.sub_09c9120();
    m_action20.sub_09c80f0(pAc, sub_018d3f0(), NULL, false, false, 0.0f, 0.4f, 0.4f, 2, 2, 0);
}

// @func 0x0018d3f0
// As sub_018d250 with 0xa64640df / 0xb20edee6.  No callers (inlined into vf_100).
U32 Unk_CinematicController::sub_018d3f0()
{
    return Unk_CinematicNeedsApRef(GetCharacter()) ? 0xa64640df : 0xb20edee6;
}

// @func 0x0018d630
// As sub_018d250 with 0x340b0148 / 0x20439f71.  No callers (inlined into 0x18d440).
U32 Unk_CinematicController::sub_018d630()
{
    return Unk_CinematicNeedsApRef(GetCharacter()) ? 0x340b0148 : 0x20439f71;
}

// @func 0x0018d680
// Slot +0x108: the action does not run, and its transition destination is absent or at
// phase >= 1.
bool Unk_CinematicController::vf_108()
{
    bool result = false;
    if (m_action20.m_1c != 1) {
        Unk_NavCharacter* pChar = GetCharacter();
        void* pAc = NULL;
        if (pChar)
            pAc = sub_07dcc00(Unk_NavCharProcess(pChar));
        const Unk_AnimStateInstance* pInst = m_action20.GetTransitionDestInstance((const void*)pAc);
        result = true;
        if (pInst && !(pInst->sub_09e2e50() >= 1.0f))
            result = false;
    }
    return result;
}

// @func 0x0018d6e0
// Name: UpdateStatus [string-evidence: assert function name].  Update the action; when it does
// not run, clear field_1a0 / field_1a1; when it runs past field_19c (>= 0), notify the character
// (only while m_notify holds an instance) and reset the action.
void Unk_CinematicController::UpdateStatus()
{
    Unk_NavCharacter* pNavChar = GetCharacter();
    RECON_ASSERT(pNavChar, "pNavChar", CINEMATIC_CONTROLLER_FILE, "UpdateStatus", 0x345);
    void* pAnimControl = sub_07dcc00(Unk_NavCharProcess(pNavChar));
    RECON_ASSERT(pAnimControl, "pAnimControl", CINEMATIC_CONTROLLER_FILE, "UpdateStatus", 0x347);
    m_action20.Update(pAnimControl);
    if (field_1a0 || field_1a1) {
        if (m_action20.m_1c != 1) {
            field_1a0 = false;
            field_1a1 = false;
            return;
        }
    } else if (m_action20.m_1c != 1) {
        return;
    }
    if (field_19c >= 0.0f && m_action20.GetAnimPhase(pAnimControl) >= field_19c) {
        if (g_1156a40 != m_notify.m_instanceId) {
            sub_0874e10(&m_notify, m_action20.m_instanceId);
            sub_0872a20(pNavChar, &m_notify, "", 0, "");
        }
        m_action20.Reset();
    }
}

// @func 0x0018d830
// Slot +0x60: the action runs (m_1c == 1).
bool Unk_CinematicController::CtrlVf60() const
{
    return m_action20.m_1c == 1;
}

// @func 0x0018d840
// Slot +0xd8: empty.
void Unk_CinematicController::vf_d8()
{
}

// @func 0x0018d850
// Factory: a new controller (0x1b0 bytes).  Callers 0x9f2b0, 0x12fb20, 0x133b70.
Unk_CinematicController* sub_018d850()
{
    return new Unk_CinematicController;
}

// @func 0x0018d980 sym=_ZN23Unk_CinematicControllerD0Ev
// @func 0x0018d970 sym=_ZN23Unk_CinematicControllerD2Ev
// Destructor: nothing of its own (D0 0x18d980 frees the object).
Unk_CinematicController::~Unk_CinematicController()
{
}

#include "unk/ai-anim-controllers.h"
using namespace Unk_Ctrl;

#include "unk/move-candidate.h"
#include "unk/ndlib-util.h"
struct Unk_SsManager;
extern Unk_SsManager g_1642b90;
void sub_0777390(Unk_SsManager*,U32,const Unk_BoxedValue*,const Unk_BoxedValue*,const Unk_BoxedValue*,const Unk_BoxedValue*);
void* sub_0866fb0(void*,Unk_NavCharacter*);
void sub_07d3810(U8*);
U32 sub_07cedf0(void*,void*,void*,void*,U32);
U32 sub_07cf4a0(void*,void*,void*,void*,U32);
void sub_07cf060(void*,void*,void*,U32);
class Unk_InteractNotifier;
struct Unk_CapInteraction { float phase; U32 id; };
// The shared TU 0x7ad600 consumes the first two arguments only. Both CAP
// callers additionally supply the actor and a two-field interaction record.
void capNotify(Unk_InteractNotifier*,Process*,Process*,const Unk_CapInteraction*)
    __asm__("_Z11sub_07ad600P20Unk_InteractNotifierP7Process");

static void capEvent(Unk_CinematicController* ctrl,U32 event,Process* actor,const Unk_ActionPack* pack)
{
    U32 id=at<U32>((void*)pack,0xb0);
    Unk_BoxedValue a={actor->field_a8,0,3},b={id,0,3},empty={};
    sub_0777390(&g_1642b90,event,&a,&b,&empty,&empty);
    ctrl->sub_018af90(event,actor,id);
}

struct alignas(16) Unk_CapCandidate {
    U8 bytes[0x100];
    Unk_CapCandidate() { sub_07d37c0((Unk_MoveCandidate*)this); }
    Locator locator() {
        Unk_Mat44 mat;
        for (int j=0;j<4;++j)
            mat.row[j].m=_mm_blend_ps(at<Unk_Vec4>(this,0x80+16*j).m,_mm_set1_ps(j==3?1.f:0.f),8);
        Locator loc;
        sub_0cd1060(&loc.m_rot,mat);
        loc.m_pos=mat.row[3];
        return loc;
    }
};
static Locator capRelative(const Locator& parent,const Locator& ws)
{
    Locator local;
    local.m_pos.m=UnkQ_InvRotate(parent.m_rot.m,ws.m_pos.m-parent.m_pos.m);
    local.m_rot.m=UnkQ_Mul(UnkQ_Conj(parent.m_rot.m),ws.m_rot.m);
    return local;
}
static void capAlign(Unk_NavCharacter* npc,Unk_NavControl* nav,void* a,U32 skeleton,
                     Unk_CapCandidate& chosen,BoundFrame& frame,Locator& loc)
{
    if (!nav) return;
    auto* entry=sub_09f99e0(a,at<U32>(&chosen,0xc0));
    bool mirror=at<U8>(at<void*>(&chosen,0xe8),0x1c)&0x20;
    auto delta=at<Unk_Vec4>(npc,0x110).m-loc.m_pos.m;
    float distance=sqrtf(dot(delta,delta));
    Unk_Bitmap2dRay ray={};
    _mm_storeu_ps(ray.origin,loc.m_pos.m);
    _mm_storeu_ps(ray.dir,unit(delta,_mm_setzero_ps())*_mm_set1_ps(distance<1?distance:1));
    nav->sub_089fa60(&ray);
    if ((ray.result&0x7f)!=4) return;
    auto& actor=at<BoundFrame>(npc,0xd0);
    auto current=actor.GetLocatorWs();
    const auto* parent=actor.GetParentSpace();
    Locator ws,adjusted;
    ws.m_pos.m=parent->m_pos.m+UnkQ_Rotate(parent->m_rot.m,loc.m_pos.m);
    ws.m_rot.m=UnkQ_Mul(parent->m_rot.m,loc.m_rot.m);
    sub_09dce40(skeleton,entry,&ws,&adjusted,mirror,at<float>(&chosen,0xe4));
    float range=at<float>(sub_0869610((Character*)npc),0x50);
    float d=dot(axisZ(ws.m_rot.m),axisZ(current.m_rot.m));
    float angle=acosf(d<-1?-1:d>1?1:d);
    auto diff=current.m_pos.m-ws.m_pos.m;
    if (angle<3.14159265f && dot(diff,diff)<range*range) {
        ws.m_rot=current.m_rot;
        frame.SetLocatorWs(adjusted);
        loc=capRelative(*parent,ws);
    }
}
static bool resolveCap(Unk_CinematicController* ctrl,Unk_ActionPack* pack,Unk_CinematicParams* out,bool fallback)
{
    if (!out || at<U32>(pack,8)!=0xac710202) return false;
    auto* npc=ctrl->GetCharacter();
    void* a=anim(npc);
    BoundFrame ref(at<BoundFrame>(pack,0x20));
    auto* def=sub_008fec0(pack,(Character*)npc);
    if (!def) return false;
    auto* list=sub_018b6d0(pack,(Character*)npc);
    if (def->field_08==1) {
        if (!list || I32(list->m_count)<=0) return false;
        Locator current=at<BoundFrame>(npc,0xd0).GetLocatorWs();
        auto loc=capRelative(*ref.GetParentSpace(),current);
        out->field_60=loc.m_pos;
        out->field_70=loc.m_rot;
        out->field_90=list->m_pEntries->m_animId;
        out->m_b4|=0x10;
        return true;
    }
    if (def->field_08) return false;
    g_1644c78.sub_07b1140(Unk_NavCharSkeletonId(npc),(const Unk_CurveDescArray*)list,0x1c1fc2f8);
    alignas(16) U8 request[0xf0];
    sub_07d3810(request);
    ctrl->sub_018b1a0((Unk_NavCharMoveRecord*)request);
    Unk_CapCandidate options[8];
    U32 count=(fallback?sub_07cf4a0:sub_07cedf0)(request,(void*)list,&ref,options,8);
    if (!count) return false;
    auto& chosen=options[sub_0c6f800()%count];
    auto loc=chosen.locator();
    if (fallback) {
        BoundFrame frame(at<BoundFrame>(&chosen,0));
        capAlign(npc,ctrl->GetNavControl(),a,at<U32>(request,0xb0),chosen,frame,loc);
        out->Frame()=frame;
    } else out->Frame()=at<BoundFrame>(&chosen,0);
    out->field_90=at<U32>(&chosen,0xc0);
    out->field_60=loc.m_pos;
    out->field_70=loc.m_rot;
    out->field_b0=at<U32>(&chosen,0xe4);
    out->field_a4=0;
    out->field_98=at<U64>(&chosen,0xe8);
    out->m_b4=(out->m_b4&~1)|0x10|((at<U8>((void*)out->field_98,0x1c)>>4)&1);
    return true;
}

// @func 0x0018b320
bool Unk_CinematicController::vf_90(const void*,Unk_ActionPack* pack,Unk_CinematicParams* out)
{
    return resolveCap(this,pack,out,false);
}

// @func 0x0018b6f0
bool Unk_CinematicController::vf_98(const void*,Unk_ActionPack* pack,Unk_CinematicParams* out)
{
    return resolveCap(this,pack,out,true);
}

// @func 0x0018c000
bool Unk_CinematicController::vf_a0(const void*,Unk_ActionPack* pack,Unk_CinematicParams* out)
{
    at<BoundFrame>(GetCharacter(),0xd0).GetParentSpace();
    RECON_ASSERT(out,"currentDef",CINEMATIC_CONTROLLER_FILE,"UpdateEntry",0x15c);
    RECON_ASSERT(at<U32>(pack,8)==0xac710202,"pAp->GetType() == ActionPack::kCinematicActionPack",CINEMATIC_CONTROLLER_FILE,"UpdateEntry",0x15d);
    auto* def=(Unk_CurveDesc*)out->field_98;
    if (!def) return false;
    BoundFrame frame(at<BoundFrame>(pack,0x20));
    alignas(16) U8 request[0xf0];
    sub_07d3810(request);
    sub_018b1a0((Unk_NavCharMoveRecord*)request);
    Unk_CapCandidate chosen;
    if (!sub_07d1150(request,def,&frame,(Unk_MoveCandidate*)&chosen)) return false;
    sub_07cf060(request,&frame,&chosen,1);
    if (at<U32>(&chosen,0xf0)) return false;
    auto loc=chosen.locator();
    out->field_60=loc.m_pos;
    out->field_70=loc.m_rot;
    out->Frame()=at<BoundFrame>(&chosen,0);
    out->field_b0=at<U32>(&chosen,0xe4);
    return true;
}

// @func 0x0018c1f0
bool Unk_CinematicController::vf_d0(Unk_ActionPack* pack,bool skip)
{
    if (at<U32>(pack,8)!=0xac710202) return false;
    auto* npc=GetCharacter();
    field_1a2=skip;
    alignas(16) U8 source[0x150];
    sub_0866fb0(source,npc);
    Unk_CinematicParams params;
    if (!vf_90(source,pack,&params) && !vf_98(source,pack,&params)) return false;
    Enter(pack,&params);
    return true;
}

// @func 0x0018d440
void Unk_CinematicController::vf_f8(const Unk_CapWeightedAnim* choice,bool notify)
{
    if (!choice) return;
    auto* npc=GetCharacter();
    void* a=anim(npc);
    auto* layer=sub_09fad80(a);
    auto* pack=Unk_NavCharVf850(npc);
    if (!pack) return;
    sub_09ce110(layer,0xff);
    U32 state=sub_018d630();
    sub_0107320((Process*)npc,choice->m_animId,0,0,false);
    m_action20.sub_09c9120();
    m_action20.sub_09c80f0(a,state,nullptr,false,false,0,.4f,.4f,0,2,0);
    if (auto* obj=sub_07dbfd0(sub_08789f0(pack))) {
        if (auto* ctrl=slot<Unk_InteractNotifier*>(obj,0x1e8)) {
            Unk_CapInteraction info={0,at<U32>((void*)choice,8)};
            capNotify(ctrl,(Process*)obj,(Process*)npc,&info);
        }
    }
    if (notify) capEvent(this,0xc1fe5e00,(Process*)npc,pack);
}


// @func 0x0018c3b0
void Unk_CinematicController::Enter(Unk_ActionPack* pack,const Unk_CinematicParams* params)
{
    field_19c=-1;
    auto* npc=GetCharacter();
    RECON_ASSERT(at<U32>(pack,8)==0xac710202,"pActionPack->GetType() == ActionPack::kCinematicActionPack",CINEMATIC_CONTROLLER_FILE,"Enter",0x1c4);
    if (at<U32>(pack,8)!=0xac710202) return;
    auto* def=sub_008fec0(pack,(Character*)GetCharacter());
    if (!def) return;
    m_params=*params;
    void* a=anim(npc);
    auto* layer=sub_09fa100(a,0x7339d08c);
    Unk_CapCandidate unused;
    void* entry=(void*)m_params.field_98;
    if (!entry) return;
    Unk_NavCharVfA78(npc);
    auto* record=(void*)sub_00900f0(pack,(Character*)npc);
    RECON_ASSERT(record,"pCapAnimCollection",CINEMATIC_CONTROLLER_FILE,"Enter",0x1e0);
    if (!record) return;
    sub_0107320((Process*)npc,at<U32>(entry,0),0,0,false);
    sub_09ce110(layer,2);
    m_action20.sub_09c9120();
    float phase=0;
    float duration=at<float>(record,0x34);
    if (def->field_08) {
        m_action20.sub_09c80f0(a,0x704939f2,nullptr,false,false,0,duration,duration,3,2,0);
    } else {
        BoundFrame target(at<BoundFrame>(pack,0x20));
        BoundFrame ref(m_params.Frame());
        if (!at<U8>(record,0x3a)) {
            sub_018c320(&target);
            sub_018c320(&ref);
        }
        phase=field_1a2?1:at<float>(this,0x170);
        float remaining=(1-phase)*sub_09dc500(sub_09f99e0(a,at<U32>(entry,0)));
        if (remaining<duration) duration=remaining;
        BoundFrame initial(ref);
        auto* blend=at<Unk_AnimActionBlend*>(entry,0x38);
        if (field_1a2 || !blend) initial=target;
        m_action20.sub_09c80f0(a,0x67c2ad5e,&initial,false,false,phase,duration,.1f,3,2,0);
        if (!field_1a2) m_action20.sub_09c9150(blend,target,false);
    }
    if (auto* mutex=at<Unk_ActionPackMutex*>(pack,0x180)) sub_08959f0(mutex,pack);
    sub_0090380(pack,(Process*)npc);
    sub_0090330(pack);
    field_1a0=at<U8>(record,0x38);
    field_1a1=at<U8>(record,0x39);
    field_198=sub_086a380((Character*)npc);
    void* interaction=(void*)sub_008ff30(pack,(Character*)npc);
    auto* obj=sub_07dbfd0(sub_08789f0(pack));
    if (interaction && obj) {
        auto* ctrl=slot<Unk_InteractNotifier*>(obj,0x1e8);
        auto* event=at<U32*>(entry,0x40);
        if (event || at<U32>(interaction,0x1c)) {
            RECON_ASSERTF(ctrl,"pInteractCtrl",CINEMATIC_CONTROLLER_FILE,"Enter",event?0x230:0x23a,
                          "Cinematic AP object '%s' has no NdInteractControl",slot<const char*>(obj,0x30));
            Unk_CapInteraction info={phase,event?*event:at<U32>(interaction,0x1c)};
            capNotify(ctrl,(Process*)obj,(Process*)npc,&info);
        }
    }
    capEvent(this,0x6bbe3be1,(Process*)npc,pack);
    field_1a2=false;
}

// @func 0x0018cd30
void Unk_CinematicController::vf_b0(void* context)
{
    auto* npc=GetCharacter();
    void* a=anim(npc);
    auto* pack=(Unk_ActionPack*)Unk_NavCharVf850(npc);
    if (pack && at<U32>(pack,8)!=0xac710202) pack=nullptr;
    auto* record=pack?(void*)sub_00900f0(pack,(Character*)npc):nullptr;
    U32 current=sub_086a2e0(npc);
    U32 expected=slot<U32>(npc,0x978);
    auto* target=sub_009c740((Character*)npc);
    bool active=target && at<U32>(target,0x48)==3 && !(at<U8>(target,0x1fd)&0x40);
    sub_09ce110(sub_09fad80(a),2);
    field_19c=-1;
    BoundFrame initial(pack?at<BoundFrame>(pack,0x20):at<BoundFrame>(npc,0xd0));
    BoundFrame follow(initial);
    void* data=sub_09f9630(a);
    at<U32>(data,0xfc)=0xcb9918bf;
    m_notify=Unk_NavCharAnimNotify();
    U32 state=0x5d2424dc;
    float time=.4f;
    U8 mode=2;
    const Unk_AnimActionBlend* blend=nullptr;
    if (record && (active || current!=expected) && at<void*>(record,0x28)) {
        sub_086a250(npc,1,0xffffffff);
        void* def=at<void*>(record,0x28);
        sub_0107320((Process*)npc,at<U32>(def,0),0,0,false);
        state=sub_018d250();
        time=at<float>(def,8);
        mode=at<U8>(def,12);
    } else if (record && at<void*>(record,0x20)) {
        const auto* list=at<Unk_TapExitList*>(record,0x20);
        auto* exit=sub_08751d0(this,context && at<U8>(context,0x414)?context:nullptr,&initial,list,&follow,0,true);
        if (exit) {
            sub_0107320((Process*)npc,exit->m_animId,0,0,false);
            state=sub_018d2a0();
            field_19c=exit->field_24;
            blend=exit->m_pBlend;
            if (exit->field_04) {
                m_notify.m_mode=at<U32>(npc,0x668);
                at<U32>(data,0xfc)=0x812b8345;
            }
            mode=4;
            m_notify.field_08=exit->field_24;
        }
    }
    m_action20.sub_09c80f0(a,state,nullptr,false,false,0,time,time,1,mode,0);
    if (blend) m_action20.sub_09c9150(blend,follow,true);
    else m_action20.sub_09c9120();
    sub_0874e10(&m_notify,m_action20.m_instanceId);
    m_notify.field_0c=state;
    sub_0872a20(npc,&m_notify,"",0,"");
    if (pack) {
        sub_0090330(pack);
        sub_00903a0(pack,(Process*)npc);
        capEvent(this,0x4d77c68c,(Process*)npc,pack);
    }
}
