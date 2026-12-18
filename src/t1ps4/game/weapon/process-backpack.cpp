// t1ps4/src/game/weapon/process-backpack.cpp, TU 678, 0x6ab400..0x6ae785.
// 28 functions, reconstructed by gp10. Assert path in Init and UpdateRoot.
// [V] Type and state names from registration at 0x6ae6d0. [I] member roles.
#include "unk/game-backpack.h"
#include <stdio.h>
using Unk_Pickup::at;
using Unk_Pickup::slot;
using Unk_Pickup::resolve;
#define PACK_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/weapon/process-backpack.cpp"

class Unk_14d29d0 : public Unk_GameInteractControl {
public:
    I32 vf_08(const void*, Unk_ProcessHandleRec*, U32) override;
    void vf_10(Process*, Process*, bool) override;
    void vf_28(Process*, Process*, bool, bool) override;
    void vf_60(const void*, const void*, bool, bool) override;
    ~Unk_14d29d0() override;
};

class ProcessBackPack : public NdMultiAttachable {
public:
    class Active;
    I32 field_6c0;
    U32 field_6c4;
    float field_6c8, field_6cc;
    BoundFrame field_6d0;
    U8 field_730, pad_731[0xf];
    BoundFrame field_740;
    Unk_Vec4 field_7a0, field_7b0, field_7c0;
    U8 field_7d0, pad_7d1[0xf];
    Locator field_7e0, field_800;
    Unk_14d29d0 control;
    U8 pad_888[0x18];

    ProcessBackPack() : field_7c0(_mm_setzero_ps()) {}
    Process* holder() const { return Unk_ProcessFromHandle(field_3e0, field_3e8); }
    ~ProcessBackPack() override;
    void vf_58() override;
    I32 vf_60(Unk_ProcessSpawnInfo*) override;
    void vf_78(Unk_Event*) override;
    U64 vf_1e8() override;
    void vf_348() override;
    U32 vf_4c8() override;
    U32 vf_4f0() override;
    U32 vf_4f8(U64) override;
    U64 vf_500() override;
    U32 vf_508() override;
    void vf_668() override;
};
static_assert(sizeof(ProcessBackPack) == 0x8a0, "backpack allocation");
static_assert(offsetof(ProcessBackPack, control) == 0x820, "backpack control");

class ProcessBackPack::Active : public NdAttachableObject::Active {
public:
    ~Active() override;
    void Update() override;
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord*, void*);
};

// @func 0x006ab400
Unk_ProcessStateObj* ProcessBackPack::Active::StateFactory(const Unk_StateRecord* rec, void*)
{
    auto p = new Active;
    p->m_pRecord = rec;
    return p;
}

// @func 0x006ab430
void ProcessBackPack::vf_58() { sub_0a802a0(this, &g_160fd88); }

// @func 0x006ab440
void* ProcessBackPack_Factory(void*, void* p)
{
    if (!p)
        p = ::operator new(sizeof(ProcessBackPack));
    return new(p) ProcessBackPack;
}

// @func 0x006ab4c0
ProcessBackPack* sub_06ab4c0(Process* p)
{
    return p && Unk_TypeRecordIsA(p->field_38, &g_160fda8) ? (ProcessBackPack*)p : nullptr;
}

// @func 0x006ab500
const ProcessBackPack* sub_06ab500(const Process* p)
{
    return p && Unk_TypeRecordIsA(p->field_38, &g_160fda8) ? (const ProcessBackPack*)p : nullptr;
}

// @func 0x006ab540
void sub_06ab540() {}  // single ret

static Unk_InvStore* sourceStore(Character* p)
{
    void* host = at<void*>(at<void*>(p, 0x610), 8);
    return slot<Unk_InvStore*>(at<void*>(host, 0xb0), 0x108);
}

// @func 0x006ab550
I32 Unk_14d29d0::vf_08(const void* obj, Unk_ProcessHandleRec* rec, U32 id)
{
    auto self = sub_06ab500((const Process*)obj);
    RECON_ASSERT(self, "pSelf", PACK_FILE, "DetermineAvailability", 482);
    auto player = sub_049c950(Unk_ProcessFromHandle(rec, id));
    auto npc = sub_0095ba0(self->holder());
    if (!player || !npc)
        return -1;
    auto src = sourceStore(npc);
    auto dst = slot<Unk_InvStore*>(at<void*>(player, 0x11c0), 0x1a0);
    return sub_0089eb0(src, dst) ? 1 : -1;
}

// @func 0x006ab720
void Unk_14d29d0::vf_60(const void* a, const void* b, bool, bool d)
{
    vf_b8(a, b, d, 1, false);
}

// @func 0x006ab740
void Unk_14d29d0::vf_28(Process* obj, Process* who, bool, bool)
{
    auto loc = ((NdLocatableObject*)obj)->m_boundFrame.GetLocatorWs();
    auto rec = obj ? obj->m_pHandle : nullptr;
    auto id = obj ? obj->field_8c : 0;
    auto other = who ? who->m_pHandle : nullptr;
    auto pid = who ? who->field_8c : 0;
    // Q14: pack the locator and each invalid argument in its own stack slot before the reply.
    Unk_BoxedValue pos, param1, param2, param3, result;
    pos.m_type = 12;
    sub_0becb40((void**)&pos.m_value, &loc);
    param1.m_type = 0;
    param1.m_value = 0;
    param2.m_type = 0;
    param2.m_value = 0;
    param3.m_type = 0;
    param3.m_value = 0;
    sub_0a71ca0(&result, rec, id, 0x4825a9f1, other, pid,
                &pos, &param1, &param2, &param3);
}

// @func 0x006ab850
void Unk_14d29d0::vf_10(Process* obj, Process* who, bool)
{
    auto self = sub_06ab4c0(obj);
    RECON_ASSERT(self, "pSelf", PACK_FILE, "OnInteract", 511);
    auto player = sub_049c950(who);
    auto npc = sub_0095ba0(self->holder());
    if (player && npc) {
        Unk_InvTransfer items[16];
        auto src = sourceStore(npc);
        auto dst = slot<Unk_InvStore*>(at<void*>(player, 0x11c0), 0x1a0);
        auto n = sub_0089d70(src, dst, items, 16);
        for (U32 i = 0; i < n; ++i)
            sub_04f5070(g_15eed78, items[i].m_amount, 0x888f6b5, items[i].m_id);
    }
}

// @func 0x006ab9f0 sym=_ZN15ProcessBackPackD2Ev
// @func 0x006aba30 sym=_ZN15ProcessBackPackD0Ev
ProcessBackPack::~ProcessBackPack() {}

// @func 0x006aba70
I32 ProcessBackPack::vf_60(Unk_ProcessSpawnInfo* info)
{
    I32 result = NdMultiAttachable::vf_60(info);
    if (result > 0) {
        auto error = sub_0c86840(&result);
        sub_0a7f2f0(this, "Failed to spawn backpack -- please 'bl game' this level.", error, error);
        return result;
    }
    EnableAsyncUpdate(sub_07dcc00(this), 16);
    if (vf_658()) {
        vf_260();
        sub_0bedc00("Backpack '%s' has rigid body collision (not supported)!\n", "");
        return 0xcf10002;
    }
    alignas(16) U8 params[0x80];
    __builtin_memset(params, 0, 0x3c);
    __builtin_memset(params + 0x40, 0, 0x10);
    at<float>(params, 0x50) = 1.f;
    at<float>(params, 0x54) = -1.f;
    at<U32>(params, 0x58) = 0x01000100;
    params[0x5c] = 0;
    __builtin_memset(params + 0x60, 0, 0x10);
    params[0x70] = 1;
    at<U32>(params, 0x74) = at<U32>(params, 0x78) = 0;
    at<U32>(params, 0x10) = 8;
    at<Process*>(params, 0) = this;
    vf_380((U64)params);
    at<U8>(this, 0x6a0) = 1;
    auto parent = holder();
    if (parent && !(field_54c & 0x80)) {
        char name[32];
        snprintf(name, sizeof(name), "ProcessBackPack (%s)", parent->vf_30());
        sub_0a6ef30(this, name);
    }
    RECON_ASSERT(sub_07e05f0(this), "GetAttachSystem()", PACK_FILE, "Init", 124);
    sub_0a04e30((Unk_AttachSystem*)sub_07e05f0(this), 2);
    auto sys = (Unk_AttachSystem*)sub_07e05f0(this);
    Unk_AttachPointSpec a(0x35fb1cb6, sub_07e00e0(this, 0x0fe05ce1));
    sub_0a05200(sys, &a);
    sys = (Unk_AttachSystem*)sub_07e05f0(this);
    Unk_AttachPointSpec b(0x4f62cd9d, sub_07e00e0(this, 0x2388a9a5));
    sub_0a05200(sys, &b);
    auto data = at<Unk_AnimData*>(sub_07dcc00(this), 0x18);
    auto other = (Unk_AnimData*)sub_07dea90(holder());
    at<I32>(this, 0x6a4) = data->FindJointIndex(0x0fe05ce1);
    at<I32>(this, 0x6a8) = data->FindJointIndex(0x93a13e31);
    at<I32>(this, 0x6ac) = data->FindJointIndex(0x7e084c6c);
    at<I32>(this, 0x6b0) = other->FindJointIndex(0xabe8fb6b);
    at<I32>(this, 0x6b4) = other->FindJointIndex(0xb5afab6e);
    at<I32>(this, 0x6b8) = other->FindJointIndex(0xa26ac005);
    field_730 = 0;
    field_6c8 = field_6cc = 0.f;
    at<I32>(this, 0x6bc) = field_6c0 = -1;
    field_7e0.m_rot.m = field_800.m_rot.m = _mm_setr_ps(0,0,0,1);
    field_7e0.m_pos.m = field_800.m_pos.m = _mm_setzero_ps();
    field_7d0 = 0;
    control.vf_b0(this, info, 0x14589b89, false, false);
    field_6c4 = parent ? ((NdGameObject*)parent)->vf_4c8() : NdGameObject::vf_4c8();
    return result;
}

// @func 0x006abf50
void ProcessBackPack::vf_78(Unk_Event* event)
{
    if (event->m_message == 0xc67dabf7) {
        field_6cc = 0.f;
        return;
    }
    NdMultiAttachable::vf_78(event);
}

// @func 0x006abf70
U64 ProcessBackPack::vf_1e8() { return (U64)&control; }

namespace {
using V = Unk_Vec4;
inline __m128 splat(float x) { return _mm_set1_ps(x); }
inline __m128 yAxis() { return _mm_setr_ps(0,1,0,0); }
inline __m128 zAxis() { return _mm_setr_ps(0,0,1,0); }
inline __m128 unit3(__m128 v, __m128 fallback = yAxis())
{
    return UnkV_NormalizeOr(v, UnkV_Dot3(v, v), fallback);
}

inline __m128 right(__m128 q)
{
    auto x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    auto a = _mm_unpackhi_ps(_mm_setzero_ps() - (y*y + z*z), x*z - w*y);
    auto b = _mm_unpackhi_ps(a, x*y + w*z);
    return (b + b) + _mm_set_ss(1.f);
}

inline __m128 up(__m128 q)
{
    auto x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    auto a = _mm_unpackhi_ps(x*y - w*z, y*z + w*x);
    auto b = _mm_unpackhi_ps(a, _mm_setzero_ps() - (x*x + z*z));
    return (b + b) + yAxis();
}

inline __m128 forward(__m128 q)
{
    auto x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    auto a = _mm_unpackhi_ps(x*z + w*y, _mm_setzero_ps() - (x*x + y*y));
    auto b = _mm_unpackhi_ps(a, y*z - w*x);
    return (b + b) + zAxis();
}

inline __m128 pos(BoundFrame& frame) { return frame.GetLocatorWs().m_pos.m; }
inline __m128 rot(BoundFrame& frame) { return frame.GetLocatorWs().m_rot.m; }

inline float approach(float a, float b, float step)
{
    float s = step > 0.f ? step : 0.f;
    float d = b - a;
    return a + (d < 0.f ? (d > -s ? d : -s) : (d < s ? d : s));
}

inline Locator mixPose(const Locator& a, const Locator& b, float t)
{
    auto w = splat(t);
    return Locator(a.m_pos.m + w * (b.m_pos.m - a.m_pos.m), sub_0cd19b0(a.m_rot, b.m_rot, w).m);
}

inline Locator relativePose(const Locator& base, const V* joint)
{
    return Locator(UnkQ_InvRotate(base.m_rot.m, joint[0].m - base.m_pos.m),
                   UnkQ_Mul(UnkQ_Conj(base.m_rot.m), joint[1].m));
}

inline Locator worldPose(const Locator& base, const Locator& local)
{
    return Locator(base.m_pos.m + UnkQ_Rotate(base.m_rot.m, local.m_pos.m),
                   UnkQ_Mul(base.m_rot.m, local.m_rot.m));
}

inline void storeJoint(ProcessBackPack* pack, Unk_AnimDataSub28* cache, int offset,
                       const Locator& loc, int line)
{
    I32 index = at<I32>(pack, offset);
    auto root = ((NdLocatableObject*)pack->holder())->m_boundFrame.GetLocatorWs();
    Unk_AnimJointSqt params;
    sub_09dd2d0(cache, &params, index, &loc, &root);
    __m128 mask = _mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
    auto q = params.m_rot.m;
    RECON_ASSERT(!_mm_movemask_ps(_mm_cmpeq_ps(_mm_and_ps(q, mask), mask)),
                 "IsFinite(params.m_quat)", PACK_FILE, "PostAnimBlending_Async", line);
    if (!sub_0c6e5d0(params.m_rot)) {
        q = params.m_rot.m;
        params.m_rot.m = q * UnkV_RsqrtNR(UnkV_Dot4(q,q));
    }
    sub_09f7160(cache, at<I32>(pack, offset), (const Unk_AnimJointXform*)&params);
}
}

// @func 0x006abf80
void ProcessBackPack::vf_348()
{
    NdMultiAttachable::vf_348();
    auto character = (Character*)sub_07be670(holder());
    auto player = sub_049c950(character);
    if (!character)
        return;

    bool hidden = sub_0ad0150((IDrawControl*)sub_07e0050(this), -1);
    auto data = at<Unk_AnimData*>(sub_07dcc00(this), 0x18);
    auto other = (Unk_AnimData*)sub_07dea90(holder());
    auto jointFrame = [this](Unk_AnimData* anim, I32 index) {
        auto loc = sub_09f6bc0(&anim->m_28, index);
        return BoundFrame(loc, ((NdLocatableObject*)holder())->sub_07cdf80());
    };
    BoundFrame a = jointFrame(other, at<I32>(this, 0x6b0));
    BoundFrame b = jointFrame(other, at<I32>(this, 0x6b4));
    BoundFrame c = jointFrame(other, at<I32>(this, 0x6b8));
    BoundFrame first = jointFrame(data, at<I32>(this, 0x6a4));
    BoundFrame second = jointFrame(data, at<I32>(this, 0x6a8));
    BoundFrame third = jointFrame(data, at<I32>(this, 0x6ac));
    first.GetLocatorWs();
    second.GetLocatorWs();

    // A one-frame delay precedes caching poses from the player's other object.
    auto linked = player ? (NdGameObject*)resolve(player, 0xff8) : nullptr;
    auto& joint = at<I32>(this, 0x6bc);
    if (!linked) {
        field_7d0 = 0;
        joint = field_6c0 = -1;
        field_6cc = hidden ? 0.f : approach(field_6cc, 0.f, GetProcessDeltaTime());
    } else if (!field_7d0) {
        field_7d0 = 1;
    } else {
        if (joint == -1 || field_6c0 == -1) {
            bool alt = sub_049e590(player);
            joint = ((Unk_AnimData*)sub_07dea90(linked))->FindJointIndex(alt ? 0xe99ecd59 : 0x0fe05ce1);
            field_6c0 = ((Unk_AnimData*)sub_07dea90(linked))->FindJointIndex(alt ? 0xfe5ba632 : 0x93a13e31);
        }
        field_6cc = hidden ? 1.f : approach(field_6cc, 1.f, GetProcessDeltaTime() * 4.f);
        auto linkedData = at<Unk_AnimData*>(sub_07dcc00(linked), 0x18);
        auto base = b.GetLocatorWs();
        field_7e0 = relativePose(base, sub_09f6a80(&linkedData->m_28, (U32)joint));
        base = b.GetLocatorWs();
        field_800 = relativePose(base, sub_09f6a80(&linkedData->m_28, (U32)field_6c0));
    }

    bool active = character->vf_670() && !character->vf_6c8() && !(character->field_494 & 1);
    field_6c8 = approach(field_6c8, active ? 1.f : 0.f, GetProcessDeltaTime());
    auto camera = sub_0748060(0);
    if (at<U8>(camera, 0x113) || at<U8>(camera, 0x114) || at<U8>(camera, 0x112))
        field_6c8 = 0.f;

    auto qb = rot(b);
    auto ay = up(rot(a));
    auto qc = rot(c);
    auto pc = pos(c);
    auto axis = unit3(pc - pos(b));
    if (!field_730) {
        field_6d0 = a;
        field_740.sub_0a7c000(pos(field_6d0) + _mm_setr_ps(0,-.7f,0,-.7f));
        field_7a0.m = field_7b0.m = field_7c0.m = _mm_setzero_ps();
        field_730 = 1;
    }

    // Damped motion of the frame origin, followed by a constrained 0.7-unit segment.
    float dt = GetProcessDeltaTime();
    auto current = pos(a);
    auto delta = current - pos(field_6d0);
    auto step = splat(dt);
    if (dt > 0.f) {
        float x = dt * 10.f;
        auto decay = splat(1.f / (1.f + x + x*(x*.48f) + x*(x*(x*.235f))));
        auto target = delta * UnkV_RecipNR(step);
        auto diff = field_7b0.m - target;
        auto accel = step * (field_7c0.m + diff * splat(10.f));
        field_7c0.m = decay * (field_7c0.m - accel * splat(10.f));
        field_7b0.m = target + decay * (diff + accel);
    }
    auto end = pos(field_740);
    auto start = pos(field_6d0);
    __m128 dir;
    if (dt > 0.f) {
        auto by = up(qb);
        auto cx = right(qc);
        auto shift = delta - step * field_7b0.m;
        auto projected = by * UnkV_Dot3(by, shift);
        auto offset = projected + (shift - projected) * splat(.1f);
        field_7a0.m += _mm_setr_ps(0, -17.f*dt, 0, -17.f*dt);
        field_740.sub_0a7c000(step * field_7a0.m + pos(field_740));
        field_740.sub_0a7c000(pos(field_740) - offset);
        end = pos(field_740);
        dir = unit3(end - pos(field_6d0));
        auto dot = UnkV_Dot3(cx, dir);
        dir = dir - cx * dot + cx * _mm_min_ps(_mm_max_ps(dot, splat(-.2f)), splat(.2f));
        dir -= ay * _mm_min_ps(_mm_setzero_ps(), UnkV_Dot3(ay, dir));
        dot = UnkV_Dot3(axis, dir);
        if (_mm_cvtss_f32(dot) < 0.f)
            dir -= axis * dot;
        dir = unit3(dir);
        field_740.sub_0a7c000(dir * splat(.7f) + pos(field_6d0));
        auto velocity = field_7a0.m - dir * UnkV_Dot3(dir, field_7a0.m);
        float k = 1.f - (dt * 4.f < 1.f ? dt * 4.f : 1.f);
        field_7a0.m = _mm_permute_ps(velocity * _mm_setr_ps(k,1,k,1), 0x64);
    } else {
        dir = unit3(end - start);
    }

    auto zero = _mm_setzero_ps();
    auto negY = zero - up(rot(b));
    auto rest = sub_0c6e230(negY, forward(rot(b)), true);
    negY = zero - up(rot(b));
    auto down = zero - dir;
    auto tangent = unit3(negY - down * UnkV_Dot3(down, negY), zAxis());
    auto swing = sub_0c6e230(tangent, down, true);
    auto rotation = sub_0cd19b0(rest, swing, splat(.5f));
    auto cz = forward(rot(c));
    auto sy = up(swing.m);
    auto start2 = pos(second);
    auto span = start2 - pos(first);
    auto length = UnkV_SafeSqrt(UnkV_Dot3(span, span));
    auto start3 = pos(third);
    auto along = unit3(start3 - pos(first));
    auto endPose = second.GetLocatorWs();
    auto rootPose = first.GetLocatorWs();
    endPose.m_pos.m = length * along + pos(first);
    rootPose.m_rot = sub_0c6e230(forward(rot(first)), zero - along, true);
    endPose.m_rot.m = rot(first);
    second.SetLocatorWs(mixPose(second.GetLocatorWs(), endPose, field_6c8));
    first.SetLocatorWs(mixPose(first.GetLocatorWs(), rootPose, field_6c8));

    float y = character->vf_6f8();
    float z = character->vf_700();
    auto origin = splat(z) * cz + pos(b) - sy * splat(.08f);
    origin = splat(y) * ay + (forward(rot(b)) * splat(-.04f) + origin);
    auto firstPose = mixPose(first.GetLocatorWs(), Locator(origin, rotation.m), field_6c8);
    firstPose = mixPose(firstPose, worldPose(b.GetLocatorWs(), field_7e0), field_6cc);
    storeJoint(this, &data->m_28, 0x6a4, firstPose, 369);
    auto secondPos = firstPose.m_pos.m - up(firstPose.m_rot.m) * length;
    auto secondRot = sub_0cd19b0(rest, swing, splat(1.f));
    auto secondPose = mixPose(second.GetLocatorWs(), Locator(secondPos, secondRot.m), field_6c8);
    secondPose = mixPose(secondPose, worldPose(b.GetLocatorWs(), field_800), field_6cc);
    storeJoint(this, &data->m_28, 0x6a8, secondPose, 382);
    field_6d0 = a;
}

// @func 0x006ae3b0
U32 ProcessBackPack::vf_4c8() { return field_6c4; }

// @func 0x006ae3c0
U32 ProcessBackPack::vf_4f0() { return 1; }

// @func 0x006ae3d0
U32 ProcessBackPack::vf_4f8(U64) { return 0; }

// @func 0x006ae3e0
U64 ProcessBackPack::vf_500()
{
    if (g_15dee08[0x32])
        sub_0380350(g_1598730, this, holder());
    // UNRESOLVED: this override has no defined return. As in PlayerBase::vf_500,
    // accommodate the inherited U64 signature despite the void tail call.
    return 0;
}

// @func 0x006ae490
U32 ProcessBackPack::vf_508() { return 1; }

// @func 0x006ae4a0
void ProcessBackPack::vf_668()
{
    m_boundFrame.GetLocatorWs();
    if (auto parent = (NdLocatableObject*)holder()) {
        auto loc = parent->m_boundFrame.GetLocatorWs();
        auto mask = _mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
        auto finite = [mask](__m128 v) {
            return !_mm_movemask_ps(_mm_cmpeq_ps(_mm_and_ps(v, mask), mask));
        };
        RECON_ASSERT(finite(_mm_permute_ps(loc.m_pos.m, 0xa4)) && finite(loc.m_rot.m),
                     "IsFinite(loc)", PACK_FILE, "UpdateRoot", 406);
        RECON_ASSERT(sub_0c6e5d0(loc.m_rot), "IsNormal(loc.GetRotation())", PACK_FILE, "UpdateRoot", 407);
        sub_07cdd90(loc);
    }
    m_boundFrame.GetLocatorWs();
}

// @func 0x006ae640 sym=_ZN11Unk_14d29d0D2Ev
// @func 0x006ae650 sym=_ZN11Unk_14d29d0D0Ev
Unk_14d29d0::~Unk_14d29d0() {}

// @func 0x006ae670 sym=_ZN15ProcessBackPack6ActiveD2Ev
// @func 0x006ae680 sym=_ZN15ProcessBackPack6ActiveD0Ev
ProcessBackPack::Active::~Active() {}

// @func 0x006ae6a0
void ProcessBackPack::Active::Update()
{
    ((ProcessBackPack*)m_pOwner)->control.vf_20(m_pOwner);
    sub_07d7030(this);
}

// @func 0x006ae6d0
void sub_06ae6d0()
{
    auto name = "ProcessBackPack";
    g_160fd80 = 0;
    sub_001b9a0(&g_160fd88, name, "Active", ProcessBackPack::Active::StateFactory,
                 StringToStringId("Active", true), 6);
    auto id = StringToStringId(name, true);
    sub_0beb8e0(&g_160fda8, (void*)name, id, ProcessBackPack_Factory, 0x10000,
                 StringToStringId("NdMultiAttachable", true));
    __cxa_atexit((void(*)(void*))sub_0bebaa0, &g_160fda8, g_1520448);
}
