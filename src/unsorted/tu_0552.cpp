// TU 552. Carry placement probes and move actions.
// [V] Four frames and seven jobs at 0x563520. Flag roles [I] from 0x565b60.
// Vector formulas below recover xyz projections. SIMD rounding is approximate.
#include "unk/player-carry-strafe.h"
#include "unk/player-tu0515-more.h"
#include "unk/nav.h"
#include "unk/state-script.h"
#include <string.h>

using namespace player_carry;
// Q14: resolve through the handle overload; the call sites that use it read the handle as one value.
static inline Process* resolveH(const Unk_ProcessHandle& h) { return Unk_ProcessFromHandle(h); }
using V552 = Unk_Vec4;
extern const uint32_t g_11312f0;
extern void *vt_014b5b38[], *vt_014bed98[], *vt_014b9260[], *vt_014becb8[], *vt_014bed28[];
Level* sub_079f680(const Unk_LevelMgr*, StringId32);
V552 sub_02cd470(Process*);
void SetupTwoLeanProbes(Unk_CastProbe90*, Unk_CastProbe90*, const V552&, const V552&, const V552&, float, float);
void SetupWallTopProbes(Unk_CastProbe90*, const V552&, const V552&);
V552 sub_04f1e60(const Unk_CastProbe90*, const V552&);
void sub_06fa6c0(void*, uint32_t, uint32_t, const BoundFrame&, float, float, float, float,
                 uint32_t, uint32_t) __asm__("_ZN17Unk_DoubleApBlendC2EjjRK10BoundFrameffffbb");
void sub_0497a30(void*, uint32_t) __asm__("_ZN11Unk_14b8ce8C2Ej");
void sub_049a280(void*) __asm__("_ZN16Unk_CommonAction16ValidatePointersEv");

namespace {
using Vec = __m128;
const Vec zero = {0,0,0,0}, identity = {0,0,0,1}, up = {0,1,0,0};
float dot(Vec a, Vec b) { return UnkV_Dot3(a,b)[0]; }
Vec forward(Vec q) {
    return Vec{2*(q[0]*q[2]+q[1]*q[3]), 2*(q[1]*q[2]-q[0]*q[3]), 1-2*(q[0]*q[0]+q[1]*q[1]), 0};
}
Locator world(Character* c) { return field<BoundFrame>(c,0xd0).GetLocatorWs(); }
bool canPlace(Process* obj) { return slot<bool>(obj,0x3e0) || slot<bool>(obj,0x3e8); }
void sendEvent(uint32_t id)
{
    Unk_BoxedValue args[4] = {};
    sub_0777390(&g_1642b90,id,args,args+1,args+2,args+3);
}
struct Placement {
    uint16_t flags;
    BoundFrame target[4];
    Locator ends[2];
    V552 normal, wall;
    uint32_t field_1f0;
    Unk_CarryProbe probes[7];
};
static_assert(offsetof(Placement,probes) == 0x200, "job layout");
static_assert(sizeof(Placement) == 0x890, "placement storage");

void clearFrames(Placement* p)
{
    p->flags &= 0xfe00;
    for (auto& f : p->target) {
        alignas(BoundFrame) uint8_t tmp[sizeof(BoundFrame)];
        sub_0a7b8e0((BoundFrame*)tmp);
        f = *(BoundFrame*)tmp;
    }
    for (auto& end : p->ends) end = Locator(zero,identity);
    p->normal = p->wall = zero;
}
Unk_CastJob* job(Unk_CarryProbe& p) { return (Unk_CastJob*)p.m_job; }
template<int N> void prepare(Unk_CarryProbe& p, Unk_CastProbe90 (&results)[N])
{
    p.m_pResults = results;
    p.m_pProbes = nullptr;
    p.m_count = N;
    p.field_e4 = p.field_e5 = 0;
}
void kick(Unk_CarryProbe& p)
{
    Unk_ProbeFilter28 filter = {};
    filter.m_layers = (p.field_e4 ? 0x10001a : 2) | (p.field_e5 ? 0xc0 : 0);
    sub_0929d40("",0,"");
    sub_092a4f0(job(p),(Unk_CastProbe90*)p.m_pProbes,p.m_count,&filter,0,1);
}
}

// @func 0x00563520
void sub_0563520(void* storage)
{
    auto p = (Placement*)storage;
    p->flags &= 0xfe00;
    for (auto& f : p->target) new (&f) BoundFrame;
    p->field_1f0 = 0;
    for (auto& probe : p->probes) {
        probe.m_pResults = probe.m_pProbes = nullptr;
        sub_0936f00(job(probe));
        field<uint32_t>(&probe,0xe0) = 0;
    }
    clearFrames(p);
}

// @func 0x00563740
void sub_0563740(void* p) { clearFrames((Placement*)p); }

// @func 0x00563830
void sub_0563830(void* p)
{
    clearFrames((Placement*)p);
    field<uint16_t>(p,0) |= 0x80;
}

// @func 0x00563920
void sub_0563920(void* p)
{
    clearFrames((Placement*)p);
    field<uint16_t>(p,0) &= ~0x80;
}

// @func 0x00563a10
void sub_0563a10(void* storage, Character* player, Unk_CarryProbe* probe, const V552* offset,
                 const V552* wall, Level* fallback, float span)
{
    auto p = (Placement*)storage;
    Locator base(zero,identity), a(zero,identity), b(zero,identity);
    V552 pos = world(player).m_pos;
    int result = CheckGapDetectionResult(probe,&pos,wall,1,&base,&a,&b,span);
    if (result != 1 && result != 2) return;
    float dy = field<float>(g_15f5110,0x2d4);
    if (!(dy > 0)) dy = 2.5f;
    p->ends[0] = a;
    p->ends[1] = b;
    Level* levels[2];
    for (int i=0; i<2; ++i) {
        Unk_FindNavMeshParams q = {};
        q.m_pos = p->ends[i].m_pos;
        q.m_radius = 0.5f;
        q.m_yThreshold = dy;
        sub_089a6e0(g_1520860,&q);
        levels[i] = q.m_pMesh && q.m_pPoly ?
            sub_079f680(g_1524a70.field_48,field<uint32_t>(q.m_pMesh,0x30)) : fallback;
    }
    Unk_ApRegisterParams args[2];
    for (int i=0; i<2; ++i) {
        args[i].pLevel = levels[i];
        args[i].field_0c = args[i].field_0d = 1;
        field<uint32_t>(&args[i],0x10) = g_11312f0;
        args[i].m_yThreshold = dy;
        args[i].m_offset = Vec{0,0,-0.5f,0};
        args[i].field_30 = *offset;
    }
    if (!levels[0] || !levels[1]) return;
    for (int i=0; i<2; ++i) {
        Unk_NavPoly* poly = nullptr;
        BoundFrame frame(p->ends[i],Unk_Binding());
        if (!sub_08935a0(args[i],&frame,&poly)) return;
    }
    p->flags |= result == 1 ? 4 : 8;
    p->target[1] = BoundFrame(base,Unk_Binding());
}


// @func 0x00564120
void sub_0564120(void* storage, Character* player, Process* obj)
{
    auto p = (Placement*)storage;
    p->flags &= ~3;
    if (!canPlace(obj) || (g_15f5110[0x2cc] && !g_15f5110[0x2cd])) return;
    auto& lean = p->probes[0];
    auto& top = p->probes[1];
    Unk_CastProbe90 hits[10] = {}, height[1] = {};
    prepare(lean,hits);
    prepare(top,height);
    float span = sub_02ce080(obj);
    Vec chosen = zero, anchor = zero;
    if (sub_0937210(job(lean))) {
        sub_092a5c0(job(lean),hits,10);
        bool paired = true;
        for (int i=0; i<5; ++i) {
            if (hits[i].field_30 < 0 || hits[i+1].field_30 < 0 ||
                dot(hits[i].field_50.m,hits[0].field_50.m) < 0.8f) {
                paired = false;
                break;
            }
        }
        for (int i=0; i<6; ++i)
            if (hits[i].field_30 >= 0 && hits[i+1].field_30 >= 0) p->flags |= 2;
        auto distance = [](const Unk_CastProbe90& hit) {
            return sqrtf(dot(hit.m_dir.m,hit.m_dir.m))*hit.field_30;
        };
        if (paired && fabsf(distance(hits[0])-distance(hits[1])) < 0.25f) {
            sendEvent(0xad89ff0c);
            p->flags |= 1;
            Vec first = hits[0].field_40.m, normal = hits[0].field_50.m;
            V552 pos = world(player).m_pos;
            Vec side = _mm_blend_ps(pos.m-first,zero,2);
            side = _mm_blend_ps(side-normal*_mm_set1_ps(dot(normal,side)),zero,2);
            Vec point = first;
            chosen = normal;
            for (int i=2; i<=4; i+=2) {
                if (hits[i].field_30 < 0 || hits[i+1].field_30 < 0) continue;
                Vec next = hits[i].field_40.m;
                float depth = dot(normal,next-first);
                if (dot(normal,hits[i].field_50.m) <= 0.9f || depth*depth > 2) continue;
                float a = dot(side,pos.m-point), b = dot(side,pos.m-next);
                if (a*b >= 0 && b*b < a*a) {
                    point = next;
                    chosen = hits[i].field_50.m;
                }
            }
            V552 rot = sub_0c6e0b0(zero-chosen);
            V552 ground = _mm_blend_ps(point,world(player).m_pos.m,2), adjusted = ground;
            anchor = ground.m;
            if (sub_0937210(job(top))) {
                sub_092a5c0(job(top),height,1);
                V552 h = sub_04f1e60(height,pos);
                AdjustLeanApPosForPlankLength((NdGameObject*)obj,_mm_set1_ps(span),ground,&adjusted,rot,h);
            }
            p->target[0] = BoundFrame(Locator(adjusted.m,rot.m),Unk_Binding());
        }
    }
    Locator loc = world(player);
    Vec q = loc.m_rot.m, f = forward(q);
    Vec right = {1-2*(q[1]*q[1]+q[2]*q[2]),2*(q[0]*q[1]+q[2]*q[3]),2*(q[0]*q[2]-q[1]*q[3]),0};
    Unk_CastProbe90 next[10] = {}, down[1] = {};
    lean.m_pProbes = next;
    for (int i=0; i<5; ++i) {
        float angle = ((i+1)/2)*0.25f;
        V552 dir = f*_mm_set1_ps(cosf(angle)) + right*_mm_set1_ps(i%2 ? sinf(angle) : -sinf(angle));
        float high = obj && (field<uint8_t>(obj,0x522)&2) ? 2.5f : field<float>(g_15f5110,0x290);
        SetupTwoLeanProbes(next+2*i,next+2*i+1,loc.m_pos,dir,up,field<float>(g_15f5110,0x28c),high);
    }
    kick(lean);
    top.m_pProbes = down;
    SetupWallTopProbes(down,(p->flags&1) ? anchor-chosen*_mm_set1_ps(0.2f) : loc.m_pos.m+f+f,up);
    kick(top);
}

// @func 0x00564fc0
void sub_0564fc0(void* storage, Character* player, Process* obj)
{
    if (!slot<bool>(obj,0x3e8)) return;
    auto p = (Placement*)storage;
    p->flags &= ~12;
    if (!(p->flags&0x40)) return;
    auto& gap = p->probes[3];
    Unk_CastProbe90 hits[8] = {}, next[8] = {};
    prepare(gap,hits);
    V552 pos = world(player).m_pos, normal = p->normal, wall = p->wall;
    float span = sub_02ce080(obj)+0.5f;
    if (sub_0937210(job(gap)) && !(p->flags&1)) {
        void* context = slot<void*>(obj,0x138);
        Level* level = context ? field<Level*>(context,0x58) : nullptr;
        V552 offset = sub_02cd470(obj);
        sub_0563a10(p,player,&gap,&offset,&wall,level,span);
    }
    gap.m_pProbes = next;
    SetupGapDetectionProbes(&gap,&pos,&normal,span);
}

// @func 0x00565160
void sub_0565160(void* storage, Character* player, Process* obj)
{
    if (!canPlace(obj)) return;
    auto p = (Placement*)storage;
    Locator loc = world(player);
    float span = sub_02ce080(obj);
    if (p->flags&0x20) {
        Vec delta = loc.m_pos.m-p->target[2].GetLocatorWs().m_pos.m;
        if (dot(delta,delta) > 1) {
            p->target[2] = BoundFrame(V552(zero),Unk_Binding());
            p->flags &= ~0x20;
        }
    }
    auto& a = p->probes[4];
    auto& b = p->probes[5];
    Unk_CastProbe90 results[2][16] = {}, next[2][16] = {};
    prepare(a,results[0]);
    prepare(b,results[1]);
    V552 axis = zero, mid = zero, normal = zero;
    if (sub_0937210(job(a)) && sub_0937210(job(b)) &&
        FindAdjacentPutdownProbes(&a,&b,&loc,&axis,&mid,&normal,span)) {
        mid.m = _mm_blend_ps(mid.m,loc.m_pos.m,2);
        p->target[2] = BoundFrame(Locator(mid.m,sub_0c6e230(normal,up,true).m),Unk_Binding());
        p->flags |= 0x20;
    }
    a.m_pProbes = next[0];
    b.m_pProbes = next[1];
    SetupPutdownDetectionProbes(&a,&b,&loc.m_pos,span);
}

// @func 0x00565480
void sub_0565480(void* storage, Character* player, Process* obj)
{
    if (!canPlace(obj)) return;
    auto p = (Placement*)storage;
    p->flags &= ~0x50;
    p->normal = zero;
    if ((p->flags&2) || slot<bool>(player,0x880) || slot<bool>(player,0x888)) return;
    Unk_CastProbe90 results[14] = {}, next[14] = {};
    auto& probe = p->probes[6];
    prepare(probe,results);
    Locator loc = world(player);
    float span = sub_02ce080(obj);
    if (sub_0937210(job(probe))) {
        Locator out(zero,identity);
        V552 ground, normal = zero, wall = zero;
        bool found = false;
        bool usable = sub_04f37b0(&probe,loc.m_pos,&out,&ground,&found,&normal,&wall);
        if (found) {
            p->normal = normal;
            p->wall = wall;
            p->flags |= 0x40;
        }
        if (usable && !g_15f5110[0x2d3]) {
            p->flags |= 0x10;
            Vec q = out.m_rot.m;
            float s = sinf(0.04363323f), c = cosf(0.04363323f);
            Vec rot = q*_mm_set1_ps(c) + Vec{-q[2],q[3],q[0],-q[1]}*_mm_set1_ps(s);
            out.m_pos.m -= forward(q)*_mm_set1_ps(0.1f);
            out.m_rot = rot;
            p->target[3] = BoundFrame(out,Unk_Binding());
            field<V552>(obj,0x560) = ground;
        }
    }
    probe.m_pProbes = next;
    sub_04f3020(&probe,&loc,span+0.15f);
}

// @func 0x00565870
void sub_0565870(void* storage, Character* player)
{
    auto p = (Placement*)storage;
    p->flags &= ~0x100;
    Locator loc = world(player);
    Unk_CatmullRom* curves[32];
    unsigned count = sub_07827b0(&g_1643670,world(player).m_pos,curves,32,0x6acee3fa,0,3.0f);
    Vec facing = forward(loc.m_rot.m);
    for (unsigned i=0; i<count; ++i) {
        V552 pos = world(player).m_pos;
        float splineParam=sub_0787b80(curves[i],&pos,-1,nullptr);
        auto param = sub_0786e20(curves[i],splineParam);
        Vec delta = sub_0786340(curves[i],param.m_segment,param.m_t).m-loc.m_pos.m;
        float dist = dot(delta,delta), limit = field<float>(g_15f5110,0x2a8);
        if (dist < limit*limit && dist > 1.e-30f && dot(delta,facing)>0) {
            p->flags |= 0x100;
            return;
        }
    }
}

// @func 0x00565ad0
void sub_0565ad0(void* storage, Character* player, Process* obj)
{
    if (!obj || !canPlace(obj)) return;
    sub_0564120(storage,player,obj);
    sub_0564fc0(storage,player,obj);
    sub_0565160(storage,player,obj);
    sub_0565480(storage,player,obj);
    sub_0565870(storage,player);
}


// @func 0x00565b60
int sub_0565b60(void* storage)
{
    uint16_t flags = field<uint16_t>(storage,0);
    if (flags&1) return 1;
    if (flags&4) return 2;
    if (flags&8) return 3;
    // The last test re-checks bits 0, 2 and 3 with bit 4 in one mask [V 0x565b81].
    return ((flags&0x1d)==0x10) ? 5 : 0;
}

// @func 0x00565ba0
BoundFrame sub_0565ba0(void* storage)
{
    auto p = (Placement*)storage;
    switch (sub_0565b60(p)) {
    case 1: return p->target[0];
    case 2:
    case 3: return p->target[1];
    case 5: return p->target[3];
    default: return BoundFrame();
    }
}

// @func 0x00565bf0
bool sub_0565bf0(void* storage, uint32_t* out)
{
    int type = sub_0565b60(storage);
    if (!type) return false;
    memcpy(out,sub_04b19f0(type),0x14);
    return true;
}

// @func 0x00565c60
void sub_0565c60(void* move, Character* player)
{
    auto& tmp = field<Unk_ProcessHandle>(player,0x1f50);
    save(tmp,resolve(field<Unk_ProcessHandle>(move,0x10)));
    ((Unk_14b9098*)move)->Unk_14b9098::vf_18(player);
    save(tmp,nullptr);
}

// @func 0x00565d40
void sub_0565d40(void* action, Character* player)
{
    sub_049a390(action,player);
    auto* target = field<void*>(player,0x11a0);
    if (field<int>(action,0x48) == 5)
        slot<void>(target,0xc0);
    else
        slot<void>(target,0xb8);
}

static void* carryMove(Process* obj)
{
    void* move = operator new(0x20);
    field<void**>(move,0) = vt_014bed98+2;
    field<bool>(move,8) = false;
    field<uint64_t>(move,0x18) = 0;
    save(field<Unk_ProcessHandle>(move,0x10),obj);
    return move;
}

static void initAction(void* storage, void* move, void* finish, void* update)
{
    new (storage) Unk_CommonAction((Unk_CommonMove*)move,(Unk_CommonFinishCondition*)finish,
                                  (Unk_CommonUpdate*)update);
}

// @func 0x00565d80
void sub_0565d80(void* action, uint32_t id, const BoundFrame* frame, Process* obj,
                 uint32_t type, float phase)
{
    auto update = (uint8_t*)operator new(0x140);
    field<void**>(update,0) = vt_014b5b38+2;
    sub_06fa6c0(update+0x10,id,2,*frame,0.6f,0.2f,0.6f,0,3,1);
    void* move = carryMove(obj);
    void* finish = operator new(0x18);
    sub_0497a30(finish,id);
    initAction(action,move,finish,update);
    field<void**>(action,0) = vt_014becb8+2;
    field<uint32_t>(action,0x48) = type;
    field<float>(action,0x4c) = phase;
    field<bool>(action,0x50) = false;
}

// @func 0x00565ee0
void sub_0565ee0(Unk_CommonAction* action, Character* player)
{
    action->Unk_CommonAction::vf_38(player);
    if (field<bool>(action,0x50)) return;
    auto layer = sub_09fad80(sub_07dcc00((NdGameObject*)player));
    if (sub_09fbd50(layer)->sub_09e2e50() > field<float>(action,0x4c)) {
        sub_084b110(field<int>(player,0x27d4),0x61374e23,false,1,-1);
        field<bool>(action,0x50) = true;
    }
}

// @func 0x00565f50
void sub_0565f50(void* action, uint32_t id, Process* obj, uint32_t type)
{
    void* move = carryMove(obj);
    void* finish = operator new(0x20);
    sub_0497ae0(finish,id,0.6f);
    initAction(action,move,finish,nullptr);
    field<void**>(action,0) = vt_014bed28+2;
    field<uint32_t>(action,0x48) = type;
    save(field<Unk_ProcessHandle>(action,0x50),obj);
}

// @func 0x00566070
void sub_0566070(Unk_CommonAction* action, Character* player)
{
    action->Unk_CommonAction::vf_38(player);
}

// @func 0x00566080
void sub_0566080(void* action, Character* player)
{
    sub_049a390(action,player);
    switch (field<uint32_t>(action,0x48)) {
    case 1: sendEvent(0x06bd1c46); break;
    case 2:
    case 3: sendEvent(0xe9f0af22); break;
    case 4: sendEvent(0x9cb8ceb1); break;
    case 5: sendEvent(0x012b7fb0); break;
    }
    if (!g_15f5110[0x2d2] || field<uint32_t>(action,0x48)!=4) return;
    NdGameObject* obj = sub_07dbfd0(resolveH(field<Unk_ProcessHandle>(action,0x50)));
    if (!obj) return;
    Vec q = obj->m_boundFrame.GetLocatorWs().m_rot.m;
    if (forward(q)[1] < 0) {
        q = obj->m_boundFrame.GetLocatorWs().m_rot.m;
        obj->sub_07cded0(Vec{-q[2],q[3],q[0],-q[1]});
    }
}

// [V] Two pairs of empty and deleting destructor slots, first member just ret.
// @func 0x00566400
void sub_0566400(void*) {}

// @func 0x00566410
void sub_0566410(void* p) { sub_0c81050(p); }

// @func 0x00566420
void sub_0566420(void*) {}

// @func 0x00566430
void sub_0566430(void* p) { sub_0c81050(p); }
