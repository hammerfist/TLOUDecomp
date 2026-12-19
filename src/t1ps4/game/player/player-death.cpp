// TU 504, 0x4d7cd0..0x4db5cc, 66 functions.
// t1ps4/src/game/player/player-death.cpp [V] assertions in UpdatePostAnim.
#include "unk/static-init.h"
#include "unk/player-death.h"
#include "unk/ndlib-io.h"
#include "unk/game-interactable.h"
#include "unk/state-script.h"

namespace {
using Vec = Unk_Vec4;
template<class T> T& at(void* p, size_t offset)
{
    return *(T*)((U8*)p + offset);
}
inline void* part(void* p, size_t offset) { return at<void*>(p,offset); }
template<class R, class... A> R slot(void* p, size_t offset, A... args)
{
    return ((R(*)(void*, A...))(*(void***)p)[offset/8])(p, args...);
}
inline void reset504(Character* p)
{
    slot<void>(part(p,0x3e8),0x30);
    if (slot<void*>(p,0x9d8))
        slot<void>(slot<void*>(p,0x9d8),0x30);
    if (g_15dee08[0x32])
        sub_0436630(p,NULL);
}
}

struct Unk_Death : Unk_PlayerStateBase {
    // [V 0x4d8029] the three clears come before the derived vptr store of 0x4d8000: a constructor.
    Unk_Death() : field_18(0), field_20(0), field_28(0) {}
    ~Unk_Death() override;
    void Enter() override;
    void Exit() override;
    void Update() override;
    U32 field_18, pad_1c;
    U64 field_20;
    U32 field_28, pad_2c;
    U64 field_30;
};
struct Unk_DeadInWater : Unk_Death {
    alignas(16) Vec field_40, field_50;
    Locator initial;
    Vec velocity;
    Unk_WaterDetector water;
    ~Unk_DeadInWater() override;
    void Enter() override;
    void Update() override;
};
static_assert(sizeof(Unk_Death)==0x38,"death size");
static_assert(sizeof(Unk_DeadInWater)==0x120,"water state size");

// @func 0x004d7f40
Unk_ProcessStateObj* sub_04d7f40(const Unk_StateRecord* record, void*)
{
    auto* p = new Unk_Death;
    p->m_pRecord = record;
    return p;
}

// @func 0x004d7f90
bool sub_04d7f90(Character* p)
{
    reset504(p);
    return sub_0a802a0(p,&g_15eab78);
}

// @func 0x004d8000
Unk_ProcessStateObj* sub_04d8000(const Unk_StateRecord* record, void*)
{
    auto* p = new Unk_DeadInWater;
    p->field_50 = _mm_setzero_ps();
    p->water.sub_0948730();
    p->m_pRecord = record;
    return p;
}

// @func 0x004d8380
Unk_DeathCtrl* sub_04d8380()
{
    auto* p = new Unk_DeathCtrl;
    p->anim = 0;
    __builtin_memset(p->flags,0,sizeof(p->flags));
    __builtin_memset(p->data,0,0x1c);
    __builtin_memset(p->data+0x20,0,6);
    __builtin_memset(p->data+0x28,0,6);
    at<U64>(p,0x170) = 0;
    p->data[0x38] &= 0xc0;
    return p;
}

// @func 0x004d8430 sym=_ZN9Unk_DeathD1Ev
// @func 0x004d8440 sym=_ZN9Unk_DeathD0Ev
Unk_Death::~Unk_Death() {}

// @func 0x004d90d0 sym=_ZN15Unk_DeadInWaterD1Ev
// @func 0x004d90e0 sym=_ZN15Unk_DeadInWaterD0Ev
Unk_DeadInWater::~Unk_DeadInWater() {}

// @func 0x004d9100
void Unk_DeadInWater::Enter()
{
    Unk_Death::Enter();
    initial = ((Character*)m_pOwner)->m_boundFrame.GetLocatorWs();
    velocity = at<Vec>(m_pOwner,0x1e90);
    field_40 = field_50 = _mm_setzero_ps();
}

// @func 0x004d93a0 sym=_ZN13Unk_DeathCtrlD1Ev
// @func 0x004d93c0 sym=_ZN13Unk_DeathCtrlD0Ev
Unk_DeathCtrl::~Unk_DeathCtrl() {}

// @func 0x004d93f0
void Unk_DeathCtrl::vf_10(Character* owner, PlayerMoveSequencer* sequencer)
{
    MoveActionController::vf_10(owner,sequencer);
    anim = 0x80d3cabd;
    duration = 0.5f;
    time = 0;
    __builtin_memset(flags,0,6);
    __builtin_memset(data,0,sizeof(data));
    active = false;
    enabled = true;
}

// @func 0x004d9450
void Unk_DeathCtrl::vf_18(intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    MoveActionController::vf_18(delta,lo,hi);
}

// @func 0x004d9460
void Unk_DeathCtrl::vf_30()
{
    sub_04da390(this,0x8c8b683f,0.2f);
    enabled = true;
    flags[5] = true;
    duration = 1;
    time = 0.3f;
    if (at<U8>(m_pOwner,0x13a7))
        flags[3] = true;
    slot<void>(part(m_pOwner,0x3e8),0x50,0);
}

// @func 0x004d94d0
void Unk_DeathCtrl::vf_38() {} // single ret

// @func 0x004d94e0
void Unk_DeathCtrl::vf_40(const char* name)
{
    void* control = sub_07dcc00(m_pOwner);
    auto* track = sub_09f99e0(control,StringToStringId(name,true));
    float value = (track ? sub_09dc500(track) : 0) - 0.1f;
    sub_04da390(this,0xee624206,0.2f);
    enabled = true;
    active = true;
    duration = value;
    time = value;
}

// @func 0x004d9580
void Unk_DeathCtrl::vf_48()
{
    active = enabled = true;
    if (at<U8>(m_pOwner,0x13a7))
        flags[3] = true;
}

// @func 0x004d95b0
void Unk_DeathCtrl::vf_50(bool value) { active = value; }

// @func 0x004d95c0
bool Unk_DeathCtrl::vf_58()
{
    if (sub_05ed970(m_pOwner) || sub_05ed9f0(m_pOwner)) {
        if (void* action = slot<void*>(m_pOwner,0x7f8))
            return !sub_05d51c0(action);
    }
    return enabled;
}

// @func 0x004d9a00
void Unk_DeathCtrl::vf_70(U32 id) { anim = id; }

// @func 0x004d9be0
void Unk_DeathCtrl::vf_80(bool value, float seconds)
{
    active = enabled = value;
    duration = seconds >= 0 ? seconds : 0.5f;
    flags[2] = true;
}

// @func 0x004d9c20
void Unk_DeathCtrl::vf_88()
{
    sub_04da390(this,0x76e465f6,0.2f);
    active = enabled = false;
}

// @func 0x004d9d30
void Unk_DeathCtrl::vf_98() { flags[6] = true; }

// @func 0x004d9f50
bool Unk_DeathCtrl::vf_a8()
{
    auto* action = sub_07f4f20(0,false);
    return action && at<U32>(action,0x1c) == 0 && (at<U32>(action,0x18) | 1) != 3;
}

// @func 0x004d9f90
bool Unk_DeathCtrl::vf_b0() { return flags[2]; }
// @func 0x004d9fa0
bool Unk_DeathCtrl::vf_b8() { return flags[4]; }
// @func 0x004d9fb0
bool Unk_DeathCtrl::vf_c0() { return flags[5]; }
// @func 0x004d9fc0
bool Unk_DeathCtrl::vf_c8() { return flags[6]; }
// @func 0x004d9fd0
bool Unk_DeathCtrl::vf_d0() { return flags[3]; }
// @func 0x004d9fe0
bool Unk_DeathCtrl::vf_d8() { return active; }

// @func 0x004d9ff0
float Unk_DeathCtrl::vf_e0() { return slot<void*>(m_pOwner,0x7f8) ? 30.0f : duration; }
// @func 0x004da030
float Unk_DeathCtrl::vf_e8() { return time; }
// @func 0x004da040
bool Unk_DeathCtrl::vf_f0() { return data[0x38] & 16; }
// @func 0x004da050
void Unk_DeathCtrl::vf_f8(bool allow) { flags[0] = !allow; }
// @func 0x004da060
void Unk_DeathCtrl::vf_100(bool allow) { flags[1] = !allow; }
// @func 0x004da070
bool Unk_DeathCtrl::vf_108() { return g_15f5110[0x172] || (!g_15f5110[0x171] && !flags[0]); }
// @func 0x004da0a0
bool Unk_DeathCtrl::vf_110() { return !flags[1]; }
// @func 0x004da0b0
void Unk_DeathCtrl::vf_118() { sub_04da390(this,0x8c8b683f,0.2f); }
// @func 0x004da0d0
void* Unk_DeathCtrl::vf_120() { return data + 0x10; }

// @func 0x004da300
void Unk_DeathCtrl::vf_130(U32 value)
{
    at<U32>(this,0x160) = value;
    at<U32>(this,0x168) = value;
    if (g_15dee08[0x32]) {
        if (auto* tracker = sub_03f42e0(g_15d5d40,m_pOwner)) {
            U32 id = slot<U32>(tracker,0);
            at<U32>(this,0x174) = id;
            at<U32>(this,0x170) = id;
        }
        sub_042e480(m_pOwner,value,0);
    }
}

// @func 0x004da370
void Unk_DeathCtrl::vf_138(U32 a, U32 b, bool flag)
{
    at<U32>(this,0x174) = a;
    at<U32>(this,0x168) = b;
    data[0x38] = (flag << 5) | (data[0x38] & 0xdf);
}

static Unk_StaticWord g_15eab68(0);
static Unk_StaticWord g_15eab6c(300);
Unk_StateRecord g_15eab78, g_15eab98;
// @func 0x004db540 sym=_GLOBAL__sub_I_player_death.cpp
static struct Init504 {
    Init504()
    {
        sub_001b9a0(&g_15eab78,"Player","Death",sub_04d7f40,StringToStringId("Death",true),0);
        sub_001b9a0(&g_15eab98,"Player","DeadInWater",sub_04d8000,StringToStringId("DeadInWater",true),0);
    }
} s_init504;

// @func 0x004d8060
bool sub_04d8060(Character* p)
{
    reset504(p);
    Unk_ScriptPointer cache = {NULL,-1,0xc33dfd56,NULL};
    sub_002e8f0(&cache);
    void* color = Unk_ScriptPointerGet(&cache);
    if (color && g_15198f8.sub_00727f0()!=5)
        sub_0a4d160(at<I32>(p,0x27d4),(U8)(int)(128*at<float>(color,0xf4)),
                    (U8)(int)(128*at<float>(color,0xf8)),(U8)(int)(128*at<float>(color,0xfc)),2);
    return sub_0a802a0(p,&g_15eab98);
}

// @func 0x004d82e0
const U32* sub_04d82e0(NetCharacter* p, Unk_NetAttack* attack, BoundFrame* out)
{
    alignas(16) U8 info[0x30];
    sub_053d9b0(info,p,attack,true);
    *out = p->m_boundFrame;
    // GetPlayerDeathReactionFromAttack asserts full-body anim type at +0xa.
    return sub_053f170(info,attack,0x6350183c);
}

// @func 0x004d9c50
void Unk_DeathCtrl::vf_90()
{
    BoundFrame target;
    sub_04d82e0((NetCharacter*)m_pOwner,NULL,&target);
    sub_04db410(this,0xd6a7fbdd,&target,0.2f);
    active = false;
    enabled = true;
}

namespace {
inline void start504(Unk_DeathCtrl* c,U32 anim,const BoundFrame* target,float blend,bool replace)
{
    if (replace)
        c->sub_07f4e80(0,true);
    c->CreateAction(0);
    void* mem = operator new(sizeof(Unk_14b9260));
    auto* update = new Unk_14b8d98(anim,target,blend,blend,0,false,false);
    auto* action = new(mem) Unk_14b9260(NULL);
    action->m_pUpdate = update;
    action->ValidatePointers();
    if (replace)
        action->m_pMove = new void**(vt_014bb8b8+2);
    else
        action->m_pMove = new Unk_14b9008;
    void* finish = operator new(0x20);
    sub_0497ae0(finish,anim,0.9f);
    action->m_pFinishCondition = finish;
    c->sub_07f4cd0(0,action);
    sub_04da4b0(c,anim);
    c->flags[4] = false;
}
}

// @func 0x004da390
void sub_04da390(Unk_DeathCtrl* c,U32 anim,float blend)
{
    start504(c,anim,NULL,blend,false);
}

// @func 0x004db410
void sub_04db410(Unk_DeathCtrl* c,U32 anim,const BoundFrame* target,float blend)
{
    start504(c,anim,target,blend,true);
}

// @func 0x004da4b0
void sub_04da4b0(Unk_DeathCtrl* c,U32 anim)
{
    float limit = sub_0bc8b20(0);
    auto* p = c->m_pOwner;
    if (sub_049e590(p) && 0>=limit) {
        float duration = sub_09dc500(sub_09f99e0(sub_07dcc00(p),anim));
        float value = !(duration<=3) ? 3 : duration>1 ? duration : 1;
        Unk_BoxedValue ret,args[4] = {};
        args[0].m_type = args[1].m_type = 6;
        at<float>(args,0) = at<float>(args+1,0) = value;
        sub_0a71ca0(&ret,NULL,0,0xfe72b710,at<Unk_ProcessHandleRec*>(p,0x1228),
                    at<U32>(p,0x1230),args,args+1,args+2,args+3);
    }
}

// @func 0x004da5d0
bool sub_04da5d0(Unk_DeathCtrl* c,Unk_NetAttack* attack)
{
    if (!attack || at<int>(attack,0xa4)!=1)
        return false;
    auto* p = c->m_pOwner;
    if (!g_15dee08[0x32]) {
        c->flags[4] = c->enabled = c->active = false;
        at<U8>(c,0x178) |= 0x10;
        if (slot<Process*>(p,0x7f8) && (sub_05d4110(slot<Process*>(p,0x7f8))[0x18]&0x40))
            return true;
        slot<void>(part(p,0x1170),0xf8);
        return true;
    }
    void* action = slot<void*>(p,0x7f8);
    if (!action)
        return false;
    U32* id = &at<U32>(attack,0x880);
    if (!sub_05e3010(&at<U32>(action,0x3b0),id)) {
        sub_05d4220(id);
        return false;
    }
    at<U8>(sub_09fad80(sub_07dcc00(p)),0x4e8) = 0;
    return true;
}

// @func 0x004da0e0
void Unk_DeathCtrl::vf_128(void* a)
{
    at<U32>(this,0x158) = at<U32>(a,0x10);
    at<U64>(this,0x150) = at<U64>(a,8);
    at<U32>(this,0x170) = at<U32>(this,0x174) = at<U32>(a,0x850);
    at<U32>(this,0x160) = at<U32>(this,0x168) = at<U32>(a,0xa0);
    at<U16>(this,0x164) = at<U16>(a,0x868);
    U8& bits = at<U8>(this,0x178);
    switch (at<U32>(a,0xa4)) {
    case 0:
        bits = (bits&~5) | (at<U8>(a,0x9b4)&1) | ((at<U8>(a,0x9b4)>>1)&4);
        break;
    case 1:
        bits = (bits&~16) | 8 | ((at<U8>(a,0x889)<<2)&16);
        break;
    case 2:
        bits |= 2;
        break;
    }
    if (!g_15dee08[0x32])
        return;
    auto* source = Unk_ProcessFromHandle(at<Unk_ProcessHandleRec*>(this,0x150),at<U32>(this,0x158));
    if (at<U32>(this,0x170) || (source && source!=m_pOwner &&
        Unk_TypeRecordIsA(part(source,0x38),&g_1645530))) {
        sub_042e350((Unk_NetAttack*)a,(Character*)m_pOwner);
        return;
    }
    if (auto* tracker = sub_03f42e0(g_15d5d40,m_pOwner))
        at<U32>(this,0x170) = slot<U32>(tracker,0);
    sub_042e480(m_pOwner,at<U32>(this,0x160),(bits>>1)&1);
}

// @func 0x004d9d40
void Unk_DeathCtrl::vf_a0()
{
    auto* p = (Character*)m_pOwner;
    auto* collision = &at<Unk_NdPlayerCollision>(p,0x1e30);
    auto* layer = sub_09fa100(sub_07dcc00(p),0x7339d08c);
    void* info = sub_04a0d90(p);
    if (info && at<U32>(info,4)) {
        float phase = sub_09fbd50(layer)->sub_09e2e50();
        if (phase>0.9f)
            active = true;
        if (phase>0.4f && sub_07f9950(collision)) {
            Vec up = sub_07f9960(collision);
            if (__builtin_fabsf(at<float>(&up,4))<0.7f || at<U8>(p,0x1f95))
                active = true;
        }
    }
    if (slot<bool>(part(p,0x1078),0x48)) {
        sub_07f4e80(0,true);
        CreateAction(0);
        auto* action = new Unk_14b9260(NULL);
        action->ValidatePointers();
        sub_07f4cd0(0,action);
    } else if (!sub_07f4f50(0,false) && flags[4]) {
        at<float>(this,0x144) -= GetProcessDeltaTime()*10;
        SetVelocity(collision,at<Vec>(this,0x140));
        MoveAtCurrentVelocity(collision);
    }
}

// @func 0x004d8950
void Unk_Death::Exit()
{
    if (auto* p = Unk_ProcessFromHandle((Unk_ProcessHandleRec*)field_20,(U32)field_28)) {
        // The slot is loaded before its argument object is built (a class object passed by value
        // through a hidden reference).  Only its first 4 bytes are written; the rest is UNRESOLVED.
        // File-local: the 8-byte argument object of slot +0x1c8.
        struct Arg { U32 m_00; U32 m_04; /* UNRESOLVED: not written here */ };
        auto fn=reinterpret_cast<void(*)(void*,Arg*,int)>((*reinterpret_cast<void***>(p))[0x1c8/8]);
        Arg empty;
        empty.m_00 = 0;
        fn(p,&empty,2);
    }
    RECON_ASSERTF((m_pOwner->m_flags&4) || sub_0a7f1e0(m_pOwner,0xa6a64bf5),
                  "(Self().IsProcessDead() || Self().IsNextState(StringId(0xa6a64bf5U)))",
                  "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/player-death.cpp","Exit",0x25e,
                  "Player exiting death state to %s",sub_0a7f2a0(m_pOwner));
}

// @func 0x004d9160
void Unk_DeadInWater::Update()
{
    Unk_Death::Update();
    Vec position = ((Character*)m_pOwner)->m_boundFrame.GetLocatorWs().m_pos;
    water.sub_09487c0(0.2f);
    water.Update(_mm_add_ps(position.m,_mm_setr_ps(-0.f,-0.5f,-0.f,-0.5f)),5);
    auto* collision = &at<Unk_NdPlayerCollision>(m_pOwner,0x1e30);
    SetVelocity(collision,field_40);
    MoveAtCurrentVelocity(collision);
}

// @func 0x004d8ec0
void sub_04d8ec0(Unk_Death* s)
{
    Process* p = s->m_pOwner;
    if (slot<void*>(p,0x7f8) || !g_15dee08[0x32])
        return;
    auto* tracker = sub_03f42e0(g_15d5d40,p);
    void* rec = tracker ? sub_0388f40(tracker) : NULL;
    Process* other = rec ? Unk_ProcessFromHandle(at<Unk_ProcessHandleRec*>(rec,8),at<U32>(rec,0x10)) : NULL;
    U64 zero = 0;
    if (other) {
        alignas(16) U8 params[0x70] = {};
        at<float>(params,0x10) = at<float>(params,0x14) = -1;
        at<void*>(params,0x40) = p->m_pHandle;
        at<U32>(params,0x48) = p->field_8c;
        at<void*>(params,0x58) = other->m_pHandle;
        at<U32>(params,0x60) = other->field_8c;
        void* camera = g_1588930;
        sub_028c780(at<U32>(p,0x27d4),&camera,0,&zero,params);
        auto* config = (const Unk_CameraConfig*)g_1588930;
        sub_028c7d0(at<I32>(p,0x27d4),&config);
    } else {
        void* camera = g_158ac60;
        sub_028c780(at<U32>(p,0x27d4),&camera,0,&zero,NULL);
    }
}

// @func 0x004d8190
float sub_04d8190(Character* p,const Vec* direction)
{
    __m128 q = p->m_boundFrame.GetLocatorWs().m_rot.m;
    float x=q[0], y=q[1], z=q[2], w=q[3];
    float yz = y*z-w*x;
    __m128 f = _mm_setr_ps(x*z+w*y,yz,-(x*x+y*y),yz);
    __m128 forward = _mm_add_ps(_mm_add_ps(f,f),_mm_setr_ps(0,0,1,0));
    q = p->m_boundFrame.GetLocatorWs().m_rot.m;
    x=q[0]; y=q[1]; z=q[2]; w=q[3];
    float xy = x*y+w*z;
    __m128 r = _mm_setr_ps(-(y*y+z*z),xy,x*z-w*y,xy);
    __m128 right = _mm_add_ps(_mm_add_ps(r,r),_mm_set_ss(1));
    return __builtin_atan2f(UnkV_Dot3(direction->m,right)[0],
                            UnkV_Dot3(direction->m,forward)[0])*57.29578f;
}

namespace {
inline __m128 transform504(__m128 v,__m128 q,__m128 pos)
{
    auto perm = [](__m128 a){ return _mm_permute_ps(a,9); };
    __m128 cross = perm(v)*q-v*perm(q);
    __m128 correction = UnkV_Splat3(q)*perm(cross)+perm(perm(perm(cross))*q-perm(q*cross));
    return correction+correction+v+pos;
}
}

// @func 0x004d7cd0
float sub_04d7cd0(Character* p,U32 joint,const Locator* frame)
{
    if (!sub_07c0240(p))
        return 0;
    void* pose = slot<void*>(part(part(part(p,0x210),0x78),0),0x28);
    if (!pose || !at<U8>(pose,0x26d))
        return 0;
    auto* parents = (Unk_AnimDataSub28*)((U8*)sub_07dea90(p)+0x28);
    int index = sub_09c78a0(sub_07dea90(p),joint);
    if (index<0)
        return 0;
    int mapped = sub_08d5d60(pose,index);
    if (mapped<0)
        return 0;
    Vec point = sub_08d4d60(pose,mapped);
    __m128 v = at<Vec>(part(pose,0x138),index*0x30+0x20).m;
    for (int i=sub_09f6e20(parents,index); i!=-1; i=sub_09f6e20(parents,i)) {
        auto* parent = (Vec*)part(pose,0x138)+3*i;
        v = transform504(v,parent[1].m,parent[2].m);
    }
    __m128 diff = transform504(v,frame->m_rot.m,frame->m_pos.m)-point.m;
    return UnkV_SafeSqrt(UnkV_Dot3(diff,diff))[0];
}

// @func 0x004d9620
void Unk_DeathCtrl::vf_60(Unk_NetAttack* attack)
{
    auto* p = (Character*)m_pOwner;
    if (sub_05ed970(p) || sub_04da5d0(this,attack))
        return;
    BoundFrame target;
    if (auto* reaction = sub_04d82e0((NetCharacter*)p,attack,&target)) {
        sub_04da6f0(this,reaction,&target,0);
        duration = 5;
    } else if (sub_046eef0(p)==0x20)
        vf_68();
    else
        vf_78();
    if (g_15dee08[0x32] && sub_03f42e0(g_15d5d40,p)) {
        sub_046e430(p,attack);
        sub_046e630(p,attack);
    }
    if (!g_15dee08[0x32] && !sub_05e9840()) {
        sub_05b5a10(p,p,0);
        if (void* receiver = slot<void*>(p,0x818)) {
            sub_05c1e90(receiver,0x17194678,1,p,true);
            sub_05c1e90(receiver,0xfeb20a6f,1,p,true);
        }
    }
}

namespace {
inline void reaction504(Unk_DeathCtrl* c,U32 anim,const BoundFrame* frame,float blend,bool mode,bool move)
{
    bool simple = sub_05e9840();
    void* mem = operator new(simple ? 0xa0 : 0x170);
    auto* update = new(mem) Unk_14b8d98(anim,frame,blend,blend,0,false,false);
    if (!simple) {
        at<void**>(mem,0) = vt_014bb870+2;
        at<bool>(mem,0x92) = false;
        at<I32>(mem,0x94) = -1;
        at<bool>(mem,0x98) = mode;
        sub_0935bc0((Unk_CastJob*)((U8*)mem+0xa0));
    }
    auto* action = new Unk_14b9260(NULL);
    action->m_pUpdate = update;
    action->ValidatePointers();
    if (move)
        action->m_pMove = new Unk_14b9008;
    else
        action->m_pMove = new void**(vt_014bb8b8+2);
    void* finish = operator new(0x20);
    sub_0497ae0(finish,anim,0.9f);
    action->m_pFinishCondition = finish;
    c->sub_07f4cd0(0,action);
}
}

// @func 0x004d9810
void Unk_DeathCtrl::vf_68()
{
    U32 id = slot<U32>(part(m_pOwner,0x1138),0x2f0);
    CreateAction(0);
    auto track = sub_0588dc0((Character*)m_pOwner,id,NULL,NULL);
    auto& current = at<U32>(sub_09f9630(sub_07dcc00(m_pOwner)),0xa4);
    current = at<U32>(&track,0xc);
    reaction504(this,id,NULL,0.2f,true,true);
    sub_04da4b0(this,current);
    flags[4] = active = enabled = false;
}

// @func 0x004d9a10
void Unk_DeathCtrl::vf_78()
{
    sub_07f4e80(0,true);
    U32 current = sub_09cd890(sub_09fa100(sub_07dcc00(m_pOwner),0x7339d08c));
    bool keep = current==anim;
    CreateAction(0);
    void* mem = operator new(sizeof(Unk_14b9260));
    auto* update = keep ? NULL : new Unk_14b8d98(anim,NULL,1,1,0,false,false);
    auto* action = new(mem) Unk_14b9260(new Unk_14b9008);
    action->m_pUpdate = update;
    action->ValidatePointers();
    sub_07f4cd0(0,action);
    sub_04da4b0(this,anim);
    at<Vec>(this,0x140) = at<Vec>(m_pOwner,0x1e90);
    flags[4] = true;
    enabled = true;
    active = false;
    if (at<U8>(m_pOwner,0x13a7))
        flags[3] = true;
}

// @func 0x004da6f0
void sub_04da6f0(Unk_DeathCtrl* c,const U32* reaction,const BoundFrame* frame,float blend)
{
    c->sub_07f4e80(0,true);
    auto& current = at<U32>(sub_09f9630(sub_07dcc00(c->m_pOwner)),0xa4);
    current = *reaction;
    c->CreateAction(0);
    reaction504(c,0x9250a563,frame,blend,false,((const U8*)reaction)[0x27]);
    c->enabled = ((const U8*)reaction)[0x26];
    c->active = false;
    sub_04da4b0(c,current);
}

// @func 0x004da8f0
void sub_04da8f0(void* update,Character* p)
{
    if (g_15dee08[0x32] || at<U8>(update,0x92))
        return;
    auto* info = sub_09f9630(sub_07dcc00(p));
    if (auto* track = sub_09f99e0(sub_07dcc00(p),at<U32>(info,0xa4))) {
        bool flag = false;
        Locator frame = at<BoundFrame>(update,0x30).GetLocatorWs();
        Vec up = _mm_setr_ps(0,1,0,0);
        at<int>(update,0x94) = sub_05b4a60(track,p,nullptr,0,&frame,&up,at<float>(update,0x10),
                                          5,(Unk_CastJob*)((U8*)update+0xa0),&flag,0);
    }
}

// @func 0x004dadc0
void sub_04dadc0(void*) {} // single ret

#include "unk/game-ai.h"
#include "unk/sfx-process.h"
#include "unk/startup.h"

namespace {
inline void managerEvent504(int type)
{
    Unk_NpcManagerAccessC access;
    sub_00d2960(access.m_pMgr,type,NULL);
}
inline NdMusicManager* music504() { return at<NdMusicManager*>(&g_1524a70,0x90); }
inline void play504(Character* p,U32 id)
{
    slot<void>((U8*)part(p,0x1080)+0x128,0xb0,id,1,0,0);
}
inline Unk_DeathCtrl* death504(Process* p) { return at<Unk_DeathCtrl*>(p,0x10e8); }
}

// @func 0x004d8460
void Unk_Death::Enter()
{
    at<U32>(this,0x18) = at<U32>(sub_0a74fc0(),0x10);
    at<U16>(this,0x30) = 0;
    at<U8>(this,0x32) = 0;
    auto* p = (Character*)m_pOwner;
    void* data = death504(p)->vf_120();
    auto* source = Unk_ProcessFromHandle(at<Unk_ProcessHandleRec*>(data,0),at<U32>(data,8));
    sub_04f5690(g_15eed78,0xae18ca6e,p,0,(U64)source,at<U32>(data,0x10));
    ++g_15eed2c;
    sub_07e27c0(p,false);
    slot<void>(part(p,0x1098),0xf8,0.2f);
    if (sub_07f9950(&at<Unk_NdPlayerCollision>(p,0x1e30)))
        slot<void>(part(p,0x3e8),0x50,0);
    auto* settings = sub_0022040();
    at<bool>(p,0x13a5) = settings[0x11] || death504(p)->vf_d0();
    at<bool>(p,0x13a6) = at<I32>(settings,4)>0;
    data = death504(p)->vf_120();
    if (g_15dee08[0x32]) {
        sub_03a5e30(g_15c1f80);
        sub_0435f50(p);
        if (!sub_03eb200(g_15d5d40))
            sub_0380b20(p);
    }
    if (death504(p)->vf_58() && death504(p)->vf_e8()==0)
        slot<void>(part(p,0x1078),0x30);
    slot<void>(part(p,0x1098),0x78);
    slot<void>(part(p,0x1088),0x390);
    sub_049dc80(p)->ClearAllActions(1);
    sub_0547dd0(p,false);
    sub_0548240(p,false);
    sub_0736440();
    Unk_BoxedValue ret,args[4] = {};
    if (!g_15eab70)
        sub_0a71ca0(&ret,NULL,0,0xaf808003,p->m_pHandle,p->field_8c,args,args+1,args+2,args+3);
    if (at<U32>(data,0x10))
        sub_04f4e00(g_15eed78,1,0x4ce2573c,at<U32>(data,0x10));
    args[0].m_type = 1;
    args[0].m_value = death504(p)->vf_f0();
    sub_0a71ca0(&ret,NULL,0,0x8bf1e45d,at<Unk_ProcessHandleRec*>(p,0x1228),
                at<U32>(p,0x1230),args,args+1,args+2,args+3);
    bool play = death504(p)->vf_110() && !death504(p)->vf_b8();
    bool alt = death504(p)->vf_c0();
    if (play)
        play504(p,alt ? 0x26de7906 : 0x3a1df288);
    U32 music = sub_0648fa0(7,NULL);
    if (music && !at<U8>(p,0x13a8)) {
        at<U8>(p,0x13a8) = 1;
        music504()->sub_072adc0(music);
    }
    managerEvent504(10);
    if (void* ctrl = part(p,0x1110))
        slot<void>(ctrl,0x30);
    if (death504(p)->vf_108())
        sub_04d8ec0(this);
    at<U16>(p,0x1018) = 0x800;
}

// @func 0x004d8a70
void Unk_Death::Update()
{
    auto* p = (Character*)m_pOwner;
    if (!g_15dee08[0x32])
        sub_007f330();
    if (death504(p)->vf_108())
        sub_04d8ec0(this);
    sub_0521540(at<I32>(p,0x27d4),0x1a841e79);
    auto& transitioned = at<bool>(this,0x32);
    if (!transitioned && death504(p)->vf_b8() && sub_07f9950(&at<Unk_NdPlayerCollision>(p,0x1e30))) {
        play504(p,0x26de7906);
        transitioned = true;
        death504(p)->vf_30();
        slot<void>(part(p,0x3e8),0x50,0);
    }
    if (!transitioned && death504(p)->vf_b8() && sub_07c07a0(p)) {
        transitioned = true;
        death504(p)->vf_38();
        slot<void>(part(p,0x3e8),0x50,0);
    }
    I32 ticks = at<U32>(sub_0a74fc0(),0x10) - (U32)field_18;
    if (!at<bool>(this,0x30) && ticks>=150) {
        at<bool>(this,0x30) = true;
        managerEvent504(11);
    }
    if (ticks>=450 && !at<bool>(this,0x31)) {
        at<bool>(this,0x31) = true;
        managerEvent504(12);
    }
    Unk_ScriptPointer cache = {NULL,-1,0xc33dfd56,NULL};
    sub_002e8f0(&cache);
    void* color = Unk_ScriptPointerGet(&cache);
    if (color && g_15198f8.sub_00727f0()!=5)
        sub_0a4d160(at<I32>(p,0x27d4),(U8)(int)(128*at<float>(color,0xf4)),
                    (U8)(int)(128*at<float>(color,0xf8)),(U8)(int)(128*at<float>(color,0xfc)),4);
    ticks = at<U32>(sub_0a74fc0(),0x10) - (U32)field_18;
    float elapsed = ticks/300.f;
    if (death504(p)->vf_58() && !slot<bool>(part(p,0x1078),0x50) && elapsed>=death504(p)->vf_e8())
        slot<void>(part(p,0x1078),0x30);
    music504()->sub_0727c90(1);
    if (elapsed>0)
        slot<void>(part(p,0x1088),0x388,-1.f);
    death504(p)->vf_a0();
    float timeout = death504(p)->vf_e0();
    if ((death504(p)->vf_d8() && ticks>int(timeout*300)) || ticks>9000)
        slot<void>(part(p,0x1078),0x58);
    sub_054ca70(this);
}

#include "unk/camera.h"

// @func 0x004da9e0
void sub_04da9e0(void* update,Character* p)
{
    if (g_15dee08[0x32])
        return;
    auto& started = at<bool>(update,0x92);
    auto& index = at<int>(update,0x94);
    if (started) {
        if (index<0) {
            void* camera = g_158ac60;
            U64 zero = 0;
            sub_028c780(at<U32>(p,0x27d4),&camera,0,&zero,NULL);
        }
        return;
    }
    auto* info = sub_09f9630(sub_07dcc00(p));
    auto* track = sub_09f99e0(sub_07dcc00(p),at<U32>(info,0xa4));
    auto* job = (Unk_CastJob*)((U8*)update+0xa0);
    if (track && sub_0935fa0(job)) {
        bool flag = false;
        Locator frame = at<BoundFrame>(update,0x30).GetLocatorWs();
        Vec up = _mm_setr_ps(0,1,0,0);
        index = sub_05b4a60(track,p,nullptr,0,&frame,&up,at<float>(update,0x10),5,job,&flag,0);
    }
    alignas(16) U8 params[0x70] = {};
    at<float>(params,0x10) = at<float>(params,0x14) = -1;
    at<float>(params,0x60) = 1;
    at<I32>(params,0x54) = index;
    at<U32>(params,0x58) = 0x5967864b;
    auto* layer = sub_09fad80(sub_07dcc00(p));
    auto* instance = sub_09fbd30(layer);
    Unk_CameraAnimSource src = {};
    src.m_pRec = p->m_pHandle;
    src.m_pid = p->field_8c;
    src.m_layerId = layer ? at<U32>(layer,0x20) : 0;
    src.m_instanceId = instance ? at<U32>((void*)instance,0x164) : 0;
    src.field_1c = 1;
    src.field_20 = true;
    src.field_28 = 2;
    src.field_2c = 0x5967864b;
    if (sub_0736ea0(&src,index).field_100) {
        {
            Unk_NpcManagerAccess access;
            sub_00c9870(access.m_pMgr,p);
        }
        void* camera = &g_158aeb0;
        U64 options = 2ull<<32;
        sub_028c780(at<U32>(p,0x27d4),&camera,0,&options,params);
        if (sub_074df10(sub_0748060(at<I32>(p,0x27d4)),0x19d7b399))
            sub_073d790(at<I32>(p,0x27d4),&src);
    }
    started = true;
}

// @func 0x004dadd0
void sub_04dadd0(void*,Character* p)
{
    __m128 delta = at<Vec>(p,0x1ea0).m;
    if (!IsRagdollPhysicalized(p) || slot<void*>(p,0x7f8)) {
        auto* collision = &at<Unk_NdPlayerCollision>(p,0x1e30);
        Vec step = at<Vec>(p,0x1ea0);
        SetVelocityFromDelta(collision,step);
        MoveAtCurrentVelocity(collision);
        return;
    }
    if (sub_07c0240(p))
        return;
    auto local = [p](__m128 offset) {
        const Locator* parent = p->m_boundFrame.GetParentSpace();
        __m128 pos = offset+p->m_boundFrame.GetLocatorWs().m_pos.m;
        __m128 inverse = parent->m_rot.m;
        inverse[3] = -inverse[3];
        return transform504(pos-parent->m_pos.m,inverse,_mm_setzero_ps());
    };
    __m128 start = local(_mm_setzero_ps());
    __m128 goal = local(delta);
    Vec query = goal, up = _mm_setr_ps(0,1,0,0);
    U64 handle = 0;
    float speed = 0;
    sub_07c0960(p,&query,&up,&handle,&speed);
    goal[1] = query.m[1];
    goal[3] = goal[2];
    __m128 diff = goal-start;
    __m128 d2 = UnkV_Dot3(diff,diff);
    __m128 len = UnkV_SafeSqrt(d2);
    __m128 limit = _mm_max_ps(UnkV_SafeSqrt(UnkV_Dot3(delta,delta)),
                              _mm_set1_ps(GetProcessDeltaTime()*speed));
    __m128 direction = _mm_and_ps(_mm_cmplt_ps(_mm_set1_ps(1.e-30f),d2),diff*UnkV_RsqrtNR(d2));
    __m128 result = start+direction*_mm_min_ps(len,limit);
    const Locator* parent = p->m_boundFrame.GetParentSpace();
    p->sub_07cde20(transform504(result,parent->m_rot.m,parent->m_pos.m));
}
