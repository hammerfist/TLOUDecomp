// TU 579. Reconstruction by player9. Methods assigned by vtable slots.
#include "unk/player-melee-control.h"
void sub_05d3910(Process*, BoundFrame&, bool, bool);
void sub_05d3910(Process*, BoundFrame&, bool, bool);
void sub_05d3910(Process*, BoundFrame&, bool, bool);
void sub_05d3910(Process*, BoundFrame&, bool, bool);
inline void* operator new(size_t, void* p) { return p; }

#define CONTROL_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/melee/player-melee-control.cpp"

namespace {
template<class T>
T& field(void* p, U32 offset)
{
    return *reinterpret_cast<T*>(static_cast<U8*>(p) + offset);
}
Process* resolve(const Unk_MeleeHandle& h)
{
    return Unk_ProcessFromHandle(h.m_pRec, h.m_id);
}
// Q14: Check the player record before fetching the ID from the handle.
Process* resolvePlayer(const Unk_MeleeHandle& player)
{
    if (!player.m_pRec)
        return NULL;
    return resolve(player);
}
void inform(Process* owner, U32 slot, Process* action)
{
    auto* p = field<void*>(owner, 0x1170);
    auto* fn = field<void*>(field<void*>(p, 0), slot);
    reinterpret_cast<void (*)(void*, Process*)>(fn)(p, action);
}
void* animControl(Process* player)
{
    return sub_07dcc00(reinterpret_cast<NdGameObject*>(player));
}
}

namespace {
// [V] Quaternion vector rotation and composition at 0x5b6b64 and 0x5b6bcc.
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

namespace {
bool hasFlag28(Process* action, bool first)
{
    auto* record = action ? sub_05d4110(action) : nullptr;
    if (!record)
        return false;
    auto* side = *reinterpret_cast<const U8* const*>(record + (first ? 0x20 : 0x28));
    return side && side[0x28];
}
template<class T>
T callSlot(void* p, U32 offset)
{
    auto* fn = field<void*>(field<void*>(p, 0), offset);
    return reinterpret_cast<T (*)(void*)>(fn)(p);
}
}

// @func 0x005b5a10
Process* sub_05b5a10(Character* a, Character* b, int mode)
{
    return sub_05b5a20(a, b, mode);
}

// @func 0x005b6380
void* ProcessMeleeCameraLight::TypeFactory(void*, void* mem)
{
    if (!mem)
        mem = ::operator new(sizeof(ProcessMeleeCameraLight));
    auto* light = new (mem) ProcessMeleeCameraLight;
    field<Unk_ProcessHandleRec*>(light, 0x590) = nullptr;
    field<U32>(light, 0x598) = 0;
    return light;
}

// @func 0x005b63f0
Unk_ProcessStateObj* ProcessMeleeCameraLight::On::StateFactory(const Unk_StateRecord* record, void*)
{
    auto* state = new On;
    state->m_pRecord = record;
    return state;
}

// @func 0x005b6420
void ProcessMeleeCameraLight::vf_648()
{
    sub_0a802a0(this, &g_15f7d20);
}

// @func 0x005b6470
Unk_14c4430* sub_05b6470()
{
    return new Unk_14c4be8;
}

// @func 0x005b6510 sym=_ZN23ProcessMeleeCameraLightD1Ev
// @func 0x005b6520 sym=_ZN23ProcessMeleeCameraLightD0Ev
ProcessMeleeCameraLight::~ProcessMeleeCameraLight()
{
}

// @func 0x005b6540
void ProcessMeleeCameraLight::vf_158()
{
    g_160f600[index].active = 0;
    auto notify = [](Unk_ProcessHandleRec* rec, U32 id) {
        Unk_BoxedValue result, args[4] = {};
        sub_0a71ca0(&result, nullptr, 0, 0xf94e2f06, rec, id, &args[0], &args[1], &args[2], &args[3]);
    };
    notify(field_5a0.m_pRec, field_5a0.m_id);
    if (flags & 1) {
        const U32 ids[] = {0x1537bd2d, 0x14fef648, 0xf2e3e280, 0x8b378975};
        for (U32 i = 0; i < 4; ++i) {
            if (flags & (2u << i)) {
                auto* p = sub_0a7a3d0(&g_1769bb0, ids[i]);
                notify(p ? p->m_pHandle : nullptr, p ? p->field_8c : 0);
            }
        }
    }
    NdGameObject::vf_158();
}

// @func 0x005b6940 sym=_ZN23ProcessMeleeCameraLight2OnD1Ev
// @func 0x005b6950 sym=_ZN23ProcessMeleeCameraLight2OnD0Ev
ProcessMeleeCameraLight::On::~On()
{
}

// @func 0x005b6970
void ProcessMeleeCameraLight::On::Update()
{
    sub_05b69c0();
    ProcessDynLight::On::Update();
    auto* light = static_cast<ProcessMeleeCameraLight*>(m_pOwner);
    if (light->stopping && field<float>(light, 0x414) < 0.01f)
        sub_0a7f5a0(light);   // the KillTree wrapper, not KillTree itself
}

// @func 0x005b69c0
void ProcessMeleeCameraLight::On::sub_05b69c0()
{
    auto* light = static_cast<ProcessMeleeCameraLight*>(m_pOwner);
    auto* target = resolve(light->field_5a0);
    Locator loc = target ? g_172db10[field<U32>(target, 0x27d4)].m_loc : field<BoundFrame>(light, 0xd0).GetLocatorWs();

    Unk_BoxedValue arg, result, empty[3] = {};
    arg.m_type = 12;
    sub_0becb40(reinterpret_cast<void**>(&arg), &loc);
    sub_0a71ca0(&result, nullptr, 0, 0x5cc41a10, m_pOwner->m_pHandle, m_pOwner->field_8c,
                &arg, &empty[0], &empty[1], &empty[2]);

    BoundFrame frame(loc, Unk_Binding());
    auto offset = rotate(loc.m_rot.m, light->field_4b0.m_pos.m);
    frame.sub_0a7c000(Unk_Vec4(_mm_add_ps(offset, loc.m_pos.m)));
    auto rotation = light->field_4b0.m_rot.m;
    frame.sub_0a7c0a0(Unk_Vec4(compose(frame.GetLocatorWs().m_rot.m, rotation)));
    frame.GetLocatorWs();
    auto& slot = g_160f600[light->index];
    slot.active = light->stopping ^ 1;
    slot.loc = frame.GetLocatorWs();
    g_160f600[light->index].value = field<float>(light, 0x404);
    float scale = 1.0f - g_15f3600[0].field_64;
    scale = !(scale <= 1.0f) ? 1.0f : scale >= 0.0f ? scale : 0.0f;
    field<float>(light, 0x414) = scale * light->intensity;
}

// @func 0x005b6d50 sym=_ZN11Unk_14c4be8D1Ev
// @func 0x005b6da0 sym=_ZN11Unk_14c4be8D0Ev
Unk_14c4be8::~Unk_14c4be8()
{
}

// @func 0x005b6df0
void Unk_14c4be8::Init(U32 animId, bool flag, Process* pChar, Process* pAction)
{
    field_2da = field_2d9 = 0;
    field_2c0 = 0x49d93e76;
    flags[2] = field_160 = 0;
    RECON_ASSERT(pChar && pChar->field_30 == 0xa5a63e9b, "pChar && pChar->IsType(StringId(0xa5a63e9bU))",
                 CONTROL_FILE, "Init", 0x248);
    inform(pChar, 0xb8, pAction);
    player.m_pRec = pChar ? pChar->m_pHandle : nullptr;
    player.m_id = pChar ? pChar->field_8c : 0;
    m_pAction = pAction;
    length = 0.0f;
    auto id = sub_09f9960(animControl(pChar), animId).m_animId;
    field<U32>(this, 0x100) = id;
    field_104 = flag;
    if (auto* entry = sub_09f99e0(animControl(pChar), id))
        length = sub_09dc500(entry) * 30.0f;
    field_13c = 1;
    field_144 = -1;
    field_148 = sub_0c6f700();
    flags[0] = flags[1] = flags[3] = 0;
    field_1d4 = -1.0f;
    field_2d8 = 0;
}

// @func 0x005b6f60
void Unk_14c4be8::vf_18()
{
    auto* p = player.m_pRec->m_pProcess;
    if (g_177157b | g_177157c)
        CheckProcessAccessConflict(p);
    if (g_177157d)
        RecordProcessAccess(p, "", 0, "");
    __builtin_ia32_lfence();
    p->field_46 = 1;
    __builtin_ia32_sfence();
    inform(p, 0xc0, m_pAction);
}

// @func 0x005b8a80
void Unk_14c4be8::vf_38()
{
    if (auto* p = resolve(light)) {
        static_cast<ProcessMeleeCameraLight*>(p)->stopping = 1;
        light.m_pRec = nullptr;
        light.m_id = 0;
    }
    sub_05b31b0();
    field_20.sub_05c76d0();
    EndInternal(true);
}

// @func 0x005b8b40
bool Unk_14c4be8::vf_40()
{
    return sub_05d4d90(m_pAction, 0x4a) != nullptr;
}

// @func 0x005b8b60
float Unk_14c4be8::vf_48()
{
    auto* p = resolve(player);
    if (!p || !sub_05bb610())
        return -1.0f;
    auto* state = sub_09fbd50(sub_09fad80(animControl(p)));
    const float phase = state->sub_09e2e50();
    return sub_05d2320(phase * vf_50());
}

// @func 0x005b8c50
float Unk_14c4be8::vf_50()
{
    return sub_05d2320(length);
}

// @func 0x005b8c60
Unk_ProcessHandle Unk_14c4be8::vf_58()
{
    return {player.m_pRec, player.m_id};
}

// @func 0x005b8c70
Process* Unk_14c4be8::vf_60()
{
    return resolvePlayer(player);
}

// @func 0x005b8d00
void Unk_14c4be8::vf_70(const BoundFrame& apRef)
{
    SetApRefOnCurrentState(sub_09fad80(animControl(resolve(player))), apRef);
}

// @func 0x005b9070
void Unk_14c4be8::vf_80(float value)
{
    if (auto* p = resolve(player))
        field<float>(sub_09fa7b0(animControl(p)), 0xec) = value;
}

// @func 0x005b9110
float Unk_14c4be8::vf_88()
{
    if (auto* p = resolve(player))
        return field<float>(sub_09fa7b0(animControl(p)), 0xec);
    return 1.0f;
}

// @func 0x005b91b0
bool Unk_14c4be8::vf_90()
{
    auto* p = resolvePlayer(player);
    return p && field<U32>(sub_09f9630(animControl(p)), 0xf8) != 0;
}

// @func 0x005b95e0
bool Unk_14c4be8::vf_a8()
{
    const U8 mode = sub_05b3650();
    if (mode >= 3) {
        RECON_ASSERT(mode == 3, "false && \"Unimplemented melee move mode\"", CONTROL_FILE, "FallCheck", 0x76b);
        return false;
    }
    auto* record = sub_05d4110(m_pAction);
    if (!record[0x88] && !sub_05d4d90(m_pAction, 0x26)) {
        if (sub_05d4d90(m_pAction, 0x25))
            return false;
        if (!record[0x89] && !sub_05d4d90(m_pAction, 0x24))
            return false;
    }
    return sub_04a9c70(reinterpret_cast<Character*>(resolve(player)));
}

// @func 0x005b9780
U32 Unk_14c4be8::vf_c0()
{
    return instanceId;
}

// @func 0x005b9790
void Unk_14c4be8::vf_d0()
{
    EndInternal(false);
}

// @func 0x005b97a0
void Unk_14c4be8::vf_d8()
{
    EndInternal(true);
}

// @func 0x005b97b0
void Unk_14c4be8::vf_e0()
{
    sub_05b3860();
    EndInternal(true);
}

// @func 0x005b97e0
void Unk_14c4be8::vf_e8()
{
    EndInternal(true);
}

// @func 0x005b97f0
float Unk_14c4be8::vf_f0()
{
    auto* p = resolvePlayer(player);
    if (!sub_05bb610())
        return -1.0f;
    auto* state = sub_09fbd50(sub_09fad80(animControl(p)));
    const float phase = state->sub_09e2e50();
    const float otherPhase = sub_09e2e70(state);
    if (phase == otherPhase)
        return 0.0f;
    return sub_05d2320(otherPhase * vf_50());
}

// @func 0x005b9900
void sub_05b9900(void*)
{
    // [V] Empty complete destructor, vtable 0x14c4d00.
}

// @func 0x005b9910
void sub_05b9910(void* self)
{
    ::operator delete(self);
}

// @func 0x005ba090
void Unk_14c4be8::sub_05ba090(Locator& delta)
{
    auto* p = resolve(player);
    const bool fixed = hasFlag28(m_pAction, field_104);
    BoundFrame ap;
    sub_09ce530(sub_09fad80(animControl(p)), &ap);
    if (!fixed && sub_05d57b0(m_pAction)) {
        auto position = field<BoundFrame>(m_pAction, 0x100).GetLocatorWs().m_pos.m;
        auto correction = _mm_sub_ps(position, ap.GetLocatorWs().m_pos.m);
        ap.sub_0a7c000(Unk_Vec4(_mm_add_ps(correction, ap.GetLocatorWs().m_pos.m)));
        delta.m_pos.m = _mm_add_ps(correction, delta.m_pos.m);
        SetApRefOnCurrentState(sub_09fad80(animControl(p)), ap);
    }
    auto* collision = &field<Unk_NdPlayerCollision>(p, 0x1e30);
    auto point = [&]() { return Unk_Vec4(_mm_blend_ps(delta.m_pos.m, _mm_set1_ps(1.0f), 8)); };
    sub_07f75e0(collision, point(), delta.m_rot);
    SetVelocityFromDelta(collision, point());
}

// @func 0x005ba2e0
void Unk_14c4be8::sub_05ba2e0()
{
    auto* p = reinterpret_cast<NdLocatableObject*>(resolve(player));
    auto position = sub_05e1840(p->m_boundFrame.GetLocatorWs().m_pos);
    auto delta = _mm_sub_ps(position.m, p->m_boundFrame.GetLocatorWs().m_pos.m);
    if (_mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(delta, delta))) < 0.01f)
        return;
    BoundFrame ap;
    sub_09ce530(sub_09fad80(animControl(p)), &ap);
    if (!hasFlag28(m_pAction, field_104)) {
        ap.sub_0a7c000(Unk_Vec4(_mm_add_ps(delta, ap.GetLocatorWs().m_pos.m)));
        SetApRefOnCurrentState(sub_09fad80(animControl(p)), ap);
        if (sub_05d57b0(m_pAction))
            sub_05d3910(m_pAction, ap, true, true);
    }
    p->sub_07cde20(position);
}

// @func 0x005ba8b0
void Unk_14c4be8::EndInternal(bool flag)
{
    if (field_2da)
        return;
    field_2da = 1;
    field_20.sub_05c76d0();
    // Q14: Read the handle record before its ID at the light and player checks.
    if (auto* p = light.m_pRec ? resolve(light) : nullptr) {
        static_cast<ProcessMeleeCameraLight*>(p)->stopping = 1;
        light.m_pRec = nullptr;
        light.m_id = 0;
    }
    sub_05bac30(flag);
    if (flag && resolvePlayer(player) &&
        !callSlot<bool>(player.m_pRec ? resolve(player) : nullptr, 0x6c0)) {
        auto* p = resolvePlayer(player);
        if (!sub_0a7de90(p))
            callSlot<void>(p, 0xac0);
    }
    if (g_151f734[0x22]) {
        sub_0c84ff0(0x16, 1);
        sub_0c84ff0(0x16, 0);
    }
    if (resolvePlayer(player)) {
        auto* p = player.m_pRec->m_pProcess;
        if (g_177157b | g_177157c)
            CheckProcessAccessConflict(p);
        if (g_177157d)
            RecordProcessAccess(p, "", 0, "");
        __builtin_ia32_lfence();
        p->field_46 = 1;
        __builtin_ia32_sfence();
        callSlot<void>(field<void*>(p, 0x1170), 0xb0);
    }
    field<U8>(m_pAction, 0x227) = 0;
}

// @func 0x005bb610
bool Unk_14c4be8::sub_05bb610()
{
    auto* p = resolvePlayer(player);
    return p && sub_09cdde0(sub_09fad80(animControl(p)), instanceId) == 0x10;
}

// @func 0x005bb6e0
void sub_05bb6e0()
{
    g_15f7c60 = 0;
    for (auto& h : g_15f7c70) {
        h.m_pRec = nullptr;
        h.m_id = 0;
    }
    const char* name = "ProcessMeleeCameraLight";
    const U32 id = StringToStringId(name, true);
    const U32 parent = StringToStringId("ProcessDynLight", true);
    sub_0beb8e0(&g_15f7c90, const_cast<char*>(name), id, ProcessMeleeCameraLight::TypeFactory, 0x10000, parent);
    __cxa_atexit(reinterpret_cast<void (*)(void*)>(sub_0bebaa0), &g_15f7c90, g_1520448);
    sub_001b9a0(&g_15f7d20, name, "On", ProcessMeleeCameraLight::On::StateFactory, StringToStringId("On", true), 6);
}




// TU 579 additions by player10. [V] Method slots 0x14c4bf8.
// Use ABI views for slots receiving extra registers beyond the provisional base declarations.
#include "unk/game-ai.h"
#include "unk/leg-ik.h"
#include "unk/joint-modifiers.h"
#include "unk/ndlib-util.h"
#include <float.h>
#include <math.h>

void sub_05d3910(Process*, BoundFrame&, bool, bool);
Process* sub_05d53b0(Process*);
Process* sub_05d5440(Process*);
Process* sub_05d54f0(Process*);
void* sub_05dfce0(Process*, Process*);
float sub_05d2300(void*);
int sub_05e2e90(Process*);
namespace {
using Ctrl579 = Unk_14c4be8;
template<class R, class... A> R call579(void* obj, int slot, A... args)
{
    auto fn = field<void*>(field<void*>(obj, 0), slot);
    return reinterpret_cast<R(*)(void*, A...)>(fn)(obj, args...);
}
template<class T> const T& read579(const void* p, U32 off)
{
    return *reinterpret_cast<const T*>(static_cast<const U8*>(p) + off);
}
__m128 norm579(__m128 q) { return q * UnkV_RsqrtNR(UnkV_Dot4(q,q)); }
__m128 axis579(__m128 q) { return rotate(q, _mm_setr_ps(0,0,1,0)); }
bool npc579(Process* ch) { return ch && Unk_TypeRecordIsA(field<void*>(ch, 0x38), g_156feb0); }
void adjust579(Process* ch, float offset)
{
    auto mods = call579<Unk_JointModifiers*>(ch, 0x310);
    call579<void>((void*)mods->GetModifier(1), 0x90, offset);
}
}

// @func 0x005b6430
bool sub_05b6430(void* p, void*, U32 id)
{
    // Q14: early returns (the conditional expression folds the compares into setcc/or).
    if (*field<U8*>(p, 0x50)) {
        if (id == 0x147ec71f || id == 0x46193678)
            return true;
    } else {
        if (id == 0xb326f4ff || id == 0xe1410598)
            return true;
    }
    return false;
}

void sub_05b8db0(Ctrl579*, const Unk_LegIkHeightsResult*, Process*, Process*)
    __asm__("_ZN11Unk_14c4be85vf_78Ev");
// @func 0x005b8db0 sym=_ZN11Unk_14c4be85vf_78Ev
void sub_05b8db0(Ctrl579* self, const Unk_LegIkHeightsResult* heights, Process* npc, Process* other)
{
    auto pl = resolve(self->player);
    call579<void>(field<void*>(pl, 0x1088), 0x3b0, .2f);
    if (self->sub_05b3650() || !Unk_ProcessFromHandleNoMark(self->player.m_pRec, self->player.m_id) ||
        !sub_05d57b0(self->m_pAction) || !npc579(npc)) return;
    auto ik = field<void*>(pl, 0x10b0);
    auto local = call579<Unk_LegIkHeightsResult>(ik, 0xf0);
    if (!local.m_valid || call579<bool>(npc, 0x6c0)) return;
    float base = field<float>(npc, 0x6a4);
    if (!heights->m_valid) {
        call579<void>(ik, 0xe8, base);
        return;
    }
    auto a = sub_07f1860(local.m_heights);
    auto b = sub_07f1860(heights->m_heights);
    float mid = (a.m_8 + b.m_8 + base) * .5f;
    float lo = __builtin_fmaxf(a.m_0, b.m_0 + base);
    float hi = __builtin_fminf(a.m_4, b.m_4 + base);
    float height = __builtin_fminf(hi, __builtin_fmaxf(lo, mid));
    call579<void>(ik, 0xe8, height);
    adjust579(npc, height - base);
    if (npc579(other)) adjust579(other, height - field<float>(other, 0x6a4));
}

void sub_05b9260(Ctrl579*, float) __asm__("_ZN11Unk_14c4be85vf_a0Ev");
// @func 0x005b9260 sym=_ZN11Unk_14c4be85vf_a0Ev
void sub_05b9260(Ctrl579* self, float weight)
{
    auto pl = (NdLocatableObject*)self->vf_60();
    BoundFrame ref;
    sub_09ce530(sub_09fad80(animControl(pl)), &ref);
    auto before = pl->m_boundFrame.GetLocatorWs();
    auto loc = ref.GetLocatorWs();
    auto offset = UnkQ_InvRotate(before.m_rot.m, loc.m_pos.m - before.m_pos.m);
    auto q = compose(UnkQ_Conj(before.m_rot.m), loc.m_rot.m);
    auto yaw = norm579(_mm_blend_ps(before.m_rot.m, _mm_setzero_ps(), 5));
    pl->sub_07cded0(sub_0cd19b0(before.m_rot, yaw, _mm_set1_ps(weight)));
    auto after = pl->m_boundFrame.GetLocatorWs();
    ref.SetLocatorWs(Locator(after.m_pos.m + rotate(after.m_rot.m, offset), compose(after.m_rot.m, q)));
    self->vf_70(ref);
    if (sub_05d57b0(self->m_pAction)) sub_05d3910(self->m_pAction, ref, true, true);
}

// @func 0x005b9720
void Unk_14c4be8::vf_b8()
{
    auto ch = (Process*)sub_05d51c0(m_pAction);
    if (!ch) return;
    Unk_ProcessHandleRec* const pRec = ch->m_pHandle;
    const U32 id = ch->field_8c;
    other.m_pRec = pRec;
    other.m_id = id;
    if (auto obj = call579<void*>(ch, 0x720)) field_2c0 = sub_06c0f30(obj);
}

namespace {
struct Channels579 {
    I32 count;
    const I32* data;
    bool contains(int index) const {
        for (I32 i = 0; i < count; ++i) if (data[i] == index + 1) return true;
        return false;
    }
};
struct Candidate579 {
    int index;
    void* channel;
    float score;
    int count() const { return read579<U16>(channel, 0); }
};
Locator sample579(void* source, U16 i)
{
    Unk_AnimJointXform x;
    sub_09f27d0(source, i, &x);
    return Locator(x.m_trans.m, x.m_rot.m);
}
Locator anchor579(void* root, void* ap, const Locator& loc)
{
    auto anchor = sample579(ap ? ap : root, 0);
    if (ap) {
        auto q = compose(loc.m_rot.m, UnkQ_Conj(anchor.m_rot.m));
        return Locator(loc.m_pos.m - rotate(q, anchor.m_pos.m), norm579(q));
    }
    return Locator(loc.m_pos.m + rotate(loc.m_rot.m, anchor.m_pos.m),
                   norm579(compose(loc.m_rot.m, anchor.m_rot.m)));
}
}

// [V] The second float and character are unused in this build. The optional
// list is indexed from one, while the returned channel is indexed from zero.
// @func 0x005b4a60
I32 sub_05b4a60(Unk_9f99e0_Entry* anim, Character*, const void* filter, int require,
                const Locator* loc, const Unk_Vec4* offset, float angle, float,
                Unk_CastJob* job, bool* finished, int shortRay)
{
    auto list = (const Channels579*)filter;
    auto root = (void*)sub_09f2960(anim, 0x76655cc5);
    auto ap = (void*)sub_09f2960(anim, 0xeb87513f);
    if (!root) return -1;
    Candidate579 candidates[8];
    int count = 0, rays = 0;
    for (int i = 0; i < 8; ++i) {
        auto channel = (void*)sub_09f2960(anim, sub_0be8750(0x47ca5e64, i+1, true));
        if (!channel || (require && list && !list->contains(i))) continue;
        auto sample = sample579(channel, 0);
        auto anchor = anchor579(root, ap, *loc);
        auto direction = rotate(anchor.m_rot.m, axis579(sample.m_rot.m));
        sub_074a020(0);
        auto camera = sub_074a020(0);
        float score = -UnkV_Dot3(direction, axis579(camera.m_rot.m))[0];
        if (angle > 0 && score < 0) continue;
        candidates[count] = {i, channel, angle > 0 ? score : 1};
        rays += candidates[count++].count();
    }
    if (!count) {
        *finished = true;
        return -1;
    }
    if (sub_0935fa0(job)) {
        sub_0927f80(job);
        *finished = true;
        ScopedTempAllocator work("", 0, "");
        auto indices = new I32[8];
        auto scores = new float[8];
        Process* ignore = nullptr;
        if (GetPlayer(0)) ignore = call579<Process*>(field<void*>(GetPlayer(0), 0x1180), 0x88);
        int valid = 0, ray = 0;
        for (int i = 0; i < count; ++i) {
            auto& c = candidates[i];
            bool clear = true;
            for (int j = 0; j < c.count(); ++j, ++ray) {
                bool blocked = sub_0936800(job, ray, 0);
                if (blocked && ignore) {
                    auto hit = sub_0936bc0(job, ray, 0);
                    blocked = Unk_ProcessFromHandle((Unk_ProcessHandleRec*)hit.m_rec, hit.m_pid) != ignore;
                }
                if (blocked) clear = false;
                if (g_15f8988[0x3e]) {
                    sub_09366b0(job, ray);
                    if (blocked) {
                        sub_0936a50(job, ray, 0);
                        sub_0936a50(job, ray, 0);
                    }
                    sub_09366d0(job, ray);
                }
            }
            if (!clear) continue;
            RECON_ASSERT(valid < 8, "m_size < m_allocSize", CONTROL_FILE, "PushBack", 196);
            indices[valid] = c.index;
            scores[valid++] = c.score;
        }
        float maximum = -FLT_MAX;
        int choice = -1;
        for (int i = 0; i < valid; ++i) {
            float score = scores[i] + (!list || list->contains(indices[i]) ? 100 : 0);
            if (score > maximum) { maximum = score; choice = indices[i]; }
        }
        return choice == -1 && valid ? indices[0] : choice;
    }
    call579<void>(job, 0x10, rays, 1, 0, 0, 0, 0);
    int index = 0;
    for (int i = 0; i < count; ++i) {
        auto& c = candidates[i];
        for (int j = 0; j < c.count(); ++j) {
            auto sample = sample579(c.channel, j);
            auto anchor = anchor579(root, ap, *loc);
            Unk_Vec4 start = anchor.m_pos.m + rotate(anchor.m_rot.m, sample.m_pos.m);
            auto dir = rotate(anchor.m_rot.m, axis579(sample.m_rot.m)) * _mm_set1_ps(10);
            float square = UnkV_Dot3(dir, dir)[0];
            auto delta = anchor.m_pos.m + offset->m - start.m;
            if (square >= FLT_EPSILON) delta = dir * _mm_set1_ps(UnkV_Dot3(delta,dir)[0]/square);
            auto lenSq = UnkV_Dot3(delta, delta);
            float length = UnkV_SafeSqrt(lenSq)[0];
            float limit = shortRay ? __builtin_fminf(length, .5f) : length - .2f;
            Unk_Vec4 end = start.m + UnkV_NormalizeOr(delta, lenSq, _mm_setzero_ps()) * _mm_set1_ps(limit);
            sub_0935fd0(job, index++, &start, &end);
        }
    }
    U64 ignored[2] = {};
    sub_0936160(job, 0x10001a, 0, ignored);
    call579<void>(job, 0x18, "", 0, "", index);
    return -1;
}

// @func 0x005ba540
int sub_05ba540(Ctrl579* self, const void* filter, bool require, float angle)
{
    auto action = self->m_pAction;
    if (!action || self->flags[2]) return -1;
    auto rec = sub_05d4110(action);
    auto clips = (const U32* const*)(rec + 0x20);
    int i = clips[0] && (Process*)sub_05d51e0(action) != resolve(self->player) &&
            (Process*)sub_05d51a0(action) != resolve(self->player) ? 0 :
            clips[1] && (Process*)sub_05d51a0(action) != resolve(self->player) ? 1 : 2;
    if (clips[i]) {
        auto ch = i == 0 ? sub_05d51c0(action) : i == 1 ? sub_05d51e0(action) : sub_05d51a0(action);
        auto ctrl = ch ? animControl((Process*)ch) : nullptr;
        auto entry = ch ? sub_09f99e0(ctrl, clips[i][2]) : nullptr;
        Locator loc;
        if (entry && sub_09ce590(sub_09fad80(ctrl), &loc)) {
            Unk_Vec4 zero = _mm_setzero_ps();
            bool done = false;
            auto index = sub_05b4a60(entry, ch, filter, require, &loc, &zero, angle, .5f,
                                     (Unk_CastJob*)&self->castJob, &done, (rec[0x19] >> 4) & 1);
            if (index != -1) self->flags[2] = done;
            return index;
        }
    }
    self->flags[2] = 1;
    return -1;
}


static MoveActionController* movement579(Process* ch)
{
    return field<MoveActionController*>(ch, 0x1170);
}
static Unk_Mat44 matrix579(const Locator& loc)
{
    Unk_Mat44 m;
    auto q = loc.m_rot.m;
    m.row[0] = rotate(q, _mm_setr_ps(1,0,0,0));
    m.row[1] = rotate(q, _mm_setr_ps(0,1,0,0));
    m.row[2] = axis579(q);
    m.row[3] = _mm_blend_ps(loc.m_pos.m, _mm_set1_ps(1), 8);
    return m;
}

// @func 0x005b9920
void sub_05b9920(Ctrl579* self, Locator& delta, bool clampY)
{
    auto action = self->m_pAction;
    field<bool>(action, 0x227) = false;
    bool moveRef = !hasFlag28(action, self->field_104);
    auto pl = (NdLocatableObject*)resolve(self->player);
    BoundFrame ref;
    sub_09ce530(sub_09fad80(animControl(pl)), &ref);
    if (moveRef && sub_05d57b0(action)) {
        auto shift = field<BoundFrame>(action, 0x100).GetLocatorWs().m_pos.m - ref.GetLocatorWs().m_pos.m;
        ref.sub_0a7c000(ref.GetLocatorWs().m_pos.m + shift);
        delta.m_pos.m += shift;
    }
    auto rec = sub_05d4110(action);
    bool guard = rec[0x88] || sub_05d4d90(action, 0x26);
    if (!guard && !sub_05d4d90(action, 0x25) && !rec[0x89]) sub_05d4d90(action, 0x24);
    Process* ignore = nullptr;
    if (sub_05d57b0(action)) {
        ignore = sub_05d53b0(action);
        if (!ignore) ignore = sub_05d54f0(action);
    }
    if (!ignore && self->field_104 && (sub_05d4110(action)[0x18] & 0x20))
        ignore = (Process*)sub_0095ba0(resolve(field<Unk_MeleeHandle>(action, 0x248)));
    auto collision = &field<Unk_NdPlayerCollision>(pl, 0x1e30);
    bool grounded = sub_07f9950(collision);
    auto& frame = pl->m_boundFrame;
    auto old = frame.GetLocatorWs().m_pos;
    Unk_Vec4 target = frame.GetLocatorWs().m_pos.m + _mm_blend_ps(delta.m_pos.m, _mm_setzero_ps(), 8);
    Unk_14ba1a0 probes;
    probes.m_e4 = .75f;
    probes.m_e8 = 1.35f;
    probes.sub_04b2380(target);
    auto from = frame.GetLocatorWs().m_pos;
    auto pos = sub_07fce40(collision, &from, &target, false, false, ignore, false);
    bool support = probes.sub_04b25e0(true);
    if (guard && grounded && !(sub_07f9950(collision) && support)) {
        sub_07f75e0(collision, old.m - pos.m, _mm_setr_ps(0,0,0,1));
        field<U8>(pl, 0x226c) = 1;
        pos = old;
        field<bool>(action, 0x227) = true;
    }
    if (clampY && pos.m[1] < target.m[1]) pos.m[1] = target.m[1];
    pl->sub_07cde20(pos);
    SetVelocityFromDelta(collision, pos.m - old.m);
    if (moveRef) {
        ref.sub_0a7c000(ref.GetLocatorWs().m_pos.m + (pos.m - target.m));
        SetApRefOnCurrentState(sub_09fad80(animControl(pl)), ref);
        if (sub_05d57b0(action)) sub_05d3910(action, ref, true, true);
    }
    auto q = delta.m_rot.m;
    if (fabsf(q[0]) >= .00001f || fabsf(q[1]) >= .00001f || fabsf(q[2]) >= .00001f)
        pl->sub_07cded0(compose(frame.GetLocatorWs().m_rot.m, q));
}

// @func 0x005b7c40
void Unk_14c4be8::UpdateMovement()
{
    auto pl = resolve(player);
    if (!movement579(pl)->sub_07f4f20(0, false) ||
        field<U32>(movement579(pl)->sub_07f4f20(0, false), 0x1c)) return;
    float rate = sub_05d2300((void*)sub_05d4110(m_pAction));
    field<float>(sub_09fa7b0(animControl(pl)), 0xec) = rate;
    if ((sub_05d4110(m_pAction)[0x1a] & 0x40) && field_2d9 && !sub_05d51c0(m_pAction)) {
        if (!sub_0a7f180(pl, 0x4f875693)) call579<void>(pl, 0x9f0);
        return;
    }
    sub_04a0d50((Character*)pl, field<U8>(pl, 0x1f96));
    auto delta = field<Locator>(pl, 0x1ea0);
    delta.m_pos.m[3] = 0;
    auto mode = sub_05b3650();
    if (mode == 3) sub_05ba090(delta);
    else if (mode <= 2) sub_05b9920(this, delta, mode == 2);
    else {
        RECON_ASSERT(false, "false && \"Unimplemented melee move mode\"", CONTROL_FILE, "UpdateMovement", 0x40f);
        return;
    }
    sub_05ba2e0();
    auto data = (Unk_AnimData*)sub_07dea90(pl);
    auto& frame = field<BoundFrame>(pl, 0xd0);
    data->SetTransform(matrix579(frame.GetLocatorWs()));
    vf_30();
    vf_c8(frame.GetLocatorWs());
}


#include "unk/gamelib-script.h"
#include "unk/state-script.h"
static bool query579(Process* ch, U32 event)
{
    Unk_BoxedValue reply, args[4] = {};
    sub_0a71ca0(&reply, nullptr, 0, event, ch ? ch->m_pHandle : nullptr, ch ? ch->field_8c : 0,
                args, args+1, args+2, args+3);
    return reply.m_type && U8(reply.m_value);
}

static void save579(Unk_MeleeHandle& h, Process* ch)
{
    h.m_pRec = ch ? ch->m_pHandle : nullptr;
    h.m_id = ch ? ch->field_8c : 0;
}

// @func 0x005b5a20
Process* sub_05b5a20(Character* source, Character* player, int mode)
{
    auto pl = (Process*)player;
    if (!query579(pl, 0xb1e5fa22)) return nullptr;
    auto config = (const U32*)LookupPointerOrDefault(mode, nullptr);
    U32 id = config ? *config : 0xec58a924;
    auto& h = g_15f7c70[field<U32>(pl, 0x27d4)];
    if (auto old = Unk_ProcessFromHandle(h.m_pRec, h.m_id)) {
        if (field<U32>(old, 0x5b4) == id) {
            field<U8>(old, 0x5b8) = 0;
            return old;
        }
        sub_0a7f5b0(old);
    }
    Unk_SpawnInfo_14ed1f0 info(0x51388d7a, g_1769bb0.field_108);
    bool active = !config || read579<U8>(config, 4);
    field<void*>(&info, 0x28) = LookupPointerOrDefault(id, nullptr);
    field<Process*>(&info, 0x10) = g_1769bb0.field_108;
    auto light = (ProcessMeleeCameraLight*)sub_0a80bb0(&info, nullptr);
    if (!light) return nullptr;
    save579(field<Unk_MeleeHandle>(light, 0x590), (Process*)source);
    save579(light->field_5a0, pl);
    light->index = field<I32>(pl, 0x27d4);
    const U32 ids[] = {0x1537bd2d, 0x14fef648, 0xf2e3e280, 0x8b378975};
    for (int i = 0; i < 4; ++i) {
        bool enabled = query579(sub_0a7a3d0(&g_1769bb0, ids[i]), 0xb1e5fa22);
        int bit = 2 << i;
        light->flags = (light->flags & ~bit) | (enabled ? bit : 0);
    }
    light->pad_5b4 = id;
    light->stopping = 0;
    light->intensity = field<float>(light, 0x414);
    field<U8>(light, 0x448) = 1;
    light->flags = (light->flags & ~1) | active;
    if (active) for (U32 key : ids) query579(sub_0a7a3d0(&g_1769bb0, key), 0xd935c371);
    h.m_pRec = light->m_pHandle;
    h.m_id = light->field_8c;
    g_160f600[light->index].active = 1;
    return light;
}

void sub_049a280(void*) __asm__("_ZN16Unk_CommonAction16ValidatePointersEv");
struct Unk_DoubleApBlend;
void sub_06fa920(Unk_DoubleApBlend*, Character*);
void sub_06fa6c0(void*, U32, U32, const BoundFrame&, float, float, float, float,
                 U32, U32) __asm__("_ZN17Unk_DoubleApBlendC2EjjRK10BoundFrameffffbb");
void* sub_06c10b0(void*) __asm__("_ZN17ProcessWeaponBase11sub_06c10b0Ev");
extern const uintptr_t vt_14b9260[], vt_14c4cf0[];
static void* newAction579(const uintptr_t* table)
{
    auto a = ::operator new(0x50);
    __builtin_memset(a, 0, 0x50);
    field<void*>(a, 8) = field<void*>(a, 0x10) = a;
    field<I32>(a, 0x1c) = -1;
    field<const uintptr_t*>(a, 0) = vt_14b9260 + 2;
    sub_049a280(a);
    field<const uintptr_t*>(a, 0) = table + 2;
    return a;
}
static U32 state579(bool first, bool bound, bool special, bool alt)
{
    if (!first) return bound ? (alt ? 0xf5707501 : 0xb326f4ff) : (alt ? 0xa2c78c7e : 0xe1410598);
    if (special) return bound ? (alt ? 0xd662c11b : 0x8ca02c5f) : (alt ? 0xdc666607 : 0x7c770f58);
    return bound ? (alt ? 0x32f0e346 : 0x46193678) : (alt ? 0x65471a39 : 0x147ec71f);
}
static void animate579(Process* obj, U32 id, float blend)
{
    Unk_SsAnimateParams params;
    params.m_animId = id;
    field<float>(&params, 0xc) = blend;
    auto ctx = GetContextProcess();
    Unk_BoxedValue reply, args[4] = {};
    args[0].m_type = 15;
    sub_0becb40((void**)args, &params);
    sub_0a71ca0(&reply, ctx ? ctx->m_pHandle : nullptr, ctx ? ctx->field_8c : 0, 0x09a3f435,
                obj->m_pHandle, obj->field_8c, args, args+1, args+2, args+3);
}

// @func 0x005b6fe0
void Unk_14c4be8::Start(void* frame, U8 flag, void* timing, U32 option, float time)
{
    if (g_151f734[0x22]) {
        sub_0c84ff0(22, 1);
        sub_0c84ff0(22, 0);
    }
    auto pl = resolve(player);
    field_2d9 = sub_05d51e0(m_pAction) == (Character*)pl;
    call579<void>(pl, 0xa90);
    U8 mode = sub_05b3650();
    if (mode <= 3) call579<void>(field<void*>(pl, 0x10b0), mode ? 0x98 : 0x60, .2f);
    else RECON_ASSERT(false, "false && \"Unimplemented melee move mode\"", CONTROL_FILE, "Start", 753);

    auto rec = sub_05b3160();
    auto id = field<U32>(this, 0x100);
    auto obj = (NdGameObject*)pl;
    bool mirror = sub_05ec140(flag, rec, obj);
    field<U32>(sub_09f9630(animControl(pl)), 0xf0) = id;
    field<U32>(sub_09f9630(animControl(pl)), 0xf8) = mirror;
    auto rate = sub_05d2300((void*)sub_05d4110(m_pAction));
    field<float>(sub_09fa7b0(animControl(pl)), 0xec) = rate;
    float phase = sub_05ec380(obj, id, sub_05ec300(rec, time, vf_50()));
    auto ctrl = movement579(pl);
    ctrl->sub_07f4e80(0, true);
    ctrl->CreateAction(0);
    auto action = newAction579(vt_14c4cf0);
    field<U32>(action, 0x48) = field<U32>(m_pAction, 0xa8);
    ctrl->sub_07f4cd0(0, (Unk_MoveAction*)action);

    U32 state = state579(field_104, frame != nullptr, rec[1] == 5, sub_05d4110(m_pAction)[0x1a] & 0x80);
    auto layer = sub_09fad80(animControl(pl));
    sub_09ce110(layer, 255);
    float duration = vf_50()/30;
    bool overrideTime = field<U8>(timing, 4);
    if (overrideTime) {
        phase = sub_05ec380(obj, id, field<float>(timing, 0));
        sub_05b36e0(pl, id, mirror, U8(option), field<float>(timing, 0));
    }
    phase = phase < 0 ? 0 : phase > 1 ? 1 : phase;
    float blend = read579<float>(rec, 0x1c);
    float fade = read579<float>(rec, 0x20);
    if (fade < 0) fade = blend;
    blend = __builtin_fminf(blend, duration);
    fade = __builtin_fminf(fade, duration);
    if (!sub_0a7f180(pl, 0xbc9990a7) || sub_05e2e90(m_pAction) >= 2)
        call579<void>(field<void*>(pl, 0x1100), 0x58, __builtin_fminf(blend, .2f));

    auto available = field<I32>(layer, 0x4d8) - I32(sub_09fbc70(layer));
    if (frame && available >= 2 && !(read579<U8>(sub_09fbd50(layer), 0xf8) & 8)) {
        alignas(16) U8 params[0x100];
        sub_06fa6c0(params, state, 1, *(BoundFrame*)frame, blend, fade, fade, phase, 2, 1);
        field<U32>(params, 4) = id;
        params[0xf1] = rec[0x27];
        params[0xf3] = overrideTime;
        sub_06fa920((Unk_DoubleApBlend*)params, (Character*)pl);
        instanceId = field<U32>(params, 0x18);
    } else {
        Unk_AnimFadeParams params;
        params.m_a0 = phase;
        params.m_a4 = blend;
        params.m_a8 = fade;
        params.m_c8 = rec[0x18];
        U16 bits = read579<U16>(rec, 0x26);
        bits = ((bits << 2) & 0x3fc) | ((bits >> 5) & 0x7f8) | (overrideTime << 6);
        if (frame) {
            params.m_apRef = *(BoundFrame*)frame;
            bits |= 0x80;
        } else bits &= 0xff7c;
        field<U16>(&params, 0xc9) = bits & ~0x200;
        instanceId = sub_09cd0d0(layer, state, &params);
    }
    auto item = call579<void*>(pl, 0x720);
    auto inventory = field<void*>(pl, 0x1088);
    bool change = rec[2] == 4 || (rec[2] == 2 && item && sub_06c1510(item)) ||
                  (rec[2] == 3 && item && !sub_06c1510(item));
    if (blend > 0 || !sub_0a7f180(pl, 0xbc9990a7)) call579<void>(ctrl, 0x258);
    field<U32>(this, 0x1d8) = call579<U32>(ctrl, 0x250);
    if (change) {
        call579<void>(inventory, 0x200);
        call579<void>(inventory, 0x1b8);
        call579<void>(inventory, 0x298, 1);
    } else if (rec[2] != 5) call579<void>(inventory, 0x280);
    if (field_104) call579<void>(inventory, 0x298, 1);
    if (auto anim = read579<U32>(rec, 0x2c))
        if (auto current = call579<Process*>(inventory, 0x110)) animate579(current, anim, blend);
    auto& playerFrame = field<BoundFrame>(pl, 0xd0);
    auto& dir = field<Unk_Vec4>(this, 0x150);
    dir = axis579((frame ? (BoundFrame*)frame : &playerFrame)->GetLocatorWs().m_rot.m);
    auto npc = sub_05d53b0(m_pAction);
    if (!npc) npc = sub_05d5440(m_pAction);
    if (npc) {
        auto delta = field<BoundFrame>(npc, 0xd0).GetLocatorWs().m_pos.m - playerFrame.GetLocatorWs().m_pos.m;
        dir = UnkV_NormalizeOr(delta, UnkV_Dot3(delta, delta), dir.m);
    }
    if (auto current = call579<void*>(inventory, 0x110)) {
        auto table = sub_06c10b0(current);
        if (table && field<I32>(table, 0x20) > 0)
            call579<void>(field<void*>(pl, 0x3e8), 0x188, float(field<I32>(table, 0x20)));
    }
    if (call579<Process*>(pl, 0x7f8) && (sub_05d4110(call579<Process*>(pl, 0x7f8))[0x18] & 4))
        sub_0473160(&field<U8>(pl, 0x2528), false, false);
    if ((Process*)sub_05d51e0(m_pAction) == pl && (sub_05d4110(m_pAction)[0x18] & 0x40)) {
        save579(light, sub_05b5a20((Character*)m_pAction, (Character*)pl, 0));
        field_2d8 = 1;
    }
}


extern Unk_CameraConfig g_1588b80;
void* sub_074df10(Unk_CameraManager*, U32);
void sub_00c9870(Unk_NpcManager*, Character*);
void sub_05ee4d0(const U32*, I32);
void sub_02b7790(void*, Character*);
void sub_02b77c0(void*, Character*);
void sub_02b77f0(void*, Character*);
void sub_02b7780(void*);
void sub_02b76b0(void*, Process*, U32);
bool sub_0289740(Character*);
namespace {
CameraControl* camera579(int screen, Unk_CameraConfig& config)
{
    const Unk_CameraConfig* p = &config;
    return sub_028c7d0(screen, &p);
}
void start579(int screen, Unk_CameraConfig& config, float time, void* params)
{
    void* ptr = &config;
    U64 blend = time < 0 ? 0 : (U64(2) << 32) | U32(time * 300);
    sub_028c780(screen, &ptr, 0, &blend, params);
}
}

// @func 0x005b7fc0
void Unk_14c4be8::vf_30()
{
    auto pl = resolve(player);
    if (!pl) return;
    if (!field_2d8) {
        auto mode = field<U32>(g_15f5110, 0x328);
        auto current = resolve(light);
        if (mode && !current)
            save579(light, sub_05b5a20((Character*)m_pAction, (Character*)pl, mode));
        if (!mode && current) {
            field<U8>(current, 0x5b8) = 1;
            save579(light, nullptr);
        }
    }
    int screen = field<I32>(pl, 0x27d4);
    if (sub_05d4110(m_pAction)[0x1b] & 0x20)
        return start579(screen, g_158a780, -1, nullptr);
    if (sub_074df10(sub_0748060(screen), 0xed3c4855)) return;
    auto event = sub_05dfce0(m_pAction, pl);
    auto current = sub_074df10(sub_0748060(screen), 0x19d7b399);
    auto ctrl = movement579(pl);
    if (sub_07be490(&field<Unk_PlayerJoypad>(pl, 0x1cb0), 1) > .2f) {
        if (current && (sub_05d4d90(m_pAction, 0x37) || sub_05d4d90(m_pAction, 0x38)))
            flags[0] = 1;
        flags[1] = 1;
    }
    if (event && !g_15f5110[0x13b] && !flags[0] && field_148 < 1) {
        if (field_144 == -1)
            field_144 = sub_05ba540(this, field<void*>(event, 0x10), field<U8>(event, 0x28) & 4,
                                    field<float>(event, 0x18));
        if (field_144 != -1) {
            auto& key = field<U32>(this, 0x1d8);
            if (current && field<I32>(current, 0x2c4) != field_144) key = call579<U32>(ctrl, 0x258);
            struct Info : Unk_CameraStartInfo { U32 index, key; U16 pad; float scale; U8 reserved[12]; };
            Info info = {};
            field<I32>(&info, 0x54) = field_144;
            field<U32>(&info, 0x58) = key;
            field<float>(&info, 0x60) = 1;
            auto layer = sub_09fad80(animControl(pl));
            auto instance = sub_09cde70(layer, instanceId);
            Unk_CameraAnimSource src = {};
            src.m_pRec = pl->m_pHandle;
            src.m_pid = pl->field_8c;
            src.m_layerId = layer ? field<U32>(layer, 0x20) : 0;
            src.m_instanceId = instance ? read579<U32>(instance, 0x164) : 0;
            src.field_1c = 1;
            src.field_20 = true;
            src.field_28 = 2;
            src.field_2c = key;
            auto params = sub_0736ea0(&src, field_144);
            if (params.field_100) {
                if (!call579<bool>(ctrl, 0x178) && sub_05d4110(m_pAction) &&
                    (sub_05d4110(m_pAction)[0x18] & 0x40)) {
                    Unk_NpcManagerAccess access;
                    sub_00c9870(access.m_pMgr, (Character*)pl);
                }
                start579(screen, g_158aeb0, field<float>(event, 0x18), &info);
                sub_05ee4d0((const U32*)sub_05d4110(m_pAction), field_144);
                auto camera = sub_074df10(sub_0748060(screen), 0x19d7b399);
                if (camera) {
                    flags[3] |= params.field_100;
                    sub_073d790(screen, &src);
                    sub_02b7790(camera, sub_05d51c0(m_pAction));
                    sub_02b77c0(camera, sub_05d51e0(m_pAction));
                    sub_02b77f0(camera, sub_05d51a0(m_pAction));
                    auto npc = sub_05d53b0(m_pAction);
                    if ((Process*)sub_05d51a0(m_pAction) == pl) {
                        npc = (Process*)sub_0095ba0((Process*)sub_05d51e0(m_pAction));
                        sub_02b7780(camera);
                    }
                    if (!npc) npc = sub_05d5440(m_pAction);
                    if (npc) {
                        U32 point = 255;
                        if (sub_0a053b0(sub_07e05f0(npc), &point, 0x4f62cd9d))
                            sub_02b76b0(camera, npc, point);
                    }
                    auto loc = field<BoundFrame>(pl, 0xd0).GetLocatorWs();
                    field<Unk_Vec4>(camera, 0x700) = loc.m_pos.m +
                        rotate(loc.m_rot.m, _mm_setr_ps(-.25f, 1.7f, -.1f, 1.7f));
                    if (params.field_100) return;
                }
            }
        }
    }
    field_144 = -1;
    auto regular = camera579(screen, g_1588b80);
    auto anim = camera579(screen, g_158aeb0);
    auto first = (Process*)sub_05d51c0(m_pAction);
    auto target = resolve(field<Unk_MeleeHandle>(m_pAction, 0x248));
    if (call579<bool>(pl, 0x6c0)) return;
    float blend = call579<float>(ctrl, 0x210);
    bool fallback = !(anim && !flags[0]) &&
        (flags[1] || (!regular && (!first || (call579<bool>(first, 0x6c0) && first != pl))) ||
         !target || call579<bool>(target, 0x6c0));
    if (sub_05d51e0(m_pAction) == GetPlayer(0) && !sub_05d57b0(m_pAction)) {
        blend = .4f;
        fallback = true;
    }
    if (!fallback && flags[3]) return;
    if (!fallback && !camera579(screen, g_1588b80) && !sub_0289740((Character*)pl)) fallback = true;
    start579(screen, fallback ? g_158a780 : g_1588b80, blend, nullptr);
    call579<void>(ctrl, 0x218, -1.f);
}

#include "unk/feature.h"
extern const uintptr_t vt_14b9008[];
extern U8 g_15d5d40[];
bool sub_06c1390(void*) __asm__("_ZN17ProcessWeaponBase11sub_06c1390Ev");
bool sub_06c13d0(void*);
bool sub_06c14d0(void*, bool = false) __asm__("_ZN17ProcessWeaponBase11sub_06c14d0Eb");
void sub_04db5d0(Character*);
void sub_04b0b80(Character*);
void sub_0498530(void*, U32, float, float, const BoundFrame*, int);
void sub_0497fb0(void*, U32, const BoundFrame*);
void sub_0499d40(void*);
struct Unk_PlayerMoveMode;
void sub_04724c0(Unk_PlayerMoveMode*, U32);
void sub_0472bc0(Unk_PlayerMoveMode*, bool);

namespace {
void finish579(MoveActionController* ctrl, U32 anim, bool custom)
{
    ctrl->sub_07f4e80(0, true);
    ctrl->CreateAction(1);
    void* animation = nullptr;
    if (anim) {
        animation = ::operator new(0x90);
        if (anim == 0x2113723f) sub_0498530(animation, anim, .2f, .2f, nullptr, 2);
        else sub_0497fb0(animation, anim, nullptr);
    }
    auto condition = ::operator new(0x10);
    if (custom) sub_0499d40(condition);
    else {
        field<const uintptr_t*>(condition, 0) = vt_14b9008 + 2;
        field<bool>(condition, 8) = anim != 0x2113723f;
    }
    auto action = ::operator new(0x48);
    __builtin_memset(action, 0, 0x48);
    field<const uintptr_t*>(action, 0) = vt_14b9260 + 2;
    field<void*>(action, 8) = field<void*>(action, 0x10) = action;
    field<I32>(action, 0x1c) = -1;
    field<void*>(action, 0x30) = condition;
    field<void*>(action, 0x40) = animation;
    sub_049a280(action);
    ctrl->sub_07f4cd0(0, (Unk_MoveAction*)action);
}
void reset579(Process* pl)
{
    auto inventory = field<void*>(pl, 0x1088);
    if (call579<void*>(inventory, 0x110) &&
        sub_06c0f30(call579<void*>(inventory, 0x110)) == 0x94b0435b)
        call579<void>(inventory, 0x348, .2f);
}
}

// @func 0x005bac30
void Unk_14c4be8::sub_05bac30(bool flag)
{
    sub_05b31b0();
    auto pl = resolve(player);
    if (!pl) return;
    auto ch = (Character*)pl;
    auto ctrl = movement579(pl);
    auto rec = sub_05b3160();
    auto current = ctrl->sub_07f4f20(0, false);
    if (!current || (!field<I32>(current, 0x1c) &&
                     field<U32>(current, 0x48) != field<U32>(m_pAction, 0xa8))) return;
    if (call579<bool>(pl, 0x6c0)) return finish579(ctrl, 0, false);
    if ((sub_05d4110(m_pAction)[0x1a] & 0x40) && field_2d9) {
        bool limited = false;
        if (g_15dee08[0x32]) if (auto t = sub_03f42e0(g_15d5d40, pl)) {
            int offset = 4 * field<I32>(t, 0x214);
            int cap = field<I32>(g_15ff120, 0x5e4 + offset);
            limited = cap > 0 && field<I32>(g_15ff120, 0x5d4 + offset) < cap;
        }
        auto first = (Process*)sub_05d51c0(m_pAction);
        U32 id = 0x49d93e76, netId = 0;
        if (first) if (auto item = call579<void*>(first, 0x720)) {
            if (sub_06c1390(item) || (!limited && sub_06c13d0(item) && !sub_06c14d0(item)))
                id = sub_06c0f30(item);
        }
        if (g_15dee08[0x32]) if (auto t = sub_03f4800(g_15d5d40, (Process*)sub_05d51c0(m_pAction)))
            netId = call579<U32>(t, 0);
        if (auto state = field<void*>(pl, 0x10e8)) call579<void>(state, 0x138, netId, id, 1);
        return call579<void>(pl, 0x9f0);
    }
    if (call579<bool>(pl, 0x6c8)) {
        resolve(other);
        return sub_04db5d0(ch);
    }
    switch (rec[1]) {
    case 1: {
        auto edge = sub_044cfd0(ch);
        field<Unk_FeatureEdgeRef>(pl, 0x24f0).sub_06eba20(edge.m_handle.ToBody(), edge.m_pSrcEdge);
        field<BoundFrame>(pl, 0x2490) = *sub_044cfb0(pl);
        finish579(ctrl, 0x2113723f, false);
        if (flag) call579<void>(pl, 0xa38);
        return;
    }
    case 2: return sub_04b0b80(ch);
    case 4:
        finish579(ctrl, 0x41c84248, false);
        if (flag) call579<void>(pl, 0xad8);
        return;
    case 5:
        finish579(ctrl, 0, false);
        if (flag) sub_04b1590(ch);
        return reset579(pl);
    case 6: {
        auto mode = (Unk_PlayerMoveMode*)&field<U8>(pl, 0x2528);
        sub_0473160(mode, true, false);
        sub_0472bc0(mode, true);
        sub_04724c0(mode, sub_0472860(mode));
        reset579(pl);
        // fall through
    }
    case 0: {
        auto def = sub_05d4110(m_pAction);
        bool custom = def[0x88] || sub_05d4d90(m_pAction, 0x26);
        if (!custom && !sub_05d4d90(m_pAction, 0x25) && !def[0x89]) sub_05d4d90(m_pAction, 0x24);
        reset579(pl);
        finish579(ctrl, 0x41c84248, custom);
        if (flag) sub_04b1590(ch);
        return;
    }
    case 7:
        return call579<void>(pl, call579<bool>(field<void*>(pl, 0x1180), 0x48, 0, 0) ? 0xab0 : 0xac0);
    default:
        // The message argument fetches the action's record for its name; this build prints "".
        RECON_ASSERTF(false, "false", CONTROL_FILE, "EndInternal", 0x6c2,
                      "exit mode not implemented: %s", (sub_05d4110(m_pAction), ""));
    }
}
