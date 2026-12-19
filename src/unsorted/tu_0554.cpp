// TU 554. Player animation controller, layer traversal and collision probes.
// [V] controller +0x118 is the player. [I] roles of private flags and weights.
#include "unk/player-carry-strafe.h"
#include "unk/ndlib-util.h"

using namespace player_carry;
using Controller554 = MoveActionController;
using V554 = Unk_Vec4;
extern void *vt_014bedd8[], *vt_014beff0[];
void sub_05355a0(void*) __asm__("_ZN11Unk_14bd870C1Ev");
void sub_051c8e0(void*) __asm__("_ZN10Unk_51c8e0C1Ev");
float sub_06c56c0(void*) __asm__("_ZN17ProcessWeaponBase11sub_06c56c0Ev");
void sub_05bc1f0(Character*);
void sub_05bc200(Character*);
void* sub_09f9630(void*);
float sub_0566470(void*,Character*,int,float,float,float);
bool sub_0566740(void*, Character*);
void sub_0569720(Controller554*, int);

namespace {
using Vec = __m128;
void* control(Character* p) { return sub_07dcc00((NdGameObject*)p); }
void* data(Character* p) { return sub_09fa7b0(control(p)); }
void* info(Character* p) { return sub_09f9630(control(p)); }
Unk_AnimStateLayer* layer(Character* p) { return sub_09fad80(control(p)); }
int tick() { return field<int>(sub_0a74fc0(),0x10); }
Locator world(Character* p) { return field<BoundFrame>(p,0xd0).GetLocatorWs(); }
}

// @func 0x00567760
void sub_0567760(void* storage)
{
    sub_0936f00((Unk_CastJob*)storage);
    new ((U8*)storage+0xd0) Unk_AnimTrack;
    field<uint16_t>(storage,0x110) = 0;
}

// @func 0x00566aa0
void sub_0566aa0(void* state)
{
    // Q14: written out: this copy clears +0x120/+0x121 as two bytes, 0x567760 as one word [V 0x566ada].
    field<uint64_t>(state,0) = 0;
    sub_0936f00((Unk_CastJob*)((U8*)state+0x10));
    new ((U8*)state+0xe0) Unk_AnimTrack;
    field<bool>(state,0x120) = false;
    field<bool>(state,0x121) = false;
    field<uint16_t>(state,0x130) = 0;
}

// @func 0x00566990
void* sub_0566990()
{
    auto p = (U8*)operator new(0x9b0);
    new (p) MoveActionController;
    field<void**>(p,0) = vt_014bedd8+2;
    p[0x128] = 1;
    field<float>(p,0x164) = 0;
    field<float>(p,0x168) = 1;
    sub_05355a0(p+0x170);
    field<uint32_t>(p,0x480)=0;
    field<uint32_t>(p,0x488)=0;
    // Q14: same clears as 0x566aa0, but two dwords at +0x490 and the word form of 0x567760 [V 0x5669f8].
    field<uint32_t>(p,0x490)=0;
    field<uint32_t>(p,0x494)=0;
    sub_0567760(p+0x4a0);
    field<uint16_t>(p,0x5c0)=0;
    sub_051c8e0(p+0x5d0);
    field<Vec>(p,0x910)=_mm_setzero_ps();
    field<Vec>(p,0x920)=_mm_setzero_ps();
    field<int>(p,0x930) = 0;
    sub_0a7b8e0((BoundFrame*)(p+0x940));
    p[0x9a0] = 0;
    field<Vec>(p,0x920) = _mm_setzero_ps();
    field<int>(p,0x930) = -0x40000000;
    return p;
}

// @func 0x00566b00
void sub_0566b00(void* state, Character* player)
{
    auto anim = data(player);
    field<float>(anim,0xe0)=0;
    field<float>(state,4)=0;
    field<float>(anim,0xdc)=0;
    field<float>(state,0)=0;
    field<uint16_t>(state,0x130) = 0;
}

// @func 0x00566b50
void* sub_0566b50(void*, Character* player) { return (U8*)data(player)+0xc0; }

// @func 0x00567080
bool sub_0567080(void* visitor, Unk_AnimStateLayer* states, bool result)
{
    if (!states) return result;
    for (U32 i=states->m_numTracks; i; --i) {
        auto track = states->m_ppTracks[i-1];
        if (!track) continue;
        bool value = result;
        for (int j=track->m_numInstances; j; --j) {
            auto state = track->sub_09b7380(j-1);
            bool next;
            if (!state || !slot<bool>(visitor,0x18,state,&next)) continue;
            float a = j == track->m_numInstances ? 1 : state->m_148;
            float b = j == track->m_numInstances ? 1 : state->m_154;
            value = slot<bool>(visitor,0x20,&value,&next,__builtin_fminf(a,b),a,b);
        }
        float weight = 1, a = 1, b = 1;
        if (i != states->m_numTracks) {
            weight = track->sub_09b7760();
            a = track->sub_09b7790();
            b = track->sub_09b77c0();
        }
        result = slot<bool>(visitor,0x20,&result,&value,weight,a,b);
    }
    return result;
}

// @func 0x00567040
bool sub_0567040(Character* player)
{
    void** visitor = vt_014beff0+2;
    return sub_0567080(&visitor,layer(player),true);
}

// [V] Single ret at 0x567220.
// @func 0x00567220
void sub_0567220(void*) {}

// INFERRED: a two-byte pair of flags returned in ax (no zero extension of the packed value). File-local.
struct Unk_CastFlags554 { bool first; bool last; };

// @func 0x005676f0
Unk_CastFlags554 sub_05676f0(Unk_CastJob* job)
{
    if (sub_0937210(job)) sub_0927f80(job);
    Unk_CastFlags554 r;
    r.first = sub_0937810(job,0,0);
    r.last = !sub_0937810(job,1,0) && sub_0937810(job,2,0);
    return r;
}

// @func 0x005681b0
void sub_05681b0(Controller554* c)
{
    field<void**>(c,0) = vt_014bedd8+2;
    field<Unk_ThrowArc>(c,0x5e0).sub_050d630();
    sub_0927c10((Unk_CastJob*)((U8*)c+0x4a0));
    sub_0535670((U8*)c+0x170);
    c->MoveActionController::~MoveActionController();
}

// @func 0x00568210
void sub_0568210(Controller554* c)
{
    sub_05681b0(c);
    sub_0c81050(c);
}

// @func 0x00568270
void sub_0568270(Controller554* c, intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    c->MoveActionController::vf_18(delta,lo,hi);
}

// @func 0x00568280
void sub_0568280(Controller554* c)
{
    sub_0566b00((U8*)c+0x490,c->m_pOwner);
    sub_0569720(c,false);
    field<int>(c,0x160) = 0;
    U32 id = sub_0a7f280((Process*)c->m_pOwner);
    if (id != 0xb67442a2 && id != 0x12d842c0) field<int>(c,0x930) = tick();
}

// @func 0x00568320
void sub_0568320(Controller554* c)
{
    // File-local: the frame at +0x940 and the flag at +0x9a0 are assigned as one 0x70-byte value;
    // the flag is stored before BoundFrame::operator= and copied after it [V 0x568346, 0x56834f].
    struct FrameAndFlag { BoundFrame frame; bool flag; };
    alignas(16) U8 raw[sizeof(FrameAndFlag)];
    auto& tmp = *(FrameAndFlag*)raw;
    sub_0a7b8e0(&tmp.frame);
    tmp.flag = false;
    field<FrameAndFlag>(c,0x940) = tmp;
    c->sub_07f4f50(0,false);
}

// @func 0x00568370
void sub_0568370(Controller554* c, bool enabled)
{
    int& value = field<int>(info(c->m_pOwner),0x9c);
    int old = value;
    value = enabled;
    if (old == value || c->sub_07f4f50(0,false) != 0) return;
    if (auto action = c->sub_07f4f20(0,false)) field<bool>(action,0x90) = true;
}

// @func 0x005683d0
bool sub_05683d0(Controller554* c) { return field<int>(info(c->m_pOwner),0x9c)!=0; }

// @func 0x00568a60
bool sub_0568a60(Controller554* c)
{
    return sub_07be4e0((Unk_PlayerJoypad*)((U8*)c->m_pOwner+0x1cb0),0xe83a8507,false);
}

// @func 0x00568f20
void sub_0568f20(Controller554* c, bool value) { field<bool>(c,0x128) = value; }

// @func 0x005690b0
float sub_05690b0(Controller554* c) { return field<float>(c,0x484); }

// @func 0x005690c0
bool sub_05690c0(Controller554* c) { return tick()-field<int>(c,0x488)>224; }

// @func 0x005690f0
void sub_05690f0(Controller554* c) { field<int>(c,0x488) = tick(); }

// @func 0x00569110
bool sub_0569110(Controller554* c)
{
    // m_pOwner is read again for each use [V 0x569148, 0x569169].
    if (!sub_0a7f180((Process*)c->m_pOwner,0x12d842c0)
        && !sub_0a7f180((Process*)c->m_pOwner,0xb67442a2)) return true;
    auto item = slot<void*>(field<void*>(c->m_pOwner,0x1088),0x110);
    if (!item) return true;
    void* clock = field<void*>(c->m_pOwner,0xb0);
    const int hold = int(sub_06c56c0(item)*300);   // Q14: before the clock is read
    return field<int>(clock,0x10)-field<int>(c,0x930) >= hold;
}

// @func 0x005691a0
void sub_05691a0(Controller554* c) { sub_0566b00((U8*)c+0x490,c->m_pOwner); }

// @func 0x00569490
void* sub_0569490(Controller554* c) { return (U8*)c+0x5d0; }

// @func 0x005694a0
bool sub_05694a0(Controller554* c) { return field<bool>(c,0x5c1); }

// @func 0x005694b0
bool sub_05694b0(Controller554* c) { return field<bool>(c,0x5c0); }

// @func 0x00569710
V554 sub_0569710(Controller554* c) { return field<V554>(c,0x910); }


const void* LookupPointer(uint32_t);
extern int g_158a9a4[];
extern const float g_10efbb8, g_10efbbc;
extern void *vt_014bef48[], *vt_014befc8[], *vt_014beec8[], *vt_014b8fc8[];
bool sub_06c14d0(void*, bool = false) __asm__("_ZN17ProcessWeaponBase11sub_06c14d0Eb");
class Unk_14bda88;
class Unk_14bdb10;
class Unk_0539780;
Unk_14bda88* sub_0539660(Unk_14bdb10*, Unk_0539780*);
void sub_0497bf0(void*, uint32_t, const BoundFrame*, float, float, float, bool, bool)
    __asm__("_ZN11Unk_14b8da8C2EjPK10BoundFramefffbb");

namespace {
Vec forward(Vec q) {
    return Vec{2*(q[0]*q[2]+q[1]*q[3]),2*(q[1]*q[2]-q[0]*q[3]),1-2*(q[0]*q[0]+q[1]*q[1]),0};
}
Vec right(Vec q) {
    return Vec{1-2*(q[1]*q[1]+q[2]*q[2]),2*(q[0]*q[1]+q[2]*q[3]),2*(q[0]*q[2]-q[1]*q[3]),0};
}
float wrap(float angle)
{
    angle = fmodf(angle,360);
    return angle < -180 ? angle+360 : angle > 180 ? angle-360 : angle;
}
float heading(Vec d) { return atan2f(d[0],d[2])*57.29578f; }
void updateTurn(Character* p, Vec movement, bool allowZero)
{
    Vec facing = forward(world(p).m_rot.m);
    float len2 = movement[0]*movement[0]+movement[2]*movement[2];
    float target = wrap(heading(len2 > 1.e-30f ? movement : facing));
    float diff = wrap(target-wrap(heading(forward(world(p).m_rot.m))));
    if (allowZero || len2 >= 1.17549435e-38f)
        sub_0566470((U8*)p+0x1e20,p,0,diff,g_10efbb8,g_10efbbc);
}
Unk_BoxedValue query(Character* p, U32 msg, int arg=0, bool typed=false)
{
    Unk_ProcessHandle handle;
    save(handle,(Process*)p);
    Unk_BoxedValue args[4] = {}, out;
    if (typed) {
        args[0].m_type = 2;
        args[0].m_value = (U32)arg;
    }
    sub_0a71ca0(&out,nullptr,0,msg,handle.m_pRec,handle.m_id,args,args+1,args+2,args+3);
    return out;
}
}

// @func 0x00568f30
void sub_0568f30(Controller554* c)
{
    Vec dir = forward(world(c->m_pOwner).m_rot.m);
    float a = dir[0]*dir[0]+dir[2]*dir[2] > 1.e-30f ? atan2f(dir[0],dir[2]) : 0;
    field<float>(data(c->m_pOwner),0xd4) = (a < 0 ? 1.f : 0.f)+a/3.14159274f;
}

// @func 0x005694c0
void sub_05694c0(Controller554* c)
{
    auto p = (Process*)c->m_pOwner;
    Vec target = _mm_setzero_ps();
    float rate = 30;
    if (sub_0a7f180(p,0x12d842c0) || sub_0a7f180(p,0xb67442a2)) {
        auto scale = (const float*)LookupPointer(g_158a9a4[field<U32>(p,0x27d4)] ? 0x5c73d8c2 : 0x2bcf177f);
        target = right(world(c->m_pOwner).m_rot.m)*_mm_set1_ps(scale ? *scale : 0);
        rate = 10;
    }
    float dt = GetProcessDeltaTime(), x = dt*rate;
    Vec damping = _mm_set1_ps(1/(1+x+0.48f*x*x+0.235f*x*x*x));
    Vec& offset = field<Vec>(c,0x910);
    Vec& velocity = field<Vec>(c,0x920);
    Vec diff = offset-target;
    Vec delta = (velocity+diff*_mm_set1_ps(rate))*_mm_set1_ps(dt);
    velocity = (velocity-delta*_mm_set1_ps(rate))*damping;
    offset = target+(diff+delta)*damping;
}

// @func 0x00569720
void sub_0569720(Controller554* c, int mode)
{
    sub_09cd890(layer(c->m_pOwner));
    auto blocked = query(c->m_pOwner,0x235f69ac);
    if (blocked.m_type && (U8)blocked.m_value) return;
    auto response = query(c->m_pOwner,0xcf850945,mode,true);
    if ((U32)mode>2) return;
    c->sub_07f4e80(0,true);
    c->CreateAction(mode);
    Unk_CommonAction* action;
    if (mode == 0) {
        auto id = sub_0a7f240((Process*)c->m_pOwner);
        auto p = (U8*)operator new(0xa0);
        field<void**>(p,0) = vt_014bef48+2;
        auto align = (Unk_14bdb10*)operator new(0x10);
        field<void**>(align,0) = vt_014befc8+2;
        field<void*>(align,8) = p;
        auto move = sub_0539660(align,nullptr);
        action = new (p) Unk_CommonAction((Unk_CommonMove*)move,nullptr,nullptr);
        field<void**>(p,0) = (id==0x6954787b ? vt_014beec8 : vt_014bef48)+2;
        field<Vec>(p,0x50) = _mm_setzero_ps();
        field<Vec>(p,0x60) = Vec{0,0,1,0};
        field<float>(p,0x70) = 15;
        p[0x74]=0;
        p[0x90]=0;
    } else {
        float fade = response.m_type ? field<float>(&response,0) : 0.4f;
        void* p = operator new(0x48);
        auto update = (Unk_CommonUpdate*)operator new(0xa0);
        sub_0497bf0(update,mode==1 ? 0x02c3ce2f : 0x7d168d2e,nullptr,fade,fade,0,false,false);
        auto move = (Unk_CommonMove*)operator new(0x10);
        field<void**>(move,0) = vt_014b8fc8+2;
        field<bool>(move,8) = true;
        field<int>(move,0xc) = 0;
        action = new (p) Unk_CommonAction(move,nullptr,update);
    }
    c->sub_07f4c10(0,action);
}

// [V] Destructor pairs begin with a single ret at 0x569b60 and 0x56a520.
// @func 0x00569b60
void sub_0569b60(void*) {}

// @func 0x00569b70
void sub_0569b70(void* p) { sub_0c81050(p); }

// @func 0x00569b80
void sub_0569b80(void* action, Character* player)
{
    sub_05bc1f0(player);
    sub_049a220(action,player);
}

// @func 0x00569bb0
void sub_0569bb0(void* action, Character* player)
{
    sub_05bc200(player);
    sub_049a390(action,player);
    field<float>(info(player),0x78) = 0;
}

// @func 0x00569bf0
void sub_0569bf0(void* action, Character* player)
{
    sub_049a3e0(action,player);
    Vec movement = field<Vec>(action,0x80);
    float speed = sqrtf(movement[0]*movement[0]+movement[2]*movement[2]);
    auto anim = info(player);
    field<float>(anim,0x78) = speed;
    sub_0472b10((U8*)player+0x2528);
    field<uint64_t>(anim,0x80) = 0x100000000ULL;
    if (sub_0566740((U8*)player+0x1e20,player)) updateTurn(player,movement,true);
    auto response = query(player,0xbf390e2a);
    field<float>(action,0x70) = response.m_type ? field<float>(&response,0) : 30;
    sub_09ce110(layer(player),2);
    if (field<bool>(action,0x90)) {
        sub_051edd0(player);
        field<bool>(action,0x90) = false;
    }
    if (!slot<bool>(action,0x68,player)) slot<void>(action,0x60,player,speed);
}

// @func 0x0056a060
void sub_056a060(Unk_CommonAction* action, Character* player)
{
    action->Unk_CommonAction::vf_40(player);
    if (sub_0566740((U8*)player+0x1e20,player)) return;
    for (int off=0x4d0; off>=0x4a8; off-=0x28) {
        auto states = layer(player);
        uint64_t bits = ~field<uint64_t>(states,off);
        if (!bits || (U32)__builtin_ctzll(bits) >= field<U32>(states,off+8)) return;
    }
    updateTurn(player,field<Vec>(player,0x1e90),false);
}

// @func 0x0056a3c0
void sub_056a3c0(void*, Character* player, float speed)
{
    U32 id = 0x4fe5ebd3;
    if (speed>0) id = fabsf(sub_0566450((U8*)player+0x1e20,player)) < 90 ? 0x70664576 : 0x1524bef1;
    auto states = layer(player);
    sub_09ce110(states,255);
    Unk_AnimFadeParams fade;
    fade.m_a0 = 0;
    fade.m_a4=0.2f;
    fade.m_a8=0.2f;
    fade.m_c8 = 1;
    fade.m_mode = 2;
    sub_09cd0d0(states,id,&fade);
}

// @func 0x0056a4e0
bool sub_056a4e0(void*, Character* player)
{
    U32 id = sub_09cd890(layer(player));
    return id==0x1524bef1 || id==0x4fe5ebd3 || id==0x70664576;
}

// @func 0x0056a520
void sub_056a520(void*) {}

// @func 0x0056a530
void sub_056a530(void* p) { sub_0c81050(p); }

// @func 0x0056a540
void sub_056a540(void* action, Character* player)
{
    sub_049a390(action,player);
    field<float>(info(player),0x78) = 0;
}

// @func 0x0056a570
void sub_056a570(void*, Character* player, float speed)
{
    U32 id = 0xa6415b44;
    if (speed > 0) id = fabsf(sub_0566450((U8*)player+0x1e20,player)) < 90 ? 0x5c0ed202 : 0xd09ce775;
    auto states = layer(player);
    sub_09ce110(states,255);
    if (sub_09cd010(states,0xe83a8507)) {
        sub_09cd8e0(states,0xe83a8507,nullptr,-1);
        return;
    }
    void* item = slot<void*>(player,0x718);
    float time = item && sub_06c14d0(item) ? 0.5f : 0.4f;
    Unk_AnimFadeParams fade;
    fade.m_a0 = 0;
    fade.m_a4 = fade.m_a8 = time;
    fade.m_c8 = 4;
    fade.m_mode = 0;
    sub_09cd0d0(states,id,&fade);
}

// @func 0x0056a700
bool sub_056a700(void*, Character* player)
{
    U32 id = sub_09cd890(layer(player));
    return id==0xd24e0572 || id==0xe4ed7cd5 || id==0x5c0ed202 || id==0xa6415b44 || id==0xd09ce775;
}

struct Unk_Pose554 {
    V554 pos, dir;
    float rate;
    bool enabled;
};

// @func 0x0056a760
Unk_Pose554 sub_056a760(void* align)
{
    return field<Unk_Pose554>(field<void*>(align,8),0x50);
}

// @func 0x0056a790
void sub_056a790(void* align, intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    uintptr_t& addr = field<uintptr_t>(align,8);
    if (addr && lo<=addr && addr<hi) addr += delta;
}

// @func 0x0056ac70
void sub_056ac70(void* p) { sub_0c81050(p); }

// @func 0x0056ac80
bool sub_056ac80(void*) { return true; }

// @func 0x0056ac90
bool sub_056ac90(void*, Unk_AnimStateInstance* state, bool* result)
{
    *result = false;
    U32 id = state->sub_09e2b40();
    if (id==0xa6415b44 || id==0x5c0ed202 || id==0xd09ce775) *result = true;
    return true;
}

// @func 0x0056acd0
bool sub_056acd0(void*, const U8* a, const U8* b) { return (*b!=0) & (*a!=0); }


class Unk_PlayerMoveMode;
bool sub_0473030(Unk_PlayerMoveMode*);
V554 sub_0473370(Unk_PlayerMoveMode*, const V554*, const V554*, U32*, bool, bool*, float, float);
void sub_0537550(void*,Character*,const V554*,float);
void sub_0567230(void*,Character*);

namespace {
float length(Vec v) { return sqrtf(UnkV_Dot3(v,v)[0]); }
Vec unit(Vec v, Vec fallback) { return UnkV_NormalizeOr(v,UnkV_Dot3(v,v),fallback); }
float shortDelta(float d)
{
    if (d>=180) return d-360;
    if (d<=-180) return d+360;
    return d;
}
}

// @func 0x00568400
bool sub_0568400(Controller554* c, V554* movement)
{
    Vec original = movement->m;
    slot<float>(c->m_pOwner,0x1a0,movement);
    V554 direction = unit(movement->m,Vec{1,0,0,0});
    auto table = sub_0472b10((U8*)c->m_pOwner+0x2528);
    if (table[0x54] && sub_09cd890(sub_09fa100(control(c->m_pOwner),0x7339d08c))!=0xa6415b44) {
        float speed = length(original);
        float distance = length(field<Vec>(c->m_pOwner,0x1ea0));
        movement->m = direction.m*_mm_set1_ps(speed*distance/GetProcessDeltaTime());
        if (speed>0 && length(movement->m)==0) movement->m = direction.m;
    }
    Vec v = direction.m;
    sub_0537550((U8*)c+0x170,c->m_pOwner,&direction,sqrtf(v[0]*v[0]+v[2]*v[2]));
    if (field<bool>(c,0x200) || field<float>(c,0x1f0)==0) movement->m = _mm_setzero_ps();
    field<V554>(c,0x130) = *movement;
    field<float>(c,0x160) = length(movement->m);
    field<Vec>(c,0x140) = unit(movement->m,Vec{0,0,1,0});
    auto collision = (Unk_NdPlayerCollision*)((U8*)c->m_pOwner+0x1e30);
    if (table[0x55]) {
        auto cfg = sub_0472b10((U8*)c->m_pOwner+0x2528);
        SetVelocity(collision,movement->m*_mm_set1_ps(*(const float*)(cfg+8)));
    } else SetVelocity(collision,field<V554>(c,0x130));
    return true;
}

// @func 0x00568830
bool sub_0568830(Controller554* c, const V554* direction)
{
    const Unk_CameraConfig* config = (const Unk_CameraConfig*)g_158a9b0;
    auto camera = sub_028c7d0(field<int>(c->m_pOwner,0x27d4),&config);
    auto params = camera ? slot<void*>(camera,0x2a8) : nullptr;
    float a = params ? field<float>(params,0x5c) : 0;
    float b = params ? field<float>(params,0x60) : 0;
    camera = sub_028c7d0(field<int>(c->m_pOwner,0x27d4),&config);
    float t = camera ? slot<float>(camera,0x2a0) : 0;
    float yaw = g_15f5110[0x6b] ? 0 : (a*(1-t)+b*t)*0.017453292f;
    Vec v = direction->m;
    Vec result = {v[0]*cosf(yaw)+v[2]*sinf(yaw),0,v[2]*cosf(yaw)-v[0]*sinf(yaw),v[3]};
    field<Vec>(c,0x150) = result/_mm_set1_ps(length(result));
    return true;
}

// @func 0x0056a7b0
void sub_056a7b0(Controller554* c)
{
    float target = wrap(heading(field<Vec>(c,0x150)));
    float current = wrap(heading(forward(world(c->m_pOwner).m_rot.m)));
    float diff = shortDelta(current-target);
    auto response = query(c->m_pOwner,0xbf390e2a);
    float rate = response.m_type ? field<float>(&response,0) : 30;
    float dt = GetProcessDeltaTime(), x = rate*dt;
    float decay = 1/(1+x+0.48f*x*x+0.235f*x*x*x);
    auto& velocity = field<float>(c,0x480);
    float delta = dt*(velocity+rate*diff);
    float next = (diff+delta)*decay;
    velocity = (velocity-rate*delta)*decay;
    float low = diff-720*GetProcessDeltaTime(), high = diff+720*GetProcessDeltaTime();
    float yaw = wrap(target+__builtin_fminf(high,__builtin_fmaxf(low,next)));
    float speed = shortDelta(current-yaw)/GetProcessDeltaTime();
    field<float>(data(c->m_pOwner),0xd8) = __builtin_fminf(1.2f,fabsf(speed/60));
    field<float>(c,0x484) = speed;
    float halfAngle = yaw*0.017453292f*0.5f;
    ((NdGameObject*)c->m_pOwner)->sub_07cded0(Vec{0,sinf(halfAngle),0,cosf(halfAngle)});
}

// @func 0x00568a80
void sub_0568a80(Controller554* c)
{
    auto action = c->sub_07f4f20(0,false);
    int id = action ? field<int>(action,0x1c) : -1;
    auto table = sub_0472b10((U8*)c->m_pOwner+0x2528);
    int mode = 0;
    if (!field<float>(c,0x160) && table[0x5c] && field<float>(data(c->m_pOwner),0xd8)>0.1f)
        mode = UnkV_Dot3(right(world(c->m_pOwner).m_rot.m),field<Vec>(c,0x150))[0]>0 ? 2 : 1;
    U32 set = sub_04b0050("aim-over-off");
    if (slot<bool>(c,0xc0)) set = sub_04b0050("aim-over-on");
    auto overlays = field<Unk_AnimOverlays*>(control(c->m_pOwner),0x48);
    bool changed = !overlays->IsOverlaySet(set);
    if (changed) overlays->sub_09ee180(set,false);
    bool& reset = field<bool>(c,0x128);
    field<int>(info(c->m_pOwner),0x8c) = changed && !reset;
    reset |= changed;
    if (mode!=id || reset) sub_0569720(c,mode);
    if (c->sub_07f4f50(0,false)==0 && (action=c->sub_07f4f20(0,false))) {
        bool flag = false;
        U32 value = 0;
        auto move = (Unk_PlayerMoveMode*)((U8*)c->m_pOwner+0x2528);
        auto settings = sub_0472b10(move);
        V554& movement = field<V554>(c,0x130);
        if (sub_0473030(move)) {
            V554 pos = world(c->m_pOwner).m_pos, old = movement;
            float a = sinf(*(const float*)(settings+0x30)*0.017453292f);
            float b = sinf(*(const float*)(settings+0x34)*0.017453292f);
            V554 dir = sub_0473370(move,&pos,&old,&value,length(old.m)>0,&flag,a,b);
            movement.m = dir.m*_mm_set1_ps(length(movement.m));
        }
        field<V554>(action,0x80) = movement;
        field<V554>(action,0x60) = field<V554>(c,0x150);
        field<V554>(action,0x50) = movement;
        if (reset) field<bool>(action,0x90) = true;
    } else sub_056a7b0(c);
    sub_0567230((U8*)c+0x490,c->m_pOwner);
    reset = false;
}

// @func 0x00569200
void sub_0569200(Controller554* c)
{
    sub_0567230((U8*)c+0x490,c->m_pOwner);
}


bool sub_06c13d0(void*);
U32 sub_06c11b0(void*);
bool sub_049e590(Process*);
I32 sub_07e00e0(Process*,StringId32);
void* LookupPointerOrDefault(U32,void*);

namespace {
void smooth(float& value, float& velocity, float target, float rate)
{
    float dt = GetProcessDeltaTime(), x = rate*dt;
    float decay = 1/(1+x+0.48f*x*x+0.235f*x*x*x);
    float diff = value-target;
    float change = dt*(velocity+rate*diff);
    velocity = decay*(velocity-rate*change);
    value = target+decay*(diff+change);
}
Vec cross(Vec a, Vec b)
{
    return Vec{a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0],0};
}
Vec rotate(Vec q, Vec v)
{
    Vec t = cross(q,v);
    return v+_mm_set1_ps(2)*(t*_mm_set1_ps(q[3])+cross(q,t));
}
Vec cameraDir(Character* p) { return forward(sub_074a020(field<int>(p,0x27d4)).m_rot.m); }
}

// @func 0x00567230
void sub_0567230(void* state, Character* player)
{
    Unk_CastFlags554 result = sub_05676f0((Unk_CastJob*)((U8*)state+0x10));
    bool& secondary = field<bool>(state,0x131);
    bool primary = result.first;
    if (result.last && slot<bool>(player,0x668)) {
        float y = cameraDir(player)[1];
        float upper = secondary ? (slot<bool>(g_156a488,0x50) ? 0.1f : 0.05f) : 0.f;
        secondary = y>=-2 && y<=upper;
        primary &= !secondary;
    } else secondary = false;
    auto item = slot<void*>(player,0x720);
    auto fx = &g_160f960;
    if (item && field<bool>(fx,0x80) && sub_06c14d0(item)) {
        Vec t = field<Vec>(fx,0x40);
        Vec pos = field<Vec>(fx,0)+t*field<Vec>(fx,0x20)-t*t*Vec{0,4.9f,0,4.9f};
        primary = length(pos-world(player).m_pos.m)<2.5f;
    }
    if (sub_0a7f180((Process*)player,0x6954787b)) primary = false;
    auto anim = data(player);
    smooth(field<float>(anim,0xdc),field<float>(state,0),primary ? 1.f : 0.f,20);
    U32 id = sub_09cd890(layer(player));
    if (id==0xa6415b44 || id==0x5c0ed202 || id==0xd09ce775) {
        bool high = item && ((sub_06c13d0(item) && !slot<bool>(field<void*>(player,0x1088),0x308)) ||
                              sub_06c14d0(item));
        smooth(field<float>(anim,0xe0),field<float>(state,4),high ? 0.f : 1.f,high ? 30 : 15);
    } else field<float>(anim,0xe0) = field<float>(state,4) = 0;
    field<bool>(state,0x130) = sub_0567040(player) && primary;
}

// [V] Joint offsets cached by clip and mirror state. The fallback table uses
// the move mode and inventory type. [I] Quaternion math from the xyz shuffles.
// @func 0x005677a0
Unk_CastProbe90 sub_05677a0(Unk_CastJob* job, Character* player, bool expanded, Unk_CastProbe90* flat)
{
    auto& track = field<Unk_AnimTrack>(job,0xd0);
    track.Set(0x443936e3);
    auto next = sub_09f9790(control(player),track);
    bool mirror = slot<bool>(field<void*>(player,0x10a8),0x48);
    bool& valid = field<bool>(job,0x110);
    auto clip = field<Unk_9f99e0_Entry*>(&next,0x10);
    if (clip!=field<Unk_9f99e0_Entry*>(&track,0x10) || mirror!=field<bool>(job,0x111)) {
        valid = false;
        if (clip) {
            Unk_AnimChannelRequest req = {};
            req.m_pAnim = clip;
            req.field_20 = mirror;
            Unk_AnimJointSqt a,b;
            req.m_channel = 0xa99ca7c1;
            bool first = sub_09f3640(slot<U32>(player,0x2c0,0),&req,&a);
            req.m_channel = 0x0fa39a0b;
            bool second = sub_09f3640(slot<U32>(player,0x2c0,0),&req,&b);
            if (first && second) {
                valid = true;
                field<bool>(job,0x111) = mirror;
                field<V554>(job,0xf0) = a.m_trans;
                field<V554>(job,0x100) = b.m_trans;
            }
        }
    }
    track = next;
    Unk_CastProbe90 out = {};
    out.field_30 = -1;
    if (valid) {
        Locator loc = world(player);
        Vec aim = cameraDir(player);
        Vec plan = unit(_mm_blend_ps(aim,_mm_setzero_ps(),10),aim);
        Vec q = sub_0c6e0b0(plan).m;
        Vec start = loc.m_pos.m+rotate(q,field<Vec>(job,0xf0));
        Vec delta = loc.m_pos.m+rotate(q,field<Vec>(job,0x100))-start;
        float dot = UnkV_Dot3(aim,plan)[0];
        Vec adjust = {0,0,0,1};
        if (dot<0.999999f) {
            Vec axis = cross(plan,aim);
            float len = length(axis);
            if (len>0.00001f) {
                adjust = axis*_mm_set1_ps(sqrtf(__builtin_fmaxf(0,0.5f-0.5f*dot))/len);
                adjust[3] = sqrtf(__builtin_fmaxf(0,0.5f+0.5f*dot));
            } else if (dot<0) adjust = Vec{0,1,0,0};
        }
        out.m_start = flat->m_start = start;
        flat->m_dir = delta;
        out.m_dir = rotate(adjust,delta);
        flat->m_radius = 0.05f;
        out.m_radius = expanded ? 0.075f : 0.05f;
    } else {
        bool mode = sub_0473060((U8*)player+0x2528);
        U32 sid = sub_049e590((Process*)player) ? 0xe23990b9 : 0x83795539;
        void* table = LookupPointerOrDefault(sid,nullptr);
        Vec offset = {0,0.05f,0,0.05f};
        U32 joint = 0x43cd3726;
        float radius = 0.05f, span = 0.75f;
        if (table) {
            auto inventory = field<void*>(player,0x1088);
            void* item = slot<void*>(inventory,0x108,slot<U32>(inventory,0x90));
            U32 type = item ? sub_06c11b0(item) : 0;
            for (U32 i=0; i<field<U32>(table,8); ++i) {
                void* row = field<void**>(table,0)[i];
                if (field<bool>(row,0x20)!=mode || field<U32>(row,0x1c)!=type) continue;
                offset = field<Vec>(row,0);
                joint = field<U32>(row,0x10);
                radius = field<float>(row,0x14);
                span = field<float>(row,0x18);
                break;
            }
        }
        if (expanded) { span += 0.05f; radius += 0.025f; }
        if (slot<bool>(field<void*>(player,0x10a8),0x48)) {
            if (joint==0x43cd3726) joint = 0x756e4e81;
            else if (joint==0x756e4e81) joint = 0x43cd3726;
            offset[0] = -offset[0];
        }
        auto cache = (Unk_AnimDataSub28*)sub_09f88d0(control(player));
        Vec jointPos = sub_09f6a80(cache,sub_07e00e0((Process*)player,joint))->m;
        Vec start = jointPos+rotate(world(player).m_rot.m,offset);
        Vec aim = cameraDir(player);
        out.m_start = flat->m_start = start;
        out.m_radius = flat->m_radius = radius;
        out.m_dir = aim*_mm_set1_ps(span);
        flat->m_dir = unit(_mm_blend_ps(aim,_mm_setzero_ps(),10),_mm_setzero_ps())*_mm_set1_ps(span);
    }
    return out;
}

// @func 0x00566de0
void sub_0566de0(Unk_CastJob* job, Character* player, bool expanded)
{
    Unk_CastProbe90 probes[3] = {};
    probes[1].field_30 = -1;
    probes[0] = sub_05677a0(job,player,expanded,probes+1);
    probes[2] = probes[1];
    probes[2].m_start.m += Vec{0,-0.2f,0,-0.2f};
    probes[1].m_start.m += Vec{0,0.1f,0,0.1f};
    sub_0929d40("",0,"");
    Unk_ProbeFilter28 filter = {};
    filter.m_layers = 0x10001a;
    filter.field_08 = 0x4000000;
    sub_092a4f0(job,probes,3,&filter,0,1);
}

// @func 0x00566b70
void sub_0566b70(void* state, Character* player)
{
    sub_0566de0((Unk_CastJob*)((U8*)state+0x10),player,field<bool>(state,0x130));
}

// @func 0x00569220
void sub_0569220(Controller554* c)
{
    sub_0566b70((U8*)c+0x490,c->m_pOwner);
}
