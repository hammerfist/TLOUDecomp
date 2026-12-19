// TU 490, 0x4c43b0..0x4c7b6e, 61 functions.
// t1ps4/src/game/player/player-push-object.cpp [V 0x4c5984].
// Player::PushObject and Player::WeighDown registered at 0x4c7af0.
#include "unk/player-push-object.h"
#include "unk/assert.h"

namespace {
constexpr const char* kPushObjectFile =
    "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/player-push-object.cpp";
using Ctrl = Unk_PushCtrl;
using Vec = Unk_Vec4;
template<class T> T& at(void* p,size_t offset) { return *(T*)((U8*)p+offset); }
inline void* part(void* p,size_t offset) { return at<void*>(p,offset); }
template<class R,class... A> R slot(void* p,size_t offset,A... args)
{
    return ((R(*)(void*,A...))(*(void***)p)[offset/8])(p,args...);
}
inline Ctrl* ctrl(Process* p) { return at<Ctrl*>(p,0x11a8); }
inline void save(Unk_ProcessHandle& h,Process* p)
{
    // Q14: Select the handle before the ID to match the load order.
    auto* rec = p ? p->m_pHandle : nullptr;
    auto id = p ? p->field_8c : 0;
    at<void*>(&h,0) = rec;
    at<U32>(&h,8) = id;
}
inline Process* resolve(Unk_ProcessHandle& h)
{
    return Unk_ProcessFromHandle(at<Unk_ProcessHandle>(&h,0));
}
inline Unk_MoveAction* action490(Ctrl* c,int id)
{
    auto* a = c->sub_07f4f20(0,false);
    return a && a->m_id==id ? a : NULL;
}
inline bool running(Unk_MoveAction* a) { return a && (a->m_state|1)!=3; }
}

struct Unk_PushState : Unk_PlayerStateBase {
    ~Unk_PushState() override;
    void OnEvent(Unk_Event*) override;
    void Enter() override;
    void Exit() override;
    void Update() override;
    void Relocate(I64,uintptr_t,uintptr_t) override;
    void vf_40() override;
    void* helper;
    bool signalled;
};
struct Unk_WeighDown : Unk_PlayerStateBase {
    ~Unk_WeighDown() override;
    void OnEvent(Unk_Event*) override;
    void Enter() override;
    void Exit() override;
    void Update() override;
    void Relocate(I64,uintptr_t,uintptr_t) override;
    void vf_40() override;
};

// @func 0x004c43b0
void Unk_PushCtrl::vf_10(Character* p,PlayerMoveSequencer* seq)
{
    MoveActionController::vf_10(p,seq);
    arms[0].Init(p,0,false,false);
    arms[1].Init(p,1,false,false);
    at<float>(this,0x648) = -1;
    at<U32>(this,0x650) = 0;
    at<U32>(this,0x64c) = 0;
    at<bool>(this,0x658) = false;
    enabled = false;
}

// @func 0x004c4430
void Unk_PushCtrl::vf_18(intptr_t delta,uintptr_t lo,uintptr_t hi)
{
    MoveActionController::vf_18(delta,lo,hi);
    arms[0].vf_18(delta,lo,hi);
    arms[1].vf_18(delta,lo,hi);
}

// @func 0x004c4490
// Q14: Match the branch order at the return.
Unk_MoveAction* sub_04c4490(Ctrl* c)
{
    auto* a = c->sub_07f4f20(0,false);
    if (!a || a->m_id != 0) return nullptr;
    return a;
}
// @func 0x004c44b0
// Q14: Match the branch order at the return.
Unk_MoveAction* Unk_PushCtrl::vf_b0()
{
    auto* a = this->sub_07f4f20(0,false);
    if (a && a->m_id == 1) return a;
    return nullptr;
}
// @func 0x004c44d0
// Q14: Match the branch order at the return.
Unk_MoveAction* Unk_PushCtrl::vf_b8()
{
    auto* a = this->sub_07f4f20(0,false);
    if (a && a->m_id == 2) return a;
    return nullptr;
}
// @func 0x004c44f0
void Unk_PushCtrl::vf_30(Process* p) { save(object,p); }

// @func 0x004c5000
void Unk_PushCtrl::vf_60()
{
    if (auto* obj = sub_02da010(resolve(object))) {
        obj->sub_02dd900();
        sub_02dd6d0(obj,(Character*)m_pOwner);
    }
    if (at<bool>(this,0x658)) {
        at<Vec>(m_pOwner,0x1ec0) = _mm_setzero_ps();
        at<bool>(this,0x658) = false;
    }
    save(object,NULL);
    at<bool>(this,0x150) = at<bool>(this,0x290) = false;
    vf_100(false);
}

// @func 0x004c5120
void Unk_PushCtrl::vf_68() { save(weight,NULL); }

// @func 0x004c5140
void sub_04c5140(Ctrl* c,U32* id,float* phase,bool useTime,float elapsed,float duration)
{
    if (useTime) {
        *id = 4;
        float t = (duration-elapsed)/duration;
        t = t>0 ? t : 0;
        *phase = t<1 ? t : 1;
    } else {
        *id = sub_05383f0((Character*)c->m_pOwner);
        *phase = sub_09fbd50(sub_09fad80(sub_07dcc00(c->m_pOwner)))->sub_09e2e50();
    }
}

// @func 0x004c51c0
bool sub_04c51c0(Ctrl* c,const Vec* step,float change)
{
    auto sq = step->m*step->m;
    float length = UnkV_SafeSqrt(UnkV_Splat0(sq)+UnkV_Splat2(sq))[0];
    return !(length>0.01f) && !(__builtin_fabsf(change)>0.005f) && at<float>(c,0x580)>0;
}
// @func 0x004c5300
bool sub_04c5300(float value)
{
    // Q14: validate the nonnegative input before the linear threshold test.
    RECON_ASSERT(value >= 0.f, "value >= 0.f", kPushObjectFile, "IsLinearValid", 0x3a9);
    return value > 0.01f;
}
// @func 0x004c5360
bool sub_04c5360(float value)
{
    // Q14: validate the nonnegative input before the rotation threshold test.
    RECON_ASSERT(value >= 0.f, "value >= 0.f", kPushObjectFile, "IsRotationValid", 0x3af);
    return value > 0.005f;
}
// @func 0x004c63b0
bool sub_04c63b0(Ctrl* c,float value) { return at<float>(c,0x588)>value; }
// @func 0x004c63c0
float sub_04c63c0(float angle) { return (angle-90)*0.4f/20; }
// @func 0x004c63e0
float sub_04c63e0(float angle) { return (angle-90)*0.4f/20; }

// @func 0x004c6a90
void sub_04c6a90(Ctrl* c,void* visitor)
{
    auto fn = (void(*)(void*,Character*))(*(void***)visitor)[0];
    fn(visitor,c->m_pOwner);
}
// @func 0x004c6ab0
U32 Unk_PushCtrl::vf_70()
{
    auto* obj = vf_80();
    return obj ? at<U32>(obj,0x670) : 0xdc8fd821;
}
// @func 0x004c6ae0
PushObject* Unk_PushCtrl::vf_80() { return sub_02da010(resolve(object)); }
// @func 0x004c6b70
PushObject* Unk_PushCtrl::vf_88() { return sub_02da010(resolve(weight)); }
// @func 0x004c6c00
void Unk_PushCtrl::vf_90(Process* p) { save(weight,p); }
// @func 0x004c6c30
bool Unk_PushCtrl::vf_98() { return vf_80()!=NULL; }
// @func 0x004c6c50
bool Unk_PushCtrl::vf_a0() { return vf_80() && vf_80()->vf_550(); }
// @func 0x004c6c90
bool Unk_PushCtrl::vf_c0()
{
    return sub_09fbd50(sub_09fad80(sub_07dcc00(m_pOwner)))->sub_09e2b40()==0xcb5fc8e6;
}
// @func 0x004c6cd0
bool Unk_PushCtrl::vf_c8() { return running(vf_b0()); }
// @func 0x004c6d00
bool Unk_PushCtrl::vf_d0() { return running(vf_b8()); }
// @func 0x004c6d30
bool Unk_PushCtrl::vf_d8()
{
    auto* p = vf_80();
    return !p || (at<U8>(p,0x4a1)&0x40);
}

// @func 0x004c6d60
Ctrl* sub_04c6d60()
{
    auto* c = new Ctrl();
    at<float>(c,0x280) = -1;
    return c;
}

// @func 0x004c6e70
Unk_ProcessStateObj* sub_04c6e70(const Unk_StateRecord* record,void*)
{
    auto* state = new Unk_PushState;
    state->m_pRecord = record;
    return state;
}
// @func 0x004c6ea0
bool sub_04c6ea0(Character* p) { return sub_0a802a0(p,&g_15ea928); }
// @func 0x004c6eb0
Unk_ProcessStateObj* sub_04c6eb0(const Unk_StateRecord* record,void*)
{
    auto* state = new Unk_WeighDown;
    state->m_pRecord = record;
    return state;
}
// @func 0x004c6ee0
bool sub_04c6ee0(Character* p) { return sub_0a802a0(p,&g_15ea948); }

// @func 0x004c6ef0 sym=_ZN12Unk_PushCtrlD2Ev
// @func 0x004c6f60 sym=_ZN12Unk_PushCtrlD0Ev
Unk_PushCtrl::~Unk_PushCtrl() {}

// @func 0x004c6fd0
bool Unk_PushCtrl::vf_e0() { return resolve(other) != nullptr; }
// @func 0x004c7060
void Unk_PushCtrl::vf_e8(Process* p) { save(other,p); }
// @func 0x004c7090
void Unk_PushCtrl::vf_f0() { save(other,NULL); }
// @func 0x004c70b0
bool Unk_PushCtrl::vf_f8() { return enabled; }
// @func 0x004c70c0
void Unk_PushCtrl::vf_100(bool value) { enabled = value; }

// @func 0x004c70d0 sym=_ZN13Unk_PushStateD2Ev
// @func 0x004c70e0 sym=_ZN13Unk_PushStateD0Ev
Unk_PushState::~Unk_PushState() {}
// @func 0x004c7100
void Unk_PushState::OnEvent(Unk_Event* event)
{
    if (at<U32>(event,0)==0x6a2005f0) {
        signalled = true;
        return;
    }
    Unk_PlayerStateBase::OnEvent(event);
}
// @func 0x004c7340
void Unk_PushState::Exit() { ctrl(m_pOwner)->vf_60(); }
// @func 0x004c79b0
void Unk_PushState::Relocate(I64 delta,uintptr_t lo,uintptr_t hi)
{
    char* q = (char*)helper;
    if (q < (char*)hi && q >= (char*)lo && q)
        helper = q + delta;
    Unk_ProcessStateObj::Relocate(delta,lo,hi);
}
// @func 0x004c79d0
void Unk_PushState::vf_40() {} // ret
// @func 0x004c79e0 sym=_ZN13Unk_WeighDownD2Ev
// @func 0x004c79f0 sym=_ZN13Unk_WeighDownD0Ev
Unk_WeighDown::~Unk_WeighDown() {}
// @func 0x004c7a10
void Unk_WeighDown::OnEvent(Unk_Event* event) { Unk_PlayerStateBase::OnEvent(event); }
// @func 0x004c7a20
void Unk_WeighDown::Enter() { ctrl(m_pOwner)->vf_48(); }
// @func 0x004c7a40
void Unk_WeighDown::Exit() { ctrl(m_pOwner)->vf_68(); }
// @func 0x004c7a60
void Unk_WeighDown::Update()
{
    auto* p = (Character*)m_pOwner;
    sub_054ca70(this);
    ctrl(p)->vf_80();
    if (auto* action = ctrl(p)->vf_b8()) {
        if (!running(action))
            slot<void>(p,0xa60);
    } else
        sub_04a62c0(p);
}
// @func 0x004c7ad0
void Unk_WeighDown::Relocate(I64 delta,uintptr_t lo,uintptr_t hi)
{
    Unk_ProcessStateObj::Relocate(delta,lo,hi);
}
// @func 0x004c7ae0
void Unk_WeighDown::vf_40() {} // ret

Unk_StateRecord g_15ea928,g_15ea948;
// @func 0x004c7af0 sym=_GLOBAL__sub_I_player_push_object.cpp
static struct Init490 {
    Init490()
    {
        sub_001b9a0(&g_15ea928,"Player","PushObject",sub_04c6e70,StringToStringId("PushObject",true),4);
        sub_001b9a0(&g_15ea948,"Player","WeighDown",sub_04c6eb0,StringToStringId("WeighDown",true),4);
    }
} s_init490;

#include "unk/camera.h"
#include "unk/state-script.h"

namespace {
inline void notify490(U32 event,Character* p,void* object)
{
    Unk_BoxedValue args[4] = {};
    args[0].m_type = 3;
    args[0].m_value = at<U32>(p,0xa8);
    if (object) {
        args[1].m_type = 3;
        args[1].m_value = at<U32>(object,0xa8);
    }
    sub_0777390(&g_1642b90,event,args,args+1,args+2,args+3);
}
inline void overlay490(Character* p,U32 id)
{
    at<Unk_AnimOverlays*>(sub_07dcc00(p),0x48)->sub_09ee180(id,false);
}
}

// @func 0x004c4520
void Unk_PushCtrl::vf_38(void* process)
{
    auto* p = (Character*)m_pOwner;
    void* move = (U8*)p+0x2528;
    sub_0473160(move,false,false);
    sub_0472bc0(move,true);
    sub_04724c0(move,sub_0472860(move));
    sub_07f4e80(0,true);
    CreateAction(0);
    auto* obj = sub_02da010((Process*)process);
    target = obj->sub_02db0f0(p->m_boundFrame.GetLocatorWs().m_pos);
    at<U32>(this,0x510) = obj->sub_02de360();
    overlay490(m_pOwner,at<U32>(this,0x510));
    auto* action = (Unk_MoveAction*)operator new(0x70);
    sub_0537d60(action,&target,1);
    sub_07f4cd0(0,action);
    at<float>(this,0x580) = -1;
    at<float>(this,0x588) = 0;
    at<Vec>(this,0x590) = _mm_setzero_ps();
    at<U32>(this,0x5a0) = 0;
    at<float>(this,0x648) = -1;
    at<U32>(this,0x650) = at<U32>(this,0x64c) = at<U32>(this,0x654) = 0;
    notify490(0x31952096,p,process);
    if (obj)
        sub_02dd480(obj,p);
}

// @func 0x004c4dd0
void Unk_PushCtrl::vf_48()
{
    auto* p = (Character*)m_pOwner;
    sub_07f4e80(0,true);
    CreateAction(2);
    overlay490(p,0x6b6ead85);
    PushObject* obj = vf_88();
    auto frame = obj->sub_02db0f0(p->m_boundFrame.GetLocatorWs().m_pos);
    Locator loc = frame.GetLocatorWs();
    loc.m_pos = rotate490(_mm_setr_ps(0,1.1f,0,1.1f),loc.m_rot.m)+loc.m_pos.m;
    frame.SetLocatorWs(loc);
    auto* action = (Unk_MoveAction*)operator new(0x60);
    sub_05384a0(action,&frame,obj);
    sub_07f4cd0(0,action);
    notify490(0xc3051fe4,(Character*)m_pOwner,NULL);
}

// @func 0x004c6920
bool sub_04c6920(Ctrl* c,Locator* out)
{
    alignas(16) U8 sample[0x30];
    auto* layer = sub_09fad80(sub_07dcc00(c->m_pOwner));
    bool ok = sub_09df520(layer,0xeb87513f,sample,(void*)1,NULL,0,true);
    Vec rotation = at<Vec>(sample,0x10);
    Vec offset = at<Vec>(sample,0x20);
    Locator loc = ((Character*)c->m_pOwner)->m_boundFrame.GetLocatorWs();
    out->m_pos = rotate490(offset.m,loc.m_rot.m)+loc.m_pos.m;
    out->m_rot = compose490(loc.m_rot.m,rotation.m);
    return ok;
}

// @func 0x004c7120
void Unk_PushState::Enter()
{
    auto* p = (Character*)m_pOwner;
    auto* pad = &at<Unk_PlayerJoypad>(p,0x1cb0);
    float amount = sub_07be490(pad,0);
    Vec dir = sub_07be3d0(pad,0);
    helper = operator new(0x340);
    sub_0477300(helper);
    sub_0477350(helper,p,dir,amount);
    signalled = false;
    slot<void>(part(p,0x1088),0x68,-1,1);
    ctrl(p)->vf_100(true);
    alignas(16) U8 params[0x60] = {};
    at<float>(params,0x10) = at<float>(params,0x14) = at<float>(params,0x54) = -1;
    params[0x18] = 1;
    bool swim = slot<bool>(p,0xb70);
    U64 settings = swim ? 0x200000258ull : 0x20000012cull;
    void* camera = swim ? &g_158afd0 : &g_158a780;
    sub_028c780(at<U32>(p,0x27d4),&camera,0,&settings,swim ? NULL : params);
    at<U64>(p,0x1268) = 0;
    at<U32>(p,0x1270) = 0;
    at<U8>(p,0x1278) = g_115ae20.m_value;
    at<I32>(p,0x127c) = -1;
    at<bool>(p,0x1260) = false;
    _mm_storeu_ps(&at<float>(p,0x1288),_mm_setzero_ps());
    slot<void>((U8*)p+0x1240,8,p);
}

namespace {
inline __m128 forward490(Character* p)
{
    auto q = p->m_boundFrame.GetLocatorWs().m_rot.m;
    float x=q[0], y=q[1], z=q[2], w=q[3];
    float yz = y*z-w*x;
    __m128 v = _mm_setr_ps(x*z+w*y,yz,-(x*x+y*y),yz);
    return v+v+_mm_setr_ps(0,0,1,0);
}
inline bool leavePush(Character* p,PushObject* obj,Unk_PlayerJoypad* pad)
{
    if (!obj)
        sub_04a62c0(p);
    else {
        if (slot<bool>(part(p,0x10c8),0x1c8)) {
            if ((at<U8>(obj,0x4a1)&2) && obj->vf_558() && obj->vf_560((U64)p)) {
                ctrl(p)->vf_90(obj);
                slot<void>(p,0xaf0);
            } else if (!(at<U32>(obj,0x4a0)&0x10200)) {
                Vec dir = sub_07be3d0(pad,0);
                float amount = sub_07be490(pad,0);
                if (amount==0) {
                    dir = forward490(p);
                    amount = 1;
                }
                if (sub_04b0dc0(p,dir,amount))
                    return true;
            }
        }
        sub_04a62c0(p);
        if (!(at<U8>(obj,0x4a1)&2) && sub_04b0bf0(p))
            return true;
    }
    if (!slot<bool>(part(p,0x1170),0xf0))
        return false;
    ctrl(p)->vf_40();
    slot<void>(p,0xa90);
    return true;
}
}

// @func 0x004c7360
void Unk_PushState::Update()
{
    auto* p = (Character*)m_pOwner;
    sub_054ca70(this);
    auto* obj = ctrl(p)->vf_80();
    if (ctrl(p)->vf_f8()) {
        if (auto* gate = part(p,0x1088))
            if (slot<int>(gate,0x90)==-1) {
                ctrl(p)->vf_38(obj);
                ctrl(p)->vf_100(false);
            }
        return;
    }
    if (auto* action = ctrl(p)->vf_b0()) {
        if (!running(action))
            sub_04b1590(p);
        return;
    }
    if (auto* action = ctrl(p)->vf_b8()) {
        if (!running(action))
            slot<void>(p,0xa60);
        return;
    }
    if (signalled) {
        ctrl(p)->vf_40();
        if (obj && (at<U8>(obj,0x4a1)&2))
            sub_04b0b80(p);
        else
            sub_04b1590(p);
        signalled = false;
        return;
    }
    bool locked = obj && ((at<U8>(obj,0x4a2)&1) || obj->vf_3f0() ||
                          ctrl(p)->vf_c0() || ctrl(p)->vf_c8() || obj->sub_02dcdc0());
    auto* pad = &at<Unk_PlayerJoypad>(p,0x1cb0);
    if (sub_07be4e0(pad,0x42f684d3,false) && !locked) {
        ctrl(p)->vf_40();
        if (obj && (at<U8>(obj,0x4a1)&2))
            sub_04b0b80(p);
        return;
    }
    if (leavePush(p,obj,pad)) {
        sub_054ca70(this);
        return;
    }
    Ctrl* c = ctrl(p);
    Vec a = sub_07be3d0(pad,0);
    Vec b = sub_07be3d0(pad,1);
    bool changed = c->vf_50(&a,&b);
    sub_04773b0(helper,p,pad);
    ctrl(p)->vf_78(helper,changed);
    if (ctrl(p)->vf_f8())
        return;
    int port = at<int>(p,0x27d4);
    const auto* config = slot<bool>(p,0xb70) ? (const Unk_CameraConfig*)g_1512d18 : &g_158a780;
    auto* camera = sub_028c7d0(port,&config);
    if (ctrl(p)->vf_d8() && camera) {
        void* current = part(camera,0x118);
        if (current==g_1512b40 || current==g_1512d18) {
            __m128 dir = forward490(p);
            dir[1] = 0;
            Vec horizontal = UnkV_NormalizeOr(dir,UnkV_Dot3(dir,dir),forward490(p));
            sub_02982a0((Process*)camera,&horizontal,false,4);
        }
    }
}

// @func 0x004c4740
void Unk_PushCtrl::vf_40()
{
    sub_07f4e80(0,true);
    CreateAction(1);
    overlay490(m_pOwner,0x6b6ead85);
    PushObject* obj = vf_80(); // StopPush asserts non-null
    bool weighted = (at<U8>(obj,0x4a1)&2)!=0;
    void* mem;
    void* update;
    void* move;
    void* finish;
    if (weighted) {
        mem = operator new(0x48);
        update = operator new(0x90);
        initPushUpdate(update,0x122ee19c,NULL,2,0.2f,0.2f);
        move = new Unk_14b9008;
        finish = new Unk_14b8cd8(0x122ee19c);
    } else {
        auto frame = obj->sub_02db0f0(m_pOwner->m_boundFrame.GetLocatorWs().m_pos);
        Locator sample;
        sample.m_pos = _mm_setzero_ps();
        sample.m_rot = _mm_setr_ps(0,0,0,1);
        auto* anim = sub_09f99e0(sub_07dcc00(m_pOwner),0x63c395f7);
        U32 skel = slot<U32>(m_pOwner,0x2c0);
        Locator ref = frame.GetLocatorWs();
        sub_09dc800(skel,anim,&ref,0xeb87513f,&sample,false,1);
        Vec start = rotate490(_mm_setr_ps(0,2,0,2),sample.m_rot.m)+sample.m_pos.m;
        Vec end = rotate490(_mm_setr_ps(0,-2,0,-2),sample.m_rot.m)+sample.m_pos.m;
        BoundFrame aligned(frame);
        alignas(16) U8 hit[0x60] = {};
        at<float>(hit,0x28) = -1;
        sub_0923d00("",0,"");
        U64 filter[5] = {0x10001a};
        Vec step = end.m-start.m;
        if (_SimpleProbe(&start,&step,hit,filter,0,false,0,0)>0) {
            Vec pos = at<Vec>(hit,0x10);
            auto diff = sample.m_pos.m-pos.m;
            if (UnkV_SafeSqrt(UnkV_Dot3(diff,diff))[0]<1) {
                Locator from;
                from.m_pos = pos;
                from.m_rot = sample.m_rot;
                Locator dest;
                if (sub_09dce40(slot<U32>(m_pOwner,0x2c0),anim,&from,&dest,false,1))
                    aligned.SetLocatorWs(dest);
            }
        }
        mem = operator new(0x48);
        update = operator new(0x90);
        initPushUpdate(update,0xebd19ead,&aligned,2,0.5f,0.5f);
        move = operator new(0x10);
        *(void***)move = vt_014b9088+2;
        at<bool>(move,8) = false;
        finish = operator new(0x20);
        sub_0497ae0(finish,0xebd19ead,0.5f);
    }
    auto* action = new(mem) Unk_14b9260(move);
    action->m_pFinishCondition = finish;
    action->m_pUpdate = update;
    action->ValidatePointers();
    sub_07f4cd0(0,action);
    notify490(0x77b9dc4e,m_pOwner,NULL);
}

namespace {
inline __m128 axis490(PushObject* obj)
{
    auto* def = (U8*)obj->sub_02da720();
    return _mm_loadu_ps(at<float*>(def,0x80));
}
inline __m128 unit490(__m128 v)
{
    return UnkV_NormalizeOr(v,UnkV_Dot3(v,v),_mm_setzero_ps());
}
}

// @func 0x004c6400
void Unk_PushCtrl::vf_78(void* helper,bool moving)
{
    auto* obj = sub_02da010(resolve(object));
    if (obj && obj->vf_550() && !at<bool>(this,0x658)) {
        at<Vec>(m_pOwner,0x1ec0) = _mm_setr_ps(0,-1.6f,0,-1.6f);
        at<bool>(this,0x658) = true;
    }
    auto* action = sub_04c4490(this);
    if (!action)
        return;
    float now = at<I32>(part(m_pOwner,0xb0),0x10)/300.f;
    if (auto* current = vf_80()) {
        int type = current->sub_02de4b0();
        if (type!=-1) {
            BoundFrame frame;
            if (sub_09ce530(sub_09fad80(sub_07dcc00(m_pOwner)),&frame)) {
                if (type==0)
                    sub_0538d80(this,current,&frame);
                else if (type==1)
                    sub_05390e0(this,current);
            }
        }
        if ((at<U8>(current,0x4a2)&1) && at<U32>(current,0x6fc)-3u<=1) {
            auto pos = current->m_boundFrame.GetLocatorWs().m_pos.m;
            Vec dir = unit490(at<Vec>(current,0x770).m-pos);
            sub_0538460(action,dir,1,0,now);
            return;
        }
    }
    if (moving) {
        if (!obj)
            return;
        U32 id = obj->sub_02de360();
        if (id!=at<U32>(this,0x510)) {
            at<U32>(this,0x510) = id;
            overlay490(m_pOwner,id);
        }
        if (!(at<float>(this,0x588)>obj->sub_02de340())) {
            Vec dir = slot<Vec>(helper,8);
            float turn = sub_04777c0(helper);
            auto axis = axis490(obj);
            if (UnkV_Dot3(axis,axis)[0]>0.01f) {
                axis = axis490(obj);
                auto frame = obj->sub_02db0f0(m_pOwner->m_boundFrame.GetLocatorWs().m_pos);
                axis = unit490(rotate490(axis,frame.GetLocatorWs().m_rot.m));
                dir = axis*UnkV_Dot3(axis,dir.m);
            }
            if (at<U32>(obj,0x4a0)&0x200000)
                turn = 0;
            sub_0538460(action,dir,sub_0477620(helper),turn,now);
            return;
        }
    }
    sub_0538460(action,_mm_setzero_ps(),0,0,now);
}

#include "unk/startup.h"

namespace {
inline float length490(__m128 v) { return UnkV_SafeSqrt(UnkV_Dot3(v,v))[0]; }
inline float localZ(Character* p,__m128 v)
{
    auto q = p->m_boundFrame.GetLocatorWs().m_rot.m;
    q[3] = -q[3];
    return rotate490(v,q)[2];
}
inline bool blocked490(Ctrl* c,__m128 step,float turn)
{
    if (!g_15f5110[0x257] || !at<U8>(c,0x290))
        return false;
    if (length490(step)>0.01f) {
        auto dir = unit490(step);
        for (int i=0;i<8;++i) {
            if (!at<U8>(c,0x291+i))
                continue;
            auto normal = unit490(at<Vec>(c,0x380+i*16).m-at<Vec>(c,0x370).m);
            if (UnkV_Dot3(normal,dir)[0]>0)
                return true;
        }
    } else if (__builtin_fabsf(turn)>0.01f) {
        for (int i=0;i<8;++i)
            if (at<U8>(c,0x291+i))
                return true;
    }
    return false;
}
}

// @func 0x004c53c0
bool Unk_PushCtrl::vf_50(const Vec* stick,const Vec* rotation)
{
    auto* process = resolve(object);
    if (!process)
        return false;
    auto* obj = sub_02da010(process);
    auto* p = m_pOwner;
    if (obj && p) {
        auto& flags = at<U32>(obj,0x4a0);
        flags = (flags&~16u) | (U32(slot<bool>(p,0x3d0))<<4);
    }
    Vec front = forward490(p);
    auto input = stick->m;
    float dt = at<float>(sub_0a74fc0(),0x18);
    Vec step = input*_mm_set1_ps(dt);
    float turn = sub_0477520(*rotation,p);
    auto& flags = at<U32>(obj,0x4a0);
    if (flags&0x200000)
        turn = 0;
    auto axis = axis490(obj);
    if (UnkV_Dot3(axis,axis)[0]>0.01f) {
        axis = axis490(obj);
        auto frame = obj->sub_02db0f0(p->m_boundFrame.GetLocatorWs().m_pos);
        axis = unit490(rotate490(axis,frame.GetLocatorWs().m_rot.m));
        step = axis*UnkV_Dot3(axis,step.m);
    }
    if (((flags&0x80000) && localZ(p,step.m)>0) || ((flags&0x100000) && localZ(p,step.m)<0)
        || (flags&0x10000) || obj->vf_3f0())
        return false;
    // The original also computes an unused half-angle sine/cosine pair here.
    p->m_boundFrame.GetLocatorWs();
    auto sq = step.m*step.m;
    float length = UnkV_SafeSqrt(UnkV_Splat0(sq)+UnkV_Splat2(sq))[0];
    float amount = __builtin_fabsf(turn);
    float& grace = at<float>(this,0x580);
    float& stalled = at<float>(this,0x588);
    if (amount>0.005f) {
        if (!(length490(obj->sub_02e4130().m)>0.01f)) {
            at<float>(this,0x584) = turn;
            grace = 0.3f;
        }
    } else if (length>0.01f)
        grace = -1;
    else
        grace -= dt;
    if (!(length>0.01f || amount>0.005f) && grace<=0) {
        at<bool>(this,0x150) = at<bool>(this,0x290) = false;
        obj->sub_02dd900();
        stalled = 0;
        return false;
    }
    auto direction = unit490(step.m);
    float along = UnkV_Dot3(direction,front.m)[0];
    auto& previous = at<Vec>(this,0x590);
    float& oldTurn = at<float>(this,0x5a0);
    if (length490(previous.m)>0.1f) {
        if (UnkV_Dot3(direction,previous.m)[0]<0.707f)
            stalled = 0;
    } else if (__builtin_fabsf(oldTurn)>0.005f && turn*oldTurn<0)
        stalled = 0;
    Vec linear = obj->sub_02e4130();
    Vec angular = obj->sub_02e41d0();
    if (length490(linear.m)<0.1f && !(length490(angular.m)>0.005f))
        stalled += dt;
    auto* current = sub_02da010(process);
    if (length>0.01f)
        sub_0517520(this,m_pOwner,current,step);
    else
        sub_0517630(this,m_pOwner,current,turn);
    if (g_15f5110[0x258] && along<0.5f && at<U8>(this,0x151)) {
        obj->sub_02e3800();
        return false;
    }
    if (blocked490(this,step.m,turn) || stalled>obj->sub_02de340())
        return false;
    previous = direction;
    oldTurn = turn;
    U32 id;
    float phase;
    bool coast = sub_04c51c0(this,&step,turn);
    sub_04c5140(this,&id,&phase,coast,grace,0.3f);
    if (coast) {
        turn = at<float>(this,0x584);
        if (g_15f5110[0x259])
            obj->m_boundFrame.GetLocatorWs();
    }
    if (at<U32>(g_156a488,0x2f38+4*at<U32>(m_pOwner,0x27d4)))
        turn = -turn;
    sub_02e25a0(obj,id,&front,&step,phase,turn,dt);
    sub_02dde40(obj);
    return true;
}
