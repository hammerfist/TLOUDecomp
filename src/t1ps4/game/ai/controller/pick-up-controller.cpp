// t1ps4/src/game/ai/controller/pick-up-controller.cpp (TU 188, 0x16c0e0..0x16f44d, 28 functions;
// first 20 reconstructed here).  Reconstruction by o55-gctl-1.  Path from the assert strings of
// UpdateStatus (0x16c330).
//
// The NPC pick-up controller (class Unk_PickUpController in unk/ai-controller.h, name INFERRED
// from the file name; vtable vt_1492bd8, 0x230 bytes).  m_state (+0x220): 1 reaching for the
// item, 2 picked up, 3 pick-up anim, 4 / 5 finishing [I roles]; UpdateStatus [string-evidence]
// steps it.  Process handles at +0xc0 / +0xd0 / +0xe0 / +0xf0 are resolved with the inlined
// access hooks (Unk_ProcessFromHandle).
//
// Eight remaining animation and pickup functions reconstructed by pending2.
#include <stddef.h>
#include <stdint.h>

#include "unk/ai-controller.h"
#include "unk/anim-layer.h"       // Unk_AnimOverlays
#include "unk/assert.h"
#include "unk/bound-frame.h"
#include "unk/game-ai.h"          // g_156feb0, PickupItemImmediate, sub_0105710, sub_0869210
#include "unk/game-object.h"
#include "unk/gamelib-script.h"   // sub_07dcc00
#include "unk/process.h"
#include "unk/script.h"           // LookupPointerOrDefault, LookupPointer, sub_0bc4820, sub_0be8610

inline void* operator new(size_t, void* p) noexcept { return p; }   // placement new (no <new>)

#define PICK_UP_CONTROLLER_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/controller/pick-up-controller.cpp"

static inline Process* Unk_HandleProcess(const Unk_ProcessHandle& h)
{
    return Unk_ProcessFromHandle(h.m_pRec, h.m_id);
}

static inline void Unk_SetHandle(Unk_ProcessHandle& h, Process* p)
{
    Unk_ProcessHandleRec* pRec = NULL;
    U32 id = 0;
    if (p) {
        pRec = p->m_pHandle;
        id = p->field_8c;
    }
    h.m_pRec = pRec;
    h.m_id = id;
}

// Anim control +0x48: the overlay set. [V 0x16f0a7]
static inline Unk_AnimOverlays* Unk_AnimControlOverlays(void* pAnimControl)
{
    return *(Unk_AnimOverlays**)((U8*)pAnimControl + 0x48);
}

// @func 0x0016c0e0
// The DC record named by entry `key` of the DC map `mapId`, or NULL.  `this` (rdi) is not read:
// the arguments arrive in esi / edx [V 0x16c0e7].
const void* Unk_PickUpController::sub_016c0e0(U32 key, U32 mapId) const
{
    const void* pResult = NULL;
    if (const Unk_DcMap* pMap = (const Unk_DcMap*)LookupPointerOrDefault(mapId, NULL)) {
        const U32* pEntry = (const U32*)sub_0bc4820(pMap, key);
        if (pEntry && *pEntry)
            pResult = LookupPointer(*pEntry);
    }
    return pResult;
}

// @func 0x0016c130
// Entry (p +0x18) of the DC map 0xa24498ec, or NULL (prototype of unk/game-ai.h: a float
// threshold).  UNRESOLVED: the type of p (callers 0x10b670, 0x230d70).
const float* sub_016c130(const void* p)
{
    const float* pResult = NULL;
    if (const Unk_DcMap* pMap = (const Unk_DcMap*)LookupPointerOrDefault(0xa24498ec, NULL))
        pResult = (const float*)sub_0bc4820(pMap, *(const U32*)((const U8*)p + 0x18));
    return pResult;
}

// @func 0x0016c170
Unk_PickUpParams::Unk_PickUpParams()
{
    field_00 = 0;
    sub_0a7b8e0((BoundFrame*)m_frame10);   // UNRESOLVED: the image passes a second (zero) argument
    new (m_frame70) BoundFrame();
    field_d0 = 1.0f;
}

inline Unk_PickUpController::Unk_PickUpController()
{
    m_hC0.m_pRec = NULL;
    m_hC0.m_id = 0;
    m_hD0.m_pRec = NULL;
    m_hD0.m_id = 0;
    m_hE0.m_pRec = NULL;
    m_hE0.m_id = 0;
    m_hF0.m_pRec = NULL;
    m_hF0.m_id = 0;
    field_100 = _mm_setzero_ps();
    field_110 = 0;
    field_114 = 0;
    m_hAp = 0xffffffff;
    field_11c = 0;
    field_126 = 0;
    field_124 = 0;
    field_125 = 0;
    field_120 = 0;
    m_state = 0;
}

// @func 0x0016c1b0
// Factory: a new controller (0x230 bytes).
Unk_PickUpController* sub_016c1b0()
{
    return new Unk_PickUpController;
}

// @func 0x0016c2d0 sym=_ZN20Unk_PickUpControllerD0Ev
// @func 0x0016c2c0 sym=_ZN20Unk_PickUpControllerD2Ev
// Destructor: nothing of its own (D0 0x16c2d0 frees the object).
Unk_PickUpController::~Unk_PickUpController()
{
}

// @func 0x0016c2e0
// Slot +0x38: with a character, a process from slot +0xe8 and sub_0869260, run slot +0x98.
void Unk_PickUpController::CtrlVf38()
{
    Unk_NavCharacter* pChar = GetCharacter();
    Process* p = vf_e8();
    if (pChar && p && sub_0869260(pChar))
        vf_98();
}

// @func 0x0016c330
// Name: UpdateStatus [string-evidence: assert function name].  Update the action, then step
// m_state (see the file header).
void Unk_PickUpController::UpdateStatus()
{
    Unk_NavCharacter* pChar = GetCharacter();
    RECON_ASSERT(pChar, "pCharacter", PICK_UP_CONTROLLER_FILE, "UpdateStatus", 0x19f);
    void* pAc = sub_07dcc00(Unk_NavCharProcess(pChar));
    RECON_ASSERT(pAc, "pAnimControl", PICK_UP_CONTROLLER_FILE, "UpdateStatus", 0x1a1);
    m_action20.Update(pAc);

    if (m_state == 1) {
        if (m_action20.m_1c == 1 && !field_125)
            return;
        sub_016de80();
    }
    if (m_state == 2) {
        if (m_action20.m_1c == 1)
            return;
        if (Unk_NavCharacter* pChar2 = GetCharacter()) {
            sub_016ef90();
            sub_0869210((Character*)(void*)pChar2, "", 0, "");
        }
        m_state = 0;
    }
    if (m_state == 0) {
        if (field_126) {
            field_126 = 0;
            if (Unk_HandleProcess(m_hC0))
                m_action20.Reset();
        } else if (Unk_HandleProcess(m_hE0) && Unk_HandleProcess(m_hC0)) {
            sub_016df70();
        } else {
            field_124 = 0;
            field_125 = 0;
        }
    }
    if (m_state == 5) {
        if (m_action20.m_1c != 1 || m_action20.GetAnimPhase(pAc) > 0.5f) {
            GetCharacter();   // result unused [V 0x16c62b]
            if (Process* p = Unk_HandleProcess(m_hC0)) {
                sub_0a7f5b0(p);
                m_hC0.m_pRec = NULL;
                m_hC0.m_id = 0;
            }
            m_state = 0;
        }
    }
    if (m_state == 3) {
        if (m_action20.m_1c != 1 || field_124 ||
            (m_params.field_00 && m_action20.GetAnimPhase(pAc) > m_params.field_d0))
            sub_016e910();
    }
    if (m_state == 4 && m_action20.m_1c != 1) {
        if (Unk_NavCharacter* pChar2 = GetCharacter()) {
            sub_016ef90();
            sub_0869210((Character*)(void*)pChar2, "", 0, "");
        }
        m_state = 0;
    }
}

// @func 0x0016c770
// Slot +0x60: busy (m_state != 0).
bool Unk_PickUpController::CtrlVf60() const
{
    return m_state != 0;
}

// @func 0x0016c780
// Slot +0x90: when not busy, run slot +0x98, keep the item's handle (+0xd0) and start
// (sub_016f1f0).
void Unk_PickUpController::vf_90(Process* pItem)
{
    const bool busy = CtrlVf60();
    if (pItem && !busy) {
        vf_98();
        m_hD0.m_pRec = pItem->m_pHandle;
        m_hD0.m_id = pItem->field_8c;
        sub_016f1f0();
    }
}

// @func 0x0016caf0
// Slot +0xa0: set flag +0x126.
void Unk_PickUpController::vf_a0()
{
    field_126 = 1;
}

// @func 0x0016cb00
// Slot +0xa8: reset the request; while an item (+0xd0) or +0xc0 is live, keep pItem's handle
// (+0xe0) and the two arguments.
void Unk_PickUpController::vf_a8(Process* pItem, U32 a2, Unk_PickUpArg a3)
{
    m_params = Unk_PickUpParams();
    if (Unk_HandleProcess(m_hD0) || Unk_HandleProcess(m_hC0)) {
        Unk_SetHandle(m_hE0, pItem);
        field_110 = a2;
        field_114 = a3.m_value;
    }
}

// @func 0x0016cc90
// Slot +0xb0: slot +0xa8, then keep pos (+0x100) and set flag +0x11c.
void Unk_PickUpController::vf_b0(Process* pItem, Unk_Vec4 pos, U32 a2, Unk_PickUpArg a3)
{
    vf_a8(pItem, a2, a3);
    field_100 = pos;
    field_11c = 1;
}

// @func 0x0016d990
// Slot +0xc0: slot +0xa8, then copy the request.
void Unk_PickUpController::vf_c0(const Unk_PickUpParams* pParams, Process* pItem, U32 a2, Unk_PickUpArg a3)
{
    vf_a8(pItem, a2, a3);
    m_params = *pParams;
}

// @func 0x0016db90
// Slot +0xd0: set flag +0x124.
void Unk_PickUpController::vf_d0()
{
    field_124 = 1;
}

// @func 0x0016dba0
// Slot +0xd8: set flag +0x125.
void Unk_PickUpController::vf_d8()
{
    field_125 = 1;
}

// @func 0x0016dd60
// Slot +0xe8: the live process of handle +0xc0, or NULL.
Process* Unk_PickUpController::vf_e8() const
{
    return Unk_HandleProcess(m_hC0);
}

// @func 0x0016ddf0
// Slot +0xf0: the live process of handle +0xd0, or NULL.
Process* Unk_PickUpController::vf_f0() const
{
    return Unk_HandleProcess(m_hD0);
}

// @func 0x0016de80
// State 1 done: when the item (+0xd0) is live and the character is an NPC (type g_156feb0),
// PickupItemImmediate; forget the item; m_state = 2.
void Unk_PickUpController::sub_016de80()
{
    field_125 = 0;
    if (Process* pItem = Unk_HandleProcess(m_hD0)) {
        Process* pChar = Unk_NavCharProcess(GetCharacter());
        if (Unk_TypeRecordIsA(pChar->field_38, g_156feb0))
            PickupItemImmediate((Character*)(void*)pChar, pItem);
    }
    m_hD0.m_pRec = NULL;
    m_hD0.m_id = 0;
    m_state = 2;
}

// @func 0x0016f070
// Hand overlay: on anim-overlay layer 0x8f0728e2, set the overlay of the held item's key
// (sub_0105710) in the DC map named '<base 0x90ef76eb>-<name>-hands-high', or clear the layer.
void Unk_PickUpController::sub_016f070()
{
    Unk_NavCharacter* pChar = GetCharacter();
    if (!pChar)
        return;
    void* pAc = sub_07dcc00(Unk_NavCharProcess(pChar));
    if (!pAc)
        return;
    Unk_AnimOverlays* pOverlays = Unk_AnimControlOverlays(pAc);
    if (!pOverlays || pOverlays->GetLayerIndex(0x8f0728e2) < 0)
        return;
    const U32 key = sub_0105710(Unk_HandleProcess(m_hC0));
    char name[0x100];
    sub_006dc00(name, "-%s-hands-high", Unk_NavCharVfA80(pChar));
    const U32 mapId = sub_0be8610(0x90ef76eb, name, true);
    const void* pSet = NULL;
    if (key)
        pSet = sub_016c0e0(key, mapId);
    if (pSet)
        pOverlays->SetOverlaySet((const Unk_DcAnimOverlaySet*)pSet, false);
    else
        pOverlays->ClearLayer(0x8f0728e2);
}

#include "unk/ai-anim-controllers.h"
using namespace Unk_Ctrl;

void sub_00c01b0(Process*);
void sub_0869e40(Unk_NavCharacter*,Unk_ActionPack*);
BoundFrame sub_0197870(void*);
static float g_151a120=.2f;
static bool g_151a124=true;

namespace {
struct HandTransitionSection {
    Unk_PickUpController* m_pOwner;
    explicit HandTransitionSection(Unk_PickUpController* owner): m_pOwner(owner) {
        RECON_ASSERT((I32)m_pOwner->field_120>=0,"m_pOwner->m_handChangeRefCount >= 0",
                     PICK_UP_CONTROLLER_FILE,"HandTransitionSection",0x61);
        ++m_pOwner->field_120;
    }
    ~HandTransitionSection() {
        --m_pOwner->field_120;
        RECON_ASSERT((I32)m_pOwner->field_120>=0,"m_pOwner->m_handChangeRefCount >= 0",
                     PICK_UP_CONTROLLER_FILE,"~HandTransitionSection",0x67);
        if ((I32)m_pOwner->field_120<=0) m_pOwner->sub_016f070();
    }
};
static Unk_ApController* pickupCover(void* npc) {
    return at<Unk_ApController*>(at<void*>(at<void*>(npc,0x610),8),8);
}
static void pickupMessage(Process* sender,Process* item,U32 id) {
    Unk_BoxedValue out, args[4]={};
    sub_0a71ca0(&out,sender?sender->m_pHandle:nullptr,sender?sender->field_8c:0,
                id,item?item->m_pHandle:nullptr,item?item->field_8c:0,args,args+1,args+2,args+3);
}
}


// @func 0x0016c7e0
void Unk_PickUpController::vf_98()
{
    HandTransitionSection scope(this);
    if (auto* item=Unk_HandleProcess(m_hC0)) {
        auto* p=Unk_NavCharProcess(GetCharacter());
        if (p && Unk_TypeRecordIsA(p->field_38,g_156feb0)) {
            auto* npc=sub_0095ba0(Unk_NavCharProcess(GetCharacter()));
            if (npc && slot<Process*>(npc,0x718)==item) sub_00c01b0((Process*)npc);
        }
        pickupMessage(p,item,0x28dcc05a);
    }
    m_params=Unk_PickUpParams();
    Unk_SetHandle(m_hC0,nullptr);
    Unk_SetHandle(m_hD0,nullptr);
    Unk_SetHandle(m_hE0,nullptr);
    field_11c=0;
    field_100.m=_mm_setzero_ps();
    field_110=field_114=0;
}


// @func 0x0016da10
void Unk_PickUpController::vf_c8(Process* item)
{
    if (item && Unk_HandleProcess(m_hC0)!=item) {
        HandTransitionSection scope(this);
        vf_98();
        Unk_SetHandle(m_hC0,item);
    }
}


// @func 0x0016dbb0
bool Unk_PickUpController::vf_e0()
{
    if (m_state>3 || m_state==2) return false;
    Unk_SetHandle(m_hD0,nullptr);
    Unk_SetHandle(m_hE0,nullptr);
    field_110=field_114=0;
    field_124=field_125=0;
    sub_0898520(&m_hAp,nullptr);
    m_params=Unk_PickUpParams();
    if (m_state) {
        m_state=0;
        m_action20.sub_09c9120();
        m_action20.sub_09c80f0(anim(GetCharacter()),0x5d2424dc,nullptr,true,false,0,.3f,.3f,0,2,0);
        sub_0869210((Character*)GetCharacter(),"",0,"");
    }
    return true;
}


// @func 0x0016ef90
void Unk_PickUpController::sub_016ef90()
{
    auto* npc=GetCharacter();
    if (!npc) return;
    auto* pack=(Unk_ActionPack*)sub_0898540(&m_hAp);
    if (!pack) return;
    Unk_CinematicParams params;
    sub_0869e40(npc,pack);
    params.m_b4|=8;
    at<float>(&params,0xac)=.2f;
    pickupCover(npc)->Enter(pack,&params);
}


// @func 0x0016f1f0
void Unk_PickUpController::sub_016f1f0()
{
    if (Unk_HandleProcess(m_hD0)) {
        auto* npc=GetCharacter();
        BoundFrame ref;
        auto* pack=sub_00c81c0(slot<const Unk_ActionPack*>(npc,0x850));
        if (pack) ref=sub_0197870(pickupCover(npc));
        sub_0898520(&m_hAp,g_151a124?pack:nullptr);
        BoundFrame actor=at<BoundFrame>(npc,0xd0);
        U32 saved=Unk_AnimControlOverlays(anim(npc))->sub_09ee550(0x4ba31477);
        sub_08691d0((Character*)npc,"",0,"");
        Unk_AnimControlOverlays(anim(npc))->sub_09ee180(saved,false);
        m_action20.sub_09c9120();
        m_action20.sub_09c80f0(anim(npc),pack?0x611ad80b:0x633dc76a,pack?&ref:&actor,
                               false,false,0,g_151a120,g_151a120,5,2,0);
        if (g_151a124 && pack) sub_09cd8e0(sub_09fad80(anim(npc)),0x11e3b022,&ref,-1);
    }
    m_state=1;
}

#include "unk/game-weapon.h"
const U8* sub_06c10f0(void*);
bool sub_00bab30(Character*,Unk_ProcessHandle,float);
void sub_0107320(Process*,U32,U32,U32,bool);
Unk_Vec4 sub_00ae460(Character*,Process*,I32,bool);
Unk_Vec4 sub_0c6e230(const Unk_Vec4&,const Unk_Vec4&,bool);
float sub_022fcd0();
void sub_042b110(Process*);
void sub_06934a0(Process*,Process*,BoundFrame*,Unk_Vec4*,Unk_Vec4*);
void sub_07cddc0(void*,const BoundFrame*);
static float g_151a118=.2f;
static bool g_151a11c=true;


// @func 0x0016df70
void Unk_PickUpController::sub_016df70()
{
    auto* held=Unk_HandleProcess(m_hC0);
    if (held) {
        auto* npc=Unk_NavCharProcess(GetCharacter());
        auto& current=at<BoundFrame>(npc,0xd0);
        BoundFrame ref=current, coverRef;
        const bool custom=m_params.field_00!=0;
        const Unk_CoverActionPack* pack=nullptr;
        U32 action;
        float fade=.4f, duration=.4f;
        if (custom) {
            ref=m_params.Frame70();
            sub_0107320(npc,m_params.field_00,0,0,false);
            if (void* clip=sub_09f99e0(anim(npc),m_params.field_00)) {
                auto* data=at<void*>(clip,0x28);
                duration=__builtin_fminf(duration,at<U16>(data,0x22)*at<float>(data,0x2c)*m_params.field_d0*.9f);
            }
            action=0x91942024;
        } else {
            fade=g_151a118;
            pack=sub_00c81c0(slot<const Unk_ActionPack*>(npc,0x850));
            if (pack) {
                sub_0107320(npc,0xd331846f,0,0,false);
                coverRef=sub_0197870(pickupCover(npc));
            }
            action=pack?0xea3dfeba:0xb77f8dfb;
        }
        sub_0898520(&m_hAp,g_151a11c?pack:nullptr);
        auto* target=Unk_HandleProcess(m_hE0);
        if (target && Unk_TypeRecordIsA(npc->field_38,g_156feb0) && !custom) {
            auto pos=sub_00ae460((Character*)npc,target,field_110,true);
            auto* parent=current.GetParentSpace();
            auto local=UnkQ_Rotate(UnkQ_Conj(parent->m_rot.m),pos.m-parent->m_pos.m);
            auto dir=_mm_blend_ps(local-at<Unk_Vec4>(&ref,0x40).m,_mm_setzero_ps(),2);
            auto& rot=at<Unk_Vec4>(&ref,0x50);
            rot=sub_0c6e230(unit(dir,axisZ(rot.m)),_mm_setr_ps(0,1,0,0),true);
        }
        U32 saved=Unk_AnimControlOverlays(anim(npc))->sub_09ee550(0x4ba31477);
        sub_08691d0((Character*)npc,"",0,"");
        Unk_AnimControlOverlays(anim(npc))->sub_09ee180(saved,false);
        m_action20.sub_09c9120();
        m_action20.sub_09c80f0(anim(npc),action,custom?&current:&ref,false,false,0,fade,fade,5,2,0);
        if (custom) {
            Unk_AnimActionBlend blend={0,duration,2};
            m_action20.sub_09c9150(&blend,ref,false);
        }
        if (pack && g_151a11c)
            sub_09cd8e0(sub_09fad80(anim(npc)),0x11e3b022,&coverRef,-1);

        auto* obj=sub_06be870(held);
        if (obj && sub_06c11b0(obj)==5) {
            Locator loc=at<BoundFrame>(obj,0xd0).GetLocatorWs();
            alignas(16) U8 data[0x1a0]={};
            auto* frame=new(data+0x10) BoundFrame(Unk_Vec4(_mm_setzero_ps()),Unk_Binding());
            new(data+0xa0) BoundFrame();
            auto* targetFrame=new(data+0x110) BoundFrame();
            *frame=BoundFrame(loc,((NdGameObject*)npc)->sub_07cdf80());
            Unk_SetHandle(at<Unk_ProcessHandle>(data,0x80),npc);
            at<float>(data,0x104)=now(npc)/300.f;
            *targetFrame=at<BoundFrame>(target,0xd0);
            at<U32>(data,0x174)=sub_06c0f30(obj);
            if (auto* desc=sub_06c10f0(obj)) at<U32>(data,0x170)=*(const U32*)desc;
            Unk_SpawnInfo_14ed1f0 info(0x7d517dd5,at<Process*>(&g_1769bb0,0xf8),&loc,data);
            auto* spawned=sub_0a80bb0(&info,nullptr);
            Unk_SetHandle(m_hF0,spawned);
            pickupMessage(nullptr,spawned,0xf57ba7ff);
        } else Unk_SetHandle(m_hF0,nullptr);
    }
    m_state=3;
}


// @func 0x0016e910
void Unk_PickUpController::sub_016e910()
{
    field_124=0;
    auto* held=Unk_HandleProcess(m_hC0);
    auto* target=Unk_HandleProcess(m_hE0);
    U32 key=field_110;
    I32 time=field_114;
    {
        HandTransitionSection scope(this);
        Unk_SetHandle(m_hC0,nullptr);
        Unk_SetHandle(m_hE0,nullptr);
        field_110=field_114=0;
    }
    if (held && target) {
        auto* npc=Unk_NavCharProcess(GetCharacter());
        if (Unk_TypeRecordIsA(npc->field_38,g_156feb0)) {
            Unk_ProcessHandle h;
            Unk_SetHandle(h,target);
            bool live=sub_00bab30((Character*)npc,h,.25f);
            Unk_Vec4 pos=live?sub_00ae460((Character*)npc,target,key,true):m_params.field_e0;
            BoundFrame frame(pos,Unk_Binding());
            auto& source=at<BoundFrame>(held,0xd0);
            Unk_Vec4 origin=source.GetLocatorWs().m_pos;
            Unk_Vec4 velocity=_mm_setzero_ps();
            if (Unk_TypeRecordIsA(target->field_38,g_167af58) && live) {
                auto* parent=at<BoundFrame>(target,0xd0).GetParentSpace();
                velocity=UnkQ_Rotate(parent->m_rot.m,slot<Unk_Vec4>(target,0x660).m);
            }
            auto* spawned=sub_06be2c0(Unk_HandleProcess(m_hF0));
            if (spawned) {
                pickupMessage(nullptr,(Process*)spawned,0x271af020);
                BoundFrame copy=source;
                sub_07cddc0(spawned,&copy);
                if (live) {
                    Unk_Vec4 offset=_mm_setzero_ps();
                    spawned->sub_06bb6b0(target,key,&time,&offset);
                } else {
                    auto end=frame.GetLocatorWs().m_pos;
                    auto v=sub_06b9670(origin,&end,&velocity,sub_022fcd0());
                    slot<void>(spawned,0x6b8,&v,0.f,false);
                    if (g_15dee08[0x32]) sub_042b110((Process*)spawned);
                }
            }
            auto* owner=sub_0095ba0(Unk_NavCharProcess(GetCharacter()));
            if (owner && slot<Process*>(owner,0x718)==held) sub_00c01b0((Process*)owner);
            if (spawned) sub_0a7f5b0(held);
            else sub_06934a0(npc,held,&frame,&velocity,&origin);
        }
    }
    m_state=4;
}

float sub_0c6fd60(const Unk_Vec4&,const Unk_Vec4&,const Unk_Vec4&);
static bool g_157dc28;


// @func 0x0016cce0
bool Unk_PickUpController::vf_b8(const Unk_Vec4& from,const Unk_Vec4& target,Unk_PickUpParams* out)
{
    static const U32 ids[]={0x3c641887,0xca96fbf1,0x502682bc};
    __m128 origin=at<Unk_Vec4>(GetCharacter(),0x110).m;
    const auto zero=_mm_setzero_ps(), up=_mm_setr_ps(0,1,0,0);
    auto horizontal=_mm_blend_ps(origin-target.m,zero,10);
    if (dot(horizontal,horizontal)<.25f) return false;
    auto facing=unit(_mm_blend_ps(from.m-target.m,zero,10),_mm_setr_ps(0,0,1,0));
    auto rotation=sub_0c6e230(facing,up,true).m;
    auto point=target.m;
    U32 skel=slot<U32>(GetCharacter(),0x2c0,0);
    auto* nav=sub_08681a0((Character*)GetCharacter());
    auto& local=at<Locator>(GetCharacter(),0x110);
    Locator start=local, finish=local;
    auto* best=(Unk_9f99e0_Entry*)nullptr;
    float distance=3.402823466e38f, bestPhase=.5f;
    for (U32 id:ids) {
        auto* clip=(Unk_9f99e0_Entry*)sub_09f99e0(anim(GetCharacter()),id);
        if (!clip) continue;
        auto* event=sub_016c130(clip);
        float phase=event?*event:.5f;
        Locator hand,root,first;
        if (!sub_09dc5f0(skel,clip,0x1bffbc8b,&hand,false,false,0,phase) ||
            !sub_09dc5f0(skel,clip,0x76655cc5,&root,false,false,0,phase)) continue;
        auto pivot=UnkQ_InvRotate(hand.m_rot.m,point-hand.m_pos.m);
        auto pose=UnkQ_Mul(UnkQ_Conj(hand.m_rot.m),rotation);
        auto forward=axisZ(pose);
        auto approach=unit(pivot-origin,forward);
        if (!sub_09dc5f0(skel,clip,0x76655cc5,&first,false,false,0,0)) continue;
        auto combined=UnkQ_Mul(root.m_rot.m,hand.m_rot.m);
        auto contact=UnkQ_Rotate(root.m_rot.m,hand.m_pos.m)+root.m_pos.m;
        auto relative=UnkQ_InvRotate(combined,first.m_pos.m-contact);
        auto base=_mm_blend_ps(point+UnkQ_Rotate(rotation,relative),origin,2);
        auto offset=pivot-base;
        float angle=sub_0c6fd60(approach,unit(offset,forward),up);
        angle=angle<-45?-45:angle>45?45:angle;
        float half=wrap(angle)*.00872664626f;
        auto turn=_mm_setr_ps(0,sinf(half),0,cosf(half));
        auto candidate=pivot-UnkQ_Rotate(turn,offset);
        if (g_157dc28)
            for (int i=0;i<6;++i) at<BoundFrame>(GetCharacter(),0xd0).GetParentSpace();
        auto delta=candidate-origin;
        float d=__builtin_sqrtf(dot(delta,delta));
        if (d<distance && !nav->sub_089f960(candidate)) {
            start=Locator(candidate,UnkQ_Mul(pose,turn));
            finish=Locator(base,UnkQ_Mul(rotation,UnkQ_Mul(UnkQ_Conj(combined),first.m_rot.m)));
            distance=d;
            best=clip;
            bestPhase=phase;
        }
    }
    if (!best) return false;
    out->field_00=at<U32>(best,0x18);
    out->Frame10()=at<BoundFrame>(GetCharacter(),0xd0);
    out->Frame70()=at<BoundFrame>(GetCharacter(),0xd0);
    at<Locator>(out,0x50)=start;
    at<Locator>(out,0xb0)=finish;
    out->field_d0=bestPhase;
    return true;
}
