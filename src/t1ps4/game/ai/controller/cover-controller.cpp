#include "unk/ai-anim-controllers.h"
using namespace Unk_Ctrl;

#define COVER_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/controller/cover-controller.cpp"
// TU 202. Derived layout inferred from the constructor and action updates.
// The anonymous tail includes the current cover pack handle at +0x380.
class Unk_CoverController : public Unk_ApController {
public:
    Unk_CoverController();
    ~Unk_CoverController() override;
    void Init(Unk_NavCharacter*,Unk_NavControl*) override;
    void CtrlVf20() override;
    void Relocate(I64,uintptr_t,uintptr_t) override;
    void CtrlVf38() override;
    void UpdateStatus() override;
    bool CtrlVf60() const override;
    void CtrlVf78() override;
    U32 CtrlVf80() override;
    U32 CtrlVf88(void*) override;
    bool vf_90(const void*,Unk_ActionPack*,Unk_CinematicParams*) override;
    bool vf_98(const void*,Unk_ActionPack*,Unk_CinematicParams*) override;
    bool vf_a0(const void*,Unk_ActionPack*,Unk_CinematicParams*) override;
    void Enter(Unk_ActionPack*,const Unk_CinematicParams*) override;
    void vf_b0(void* context = nullptr) override;
    void vf_b8() override;
    U32 vf_c0() override;
    U32 vf_c8(Unk_ActionPack*,const Unk_CinematicParams*) override;
    void vf_d8() override;
    U32 vf_e0() override;
    bool vf_e8() const override;
    U32 vf_f0() override;
    alignas(16) Unk_AnimActionEx actions[3];
    AnimAction plain[5];
    U64 extra[4];
    BoundFrame ref;
    U8 tail[0xe0];
};
static_assert(sizeof(Unk_CoverController)==0x400,"cover allocation");
static Unk_CoverController* cover(void* c) { return (Unk_CoverController*)c; }
static Unk_NavCharacter* owner(void* c) { return cover(c)->GetCharacter(); }
static void* control(void* c) { return anim(owner(c)); }
static bool running(void* c,int action) { return at<I32>(c,action+0x1c)==1; }


// @func 0x00197230
BoundFrame GetApReferenceForCover(const Unk_CoverActionPack* pack,U32 mode,float offset)
{
    if (!pack) {
        RECON_ASSERT(pack,"pCoverAp",COVER_FILE,"GetApReferenceForCover",0xe5);
        return BoundFrame();
    }
    BoundFrame frame(at<BoundFrame>((void*)pack,0x20));
    if (mode<=3) {
        __m128 delta=sub_0898e60(pack).m*_mm_set1_ps(.5f);
        frame.sub_0a7c000(Unk_Vec4(frame.GetLocatorWs().m_pos.m+delta));
    }
    frame.m_loc.m_pos.m+=axisX(frame.m_loc.m_rot.m)*_mm_set1_ps(offset);
    return frame;
}

// @func 0x00197210
BoundFrame sub_0197210(const Unk_CoverActionPack* pack,float offset)
{
    return GetApReferenceForCover(pack,at<U32>((void*)pack,0xc4),offset);
}

// @func 0x001973b0
U32 sub_01973b0(Character* npc,U32 mode)
{
    const auto* params=GetCombatParams(npc);
    if (at<U8>((void*)params,0x19) | g_15761d0[0xab]) {   // both bytes are always read [V 0x1973c4]
        if (mode==0) return 2;
        if (mode==1) return 3;
    }
    return mode;
}

// @func 0x00197460
const char* sub_0197460(I32 kind)
{
    static const char* const names[]={"standing-cover-left","standing-cover-right","low-cover-left","low-cover-right","low-cover-over"};
    return kind>=0&&kind<5?names[kind]:"<unknown>";
}

// @func 0x00197480
Unk_Vec4 sub_0197480(const Locator& loc,float back)
{
    return Unk_Vec4(loc.m_pos.m+UnkQ_Rotate(loc.m_rot.m,_mm_setr_ps(0,0,-back,0)));
}

// @func 0x00197500 sym=_ZN19Unk_CoverControllerC2Ev
Unk_CoverController::Unk_CoverController() : extra{}
{
    plain[4].Reset();
    at<Locator>(this,0x320).m_pos.m=_mm_setzero_ps();
    at<Locator>(this,0x320).m_rot.m=_mm_setr_ps(0,0,0,1);
    at<__m128>(this,0x340)=_mm_setzero_ps();
    at<U32>(this,0x350)=0;
    at<U64>(this,0x358)=0;
    at<U32>(this,0x360)=0;
    at<U32>(this,0x364)=1;
    at<U32>(this,0x368)=at<U32>(this,0x36c)=at<U32>(this,0x370)=0;
    at<U8>(this,0x374)&=0x80;
    sub_0898520(&at<U32>(this,0x380),nullptr);
    at<U32>(this,0x384)=5;
    at<U32>(this,0x388)=3;
    at<float>(this,0x38c)=-1;
    at<U64>(this,0x390)=0;
    at<U32>(this,0x398)=g_1156a40;
    at<I32>(this,0x39c)=-1;
    at<U64>(this,0x3a0)=0;
    at<float>(this,0x3a8)=3;
    at<float>(this,0x3b0)=0;
    at<float>(this,0x3b4)=-1;
    at<I32>(this,0x3b8)=0;
    at<float>(this,0x3bc)=-2;
    at<U64>(this,0x3c0)=0;
    at<U32>(this,0x3c8)=0;
    __builtin_memset((U8*)this+0x3d8,0,0x14);
    at<bool>(this,0x3da)=true;
}

// @func 0x001a0860
Unk_AnimActionController* sub_01a0860() { return new Unk_CoverController; }

// @func 0x001a08a0 sym=_ZN19Unk_CoverControllerD0Ev


// @func 0x001a0890 sym=_ZN19Unk_CoverControllerD2Ev
Unk_CoverController::~Unk_CoverController() {}

// @func 0x00197840
void sub_0197840(void* c) { at<I32>(c,0x3b8)=-0x40000000; }

// @func 0x00197850
void Unk_CoverController::Relocate(I64 delta,uintptr_t lo,uintptr_t hi)
{
    Unk_AnimActionController::Relocate(delta,lo,hi);
}

// @func 0x00197860
Unk_CoverActionPack* sub_0197860(void* c)
{
    return (Unk_CoverActionPack*)sub_0898540(&at<U32>(c,0x380));
}

// @func 0x00197870
BoundFrame sub_0197870(void* c)
{
    return GetApReferenceForCover(sub_0197860(c),at<U32>(c,0x384),at<float>(c,0x3b0));
}

// @func 0x00197c20
I32 sub_0197c20(void* c)
{
    auto* npc=owner(c);
    void* a=npc?anim(npc):nullptr;
    auto* layer=a?(Unk_AnimStateLayer*)sub_09fade0(a):nullptr;
    if (!layer) return 0;
    switch(sub_09cd890(layer)) {
    case 0x40684e6f: return 1;
    case 0x67ed7a4e: case 0x81c8a72b: case 0xe14e9f86: case 0xb2ef9377: case 0xf04b9023: return 2;
    case 0x96a4c83c: case 0x095b6be1: case 0x008920e6: case 0x52d652b7: case 0x3ff94f6c: return 3;
    case 0xf01976af: case 0xcc950b8d: case 0x8d137f39: return 4;
    case 0x5de567e3: case 0x61f10aa6: case 0xbf143cc0: case 0xa85fa501: case 0xae113365: return 5;
    case 0x4b2a308c: case 0xa54ab8b1: case 0xdeebcccf: return 6;
    case 0xc72703b0: case 0xc3af3479: case 0xd4c92635: case 0x739488fc: return 7;
    case 0x800c4e16: case 0x0812a2d5: return 8;
    case 0x4f185c96: return 9;
    case 0x0e5eb026: return 10;
    case 0x8fb0e754: case 0xb4cd6793: return 11;
    default: return 0;
    }
}

// @func 0x00198000
U32 sub_0198000() { return 0xe14e9f86; }

// @func 0x00198010
void sub_0198010() {}



// @func 0x001978b0
void sub_01978b0(void* c)
{
    auto* npc=owner(c);
    void* info=slot<void*>(npc,0x850);
    if (!info || at<U32>(info,8)!=0xac710200) return;
    if (at<U32>(c,0x384)!=0) {
        sub_0107320((Process*)npc,0xbd8b808d,0,0,false);
        slot<void>(npc,0xa20,0,false);
    } else {
        sub_0107320((Process*)npc,0xbd8b808d,0,0,true);
        slot<void>(npc,0xa20,0,true);
    }
    auto* a=anim(npc);
    BoundFrame ref=sub_0197870(c);
    auto& action=cover(c)->actions[0];
    action.sub_09c9120();
    action.sub_09c80f0(a,0x4f185c96,0,&ref,false,false,.4f,.4f,1,2,0);
}

// @func 0x001979d0
void sub_01979d0(void* c,BoundFrame* target)
{
    auto* npc=owner(c);
    void* info=slot<void*>(npc,0x850);
    if (!info || at<U32>(info,8)!=0xac710200) return;
    auto* a=anim(npc);
    BoundFrame ref=sub_0197870(c);
    bool left=at<U32>(c,0x384)==0;
    sub_0107320((Process*)npc,0xfccd6c3d,0,0,left);
    slot<void>(npc,0xa20,0,left);
    auto& action=cover(c)->actions[0];
    action.sub_09c80f0(a,0x0e5eb026,0,&ref,false,false,.4f,.4f,1,2,0);
    BoundFrame end(ref);
    end.sub_0a7c0a0(target->GetLocatorWs().m_rot);
    Unk_AnimActionBlend blend={.2f,.5f,2};
    action.sub_09c9150(&blend,end,false);
}

// @func 0x00197eb0
U32 Unk_CoverController::CtrlVf80()
{
    if (!sub_0197860(this)) return 0x200;
    if (running(this,0xc0)) return 8;
    if (running(this,0x160)) return at<U32>(this,0x168)==0x0812a2d5?8:4;
    int state=sub_0197c20(this);
    U32 kind=at<U32>(this,0x384);
    if (kind>=5) return 0;
    return (state==5?0x8000:state==3?0x800:0x80) << (kind==4?2:kind);
}

// Tests shared by the requests below: the base layer already plays one of the two blocking states
// (state 11 of sub_0197c20), and the base layer of `a` has the state `id`.
static inline bool coverBlocked(void* c) { return sub_0197c20(c)==11; }
static inline bool coverHasState(void* a,U32 id)
{
    auto* layer=a?sub_09fad80(a):nullptr;
    return layer && sub_09ccfd0(layer,id);
}
static inline void coverRequest(void* c,void* a,U32 id)
{
    BoundFrame ref=sub_0197870(c);
    auto& action=cover(c)->actions[0];
    action.sub_09c9120();
    action.Request(a,id,1,&ref,-1);
}

// @func 0x00197b60
void sub_0197b60(void* c)
{
    if (coverBlocked(c)) return;
    auto* npc=owner(c);
    if (!npc) return;
    void* a=anim(npc);
    if (!coverHasState(a,0xaf443dc1)) return;
    auto& action=cover(c)->actions[0];
    action.sub_09c9120();
    action.Request(a,0xaf443dc1,1,nullptr,-1);
}

// @func 0x00198020
void sub_0198020(void* c)
{
    if (coverBlocked(c)) return;
    auto* npc=owner(c);
    if (!npc) return;
    const I32 delayEnd=at<I32>(c,0x3b8);
    if (now(npc)<delayEnd) return;
    void* a=anim(npc);
    if (!coverHasState(a,0x866200cd)) return;
    coverRequest(c,a,0x866200cd);
}

// @func 0x00198130
void sub_0198130(void* c)
{
    if (coverBlocked(c)) return;
    auto* npc=owner(c);
    if (!npc) return;
    void* a=anim(npc);
    if (!coverHasState(a,0xe83a8507)) return;
    sub_0197840(c);
    coverRequest(c,a,0xe83a8507);
}

// @func 0x00198230
void sub_0198230(void* c)
{
    if (coverBlocked(c)) return;
    auto* npc=owner(c);
    if (!npc) return;
    void* a=anim(npc);
    if (!coverHasState(a,0x265c4627)) return;
    sub_0197840(c);
    coverRequest(c,a,0x265c4627);
}

// @func 0x001984c0
void sub_01984c0(void* c)
{
    if (coverBlocked(c)) return;
    auto* npc=owner(c);
    if (!npc) return;
    const I32 delayEnd=at<I32>(c,0x3b8);
    if (now(npc)<delayEnd) return;
    void* a=anim(npc);
    if (!coverHasState(a,0x1f92e10e)) return;
    coverRequest(c,a,0x1f92e10e);
}

// @func 0x001985d0
void sub_01985d0(void* c)
{
    if (coverBlocked(c)) return;
    auto* npc=owner(c);
    if (!npc) return;
    void* a=anim(npc);
    if (!coverHasState(a,0xc637b958)) return;
    BoundFrame ref=sub_0197870(c);
    cover(c)->plain[2].Request(a,0xc637b958,1,&ref,-1);
}

// @func 0x001986c0
void sub_01986c0(void* c)
{
    if (coverBlocked(c)) return;
    auto* npc=owner(c);
    if (!npc) return;
    void* a=anim(npc);
    if (!coverHasState(a,0xe37b6360)) return;
    sub_0197840(c);
    coverRequest(c,a,0xe37b6360);
}

// @func 0x001987c0
void sub_01987c0(void* c)
{
    if (coverBlocked(c)) return;
    auto* npc=owner(c);
    if (!npc) return;
    const I32 delayEnd=at<I32>(c,0x3b8);
    if (now(npc)<delayEnd) return;
    void* a=anim(npc);
    if (!coverHasState(a,0xe37b6360)) return;
    coverRequest(c,a,0xe37b6360);
}

// @func 0x001992e0
void sub_01992e0(void* c)
{
    // This request passes the owner directly to anim, without the state, null-owner and delay
    // tests of the requests above.
    void* a = anim(owner(c));
    auto* layer = a ? sub_09fad80(a) : nullptr;
    if (!layer || !sub_09ccfd0(layer, 0xd2808f2d))
        return;

    BoundFrame ref = sub_0197870(c);
    cover(c)->actions[0].sub_09c9120();
    cover(c)->actions[0].Request(a, 0xd2808f2d, 1, &ref, -1);
}

// @func 0x0019db10
void sub_019db10(void* c)
{
    auto* npc=owner(c);
    if (!npc) return;
    void* a=anim(npc);
    if (!coverHasState(a,0x3752caf3)) return;
    BoundFrame ref=sub_0197870(c);
    cover(c)->plain[3].Request(a,0x3752caf3,1,&ref,-1);
}

static bool playCoverLayer(Unk_AnimSimpleLayer* layer,U32 id)
{
    Unk_AnimSimplePlayParams params;
    params.m_84=.2f;
    params.m_88=4;
    params.m_89=1;
    if (!sub_09e1050(layer,id,&params)) return false;
    sub_09f5120((AnimLayer*)layer, 1, 0, 1);
    return true;
}

// @func 0x00198330
bool sub_0198330(void* c)
{
    if (sub_0197c20(c)!=3) return false;
    auto* npc=owner(c);
    void* a=npc?anim(npc):nullptr;
    auto* layer=a?sub_09f9d20(a,0xf39e5c5f):nullptr;
    return layer && sub_09f99e0(a,0x1aa4e4d2) && playCoverLayer(layer,0x1aa4e4d2);
}

// @func 0x001991c0
bool sub_01991c0(void*, const BoundFrame*, U32) { return false; }

// @func 0x001991d0
void sub_01991d0(void* c)
{
    void* a=control(c);
    auto* layer=sub_09f9d20(a,0xf39e5c5f);
    if (!layer) return;
    U32 id=at<U32>(sub_09f9630(a),0x110);
    if (id) playCoverLayer(layer,id);
}

// @func 0x001992b0
void sub_01992b0(void* c,const Unk_ProcessFrames* frames)
{
    at<I32>(c,0x3b8)=now(owner(c))+frames->m_value;
}
static void coverSet(void* c,U32 a,U32 b,U32 d)
{
    void* ac=control(c);
    U32* data=&at<U32>(sub_09f9630(ac),0x124);
    data[0]=a;
    data[1]=b;
    data[2]=d;
    at<bool>(c,0x3db)=sub_09f99e0(ac,a)!=nullptr;
}

// @func 0x00199100
void sub_0199100(void* c) { coverSet(c,0x1f0a5d67,0x7e0b214b,0x8959056e); }

// @func 0x00199160
void sub_0199160(void* c) { coverSet(c,0x6f95261d,0x4bfaafac,0xf9c67e14); }

// A switch on a signed kind: the lookup table is indexed through movsxd after an unsigned
// range check.
static U32 coverKey(I32 kind)
{
    switch (kind) {
    case 0: return 0x376288ac;
    case 1: return 0x70623e5d;
    case 2: return 0x9862f887;
    case 3: return 0xb972feee;
    default: return 0x8f9b6571;
    }
}
static void* coverRecord(void* c,U32 kind,int field)
{
    U32 id=at<U32>(slot<void*>(owner(c),0xa78),field);
    const auto* map=(Unk_DcMap*)LookupPointerOrDefault(id,nullptr);
    return map?(void*)sub_0bc4820(map,coverKey(kind)):nullptr;
}

// @func 0x00199390
void* sub_0199390(void* c,U32 kind) { return coverRecord(c,kind,8); }

// @func 0x001993f0
void* sub_01993f0(void* c,U32 kind) { return coverRecord(c,kind,12); }

// @func 0x0019c920
void sub_019c920(void* c,U32 mode)
{
    auto* npc=owner(c);
    char name[128];
    sub_01316e0(name,"anim-overlay-%s-cover",slot<const char*>(npc,0xa80));
    U32 id=StringToStringId(name,true);
    void* a=npc?anim(npc):nullptr;
    auto* overlay=a?at<Unk_AnimOverlays*>(a,0x48):nullptr;
    if (!overlay) return;
    auto* map=(Unk_DcMap*)LookupPointerOrDefault(id,nullptr);
    if (!map || mode>4) return;
    U32 key=0x699a1ea0;
    if (mode==0) key=0x1a232347;
    if (mode==1) key=0x8b80fba7;
    if (mode==2 && at<bool>(c,0x3da)) key=0x7e638356;
    if (mode==3 && at<bool>(c,0x3da)) key=0x67264425;
    U32* set=(U32*)sub_0bc4820(map,key);
    if (set && *set) overlay->sub_09ee180(*set,false);
}

// @func 0x001990f0
void sub_01990f0(void* c) { sub_019c920(c,at<U32>(c,0x384)); }

// @func 0x0019be60
void sub_019be60(void* c,bool enabled)
{
    if (enabled==at<bool>(c,0x3da)) return;
    owner(c);
    at<bool>(c,0x3da)=enabled;
    sub_01990f0(c);
}

// @func 0x0019beb0
float sub_019beb0(void* p,float phase,float cap)
{
    auto* info=p?at<void*>(p,0x28):nullptr;
    if (!info) return cap;
    float f=(1-phase)*at<float>(info,0x2c)*at<float>(info,0x28);
    return cap<f?cap:f;
}



// @func 0x0019ceb0
void sub_019ceb0(void* c)
{
    auto* npc=owner(c);
    Unk_AnimOverlays* overlay=nullptr;
    bool configured=false;
    if (npc) {
        void* a=anim(npc);
        if (a) overlay=at<Unk_AnimOverlays*>(a,0x48);
        configured=slot<void*>(npc,0xa78)!=nullptr;
    }
    char name[128];
    sub_01316e0(name,"anim-overlay-%s-cover",slot<const char*>(npc,0xa80));
    U32 id=StringToStringId(name,true);
    if (!configured) return;
    auto* map=(Unk_DcMap*)LookupPointerOrDefault(id,nullptr);
    if (!overlay || !map) return;
    auto* key=(U32*)sub_0bc4820(map,0xf19e22dc);
    if (key && *key) {
        auto* set=(const Unk_DcAnimOverlaySet*)LookupPointer(*key);
        if (set) overlay->SetOverlaySet(set,false);
    }
}

// File-local: the handle sits in an 8-aligned slot (rbp-0x10 [V 0x19ce1b]), the placement of a
// class object.  INFERRED: a 4-byte wrapper; UNRESOLVED: the original type.
struct Unk_CoverApHandleWord { U32 m_value; };

// @func 0x0019cdb0
void Unk_CoverController::CtrlVf20()
{
    GetCharacter();
    for (auto& action:actions) action.Reset();
    for (auto& action:plain) action.Reset();
    // Two 12-byte clears at +0x2a0 and +0x2b0, each in a 16-byte slot.
    // Q14: written as 8- and 4-byte stores (the original's store order) instead of memset.
    extra[0]=0;
    *(U32*)&extra[1]=0;
    extra[2]=0;
    *(U32*)&extra[3]=0;
    Unk_CoverApHandleWord handle;
    sub_0898520(&handle.m_value,nullptr);
    at<U32>(this,0x380)=handle.m_value;
    sub_019ceb0(this);
    at<float>(this,0x3b0)=0;
    at<U64>(this,0x3c0)=0;
    at<U32>(this,0x3c8)=0;
    at<U64>(this,0x3e0)=0;
    at<U32>(this,0x3e8) = 0;
    at<U32>(this,0x3f0) = 0;
}

// @func 0x0019cf90
const Unk_TapExitAnim* sub_019cf90(void* c,void* context,BoundFrame* out)
{
    owner(c);
    if (!sub_0197860(c)) return nullptr;
    auto* list=(Unk_TapExitList*)sub_01993f0(c,at<U32>(c,0x384));
    BoundFrame ref=sub_0197870(c);
    void* arg=nullptr;
    if (context) arg=at<U8>(context,0x414)?context:nullptr;
    return sub_08751d0(cover(c),arg,&ref,list,out,0,true);
}

// @func 0x0019d860
void Unk_CoverController::vf_b8()
{
    at<float>(this,0x3b0)=0;
    sub_019ceb0(this);
}
// Q14: the action offset and transition ID are fixed in each seek routine.
template<int Offset, U32 Id>
static inline void seekCover(void* c, const float& requestedPhase)
{
    owner(c);
    if (!running(c,Offset)) return;
    void* a=control(c);
    // Q14: read a stored phase after control lookup. The ordered upper
    // test also selects 1.0 when the requested phase is unordered.
    float phase = requestedPhase >= 0.0f ? requestedPhase : 0.0f;
    if (!(requestedPhase <= 1.0f))
        phase = 1.0f;
    if (sub_09fbd50(sub_09fad80(a))->sub_09e2e50()>=phase) return;
    owner(c);
    at<AnimAction>(c,Offset).sub_09c80f0(a,Id,phase,nullptr,true,false,.2f,.2f,1,2,0);
}

// @func 0x0019d870
void sub_019d870(void* c,float phase) { seekCover<0x240, 0x8d137f39>(c, phase); }

// @func 0x0019d960
bool sub_019d960(void* c) { return running(c,0x240); }

// @func 0x0019d970
void sub_019d970(void* c) { seekCover<0x200, 0x81c8a72b>(c, at<float>(c,0x3ac)); }

// @func 0x0019da60
bool sub_019da60(void* c) { return running(c,0x200); }

// @func 0x0019da70
void sub_019da70(void* c)
{
    owner(c);
    if (!running(c,0x200)) return;
    auto& action=cover(c)->plain[0];
    void* a=control(c);
    if (auto* layer=sub_09fad80(a)) sub_09ce110(layer,2);
    action.Request(a,0x0f17aea1,0,nullptr,-1);
}

// @func 0x0019daf0
void sub_019daf0() {}

// @func 0x0019db00
Unk_NavCharacter* sub_019db00(void* c) { return owner(c); }

// @func 0x0019dbc0
bool sub_019dbc0(void* c)
{
    owner(c);
    static const U32 animIds[]={0x10bd7b98,0xb4ecd666,0x44c38634,0xe0922bca,0xe0922bca};
    U32 kind=at<U32>(c,0x384);
    U32 id=kind<5?animIds[kind]:0;
    auto* npc=owner(c);
    void* a=anim(npc);
    if (!sub_09f99e0(a,id)) return false;
    sub_0107320((Process*)npc,id,0,0,false);
    cover(c)->plain[1].sub_09c80f0(a,0xb2ef9377,0,nullptr,false,false,.4f,.4f,1,2,0);
    return true;
}

// @func 0x0019dc90
bool sub_019dc90(void* c,const Unk_Vec4& pos)
{
    auto* nav=cover(c)->GetNavControl();
    return nav && !nav->sub_089f960(Unk_Vec4(pos));
}

// @func 0x0019dcd0
bool sub_019dcd0(void* c,const Locator* ref,U32 animId)
{
    auto* npc=owner(c);
    void* a=anim(npc);
    Locator sample;
    sample.m_pos.m=_mm_setzero_ps();
    sample.m_rot.m=_mm_setr_ps(0,0,0,1);
    auto& frame=at<BoundFrame>(npc,0xd0);
    frame.GetParentSpace();
    if (!sub_09dcbd0(a,animId,ref,&sample,false,.5f)) return false;
    auto delta=frame.m_loc.m_pos.m-sample.m_pos.m;
    return dot(delta,delta)<1 || sub_019dc90(c,sample.m_pos);
}

// @func 0x0019ddd0
bool sub_019ddd0(void* c,Unk_ActionPack* pack,BoundFrame* frame,U32 flags,U32* out)
{
    *out=at<U32>(c,0x384);
    if ((*out&~1u)!=2) return true;
    if (!(flags&1)) return (flags&2)!=0;
    if (flags&2) {
        auto* npc=owner(c);
        if (!npc) return false;
        __m128 z=axisZ(frame->GetLocatorWs().m_rot.m);
        if (dot(z,sub_0898e60(pack).m)<=0) return true;
        float d=dot(z,sub_0898be0(pack).m);
        float angle=acosf(d<-1?-1:d>1?1:d);
        if (!(angle>at<float>(npc,0x3bc)*-.0174532925f) && !(sub_0c6f800()&1)) return true;
    }
    *out=4;
    return true;
}

// @func 0x0019f560
bool Unk_CoverController::CtrlVf60() const
{
    void* c=(void*)this;
    return running(c,0x20) || running(c,0xc0) || running(c,0x200) || running(c,0x220)
        || running(c,0x240) || running(c,0x260) || running(c,0x160) || running(c,0x280) || at<I32>(c,0x3dc)==7;
}

// @func 0x0019f5c0
bool Unk_CoverController::vf_e8() const { return !running((void*)this,0xc0); }

// @func 0x0019f5d0
bool sub_019f5d0(void* c) { return running(c,0x220); }

// @func 0x0019f5e0
bool sub_019f5e0(void* c)
{
    return running(c,0x200) && at<void*>(c,0x3d0) && at<U8>(at<void*>(c,0x3d0),0x14);
}

// @func 0x0019f610
bool sub_019f610(void* c)
{
    return running(c,0x200) && at<void*>(c,0x3d0) && at<U8>(at<void*>(c,0x3d0),0x15);
}

// @func 0x0019f640
float sub_019f640(void* c) { return cover(c)->actions[0].GetAnimPhase(control(c)); }

// @func 0x0019f670
float sub_019f670(void* c) { return cover(c)->plain[2].GetAnimPhase(control(c)); }

// @func 0x0019f6a0
float sub_019f6a0(void* c) { return cover(c)->plain[0].GetAnimPhase(control(c)); }

// @func 0x0019f6d0
float sub_019f6d0(void* c) { return cover(c)->plain[3].GetAnimPhase(control(c)); }

// @func 0x0019f700
float sub_019f700(void* c) { return at<float>(c,0x3ac); }

// @func 0x0019f9a0
void sub_019f9a0(void* c,U32 value) { owner(c); at<U32>(c,0x3a0)=value; }

// @func 0x0019f9c0
void Unk_CoverController::vf_d8() {}

// @func 0x0019ca40
U32 Unk_CoverController::vf_c0() { return 0; }

// @func 0x0019be50
U32 Unk_CoverController::vf_e0() { return at<U32>(this,0x3dc)==3; }

// @func 0x001a08b0
U32 Unk_CoverController::vf_f0() { return at<U32>(this,0x3dc)!=8; }

// @func 0x001a06a0
U32 Unk_CoverController::CtrlVf88(void*)
{
    auto* npc=GetCharacter();
    void* a=npc?anim(npc):nullptr;
    auto* layer=a?sub_09fad80(a):nullptr;
    void* info=slot<void*>(npc,0x850);
    if (!layer || !info || !sub_09f99e0(a,0x465ebb88)) return 0;
    sub_09ce110(layer,2);
    BoundFrame frame=sub_0197870(this);
    actions[0].sub_09c80f0(a,0xb4cd6793,0,&frame,false,false,.2f,.2f,1,2,0);
    return 1;
}

// @func 0x001a07d0
void Unk_CoverController::CtrlVf78()
{
    if (!CtrlVf60()) return;
    GetCharacter();
    if (running(this,0x200)) sub_019d970(this);
    else if (running(this,0xc0)) { auto& action=actions[1]; GetCharacter(); action.Reset(); }
    else if (running(this,0x20)) actions[0].Reset();
    else if (running(this,0x240)) plain[2].Reset();
}


#include "unk/nd-message-manager.h"
#include "unk/move-candidate.h"
#include "unk/startup.h"

struct Unk_CoverKey { U32 skeleton, map; };
class Unk_CoverObserver : public Unk_ScriptObserver {
public:
    Unk_CoverObserver() : Unk_ScriptObserver("",0,"",0),count(0) {}
    ~Unk_CoverObserver() override;
    void vf_28(U32,Unk_ScriptObserverArg) override;
    void vf_30(U32,Unk_ScriptObserverArg,I64,uintptr_t,uintptr_t) override;
    void vf_38(U32,Unk_ScriptObserverArg) override;
    void sub_01a0a70(const Unk_CoverKey*);
    Unk_CoverKey keys[256];
    U32 count;
};
static_assert(sizeof(Unk_CoverObserver)==0x830,"cover observer");
Unk_CoverObserver* g_157dde0;

// @func 0x001973f0
void sub_01973f0()
{
    Unk_AllocContext ctx={0x39};
    g_157dde0=new (&ctx) Unk_CoverObserver;
    sub_0bba720(g_157dde0);
}

// @func 0x001a08d0 sym=_ZN17Unk_CoverObserverD0Ev


// @func 0x001a08c0 sym=_ZN17Unk_CoverObserverD2Ev
Unk_CoverObserver::~Unk_CoverObserver() {}
// @func 0x001a08e0
void Unk_CoverObserver::vf_28(U32 module,Unk_ScriptObserverArg)
{
    const U32* data=(const U32*)sub_01b0e70(&g_151a138);
    if (module==0xb669b16a) {
        g_1721c50.sub_09d66e0();
        g_1644c78.sub_07b19f0(0xb669b16a);
        // The binary indexes by count inside this loop, even as the induction variable increments.
        for (U32 i=0;i<count;++i) sub_01a0a70(keys+count);
    } else if (*data==module) {
        g_1721c50.sub_09d66e0();
        g_1644c78.sub_07b19f0(0x1c1fc2f8);
    }
}

// @func 0x001a0990
void Unk_CoverObserver::vf_30(U32 module,Unk_ScriptObserverArg,I64 delta,uintptr_t lo,uintptr_t hi)
{
    const U32 data=*(const U32*)sub_01b0e70(&g_151a138);
    if (module==0xb669b16a) g_1644c78.sub_07b18f0(0xb669b16a,delta,lo,hi);
    else if (data==module) g_1644c78.sub_07b18f0(0x1c1fc2f8,delta,lo,hi);
}

// @func 0x001a0a00
void Unk_CoverObserver::vf_38(U32 module,Unk_ScriptObserverArg)
{
    const U32* data=(const U32*)sub_01b0e70(&g_151a138);
    if (module==0xb669b16a) {
        g_1721c50.sub_09d66e0();
        g_1644c78.sub_07b19f0(0xb669b16a);
    } else if (*data==module) {
        g_1721c50.sub_09d66e0();
        g_1644c78.sub_07b19f0(0x1c1fc2f8);
    }
}

// @func 0x001a0a70
inline void Unk_CoverObserver::sub_01a0a70(const Unk_CoverKey* key)
{
    for (U32 kind=0;kind<5;++kind) {
        U32 skel=key->skeleton;
        auto* map=(Unk_DcMap*)LookupPointerOrDefault(key->map,nullptr);
        auto* curves=map?(Unk_CurveDescArray*)sub_0bc4820(map,coverKey(kind)):nullptr;
        g_1644c78.sub_07b1140(skel,curves,0xb669b16a);
    }
}

// @func 0x00197740
void Unk_CoverController::Init(Unk_NavCharacter* npc,Unk_NavControl* nav)
{
    Unk_AnimActionController::Init(npc,nav);
    U32 skeleton=Unk_NavCharSkeletonId(npc);
    void* data=slot<void*>(npc,0xa78);
    RECON_ASSERT(g_157dde0,"g_pAiCoverDataObserver",COVER_FILE,"Init",0x186);
    auto& observer=*g_157dde0;
    U32 map=at<U32>(data,8);
    U32 i=0;
    for (;i<observer.count;++i)
        if (observer.keys[i].skeleton==skeleton && observer.keys[i].map==map) break;
    if (i==observer.count && i<256) {
        observer.keys[i]={skeleton,map};
        observer.sub_01a0a70(observer.keys+i);
        ++observer.count;
    }
    sub_0197840(this);
}


#include "unk/ndlib-util.h"
#include "unk/game-interactable.h"
#include "unk/nd-interactable.h"
Process* sub_04f0870(Unk_ActionPack*);


// @func 0x001988d0
U32 sub_01988d0(U32 from,U32 to,U32 state,U32 stance,float phase)
{
    if (state==0x4b2a308c || state==0xa54ab8b1 || state==0xdeebcccf) {
        if (state==0x4b2a308c && !(phase>.5f)) return 0;
        if (state==0xa54ab8b1 && !(phase<.5f)) return 0;
        if (stance==0x6f95261d && to==0xa07230c5) return 0x44d97f32;
        if (stance==0x1f0a5d67 && to==0x5b803cc6) return 0xe7926979;
        return 0;
    }
    static const struct { U32 src,dst,animId; } transitions[]={
        {0xf11eea62,0x4b0c2d76,0xe9959f3d},{0x4b0c2d76,0xf11eea62,0x4ade8976},
        {0xa07230c5,0x5b803cc6,0xe7926979},{0x5b803cc6,0xa07230c5,0x44d97f32},
        {0xf11eea62,0xa07230c5,0xb407b525},{0xa07230c5,0xf11eea62,0x26c6a63f},
        {0x4b0c2d76,0x5b803cc6,0xffc7a5c5},{0x5b803cc6,0x4b0c2d76,0x9a8f64db}
    };
    for (const auto& t:transitions) if (from==t.src && to==t.dst) return t.animId;
    return 0;
}

// @func 0x00198a80
void sub_0198a80(void* c,Process* target,U32 to,U32 overlay,U32 animId,float phase)
{
    auto* npc=owner(c);
    if (!sub_00c81c0(slot<const Unk_ActionPack*>(npc,0x850))) return;
    void* a=anim(npc);
    auto* overlays=at<Unk_AnimOverlays*>(a,0x48);
    auto* layer=sub_09fad80(a);
    U32 state=sub_09cd890(layer);
    auto* current=sub_09fbd30(layer);
    float t=current?current->sub_09e2e50():0;
    BoundFrame ref=sub_0197870(c);
    if (state==0x40684e6f) {
        auto delta=ref.m_loc.m_pos.m-at<Unk_Vec4>(npc,0x110).m;
        if (sqrtf(dot(delta,delta))>=.75f) return;
    }
    overlays->sub_09ee180(overlay,false);
    void* data=sub_09f9630(a);
    U32& from=at<U32>(c,0x3a4);
    U32 transition=0;
    if ((state==0x739488fc && from!=to) || at<U32>(c,0x3dc)==6)
        transition=sub_01988d0(from,to,state,at<U32>(data,0x124),t);
    from=to;
    U32 kind=to==0xf11eea62?0:to==0x4b0c2d76?1:to==0xa07230c5?2:to==0x5b803cc6?3:4;
    if (kind<4) {
        if (kind!=at<U32>(c,0x384)) {
            at<U32>(c,0x384)=kind;
            sub_019c920(c,kind);
        }
        if (kind&1) sub_0199160(c); else sub_0199100(c);
    }
    auto& action=cover(c)->actions[0];
    if (state==0xd4c92635) {
        sub_0107320((Process*)npc,animId,0,0,false);
        if (!running(c,0x20)) {
            action.sub_09c9120();
            action.sub_09c80f0(a,0x739488fc,phase,&ref,false,false,.4f,.4f,3,4,0);
        }
    } else if (transition) {
        sub_0107320((Process*)npc,transition,0,0,false);
        action.sub_09c9120();
        action.sub_09c80f0(a,0xd4c92635,0,&ref,false,false,.4f,.4f,3,2,0);
    } else if (state==0x739488fc) {
        sub_0107320((Process*)npc,animId,0,0,false);
        void* ac=anim(npc);
        U32 id=animId?sub_09f9960(ac,animId).m_animId:0;
        auto* instance=sub_09fbd30((Unk_AnimStateLayer*)sub_09fade0(ac));
        void* entry=instance?sub_09b6a30(instance):nullptr;
        bool request=!entry || at<U32>(entry,0x18)!=id;
        if (!request && phase>=0) {
            float diff=instance->sub_09e2e50()-phase;
            request=fabsf(diff>.5f?1-diff:diff<-.5f?1+diff:diff)>.1f;
        }
        if (request) {
            action.sub_09c9120();
            action.Request(a,0x5e5fe24c,1,&ref,phase);
        }
    } else if (sub_09ccfd0(sub_09fad80(a),0xb9ba05e9)) {
        auto pos=ref.GetLocatorWs().m_pos.m;
        auto delta=at<BoundFrame>(npc,0xd0).GetLocatorWs().m_pos.m-pos;
        if (dot(delta,delta)<4) {
            sub_0107320((Process*)npc,animId,0,0,false);
            action.sub_09c9120();
            action.Request(a,0xb9ba05e9,1,&ref,-1);
        }
    }
    at<I32>(c,0x3bc)=now(npc);
    at<Unk_ProcessHandleRec*>(c,0x3c0)=target?target->m_pHandle:nullptr;
    at<U32>(c,0x3c8)=target?target->field_8c:0;
}

// @func 0x00199450
U32 sub_0199450(Process* sender,Unk_ActionPack* pack,Process** out)
{
    if (out) *out=nullptr;
    if ((at<U8>(pack,0xb4)&0x12)!=2) return 0;
    auto* target=sub_04f0870(pack);
    if (!target) return 0;
    auto send=[&](U32 msg) {
        Unk_BoxedValue ret,args[4]={};
        auto* first=Unk_AsBoxed(args);
        first->m_type=9;
        sub_0becb40((void**)&first->m_value,pack);
        sub_0a71ca0(&ret,sender?sender->m_pHandle:nullptr,sender?sender->field_8c:0,
                    msg,target->m_pHandle,target->field_8c,args,args+1,args+2,args+3);
        return ret;
    };
    auto ok=send(0x9810ab7a);
    if (!sub_0becf20(Unk_AsBoxed(&ok),false)) return 0;
    auto value=send(0x137a122f);
    U32 id=sub_0bed100(Unk_AsBoxed(&value),0);
    if (id && out) *out=target;
    return id;
}
static __m128 flatUnit(__m128 v) { return unit(_mm_blend_ps(v,_mm_setzero_ps(),10),_mm_setzero_ps()); }

// @func 0x001996a0
I32 sub_01996a0(Process* npc,Unk_ActionPack* pack,void* entries)
{
    if (!npc || !pack || !at<U32>(entries,0x80)) return -1;
    auto pos=at<BoundFrame>(npc,0xd0).GetLocatorWs().m_pos.m;
    auto dir=flatUnit(sub_0899d50(pack).m-pos);
    auto& loc=at<Locator>(entries,0x60);
    float best=-__FLT_MAX__;
    I32 index=-1;
    for (U32 i=0;i<at<U32>(entries,0x80);++i) {
        auto offset=at<Unk_Vec4>(entries,0x90+i*0x30).m;
        auto approach=flatUnit(loc.m_pos.m+UnkQ_Rotate(loc.m_rot.m,offset)-pos);
        float score=dot(dir,approach);
        if (score>best) { best=score; index=i; }
    }
    return index;
}

// @func 0x0019f710
bool sub_019f710(void* c,const BoundFrame* ref,void* def)
{
    if (!def) return false;
    auto* npc=owner(c);
    void* a=anim(npc);
    auto* entry=sub_09f99e0(a,at<U32>(def,0));
    if (!entry || !at<void*>(entry,0x28)) return false;
    at<void*>(c,0x3d0)=def;
    sub_0107320((Process*)npc,at<U32>(def,0),at<U32>(def,4),at<U32>(def,8),false);
    auto* data=sub_09f9630(a);
    at<__m128>(data,0x100)=_mm_setr_ps(0,0,.75f,.9f);
    at<U32>(data,0x110)=at<U32>(def,12);
    at<float>(c,0x3ac)=at<float>(def,16);
    if (void* list=at<void*>(entry,0x48)) {
        for (U32 i=0;i<at<U32>(list,4);++i) {
            void* event=at<U8*>(list,8)+i*24;
            U32 id=sub_0a0c2a0(event);
            if (id!=0x63cb10d9 && id!=0x1379cc87 && id!=0xe93e6bf3) continue;
            auto* clip=at<Unk_9f99e0_Clip*>(entry,0x28);
            float t=sub_09dc530(clip,sub_0a0c2b0(event));
            if (id==0x63cb10d9) { at<float>(c,0x3ac)=t; continue; }
            int off=id==0xe93e6bf3?0x100:0x108;
            at<float>(data,off)=t;
            auto* value=sub_0a0c330(event,0x7aecd810);
            at<float>(data,off+4)=t+sub_09dc570(clip,value?sub_09d4630(value):.2f);
        }
    }
    cover(c)->plain[0].sub_09c80f0(a,0x81c8a72b,0,ref,false,false,.2f,.2f,1,2,0);
    return true;
}

// @func 0x001a02d0
void sub_01a02d0(AnimAction* action,BoundFrame* ref,void* a,Unk_NavCharacter* npc,Process* obj)
{
    bool mirror=sub_09cd890(sub_09fad80(a))==0x4c8d23f2;
    auto* entry=sub_09f99e0(a,0x8bb9ce3a);
    Locator hand,root;
    sub_09dc5f0(Unk_NavCharSkeletonId(npc),entry,0xd1164f9c,&hand,mirror,false,0,0);
    sub_09dc5f0(Unk_NavCharSkeletonId(npc),entry,0xeb87513f,&root,mirror,false,0,0);
    auto reach=UnkQ_InvRotate(root.m_rot.m,hand.m_pos.m-root.m_pos.m);
    ref->GetLocatorWs();
    BoundFrame adjusted(*ref);
    if (obj && at<U32>(obj,0x30)==0x310f465e) {
        auto* carry=sub_02c1ad0(obj);
        auto pos=at<BoundFrame>(npc,0xd0).GetLocatorWs().m_pos;
        auto frame=carry->sub_02c3620(&pos);
        auto ws=ref->GetLocatorWs();
        auto local=UnkQ_InvRotate(ws.m_rot.m,frame.GetLocatorWs().m_pos.m-ws.m_pos.m);
        auto offset=_mm_blend_ps(local,_mm_min_ps(local,reach),4)-reach;
        ws=ref->GetLocatorWs();
        adjusted.sub_0a7c000(Unk_Vec4(ws.m_pos.m+UnkQ_Rotate(ws.m_rot.m,offset)));
    }
    action->Request(a,0xd331846f,1,&adjusted,-1);
    sub_09cd8e0(sub_09fad80(anim(npc)),0x11e3b022,ref,-1);
    at<Unk_ProcessHandleRec*>(action,0x30)=obj?obj->m_pHandle:nullptr;
    at<U32>(action,0x38)=obj?obj->field_8c:0;
    if (obj && at<U32>(obj,0x30)==0x310f465e)
        sub_07ad600(slot<NdInteractControl*>(obj,0x1e8),obj,(Process*)npc,0);
}

// @func 0x001a0250
void sub_01a0250(void* c,Process* obj)
{
    auto* npc=owner(c);
    void* a=anim(npc);
    BoundFrame frame=sub_0197870(c);
    sub_01a02d0(&cover(c)->plain[4],&frame,a,npc,obj);
}


#include "unk/game-weapon.h"
void sub_06934a0(Process*,Process*,BoundFrame*,Unk_Vec4*,Unk_Vec4*);

static void copyCoverParams(void* c,const Unk_CinematicParams* params)
{
    at<BoundFrame>(c,0x2c0)=*(const BoundFrame*)params;
    __builtin_memcpy((U8*)c+0x320,(const U8*)params+0x60,0x34);
    __builtin_memcpy((U8*)c+0x358,(const U8*)params+0x98,0x1d);
}

// @func 0x0019ca50
U32 Unk_CoverController::vf_c8(Unk_ActionPack* pack,const Unk_CinematicParams* params)
{
    copyCoverParams(this,params);
    at<U32>(this,0x3a4)=0;
    GetCharacter();
    auto* npc=GetCharacter();
    void* a=anim(npc);
    sub_09f9630(a);
    auto* layer=sub_09fa100(a,0x7339d08c);
    if (at<U32>(pack,8)!=0xac710200) return 0;
    U32 kind=sub_01973b0((Character*)npc,at<U32>(pack,0xc4));
    void* def=at<void*>((void*)params,0x98);
    U32 id=at<U32>((void*)params,0x90);
    sub_09ce110(layer,2);
    if (id) {
        bool flip=def && (at<U8>(def,0x1c)&0x20);
        sub_0107320((Process*)GetCharacter(),id,0,0,flip);
        actions[1].sub_09c80f0(a,0x40684e6f,0,&ref,false,false,.5f,.3f,1,2,0);
    } else {
        BoundFrame frame=GetApReferenceForCover((Unk_CoverActionPack*)pack,kind,at<float>(this,0x3b0));
        Unk_AnimFadeParams fade;
        fade.m_a0=0;
        fade.m_a4=fade.m_a8=.6f;
        fade.m_c8=2;
        fade.m_c9_2=1;
        fade.m_apRef=frame;
        fade.m_hasApRef=1;
        fade.m_c9_9=0;
        sub_09cd0d0(layer,0xe14e9f86,&fade);
    }
    sub_0898520(&at<U32>(this,0x380),pack);
    at<U32>(this,0x384)=kind;
    actions[1].sub_09c9120();
    return 1;
}

static bool validHandle(const Unk_ProcessHandle& h)
{
    return h.m_pRec && h.m_id && h.m_pRec->m_pProcess && h.m_pRec->m_pProcess->field_8c==h.m_id;
}
static void clearHandle(Unk_ProcessHandle& h) { h.m_pRec=nullptr; h.m_id=0; }
static void coverMessage(Process* from,Process* to,U32 msg)
{
    Unk_BoxedValue ret,args[4]={};
    sub_0a71ca0(&ret,from?from->m_pHandle:nullptr,from?from->field_8c:0,
                msg,to?to->m_pHandle:nullptr,to?to->field_8c:0,args,args+1,args+2,args+3);
}

// @func 0x0019ee20
void sub_019ee20(AnimAction* action,void* a,Process* npc)
{
    action->Update(a);
    auto& held=at<Unk_ProcessHandle>(action,0x20);
    auto& pending=at<Unk_ProcessHandle>(action,0x30);
    if (!running(action,0) || slot<bool>(npc,0x6c0)) {
        const auto& handle=validHandle(pending)?pending:held;
        if (auto* obj=Unk_ProcessFromHandle(handle.m_pRec,handle.m_id)) {
            clearHandle(pending);
            clearHandle(held);
            coverMessage(npc,obj,0x28dcc05a);
        }
        return;
    }
    if (!validHandle(held) && validHandle(pending)) {
        if (!(action->GetAnimPhase(a)>.167f)) return;
        auto* obj=Unk_ProcessFromHandle(pending.m_pRec,pending.m_id);
        U32 id=0;
        if (at<U32>(obj,0x30)==0x262e333b) {
            id=at<U32>(obj,0x500);
            coverMessage(nullptr,obj,0xb0a97c5e);
        } else if (sub_0bebb00(at<const void*>(obj,0x38),0xc45de637)) {
            id=sub_06c0f30(obj);
            sub_0a7f5b0(obj);
        }
        if (id) {
            Unk_WeaponSpawnData spawn;
            spawn.m_40=npc?(U64)npc->m_pHandle:0;
            spawn.m_48=npc?npc->field_8c:0;
            spawn.m_58=0x61a48e01;
            spawn.m_5c=0x19d64d2a;
            spawn.m_78=id;
            auto* spawned=sub_06be8f0(&spawn);
            held.m_pRec=spawned?spawned->m_pHandle:nullptr;
            held.m_id=spawned?spawned->field_8c:0;
        } else {
            coverMessage(npc,obj,0x60389c5e);
            held.m_pRec=pending.m_pRec;
            held.m_id=pending.m_id;
        }
        clearHandle(pending);
    } else if (validHandle(held) && action->GetAnimPhase(a)>.55f) {
        BoundFrame frame;
        sub_09ce530(sub_09fad80(a),&frame);
        frame.sub_0a7c000(sub_00adf60((Character*)npc));
        if (auto* obj=Unk_ProcessFromHandle(held.m_pRec,held.m_id)) {
            Unk_Vec4 zero(_mm_setzero_ps());
            auto pos=at<BoundFrame>(obj,0xd0).GetLocatorWs().m_pos;
            sub_06934a0(npc,obj,&frame,&zero,&pos);
        }
        clearHandle(held);
    }
}

// @func 0x0019e790
void sub_019e790(void* c)
{
    auto* npc=owner(c);
    void* a=anim(npc);
    auto& handle=at<Unk_ProcessHandle>(c,0x3c0);
    Process* target=Unk_ProcessFromHandle(handle.m_pRec,handle.m_id);
    auto* pack=sub_0197860(c);
    if (now(npc)-at<I32>(c,0x3bc)<=600 || at<U32>(c,0x3dc)!=7) return;
    auto* layer=sub_09fad80(a);
    if (sub_09cd890(layer)==0xd4c92635) return;
    bool exit=layer && sub_09ccfd0(layer,0x4ed8f2ba);
    bool alt=layer && sub_09ccfd0(layer,0xd2808f2d);
    bool lost=!target || !pack || (at<U8>(pack,0xb4)&0x12)!=2;
    bool delayed=at<bool>(c,0x3db) && now(npc)<at<I32>(c,0x3b8);
    if (lost && ((alt && delayed) || exit)) {
        BoundFrame ref=sub_0197870(c);
        auto& action=cover(c)->actions[0];
        action.sub_09c9120();
        action.Request(a,alt && delayed?0xd2808f2d:0x4ed8f2ba,0,&ref,-1);
        clearHandle(handle);
    } else if (!exit && at<U32>(c,0x3dc)!=7 && sub_09cd890(layer)!=0x40684e6f && !running(c,0xc0)) {
        at<Unk_AnimOverlays*>(a,0x48)->ClearLayer(0x50354075);
        at<U32>(c,0x3a4)=0;
    }
}

// @func 0x0019ea60
void Unk_CoverController::UpdateStatus()
{
    auto* npc=GetCharacter();
    void* a=anim(npc);
    at<I32>(this,0x3dc)=sub_0197c20(this);
    actions[1].Update(a);
    actions[2].Update(a);
    for (int i=0;i<4;++i) plain[i].Update(a);
    actions[0].Update(a);
    sub_019ee20(&plain[4],a,(Process*)npc);
    sub_019e790(this);
    if (running(this,0x160)) {
        auto* notify=&at<Unk_NavCharAnimNotify>(this,0x388);
        sub_0874e10(notify,at<U32>(this,0x16c));
        float phase=actions[2].GetAnimPhase(a);
        float threshold=at<float>(this,0x3b4);
        if (threshold>=0 && phase>=threshold) {
            sub_0872a20(npc,notify,"",0,"");
            actions[2].Reset();
        }
    }
}


struct Unk_NavNotifySettings;
void sub_0874e30(Unk_NavCharAnimNotify*,const Unk_NavNotifySettings*);
float sub_0107390(Unk_NavCharacter*,float,float,float);

// @func 0x0019d090
void Unk_CoverController::vf_b0(void* context)
{
    auto* npc=GetCharacter();
    void* a=anim(npc);
    sub_09ce110(sub_09fad80(a),0xff);
    sub_019ceb0(this);
    at<float>(this,0x3b4)=-1;
    auto& notify=at<Unk_NavCharAnimNotify>(this,0x388);
    notify=Unk_NavCharAnimNotify();
    auto& exit=actions[2];
    exit.Reset();
    if (void* ctrl=slot<void*>(at<void*>(npc,0x610),0x30))
        slot<void>(ctrl,0x240,slot<U32>(ctrl,0x238,0));
    exit.sub_09c9120();
    int state=sub_0197c20(this);
    auto* pack=sub_0197860(this);
    auto& actor=at<BoundFrame>(npc,0xd0);
    BoundFrame initial=pack?sub_0197870(this):BoundFrame(actor);
    BoundFrame follow(initial);
    at<bool>(this,0x3db)=false;
    sub_0197840(this);
    if (!pack) {
        exit.sub_09c80f0(a,0x5d2424dc,0,nullptr,false,false,.4f,.4f,0,2,0);
        notify.field_0c=0x5d2424dc;
    } else if (state==7) {
        at<I32>(this,0x3bc)=-0x40000000;
        exit.Request(a,0x4ed8f2ba,1,nullptr,-1);
        notify.field_0c=0xbf143cc0;
    } else if (state==1) {
        exit.Request(a,0x41c84248,1,&actor,-1);
        notify.field_0c=0x5d2424dc;
        actions[1].Reset();
    } else if (auto* def=sub_019cf90(this,context,&follow)) {
        sub_0107320((Process*)npc,def->m_animId,0,0,false);
        U32 id=def->field_04?0x0812a2d5:0x800c4e16;
        exit.sub_09c80f0(a,id,0,&initial,false,false,.4f,.4f,def->field_04?3:1,2,0);
        if (def->field_04) notify.m_mode=at<U32>(npc,0x668);
        notify.field_0c=id;
        auto* settings=at<Unk_NavNotifySettings*>((void*)def,0x30);
        if (settings) sub_0874e30(&notify,settings);
        else {
            notify.field_08=def->field_24;
            notify.field_04=-1;
        }
        at<float>(this,0x3b4)=def->field_24;
        Unk_AnimActionBlend fallback;
        auto* blend=def->m_pBlend;
        if (!blend) {
            fallback={0,sub_09dc500(sub_09f99e0(a,def->m_animId)),4};
            blend=&fallback;
        }
        exit.sub_09c9150(blend,follow,true);
    } else {
        exit.sub_09c80f0(a,0x5d2424dc,0,&initial,false,false,.4f,.4f,0,2,0);
        notify.field_0c=0x5d2424dc;
    }
    sub_0874e10(&notify,at<U32>(this,0x16c));
    sub_0872a20(npc,&notify,"",0,"");
}

// @func 0x0019df80
void Unk_CoverController::CtrlVf38()
{
    if (!sub_0197860(this)) return;
    auto* npc=GetCharacter();
    auto* a=npc?anim(npc):nullptr;
    auto* layer=a?sub_09fad80(a):nullptr;
    auto* data=a?sub_09f9630(a):nullptr;
    BoundFrame frame=sub_0197870(this);
    if (!data) return;
    bool delayed=at<bool>(this,0x3db) && now(npc)<at<I32>(this,0x3b8);
    int state=sub_0197c20(this);
    if (state==1) {
        auto& rate=at<float>(data,0xf8);
        rate=sub_0107390(npc,rate,1,.5f);
        if (at<U32>(this,0xdc)) {
            auto* instance=sub_09fbd50(layer);
            RECON_ASSERT(instance,"pAnimStateInstance",COVER_FILE,"RequestAnimations",0x944);
            auto* entry=(Unk_9f99e0_Entry*)sub_09b6a30(instance);
            Locator end,base=frame.m_loc,actor=at<Locator>(npc,0x110);
            end.m_pos.m=_mm_setzero_ps();
            end.m_rot.m=_mm_setr_ps(0,0,0,1);
            sub_09dc800(Unk_NavCharSkeletonId(npc),entry,&base,0xeb87513f,&end,false,1);
            auto d=end.m_pos.m-actor.m_pos.m;
            bool aligned=sqrtf(dot(d,d))<.2f && dot(axisZ(end.m_rot.m),axisZ(actor.m_rot.m))>.9f;
            if (aligned || !running(this,0xc0)) {
                U32 id=delayed?0x4b2a308c:0xbf143cc0;
                if (delayed || !running(this,0xc0))
                    actions[1].sub_09c80f0(a,id,0,&frame,false,false,.4f,.4f,0,2,0);
            }
        }
    } else if (state==10 && actions[0].sub_09c94e0(a)) {
        actions[0].Request(a,0xfa5eb96e,1,&frame,-1);
    }
    auto* instance=sub_09fbd50(layer);
    if (state==8 && instance) {
        auto& flags=at<U64>(instance,0xf8);
        bool test=(flags&0x400)!=0;
        float phase=at<float>(this,0x3b4);
        bool ready=phase<0?sub_08711f0((Process*)npc,&at<Unk_Vec4>(npc,0x110),false)
                          :instance->sub_09e2e50()>=phase;
        if (test && ready) {
            instance->sub_09e2b40();
            if (sub_09b6a30(instance)) sub_09b6a30(instance);
            instance->sub_09e2e50();
            flags=(flags&~0x400ull)|0x80000;
        }
    }
    if (delayed && !CtrlVf60() && (state&14)!=6 && sub_09ccfd0(layer,0xd2808f2d))
        sub_01992e0(this);
}


U32 sub_08a8000(Unk_CoverActionPack*,Unk_CoverActionPack**,U32,float);
static float saturated(float x) { return x<0?0:x>1?1:x; }
static float magnitude(__m128 v) { return sqrtf(dot(v,v)); }
static float degreesBetween(__m128 v,__m128 w)
{
    float cosine=dot(v,w);
    return 57.29578f*acosf(cosine<-1?-1:cosine>1?1:cosine);
}
static U32 coverKind(Unk_NavCharacter* npc,Unk_CoverActionPack* pack)
{
    Unk_CoverActionPack* nearby[5];
    U32 count=sub_08a8000(pack,nearby,5,.05f);
    U32 kind=sub_01973b0((Character*)npc,at<U32>(pack,0xc4));
    return count?4:kind;
}

// @func 0x0019bee0
void Unk_CoverController::Enter(Unk_ActionPack* pack,const Unk_CinematicParams* params)
{
    copyCoverParams(this,params);
    at<U32>(this,0x3dc) = 0;
    at<U32>(this,0x3a4) = 0;
    auto* npc=GetCharacter();
    void* a=anim(npc);
    void* data=sub_09f9630(a);
    slot<void*>(npc,0xa78);
    sub_09ce110(sub_09fad80(a),2);
    RECON_ASSERT(at<U32>(pack,8)==0xac710200,"pAp->GetType() == ActionPack::kCoverActionPack",COVER_FILE,"Enter",0x6ac);
    auto* ap=(Unk_CoverActionPack*)pack;
    U32 kind=coverKind(npc,ap);
    BoundFrame initial=GetApReferenceForCover(ap,kind,at<float>(this,0x3b0));
    void* def=at<void*>((void*)params,0x98);
    U32 id=at<U32>((void*)params,0x90);
    auto* entry=sub_09f99e0(a,id);
    sub_019c920(this,kind);
    float phase=0,start,end;
    bool direct=false;
    U32 state=0xe14e9f86;
    if ((params->m_b4&8) || id==0) {
        direct=(params->m_b4&8)==0;
        start=direct?.4f:at<float>((void*)params,0xac);
        end=direct?.2f:start;
        sub_0878740(pack,Unk_Vec4(_mm_set1_ps(at<float>(GetNavControl(),0x24))));
    } else {
        const auto& actor=at<Locator>(npc,0x110);
        float distance=magnitude(actor.m_pos.m-params->field_60.m);
        float angle=degreesBetween(axisZ(params->field_70.m),axisZ(actor.m_rot.m));
        float rotate=saturated((angle-10)/15);
        float travel=saturated((distance-.075f)/.325f);
        float duration=.05f*(1-rotate)+.25f*rotate+.4f*travel;
        auto* clip=entry?at<void*>(entry,0x28):nullptr;
        float cap=.4f;
        if (clip) {
            float left=(1-at<float>((void*)params,0xb0))*at<float>(clip,0x2c)*at<float>(clip,0x28);
            if (left<cap) cap=left;
        }
        start=cap;
        end=duration<cap?duration:cap;
        sub_0107320((Process*)npc,id,0,0,def && (at<U8>(def,0x1c)&0x20));
        phase=at<float>(this,0x370);
        initial=ref;
        state=0x40684e6f;
    }
    if (at<U8>(this,0x374)&0x20) {
        auto& handle=at<Unk_ProcessHandle>(this,0x3e0);
        auto* target=Unk_ProcessFromHandle(handle.m_pRec,handle.m_id);
        U32 overlay=at<U32>(this,0x3f0);
        if (target && overlay) {
            at<Unk_ProcessHandleRec*>(this,0x3c0)=target->m_pHandle;
            at<U32>(this,0x3c8)=target->field_8c;
            at<Unk_AnimOverlays*>(a,0x48)->sub_09ee180(overlay,false);
            at<I32>(this,0x3bc)=now(npc)+150;
        }
        end=.1f;
        clearHandle(handle);
        at<U32>(this,0x3f0)=0;
    }
    auto& action=actions[1];
    action.sub_09c80f0(a,state,phase,&initial,direct,direct,start,end,3,3,1);
    action.sub_09c9120();
    auto* blend=def?at<Unk_AnimActionBlend*>(def,0x38):nullptr;
    if (blend || entry) {
        Unk_AnimActionBlend fallback;
        if (!blend) {
            void* clip=at<void*>(entry,0x28);
            fallback={phase,saturated(1-phase)*(at<float>(clip,0x28)*at<float>(clip,0x2c)),2};
            blend=&fallback;
        }
        auto follow=GetApReferenceForCover(ap,kind,0);
        action.sub_09c9150(blend,follow,true);
    }
    at<bool>(this,0x152)=true;
    float rate=1;
    if (!(at<U8>(this,0x374)&0x20)) {
        auto motion=params->field_80.m;
        auto velocity=slot<Unk_Vec4>(npc,0x660).m;
        float speed=magnitude(motion);
        if (speed>0) rate=dot(unit(motion,_mm_setzero_ps()),velocity)/speed;
        rate=rate<.5f?.5f:rate>1.125f?1.125f:rate;
    }
    at<float>(data,0xf8)=rate;
    sub_0898520(&at<U32>(this,0x380),pack);
    at<U32>(this,0x384)=kind;
    at<U32>(this,0x3a0)=0;
    sub_0199100(this);
}

#include <stdio.h>
bool sub_07d2400(void*,void*,Unk_MoveCandidate*,U32);
// TU 812's diagnostic sink is an empty function, so it has no recovered
// formal parameters. The call site passes context, frame, descriptor and color.
void drawCoverCandidate(void*,BoundFrame*,const Unk_CurveDesc*,const Unk_Vec4*) __asm__("_Z11sub_07d3000v");

// @func 0x0019f9d0
void sub_019f9d0(void* c,void* context,void*,BoundFrame* frame,void* first,U32 count)
{
    auto* npc=owner(c);
    at<BoundFrame>(npc,0xd0).GetParentSpace();
    GetCombatParams((Character*)npc);
    auto base=frame->GetLocatorWs();
    void* a=anim(npc);
    for (U32 i=0;i<count;++i) {
        void* cand=(U8*)first+0x100*i;
        U32 mode=at<U32>(g_15761d0,0xd4)|1;
        U8 flags=at<U8>(cand,0xf0);
        float r=0,g=1,b=(flags&0xc0)?1:0;
        if (flags&0x60) g=0;
        if (flags&0x20) { r=1; b=0; }
        if (flags&0x10) r=b=.5f;
        if (flags&0x12) g=.5f;
        if (flags&8) g=1;
        if (flags&10) b=0;
        if (flags&11) r=1;
        if (flags&1) { g=0; b=1; }
        auto* def=at<Unk_CurveDesc*>(cand,0xe8);
        bool flip=at<U8>(def,0x1c)&0x20;
        auto local=at<BoundFrame>(cand,0).GetLocatorWs();
        Locator start,end;
        start.m_pos.m=end.m_pos.m=_mm_setzero_ps();
        start.m_rot.m=end.m_rot.m=_mm_setr_ps(0,0,0,1);
        bool valid=sub_09dcbd0(a,def->m_animId,&base,&start,flip,def->m_start);
        if (valid) {
            float phase=at<float>(cand,0xe4);
            phase=phase<def->m_start?def->m_start:phase>def->m_end?def->m_end:phase;
            valid=sub_09dcbd0(a,def->m_animId,&local,&end,flip,phase);
        }
        if (mode==3 || (at<U8>(cand,0xf0)&0x20))
            sub_07d2400(context,frame,(Unk_MoveCandidate*)cand,1);
        if (!valid) continue;
        auto origin=at<Locator>(cand,0x60);
        auto velocity=at<Unk_Vec4>(cand,0xd0).m;
        auto target=at<Unk_Vec4>(context,0xc0).m;
        Unk_Mat44 mat;
        for (int j=0;j<4;++j)
            mat.row[j].m=_mm_blend_ps(at<Unk_Vec4>(cand,0x80+16*j).m,_mm_set1_ps(j==3?1.f:0.f),8);
        Unk_Vec4 rotation;
        sub_0cd1060(&rotation,mat);
        auto delta=mat.row[3].m+_mm_setr_ps(0,.05f,0,.05f)-origin.m_pos.m;
        auto z=axisZ(origin.m_rot.m);
        float facing=degreesBetween(z,mat.row[2].m);
        auto direction=unit(velocity,_mm_setzero_ps());
        auto approach=magnitude(delta)>at<float>(context,0x9c)?unit(delta,z):direction;
        float angle=degreesBetween(direction,approach);
        if (g_15761d0[0xa8]) {
            flags=at<U8>(cand,0xf0);
            char entry[128]={},face[128]={},speed[128]={},message[384];
            if (flags&2) sub_01316e0(entry,"InvalidEntryAngle %.1fdeg ",angle);
            if (flags&8) sub_01316e0(face,"InvalidFacingDir %.1fdeg ",facing);
            if (flags&0x80) sub_01316e0(speed,"%0.1f/%0.1fm/s (%0.1f)",dot(direction,target),magnitude(velocity),magnitude(target));
            sprintf(message,"%s @ %0.2f\n%s%s%s%s%s%s%s","",at<float>(cand,0xe4),
                flags&0x40?"NonIdealRange ":"",flags&0x20?"NoClearLineOfMotion ":"",
                flags&0x10?"NotOnNavMap ":"",entry,face,flags&1?"WrongDistanceCat ":"",speed);
        }
        Unk_Vec4 color(_mm_setr_ps(r,g,b,1));
        drawCoverCandidate(context,frame,at<Unk_CurveDesc*>(cand,0xe8),&color);
    }
}


void sub_07d3810(U8*);
U32 sub_07cedf0(void*,void*,void*,void*,U32);
U32 sub_07cf4a0(void*,void*,void*,void*,U32);
void sub_07cf060(void*,void*,void*,U32);
U32 sub_07d1c70(Unk_MoveCandidate*,U32,BoundFrame*);
bool sub_0876fe0(Unk_AnimActionController*,const void*,U32,U32);
struct alignas(16) Unk_CoverQuery {
    U8 bytes[0xf0];
    Unk_CoverQuery() { sub_07d3810(bytes); }
};
struct alignas(16) Unk_CoverCandidate {
    U8 bytes[0x100];
    Unk_CoverCandidate() { sub_07d37c0((Unk_MoveCandidate*)this); }
    auto info() -> Unk_CurveDesc* { return at<Unk_CurveDesc*>(this,0xe8); }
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
};

// @func 0x0019aa00
void sub_019aa00(void* c,const void* source,Unk_ActionPack* pack,Unk_CoverQuery* out,I32 index)
{
    auto* npc=owner(c);
    Unk_CoverQuery local;
    if (!out || !npc) return;
    void* src=(void*)source;
    void* data=slot<void*>(npc,0xa78);
    auto& q=at<Unk_NavCharMoveRecord>(&local,0);
    q.field_b0=Unk_NavCharSkeletonId(npc);
    q.field_e0=at<U8>(src,0x7c);
    q.m_frame=at<BoundFrame>(src,0);
    q.field_80=at<U32>(src,0x70);
    q.field_c0=at<Unk_Vec4>(src,0x60);
    q.field_88[0]=3;
    q.field_88[1]=at<float>(data,0x14);
    q.field_88[2]=at<float>(data,0x18);
    q.field_88[3]=25;
    q.field_88[4]=at<float>(data,0x1c);
    q.field_a0=anim(npc);
    q.field_a8=sub_08693c0(npc);
    auto* player=GetPlayer(0);
    if (pack && player && (at<U8>(npc,0x494)&2)) {
        auto pos=at<BoundFrame>(player,0xd0).GetLocatorWs().m_pos.m;
        if (magnitude(sub_0899d50(pack).m-pos)>.5f)
            q.field_d0.m=_mm_blend_ps(pos,_mm_set1_ps(.5f),8);
    }
    if (index>=0 && U32(index)<at<U32>(src,0x80)) {
        BoundFrame base(at<BoundFrame>(src,0));
        auto& transform=at<Locator>(src,0x90+0x30*index);
        auto& velocity=at<Unk_Vec4>(src,0xb0+0x30*index);
        q.field_e0=true;
        at<U8>(&local,0xe1)=0;
        q.m_frame.m_loc.m_pos.m=base.m_loc.m_pos.m+UnkQ_Rotate(base.m_loc.m_rot.m,transform.m_pos.m);
        q.m_frame.m_loc.m_rot.m=UnkQ_Mul(base.m_loc.m_rot.m,transform.m_rot.m);
        auto rotation=q.m_frame.m_loc.m_rot.m;
        q.field_c0.m=axisZ(rotation)*_mm_set1_ps(magnitude(velocity.m));
        at<float>(&local,0x60)=45;
        q.field_70.m=UnkQ_InvRotate(rotation,base.m_loc.m_pos.m-q.m_frame.m_loc.m_pos.m);
    }
    at<BoundFrame>(out,0)=q.m_frame;
    at<U32>(out,0x60)=q.field_60;
    at<Unk_Vec4>(out,0x70)=q.field_70;
    __builtin_memcpy(out->bytes+0x80,local.bytes+0x80,0x34);
    __builtin_memcpy(out->bytes+0xc0,local.bytes+0xc0,0x24);
}

static bool pairedCover(Unk_ActionPack* pack) { return (at<U8>(pack,0xb4)&0x12)==2; }
// Q14: Inline this helper to match its callers.
static inline bool partnerFrame(Unk_NavCharacter* npc,Unk_ActionPack* pack,BoundFrame& frame,Process*& partner,U32& overlay)
{
    overlay=sub_0199450((Process*)npc,pack,&partner);
    if (!overlay || !partner || !sub_0bebb00(at<const void*>(partner,0x38),0xa5a63e9b)) return false;
    BoundFrame reference;
    if (partner && sub_0bebb00(at<const void*>(partner,0x38),0xa5a63e9b)) {
        auto* ctrl=at<void*>(partner,0x1190);
        Unk_Vec4 vec(_mm_setzero_ps());
        if (ctrl && slot<bool>(ctrl,0x78,&vec) && sub_09ce530(sub_09fad80(anim(partner)),&reference)) {
            frame=reference;
            auto pos=frame.GetLocatorWs().m_pos.m;
            auto partnerPos=at<BoundFrame>(partner,0xd0).GetLocatorWs().m_pos.m;
            frame.sub_0a7c000(Unk_Vec4(_mm_blend_ps(pos,partnerPos,2)));
        }
    }
    return true;
}
static U32 coverConfiguration(void* npc)
{
    void* config=at<void*>(npc,0xf30);
    RECON_ASSERT(config,"m_pConfiguration",".\\game/ai/agent/npc.h","GetConfiguration",0x304);
    return at<U32>(at<void*>(npc,0xf30),0x7c);
}
static void rememberPartner(void* c,Process* target,U32 overlay)
{
    at<Unk_ProcessHandleRec*>(c,0x3e0)=target?target->m_pHandle:nullptr;
    at<U32>(c,0x3e8)=target?target->field_8c:0;
    at<U32>(c,0x3f0)=overlay;
}

// @func 0x0019b8e0
bool Unk_CoverController::vf_a0(const void* source,Unk_ActionPack* pack,Unk_CinematicParams* out)
{
    auto* npc=GetCharacter();
    at<BoundFrame>(npc,0xd0).GetParentSpace();
    RECON_ASSERT(out,"currentDef",COVER_FILE,"UpdateEntry",0x5fb);
    RECON_ASSERT(at<U32>(pack,8)==0xac710200,"pAp->GetType() == ActionPack::kCoverActionPack",COVER_FILE,"UpdateEntry",0x5fc);
    U32 kind=sub_01973b0((Character*)npc,at<U32>(pack,0xc4));
    auto frame=GetApReferenceForCover((Unk_CoverActionPack*)pack,kind,at<float>(this,0x3b0));
    BoundFrame check(frame);
    Unk_CoverQuery query;
    sub_019aa00(this,source,pack,&query,-1);
    if (out->m_b4&0x20) {
        Process* partner=nullptr;
        U32 overlay;
        if (!pairedCover(pack) || !partnerFrame(npc,pack,check,partner,overlay)) return false;
    } else if (pairedCover(pack)) return false;
    auto* def=(Unk_CurveDesc*)out->field_98;
    if (!def) return false;
    if ((at<U8>(def,0x1c)&1) && !slot<bool>(npc,0x9b0,nullptr)
        && magnitude(out->field_60.m-at<Unk_Vec4>(npc,0x110).m)>.5f)
        return vf_98(source,pack,out);
    auto* nav=slot<void*>(at<void*>(npc,0x610),0x38);
    if (slot<bool>(nav,0x210)) return true;
    if (pairedCover(pack)!=bool(out->m_b4&0x20)) return false;
    Unk_CoverCandidate candidate;
    if (!sub_07d1150(&query,def,&frame,(Unk_MoveCandidate*)&candidate)) return false;
    if (out->field_90!=at<U32>(&candidate,0xc0)) return false;
    sub_07cf060(&query,&frame,&candidate,1);
    if (at<U32>(&candidate,0xf0)) return false;
    U32 mode=at<U32>((void*)source,0x70);
    bool allowed=sub_0876fe0(this,&candidate,mode,!(at<U8>(candidate.info(),0x1c)&0x10));
    out->m_b4=(out->m_b4&~0x40)|(allowed?0x40:0);
    auto loc=candidate.locator();
    out->field_60.m=_mm_blend_ps(loc.m_pos.m,at<Unk_Vec4>(npc,0x110).m,2);
    out->field_70=loc.m_rot;
    out->Frame()=candidate.frame();
    out->field_b0=at<U32>(&candidate,0xe4);
    out->m_b4&=~2;
    out->field_80=at<Unk_Vec4>(&candidate,0xd0);
    out->field_a8=now(npc);
    return true;
}



// @func 0x0019aed0
bool Unk_CoverController::vf_98(const void* source,Unk_ActionPack* pack,Unk_CinematicParams* out)
{
    RECON_ASSERT(out,"outDef",COVER_FILE,"ResolveDefaultEntry",0x579);
    RECON_ASSERT(at<U32>(pack,8)==0xac710200,"pAp->GetType() == ActionPack::kCoverActionPack",COVER_FILE,"ResolveDefaultEntry",0x57a);
    if (!out) return false;
    auto* npc=GetCharacter();
    anim(npc);
    U32 kind=sub_01973b0((Character*)npc,at<U32>(pack,0xc4));
    auto frame=GetApReferenceForCover((Unk_CoverActionPack*)pack,kind,at<float>(this,0x3b0));
    Process* partner=nullptr;
    U32 overlay=0;
    if (pairedCover(pack) && !partnerFrame(npc,pack,frame,partner,overlay)) return false;
    void* curves=sub_0199390(this,kind);
    if (!curves) return false;
    Unk_CoverQuery query;
    sub_019aa00(this,source,pack,&query,-1);
    Unk_CoverCandidate options[16];
    U32 count=sub_07cf4a0(&query,curves,&frame,options,16);
    auto* nav=slot<void*>(at<void*>(npc,0x610),0x38);
    U32 mode=slot<U32>(nav,0x1b0,at<U32>((void*)source,0x70),0,0,0,0);
    float best=-1;
    I32 index=-1;
    auto& actor=at<Locator>(npc,0x110);
    auto forward=axisZ(actor.m_rot.m);
    for (U32 i=0;i<count;++i) {
        auto loc=options[i].locator();
        Unk_Vec4 delta(_mm_blend_ps(loc.m_pos.m-actor.m_pos.m,_mm_setzero_ps(),10));
        float distance=magnitude(delta.m);
        float limit=slot<float>(nav,0x1a0,&delta,mode)+.1f;
        auto dir=distance>=limit?unit(delta.m,_mm_setzero_ps()):forward;
        float score=dot(dir,axisZ(loc.m_rot.m));
        if (score>best) { index=i; best=score; }
    }
    if (index<0 || U32(index)>=count) return false;
    auto& chosen=options[index];
    RECON_ASSERT(chosen.info(),"defaultEntry.m_pDcDef",COVER_FILE,"ResolveDefaultEntry",0x5cf);
    if (!chosen.info()) return false;
    auto loc=chosen.locator();
    BoundFrame ref(chosen.frame());
    bool alternate=at<U8>(chosen.info(),0x1c)&0x10;
    bool accepted=sub_0876fe0(this,&chosen,mode,!alternate);
    out->m_b4=(out->m_b4&~0x40)|(accepted?0x40:0);
    out->Frame()=ref;
    out->field_90=at<U32>(&chosen,0xc0);
    out->field_98=(U64)chosen.info();
    out->m_b4=(out->m_b4&~1)|alternate;
    out->field_a4=coverConfiguration(npc);
    out->m_b4=(out->m_b4&~0x30)|0x10|(overlay?0x20:0);
    out->field_b0=at<U32>(&chosen,0xe4);
    out->field_60=loc.m_pos;
    out->field_70=loc.m_rot;
    out->field_80.m=_mm_setzero_ps();
    out->field_a8=now(npc);
    if (overlay) rememberPartner(this,partner,overlay);
    return true;
}

// @func 0x001998c0
bool Unk_CoverController::vf_90(const void* source,Unk_ActionPack* pack,Unk_CinematicParams* out)
{
    auto* npc=GetCharacter();
    auto& actor=at<BoundFrame>(npc,0xd0);
    const Locator* parent=actor.GetParentSpace();
    RECON_ASSERT(out,"outDef",COVER_FILE,"ResolveEntry",0x4b8);
    if (!out) return false;
    U32 kind=sub_01973b0((Character*)npc,at<U32>(pack,0xc4));
    auto frame=GetApReferenceForCover((Unk_CoverActionPack*)pack,kind,at<float>(this,0x3b0));
    Unk_CoverQuery query;
    sub_019aa00(this,source,pack,&query,at<I32>(g_15761d0,0xdc));
    Process* partner=nullptr;
    U32 overlay=0;
    if (pairedCover(pack) && !partnerFrame(npc,pack,frame,partner,overlay)) return false;
    void* curves=sub_0199390(this,kind);
    if (!curves) return false;
    void* a=anim(npc);
    Unk_AnimOverlays* overlays=nullptr;
    U32 previous=0,layer=0;
    if (overlay) {
        auto* sets=at<Unk_AnimOverlays*>(a,0x48);
        if (void* data=LookupPointerOrDefault(overlay,nullptr)) {
            layer=at<U32>(data,0xc);
            previous=sets->sub_09ee550(layer);
            sets->sub_09ee180(overlay,false);
            overlays=sets;
        }
    }
    Unk_CoverCandidate options[50];
    U32 count=sub_07cedf0(&query,curves,&frame,options,50);
    I32 index=-1;
    void* src=(void*)source;
    if (!count && at<U8>(src,0x7d) && !(at<U8>(npc,0x494)&2)) {
        auto start=actor.m_loc;
        auto* nav=sub_08693c0(npc);
        index=sub_01996a0((Process*)npc,pack,src);
        if (index>=0 && U32(index)<at<U32>(src,0x80)) {
            auto offset=at<Unk_Vec4>(src,0x90+0x30*index).m;
            Unk_Vec4 end(start.m_pos.m+UnkQ_Rotate(start.m_rot.m,offset));
            if (nav->sub_089f6c0(start.m_pos,end)) {
                sub_019aa00(this,source,pack,&query,index);
                count=sub_07cedf0(&query,curves,&frame,options,50);
            }
        }
    }
    auto base=frame.GetLocatorWs();
    Locator result;
    bool success=true;
    U32 forced=at<U32>(this,0x3a0);
    if (forced && sub_09dcc40(anim(npc),forced,&base,&result,false)) {
        out->Frame()=frame;
        out->field_90=forced;
        out->field_98=0;
        out->field_a4=1;
        out->m_b4&=~1;
        out->field_b0=0;
        out->field_80.m=_mm_setzero_ps();
    } else if (count) {
        auto& chosen=options[sub_07d1c70((Unk_MoveCandidate*)options,count,&frame)];
        RECON_ASSERT(chosen.info(),"pSelectedEntry->m_pDcDef",COVER_FILE,"ResolveEntry",0x52b);
        out->Frame()=chosen.frame();
        out->field_90=at<U32>(&chosen,0xc0);
        out->field_98=(U64)chosen.info();
        out->m_b4=(out->m_b4&~1)|((at<U8>(chosen.info(),0x1c)>>4)&1);
        out->field_a4=coverConfiguration(npc);
        out->field_b0=at<U32>(&chosen,0xe4);
        out->field_80=at<Unk_Vec4>(&chosen,0xd0);
        auto local=chosen.locator();
        const auto* binding=chosen.frame().GetParentSpace();
        result.m_pos.m=binding->m_pos.m+UnkQ_Rotate(binding->m_rot.m,local.m_pos.m);
        result.m_rot.m=UnkQ_Mul(binding->m_rot.m,local.m_rot.m);
        auto current=actor.GetLocatorWs();
        if (index>0) {
            success=magnitude(result.m_pos.m-current.m_pos.m)<1;
            out->m_b4|=2;
        } else out->m_b4&=~2;
    } else {
        out->field_a4=coverConfiguration(npc);
        out->Frame()=frame;
        out->field_90=0;
        out->field_98=0;
        out->m_b4|=1;
        out->field_b0=0;
        out->field_80.m=_mm_setzero_ps();
        auto* nav=GetNavControl();
        float back=nav?at<float>(nav,0x24):0;
        result.m_rot=base.m_rot;
        result.m_pos=sub_0197480(base,back+(overlay?.5f:0));
        success=false;
    }
    auto current=actor.GetLocatorWs();
    result.m_pos.m=_mm_blend_ps(result.m_pos.m,current.m_pos.m,2);
    out->field_60.m=UnkQ_InvRotate(parent->m_rot.m,result.m_pos.m-parent->m_pos.m);
    out->field_70.m=UnkQ_Mul(UnkQ_Conj(parent->m_rot.m),result.m_rot.m);
    out->m_b4=(out->m_b4&~0x20)|(overlay?0x20:0);
    if (success) {
        if (overlay) rememberPartner(this,partner,overlay);
        out->field_a8=now(npc);
    }
    if (overlays) {
        if (previous) overlays->sub_09ee180(previous,false);
        else overlays->ClearLayer(layer);
    }
    return success;
}
