// t1ps4/src/game/ai/controller/corner-controller.cpp (TU 201, 0x1956b0..0x197205, 23 functions;
// first 17 reconstructed here).  Reconstruction by o55-gctl-1.  Path from the assert strings of
// 0x195b40 ('ResolveCornerEntryDef', file corner-controller.cpp).
//
// The NPC corner controller (class Unk_CornerController in unk/ai-controller.h, name INFERRED
// from the file name; vtable vt_1494850, 0xd0 bytes).  It plays one action (+0x20) per corner
// entry definition and keeps the entry's anim set (+0xc0).
//
// Remaining six movement-selection and waypoint functions reconstructed by pending2.
#include <stddef.h>
#include <stdint.h>

#include "unk/ai-controller.h"
#include "unk/anim-layer.h"
#include "unk/bound-frame.h"
#include "unk/game-ai.h"          // sub_0107320, g_15761d0
#include "unk/gamelib-script.h"   // sub_07dcc00
#include "unk/nav.h"              // Unk_ActionPack
#include "unk/process.h"
#include "unk/script.h"           // LookupPointerOrDefault, sub_0bc4820

// @func 0x001956b0
// Slot +0x10: the base Init, then forget the anim set.
void Unk_CornerController::Init(Unk_NavCharacter* pNavChar, Unk_NavControl* pNavControl)
{
    Unk_AnimActionController::Init(pNavChar, pNavControl);
    m_pAnimSet = NULL;
}

// @func 0x001956d0
// Slot +0x20: reset the action and forget the anim set.
void Unk_CornerController::CtrlVf20()
{
    m_action20.Reset();
    m_pAnimSet = NULL;
}

// @func 0x00195700
// Slot +0x40 (per-frame update [I]): update the action; while it runs past the anim set's
// phase threshold (field_40), notify the character (mode 3) and reset the action.
void Unk_CornerController::UpdateStatus()
{
    Unk_NavCharacter* pChar = GetCharacter();
    if (!pChar)
        return;
    void* pAc = sub_07dcc00(Unk_NavCharProcess(pChar));
    if (!pAc)
        return;
    m_action20.Update(pAc);
    if (m_action20.m_1c == 1 && m_pAnimSet && m_pAnimSet->field_40) {
        const float threshold = *m_pAnimSet->field_40;
        if (m_action20.GetAnimPhase(pAc) >= threshold) {
            Unk_NavCharAnimNotify notify;
            sub_0874e10(&notify, m_action20.m_instanceId);
            notify.field_08 = 0.0f;
            notify.m_mode = 3;
            sub_0872a20(pChar, &notify, "", 0, "");
            m_action20.Reset();
        }
    }
}

// @func 0x00195800
// Slot +0x60: the action is running (m_1c == 1).
bool Unk_CornerController::CtrlVf60() const
{
    return m_action20.m_1c == 1;
}

// @func 0x00195810
// Slot +0x68: slot +0x60.
bool Unk_CornerController::CtrlVf68() const
{
    return CtrlVf60();
}

// @func 0x00195820
// While the action runs (slot +0x60), request state 0x0f17aea1 on it (exit [I]) and notify the
// character (mode 3).
void Unk_CornerController::sub_0195820()
{
    if (!CtrlVf60())
        return;
    Unk_NavCharacter* pChar = GetCharacter();
    void* pAc = sub_07dcc00(Unk_NavCharProcess(pChar));
    m_action20.Request(pAc, 0x0f17aea1, 0, NULL, -1.0f);
    Unk_NavCharAnimNotify notify;
    sub_0874e10(&notify, m_action20.m_instanceId);
    notify.field_08 = 0.0f;
    notify.m_mode = 3;
    sub_0872a20(pChar, &notify, "", 0, "");
}

// @func 0x001958e0
// Value of the character's DC map (slot +0xa78, field_3c) for one of four keys: kind 0 / 2 give
// 0x6c5e0af1 (0x1f4aedcb with b), kind 1 / 3 give 0x1f3c033b (0xc295183e with b); 0 for any
// other kind or without the map.
const void* Unk_CornerController::sub_01958e0(U32 kind, bool b)
{
    const void* pResult = NULL;
    const Unk_DcMap* pMap = (const Unk_DcMap*)LookupPointerOrDefault(Unk_NavCharVfA78(GetCharacter())->field_3c, NULL);
    if (pMap) {
        switch (kind) {
        case 0:
        case 2:
            pResult = (const void*)sub_0bc4820(pMap, b ? 0x1f4aedcb : 0x6c5e0af1);
            break;
        case 1:
        case 3:
            pResult = (const void*)sub_0bc4820(pMap, b ? 0xc295183e : 0x1f3c033b);
            break;
        }
    }
    return pResult;
}

// @func 0x00195970
// Fill *pOut with the character's movement description: frame, skeleton id, anim / nav
// control, the A78 record's two floats with 3 / 75 / 45, and slots +0x660 / sub_0867170 /
// sub_08671d0.  Nothing without pOut or a character.
void Unk_CornerController::sub_0195970(Unk_NavCharMoveRecord* pOut)
{
    Unk_NavCharacter* pChar = GetCharacter();
    Unk_NavCharMoveRecord rec;
    if (!pOut || !pChar)
        return;
    rec.field_b0 = Unk_NavCharSkeletonId(pChar);
    rec.m_frame = Unk_NavCharLocatable(pChar)->m_boundFrame;
    rec.field_e0 = sub_0867170(pChar);
    const Unk_NavCharA78* pA78 = Unk_NavCharVfA78(pChar);
    rec.field_88[0] = 3.0f;
    rec.field_88[1] = pA78->field_14;
    rec.field_88[2] = pA78->field_18;
    rec.field_88[3] = 75.0f;
    rec.field_88[4] = 45.0f;
    rec.field_a0 = sub_07dcc00(Unk_NavCharProcess(pChar));
    rec.field_a8 = sub_08693c0(pChar);
    rec.field_80 = sub_08671d0(pChar);
    rec.field_c0 = Unk_NavCharVf660(pChar);
    *pOut = rec;
}

// @func 0x00195af0
// Slot +0xa8: the pack's frame.
BoundFrame Unk_CornerController::vf_a8(const Unk_ActionPack* pAp) const
{
    return pAp->m_frame;
}

// @func 0x00195b10
// The pack's frame (no `this`: rsi is the pack).  UNRESOLVED: no callers or table references;
// whether it is a static member.
BoundFrame sub_0195b10(const Unk_ActionPack* pAp)
{
    return pAp->m_frame;
}

// @func 0x00195b30
// Empty.  UNRESOLVED: no callers or table references; membership and parameters unknown.
void sub_0195b30()
{
}

// Entry of a definition: request the corner anim `name` on the action at the definition's
// ap reference (blend 0.6 / 0.4, finish condition 1), keep its anim set and set the
// follow-up blend at the pack's frame.  Body of slots +0x90 / +0x98 (identical but for the
// name and the copies of the two constants), so inlined into both. [V]
static inline __attribute__((always_inline)) void Unk_CornerEnter(Unk_CornerController* pCtrl, const Unk_ActionPack* pAp,
                                   const Unk_CornerEntryDef* pDef, U32 name)
{
    Unk_NavCharacter* pChar = pCtrl->GetCharacter();
    void* pAc = sub_07dcc00(Unk_NavCharProcess(pChar));
    const U32 animId = pDef->m_animId;
    if (g_15761d0[0x25b]) {
        // Debug branch: both results unused (draw code compiled out [I]). [V 0x196742]
        Unk_NavCharLocatable(pChar)->m_boundFrame.GetParentSpace();
        Locator loc = ((BoundFrame*)&pDef->m_apRef)->GetLocatorWs();
        (void)loc;
    }
    if (!sub_09f99e0(pAc, animId))
        return;
    sub_0107320(Unk_NavCharProcess(pChar), animId, 0, 0, false);
    pCtrl->m_action20.sub_09c80f0(pAc, name, pDef->field_b0, &pDef->m_apRef, false, false, 0.6f, 0.4f, 1, 2, 0);
    pCtrl->m_pAnimSet = pDef->m_pAnimSet;
    const Unk_AnimActionBlend* pBlend = pDef->m_pAnimSet->m_pBlend;
    BoundFrame frame = pCtrl->vf_a8(pAp);
    pCtrl->m_action20.sub_09c9150(pBlend, frame, false);
}

// @func 0x00196700
// Slot +0x90: enter with name 0x5cb55c8c.
void Unk_CornerController::vf_90(const Unk_ActionPack* pAp, const Unk_CornerEntryDef* pDef)
{
    Unk_CornerEnter(this, pAp, pDef, 0x5cb55c8c);
}

// @func 0x00196830
// Slot +0x98: enter with name 0xd8a7e747.
void Unk_CornerController::vf_98(const Unk_ActionPack* pAp, const Unk_CornerEntryDef* pDef)
{
    Unk_CornerEnter(this, pAp, pDef, 0xd8a7e747);
}

// @func 0x001971a0
// Returns 2.0.  UNRESOLVED: no callers or table references; membership unknown.
float sub_01971a0()
{
    return 2.0f;
}

// @func 0x001971b0
// Factory: a new controller (0xd0 bytes).
Unk_CornerController* sub_01971b0()
{
    return new Unk_CornerController;
}

// @func 0x00197200 sym=_ZN20Unk_CornerControllerD0Ev
// @func 0x001971f0 sym=_ZN20Unk_CornerControllerD2Ev
// Destructor: nothing of its own (D0 0x197200 frees the object).
Unk_CornerController::~Unk_CornerController()
{
}

#include "unk/ai-anim-controllers.h"
using namespace Unk_Ctrl;

#define CORNER_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/controller/corner-controller.cpp"
U32 sub_07cee30(void*,void*,void*,void*,U32,bool);
U32 sub_07cedf0(void*,void*,void*,void*,U32);
void sub_07d1bc0(void*,void*,Unk_MoveCandidate*,U32);
U32 sub_07cf200(void*,U32);
bool sub_07d2400(void*,void*,Unk_MoveCandidate*,U32);
void sub_07d3810(U8*);

// The move selector (TU 812) uses a 0x100-byte stride and skips two
// padding ranges at +0xc4 and +0xf4 in its copy assignment.
struct alignas(16) Unk_CornerCandidate {
    U8 bytes[0x100];
    Unk_CornerCandidate() { sub_07d37c0((Unk_MoveCandidate*)this); }
    static void copy(void* dst,void* src) {
        at<BoundFrame>(dst,0)=at<BoundFrame>(src,0);
        __builtin_memcpy((U8*)dst+0x60,(U8*)src+0x60,0x64);
        __builtin_memcpy((U8*)dst+0xd0,(U8*)src+0xd0,0x24);
    }
    void fill(Unk_NavCharacter* npc,Unk_CornerEntryDef* out,bool random,const Locator* parent) {
        void* def=at<void*>(this,0xe8);
        if (random) {
            RECON_ASSERT(def,"pSelectedEntry->m_pDcDef",CORNER_FILE,"ResolveCornerEntryDef",0x12e);
        } else {
            RECON_ASSERT(def,"pSelectedEntry->m_pDcDef",CORNER_FILE,"UpdateEntry",0x17d);
        }
        auto& frame=at<BoundFrame>(this,0);
        out->m_apRef=frame;
        out->m_animId=random?at<U32>(def,0):at<U32>(this,0xc0);
        out->m_pAnimSet=(Unk_CtrlAnimSet*)def;
        out->field_b4=(out->field_b4&~1)|((at<U8>(def,0x1c)>>4)&1);
        RECON_ASSERT(at<void*>(npc,0xf30),"m_pConfiguration",".\\game/ai/agent/npc.h","GetConfiguration",0x304);
        at<U32>(out,0xa4)=at<U32>(at<void*>(npc,0xf30),0x7c);
        out->field_b0=at<float>(this,0xe4);
        Unk_Mat44 mat;
        for (int j=0;j<4;++j)
            mat.row[j].m=_mm_blend_ps(at<Unk_Vec4>(this,0x80+16*j).m,_mm_set1_ps(j==3?1.f:0.f),8);
        Unk_Vec4 rot;
        sub_0cd1060(&rot,mat);
        if (!parent) {
            out->field_60=mat.row[3];
            out->field_70=rot;
        } else {
            const Locator* binding=frame.GetParentSpace();
            auto pos=binding->m_pos.m+UnkQ_Rotate(binding->m_rot.m,mat.row[3].m);
            auto worldRot=UnkQ_Mul(binding->m_rot.m,rot.m);
            out->field_60.m=UnkQ_InvRotate(parent->m_rot.m,pos-parent->m_pos.m);
            out->field_70.m=UnkQ_Mul(UnkQ_Conj(parent->m_rot.m),worldRot);
        }
    }
};


// @func 0x00195b40
bool sub_0195b40(Unk_CornerController* c,const Unk_NavCharMoveRecord* request,
                 const Unk_ActionPack* pack,bool both,Unk_MoveCandidate* candidate,Unk_CornerEntryDef* out)
{
    auto* npc=c->GetCharacter();
    at<BoundFrame>(npc,0xd0).GetParentSpace();
    RECON_ASSERT(out,"pOutDef",CORNER_FILE,"ResolveCornerEntryDef",0x10f);
    if (!out) return false;
    auto* list=c->sub_01958e0(at<U32>((void*)pack,0xc4),both);
    if (!list) return false;
    BoundFrame ref=c->vf_a8(pack);
    ref.GetLocatorWs();
    Unk_CornerCandidate options[16];
    U32 count=sub_07cee30((void*)request,(void*)list,&ref,options,16,false);
    if (!count) return false;
    auto& chosen=options[sub_0c6f800()%count];
    Unk_CornerCandidate::copy(candidate,&chosen);
    chosen.fill(npc,out,true,nullptr);
    return true;
}

// @func 0x00196010
bool sub_0196010(Unk_CornerController* c,const Unk_NavCharMoveRecord* request,
                 const Unk_ActionPack* pack,Unk_MoveCandidate* candidate)
{
    Unk_CornerCandidate check;
    Unk_CornerCandidate::copy(&check,candidate);
    BoundFrame ref=c->vf_a8(pack);
    sub_07d1bc0((void*)request,&ref,(Unk_MoveCandidate*)&check,1);
    return sub_07cf200(&check,1)!=0;
}

// @func 0x00196120
bool sub_0196120(Unk_CornerController* c,const Unk_ActionPack* pack,bool both,Unk_CornerEntryDef* out)
{
    auto* npc=c->GetCharacter();
    auto& actor=at<BoundFrame>(npc,0xd0);
    const auto* parent=actor.GetParentSpace();
    RECON_ASSERT(out,"outDef",CORNER_FILE,"UpdateEntry",0x157);
    if (!out || (at<U8>((void*)pack,0xb4)&0x12)==2) return false;
    auto* list=c->sub_01958e0(at<U32>((void*)pack,0xc4),both);
    if (!list) return false;
    alignas(16) U8 request[0xf0];
    sub_07d3810(request);
    c->sub_0195970((Unk_NavCharMoveRecord*)request);
    BoundFrame ref=c->vf_a8(pack);
    ref.GetLocatorWs();
    Unk_CornerCandidate options[16];
    if (!sub_07cedf0(request,(void*)list,&ref,options,16)) return false;
    options[0].fill(npc,out,false,parent);
    if (!sub_07d2400(request,out,(Unk_MoveCandidate*)options,0)) return false;
    if (g_15761d0[0x25b]) {
        actor.GetLocatorWs();
        actor.GetLocatorWs();
        actor.GetLocatorWs();
    }
    return true;
}

// @func 0x00196960
float sub_0196960(void*,const Unk_PathWaypoints* path,const Unk_Vec4& point)
{
    float closest=__FLT_MAX__;
    if (!path) return closest;
    RECON_ASSERT(U32(path->m_count)<=64,"m_count >= 0 && m_count <= kMaxCount",
                 "../../shared/src\\gamelib/gameplay/nav/path-waypoints.h","GetWaypointCount",0x26);
    if (U32(path->m_count)>64 || path->m_count<2) return closest;
    // The start point stays fixed in xmm4 for the entire loop.
    auto start=path->m_points[0].m;
    for (int i=1;i<path->m_count;++i) {
        auto edge=path->m_points[i].m-start;
        float lenSq=dot(edge,edge);
        float t=lenSq>0?dot(edge,point.m-start)/lenSq:0;
        auto d=point.m-(start+edge*_mm_set1_ps(t<0?0:t>1?1:t));
        float distance=sqrtf(dot(d,d));
        if (distance<closest) closest=distance;
    }
    return closest;
}

// @func 0x00196b00
bool sub_0196b00(Unk_CornerEntryDef* def,Unk_NavCharacter* npc)
{
    auto parent=*at<BoundFrame>(npc,0xd0).GetParentSpace();
    Locator loc;
    loc.m_pos.m=_mm_setzero_ps();
    loc.m_rot.m=_mm_setr_ps(0,0,0,1);
    auto* entry=sub_09f99e0(anim(npc),def->m_animId);
    if (!entry) return false;
    U32 skel=Unk_NavCharSkeletonId(npc);
    auto base=def->m_apRef.GetLocatorWs();
    if (!sub_09dc800(skel,entry,&base,0xeb87513f,&loc,false,0)) return false;
    Unk_Vec4 pos(UnkQ_InvRotate(parent.m_rot.m,loc.m_pos.m-parent.m_pos.m));
    auto* nav=sub_08693c0(npc);
    if (nav->sub_089f900(pos)) return false;
    skel=Unk_NavCharSkeletonId(npc);
    base=def->m_apRef.GetLocatorWs();
    sub_09dc800(skel,entry,&base,0xeb87513f,&loc,false,1);
    pos.m=UnkQ_InvRotate(parent.m_rot.m,loc.m_pos.m-parent.m_pos.m);
    return !nav->sub_089f900(pos);
}

// @func 0x00196d60
bool Unk_CornerController::vf_a0(const Unk_ActionPack* pack,Unk_CornerEntryDef* out)
{
    auto* npc=GetCharacter();
    Unk_CornerEntryDef entry={};
    entry.field_70.m=_mm_setr_ps(0,0,0,1);
    at<U32>(&entry,0xa4)=1;
    entry.m_apRef=vf_a8(pack);
    auto a=sub_0898be0(pack).m;
    auto b=sub_0898e60(pack).m;
    float cosine=dot(a,b);
    auto delta=_mm_setr_ps(0,0,0,1);
    if (cosine<.999999f) {
        auto axis=_mm_permute_ps(a*_mm_permute_ps(b,9)-b*_mm_permute_ps(a,9),9);
        float length=sqrtf(dot(axis,axis));
        if (length>1e-5f) {
            float s=sqrtf(cosine<1?(1-cosine)*.5f:0)/length;
            float w=sqrtf(cosine>-1?(1+cosine)*.5f:0);
            delta=_mm_blend_ps(axis*_mm_set1_ps(s),_mm_set1_ps(w),8);
        } else if (cosine<0) delta=_mm_setr_ps(0,1,0,0);
    }
    auto rot=entry.m_apRef.GetLocatorWs().m_rot.m;
    entry.m_apRef.sub_0a7c0a0(Unk_Vec4(UnkQ_Mul(rot,delta)));
    for (int attempt=0;attempt<2;++attempt) {
        U32 kind=at<U32>((void*)pack,0xc4);
        if (kind>3) return false;
        U32 id=attempt?((kind&1)?0xab6176a6:0xada4a152):((kind&1)?0x4d999115:0x717e6a34);
        at<U32>(&entry,0xa0)=(kind&1)+1;
        entry.m_animId=sub_09f9960(anim(npc),id).m_animId;
        if (sub_0196b00(&entry,npc)) {
            out->m_apRef=entry.m_apRef;
            __builtin_memcpy((U8*)out+0x60,(U8*)&entry+0x60,0x34);
            __builtin_memcpy((U8*)out+0x98,(U8*)&entry+0x98,0x1d);
            return true;
        }
    }
    return false;
}
