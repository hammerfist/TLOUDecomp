// TU 582 reconstruction by player9.
#include "unk/npc-melee-control.h"

#define CONTROL_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/melee/npc-melee-control.cpp"

namespace {
template<class T>
T& field(void* p, U32 offset)
{
    return *reinterpret_cast<T*>(static_cast<U8*>(p) + offset);
}
template<class T, class... Args>
T invoke(void* p, U32 slot, Args... args)
{
    auto* fn = field<void*>(field<void*>(p, 0), slot);
    return reinterpret_cast<T (*)(void*, Args...)>(fn)(p, args...);
}
Process* resolve(const Unk_MeleeHandle& h)
{
    return Unk_ProcessFromHandle(h.m_pRec, h.m_id);
}
void* animControl(void* p)
{
    return sub_07dcc00(static_cast<NdGameObject*>(p));
}
bool isNpc(Process* p)
{
    if (!p)
        return false;
    const U32 bit = field<U32>(g_156feb0, 0x14);
    auto word = field<U64>(field<void*>(p, 0x38), 0x20 + (bit >> 6) * 8);
    return (word >> (bit & 63)) & 1;
}
}

namespace {
// [V] Truncating conversion at 0x5c6390. Subnormal results are flushed to signed zero.
U16 packHalf(U32 bits)
{
    const U32 exponent = (bits >> 23) & 255;
    U32 magnitude = ((bits << 3) + 0x40000000u) >> 16;
    if (exponent <= 112)
        magnitude = 0;
    if (exponent > 142)
        magnitude = 0x7c00;
    return U16(((bits >> 16) & 0x8000) | magnitude);
}
__m128 toLocal(const Locator& parent, const Unk_Vec4& world)
{
    auto yzx = [](__m128 v) { return _mm_permute_ps(v, 9); };
    auto delta = _mm_sub_ps(world.m, parent.m_pos.m);
    auto q = parent.m_rot.m;
    auto mixed = _mm_sub_ps(_mm_mul_ps(delta, yzx(q)), _mm_mul_ps(q, yzx(delta)));
    auto cross = yzx(mixed);
    auto second = _mm_sub_ps(yzx(_mm_mul_ps(q, mixed)), _mm_mul_ps(q, yzx(cross)));
    auto offset = _mm_add_ps(_mm_mul_ps(_mm_permute_ps(q, 0xff), cross), yzx(second));
    return _mm_add_ps(delta, _mm_add_ps(offset, offset));
}
}

namespace {
// [V] Quaternion to world transform (0x5c3458). The last row is a point.
Unk_Mat44 transform(const Locator& loc)
{
    auto q = loc.m_rot.m;
    auto q2 = _mm_add_ps(q, q);
    auto yzx = _mm_permute_ps(q, 9);
    auto zxy = _mm_permute_ps(q, 0x12);
    auto w = _mm_permute_ps(q2, 0xff);
    auto sq = _mm_mul_ps(q, q2);
    auto d = _mm_sub_ps(_mm_set1_ps(1.0f), _mm_permute_ps(sq, 9));
    d = _mm_sub_ps(d, _mm_permute_ps(sq, 0x12));
    auto a = _mm_add_ps(_mm_mul_ps(zxy, q2), _mm_mul_ps(yzx, w));
    auto b = _mm_sub_ps(_mm_mul_ps(yzx, q2), _mm_mul_ps(zxy, w));
    Unk_Mat44 m;
    auto row = [](__m128 x, __m128 y, __m128 z) {
        auto r = _mm_blend_ps(_mm_blend_ps(y, x, 1), z, 4);
        return _mm_blend_ps(r, _mm_setzero_ps(), 8);
    };
    m.row[0].m = row(d, a, b);
    m.row[1].m = row(b, d, a);
    m.row[2].m = row(a, b, d);
    m.row[3].m = _mm_blend_ps(loc.m_pos.m, _mm_set1_ps(1.0f), 8);
    return m;
}
void releaseBlocker(Unk_14c5220* self)
{
    if (self->field_1c0) {
        auto* p = self->vf_60();
        sub_0887c50_remove(reinterpret_cast<NavBlockerMgr*>(&g_167b450), p,
                           reinterpret_cast<Unk_NavBlocker*>(self->field_1c0));
        self->field_1c0 = nullptr;
    }
}
}

namespace {
__m128 rotate(__m128 q, __m128 v)
{
    auto yzx = [](__m128 a) { return _mm_permute_ps(a, 9); };
    auto mixed = _mm_sub_ps(_mm_mul_ps(q, yzx(v)), _mm_mul_ps(v, yzx(q)));
    auto cross = yzx(mixed);
    auto second = _mm_sub_ps(_mm_mul_ps(q, yzx(cross)), yzx(_mm_mul_ps(q, mixed)));
    auto offset = _mm_add_ps(_mm_mul_ps(_mm_permute_ps(q, 0xff), cross), yzx(second));
    return _mm_add_ps(v, _mm_add_ps(offset, offset));
}
__m128 compose(__m128 a, __m128 b)
{
    auto neg = _mm_sub_ps(_mm_setzero_ps(), a);
    auto x = _mm_shuffle_ps(a, neg, 0x1b);
    auto y = _mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(_mm_blend_ps(neg, a, 9)), 1));
    auto z = _mm_permute_ps(_mm_blend_ps(neg, a, 10), 0xb1);
    auto result = _mm_mul_ps(_mm_permute_ps(b, 0xff), a);
    result = _mm_add_ps(result, _mm_mul_ps(_mm_permute_ps(b, 0), x));
    result = _mm_add_ps(_mm_mul_ps(_mm_permute_ps(b, 0x55), y), result);
    return _mm_add_ps(_mm_mul_ps(_mm_permute_ps(b, 0xaa), z), result);
}
}

// @func 0x005c1ef0
Unk_14c4430* sub_05c1ef0()
{
    return new Unk_14c5220;
}

// @func 0x005c2010
bool sub_05c2010(Process* npc)
{
    auto* action = invoke<Process*>(npc, 0x7f8);
    return action && sub_05e18c0(action);
}

// @func 0x005c2030
Unk_ProcessHandle sub_05c2030(Process* p)
{
    return sub_05ed730(p);
}

// @func 0x005c2040
Unk_ProcessHandle sub_05c2040(Process* p)
{
    return sub_05ed840(p);
}

// @func 0x005c2050
bool sub_05c2050(Character* npc)
{
    for (I32 i = 0; i < 2; ++i) {
        auto* player = GetPlayer(i);
        if (!player)
            continue;
        auto* action = invoke<Process*>(player, 0x7f8);
        if (!action)
            continue;
        auto& h = field<Unk_ProcessHandle>(action, 0x248);
        if (Unk_ProcessFromHandle(h.m_pRec, h.m_id) == reinterpret_cast<Process*>(npc) ||
            sub_05d51e0(action) == npc)
            return true;
    }
    return false;
}

// @func 0x005c25b0 sym=_ZN11Unk_14c5220D1Ev
// @func 0x005c2600 sym=_ZN11Unk_14c5220D0Ev
Unk_14c5220::~Unk_14c5220()
{
    // [V] Cast job, then the common controller's probe member.
}

// @func 0x005c2650
void Unk_14c5220::Init(U32 animId, bool flag, Process* pChar, Process* pAction)
{
    field_1e4 = 0;
    action.m_pRec = pAction ? pAction->m_pHandle : nullptr;
    action.m_id = pAction ? pAction->field_8c : 0;
    RECON_ASSERT(isNpc(pChar), "pChar && pChar->IsKindOf(g_type_Npc)", CONTROL_FILE, "Init", 0x47);
    field_1c0 = nullptr;
    field_1e5 = 0;
    field_1ec = false;
    field_1e8 = -1;
    field_1e6 = 0;
    sub_05d4110(pAction);
    npc.m_pRec = pChar ? pChar->m_pHandle : nullptr;
    npc.m_id = pChar ? pChar->field_8c : 0;
    m_pAction = pAction;
    length = 0.0f;
    ref = field<BoundFrame>(pChar, 0xd0);
    field<U32>(this, 0x100) = animId;
    field_104 = flag;
    if (auto* entry = sub_09f99e0(animControl(pChar), animId))
        length = sub_09dc500(entry) * 30.0f;
    if (Unk_NetIsNetGame() && !sub_0418770(g_15dee08))
        sub_00bf0c0(reinterpret_cast<Character*>(pChar));
}

// @func 0x005c32d0
void Unk_14c5220::UpdateMovement()
{
    auto* p = resolve(npc);
    animation.Update(animControl(p));
    if (animation.GetAnimPhase(animControl(p)) < 0.0f && animation.m_1c == 1)
        return;
    if (invoke<bool>(field<void*>(p, 0x3e8), 0x28) && vf_48() >= 0.0f)
        field<U8>(sub_09fad80(animControl(p)), 0x4e8) = 0;
    switch (sub_05b3650()) {
    case 0:
    case 1:
    case 4:
        if (sub_08990d0(&sub_08681a0(reinterpret_cast<Character*>(p))->m_hMesh)) {
            sub_05c47e0();
            break;
        }
        // Fall through when the NPC has no navigation mesh.
    case 3:
        sub_05c4b60();
        break;
    default:
        RECON_ASSERT(false, "false && \"unimplemented move type\"", CONTROL_FILE, "UpdateMovement", 0x1d6);
        return;
    }
    sub_05c4f10();
    auto* data = static_cast<Unk_AnimData*>(sub_07dea90(p));
    auto& frame = field<BoundFrame>(p, 0xd0);
    data->SetTransform(transform(frame.GetLocatorWs()));
    ref = frame;
    sub_05c5200();
    sub_05d4110(m_pAction);
    if ((field<U8>(p, 0x494) & 2) && sub_05d51e0(m_pAction) == reinterpret_cast<Character*>(p))
        vf_30();
}

// @func 0x005c3e30
float Unk_14c5220::vf_48()
{
    auto* p = resolve(npc);
    animation.Update(animControl(p));
    if (animation.m_status != 0x10)
        return -1.0f;
    if (animation.m_1c != 1)
        return vf_50();
    const float phase = animation.GetAnimPhase(animControl(p));
    return sub_05d2320(phase * vf_50());
}

// @func 0x005c3f50
float Unk_14c5220::vf_50()
{
    return sub_05d2320(length);
}

// @func 0x005c3f60
Unk_ProcessHandle Unk_14c5220::vf_58()
{
    return {npc.m_pRec, npc.m_id};
}

// @func 0x005c3f70
Process* Unk_14c5220::vf_60()
{
    // Q14: Test the handle record before fetching the process ID.
    return (npc.m_pRec ? resolve(npc) : nullptr);
}

// @func 0x005c4000
bool Unk_14c5220::vf_68()
{
    return field_1e6 != 0;
}

// @func 0x005c4010
void Unk_14c5220::vf_70(const BoundFrame& apRef)
{
    SetApRefOnCurrentState(sub_09fad80(animControl(resolve(npc))), apRef);
}

// @func 0x005c40c0
void Unk_14c5220::vf_78()
{
    // [V] Empty NPC override at vtable +0x78.
}

// @func 0x005c40d0
void Unk_14c5220::vf_80(float value)
{
    if (auto* p = resolve(npc))
        field<float>(sub_09fa7b0(animControl(p)), 0x50) = value;
}

// @func 0x005c4170
float Unk_14c5220::vf_88()
{
    if (auto* p = resolve(npc))
        return field<float>(sub_09fa7b0(animControl(p)), 0x50);
    return 1.0f;
}

// @func 0x005c4210
bool Unk_14c5220::vf_90()
{
    return field<U8>(sub_09f9630(animControl(resolve(npc))), 0x8c) != 0;
}

// @func 0x005c42b0
void Unk_14c5220::vf_a0()
{
    // [V] Empty NPC override at vtable +0xa0.
}

// @func 0x005c42c0
bool Unk_14c5220::vf_a8()
{
    return false;
}

// @func 0x005c42d0
bool Unk_14c5220::vf_b0()
{
    // Q14: Test the handle record before fetching the process ID.
    auto* p = (npc.m_pRec ? resolve(npc) : nullptr);
    const bool ok = Unk_14c4430::vf_b0();
    if (ok) {
        vf_c8(field<BoundFrame>(p, 0xd0).GetLocatorWs());
        auto* target = static_cast<Process*>(sub_07be670(invoke<Process*>(p, 0xb90)));
        if (target) {
            auto* attachments = static_cast<const Unk_AttachSystem*>(sub_07e05f0(target));
            U8 point = FindPointIndexById(attachments, 0x4f62cd9d);
            sub_086ab30(reinterpret_cast<Unk_NavCharacter*>(p), target, point, 0);
        }
    } else if (g_151f734[0x22]) {
        sub_0c84ff0(0x16, 1);
        sub_0c84ff0(0x16, 0);
    }
    if (invoke<bool>(p, 0x6c0) && vf_48() >= 0.0f)
        field<U8>(sub_09fad80(animControl(p)), 0x4e8) = 0;
    return ok;
}

// @func 0x005c4450
void Unk_14c5220::vf_d0()
{
    sub_05c6990(false);
}

// @func 0x005c4460
void Unk_14c5220::vf_d8()
{
    sub_05c6990(true);
}

// @func 0x005c4470
void Unk_14c5220::vf_e0()
{
    sub_05b3860();
    sub_05c6990(true);
}

// @func 0x005c44a0
void Unk_14c5220::vf_e8()
{
    field_20.sub_05c76d0();
    auto* p = field_1e5 ? nullptr : resolve(npc);
    if (p && sub_05b3160()[1] == 8 && (!Unk_NetIsNetGame() || sub_03f3780(g_15d5d40))) {
        auto* entry = sub_05b2f50(p, invoke<Process*>(p, 0xb90), 0x71738fae);
        if (entry) {
            if (g_151f734[0x22]) {
                sub_0c84ff0(0x16, 1);
                sub_0c84ff0(0x16, 0);
            }
            sub_05d4110(m_pAction);
            field_1e5 = 1;
            releaseBlocker(this);
            sub_05c6810();
            auto* rec = p->m_pHandle;
            auto id = p->field_8c;
            Unk_BoxedValue result, args[4] = {};
            args[0].m_type = 9;
            sub_0becb40(reinterpret_cast<void**>(&args[0]), const_cast<Unk_05b2ef0*>(entry));
            args[1].m_type = 9;
            sub_0becb40(reinterpret_cast<void**>(&args[1]), nullptr);
            sub_0a71ca0(&result, nullptr, 0, 0x0eca1cea, rec, id, &args[0], &args[1], &args[2], &args[3]);
            sub_00b19d0(p, 7);
            field_1e5 = 1;
            return;
        }
    }
    sub_05c6990(true);
}

// @func 0x005c46e0
float Unk_14c5220::vf_f0()
{
    return sub_05d2320(sub_05c6c10());
}

// @func 0x005c47e0
void Unk_14c5220::sub_05c47e0()
{
    auto* p = reinterpret_cast<NdLocatableObject*>(resolve(npc));
    auto position = p->m_boundFrame.GetLocatorWs().m_pos;
    auto* snapshot = sub_09fbdb0(sub_09fad80(animControl(p)));
    if ((snapshot->m_flags & 0x408) != 0x408)
        return;
    BoundFrame ap;
    sub_09ce530(sub_09fad80(animControl(p)), &ap);
    if (sub_05d57b0(m_pAction)) {
        auto target = field<BoundFrame>(m_pAction, 0x100).GetLocatorWs().m_pos.m;
        auto delta = _mm_sub_ps(target, ap.GetLocatorWs().m_pos.m);
        ap.sub_0a7c000(Unk_Vec4(_mm_add_ps(delta, ap.GetLocatorWs().m_pos.m)));
        position.m = _mm_add_ps(position.m, delta);
    }
    p->m_boundFrame.GetParentSpace();
    auto corrected = sub_05c54c0(p, position);
    if (sub_05d57b0(m_pAction) && field<U8>(m_pAction, 0x227) && sub_05b3650() == 4)
        corrected = position;
    p->sub_07cde20(corrected);
    auto delta = _mm_sub_ps(corrected.m, position.m);
    ap.sub_0a7c000(Unk_Vec4(_mm_add_ps(delta, ap.GetLocatorWs().m_pos.m)));
    if (!sub_0c6e5d0(ap.GetLocatorWs().m_rot)) {
        auto q = ap.GetLocatorWs().m_rot.m;
        ap.sub_0a7c0a0(Unk_Vec4(_mm_mul_ps(q, UnkV_RsqrtNR(UnkV_Dot4(q, q)))));
    }
    SetApRefOnCurrentState(sub_09fad80(animControl(p)), ap);
    if (sub_05d57b0(m_pAction))
        sub_05d3910(m_pAction, ap, true, true);
}

// @func 0x005c4b60
void Unk_14c5220::sub_05c4b60()
{
    if (!sub_05d57b0(m_pAction))
        return;
    auto* p = reinterpret_cast<NdLocatableObject*>(resolve(npc));
    auto* snapshot = sub_09fbdb0(sub_09fad80(animControl(p)));
    if ((snapshot->m_flags & 0x408) != 0x408)
        return;
    BoundFrame ap;
    sub_09ce530(sub_09fad80(animControl(p)), &ap);
    auto& target = field<BoundFrame>(m_pAction, 0x100);
    auto old = ap.GetLocatorWs();
    auto current = p->m_boundFrame.GetLocatorWs();
    auto delta = toLocal(old, current.m_pos);
    auto inverse = _mm_xor_ps(old.m_rot.m, _mm_setr_ps(-0.0f, -0.0f, -0.0f, 0.0f));
    auto orientation = compose(inverse, current.m_rot.m);
    vf_70(target);
    auto next = target.GetLocatorWs();
    auto position = _mm_add_ps(rotate(next.m_rot.m, delta), next.m_pos.m);
    auto rotation = compose(next.m_rot.m, orientation);
    if (!sub_0c6e5d0(Unk_Vec4(rotation)))
        rotation = _mm_mul_ps(rotation, UnkV_RsqrtNR(UnkV_Dot4(rotation, rotation)));
    p->sub_07cdd90(Locator(position, rotation));
}

// @func 0x005c4f10
void Unk_14c5220::sub_05c4f10()
{
    auto* p = reinterpret_cast<NdLocatableObject*>(resolve(npc));
    auto* snapshot = sub_09fbdb0(sub_09fad80(animControl(p)));
    if ((snapshot->m_flags & 0x408) != 0x408)
        return;
    auto position = sub_05e1840(p->m_boundFrame.GetLocatorWs().m_pos);
    auto delta = _mm_sub_ps(position.m, p->m_boundFrame.GetLocatorWs().m_pos.m);
    if (_mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(delta, delta))) < 0.01f)
        return;
    BoundFrame ap;
    sub_09ce530(sub_09fad80(animControl(p)), &ap);
    p->sub_07cde20(position);
    ap.sub_0a7c000(Unk_Vec4(_mm_add_ps(delta, ap.GetLocatorWs().m_pos.m)));
    if (!sub_0c6e5d0(ap.GetLocatorWs().m_rot)) {
        auto q = ap.GetLocatorWs().m_rot.m;
        ap.sub_0a7c0a0(Unk_Vec4(_mm_mul_ps(q, UnkV_RsqrtNR(UnkV_Dot4(q, q)))));
    }
    SetApRefOnCurrentState(sub_09fad80(animControl(p)), ap);
    if (sub_05d57b0(m_pAction))
        sub_05d3910(m_pAction, ap, true, true);
}

// @func 0x005c5200
void Unk_14c5220::sub_05c5200()
{
    if (!field_1c0)
        return;
    auto* p = resolve(npc);
    Unk_NavMeshHandle handle;
    sub_08990b0(&handle, nullptr);
    field_1c0->mesh = handle;
    if (!p || !field<void*>(p, 0x260))
        return;
    auto* mesh = sub_08990d0(&field<Unk_NavMeshHandle>(field<void*>(p, 0x260), 0x10));
    sub_08990b0(&handle, mesh);
    field_1c0->mesh = handle;

    auto position = [](void* obj) { return field<BoundFrame>(obj, 0xd0).GetLocatorWs().m_pos; };
    if (auto* other = sub_05d5320(m_pAction)) {
        auto start = position(p);
        sub_05c6390(start, position(other), Unk_Vec4(_mm_set1_ps(0.5f)));
    } else if (sub_05d51c0(m_pAction) != reinterpret_cast<Character*>(p) && sub_05d51c0(m_pAction)) {
        auto pos = position(p);
        auto delta = _mm_sub_ps(pos.m, position(sub_05d51c0(m_pAction)).m);
        delta = _mm_blend_ps(delta, _mm_setzero_ps(), 10);
        auto dir = UnkV_NormalizeOr(delta, UnkV_Dot3(delta, delta), _mm_setr_ps(0, 0, 1, 0));
        auto start = position(p);
        auto end = _mm_add_ps(_mm_mul_ps(dir, _mm_set1_ps(2.5f)), position(p).m);
        sub_05c6390(start, Unk_Vec4(end), Unk_Vec4(_mm_set1_ps(1.0f)));
    }
}

// @func 0x005c6390
void Unk_14c5220::sub_05c6390(const Unk_Vec4& start, const Unk_Vec4& end, const Unk_Vec4& width)
{
    auto& frame = field<BoundFrame>(vf_60(), 0xd0);
    auto b = toLocal(*frame.GetParentSpace(), end);
    auto a = toLocal(*frame.GetParentSpace(), start);
    U16 packed[] = {packHalf(_mm_extract_ps(a, 0)), packHalf(_mm_extract_ps(a, 1)), packHalf(_mm_extract_ps(a, 2))};
    __builtin_memcpy(&field_1c0->field_00, packed, sizeof(packed));

    auto zero = _mm_setzero_ps();
    auto delta = _mm_blend_ps(_mm_sub_ps(b, a), zero, 10);
    auto dir = UnkV_NormalizeOr(delta, UnkV_Dot3(delta, delta), zero);
    auto side = _mm_permute_ps(dir, 0xc6);
    side = _mm_blend_ps(side, _mm_sub_ps(zero, side), 1);
    auto right = _mm_mul_ps(side, width.m);
    auto left = _mm_sub_ps(zero, right);
    Unk_Vec4 corners[] = {Unk_Vec4(left), Unk_Vec4(right), Unk_Vec4(_mm_add_ps(delta, right)),
                          Unk_Vec4(_mm_add_ps(delta, left))};
    sub_08a8d20(field_1c0, corners);
}

// @func 0x005c6660
I32 Unk_14c5220::sub_05c6660(const void* mode, bool flag, float value)
{
    if (field_1ec || !m_pAction)
        return -1;
    auto* record = sub_05d4110(m_pAction);
    auto* clip = *reinterpret_cast<const U32* const*>(record + 0x20);
    Character* actor = nullptr;
    if (clip) {
        actor = sub_05d51c0(m_pAction);
    } else {
        clip = *reinterpret_cast<const U32* const*>(record + 0x28);
        if (clip)
            actor = sub_05d51e0(m_pAction);
    }
    Unk_9f99e0_Entry* entry = nullptr;
    if (clip && animControl(actor))
        entry = sub_09f99e0(animControl(actor), clip[2]);
    Locator loc;
    if (!animControl(actor) || !sub_09fad80(animControl(actor)) ||
        !sub_09ce590(sub_09fad80(animControl(actor)), &loc)) {
        field_1ec = true;
        return -1;
    }
    const Unk_Vec4 zero(_mm_setzero_ps());
    return sub_05b4a60(entry, actor, mode, flag, &loc, &zero, value, 0.5f,
                       reinterpret_cast<Unk_CastJob*>(&castJob), &field_1ec, (record[0x19] >> 4) & 1);
}

// @func 0x005c6990
// The callers pass the unused flag (no dead-argument removal), as for a function defined in the
// class body: inline.
inline void Unk_14c5220::sub_05c6990(bool)
{
    if (g_151f734[0x22]) {
        sub_0c84ff0(0x16, 1);
        sub_0c84ff0(0x16, 0);
    }
    field_20.sub_05c76d0();
    releaseBlocker(this);
    sub_05c6810();
    if (field_1e5)
        return;
    if (auto* p = resolve(npc)) {
        auto* nav = sub_08681a0(reinterpret_cast<Character*>(p));
        nav->field_70 = 0;
        nav->field_78 = 0;
        sub_05d4110(m_pAction);
        if (!invoke<bool>(field<void*>(p, 0x3e8), 0x28)) {
            auto* layer = sub_09fad80(animControl(p));
            if (field<U8>(sub_09fbd50(layer), 0xfb) & 0x40) {
                sub_09ce110(layer, 2);
                const bool alternate = sub_05ebde0(reinterpret_cast<NdGameObject*>(p));
                if (sub_09f99e0(animControl(p), alternate ? 0x03b49169 : 0xab63251c)) {
                    field_1e0 = sub_09cd8e0(layer, alternate ? 0xd8e22231 : 0xfa5eb96e, nullptr, -1.0f);
                } else {
                    Unk_AnimFadeParams params;
                    params.m_a0 = 0.0f;
                    params.m_a4 = params.m_a8 = 0.4f;
                    params.m_c8 = 2;
                    params.m_hasApRef = params.m_c9_9 = 0;
                    field_1e0 = sub_09cd0d0(layer, 0x5d2424dc, &params);
                }
            }
        }
    }
    field_1e5 = 1;
}

// @func 0x005c6c10
float Unk_14c5220::sub_05c6c10()
{
    // Q14: Test the handle record before fetching the process ID.
    auto* p = (npc.m_pRec ? resolve(npc) : nullptr);
    animation.Update(animControl(p));
    if (animation.m_status != 0x10)
        return -1.0f;
    if (animation.m_1c != 1)
        return vf_50();
    const float phase = animation.GetAnimPhase(animControl(p));
    if (!(phase * vf_50() >= 0.0f))
        return -vf_50();
    auto* state = sub_09fbd50(sub_09fad80(animControl(p)));
    const float current = state->sub_09e2e50();
    const float other = sub_09e2e70(state);
    return current == other ? 0.0f : other * vf_50();
}

// TU 582 additions
#include "unk/ai-controller.h"
#include "unk/camera.h"
#include "unk/startup.h"

struct CameraControl;
CameraControl* sub_074e010(Unk_CameraManager*, const Unk_CameraConfig**);
bool sub_05ae6d0(Process*, Process*);
void* sub_05dfce0(Process*, Process*);
void sub_00c9870(Unk_NpcManager*, Character*);
Process* sub_05b5a10(Character*, Character*, int);
I32 sub_086a380(Process*);
void sub_086adc0(Unk_NavCharacter*, U32);

static void* owner582(Process* p)
{
    return field<void*>(field<void*>(p, 0x610), 8);
}

static void* equipment582(Process* p)
{
    return invoke<void*>(field<void*>(p, 0x610), 0x40);
}

// @func 0x005c1fa0
void* sub_05c1fa0(Process* p)
{
    auto service = invoke<void*>(field<void*>(owner582(p), 0x18), 0xe8);
    return service ? invoke<void*>(service, 0x20) : nullptr;
}

// @func 0x005c1fd0
Unk_ProcessHandle sub_05c1fd0(Process* p)
{
    auto service = invoke<void*>(field<void*>(owner582(p), 0x18), 0xe8);
    return service ? invoke<Unk_ProcessHandle>(service, 0x30) : Unk_ProcessHandle{};
}

// @func 0x005c21f0
bool sub_05c21f0()
{
    return false;
}

// @func 0x005c2200
void sub_05c2200(Process* p)
{
    if (g_15761d0[0x1fc]) return;
    auto entity = sub_009c740((Character*)p);
    if (!entity) return;
    auto target = resolve(field<Unk_MeleeHandle>(entity, 0x38));
    if (!isNpc(target)) return;
    auto dest = field<BoundFrame>(target, 0xd0).GetLocatorWs().m_pos;
    auto& frame = field<BoundFrame>(p, 0xd0);
    auto start = frame.GetLocatorWs().m_pos;
    auto delta = start.m - dest.m;
    auto allowed = invoke<bool>(p, 0xd68, target);
    auto busy = sub_05c2050((Character*)target);
    auto facing = invoke<I32>(target, 0xd60, &start);
    if (busy || UnkV_SafeSqrt(UnkV_Dot3(delta, delta))[0] >= 3 || !allowed || !facing ||
        invoke<bool>(target, 0x6c0)) return;
    auto nav = sub_08681a0((Character*)p);
    Unk_Vec4 local(toLocal(*frame.GetParentSpace(), dest));
    auto from = frame.m_loc.m_pos;
    if (invoke<bool>(g_156a488, 0x50)) {
        auto diff = from.m - local.m;
        local.m += UnkV_NormalizeOr(diff, UnkV_Dot3(diff, diff), _mm_setr_ps(1,0,0,0)) * _mm_set1_ps(.5f);
    }
    if (nav->sub_089f6c0(from, local))
        sub_05ae6d0(target, p);
}

// @func 0x005c46f0
void sub_05c46f0(void*, Process* p, const U8* rec)
{
    auto item = invoke<void*>(p, 0x718);
    bool keep = rec[2] == 4 || (item && rec[2] == 2 && sub_06c1510(item)) ||
                (item && rec[2] == 3 && !sub_06c1510(item));
    if (!invoke<int>(equipment582(p), 0xa0) || !keep)
        invoke<void>(equipment582(p), 0xf8);
    else if (item)
        invoke<void>(equipment582(p), 0xa8, 0, 0, 0);
}

// @func 0x005c6810
void Unk_14c5220::sub_05c6810()
{
    auto p = resolve(npc);
    if (!p) return;
    if (invoke<void*>(p, 0x718) && !invoke<bool>(p, 0x6c0) && !sub_086a380(p))
        invoke<void>(equipment582(p), 0x90, 1);
    auto navChar = (Unk_NavCharacter*)p;
    if (sub_08682a0(navChar) != 1 && !(field<U8>(p, 0x494) & 2))
        sub_086a250(navChar, 1, -1);
    invoke<void>(invoke<void*>(field<void*>(owner582(p), 0x18), 0xe0), 8);
    sub_086adc0(navChar, 0);
    sub_08681a0((Character*)p)->sub_089e500(sub_0870f40(p, false));
    if (!field_1e4) {
        if (auto x = field<void*>(owner582(p), 0x78))
            invoke<void>(x, 0xd0);
        field_1e4 = 1;
    }
}

// @func 0x005c3a50
void Unk_14c5220::vf_38()
{
    field_20.sub_05c76d0();
    auto p = resolve(npc);
    if (!p) return;
    if (g_151f734[0x22]) {
        sub_0c84ff0(22, 1);
        sub_0c84ff0(22, 0);
    }
    sub_05d4110(m_pAction);
    releaseBlocker(this);
    sub_05c6810();
    if (invoke<bool>(field<void*>(p, 0x3e8), 0x28)) return;
    if (invoke<void*>(p, 0x718) && !sub_086a380(p))
        invoke<void>(equipment582(p), 0x90, 1);
    auto navChar = (Unk_NavCharacter*)p;
    if (sub_08682a0(navChar) != 1)
        sub_086a250(navChar, 1, -1);
    auto layer = sub_09fad80(animControl(p));
    sub_09ce110(layer, 255);
    bool special = sub_05ebde0((NdGameObject*)p);
    auto found = sub_09f99e0(animControl(p), special ? 0x03b49169 : 0xab63251c);
    Unk_AnimFadeParams params;
    params.m_a0 = 0;
    params.m_a4 = params.m_a8 = .4f;
    params.m_c8 = found ? 4 : 2;
    sub_09cd0d0(layer, !found ? 0x5d2424dc : special ? 0x1f824c34 : 0xcc4fba57, &params);
}

// @func 0x005c35a0
void Unk_14c5220::vf_30()
{
    auto p = resolve(npc);
    if (sub_05d4110(m_pAction)[0x1b] & 4) {
        if (U32 mode = field<U32>(g_15f5110, 0x328)) {
            if (!resolve(field_2c0)) {
                auto light = sub_05b5a10((Character*)m_pAction, GetPlayer(0), mode);
                field_2c0.m_pRec = light ? light->m_pHandle : nullptr;
                field_2c0.m_id = light ? light->field_8c : 0;
            }
        } else sub_0a7f5c0(field_2c0.m_pRec, field_2c0.m_id);
    }
    auto event = sub_05dfce0(m_pAction, p);
    if (!event || g_15f5110[0x13b]) return;
    float time = field<float>(event, 0x18);
    if (field_1e8 == -1)
        field_1e8 = sub_05c6660(field<void*>(event, 0x10), field<U8>(event, 0x28) & 4, time);
    if (field_1e8 == -1) return;
    struct Info : Unk_CameraStartInfo { U32 index, key; U16 pad; float scale; U8 reserved[12]; };
    Info info = {};
    field<I32>(&info, 0x54) = field_1e8;
    field<U32>(&info, 0x58) = 0x3dff3541;
    field<float>(&info, 0x60) = 1;
    auto layer = sub_09fad80(animControl(p));
    auto state = sub_09cde70(layer, instance);
    Unk_CameraAnimSource src = {};
    src.m_pRec = p->m_pHandle;
    src.m_pid = p->field_8c;
    src.m_layerId = layer ? field<U32>(layer, 0x20) : 0;
    src.m_instanceId = state ? field<U32>((void*)state, 0x164) : 0;
    src.field_1c = 1;
    src.field_20 = true;
    src.field_28 = 2;
    src.field_2c = 0x3dff3541;
    auto params = sub_0736ea0(&src, field_1e8);
    if (!params.field_100) return;
    if (!field_1e6) {
        {
            Unk_NpcManagerAccess access;
            sub_00c9870(access.m_pMgr, (Character*)p);
        }
        field_1e6 = 1;
        void* ptr = &g_162d490;
        U64 blend = time < 0 ? 0 : (U64(2) << 32) | U32(time * 300);
        sub_028c780(0, &ptr, 0, &blend, &info);
    }
    const Unk_CameraConfig* config = &g_162d490;
    if (sub_074e010(sub_0748060(0), &config))
        sub_073d790(0, &src);
}

#include "unk/behavior.h"
void sub_00a47f0(Process*);
void* sub_09fa7c0(void*);
Process* sub_05d41a0(Process*);
struct Unk_DoubleApBlend;
void sub_06fa920(Unk_DoubleApBlend*, Character*);
void sub_06fa6c0(void*, U32, U32, const BoundFrame&, float, float, float, float,
                 U32, U32) __asm__("_ZN17Unk_DoubleApBlendC2EjjRK10BoundFrameffffbb");
Unk_NavQuad906* sub_08879e0(NavBlockerMgr*, Process*, int, void*)
    __asm__("_ZN13NavBlockerMgr8AllocateEP7ProcessiPv");

// @func 0x005c27f0
void Unk_14c5220::Start(void* frame, U8 flag, void* timing, U32 option, float time)
{
    auto p = resolve(npc);
    auto controller = field<void*>(p, 0x610);
    field<Behavior*>(p, 0xf00)->DestroyChildBehavior((Unk_Npc*)p);
    Unk_BoxedValue reply, args[4] = {};
    sub_0a71ca0(&reply, nullptr, 0, 0xaeb2d3a9, p->m_pHandle, p->field_8c, args, args+1, args+2, args+3);
    field_1e6 = 0;
    if (auto move = invoke<void*>(controller, 0x60)) {
        invoke<void>(move, 0xb8);
        invoke<void>(move, 0xc0);
    }
    invoke<void>(invoke<void*>(field<void*>(owner582(p), 0x18), 0xe0), 0, resolve(action));
    if (g_151f734[0x22]) {
        sub_0c84ff0(22, 1);
        sub_0c84ff0(22, 0);
    }
    auto ch = (Character*)p;
    auto other = sub_05d51c0(m_pAction);
    if (!other || other == ch) other = sub_05d51e0(m_pAction);
    if (other && other != ch) {
        auto& handle = field<Unk_MeleeHandle>(sub_08681a0(ch), 0x70);
        handle.m_pRec = ((Process*)other)->m_pHandle;
        handle.m_id = ((Process*)other)->field_8c;
    }
    sub_00a47f0(p);
    auto layer = sub_09fad80(animControl(p));
    bool special = sub_05d4110(m_pAction)[0x1a] & 0x80;
    U32 state;
    switch (sub_05b3650()) {
    case 0: state = special ? (frame ? 0xdd6c6502 : 0x1c1cd1e9) : (frame ? 0x92bde9cd : 0x24e2bedc); break;
    case 1: state = special ? (frame ? 0x03a63797 : 0xe975bbd5) : (frame ? 0x35882f97 : 0x9032d901); break;
    case 3: case 4:
        state = special ? (frame ? 0xd7950aac : 0x73c6269c) : (frame ? 0x3dcd9f90 : 0x9851444b);
        break;
    default:
        RECON_ASSERT(false, "false && \"unimplemented move type\"", CONTROL_FILE, "Start", 202);
        return;
    }
    auto tree = (Unk_AnimTreeKeySource*)sub_09fa7c0(animControl(p));
    RECON_ASSERT(sub_09b4c20(tree, state), "pAnimState != NULL", CONTROL_FILE, "Start", 208);
    auto rec = sub_05b3160();
    auto id = field<U32>(this, 0x100);
    auto obj = (NdGameObject*)p;
    bool mirror = sub_05ec140(flag, rec, obj);
    auto data = sub_09fa7b0(animControl(p));
    field<U32>(sub_09f9630(animControl(p)), 0x1b8) = 0;
    auto phaseAt = [&](float t) {
        float v = sub_05ec380(obj, id, t);
        return v < 0 ? 0.f : v > 1 ? 1.f : v;
    };
    float phase = phaseAt(sub_05ec300(rec, time, vf_50()));
    field<U32>(data, 0x4c) = id;
    field<U32>(sub_09fa7b0(animControl(p)), 0x50) = field<U32>((void*)sub_05d4110(m_pAction), 0x74);
    field<U8>(sub_09f9630(animControl(p)), 0x8c) = mirror;
    field<U8>(layer, 0x4e8) = 1;
    float blend = field<float>((void*)rec, 0x1c);
    sub_09ce110(layer, 255);
    sub_07c0020(.3f, ch);
    float fade = field<float>((void*)rec, 0x20);
    if (fade < 0) fade = blend;
    float duration = vf_50()/30;
    bool overrideTime = phase == 0 && field<U8>(timing, 4);
    if (overrideTime) {
        phase = phaseAt(field<float>(timing, 0));
        sub_05b36e0(p, id, mirror, U8(option), field<float>(timing, 0));
    }
    blend = __builtin_fminf(blend, duration);
    fade = __builtin_fminf(fade, duration);
    auto available = field<I32>(layer, 0x4d8) - I32(sub_09fbc70(layer));
    if (frame && available >= 2 && (!sub_09fbd50(layer) || !(field<U8>(sub_09fbd50(layer), 0xf8) & 8))) {
        alignas(16) U8 params[0x100];
        sub_06fa6c0(params, state, 1, *(BoundFrame*)frame, blend, fade, fade, phase, 2, 1);
        field<U32>(params, 4) = id;
        params[0xf0] = rec[0x26];
        params[0xf1] = rec[0x27];
        params[0xf3] = overrideTime;
        sub_06fa920((Unk_DoubleApBlend*)params, ch);
        instance = field<U32>(params, 0x18);
    } else {
        Unk_AnimFadeParams params;
        params.m_a0 = phase;
        params.m_a4 = blend;
        params.m_a8 = fade;
        params.m_c8 = rec[0x18];
        U16 bits = field<U16>((void*)rec, 0x26);
        bits = ((bits << 2) & 0x3fc) | ((bits >> 5) & 0x7f8) | (overrideTime << 6);
        if (frame) {
            params.m_apRef = *(BoundFrame*)frame;
            bits |= 0x80;
        } else bits &= 0xff7c;
        field<U16>(&params, 0xc9) = bits & ~0x200;
        instance = sub_09cd0d0(layer, state, &params);
    }
    animation.sub_09c8460(animControl(p), state, instance, 2);
    ref = field<BoundFrame>(p, 0xd0);
    if (auto move = field<void*>(p, 0xf60)) invoke<void>(move, 0x60);
    auto navChar = (Unk_NavCharacter*)p;
    if (g_15dee08[0x32] && !sub_03f3780(g_15d5d40))
        sub_0869130(navChar);
    sub_05c46f0(this, p, rec);
    if (sub_05d41a0(m_pAction) || sub_05d5320(m_pAction)) {
        field_1c0 = sub_08879e0((NavBlockerMgr*)&g_167b450, p, 5, nullptr);
        field<U32>(field_1c0, 0x18) = p->field_8c;
    }
    if (sub_05d4110(m_pAction)[0x19] & 0x20)
        sub_08681a0(ch)->sub_089e500(1);
    if (auto x = field<void*>(owner582(p), 0x78)) invoke<void>(x, 0xc8);
    if (auto x = invoke<void*>(controller, 0x30)) invoke<void>(x, 0x28);
    Unk_NavCharAnimNotify notify;
    sub_0874e10(&notify, instance);
    notify.field_08 = 1;
    sub_0872a20(navChar, &notify, "", 0, "");
}

#include "unk/ndlib-util.h"
bool sub_0873d30(Unk_Vec4*, NavMap*, void*, const Unk_Vec4*, const Unk_Vec4*, const Unk_Vec4*);
Unk_Vec4 sub_0874130(Character*, Unk_NavMesh*, Unk_NavPoly*, const Unk_Vec4*, float);

static float distanceXZ582(__m128 delta)
{
    delta = _mm_blend_ps(delta, _mm_setzero_ps(), 10);
    return UnkV_SafeSqrt(UnkV_Dot3(delta, delta))[0];
}

// @func 0x005c5c20
Unk_Vec4 sub_05c5c20(Unk_14c5220*, Process* p, Unk_NavMesh* mesh, Unk_NavPoly* poly,
                     const Unk_Vec4& start, const Unk_Vec4& goal, float limit)
{
    float radius = sub_0870f40(p, true);
    auto delta = goal.m - start.m;
    auto distance = UnkV_SafeSqrt(UnkV_Dot3(delta, delta))[0];
    if (!mesh || distance < __FLT_MIN__)
        return sub_0874130((Character*)p, mesh, poly, &start, limit);
    delta = _mm_blend_ps(delta, _mm_setzero_ps(), 10);
    auto axis = UnkV_NormalizeOr(delta, UnkV_Dot3(delta, delta), _mm_setzero_ps());
    auto side = _mm_setr_ps(axis[2], 0, -axis[0], 0) * _mm_set1_ps(radius);
    auto offset = axis * _mm_set1_ps(radius + distance);
    // Compare the three parallel traces in each direction and cap the push to one step.
    auto penetration = [&](__m128 move) {
        Unk_NavMeshMove test = {};
        test.m_pStartPoly = poly;
        float nearest = __FLT_MAX__;
        for (int i = 0; i < 3; ++i) {
            test.m_start.m = i == 0 ? start.m : i == 1 ? start.m + side : start.m - side;
            test.m_move.m = move;
            sub_089d550(mesh, &test);
            if (test.m_hit)
                nearest = __builtin_fminf(nearest, distanceXZ582(test.m_start.m - test.m_end.m));
        }
        return __builtin_fmaxf(radius - nearest, 0);
    };
    float forward = penetration(offset);
    float back = penetration(_mm_setzero_ps() - offset);
    auto correction = axis * _mm_set1_ps(back - forward);
    auto square = UnkV_Dot3(correction, correction);
    auto dir = UnkV_NormalizeOr(correction, square, _mm_setzero_ps());
    return Unk_Vec4(start.m + dir * _mm_set1_ps(__builtin_fminf(UnkV_SafeSqrt(square)[0], limit)));
}

// @func 0x005c54c0
Unk_Vec4 Unk_14c5220::sub_05c54c0(Process* p, const Unk_Vec4& position)
{
    auto& frame = field<BoundFrame>(p, 0xd0);
    auto parent = frame.GetParentSpace();
    Unk_Vec4 start(toLocal(*parent, ref.GetLocatorWs().m_pos));
    Unk_Vec4 desired(toLocal(*parent, position));
    Unk_Vec4 goal = desired;
    if (!(sub_05d4110(m_pAction)[0x1b] & 1) &&
        (!sub_05d51e0(m_pAction) || (sub_05d4110(m_pAction)[0x1a] & 0x20))) {
        bool hit = false;
        Unk_Vec4 radius(_mm_set1_ps(sub_0870f40(p, false)));
        goal = invoke<Unk_Vec4>(p, 0xb20, &start, &goal, &radius, &hit);
        goal = invoke<Unk_Vec4>(p, 0xb70, &goal);
    }
    auto ch = (Character*)p;
    auto nav = sub_08681a0(ch);
    auto map = nav->m_pNavMap;
    auto cell = (start.m - field<Unk_Vec4>(map, 0x3880).m) * _mm_set1_ps(field<float>(map, 0x3894));
    bool valid = sub_0bf3250(&field<Unk_Bitmap2d>(map, 0xe20), (float*)&cell);
    Unk_Vec4 out(_mm_blend_ps(goal.m, desired.m, 2));
    if (g_15761d0[0x1fd]) frame.GetParentSpace();
    auto mesh = valid ? sub_08990d0((Unk_NavMeshHandle*)nav) : nullptr;
    Unk_NavMeshProbe probe;
    if (mesh) {
        float radius = 3 * sub_0870f40(p, true);
        float limit = 3 * GetProcessDeltaTime();
        Unk_Vec4 step(_mm_set1_ps(limit));
        probe.m_pos = start;
        sub_0873d30(&probe.m_pos, map, (U8*)map + 0x2a60, &start, &goal, &step);
        probe.m_radius = radius;
        sub_089da70(mesh, &probe);
        if (!probe.m_pPoly) {
            Unk_FindNavMeshParams query = {};
            query.m_pos.m = rotate(parent->m_rot.m, probe.m_pos.m) + parent->m_pos.m;
            query.m_radius = radius;
            query.m_yThreshold = 1.5f;
            query.m_bindSpawnerId = g_1133080;
            sub_089a6e0(g_1520860, &query);
            mesh = query.m_pMesh;
            probe.m_pPoly = query.m_pPoly;
            if (query.m_pPoly) probe.m_nearest.m = toLocal(*parent, query.m_nearestPos);
        }
        if (probe.m_pPoly) {
            out = probe.m_nearest;
            if (distanceXZ582(out.m - goal.m) > .01f)
                out = sub_05c5c20(this, p, mesh, probe.m_pPoly, out, goal, limit);
            out = sub_0874130(ch, mesh, probe.m_pPoly, &out, limit);
        }
    }
    if (!mesh || !probe.m_pPoly)
        sub_0871150(p, &out, &start, &goal, true);
    out.m = _mm_blend_ps(out.m, desired.m, 2);
    parent = frame.GetParentSpace();
    return Unk_Vec4(rotate(parent->m_rot.m, out.m) + parent->m_pos.m);
}
