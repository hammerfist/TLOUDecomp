#include <string.h>
// TU 813. Additional NdAttachableObject methods and its Active state update.
#include "unk/attachable-update.h"

static inline void PlayAttached(Unk_AnimSimpleLayer* layer, U32 id)
{
    Unk_AnimSimplePlayParams params;
    sub_09e1050(layer, id, &params);
}

static inline __m128 LimitDetachVelocity(__m128 v)
{
    const __m128 limit = _mm_set1_ps(3);
    __m128 flat = _mm_blend_ps(v, _mm_setzero_ps(), 2);
    __m128 sq = UnkV_Dot3(flat, flat);
    if (UnkV_AllTrue(_mm_cmpgt_ps(UnkV_SafeSqrt(sq), limit))) {
        flat = _mm_mul_ps(_mm_mul_ps(flat, UnkV_RsqrtNR(sq)), limit);
        v = _mm_permute_ps(_mm_blend_ps(flat, v, 2), 0x64);
    }
    sq = UnkV_Dot3(v, v);
    if (_mm_cvtss_f32(UnkV_SafeSqrt(sq)) > 3) {
        v = _mm_mul_ps(_mm_mul_ps(v, UnkV_RsqrtNR(sq)), limit);
        __m128 y = _mm_max_ps(UnkV_Splat1(v), _mm_set1_ps(-2));
        v = _mm_blend_ps(v, _mm_min_ps(y, _mm_set1_ps(10.5f)), 2);
    }
    return v;
}

static inline Unk_Mat44 AttachTransform(const Locator& loc)
{
    Unk_Mat44 m;
    __m128 q = loc.m_rot.m;
    __m128 twice = _mm_add_ps(q, q);
    __m128 yzx = _mm_permute_ps(q, 9), zxy = _mm_permute_ps(q, 0x12);
    __m128 w = UnkV_Splat3(twice), sq = _mm_mul_ps(q, twice);
    __m128 a = _mm_sub_ps(_mm_sub_ps(_mm_set1_ps(1), _mm_permute_ps(sq, 9)),
                          _mm_permute_ps(sq, 0x12));
    __m128 b = _mm_add_ps(_mm_mul_ps(zxy, twice), _mm_mul_ps(yzx, w));
    __m128 c = _mm_sub_ps(_mm_mul_ps(yzx, twice), _mm_mul_ps(zxy, w));
    a = _mm_blend_ps(a, _mm_setzero_ps(), 8);
    b = _mm_blend_ps(b, _mm_setzero_ps(), 8);
    c = _mm_blend_ps(c, _mm_setzero_ps(), 8);
    m.row[0].m = _mm_blend_ps(_mm_blend_ps(b, a, 1), c, 4);
    m.row[1].m = _mm_blend_ps(_mm_blend_ps(a, c, 1), b, 4);
    m.row[2].m = _mm_blend_ps(_mm_blend_ps(c, b, 1), a, 4);
    m.row[3].m = _mm_blend_ps(loc.m_pos.m, _mm_set1_ps(1), 8);
    return m;
}

static inline bool SkipAttachBody()
{
    if (!g_1524a70.field_10 || !g_1524a70.field_10[0x32])
        return false;
    void* gate = *(void**)((U8*)&g_1524a70 + 0x98);
    using Query = bool (*)(void*);
    return gate && (**(Query**)gate)(gate);
}

static inline void SetBodyFlags(RigidBody* b)
{
    sub_08e9780(b);
    ((U8*)b)[0xaf] &= ~2;
    sub_08e9790(b);
}

static inline __m128 UnitRotation(__m128 q)
{
    return _mm_mul_ps(q, UnkV_RsqrtNR(UnkV_Dot4(q, q)));
}

static inline __m128 AttachForward(__m128 q)
{
    return UnkQ_Rotate(q, _mm_setr_ps(0, 0, 1, 0));
}

static inline __m128 AttachTip(__m128 q)
{
    return _mm_mul_ps(AttachForward(q), _mm_set1_ps(0.4f));
}

static inline float AttachDot(__m128 a, __m128 b)
{
    return _mm_cvtss_f32(UnkV_Dot3(a, b));
}

// [V] RigidBody +0x40 -> +0x20, slots 0x20 and 0x48. [I] Shape support point.
static inline bool AttachSupport(RigidBody* body, __m128 direction, bool opposite, __m128& point)
{
    void* shape = *(void**)(*(U8**)((U8*)body + 0x40) + 0x20);
    using Check = bool (*)(void*);
    using Support = void (*)(void*, const Unk_Vec4*, Unk_Vec4*);
    if (!(*(Check*)(*(U8**)shape + 0x20))(shape))
        return false;
    auto* pose = (const Locator*)body;
    Unk_Vec4 local(UnkQ_InvRotate(pose->m_rot.m, direction)), result;
    if (opposite)
        local.m = UnkQ_Conj(local.m);
    (*(Support*)(*(U8**)shape + 0x48))(shape, &local, &result);
    point = _mm_add_ps(UnkQ_Rotate(pose->m_rot.m, result.m), pose->m_pos.m);
    return true;
}

static inline void StartDropProbe(NdAttachableObject* o, const Unk_Vec4& start)
{
    auto* body = (RigidBody*)o->field_510;
    __m128 d = _mm_sub_ps(sub_0a6cc10(body).m, start.m);
    float length = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d, d)));
    if (!(length > 0))
        return;
    __m128 axis = _mm_mul_ps(d, _mm_set1_ps(1.0f / length));
    __m128 support;
    float extent = length + 0.03f;
    if (AttachSupport(body, axis, false, support))
        extent = AttachDot(_mm_sub_ps(support, start.m), axis);
    sub_0929d40("", 0, "");
    Unk_Vec4 direction(_mm_mul_ps(_mm_set1_ps(extent), axis));
    Unk_ProbeFilter28 filter = {};
    filter.m_layers = 0x10001a;
    filter.field_10 = *(void**)((U8*)o + 0x78);
    filter.field_18 = *(U32*)((U8*)o + 0x8c);
    sub_0929e30((Unk_CastJob*)&o->field_5c0, &start, &direction, &filter, 0x20, 1);
}

static inline void ResolveDropProbe(NdAttachableObject* o, const Unk_CastProbe90& hit)
{
    auto* body = (RigidBody*)o->field_510;
    __m128 normal = hit.field_50.m, support;
    float radius = 0.03f;
    if (AttachSupport(body, normal, true, support)) {
        float depth = AttachDot(normal, _mm_sub_ps(sub_0a6cc10(body).m, support));
        radius = depth > 0.2f ? 0.2f : depth;
    }
    __m128 sq = UnkV_Dot3(hit.m_dir.m, hit.m_dir.m);
    __m128 unit = _mm_mul_ps(hit.m_dir.m, UnkV_RsqrtNR(sq));
    float dot = AttachDot(normal, unit);
    __m128 offset;
    if (dot > -0.01f) {
        offset = _mm_mul_ps(normal, _mm_set1_ps(radius));
    } else {
        __m128 lower = _mm_sub_ps(_mm_setzero_ps(), UnkV_SafeSqrt(sq));
        offset = _mm_mul_ps(unit, _mm_max_ps(_mm_set1_ps(radius / dot), lower));
    }
    __m128 target = _mm_add_ps(offset, hit.field_40.m);
    if (!(AttachDot(_mm_sub_ps(target, sub_0a6cc10(body).m), normal) > 0))
        return;
    if (auto* platform = o->sub_07cdf20()) {
        auto* poses = (const Locator*)platform;
        __m128 local = UnkQ_InvRotate(poses[1].m_rot.m, _mm_sub_ps(target, poses[1].m_pos.m));
        target = _mm_add_ps(UnkQ_Rotate(poses[0].m_rot.m, local), poses[0].m_pos.m);
    }
    __m128 delta = _mm_sub_ps(target, sub_0a6cc10(body).m);
    Locator pose = sub_090b000(body);
    Unk_Vec4 adjusted(_mm_add_ps(delta, pose.m_pos.m));
    sub_0c84610(6);
    sub_0c84a70("A dropped weapon has been depenetrated\n");
    o->field_430.GetLocatorWs();
    o->field_430.GetLocatorWs();
    o->field_430.sub_0a7c000(adjusted);
    pose.m_pos = adjusted;
    sub_090b4b0((RigidBody*)o->field_510, &pose);
    auto velocity = sub_07e5a40(o);
    Unk_Vec4 zero(_mm_setzero_ps());
    sub_0909b90((RigidBody*)o->field_510, &velocity, &zero);
    _mm_storeu_ps((float*)o->field_4a0, velocity.m);
}

// @func 0x007d3e80
I32 NdAttachableObject::vf_60(Unk_ProcessSpawnInfo* info)
{
    field_54c &= ~0x100;
    auto* args = (const U8*)info->field_28;
    if (!args)
        return 0xcf10002;
    auto holder = [args]() {
        return (NdGameObject*)Unk_ProcessFromHandle(*(Unk_ProcessHandleRec* const*)(args + 0x40),
                                                    *(const U32*)(args + 0x48));
    };
    sub_07d47f0(holder(), g_115ae20.m_value);
    field_4d8 = nullptr;
    field_4e0 = 0;
    Locator& offset = *(Locator*)((U8*)this + 0x3f0);
    memcpy(&offset, args + 0x20, sizeof(Locator));
    field_3d0 = *(const U32*)(args + 0x50);
    field_548 = -1;
    field_508 = 0;
    memset(field_4a0, 0, 0x31);
    Locator initial;
    memcpy(&initial, args, sizeof(initial));
    sub_07cdd90(initial);
    I32 result = NdDrawableObject::vf_60(info);
    if (result > 0)
        return result;
    if (args[0x65] == g_115ae20.m_value) {
        U8 slot = sub_07d4ae0(*(const U32*)(args + 0x58)).m_value;
        sub_07d47f0(holder(), slot);
    } else {
        auto* parent = holder();
        sub_07d47f0(parent, args[0x65]);
    }
    field_54c = (field_54c & ~0xb) | (field_544 != g_115ae20.m_value) | (args[0x62] << 1);
    field_500 = 0;
    field_4d4 = *(const U32*)(sub_0a74fc0() + 0x10);
    field_54c &= ~0x20;
    Unk_ScriptPointer map = {nullptr, -1, *(const U32*)(args + 0x70), nullptr};
    sub_002e8f0(&map);
    *(Unk_ScriptPointer*)&field_4e8 = map;
    field_54c &= ~0x280;
    if (U32 id = *(const U32*)(args + 0x54))
        sub_0a802f0(this, id);
    if (U32 id = *(const U32*)(args + 0x5c)) {
        field_548 = sub_07e00e0(this, id);
        if (field_548 == -1) {
            vf_260();
            sub_0bedd70("Attachable %s has no joint named %s.", "", "");
        }
    }
    ChangeParentProcess(info->field_10 ? info->field_10 : g_1769bb0.field_f8);
    const char* path = "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/nd-attachable-object.cpp";
    Unk_Vec4 rotation = offset.m_rot;
    RECON_ASSERT(sub_0c6e5d0(rotation), "IsNormal(m_parentAttachOffset.Rot())", path, "Init", 189);
    RECON_ASSERT(sub_07dcc00(this), "GetAnimControl()", path, "Init", 190);
    bool skip = SkipAttachBody();
    field_510 = nullptr;
    if (!skip && !args[0x63] && sub_07e4900(this)) {
        alignas(16) U8 params[0x80] = {};
        *(U32*)(params + 0x10) = 8;
        *(float*)(params + 0x50) = 1;
        *(float*)(params + 0x54) = -1;
        params[0x59] = params[0x5b] = params[0x70] = 1;
        if (vf_380((U64)params) == 0) {
            if (!(field_54c & 0x40))
                sub_091dc00((Composite939*)field_210, &field_550);
            U32 joint = sub_091e340((Composite939*)field_210, 0x19d64d2a);
            field_510 = *(U8**)((U8*)field_210 + 0x48) + (joint == ~0u ? 0 : joint) * 0x120ull;
        }
    }
    if (field_510 && field_210) {
        sub_091dd60(field_210, 8);
        sub_091e140((Composite939*)field_210, 0);
        sub_0908d70((RigidBody*)field_510, 2);
        *(U16*)((U8*)field_510 + 0x104) &= ~3;
        sub_090bd60((RigidBody*)field_510, false);
        sub_09094f0((RigidBody*)field_510, true);
        SetBodyFlags((RigidBody*)field_510);
        auto* body = (RigidBody*)field_510;
        sub_08e9780(body);
        U32& flags = *(U32*)((U8*)body + 0xac);
        flags = (flags & 0xff83ffdf) | 0x100020;
        sub_0909190(body);
        sub_08e9790(body);
    }
    vf_668();
    auto* data = (Unk_AnimData*)sub_07dea90(this);
    data->SetTransform(AttachTransform(m_boundFrame.GetLocatorWs()));
    field_54c &= ~0x10;
    if (auto* draw = sub_07e0050(this)) {
        sub_0ad0930(draw, 0x8200);
        if (args[0x61]) {
            sub_0acf840(draw, 0);
            sub_0acf840(draw, 1);
            field_4d4 = *(const U32*)(sub_0a74fc0() + 0x10);
            vf_678();
        }
        if (args[0x64])
            sub_0ad0930(draw, 0x820);
    }
    if (vf_688((U64)info)) {
        data->SetStateA(0, 1);
        data->SetStateB(0, 3);
        data->SetStateA(1, 2);
        data->SetStateB(1, 5);
    } else {
        data->SetStateB(0, 7);
    }
    if (auto* parent = holder()) {
        U8 bit = parent->vf_420();
        field_144 = (field_144 & 0xfeffffff) | (U32(bit) << 24);
    }
    U32 defaultId = 0x623fda49;
    using Property = U32 (*)(Unk_ProcessSpawnInfo*, U32, const U32*);
    auto lookup = *(Property*)(*(U8**)info + 0x20);
    sub_07dde20(this, lookup(info, 0xbe2ac4b1, &defaultId), true);
    sub_07ddf80(this, 0);
    if (field_54c & 0x100)
        if (auto* draw = sub_07e0050(this))
            sub_0ad0350(draw, -1);
    return 0;
}

// @func 0x007d5350
Locator NdAttachableObject::sub_07d5350(const Locator& parentLoc)
{
    if (field_548 == -1)
        return parentLoc;
    auto* joints = (Unk_AnimDataSub28*)((U8*)sub_07dea90(this) + 0x28);
    auto* initial = sub_09f6c50(joints, 0);
    auto* joint = (const Locator*)sub_09f6a80(joints, (U32)field_548);
    auto* root = (const Locator*)sub_09f6a80(joints, 0u);

    // Express the grip relative to the root, then in the initial root pose.
    __m128 rel = UnkQ_InvRotate(root->m_rot.m, _mm_sub_ps(joint->m_pos.m, root->m_pos.m));
    __m128 relRot = UnkQ_Mul(UnkQ_Conj(root->m_rot.m), joint->m_rot.m);
    __m128 grip = _mm_add_ps(UnkQ_Rotate(initial->m_rot.m, rel), initial->m_trans.m);
    __m128 inverse = UnkQ_Conj(UnkQ_Mul(initial->m_rot.m, relRot));
    __m128 invPos = UnkQ_Rotate(inverse, _mm_sub_ps(_mm_setzero_ps(), grip));
    const Locator& offset = *(const Locator*)((U8*)this + 0x3f0);
    __m128 local = _mm_add_ps(UnkQ_Rotate(offset.m_rot.m, invPos), offset.m_pos.m);
    __m128 localRot = UnkQ_Mul(offset.m_rot.m, inverse);
    __m128 pos = _mm_add_ps(UnkQ_Rotate(parentLoc.m_rot.m, local), parentLoc.m_pos.m);
    __m128 rot = UnitRotation(UnkQ_Mul(parentLoc.m_rot.m, localRot));

    Unk_Vec4 forward(AttachForward(field_410.m_rot.m)), down(_mm_setr_ps(0, -1, 0, 0));
    field_410.m_rot = sub_0c6e230(forward, down, true);
    if (field_500 < 0.001f)
        return Locator(pos, rot);

    // Interpolate about the tip, preserving the pivot when choosing the closer orientation.
    __m128 tip = _mm_add_ps(AttachTip(rot), pos);
    float duration;
    memcpy(&duration, &field_504, sizeof duration);
    float weight = field_500 - GetProcessDeltaTime() / duration;
    field_500 = weight > 0 ? weight : 0;
    __m128 old = field_410.m_rot.m;
    __m128 oldTip = _mm_add_ps(AttachTip(old), field_410.m_pos.m);
    __m128 up = UnkQ_Rotate(old, _mm_setr_ps(0, 1, 0, 0));
    __m128 turn = UnitRotation(_mm_blend_ps(up, _mm_set1_ps(-4.37113883e-8f), 8)); // cos(pi/2) in float
    __m128 other = UnkQ_Mul(old, turn);
    if (_mm_cvtss_f32(UnkV_Abs(UnkV_Dot4(rot, old))) < _mm_cvtss_f32(UnkV_Abs(UnkV_Dot4(rot, other)))) {
        field_410.m_rot.m = other;
        field_410.m_pos.m = _mm_sub_ps(oldTip, AttachTip(other));
    }
    Unk_Vec4 t(_mm_set1_ps(field_500));
    tip = _mm_add_ps(tip, _mm_mul_ps(_mm_sub_ps(oldTip, tip), t.m));
    // [V] The chosen alternative is kept for the next update. This blend still uses old.
    auto blended = sub_0cd19b0(Unk_Vec4(rot), Unk_Vec4(old), t);
    return Locator(_mm_sub_ps(tip, AttachTip(blended.m)), UnitRotation(blended.m));
}

// @func 0x007d6260
void NdAttachableObject::vf_350()
{
    NdGameObject::vf_350();
    if (sub_0a7f240(this) == 0xff44a856) {
        if ((field_54c & 1) && field_510) {
            Locator pose = m_boundFrame.GetLocatorWs();
            sub_090b4b0((RigidBody*)field_510, &pose);
        } else if (field_54c & 0x20) {
            bool probe;
            Unk_Vec4 start;
            vf_690((U64)&probe, (U64)&start);
            if (probe) {
                sub_08e4320();
                StartDropProbe(this, start);
                sub_08e43c0();
            }
            Unk_Vec4 linear, angular;
            if (field_4d0) {
                linear = field_4b0;
                angular = field_4c0;
            } else {
                vf_680((U64)&linear, (U64)&angular);
            }
            sub_0909b90((RigidBody*)field_510, &linear, &angular);
            sub_091dd60(field_210, 12);
            auto* holder = (NdGameObject*)Unk_ProcessFromHandle(field_3e0, field_3e8);
            if (auto* platform = holder ? sub_07e49a0(holder) : nullptr) {
                sub_0909890((RigidBody*)field_510, platform);
                vf_1a8((U64)platform);
                sub_0938340((Unk_AttachHookBase*)&field_550, platform);
            }
            *(U32*)((U8*)field_510 + 0xac) |= 0x1000;
            if (!sub_0908d70((RigidBody*)field_510, 3))
                sub_0a7f2f0(this, "Failed to physicalize");
            *(U16*)((U8*)field_510 + 0x104) |= 3;
            sub_090bd60((RigidBody*)field_510, true);
            field_54c &= ~0x20;
        } else {
            Unk_CastProbe90 hit;
            memset(&hit, 0, sizeof hit);
            hit.field_30 = -1;
            sub_092a090((Unk_CastJob*)&field_5c0, &hit, 1);
            if (hit.field_30 > 0 && sub_0909540(field_510) == 3) {
                sub_08e4320();
                ResolveDropProbe(this, hit);
                sub_08e43c0();
            }
        }
    }
    if (field_510 && sub_0909540(field_510) == 3 && !(field_54c & 0x40))
        sub_0938f10((Unk_AttachHookBase*)&field_550, this);
    if (g_1524a70.field_10[0x32] &&
        _mm_cvtss_f32(UnkV_Splat1(m_boundFrame.GetLocatorWs().m_pos.m)) < -250)
        sub_0a7f5b0(this);
    auto* draw = (IDrawControl*)sub_07e0050(this);
    auto* parent = (NdGameObject*)Unk_ProcessFromHandle(field_3e0, field_3e8);
    auto* other = parent ? (IDrawControl*)sub_07e0050(parent) : nullptr;
    if (draw) {
        sub_0ad0590(draw, other);
        sub_0ad0680(draw, other);
        sub_0ad0830(draw, other);
    }
    if (parent) {
        U8 before = vf_420();
        U8 inherited = parent->vf_420();
        if (!before && inherited == 1)
            vf_428();
        if (before || inherited == 1) {
            Unk_Vec4 value = parent->field_380;
            sub_07deaa0(this, &value);
        }
    }
}

// @func 0x007d7030
void sub_07d7030(NdAttachableObject::Active* state)
{
    auto* o = (NdAttachableObject*)state->m_pOwner;
    void* anim = sub_07dcc00(o);
    if (!anim || !IsAsyncUpdateEnabled(anim, 16))
        o->vf_668();
    o->sub_07d5f60();
    auto* layer = anim ? sub_09f9d20(anim, 0x7339d08c) : nullptr;
    if (layer) {
        auto* map = (Unk_DcMap*)Unk_ScriptPointerGet((Unk_ScriptPointer*)&o->field_4e8);
        if (map) {
            auto* parent = (NdGameObject*)Unk_ProcessFromHandle(o->field_3e0, o->field_3e8);
            const U32* id = nullptr;
            if (parent) {
                id = (const U32*)sub_0bc4820(map, sub_07e1ad0(parent, true));
                if (!id)
                    id = (const U32*)sub_0bc4820(map, 0xf19e22dc);
            }
            if (id && *id) {
                U32 name = *id;
                o->vf_390(2);
                auto* active = sub_09b5ef0(layer);
                if (!active || *(U32*)((U8*)active + 0x68) != name)
                    PlayAttached(layer, name);
                if (auto* inst = sub_09b5ef0(layer)) {
                    sub_09d0710(0, inst);
                    auto* source = sub_09fbd50(sub_09fad80(sub_07dcc00(parent)));
                    sub_09e01f0(inst, source->sub_09e2e50(), false);
                }
            } else {
                sub_09f5120((AnimLayer*)layer, 0, 0.3f, 1);
            }
        } else if (!(o->field_54c & 0x10)) {
            auto* inst = sub_09b5ef0(layer);
            if (inst && sub_09e0140(inst) >= 1 && !sub_09e03a0(inst) && sub_09f99e0(anim, 0x41c84248))
                PlayAttached(layer, 0x41c84248);
        }
    }
    state->NdDrawableObject::Active::Update();
}

// @func 0x007d7610
void NdAttachableObject::vf_680(U64 outLinear, U64 outAngular)
{
    auto* body = (RigidBody*)field_510;
    if (!body) {
        _mm_storeu_ps((float*)outLinear, _mm_setzero_ps());
        _mm_storeu_ps((float*)outAngular, _mm_setzero_ps());
        return;
    }
    __m128 linear = sub_0909b20(body).m;
    __m128 angular = sub_0909ab0((RigidBody*)field_510).m;
    linear = _mm_add_ps(linear, field_4b0.m);
    angular = _mm_add_ps(angular, field_4c0.m);
    __m128 base = _mm_setzero_ps(), spin = _mm_setzero_ps();
    auto* parent = (NdGameObject*)Unk_ProcessFromHandle(field_3e0, field_3e8);
    if (auto* platform = parent ? sub_07e49a0(parent) : nullptr) {
        if (auto* b = sub_0a6c290(platform)) {
            spin = sub_0909ab0(b).m;
            base = sub_0909b20(b).m;
            __m128 d = _mm_sub_ps(_mm_loadu_ps((float*)field_510), _mm_loadu_ps((float*)b));
            __m128 cross = _mm_sub_ps(_mm_mul_ps(spin, _mm_permute_ps(d, 9)),
                                      _mm_mul_ps(_mm_permute_ps(spin, 9), d));
            base = _mm_add_ps(_mm_permute_ps(cross, 9), base);
        }
    }
    __m128 relative = LimitDetachVelocity(_mm_sub_ps(linear, base));
    __m128 delta = _mm_sub_ps(angular, spin);
    // [V] 0x7d7952: the capped angular value only reaches a temporary.
    // The returned angular velocity uses the original delta.
    _mm_storeu_ps((float*)outLinear, _mm_add_ps(base, relative));
    _mm_storeu_ps((float*)outAngular, _mm_add_ps(spin, delta));
}
