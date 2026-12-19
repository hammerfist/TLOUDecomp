// t1ps4/src/game/ai/controller/traversal-controller.cpp (TU 182, 0x15cde0..0x1631a3, 54 functions).
// Reconstruction by o55-gctl-5 and pending2.  Path from the assert strings of the TU
// 'SelectBestVarTapAnims' at 0x15dda2).
//
// The NPC traversal controller (Unk_TraversalController in unk/ai-controller.h, vtable
// vt_1492680, 39 slots; the jump / vault part is traversal-controller-jump-vault.cpp, TU 194).
// Its state: two anim actions (+0x20, +0xc0), the selected variable traversal anims
// (m_pVarTapAnims +0x288) with the exit index (+0x280), the run state m_state (+0x250) and the
// flag word +0x290.
//
// Name evidence from assert strings.  Roles in comments are INFERRED
// unless marked [V].
#include <stddef.h>
#include <stdint.h>

#include "unk/ai-controller.h"
#include "unk/anim-layer.h"       // AnimAction, Unk_AnimActionEx, sub_09f99e0, sub_09f2960, sub_09dbeb0
#include "unk/bound-frame.h"      // BoundFrame, Locator, UnkQ_Rotate
#include "unk/game-ai.h"          // sub_00c6f50, Unk_TapAnimSetEntry
#include "unk/gamelib-script.h"   // sub_07dcc00
#include "unk/nav.h"              // TraversalActionPack, sub_08990d0
#include "unk/process.h"
#include "unk/simd-vec.h"

// x clamped to [0, 1] (NaN gives 0); the same expression as in TU 194. [V 0x162950..0x162981]
static inline float Unk_Limit01(float x)
{
    return (x <= 1.0f) ? ((0.0f <= x) ? x : 0.0f) : 1.0f;
}

// Flag bits 3..11 of the traversal pack (+0x1a4) tested as one group; the same group as
// npc-action-pack-util.cpp (TU 108) tests. [V 0x161e04..0x161e2e]
static inline bool Unk_TapHasBits3To5(const TraversalActionPack* pTap)
{
    return pTap->m_bit3 || pTap->m_bit4 || pTap->m_bit5;
}
static inline bool Unk_TapHasBits9To11(const TraversalActionPack* pTap)
{
    return pTap->m_bit9 || pTap->m_bit10 || pTap->m_bit11;
}
static inline bool Unk_TapHasBits3To11(const TraversalActionPack* pTap)
{
    return Unk_TapHasBits3To5(pTap) || pTap->m_bit6 || pTap->m_bit7 || pTap->m_bit8 ||
           Unk_TapHasBits9To11(pTap);
}

// @func 0x0015cf50
// Slot +0x20: reset both actions and the traversal state (state 0, no anims selected, flag 6
// set, bits 2..5 and 8..10 cleared, identity pack locator).
void Unk_TraversalController::CtrlVf20()
{
    m_actionC0.Reset();
    m_action20.Reset();
    m_state = 0;
    field_264 = 0.0f;
    field_270 = _mm_setzero_ps();
    m_pVarTapAnims = NULL;
    m_flags2 = 0;
    m_flags3 = 0;
    m_flags4 = 0;
    m_flags5 = 0;
    m_flags6 = 1;
    m_flags8 = 0;
    m_flags9 = 0;
    m_flags10 = 0;
    field_228 = 0.5f;
    field_22c = 0.0f;
    field_230 = 0.0f;
    field_234 = 0.0f;
    field_238 = 1;
    field_240 = _mm_setzero_ps();
    m_apLoc = Locator(_mm_setzero_ps(), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
    field_2c0 = (I32)0xc0000000;
    field_2c8 = -1;
}

// @func 0x0015d250
// None of the flag bits 2..5 is set.  No callers.
bool Unk_TraversalController::sub_015d250() const
{
    return !m_flags2 && !m_flags3 && !m_flags4 && !m_flags5;
}

// @func 0x0015d260
// Request state 0xfa5eb96e on the +0xc0 action (blend -1), then clear flag 10 and the mesh
// handle.  No callers.
void Unk_TraversalController::sub_015d260()
{
    Unk_NavCharacter* pChar = GetCharacter();
    m_actionC0.Request(sub_07dcc00(Unk_NavCharProcess(pChar)), 0xfa5eb96e, 0, NULL, -1.0f);
    m_actionC0.sub_09c9120();
    m_flags10 = 0;
    // Q14: Clear the complete eight-byte mesh ID after the action request.
    __builtin_memset(&m_hMesh220.m_id, 0, sizeof(m_hMesh220.m_id));
}

// @func 0x0015d2c0
// Slot +0x60: busy while the character has a pack (sub_0868880) and either vf_f8 holds, one of
// the actions is running (m_1c == 1), or variable anims are selected with a non-zero state.
bool Unk_TraversalController::CtrlVf60() const
{
    if (!sub_0868880(GetCharacter()))
        return false;
    if (vf_f8())
        return true;
    if (m_actionC0.m_1c == 1)
        return true;
    if (m_action20.m_1c == 1)
        return true;
    if (!m_pVarTapAnims)
        return false;
    return m_state != 0;
}

// @func 0x0015d330
// Variable traversal anims are selected.  No callers.
bool Unk_TraversalController::sub_015d330() const
{
    return m_pVarTapAnims != NULL;
}

// @func 0x0015d8e0
// Empty.  No callers.  UNRESOLVED: parameters and class membership.
void Unk_TraversalController::sub_015d8e0()
{
}

// @func 0x0015dfc0
// Slot +0x80: flag mask for the character's pack: 1 without a traversal pack, 8 when the pack's
// bit 2 is set, 0x80000 when vf_100 accepts the pack's kind byte (+0x1a0), else 1.
U32 Unk_TraversalController::CtrlVf80()
{
    const TraversalActionPack* pAp = (const TraversalActionPack*)sub_0868880(GetCharacter());
    if (!pAp)
        return 1;
    if (pAp->m_type != Unk_ActionPack::kTraversalActionPack)
        return 1;
    if (pAp->m_bit2)
        return 8;
    return vf_100(pAp->field_1a0) ? 0x80000 : 1;
}

// @func 0x0015f3a0
// Play state 0x8aba861d on the +0xc0 action (no ap reference, blend 0 / 0.4 / 0.4, finish
// condition 2), then sub_09c9120.  No callers.
void Unk_TraversalController::sub_015f3a0()
{
    void* pAc = sub_07dcc00(Unk_NavCharProcess(GetCharacter()));
    m_actionC0.sub_09c80f0(pAc, 0x8aba861d, 0.0f, NULL, false, false, 0.4f, 0.4f, 2, 2, 0);
    m_actionC0.sub_09c9120();
}

// @func 0x0015ff80
// Slot +0xd8: empty.
void Unk_TraversalController::vf_d8()
{
}

// @func 0x0015ff90
// Slot +0xf8: flag 6 is clear.
bool Unk_TraversalController::vf_f8() const
{
    return !m_flags6;
}

// @func 0x0015ffa0
// Slot +0x120: offset for this frame [I]: zero without a pack; in state 3 (after sub_018eed0)
// field_270 scaled by blend curve 3 at the phase of the current anim state instance; in state 9
// field_270 * dt / field_264 (refined reciprocal).
Unk_Vec4 Unk_TraversalController::vf_120()
{
    Unk_Vec4 result = _mm_setzero_ps();
    Unk_NavCharacter* pChar = GetCharacter();
    TraversalActionPack* pAp = (TraversalActionPack*)sub_0868880(pChar);
    if (pAp) {
        switch (m_state) {
        case 3: {
            sub_018eed0(pAp);
            void* pAc = sub_07dcc00(Unk_NavCharProcess(pChar));
            const float phase = sub_09fbd50(sub_09fad80(pAc))->sub_09e2e50();
            result = _mm_mul_ps(_mm_set1_ps(sub_09dbeb0(3, phase)), field_270.m);
            break;
        }
        case 9: {
            const float dt = GetProcessDeltaTime();
            result = _mm_mul_ps(_mm_mul_ps(_mm_set1_ps(dt), field_270.m),
                                UnkV_RecipNR(_mm_set1_ps(field_264)));
            break;
        }
        }
    }
    return result;
}

// @func 0x00160090
// Slot +0x100: kind 1 or 2.
bool Unk_TraversalController::vf_100(U32 kind) const
{
    return kind == 1 || kind == 2;
}

// @func 0x001600a0
// The pack's frame (sub_0891390) moved by the offset field_240 rotated into world space.
BoundFrame Unk_TraversalController::sub_01600a0(TraversalActionPack* pAp)
{
    BoundFrame frame = pAp->sub_0891390();
    const __m128 offset = UnkQ_Rotate(frame.GetLocatorWs().m_rot.m, field_240.m);
    const Unk_Vec4 posWs = _mm_add_ps(offset, frame.GetLocatorWs().m_pos.m);
    frame.sub_0a7c000(posWs);
    return frame;
}

// @func 0x00161db0
// Check the anim animId for the character: flag 2 when the anim is missing, flag 5 when it lacks
// channel 0xeb87513f, or lacks 0xcb6a9241 while the pack has any of the bits 3..11.  True when
// neither flag is set.
bool Unk_TraversalController::sub_0161db0(const TraversalActionPack* pAp, U32 animId)
{
    void* pAc = sub_07dcc00(Unk_NavCharProcess(GetCharacter()));
    const Unk_9f99e0_Entry* pAnim = sub_09f99e0(pAc, animId);
    if (!pAnim) {
        m_flags2 = 1;
    } else {
        const void* pChan0 = sub_09f2960(pAnim, 0xeb87513f);
        const void* pChan1 = sub_09f2960(pAnim, 0xcb6a9241);
        if (!pChan0) {
            m_flags5 = 1;
        } else {
            const bool needChan1 = Unk_TapHasBits3To11(pAp);   // computed first [V 0x161e04]
            if (!pChan1 && needChan1)
                m_flags5 = 1;
        }
    }
    return !m_flags2 && !m_flags5;
}

// @func 0x00162230
// Empty.  No callers.  UNRESOLVED: parameters and class membership.
void Unk_TraversalController::sub_0162230()
{
}

// @func 0x00162240
// Sum of field_30 over the entries of the pack's DC anim set that match the character.
// No callers.
I32 Unk_TraversalController::sub_0162240(const TraversalActionPack* pAp)
{
    I32 index = 0;
    I32 sum = 0;
    for (const Unk_TapAnimSetEntry* pEntry = sub_00c6f50(pAp, GetCharacter(), &index); pEntry;
         pEntry = sub_00c6f50(pAp, GetCharacter(), &index)) {
        sum += pEntry->field_30;
        index++;
    }
    return sum;
}

// @func 0x001622b0
// Empty.  No callers.  UNRESOLVED: parameters and class membership.
void Unk_TraversalController::sub_01622b0()
{
}

// @func 0x001622c0
// Empty.  Called from TU 194 with (pack, true).
void Unk_TraversalController::sub_01622c0(TraversalActionPack* pAp, bool b)
{
}

// @func 0x001622d0
// Mesh of the handle +0x220 (NULL when stale).
Unk_NavMesh* Unk_TraversalController::sub_01622d0()
{
    return sub_08990d0(&m_hMesh220);
}

// @func 0x00162950
// Slot +0x108: blend curve field_238 at field_22c clamped to [0, 1].
float Unk_TraversalController::vf_108() const
{
    float t = Unk_Limit01(field_22c);
    return sub_09dbeb0(field_238, t);
}

// @func 0x00162990
// Slot +0x110: 1 when flag 1 is set, else 0.
float Unk_TraversalController::vf_110() const
{
    return m_flags1 ? 1.0f : 0.0f;
}

// @func 0x00163170 sym=_ZN23Unk_TraversalControllerD2Ev
// @func 0x00163180 sym=_ZN23Unk_TraversalControllerD0Ev
// Destructor: nothing of its own (D0 0x163180 frees the object).
Unk_TraversalController::~Unk_TraversalController()
{
}

// @func 0x00163190 sym=_ZN23Unk_TraversalController5vf_b0EPv
// @func 0x001631a0 sym=_ZNK23Unk_TraversalController6vf_118Ev
// (inline in Unk_TraversalController: vf_b0 is empty, vf_118 returns true; emitted here after
// the destructor, in vtable order)

#include "unk/ai-anim-controllers.h"
using namespace Unk_Ctrl;

inline void* operator new(size_t,void* p) noexcept { return p; }
bool sub_0108c00(Unk_NavMesh*);
void* sub_0866fb0(void*,Unk_NavCharacter*);
void sub_0878b00(Unk_CinematicParams*,Unk_ActionPack*,Unk_NavCharacter*);
U32 sub_008edf0(U32);
bool sub_008e8a0(U32*,U32);
void sub_0c84ff0(U32,I32);
#define TAP_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/controller/traversal-controller.cpp"
using TapCtrl=Unk_TraversalController;

static Unk_TapExitList* tapEntries(Unk_VarTapAnims* var) { return at<Unk_TapExitList*>(var,0); }
static U32 tapAnim(void* ac,U32 id) { return sub_09f9960(ac,id).m_animId; }
static U32 tapKey(const TraversalActionPack* pack) { return at<U32>((void*)pack,0x190); }
static Unk_VarTapAnims* tapChoices(const Unk_TapAnimSetEntry* e) { return at<Unk_VarTapAnims*>((void*)e,0x28); }
static Unk_VarTapAnims* tapChoice(const Unk_TapAnimSetEntry* e,U32 i) {
    return (Unk_VarTapAnims*)((U8*)tapChoices(e)+0x28*i);
}
bool SelectBestVarTapAnimsSpan(TapCtrl*,TraversalActionPack*,const Unk_TapAnimSetEntry*,Unk_VarTapAnims**,void*);
bool sub_0160c20(TapCtrl*,TraversalActionPack*,const Unk_TapAnimSetEntry*,Unk_VarTapAnims**,void*);
bool SelectBestVarTapAnimsAngle(TapCtrl*,TraversalActionPack*,const Unk_TapAnimSetEntry*,Unk_VarTapAnims**,void*);


// @func 0x0015cde0 sym=_ZN23Unk_TraversalControllerC2Ev
Unk_TraversalController::Unk_TraversalController()
{
    new((U8*)this+0x160) Unk_CinematicParams();
    m_hMesh220={};
    m_state=0;
    pad_260=0;
    field_264=0;
    m_pVarTapAnims=nullptr;
    field_270.m=_mm_setzero_ps();
    m_exitIndex=0;
    field_2c0=field_2c4=0;
    field_2c8=-1;
    field_22c=field_230=field_234=0;
    field_238=1;
    field_240.m=_mm_setzero_ps();
    at<U16>(this,0x290)=(at<U16>(this,0x290)&0xf080)|0x40;
}


// @func 0x00162a40
Unk_AnimActionController* sub_0162a40()
{
    return new Unk_TraversalController;
}


// @func 0x0015dd50
bool SelectBestVarTapAnims(TapCtrl* ctrl,TraversalActionPack* pack,Unk_VarTapAnims** ppOutAnims,void* pOutEntry)
{
    RECON_ASSERT(pOutEntry,"pOutEntry",TAP_FILE,"SelectBestVarTapAnims",0x3c3);
    RECON_ASSERT(ppOutAnims,"ppOutAnims",TAP_FILE,"SelectBestVarTapAnims",0x3c4);
    if (!Unk_TapHasBits3To11(pack)) return false;
    *ppOutAnims=nullptr;
    auto* set=sub_0090c50(tapKey(pack));
    if (!set) return false;
    U32 kind=at<U32>((void*)set,0x40);
    if (!kind) kind=pack->m_bit6 || Unk_TapHasBits9To11(pack) || pack->m_bit7 ? 2 : 1;
    I32 index=0;
    bool found=false;
    while (!found) {
        auto* e=sub_00c6f50(pack,ctrl->GetCharacter(),&index);
        if (!e) break;
        switch (kind) {
        case 1: found=SelectBestVarTapAnimsSpan(ctrl,pack,e,ppOutAnims,pOutEntry); break;
        case 2: found=sub_0160c20(ctrl,pack,e,ppOutAnims,pOutEntry); break;
        case 3: found=SelectBestVarTapAnimsAngle(ctrl,pack,e,ppOutAnims,pOutEntry); break;
        default: RECON_ASSERTF(false,"0",TAP_FILE,"SelectBestVarTapAnims",0x3f2,"You really shouldn't be here"); break;
        }
    }
    return found;
}


// @func 0x0015dcc0
void Unk_TraversalController::vf_130()
{
    auto* p=GetCharacter();
    if (!m_pVarTapAnims) return;
    auto* pack=(TraversalActionPack*)(sub_0868840(p)?(void*)sub_0868840(p):sub_0868880(p));
    alignas(16) U8 entry[0x100];
    sub_07d37c0((Unk_MoveCandidate*)entry);
    if (pack) SelectBestVarTapAnims(this,pack,&m_pVarTapAnims,entry);
    else m_pVarTapAnims=nullptr;
}


// @func 0x0015e030
void sub_015e030(TapCtrl* ctrl,TraversalActionPack* pack)
{
    auto* p=ctrl->GetCharacter();
    auto* ac=anim(p);
    if (!ac) return;
    auto* overlays=at<Unk_AnimOverlays*>(ac,0x48);
    if (!overlays) return;
    auto* name=slot<const char*>(p,0xa80);
    overlays->sub_09ee180(sub_0108c90(name,"boost-tap-mode",pack->sub_0891a60()),false);
    auto* look=pack->m_bit6?"head-only":"default";
    if (pack->m_bit7) look="head-only";
    overlays->sub_09ee180(sub_0108c90(name,"look",look),false);
}


// @func 0x0015f410
bool sub_015f410(TapCtrl* ctrl,TraversalActionPack* pack,U32 id)
{
    if (!Unk_TapHasBits3To11(pack)) {
        auto* record=sub_0090c20(tapKey(pack));
        if (id) ctrl->sub_0161db0(pack,id);
        else if (record) ctrl->sub_0161db0(pack,at<U32>((void*)record,0x30));
        else ctrl->m_flags2=1;
    } else {
        auto* ac=anim(ctrl->GetCharacter());
        auto*& var=ctrl->m_pVarTapAnims;
        if (var) {
            for (U32 i=0;i<(U32)tapEntries(var)->m_count;++i)
                ctrl->sub_0161db0(pack,tapAnim(ac,tapEntries(var)->m_pData[i].m_animId));
            ctrl->sub_0161db0(pack,tapAnim(ac,var->field_08));
            // The image repeatedly checks the current exit index, not the loop counter.
            for (U32 i=0;i<(U32)var->m_exitList->m_count;++i)
                ctrl->sub_0161db0(pack,tapAnim(ac,ctrl->CurExitAnimRef().m_animId));
        } else ctrl->m_flags2=1;
    }
    return !(at<U8>(ctrl,0x290)&0x3c);
}


// @func 0x0015fe40
bool Unk_TraversalController::vf_d0(Unk_ActionPack* pack,bool b)
{
    if (pack->m_type!=Unk_ActionPack::kTraversalActionPack) return false;
    m_flags10=b;
    auto* p=GetCharacter();
    Unk_CinematicParams params;
    alignas(16) U8 move[0x150];
    sub_0866fb0(move,p);
    if (!vf_90(move,pack,&params) && !vf_98(move,pack,&params)) sub_0878b00(&params,pack,p);
    Enter(pack,&params);
    return true;
}


// @func 0x001629b0
void Unk_TraversalController::sub_01629b0()
{
    auto* p=GetCharacter();
    auto* ctrl=slot<void*>(at<void*>(p,0x610),0x30);
    bool special=sub_0108c00(sub_08990d0(&m_hMesh220));
    if (ctrl) {
        U32 current=sub_08682a0(p);
        U32 wanted=sub_086a2e0(p);
        if ((special?2:wanted)!=current) slot<void>(ctrl,0x220,special?2:wanted);
    }
}


// @func 0x00163160
void sub_0163160() {}


void* sub_09f9630(void*);
void sub_0becb40(void**,void*);
extern U8 g_15207a0[];


// @func 0x0015d010
void Unk_TraversalController::CtrlVf38()
{
    float delta=field_230-field_22c;
    float dt=GetProcessDeltaTime();
    if (delta!=0) {
        float step=(delta<0?-1:1)*dt*field_234;
        float limit=__builtin_fabsf(delta);
        field_22c+=step>limit?limit:step<-limit?-limit:step;
    }
    auto* p=GetCharacter();
    auto* pack=(TraversalActionPack*)sub_0868880(p);
    if (!p || !pack) return;
    auto* ac=anim(p);
    if (!ac) return;
    auto* state=sub_09f9630(ac);
    if (!state) return;
    auto& rate=at<float>(state,0xf8);
    if (rate!=1) {
        float next=rate+dt*field_228;
        rate=(rate>1?next<1:next>1)?1:next;
    }
    bool ready=m_flags6;
    m_flags6=!(at<U8>(this,0x290)&0x3c);
    if (!m_flags6) {
        if (ready) {
            m_actionC0.Request(anim(GetCharacter()),0xfa5eb96e,0,nullptr,-1);
            m_actionC0.sub_09c9120();
            m_flags10=0;
            at<U32>(this,0x220)=0;
        }
    } else if (pack->m_bit7 || pack->m_bit6) sub_016b3d0(this,pack);
    else if (pack->m_bit8) sub_01a15e0(this,pack);
}


// @func 0x0015d740
void sub_015d740(TapCtrl* ctrl,TraversalActionPack* pack)
{
    if (ctrl->m_actionC0.m_1c==1) return;
    auto rot=at<BoundFrame>(pack,0x20).GetLocatorWs().m_rot;
    auto target=pack->sub_0891040();
    auto pos=at<BoundFrame>(ctrl->GetCharacter(),0xd0).GetLocatorWs().m_pos;
    if (!ctrl->m_flags9) return;
    auto delta=pos.m-target.m;
    if ((dot(axisZ(rot.m),delta)<-.25f || dot(delta,delta)>.25f) && g_15207a0[0x94])
        ctrl->m_flags4=1;
}


// @func 0x0015d340
void Unk_TraversalController::UpdateStatus()
{
    auto* p=GetCharacter();
    auto* ac=anim(p);
    m_actionC0.Update(ac);
    m_action20.Update(ac);
    auto* pack=(TraversalActionPack*)sub_0868880(p);
    if (!pack) return;
    if (!m_flags6) {
        auto pos=at<BoundFrame>(p,0xd0).GetLocatorWs().m_pos;
        auto delta=m_flags8?_mm_setzero_ps():pack->sub_0891040().m-pos.m;
        auto step=unit(delta,_mm_setzero_ps())*_mm_set1_ps(GetProcessDeltaTime());
        if (dot(delta,delta)<dot(step,step)) {
            m_flags6=1;
            m_actionC0.sub_09c80f0(ac,0x5d2424dc,0,nullptr,false,false,.4f,.4f,2,2,0);
            m_actionC0.sub_09c9120();
            CtrlVf20();
            step=delta;
        }
        ((NdGameObject*)p)->sub_07cde20(pos.m+step);
    } else if (!m_pVarTapAnims) sub_015d740(this,pack);
    else if (at<U16>(pack,0x1a4)&0xe38) sub_018f340(pack);
    else if (m_state==9) sub_01a15a0(this);
}


// @func 0x0015d8f0
void Unk_TraversalController::CtrlVf50()
{
    auto* p=GetCharacter();
    auto* pack=sub_0868880(p);
    if (!pack) return;
    auto* receiver=Unk_ProcessFromHandle(at<Unk_ProcessHandleRec*>(pack,0x1c0),at<U32>(pack,0x1c8));
    if (!receiver) return;
    auto point=slot<Unk_Vec4>(p,0x9a0);
    auto* parent=at<BoundFrame>(p,0xd0).GetParentSpace();
    auto& start=at<Locator>(p,0x950);
    auto& end=at<Locator>(p,0x110);
    auto position=parent->m_pos.m;
    auto rot=parent->m_rot.m;
    auto local=UnkQ_InvRotate(UnkQ_Mul(rot,end.m_rot.m),point.m-(position+UnkQ_Rotate(rot,end.m_pos.m)));
    Unk_Vec4 prev=position+UnkQ_Rotate(rot,start.m_pos.m)+UnkQ_Rotate(UnkQ_Mul(rot,start.m_rot.m),local);
    U32 stamp=at<U32>(at<void*>(p,0xb0),0x18);
    Unk_BoxedValue out, a[4]={};
    a[0].m_type=a[1].m_type=10;
    sub_0becb40((void**)&a[0].m_value,&prev);
    sub_0becb40((void**)&a[1].m_value,&point);
    a[2].m_type=a[3].m_type=6;
    a[2].m_value=0x3e800000;
    a[3].m_value=stamp;
    auto* sender=(Process*)p;
    sub_0a71ca0(&out,sender->m_pHandle,sender->field_8c,0xa65f2c5f,receiver->m_pHandle,
                receiver->field_8c,a,a+1,a+2,a+3);
}

static void tapLog(I32 kind)
{
    sub_0c84ff0(1,kind);
    sub_0c84ff0(1,0);
}


// @func 0x00162bc0
void sub_0162bc0(Unk_NavCharacter* npc,U32 id,U32 filter)
{
    if (filter!=0x72274d40) return;
    auto* ac=anim(npc);
    U32 key=at<U32>(slot<void*>(npc,0xa78),0x2c);
    auto* set=sub_0090c50(id);
    if (!set) return;
    for (I32 i=0;i<set->m_count;++i) {
        auto& e=set->m_pEntries[i];
        if (e.m_id!=key) continue;
        for (I32 j=0;j<(I32)e.m_numIdsA;++j) {
            U32 mood=0xfa6c3b52;
            sub_008e8a0(&mood,sub_008edf0(e.m_pIdsA[j]));
        }
        for (U32 j=0;j<(U32)e.field_30;++j) {
            auto* var=tapChoice(&e,j);
            auto* entry=tapEntries(var);
            auto* exit=var->m_exitList;
            Locator ref(_mm_setzero_ps(),_mm_setr_ps(0,0,0,1));
            tapAnim(ac,var->field_08);
            bool startOk=false,endOk=false,anyStart=false,anyEnd=false;
            for (U32 k=0;k<(U32)entry->m_count;++k) {
                auto& item=entry->m_pData[k];
                U32 clip=tapAnim(ac,item.m_animId);
                auto* data=sub_09f99e0(ac,clip);
                Locator loc;
                if (!sub_09dcbd0(ac,clip,&ref,&loc,false,0)) { tapLog(1); continue; }
                if (!sub_09df9b0(data,0x14643f16)) tapLog(3);
                if (!sub_09df9b0(data,0x2195b1f1)) tapLog(3);
                anyStart=true;
                if (at<U8>(&item,0x1c)&1) startOk=true;
            }
            for (U32 k=0;k<(U32)exit->m_count;++k) {
                auto& item=exit->m_pData[k];
                U32 clip=tapAnim(ac,item.m_animId);
                auto* data=sub_09f99e0(ac,clip);
                Locator end,prev;
                if (!sub_09dcbd0(ac,clip,&ref,&end,false,1)) { tapLog(1); continue; }
                anyEnd=true;
                if (item.field_04) continue;
                float phase=3*at<float>(at<void*>(data,0x28),0x24);
                if (phase>1) phase=1;
                float duration=sub_09dc500(data);
                if (sub_09dcbd0(ac,clip,&ref,&prev,false,1-phase)) {
                    float t=duration*phase;
                    auto d=prev.m_pos.m-end.m_pos.m;
                    if (__builtin_sqrtf(dot(d,d))/(t>0?t:0)>1) tapLog(3);
                }
                endOk=true;
            }
            if (!startOk) tapLog(1);
            if (!endOk) tapLog(1);
            if (at<U32>((void*)set,0x40)==2 && !anyStart && !anyEnd) tapLog(1);
        }
    }
}


#include "unk/move-candidate.h"
#include "unk/facts.h"
#include "unk/common-audio.h"
#include "unk/sfx-process.h"
void sub_07d3810(U8*);
U32 sub_07cf4a0(void*,void*,void*,void*,U32);
bool sub_0876fe0(Unk_AnimActionController*,const void*,U32,U32);
void sub_08906a0(TraversalActionPack*);
Unk_Vec4 sub_0874130(Character*,Unk_NavMesh*,Unk_NavPoly*,const Unk_Vec4*,float);
struct alignas(16) TapQuery {
    U8 bytes[0xf0];
    TapQuery() { sub_07d3810(bytes); }
};
struct alignas(16) TapCandidate {
    U8 bytes[0x100];
    TapCandidate() { sub_07d37c0((Unk_MoveCandidate*)this); }
    Unk_CurveDesc* info() { return at<Unk_CurveDesc*>(this,0xe8); }
    BoundFrame& frame() { return at<BoundFrame>(this,0); }
    Locator locator() {
        Unk_Mat44 mat;
        for (int j=0;j<4;++j)
            mat.row[j].m=_mm_blend_ps(at<Unk_Vec4>(this,0x80+16*j).m,_mm_set1_ps(j==3?1.f:0.f),8);
        Locator loc;
        sub_0cd1060(&loc.m_rot,mat);
        loc.m_pos=mat.row[3];
        return loc;
    }
    void fill(Unk_CinematicParams* out,TraversalActionPack* pack,const Locator& loc,bool full) {
        out->field_60=loc.m_pos;
        out->field_70=loc.m_rot;
        out->Frame()=frame();
        out->field_b0=at<U32>(this,0xe4);
        out->field_a4=at<U16>(pack,0x1a4)&0x38?2:1;
        out->m_b4=(out->m_b4&~1)|((at<U8>(info(),0x1c)>>4)&1);
        if (full) {
            out->m_b4|=0x10;
            out->field_90=at<U32>(this,0xc0);
            out->field_80=at<Unk_Vec4>(this,0xd0);
            out->field_98=(U64)info();
        }
    }
};


// @func 0x0015e910
void sub_015e910(TapCtrl* ctrl,Unk_ActionPack* pack,TapQuery* out)
{
    auto* p=ctrl->GetCharacter();
    TapQuery local;
    if (!pack || !out || !p) return;
    at<U32>(&local,0xb0)=slot<U32>(p,0x2c0,0);
    at<BoundFrame>(&local,0)=at<BoundFrame>(p,0xd0);
    at<U8>(&local,0xe0)=sub_0867170(p);
    slot<void*>(p,0xa78);
    at<float>(&local,0x88)=3;
    at<float>(&local,0x94)=25;
    at<float>(&local,0x98)=30;
    at<void*>(&local,0xa0)=anim(p);
    at<void*>(&local,0xa8)=sub_08693c0(p);
    at<U32>(&local,0x80)=sub_08671d0(p);
    at<U8>(&local,0xe2)=ctrl->m_flags10;
    at<Unk_Vec4>(&local,0xc0)=slot<Unk_Vec4>(p,0x660);
    at<U8>(&local,0xe3)=1;
    at<BoundFrame>(out,0)=at<BoundFrame>(&local,0);
    at<U32>(out,0x60)=at<U32>(&local,0x60);
    __builtin_memcpy(out->bytes+0x70,local.bytes+0x70,0x44);
    __builtin_memcpy(out->bytes+0xc0,local.bytes+0xc0,0x24);
}


// @func 0x0015e0f0
bool Unk_TraversalController::vf_90(const void*,Unk_ActionPack* ap,Unk_CinematicParams* out)
{
    if (!out || ap->m_type!=Unk_ActionPack::kTraversalActionPack) return false;
    auto* pack=(TraversalActionPack*)ap;
    if (!(at<U16>(pack,0x1a4)&0x8000) && pack->sub_0890650()) sub_08906a0(pack);
    sub_015e030(this,pack);
    if (!Unk_TapHasBits3To11(pack)) {
        auto* p=GetCharacter();
        auto* ac=anim(p);
        BoundFrame frame=at<BoundFrame>(pack,0x20);
        auto* record=(void*)sub_0090c20(tapKey(pack));
        U32 clip=at<U32>(record,0x30);
        if (!clip) return false;
        auto ref=BoundFrame(frame).GetLocatorWs();
        Locator start(_mm_setzero_ps(),_mm_setr_ps(0,0,0,1));
        if (!sub_09dcc40(ac,clip,&ref,&start,false)) return false;
        auto* parent=at<BoundFrame>(p,0xd0).GetParentSpace();
        out->field_60=UnkQ_InvRotate(parent->m_rot.m,start.m_pos.m-parent->m_pos.m);
        out->field_70=UnkQ_Mul(UnkQ_Conj(parent->m_rot.m),start.m_rot.m);
        out->Frame()=frame;
        out->field_b0=0;
        out->field_a4=1;
        out->m_b4=(out->m_b4&~1)|at<U8>(record,0x3c);
        out->field_90=clip;
        return true;
    }
    TapCandidate entry;
    bool ok=SelectBestVarTapAnims(this,pack,&m_pVarTapAnims,&entry);
    m_exitIndex=0;
    if (!m_pVarTapAnims || !tapEntries(m_pVarTapAnims) || !ok) return false;
    entry.fill(out,pack,entry.locator(),true);
    return !(at<U8>(entry.info(),0x1c)&1);
}


// @func 0x0015e4d0
bool Unk_TraversalController::vf_98(const void* src,Unk_ActionPack* ap,Unk_CinematicParams* out)
{
    RECON_ASSERT(out,"pOutDef",TAP_FILE,"ResolveDefaultEntry",0x1b1);
    RECON_ASSERT(ap->m_type==Unk_ActionPack::kTraversalActionPack,"pAp->GetType() == ActionPack::kTraversalActionPack",TAP_FILE,"ResolveDefaultEntry",0x1b2);
    if (!out || !m_pVarTapAnims || !tapEntries(m_pVarTapAnims)) return false;
    BoundFrame ref=at<BoundFrame>(ap,0x20);
    TapQuery query;
    sub_015e910(this,ap,&query);
    TapCandidate entry;
    if (!sub_07cf4a0(&query,tapEntries(m_pVarTapAnims),&ref,&entry,1)) return false;
    RECON_ASSERT(entry.info(),"defaultEntry.m_pDcDef",TAP_FILE,"ResolveDefaultEntry",0x1c5);
    if (!entry.info()) return false;
    auto loc=entry.locator();
    BoundFrame copy=entry.frame();
    auto origin=at<Unk_Vec4>(GetCharacter(),0x110);
    auto* nav=GetNavControl();
    if (nav && __builtin_fabsf((loc.m_pos.m-origin.m)[1])<2 && nav->sub_089f960(loc.m_pos)) {
        auto* p=GetCharacter();
        auto* mesh=sub_08990d0((Unk_NavMeshHandle*)nav);
        auto* poly=sub_08991d0(&at<NavPolyHandle>(nav,8));
        auto point=sub_0874130((Character*)p,mesh,poly,&loc.m_pos,2);
        nav->sub_089fa10(point,&loc.m_pos,1);
    }
    bool ok=sub_0876fe0(this,&entry,at<U32>((void*)src,0x70),!(at<U8>(entry.info(),0x1c)&0x10));
    out->m_b4=(out->m_b4&~0x40)|(ok<<6);
    entry.fill(out,(TraversalActionPack*)ap,loc,true);
    return true;
}


// @func 0x0015eab0
bool Unk_TraversalController::vf_a0(const void* source,Unk_ActionPack* ap,Unk_CinematicParams* out)
{
    if (!m_pVarTapAnims) return true;
    auto* desc=(Unk_CurveDesc*)out->field_98;
    if (!tapEntries(m_pVarTapAnims) || !desc) return false;
    GetCharacter();
    if (at<U8>(desc,0x1c)&1) return vf_98(source,ap,out);
    TapQuery query;
    sub_015e910(this,ap,&query);
    TapCandidate entry;
    if (!sub_07d1150(&query,desc,(U8*)ap+0x20,(Unk_MoveCandidate*)&entry)) return false;
    bool ok=sub_0876fe0(this,&entry,at<U32>((void*)source,0x70),!(at<U8>(entry.info(),0x1c)&0x10));
    out->m_b4=(out->m_b4&~0x40)|(ok<<6);
    entry.fill(out,(TraversalActionPack*)ap,entry.locator(),false);
    return true;
}


// @func 0x0015f570
void Unk_TraversalController::sub_015f570(StringId32 msg,Unk_NavCharacter* p,TraversalActionPack* pack)
{
    if (!pack) {   // the assert block ends in the epilogue (0x15f7f1..0x15f831)
        RECON_ASSERT(false,"pTap",TAP_FILE,"RequestDialog",0x893);
        return;
    }
    FactEntry buffer[16];
    FactDictionary facts={buffer,16,0};
    auto set=[&](U32 key,U32 value,U32 type) {
        Unk_BoxedValue v={value,0,type};
        FactEntry entry(key,v);
        sub_0007480(&facts,&entry);
    };
    set(0xb01c028e,at<U32>(p,0xa8),3);
    set(0x7dbc3381,at<U32>(pack,0xb0),3);
    set(0xea195127,slot<U32>(pack,0x28),3);
    set(0x60f7a5e9,0,1);
    sub_0016fc0(g_1565d90,msg,&facts,&g_16207d0,nullptr);
}


// @func 0x00160160
BoundFrame Unk_TraversalController::sub_0160160(TraversalActionPack* pack,U32 id)
{
    auto* p=GetCharacter();
    auto* ac=anim(p);
    BoundFrame ref=pack->sub_0891390();
    auto offset=UnkQ_Rotate(ref.GetLocatorWs().m_rot.m,field_240.m);
    ref.sub_0a7c000(offset+ref.GetLocatorWs().m_pos.m);
    auto* clip=sub_09f99e0(ac,id);
    auto& frame=at<BoundFrame>(pack,0x20);
    Locator start,end;
    U32 skel=slot<U32>(p,0x2c0,0);
    auto origin=frame.GetLocatorWs();
    sub_09dc800(skel,clip,&origin,0xeb87513f,&start,false,0);
    skel=slot<U32>(p,0x2c0,0);
    auto dest=ref.GetLocatorWs();
    sub_09dc800(skel,clip,&dest,0xcb6a9241,&end,false,0);
    BoundFrame result=at<BoundFrame>(pack,0xd0);
    if (*(Unk_Binding*)&result==*(Unk_Binding*)&frame)
        result.sub_0a7c000((end.m_pos.m-start.m_pos.m)+frame.GetLocatorWs().m_pos.m);
    else {
        Locator aligned;
        sub_09dce40(slot<U32>(p,0x2c0,0),clip,&end,&aligned,false,0);
        result.SetLocatorWs(aligned);
    }
    return result;
}


// @func 0x001603e0
BoundFrame sub_01603e0(TapCtrl* ctrl,TraversalActionPack* pack,U32 clip,float* error,Unk_Vec4* offset)
{
    auto& end=at<BoundFrame>(pack,0xd0);
    auto* ac=anim(ctrl->GetCharacter());
    auto ref=end.GetLocatorWs();
    Locator loc(_mm_setzero_ps(),_mm_setr_ps(0,0,0,1));
    sub_09dcbd0(ac,clip,&ref,&loc,false,1);
    ref=end.GetLocatorWs();
    auto target=pack->sub_0891040();
    auto ideal=UnkQ_InvRotate(ref.m_rot.m,target.m-ref.m_pos.m);
    auto actual=UnkQ_InvRotate(ref.m_rot.m,loc.m_pos.m-ref.m_pos.m);
    auto delta=actual-ideal;
    BoundFrame result=end;
    result.sub_0a7c000((target.m-loc.m_pos.m)+result.GetLocatorWs().m_pos.m);
    *error=__builtin_sqrtf(dot(delta,delta));
    if (offset) offset->m=actual;
    return result;
}


#include "unk/state-script.h"
void sub_0107320(Process*,U32,U32,U32,bool);
void sub_0874e20(Unk_NavCharAnimNotify*,U32);
Process* sub_0a6c2d0(const RigidBody*);


// @func 0x00161e80
void sub_0161e80(TapCtrl* ctrl,TraversalActionPack* pack)
{
    auto* ac=anim(ctrl->GetCharacter());
    auto* set=ctrl->m_pAnimSet;
    if (!set) return;
    U32 entry=tapAnim(ac,set->m_animId);
    tapAnim(ac,ctrl->m_pVarTapAnims->field_08);
    U32 exit=tapAnim(ac,ctrl->CurExitAnimRef().m_animId);
    BoundFrame end=ctrl->sub_0160160(pack,exit);
    TapQuery query;
    sub_015e910(ctrl,pack,&query);
    auto& frame=at<BoundFrame>(pack,0x20);
    BoundFrame start=frame;
    TapCandidate candidate;
    if (sub_07d1150(&query,(Unk_CurveDesc*)set,&frame,(Unk_MoveCandidate*)&candidate))
        start=candidate.frame();
    auto sample=[&](BoundFrame& f,U32 clip) {
        Locator ref=f.GetLocatorWs(), out;
        sub_09dcc40(ac,clip,&ref,&out,false);
        ref=f.GetLocatorWs();
        sub_09dcbd0(ac,clip,&ref,&out,false,1);
    };
    sample(start,entry);
    sample(end,exit);
    for (int i=0;i<2;++i) at<BoundFrame>(pack,0xd0).GetLocatorWs();
    for (int i=0;i<2;++i) end.GetLocatorWs();
    for (int i=0;i<2;++i) ctrl->sub_01600a0(pack).GetLocatorWs();
}


// @func 0x001622e0
void Unk_TraversalController::sub_01622e0(TraversalActionPack* pack,U32 id,const BoundFrame* ref,
                                                U32 name,U32 finish,U32* out,const Unk_AnimActionBlend* blend,
                                                bool useAction20)
{
    auto* p=GetCharacter();
    auto* ac=anim(p);
    auto& action=useAction20?m_action20:m_actionC0;
    auto* clip=sub_09f99e0(ac,id);
    if (!clip) return;
    sub_0107320((Process*)p,id,0,0,false);
    if (name==0x13fe1164) {
        action.Request(ac,name,finish,ref,-1);
        action.sub_09c9120();
        if (out) *out=0;
        return;
    }
    bool entry=m_state==1 || m_state==5 || m_state==8;
    float duration=sub_09dc500(clip);
    float phase=0, fade=0;
    if (entry && !m_flags10) {
        float minimum=duration<.3f?duration:.3f;
        fade=duration/3>minimum?duration/3:minimum;
    }
    if (entry && ref) {
        phase=at<float>(this,0x210);
        auto* set=m_pAnimSet;
        auto& current=at<BoundFrame>(this,0x160);
        if (!m_flags10) {
            fade=duration*(1-phase);
            if (fade>.5f) fade=.5f;
        }
        action.sub_09c80f0(ac,name,phase,&current,false,false,fade,fade,finish,2,0);
        action.sub_09c9120();
        auto* data=at<void*>(clip,0x28);
        float seconds=at<float>(data,0x28)*at<float>(data,0x2c);
        if (set && set->m_pBlend) blend=set->m_pBlend;
        Unk_AnimActionBlend local;
        if (blend) local=*blend;
        else {
            float end=at<U16>(pack,0x1a4)&0x2000?set->field_10:1;
            local={phase,seconds*Unk_Limit01(end-phase),2};
        }
        action.sub_09c9150(&local,at<BoundFrame>(pack,0x20),true);
    } else {
        action.sub_09c80f0(ac,name,0,ref,false,false,fade,fade,finish,2,0);
        action.sub_09c9120();
    }
    if (out) __builtin_memcpy(out,&phase,4);
    Unk_NavCharAnimNotify notify;
    sub_0874e10(&notify,action.m_instanceId);
    notify.field_0c=name;
    notify.field_08=0;
    notify.m_mode=3;
    notify.field_04=-1;
    sub_0872a20(p,&notify,"",0,"");
}

static void tapEvent(TapCtrl* ctrl,Unk_NavCharacter* p,TraversalActionPack* pack,U32 msg)
{
    Unk_BoxedValue a={at<U32>(p,0xa8),0,3}, b={at<U32>(pack,0xb0),0,3}, c={tapKey(pack),0,3}, d={};
    sub_0777390(&g_1642b90,msg,&a,&b,&c,&d);
    ctrl->sub_015f570(msg,p,pack);
}


// @func 0x00162670
void Unk_TraversalController::sub_0162670(TraversalActionPack* pack,Unk_AnimStateInstance* instance)
{
    auto* p=GetCharacter();
    if (!p) return;
    auto* ac=anim(p);
    auto* layer=ac?sub_09fad80(ac):nullptr;
    auto* current=layer?sub_09fbd30(layer):nullptr;
    Unk_NavCharAnimNotify notify;
    if (instance) {
        sub_0874e20(&notify,at<U32>(instance,0x164));
        notify.field_08=instance->sub_09e2e50();
    } else if (current) {
        sub_0874e20(&notify,at<U32>((void*)current,0x164));
        notify.field_08=0;
    }
    notify.m_mode=m_pVarTapAnims && m_pVarTapAnims->m_exitList && HasCurExitAnim() &&
                  CurExitAnimRef().field_04 ? Unk_NavCharField668(p):3;
    sub_0872a20(p,&notify,"",0,"");
    m_state=0;
    m_apLoc=Locator(_mm_setzero_ps(),_mm_setr_ps(0,0,0,1));
    field_2c0=0xc0000000;
    tapEvent(this,p,pack,0xecc56aa8);
    auto* body=Unk_NavCharLocatable(p)->m_boundFrame.m_handle.ToBody();
    if (body && sub_0a6c2d0(body)) {
        auto* sender=(Process*)p;
        auto* target=sub_0a6c2d0(body);
        Unk_BoxedValue out, args[4]={};
        args[0].m_type=13;
        sub_0becb40((void**)&args[0].m_value,(U8*)pack+0xd0);
        sub_0a71ca0(&out,sender->m_pHandle,sender->field_8c,0xa22d7683,
                    target?target->m_pHandle:nullptr,target?target->field_8c:0,args,args+1,args+2,args+3);
    }
}


const char* sub_00c6f00(const TraversalActionPack*);


// @func 0x0015f840
void sub_015f840(TapCtrl* ctrl,TraversalActionPack* pack,U32 id)
{
    auto* p=ctrl->GetCharacter();
    auto* ac=anim(p);
    sub_0107320((Process*)p,id,0,0,false);
    BoundFrame ref=at<BoundFrame>(ctrl,0x160);
    auto forward=axisZ(at<BoundFrame>(ctrl,0x160).GetLocatorWs().m_rot.m);
    auto facing=axisZ(at<BoundFrame>(ctrl->GetCharacter(),0xd0).GetLocatorWs().m_rot.m);
    float d=dot(forward,facing);
    float weight=Unk_Limit01(__builtin_fabsf(acosf(d<-1?-1:d>1?1:d))/3.14159265f);
    float fade=weight+(1-weight)*.3f;
    auto& action=ctrl->m_actionC0;
    action.sub_09c80f0(ac,0xe5dfb0f0,0,&ref,false,false,fade,weight+(1-weight)*.2f,3,2,0);
    action.sub_09c9120();
    Unk_NavCharAnimNotify notify;
    sub_0874e10(&notify,action.m_instanceId);
    notify.field_0c=0xe5dfb0f0;
    notify.field_08=0;
    notify.m_mode=3;
    sub_0872a20(p,&notify,"",0,"");
    if (ctrl->m_flags9) {
        float error;
        BoundFrame adjusted=sub_01603e0(ctrl,pack,id,&error,nullptr);
        float& limit=at<float>(g_15207a0,0x98);
        if (g_15207a0[0x94] && error>limit) ctrl->m_flags4=1;
        if (error>limit || !(ref==adjusted)) {
            if (auto* clip=sub_09f99e0(ac,id)) {
                action.sub_09c80f0(ac,0xe5dfb0f0,0,&adjusted,false,false,fade,sub_09dc500(clip),3,2,0);
                action.sub_09c9120();
                sub_0874e10(&notify,action.m_instanceId);
                sub_0872a20(p,&notify,"",0,"");
            }
        }
    }
}


// @func 0x0015eca0
void Unk_TraversalController::Enter(Unk_ActionPack* ap,const Unk_CinematicParams* params)
{
    // BoundFrame assignment followed by the two populated ranges, excluding alignment gaps.
    auto& saved=at<Unk_CinematicParams>(this,0x160);
    saved.m_frame=params->m_frame;
    saved.field_60=params->field_60;
    saved.field_70=params->field_70;
    saved.field_80=params->field_80;
    saved.field_90=params->field_90;
    __builtin_memmove((U8*)&saved+0x98,(const U8*)params+0x98,0x1d);
    m_flags1=0;
    field_234=field_230=field_22c=0;
    field_238=1;
    field_240.m=_mm_setzero_ps();
    RECON_ASSERT(ap->m_type==Unk_ActionPack::kTraversalActionPack,"pActionPack->GetType() == ActionPack::kTraversalActionPack",TAP_FILE,"Enter",0x239);
    if (ap->m_type!=Unk_ActionPack::kTraversalActionPack) return;
    auto* pack=(TraversalActionPack*)ap;
    auto* p=GetCharacter();
    auto* ac=anim(p);
    if (Unk_TypeRecordIsA(((Process*)p)->field_38,g_156feb0)) {
        if (auto* ctrl=at<void*>(p,0xf60)) slot<void>(ctrl,0x60);
    }
    sub_08990b0(&m_hMesh220,sub_0891af0(ap));
    m_flags9=1;
    U32 fallback=0;
    if (!Unk_TapHasBits3To11(pack)) {
        if (auto* def=sub_0090c20(tapKey(pack))) fallback=at<U32>((void*)def,0x30);
    }
    U32 id=params->field_90?params->field_90:fallback;
    sub_015e030(this,pack);
    m_flags0=!m_pVarTapAnims || !CurExitAnimRef().field_04;
    auto* info=sub_09f9630(ac);
    RECON_ASSERT(info,"pInfo",TAP_FILE,"Enter",0x259);
    auto& mode=at<U32>(info,0xfc);
    mode=0;
    auto delta=at<Unk_Vec4>(this,0x1e0).m;
    auto velocity=slot<Unk_Vec4>(p,0x660);
    float len=UnkV_SafeSqrt(UnkV_Dot3(delta,delta))[0];
    float rate=len>0?dot(unit(delta,_mm_setzero_ps()),velocity.m)/len:1;
    rate=rate<.5f?.5f:rate>1.125f?1.125f:rate;
    field_228=.5f;
    if (rate!=1) {
        auto* set=m_pAnimSet;
        auto* clip=sub_09f99e0(ac,id);
        if (set && clip) {
            float phase=set->field_10-at<float>(this,0x210);
            if (phase<=0) rate=1;
            else {
                auto* data=at<void*>(clip,0x28);
                field_228=(1-rate)/(phase*(at<float>(data,0x28)*at<float>(data,0x2c)));
            }
        }
    }
    at<float>(info,0xf8)=rate;
    if (!id || !sub_015f410(this,pack,id)) {
        if (!id) sub_00c6f00(pack);
        mode=m_flags0?0xcb9918bf:0x812b8345;
        m_actionC0.sub_09c80f0(anim(GetCharacter()),0x8aba861d,0,nullptr,false,false,.4f,.4f,2,2,0);
        m_actionC0.sub_09c9120();
        m_flags6=0;
        if (!id) m_flags2=1;
        return;
    }
    Unk_BoxedValue a={at<U32>(p,0xa8),0,3},b={at<U32>(pack,0xb0),0,3},empty[2]={};
    sub_0777390(&g_1642b90,0x2cfc5458,&a,&b,empty,empty+1);
    sub_015f570(0x2cfc5458,GetCharacter(),pack);
    if (at<U16>(pack,0x1a4)&0xe38) sub_0190580(pack);
    else if (pack->m_bit7 || pack->m_bit6) sub_016bb10(this,pack);
    else if (pack->m_bit8) sub_01a1e40(this,pack);
    else {
        mode=m_flags0?0xcb9918bf:0x812b8345;
        sub_015f840(this,pack,id);
    }
}


U32 sub_07cedf0(void*,void*,void*,void*,U32);
U32 sub_07cee30(void*,void*,void*,void*,U32,bool);
U32 sub_07d1c70(Unk_MoveCandidate*,U32,BoundFrame*);
struct Unk_0899d50_Rec;
Unk_Vec4 sub_0899d50(const Unk_0899d50_Rec*);

static bool tapMatches(TraversalActionPack* pack,Unk_VarTapAnims* var)
{
    bool reverse=at<U8>(var,0x18)!=0;
    return !((pack->m_bit9 || pack->m_bit6) && reverse) &&
           !((pack->m_bit10 || pack->m_bit7) && !reverse);
}

static void copyTapEntry(void* out,TapCandidate& entry)
{
    at<BoundFrame>(out,0)=entry.frame();
    __builtin_memcpy((U8*)out+0x60,entry.bytes+0x60,0x64);
    __builtin_memcpy((U8*)out+0xd0,entry.bytes+0xd0,0x24);
}


// @func 0x00160650
bool SelectBestVarTapAnimsSpan(TapCtrl* ctrl,TraversalActionPack* pack,const Unk_TapAnimSetEntry* set,
                                        Unk_VarTapAnims** out,void* selected)
{
    auto* ac=anim(ctrl->GetCharacter());
    auto& frame=at<BoundFrame>(pack,0x20);
    BoundFrame target=frame;
    Locator loc=frame.GetLocatorWs();
    auto dest=pack->sub_0891040();
    auto span=dest.m-sub_0899d50((const Unk_0899d50_Rec*)pack).m;
    TapQuery query;
    sub_015e910(ctrl,pack,&query);
    float best=3.402823466e38f;
    bool ok=false;
    for (U32 i=0;i<(U32)set->field_30;++i) {
        auto* var=tapChoice(set,i);
        if (!tapMatches(pack,var)) continue;
        U32 exit=tapAnim(ac,var->m_exitList->m_pData[0].m_animId);
        Locator end;
        if (!sub_09dcbd0(anim(ctrl->GetCharacter()),exit,&loc,&end,false,1)) continue;
        TapCandidate items[32];
        U32 n=sub_07cedf0(&query,tapEntries(var),&target,items,32);
        if (!n) n=sub_07cf4a0(&query,tapEntries(var),&target,items,32);
        for (U32 j=0;j<n;++j) {
            auto* desc=items[j].info();
            RECON_ASSERT(desc,"entry.m_pDcDef",TAP_FILE,"SelectBestVarTapAnimsSpan",0x51f);
            Locator start;
            if (!sub_09dcbd0(ac,at<U32>(desc,0),&loc,&start,false,at<float>(desc,0x10))) continue;
            auto travel=end.m_pos.m-start.m_pos.m;
            if (dot(travel,travel)<1.17549435e-38f) continue;
            auto diff=span-travel;
            float error=dot(diff,diff);
            if (error<best) {
                best=error;
                *out=var;
                ok=!(at<U8>(desc,0x1c)&1);
                copyTapEntry(selected,items[j]);
            }
        }
    }
    return ok;
}


// @func 0x00161760
bool SelectBestVarTapAnimsAngle(TapCtrl* ctrl,TraversalActionPack* pack,const Unk_TapAnimSetEntry* set,
                                         Unk_VarTapAnims** out,void* selected)
{
    auto* p=ctrl->GetCharacter();
    auto* ac=anim(p);
    auto forward=axisZ(at<BoundFrame>(p,0xd0).GetLocatorWs().m_rot.m);
    auto& frame=at<BoundFrame>(pack,0x20);
    BoundFrame target=frame;
    Locator loc=frame.GetLocatorWs();
    TapQuery query;
    sub_015e910(ctrl,pack,&query);
    float best=3.402823466e38f;
    bool ok=false;
    for (U32 i=0;i<(U32)set->field_30;++i) {
        auto* var=tapChoice(set,i);
        if (!tapMatches(pack,var)) continue;
        U32 exit=tapAnim(ac,var->m_exitList->m_pData[0].m_animId);
        Locator end;
        if (!sub_09dcbd0(anim(ctrl->GetCharacter()),exit,&loc,&end,false,1)) continue;
        TapCandidate items[32];
        U32 n=sub_07cee30(&query,tapEntries(var),&target,items,32,false);
        for (U32 j=0;j<n;++j) {
            auto* desc=items[j].info();
            RECON_ASSERT(desc,"entry.m_pDcDef",TAP_FILE,"SelectBestVarTapAnimsAngle",0x598);
            Locator start(_mm_setzero_ps(),_mm_setr_ps(0,0,0,1));
            if (!sub_09dcbd0(anim(ctrl->GetCharacter()),at<U32>(desc,0),&loc,&start,false,at<float>(desc,0xc))) continue;
            float d=dot(axisZ(start.m_rot.m),forward);
            float error=acosf(d<-1?-1:d>1?1:d)*57.29578f;
            if (error<best) {
                best=error;
                *out=var;
                ok=!(at<U8>(desc,0x1c)&1);
                copyTapEntry(selected,items[j]);
            }
        }
    }
    return ok;
}


// @func 0x00160c20
bool sub_0160c20(TapCtrl* ctrl,TraversalActionPack* pack,const Unk_TapAnimSetEntry* set,
                          Unk_VarTapAnims** out,void* selected)
{
    auto* p=ctrl->GetCharacter();
    U32 skel=slot<U32>(p,0x2c0,0);
    auto* ac=anim(p);
    TapQuery query;
    sub_015e910(ctrl,pack,&query);
    auto& frame=at<BoundFrame>(pack,0x20);
    BoundFrame target=frame;
    Locator start=frame.GetLocatorWs(), end=pack->sub_0891390().GetLocatorWs();
    U16 flags=at<U16>(pack,0x1a4);
    auto dest=pack->sub_0891040();
    auto from=sub_0899d50((const Unk_0899d50_Rec*)pack);
    float height=dest.m[1]-from.m[1];
    if (flags&0x200) height=__builtin_fabsf(end.m_pos.m[1]-from.m[1]);
    else if (flags&0x400) height=__builtin_fabsf(start.m_pos.m[1]-dest.m[1]);
    slot<void*>(p,0x30);
    sub_00c6f00(pack);
    auto sign=[](float x){ return x<0?-1:x>0?1:0; };
    float best=3.402823466e38f;
    bool shortSpan=true,ok=false;
    Unk_VarTapAnims* choice=nullptr;
    for (U32 i=0;i<(U32)set->field_30;++i) {
        auto* var=tapChoice(set,i);
        if (!tapMatches(pack,var)) continue;
        U32 clip=tapAnim(ac,tapEntries(var)->m_pData[0].m_animId);
        float h=0;
        if (auto* range=at<float*>(var,0x20)) {
            h=height<range[0]?range[0]:height>range[1]?range[1]:height;
        } else if (flags&0xe00) {
            if (auto* data=sub_09f99e0(ac,clip)) {
                Locator a,b;
                if (!sub_09dc5f0(skel,data,0xeb87513f,&a,false,false,0,0) ||
                    !sub_09dc5f0(skel,data,0xcb6a9241,&b,false,false,0,0)) continue;
                h=a.m_pos.m[1]+__builtin_fabsf(b.m_pos.m[1]-a.m_pos.m[1]);
            }
        } else {
            Locator a,b;
            if (!sub_09dcbd0(ac,clip,&start,&a,false,0)) continue;
            U32 exit=tapAnim(ac,var->m_exitList->m_pData[0].m_animId);
            if (!sub_09dcbd0(ac,exit,&start,&b,false,1)) continue;
            h=b.m_pos.m[1]-a.m_pos.m[1];
        }
        if (sign(h)!=sign(height)) continue;
        float error=__builtin_fabsf(__builtin_fabsf(h)-__builtin_fabsf(height));
        bool low=height>0 && __builtin_fabsf(height)>__builtin_fabsf(h)+.1f;
        if (!shortSpan && (low || error>best)) continue;
        best=error;
        shortSpan=low;
        choice=var;
        TapCandidate items[32];
        U32 n=sub_07cf4a0(&query,tapEntries(var),&target,items,32);
        ok=n!=0;
        if (n) copyTapEntry(selected,items[sub_07d1c70((Unk_MoveCandidate*)items,n,&target)]);
    }
    if (choice) {
        TapCandidate items[32];
        U32 n=sub_07cedf0(&query,tapEntries(choice),&target,items,32);
        if (n) {
            copyTapEntry(selected,items[sub_07d1c70((Unk_MoveCandidate*)items,n,&target)]);
            ok=true;
        }
        *out=choice;
    }
    return ok;
}
