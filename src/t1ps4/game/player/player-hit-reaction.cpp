// TU 544, 0x53d9b0..0x541b90, 67 functions.
// t1ps4/src/game/player/player-hit-reaction.cpp [V 0x53e048].
// Player::ShotReaction from 0x541b40. Unnamed slots and record fields provisional.
#include "unk/static-init.h"
#include "unk/player-hit-reaction.h"
#include "unk/camera.h"
#include "unk/level.h"

namespace {
using Ctrl = Unk_HitCtrl;
using Vec = Unk_Vec4;
template<class T> T& at(void* p,size_t offset)
{
    return *(T*)((U8*)p+offset);
}
template<class R,class... A> R slot(void* p,size_t offset,A... args)
{
    return ((R(*)(void*,A...))(*(void***)p)[offset/8])(p,args...);
}
inline void* part(void* p,size_t offset) { return at<void*>(p,offset); }
inline I32 ticks(Process* p) { return at<I32>(part(p,0xb0),0x10); }
inline bool running(Unk_MoveAction* action) { return action && (action->m_state|1)!=3; }
inline void fade(Character* p,U32 id,float time)
{
    if (auto* layer = sub_09fa100(sub_07dcc00(p),id))
        sub_09f5120((AnimLayer*)layer, 0, time, 1);
}
}

struct Unk_ShotReaction : Unk_PlayerStateBase {
    ~Unk_ShotReaction() override;
    void Enter() override;
    void Update() override;
    Vec vf_50() override;
    bool vf_90() override;
};

// @func 0x0053de70
bool sub_053de70(void*,NetCharacter* p)
{
    return slot<bool>(p,0x668) || (sub_049c990(p) && slot<bool>(part(p,0x11c0),0x250));
}

// @func 0x0053e620
int sub_053e620(void*,Unk_NetAttack* a)
{
    switch (at<U32>(a,0xa4)) {
    case 0: return (at<U8>(a,0x9b4)&128) ? 1 : 2;
    case 1: return 2;
    case 2: {
        static const int values[] = {1,1,2,2,4};
        U32 index = at<U32>(a,0x8f4)-1;
        return index<5 ? values[index] : -1;
    }
    case 4: return 1;
    default: return -1;
    }
}

// @func 0x0053e680
bool sub_053e680(void* info,Unk_NetAttack* attack,NetCharacter* p)
{
    // Q14: Bind the fields by reference to read the special byte before the flag word.
    const U32& flags = at<U32>(info, 0x10);
    const U8& special = at<U8>(info, 0x26);
    if ((!special && (flags&0x200)) || (flags&0x800))
        return false;
    if (!(flags&0x38) && special)
        return !sub_05ed970(p);
    if (at<U32>(attack,0xa4)==2 && at<U32>(attack,0x8f4)==5 &&
        (slot<bool>(p,0x6c0) || slot<bool>(p,0x6c8)))
        return false;
    return slot<bool>(p,0x960);
}

// @func 0x0053e720
char* sub_053e720(void* info)
{
    sub_053e740(at<U16>(info,0x10));
    return g_15f7510;
}

// @func 0x0053f130
const char* sub_053f130(void* info) { return at<U8>(info,0x24) ? "Crouched" : "Not Crouched"; }
// @func 0x0053f150
const char* sub_053f150(void* info) { return at<U8>(info,0x25) ? "Full Body Allowed" : "Full Body Not Allowed"; }

// @func 0x0053f520
bool sub_053f520(void* info,void* entry)
{
    U32 mode = at<U32>(info,0x10);
    if (!(mode & at<U16>(entry,4)) && (mode==0x400 || !at<U8>(entry,0x24)))
        return false;
    if (!(at<U8>(info,0x14)&at<U8>(entry,6)) ||
        !(at<U16>(info,0x18)&at<U16>(entry,8)) ||
        !(at<U16>(info,0x1c)&at<U16>(entry,0xc)) ||
        !(at<U8>(info,0x20)&at<U8>(entry,0xe)) ||
        at<U8>(info,0x24)!=at<U8>(entry,0x25))
        return false;
    U8 type = at<U8>(entry,0xa);
    return at<U8>(info,0x25) || type==1 || type==2;
}

// @func 0x0053f5b0
Unk_14bda88* sub_053f5b0(const BoundFrame* frame)
{
    auto* mem = (U8*)operator new(0x70);
    *(void***)mem = vt_014bdb38+2;
    new(mem+0x10) BoundFrame(*frame);
    return sub_0539660((Unk_14bdb10*)mem,NULL);
}

// @func 0x0053f5f0
Ctrl* sub_053f5f0()
{
    auto* p = new Ctrl();
    p->stamp = 0;   // +0x128 and +0x12c by one 8-byte store [V 0x53f670]
    p->start = 0;
    p->last = 0;
    return p;
}

// @func 0x0053f690
Unk_ProcessStateObj* sub_053f690(const Unk_StateRecord* record,void*)
{
    auto* p = new Unk_ShotReaction;
    p->m_pRecord = record;
    return p;
}

// @func 0x0053f6c0
bool sub_053f6c0(Character* p) { return sub_0a802a0(p,&g_15f7618); }

bool g_15f7610,g_15f7611,g_15f7612;
// @func 0x0053f6d0
void sub_053f6d0(Unk_DMenu* menu)
{
    auto add = [menu](const char* text,bool* value) {
        auto* item = (Unk_DMenuItem*)operator new(0xa0);
        sub_0a29930(item,text,sub_0a298a0,(U64)value,0);
        sub_0a2dcc0(menu,item);
    };
    add("Draw Hit Reactions",&g_15f7610);
    add("Only Play Flinches",&g_15f7611);
    add("Disable Flinches",&g_15f7612);
}

// @func 0x0053fc60 sym=_ZN11Unk_HitCtrlD2Ev
// @func 0x0053fc80 sym=_ZN11Unk_HitCtrlD0Ev
Unk_HitCtrl::~Unk_HitCtrl() {}

// @func 0x0053fcb0
void Unk_HitCtrl::vf_10(Character* p,PlayerMoveSequencer* seq)
{
    MoveActionController::vf_10(p,seq);
    auto* a = sub_09f9540(sub_07dcc00(p),0x77df4cf6,2,300);
    auto* b = sub_09f9540(sub_07dcc00(p),0xb3214bad,1,301);
    if (!(at<U8>(sub_07dcc00(p),0x288)&1)) {
        at<void*>(a,0x520) = at<void*>(b,0x520) = g_1512c00;
        at<void*>(a,0x528) = at<void*>(b,0x528) = g_1512c10;
    }
    start = last = 0xc0000000;
    mode = false;
}

// @func 0x0053fd70
void Unk_HitCtrl::vf_18(intptr_t delta,uintptr_t lo,uintptr_t hi)
{
    MoveActionController::vf_18(delta,lo,hi);
}

// @func 0x0053fd80
void Unk_HitCtrl::vf_30()
{
    // Q14: Read the current owner again for each move-mode call.
    auto move = [this]() { return (U8*)m_pOwner + 0x2528; };
    if (mode) {
        sub_0473160(move(), false, false);
        sub_0472bc0(move(), true);
        sub_04724c0(move(), sub_0472860(move()));
    }
    mode = false;
    float t = *(const float*)LookupPointer(sub_0473060(move()) ? 0x0afa52a7 : 0xe4742e8c);
    if (!sub_03eb190())
        sub_0a75080(&stamp,t);
}

// @func 0x0053fe50
void Unk_HitCtrl::vf_38() {} // ret

// @func 0x005402f0
bool Unk_HitCtrl::vf_48()
{
    auto* layer = sub_09fad80(sub_07dcc00(m_pOwner));
    // Q14: Match the branch order at the return.
    if (layer && (sub_09cd890(layer)==0x16a1bfe8 || sub_09cd890(layer)==0x16a1bfe8)) return true;
    return false;
}

// @func 0x00540340
bool Unk_HitCtrl::vf_50() { return !sub_0a750e0(&stamp); }

// @func 0x00540360
void Unk_HitCtrl::vf_58(float time)
{
    sub_07f4e80(2,true);
    fade((Character*)m_pOwner,0x77df4cf6,time);
    fade((Character*)m_pOwner,0xb3214bad,time);
}

// @func 0x005407d0
bool Unk_HitCtrl::vf_68()
{
    bool active = vf_70();
    if (active) {
        vf_50();
        start = ticks(m_pOwner);
    }
    return active;
}

// @func 0x00540810
bool Unk_HitCtrl::vf_70() { return running(sub_07f4f20(0,false)); }
// @func 0x00540840
bool Unk_HitCtrl::vf_78() { return running(sub_07f4f20(2,false)); }
// @func 0x00540870
Unk_ProcessFrames Unk_HitCtrl::vf_80()
{
    Unk_ProcessFrames elapsed;
    elapsed.m_value = I32(U32(ticks(m_pOwner)) - U32(start));
    return elapsed;
}
// @func 0x00540890
bool Unk_HitCtrl::vf_88() { return bits&7; }
// @func 0x00540a80
void Unk_HitCtrl::vf_98() {} // ret


// @func 0x00540db0
void sub_0540db0(void* self,Character* p)
{
    if (sub_09cd890(sub_09fad80(sub_07dcc00(p)))==at<U32>(self,0xc))
        at<bool>(self,0x1a) = true;
    else if (at<bool>(self,0x1a))
        at<U32>(self,8) = 1;
    sub_0497b10(self,p);
}

// @func 0x005410f0
void sub_05410f0(void* mem,const I32* ticks,U32 id,U32 secondary)
{
    U8* update = (U8*)operator new(0x50);
    *(void***)update = vt_014bdca8+2;
    at<U32>(update,8) = 0x77df4cf6;
    at<U32>(update,12) = 0xb3214bad;
    auto* a = new(update+0x10) Unk_AnimTrack;
    auto* b = new(update+0x30) Unk_AnimTrack;
    a->Set(id);
    b->Set(secondary);
    auto* action = new(mem) Unk_14b9260(NULL);
    action->m_pUpdate = update;
    action->ValidatePointers();
    *(void***)mem = vt_014bdc38+2;
    at<I32>(mem,0x48) = 0;
    sub_0a75080(&at<I32>(mem,0x48),*ticks/300.f);
}

// @func 0x00541250
void sub_0541250(void*) {} // ret
// @func 0x00541260
void sub_0541260(void* p) { operator delete(p); }

// @func 0x00541270
void sub_0541270(void* action,void* context)
{
    if (sub_0a750e0(&at<I32>(action,0x48))) {
        at<U32>(action,0x18) = 3;
        at<U8>(action,0x20) |= 2;
    }
    sub_049a3e0(action,context);
}

// @func 0x005412b0
void sub_05412b0(void* update,Character* p)
{
    void* ac = sub_07dcc00(p);
    auto& a = at<Unk_AnimTrack>(update,0x10);
    auto& b = at<Unk_AnimTrack>(update,0x30);
    a = sub_09f9790(ac,a);
    b = sub_09f9790(ac,b);
    sub_0541670(update,p,false);
}

namespace {
inline void stopLayer(Character* p,U32 id)
{
    if (auto* layer = sub_09fa100(sub_07dcc00(p),id)) {
        at<U8>(layer,0x4e8) = 0;
        sub_09f5120((AnimLayer*)layer, 0, 0.5f, 2);
    }
}
inline float targetWeight(Character* p)
{
    U32 state = sub_0a7f240(p);
    return state==0xb67442a2 || state==0x12d842c0 ? 0.25f : 1.f;
}
inline bool refreshLayer(Character* p,U32 id,Unk_AnimTrack& track)
{
    auto* ac = sub_07dcc00(p);
    auto* layer = sub_09fabc0(ac,id);
    auto next = sub_09f9790(ac,track);
    bool changed = false;
    if (layer) {
        auto* instance = sub_09fbd30(layer);
        changed = instance ? sub_09b6a20(instance)!=next.d : next.m_10!=NULL;
    }
    track = next;
    return changed;
}
inline void weightLayer(Character* p,U32 id,float weight)
{
    auto* layer = (AnimLayer*)sub_09fa100(sub_07dcc00(p),id);
    if (layer && sub_09c6e50(layer)>0)
        sub_09f5120(layer, weight, 0.2f, 2);
}
}

// @func 0x00541360
void sub_0541360(void* update,Character* p)
{
    auto& a = at<U32>(update,8);
    auto& b = at<U32>(update,12);
    bool changed = refreshLayer(p,a,at<Unk_AnimTrack>(update,0x30));
    changed |= refreshLayer(p,b,at<Unk_AnimTrack>(update,0x10));
    if (changed)
        sub_0541670(update,p,true);
    else {
        float target = targetWeight(p);
        weightLayer(p,a,target);
        weightLayer(p,b,target);
    }
}

// @func 0x00541590
void sub_0541590(void*) {} // ret
// @func 0x005415a0
void sub_05415a0(void*) {} // ret
// @func 0x005415b0
void sub_05415b0(void*) {} // ret

// @func 0x005415c0
void sub_05415c0(void* update,Character* p)
{
    stopLayer(p,at<U32>(update,8));
    stopLayer(p,at<U32>(update,12));
}

// @func 0x00541660
void sub_0541660(void*) {} // ret

// @func 0x00541670
void sub_0541670(void* update,Character* p,bool resume)
{
    auto apply = [&](U32 id,Unk_AnimTrack& track) {
        if (track.m_10)
            sub_0541750(update,p,track.a,id,resume);
        else
            stopLayer(p,id);
    };
    apply(at<U32>(update,8),at<Unk_AnimTrack>(update,0x30));
    apply(at<U32>(update,12),at<Unk_AnimTrack>(update,0x10));
}

// @func 0x00541750
void sub_0541750(void* update,Character* p,U32 key,U32 id,bool resume)
{
    auto* layer = sub_09fa100(sub_07dcc00(p),id);
    bool secondary = id==at<U32>(update,12);
    float time = layer ? 0.2f : 0;
    if (!layer)
        layer = (Unk_AnimStateLayer*)sub_09f9540(sub_07dcc00(p),id,secondary?1:2,secondary?301:300);
    float phase = resume && sub_09fbd50(layer) ? sub_09fbd50(layer)->sub_09e2e50() : 0;
    sub_09f5120((AnimLayer*)layer, targetWeight(p), 0.2f, 1);
    void* info = sub_09f9630(sub_07dcc00(p));
    at<U32>(info,secondary?0x11c:0x120) = key;
    at<U32>(info,0x124) = 0;
    sub_09c6ed0((AnimLayer*)layer);
    at<U8>(layer,0x4e8) = 1;
    Unk_AnimFadeParams params;
    params.m_a0 = phase;
    params.m_a4 = params.m_a8 = time;
    params.m_c8 = 1;
    params.m_mode = params.m_c9_2 = params.m_c9_3 = 0;
    sub_09cd0d0(layer,secondary?0x8fc5d174:0xe3c69ab0,&params);
}

// @func 0x00541950
void sub_0541950(void* finish,Character* p)
{
    auto* layer = sub_09fa100(sub_07dcc00(p),at<U32>(finish,0xc));
    if (!layer || sub_09c6e60((AnimLayer*)layer))
        at<U32>(finish,8) = 1;
}

// @func 0x00541990 sym=_ZN16Unk_ShotReactionD2Ev
// @func 0x005419a0 sym=_ZN16Unk_ShotReactionD0Ev
Unk_ShotReaction::~Unk_ShotReaction() {}

// @func 0x005419c0
void Unk_ShotReaction::Enter()
{
    auto* p = (Character*)m_pOwner;
    sub_07bec40(p,17);
    at<U16>(p,0x1018) = 1;
    at<I32>(p,0x1898) = ticks(p);
    slot<void>(part(p,0x1100),0x30);
}

// @func 0x00541a10
void Unk_ShotReaction::Update()
{
    auto* p = (Character*)m_pOwner;
    sub_0473160((U8*)p+0x2528,sub_04b14c0(p),false);
    if (!slot<bool>(part(p,0x1100),0x68) ||
        sub_07be4e0(&at<Unk_PlayerJoypad>(p,0x1cb0),0x5faa21a0,false)) {
        float value = *(const float*)LookupPointer(0xdef08513);
        slot<void>(part(p,0x3e8),0x140,value);
        sub_04b1590(p);
    }
    const U32 cameraId = at<U32>(p,0x27d4);
    void* camera = &g_158a780;
    U64 zero = 0;
    sub_028c780(cameraId,&camera,0,&zero,NULL);
    sub_054ca70(this);
}

// @func 0x00541ad0
Vec Unk_ShotReaction::vf_50()
{
    auto* p = m_pOwner;
    Vec value = Unk_PlayerStateBase::vf_50();
    Vec joint = slot<Vec>(p,0x258,0x3664cf97u);
    value.m[1] = joint.m[1]<value.m[1] ? joint.m[1] : value.m[1];
    return value;
}

// @func 0x00541b30
bool Unk_ShotReaction::vf_90() { return true; }

static Unk_StaticWord g_15f7100(0);
Unk_StateRecord g_15f7618;
// @func 0x00541b40 sym=_GLOBAL__sub_I_player_hit_reaction.cpp
static struct Init544 {
    Init544()
    {
        sub_001b9a0(&g_15f7618,"Player","ShotReaction",sub_053f690,StringToStringId("ShotReaction",true),3);
    }
} s_init544;

namespace {
template<size_t N> char* labels(char* buffer,U32 mask,const char* const (&names)[N])
{
    char* out = buffer;
    for (size_t i=0;i<N;++i)
        if (mask&(1u<<i)) {
            const char* text = names[i];
            while (*text)
                *out++ = *text++;
            *out++ = ' ';
        }
    *out = 0;
    return buffer;
}
inline __m128 inverseRotate(__m128 v,__m128 q)
{
    auto perm = [](__m128 a){ return _mm_permute_ps(a,9); };
    __m128 cross = v*perm(q)-q*perm(v);
    __m128 adjust = UnkV_Splat3(q)*perm(cross)+perm(perm(q*cross)-q*perm(perm(cross)));
    return v+(adjust+adjust);
}
}
char g_15f7110[256],g_15f7210[256],g_15f7410[256],g_15f7510[256];

// @func 0x0053e740
char* sub_053e740(U16 flags)
{
    static const char* const names[] = {"Idle","Moving","Sprinting","Edge","Jumping","Swimming",
        "Block","Melee","Aiming","Down","Ridehorse","Dead"};
    return labels(g_15f7510,flags,names);
}

// @func 0x0053e960
char* sub_053e960(void* info)
{
    static const char* const names[] = {"Idle","Front","FrontRight","BackRight","Back","BackLeft","FrontLeft"};
    return labels(g_15f7110,at<U32>(info,0x14),names);
}

// @func 0x0053eac0
char* sub_053eac0(void* info)
{
    static const char* const names[] = {"FrontHighLeft","FrontHighRight","FrontLowLeft","FrontLowRight",
        "BackHigh","BackLow","Front90","Back90","Left90","Right90","Center"};
    return labels(g_15f7210,at<U32>(info,0x18),names);
}

// @func 0x0053f090
char* sub_053f090(void* info)
{
    static const char* const names[] = {"Light","Heavy","Stun"};
    return labels(g_15f7410,at<U32>(info,0x20),names);
}

// @func 0x0053dcd0
U32 sub_053dcd0(void*,NetCharacter* p)
{
    __m128 velocity = at<Vec>(p,0x230).m;
    if (_mm_movemask_ps(UnkV_Dot3(velocity,velocity)-_mm_set1_ps(1)))
        return 1;
    auto local = inverseRotate(velocity,p->m_boundFrame.GetLocatorWs().m_rot.m);
    float angle = __builtin_atan2f(local[0],local[2])*57.29578f;
    if (angle < -135 || angle > 135) return 16;
    if (angle >= 90 && angle <= 135) return 32;
    if (angle >= 45 && angle < 90) return 64;
    if (angle > -45 && angle < 45) return 2;
    if (angle > -90 && angle <= -45) return 4;
    return angle >= -135 && angle <= -90 ? 8 : 1;
}

#define HR_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/player-hit-reaction.cpp"

// @func 0x0053dec0
U32 sub_053dec0(void*,Unk_NetAttack* a)
{
    switch (at<U32>(a,0xa4)) {
    case 0: {
        if (at<U8>(a,0x9b5)&2)
            return 0x8000;
        static const U32 masks[] = {1,2,4,0x40,0x80};
        U32 idx = at<U32>(a,0x8e0)-1;
        if (idx<5) return masks[idx];
        RECON_ASSERTF(false,"false",HR_FILE,"GetHitReactionSourceType",0xa6,
                      "Not handling projectile type: %d\n",at<U32>(a,0x8e0));
        break;
    }
    case 1: {
        U8 idx = at<U8>(a,0x888);
        if (idx<5) return 0x100u<<idx;
        RECON_ASSERTF(false,"false",HR_FILE,"GetHitReactionSourceType",0xb4,
                      "Not handling melee type: %d\n",at<U8>(a,0x888));
        break;
    }
    case 2: {
        auto* config = (const U8*)LookupPointer(at<U32>(a,0x87c));
        U32 idx = at<U32>(a,0x8f4);
        if (config && config[0x18] && idx)
            return 32;
        if (idx<6) return idx<3 ? 16 : 8;
        RECON_ASSERTF(false,"false",HR_FILE,"GetHitReactionSourceType",0x94,
                      "Not handling explosion type: %d\n",at<U32>(a,0x8f4));
        break;
    }
    case 4: return 0x2000;
    case 5: return 0x4000;
    }
    // An inner assert falls out of the switch into this one as well.
    RECON_ASSERTF(false,"false",HR_FILE,"GetHitReactionSourceType",0xbc,
                  "Not handling attack type: %d\n",at<U32>(a,0xa4));
    return 0;
}

// @func 0x0053d9b0
void sub_053d9b0(void* info,NetCharacter* p,Unk_NetAttack* attack,bool special)
{
    __builtin_memset(info,0,0x26);
    at<bool>(info,0x26) = special;
    at<U32>(info,0x10) = sub_046eef0(p);
    at<U32>(info,0x14) = sub_053dcd0(info,p);
    at<bool>(info,0x24) = sub_053de70(info,p);
    at<U32>(info,0x1c) = sub_053dec0(info,attack);
    at<U32>(info,0x18) = sub_053e130(info,p,attack,(Vec*)info);
    at<U32>(info,0x20) = sub_053e620(info,attack);
    at<bool>(info,0x25) = sub_053e680(info,attack,p);
}

namespace {
inline __m128 forward544(__m128 q)
{
    float x=q[0], y=q[1], z=q[2], w=q[3];
    float yz = y*z-w*x;
    __m128 v = _mm_setr_ps(x*z+w*y,yz,-(x*x+y*y),yz);
    return v+v+_mm_setr_ps(0,0,1,0);
}
inline __m128 right544(__m128 q)
{
    float x=q[0], y=q[1], z=q[2], w=q[3];
    float xy = x*y+w*z;
    __m128 v = _mm_setr_ps(-(y*y+z*z),xy,x*z-w*y,xy);
    return v+v+_mm_set_ss(1);
}
}

// @func 0x0053fae0
void* sub_053fae0(void* out,void* self,Character* p)
{
    at<Vec>(out,0x10) = _mm_setr_ps(0,0,1,0);
    at<float>(out,0x20) = 10;
    at<bool>(out,0x24) = false;
    Vec value = sub_07be3d0(&at<Unk_PlayerJoypad>(p,0x1cb0),0);
    at<Vec>(out,0) = value;
    auto front = forward544(at<BoundFrame>(self,0x10).GetLocatorWs().m_rot.m);
    if (UnkV_Dot3(value.m,front)[0]>0)
        at<Vec>(out,0) = _mm_setzero_ps();
    at<Vec>(out,0x10) = forward544(p->m_boundFrame.GetLocatorWs().m_rot.m);
    return out;
}

// @func 0x0053e130
int sub_053e130(void*,NetCharacter* p,Unk_NetAttack* a,Vec* dir)
{
    *dir = _mm_setzero_ps();
    U32 kind = at<U32>(a,0xa4);
    __m128 point = _mm_setzero_ps();
    if (kind==0) {
        auto v = at<Vec>(a,0xd0).m;
        *dir = UnkV_NormalizeOr(v,UnkV_Dot3(v,v),_mm_set_ss(1));
        point = at<Vec>(a,0xc0).m;
    } else {
        BoundFrame* source = NULL;
        if (kind==2)
            source = &at<BoundFrame>(a,0x890);
        else if (kind==1) {
            Process* actor = Unk_ProcessFromHandle(at<Unk_ProcessHandleRec*>(a,8),at<U32>(a,0x10));
            if (actor)
                source = &at<BoundFrame>(actor,0xd0);
        }
        if (source) {
            auto pos = p->m_boundFrame.GetLocatorWs().m_pos.m;
            auto v = pos-source->GetLocatorWs().m_pos.m;
            *dir = UnkV_NormalizeOr(v,UnkV_Dot3(v,v),dir->m);
        }
    }
    dir->m = _mm_setzero_ps()-dir->m;
    if (g_15f7610)
        p->m_boundFrame.GetLocatorWs();
    auto front = forward544(p->m_boundFrame.GetLocatorWs().m_rot.m);
    auto right = right544(p->m_boundFrame.GetLocatorWs().m_rot.m);
    float z = UnkV_Dot3(dir->m,front)[0], x = UnkV_Dot3(dir->m,right)[0];
    int flags = z>0.707f ? 64 : z< -0.707f ? 128 : x>0.707f ? 256 : x< -0.707f ? 512 : 1024;
    void* sys = sub_07e3df0(p);
    auto id = FindPointIndexById((Unk_AttachSystem*)sub_07e3df0(p),0x8e1d5eef);
    Locator ref = GetLocator(sys,id);
    int side = 0, height = 0;
    if (kind==0) {
        auto local = inverseRotate(point-ref.m_pos.m,ref.m_rot.m);
        side = local[0]>0 ? 1 : 2;
        height = local[2]>0 ? 1 : 2;
    }
    if (z>=0) {
        if (height!=2) flags |= side==1 ? 1 : side==2 ? 2 : 3;
        if (height!=1) flags |= side==1 ? 4 : side==2 ? 8 : 12;
    }
    if (z<=0)
        flags |= height==1 ? 16 : height==2 ? 32 : 48;
    return flags;
}

#include "unk/msg.h"

// @func 0x0053f170
const U32* sub_053f170(void* info,Unk_NetAttack*,U32 tableId)
{
    void* table = (void*)LookupPointer(tableId);
    ScopedTempAllocator temp("",0,"");
    int count = at<int>(table,0);
    if (count<=0)
        return NULL;
    const U32** choices[3] = {new const U32*[count],new const U32*[count],new const U32*[count]};
    unsigned size[3] = {};
    for (int i=0;i<at<int>(table,0);++i) {
        U8* entry = (U8*)part(table,8)+i*0x2c;
        if (sub_053f520(info,entry)) {
            int group = !entry[0x24] ? 0 : !entry[0xa] ? 1 : 2;
            choices[group][size[group]++] = (const U32*)entry;
        }
    }
    for (int group=0;group<3;++group)
        if (size[group])
            if (auto* selected = choices[group][sub_0c6f800()%size[group]])
                return selected;
    return NULL;
}

// @func 0x0053f790
void sub_053f790(void* list)
{
    auto append = [list](U32 id) {
        auto& n = at<U32>(list,0);
        // Capacity asserted before each store.
        at<U32*>(list,8)[n++] = id;
    };
    static const U32 tables[] = {0x1791e4fd,0x64326fb4,0x7fb0eaee,0x6350183c};
    for (U32 key : tables)
        if (void* table = LookupPointerOrDefault(key,NULL))
            for (int i=0;i<at<int>(table,0);++i)
                append(at<U32>(part(table,8),i*0x2c));
    append(0xb402ad6c);
    append(0xfc23422d);
    append(0xfc3e950f);
    append(0xa026e525);
}

// @func 0x005408a0
void Unk_HitCtrl::vf_90(U32 key,bool flag,float value)
{
    if (ticks(m_pOwner)-last<=74) {
        auto* layer = sub_09fa100(sub_07dcc00(m_pOwner),0x77df4cf6);
        if (!layer || !sub_09fbd50(layer) || sub_09b6a20(sub_09fbd50(layer))!=key)
            return;
    }
    auto* info = sub_09f9630(sub_07dcc00(m_pOwner));
    at<U32>(info,0x120) = key;
    at<U32>(info,0x124) = flag;
    sub_07f4e80(2,true);
    CreateAction(0);
    void* mem = operator new(0x48);
    void* update = operator new(0xa0);
    sub_0497c80(update,0x230866f5,0x77df4cf6,NULL,0.1f,0.1f,0,false,false);
    *(void***)update = vt_014b91d0+2;
    at<float>(update,0x94) = value;
    void* finish = operator new(0x10);
    *(void***)finish = vt_014bdcf0+2;
    at<U32>(finish,8) = 0;
    at<U32>(finish,0xc) = 0x77df4cf6;
    auto* action = new(mem) Unk_14b9260(NULL);
    action->m_pFinishCondition = finish;
    action->m_pUpdate = update;
    action->ValidatePointers();
    sub_07f4cd0(2,action);
    last = ticks(m_pOwner);
}

namespace {
// Q14: the action id and animations are template arguments so that each caller gets its own copy
// of the body, as the originals do (0x540e00 and 0x540f70 each hold the full body).
template<int id,U32 first,U32 second>
inline void startFlinch(Ctrl* c)
{
    auto* p = (Character*)c->m_pOwner;
    if (slot<void*>(p,0x7f8) || sub_0a7f180(p,0x7de422f3) || ticks(p)-c->last<75 ||
        slot<bool>(part(p,0x11c0),0x58) || slot<bool>(p,0xb68) || sub_04a5810(p) ||
        slot<bool>(p,0x968) || (id==1 && slot<bool>(p,0x6c8)))
        return;
    auto* old = c->sub_07f4f20(2,false);
    if (old && old->m_id==id) {
        sub_0a75080(&at<I32>(old,0x48),0.5f);
        return;
    }
    c->sub_07f4e80(2,true);
    c->CreateAction(id);
    auto* action = (Unk_MoveAction*)operator new(0x50);
    I32 duration = 150;
    sub_05410f0(action,&duration,first,second);
    c->sub_07f4cd0(2,action);
    c->last = ticks(c->m_pOwner);
}
}

// @func 0x00540e00
void sub_0540e00(Ctrl* c) { startFlinch<2,0xb402ad6c,0xfc23422d>(c); }
// @func 0x00540f70
void sub_0540f70(Ctrl* c) { startFlinch<1,0xfc3e950f,0xa026e525>(c); }

char g_15f7310[256];
// @func 0x0053ecd0
char* sub_053ecd0(void* info)
{
    // GetSourceTypeName takes a single category, asserts for composite masks.
    static const char* const names[] = {"Bullet Pistol","Bullet Rifle","Bullet Shotgun",
        "Explosion Strong","Explosion Weak","Molotov","Thrown Object","Arrow","Melee-Generic",
        "Melee-Left","Melee-Right","Melee-Up","Melee-Down","Infected Cloud","Fire","Water"};
    U32 mask = at<U32>(info,0x1c);
    return labels(g_15f7310,(mask&(mask-1)) ? 0 : mask,names);
}

// @func 0x00540a90
void sub_0540a90(Ctrl* c,const U32* reaction,const Vec* dir)
{
    auto* p = (Character*)c->m_pOwner;
    void* move = (U8*)p+0x2528;
    sub_04740f0(move,false);
    sub_0472bc0(move,true);
    sub_04724c0(move,sub_0472860(move));
    auto* info = sub_09f9630(sub_07dcc00(p));
    at<U32>(info,0x118) = *reaction;
    at<U32>(info,0x124) = ((const U8*)reaction)[0x20];
    c->sub_07f4e80(0,true);
    c->CreateAction(0);
    BoundFrame target;
    target = p->m_boundFrame;
    auto horizontal = _mm_blend_ps(_mm_setzero_ps(),dir->m,5);
    auto fallback = forward544(p->m_boundFrame.GetLocatorWs().m_rot.m);
    Vec facing = UnkV_NormalizeOr(horizontal,UnkV_Dot3(horizontal,horizontal),fallback);
    target.sub_0a7c0a0(sub_0c6e0b0(facing));
    const BoundFrame* ref = ((const U8*)reaction)[0x21] ? &target : NULL;
    auto* component = sub_053f5b0(&target);
    void* mem = operator new(0x48);
    auto* update = new Unk_14b8d98(0x16a1bfe8,ref,0.1f,0,0,false,false);
    void* finish = operator new(0x20);
    sub_0497ae0(finish,0x16a1bfe8,at<float>((void*)reaction,0x1c));
    *(void***)finish = vt_014bdc10+2;
    at<bool>(finish,0x1a) = false;
    auto* action = new(mem) Unk_14b9260(component);
    action->m_pFinishCondition = finish;
    action->m_pUpdate = update;
    action->ValidatePointers();
    c->sub_07f4cd0(0,action);
}

// @func 0x00540400
void Unk_HitCtrl::vf_60(Unk_NetAttack* a)
{
    // The owner is re-read from this after every call, as in the original.
    // UNRESOLVED: the original loads slot +0x100 of the +0x1190 controller before it resolves the
    // attacker handle (a typed virtual call); that class is unresolved, so slot<> loads it after.
    slot<void>(part(m_pOwner,0x1190),0x100,Unk_ProcessFromHandle(a->m_attackerRec,a->m_attackerId),2.0f);
    if ((g_15f5110[0x71] && g_15f5110[0x72]) || g_15f7611 || g_15f5110[0xb6] ||
        sub_0a7f240(m_pOwner)==0x2fd87916 || sub_05edc10(m_pOwner))
        return;
    Unk_ProcessHandle handle = {m_pOwner?m_pOwner->m_pHandle:nullptr,m_pOwner?m_pOwner->field_8c:0};
    float weight = g_151dbf8.sub_038d490(0x1e87dc81,handle,1,NULL);
    bool full = sub_03ff380(g_15d5d40,m_pOwner) && weight>=1;
    alignas(16) U8 info[0x30];
    sub_053d9b0(info,(NetCharacter*)m_pOwner,a,false);
    if (full && a->m_kind==1)
        return;
    if (a->m_kind==4) {
        sub_0540e00(this);
        return;
    }
    if (a->m_kind==5) {
        sub_0540f70(this);
        return;
    }
    if (auto* reaction = sub_053f170(info,a,full ? 0x1791e4fd : 0x64326fb4)) {
        const auto* entry = (const U8*)reaction;
        // Owner slots +0x6c0 / +0x6c8 are IsDead() / IsDown() [N assert text]; the name argument is "".
        RECON_ASSERTF((!slot<bool>(m_pOwner,0x6c0) && !slot<bool>(m_pOwner,0x6c8)) || entry[0xa]!=0,
                      "(!m_pPlayer->IsDead() && !m_pPlayer->IsDown()) || pHitReaction->m_animType != DC::kPlayerHitReactionAnimTypeFullBody",
                      "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/player-hit-reaction.cpp","ReactToAttack",0x49f,
                      "Full Body %s while dead or down","");
        if (!entry[0xa]) {
            __builtin_memcpy((U8*)this+0x140,info,0x27);
            sub_0540a90(this,reaction,(Vec*)info);
            mode = entry[0x28];
            slot<void>(m_pOwner,0xaf8);
        } else if (entry[0xa]==2) {
            if (slot<void*>(m_pOwner,0x7f8) && !full)
                return;
            if (entry[0xa]==2)
                vf_90(*reaction,entry[0x20],at<float>((void*)reaction,0x18));
            if (!sub_03eb190())
                sub_0a75080(&stamp,*(const float*)LookupPointer(0x3710b24b));
        }
    }
    Unk_ProcessFrames fadeTime,hold;
    fadeTime.m_value = 0;
    hold.m_value = 30;
    sub_074f8c0(at<I32>(m_pOwner,0x27d4),0xdacd1a9f,0xdacd1a9f,0x42b29605,fadeTime,hold,
                weight,0,1,false,true,false);
}

// @func 0x0053fe60
void Unk_HitCtrl::vf_40(const U32* record)
{
    auto* p = (Character*)m_pOwner;
    if (g_15f7612 || slot<bool>(part(p,0x1178),0x58) || sub_0a7f180(p,0x25d76468))
        return;
    void* event = (void*)record;
    if (event) {
        auto* source = Unk_ProcessFromHandle(at<Unk_ProcessHandleRec*>(event,0),at<U32>(event,8));
        slot<void>(part(p,0x1190),0x100,source,3.f);
    }
    const auto* camera = (const Unk_CameraConfig*)g_158a9b0;
    if (vf_70() || vf_78() || sub_028c7d0(at<I32>(p,0x27d4),&camera) || slot<void*>(p,0x7f8))
        return;
    Vec joint = slot<Vec>(p,0x258,0x3664cf97u);
    auto startPos = at<Vec>(event,0x20).m;
    auto delta = at<Vec>(event,0x30).m-startPos;
    auto len2 = UnkV_Dot3(delta,delta);
    auto point = _mm_setzero_ps();
    if (!(0.f>len2[0])) {
        auto offset = joint.m-startPos;
        float t = (UnkV_Dot3(delta,offset)*UnkV_RecipNR(len2))[0];
        t = !(t<=1) ? 1 : t>=0 ? t : 0;
        point = joint.m-(offset-delta*_mm_set1_ps(t));
    }
    alignas(16) U8 storage[0x9c0],info[0x30];
    sub_003c350(storage,0);
    *(void***)storage = vt_01476240+2;
    sub_0a7b8e0((BoundFrame*)(storage+0x880));
    at<U32>(storage,0x8e0) = 1;
    __builtin_memset(storage+0x8f0,0,0xc0);
    at<U32>(storage,0x9b0) = 0;
    at<U32>(storage,0x10) = record[2];
    at<U64>(storage,8) = at<U64>(event,0);
    at<Vec>(storage,0xc0) = point;
    delta = at<Vec>(event,0x30).m-at<Vec>(event,0x20).m;
    at<Vec>(storage,0xd0) = UnkV_NormalizeOr(delta,UnkV_Dot3(delta,delta),_mm_setr_ps(0,0,1,0));
    at<U16>(storage,0x9b4) = (at<U16>(storage,0x9b4)&0xfc00)|0x80;
    auto* attack = (Unk_NetAttack*)storage;
    sub_053d9b0(info,(NetCharacter*)p,attack,false);
    if (auto* reaction = sub_053f170(info,attack,0x7fb0eaee)) {
        const U8* entry = (const U8*)reaction;
        // Owner slots +0x6c0 / +0x6c8 are IsDead() / IsDown() [N assert text]; the name argument is "".
        RECON_ASSERTF((!slot<bool>(m_pOwner,0x6c0) && !slot<bool>(m_pOwner,0x6c8)) || entry[0xa]!=0,
                      "(!m_pPlayer->IsDead() && !m_pPlayer->IsDown()) || pHitReaction->m_animType != DC::kPlayerHitReactionAnimTypeFullBody",
                      "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/player-hit-reaction.cpp","NearMissReact",0x413,
                      "Full Body %s while dead or down","");
        if (!entry[0xa])
            sub_0540a90(this,reaction,(Vec*)info);
        else if (entry[0xa]==2)
            vf_90(*reaction,entry[0x20],at<float>((void*)reaction,0x18));
    }
    sub_003c7e0(storage);
}
