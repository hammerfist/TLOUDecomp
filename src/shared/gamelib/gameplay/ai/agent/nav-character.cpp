// c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/ai/agent/nav-character.cpp
// TU 874, 0x866f20..0x8737c5, 235 functions. Unique .cpp path string. Owner player8.
// INFERRED: offset-based views and virtual prototypes in player-nav-character.h.
// State identities follow descriptor registration at 0x883bf0.
#include "unk/player-nav-character.h"
#include <stdio.h>
#include <stdarg.h>

using namespace NavDetail;

#define NAV_CHAR_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/ai/agent/nav-character.cpp"

// INFERRED: an inlined world-translation accessor; its Locator temporary shares one stack slot
// between calls (0x86c220).
static inline Unk_Vec4 TranslationWs(BoundFrame& frame)
{
    return frame.GetLocatorWs().m_pos;
}

// Q14: UnkQ_InvRotate with the second product of the first cross product evaluated first.
static inline __m128 InvRotateB(__m128 q, __m128 v)
{
    __m128 b = _mm_mul_ps(q, _mm_permute_ps(v, 9));
    __m128 t = _mm_sub_ps(_mm_mul_ps(_mm_permute_ps(q, 9), v), b);
    __m128 u = _mm_permute_ps(t, 9);
    __m128 c = _mm_mul_ps(q, t);
    __m128 wu = _mm_mul_ps(UnkV_Splat3(q), u);
    __m128 f = _mm_sub_ps(_mm_permute_ps(c, 9), _mm_mul_ps(q, _mm_permute_ps(u, 9)));
    __m128 g = _mm_add_ps(wu, _mm_permute_ps(f, 9));
    return _mm_add_ps(v, _mm_add_ps(g, g));
}

// @func 0x000866f20
void* sub_0866f20(void*, void*)
{
    return nullptr;
}

// @func 0x000866f30
Process* sub_0866f30(Process* p)
{
    if (!p) return nullptr;
    U32 bit = field<U32>(g_167af58, 0x14);
    auto* type = field<void*>(p, 0x38);
    U64 mask = field<U64>(type, 0x20 + (bit >> 6) * 8);
    return (mask >> (bit & 63)) & 1 ? p : nullptr;
}

// @func 0x000866f70
NdGameObject* sub_0866f70(Process* p)
{
    if (!p) return nullptr;
    U32 bit = field<U32>(g_167af58, 0x14);
    auto* type = field<void*>(p, 0x38);
    U64 mask = field<U64>(type, 0x20 + (bit >> 6) * 8);
    return (mask >> (bit & 63)) & 1 ? static_cast<NdGameObject*>(p) : nullptr;
}

// @func 0x000866fb0
void* sub_0866fb0(void* out, Unk_NavCharacter* p)
{
    auto* frame = static_cast<BoundFrame*>(out);
    sub_0a7b8e0(frame);
    __builtin_memset(&field<U8>(out, 0x60), 0, 16);
    field<U32>(out, 0x70) = 3;
    field<U32>(out, 0x80) = 0;
    field<U16>(out, 0x7c) = 0;
    __builtin_memset(&field<U8>(out, 0x74), 0, 8);
    *frame = field<BoundFrame>(p, 0xd0);
    field<U8>(out, 0x7c) = sub_0867170(p);
    field<U32>(out, 0x70) = sub_08671d0(p);
    field<U32>(out, 0x74) = field<U32>(machine(p), 0x12c);
    field<Unk_Vec4>(out, 0x60) = slot<Unk_Vec4>(p, 0x660);
    field<U32>(out, 0x80) = 0;
    field<U8>(out, 0x7d) = 0;
    if (!field<U8>(out, 0x7c) && machine(p)->m_pState) {
        U32 id = field<U32>(machine(p)->m_pState->field_10, 0x10);
        if (id == 0x3353b841 || id == 0x85b18d4b) {
            field<U8>(out, 0x7c) = 1;
            field<U32>(out, 0x70) = field<U32>(p, 0x668);
        }
    }
    if (field<void*>(p, 0x610)) {
        if (auto* c = controller(p, 0x38)) {
            using Fn = U32 (*)(void*, U32, U8*, int);
            auto fn = field<Fn>(field<void*>(c, 0), 0x198);
            field<U32>(out, 0x80) = fn(c, field<U32>(out, 0x70), &field<U8>(out, 0x90), 4);
        }
    }
    return out;
}

// @func 0x000867170
bool sub_0867170(Unk_NavCharacter* p)
{
    auto* locomotion = controller(p, 0x38);
    RECON_ASSERT(locomotion, "pLocomotionController", NAV_CHAR_FILE, "IsMoving", 0x590);
    return slot<bool>(locomotion, 0x130);
}

// @func 0x0008671d0
U32 sub_08671d0(Unk_NavCharacter* p)
{
    auto* locomotion = controller(p, 0x38);
    RECON_ASSERT(locomotion, "pLocomotionController", NAV_CHAR_FILE, "GetCurrentMotionType", 0x570);
    return slot<U32>(locomotion, 0x108);
}

// @func 0x000867230
void sub_0867230(void* entry, Character* p, const Unk_Vec4* pos)
{
    auto* parent = field<BoundFrame>(p, 0xd0).GetParentSpace();
    const __m128 offset = _mm_sub_ps(pos->m, parent->m_pos.m);
    auto local = InvRotateB(parent->m_rot.m, offset);
    _mm_storeu_ps(&field<float>(entry, 0x60), local);
    field<U8>(entry, 0x58) = 1;
}

// @func 0x0008672c0
void sub_08672c0(Unk_NavCharacter* p)
{
    sub_07be6f0(reinterpret_cast<Character*>(p));
    field<void**>(p, 0) = vt_14e45b8;
    field<void*>(p, 0x5e8) = nullptr;
    auto& bits = field<U16>(p, 0x5f0);
    bits = (bits & 0x401) | ((g_15207a0[2] ^ 1) << 3) | 0x8070;
    field<U8>(p, 0x5f2) = 0;
    auto clear = [p](size_t offset, size_t count) {
        __builtin_memset(&field<U8>(p, offset), 0, count);
    };
    clear(0x648, 12);
    clear(0x5f8, 0x48);
    clear(0x658, 0x1c);
    _mm_storeu_ps(&field<float>(p, 0x674), _mm_setr_ps(1, 0, 0, 0));
    clear(0x6d0, 0x30);
    field<Unk_Vec4>(p, 0x710) = _mm_setr_ps(0, 1, 0, 0);
    field<U32>(p, 0x720) = 0;
    clear(0x728, 10);
    field<U16>(p, 0x732) = 0xffff;
    clear(0x760, 12);
    clear(0x770, 0xa0);
    field<float>(p, 0x770) = 11;
    field<float>(p, 0x808) = 10;
    field<float>(p, 0x80c) = 90;
    field<float>(p, 0x814) = 3;
    field<float>(p, 0x818) = 8;
    field<float>(p, 0x7c4) = 0.25f;
    field<U32>(p, 0x810) = 0;
    field<float>(p, 0x81c) = 360;
    new (&field<Unk_LipSyncWeight>(p, 0x820)) Unk_LipSyncWeight;
    auto sentinel = _mm_setr_ps(0, 0, 10000, 0);
    field<Unk_Vec4>(p, 0x840) = sentinel;
    clear(0x8f8, 12);
    clear(0x908, 12);
    clear(0x938, 12);
    field<U32>(p, 0x990) = 0;
    field<U32>(p, 0x9e8) = 0;
    field<void*>(p, 0x9f0) = nullptr;
    clear(0x920, 0x11);
    auto* filter = &field<Unk_9e7760_State>(p, 0xa00);
    sub_09e7720(filter);
    field<U8>(p, 0x732) = g_115ae20.m_value;
    field<U8>(p, 0x733) = g_115ae20.m_value;
    clear(0x690, 16);
    auto* entries = ::operator new[](0x40);
    if (!field<void*>(p, 0x908)) {
        field<void*>(p, 0x908) = entries;
        field<U32>(p, 0x910) = 4;
    }
    clear(0x998, 0x50);
    for (U32 i = 0; i < 3; ++i) {
        field<Unk_Vec4>(p, 0x850 + i * 16) = sentinel;
        field<U8>(p, 0x880 + i) = i == 0;
    }
    for (U32 i = 0; i < 6; ++i) {
        field<Unk_Vec4>(p, 0x890 + i * 16) = sentinel;
        field<U8>(p, 0x8f0 + i) = 1;
    }
    sub_09e7740(filter);
}

// @func 0x000867600
void sub_0867600(void* p)
{
    field<void**>(p, 0) = vt_14e45b8;
    auto*& actions = field<Unk_NavActions*>(p, 0x610);
    if (actions) {
        sub_08746b0(actions);
        actions = nullptr;
    }
    auto*& modifiers = field<Unk_JointModifiers*>(p, 0x618);
    if (modifiers) {
        sub_0a0d040(modifiers);
        if (modifiers) sub_0c81050(modifiers);
        modifiers = nullptr;
    }
    auto*& probe = field<Unk_WaterProbeUser*>(p, 0x630);
    if (probe) {
        probe->sub_0948690();
        probe = nullptr;
    }
    auto* entries = field<U8*>(p, 0x628);
    auto*& detectors = field<U8*>(p, 0x638);
    if (entries && detectors) {
        U32 count = 0;
        while (field<U32>(entries, size_t(count) * 0x18)) ++count;
        for (I64 i = 0; i < I32(count * 2); ++i)
            field<Unk_WaterDetector>(detectors, i * 0x90).sub_0948a20();
        if (detectors) sub_0c81070(detectors);
        detectors = nullptr;
    }
    if (auto* control = field<Unk_NavControl*>(p, 0x5f8)) control->sub_089e1d0(nullptr);
    if (machine(p)) {
        sub_087b910(machine(p));
        field<Machine*>(p, 0x600) = nullptr;
    }
    if (auto* data = field<void*>(p, 0x648)) {
        if (g_167aff0) g_167aff0(p, data);
        field<void*>(p, 0x648) = nullptr;
        __builtin_memset(&field<U8>(p, 0x658), 0, 16);
    }
    static_cast<Character*>(p)->Character::~Character();
}

// @func 0x000867780
void sub_0867780(void* p)
{
    sub_0867600(p);
    sub_0c81050(p);
}

// @func 0x0008677a0
I32 sub_08677a0(Character* p, Unk_ProcessSpawnInfo* spawn)
{
    auto* nav = reinterpret_cast<Unk_NavCharacter*>(p);
    auto& flags = field<U16>(p, 0x5f0);
    flags |= 1;
    auto& buffer = field<U8*>(p, 0x648);
    buffer = nullptr;
    if (g_167afe8) {
        auto& size = field<U32>(p, 0x650);
        buffer = g_167afe8(p, &size);
        if (buffer) {
            auto* debug = ::operator new(0x28);
            sub_0c852e0(debug, "NavCharDebug", buffer, size >> 1);
            field<void*>(p, 0x658) = debug;
            auto* script = ::operator new(0x28);
            sub_0c852e0(script, "NavCharScriptDebug", buffer + (size >> 1), size >> 1);
            field<void*>(p, 0x660) = script;
        }
    }
    alignas(16) U8 config[0xb0];
    using GetConfig = void (*)(void*, Character*);
    field<GetConfig>(field<void*>(p, 0), 0x998)(config, p);
    __builtin_memcpy(&field<U8>(p, 0x770), config, sizeof(config));
    field<Unk_Vec4>(p, 0x6a0) = _mm_setzero_ps();
    field<Unk_Vec4>(p, 0x6b0) = _mm_setr_ps(0, 1, 0, 0);
    field<Unk_Vec4>(p, 0x6c0) = field<Unk_Vec4>(p, 0x110);
    I32 result = p->Character::vf_60(spawn);
    if (result > 0) return result;
    if (!slot<U32>(p, 0x2c0, 0)) return 0xcf60009;
    if (!sub_07dcc00(p)) return 0xcf60002;
    if (auto* body = p->sub_07cdf20()) {
        if (auto* owner = sub_0a6c2d0(body)) {
            if (auto* platform = field<void*>(owner, 0x278)) {
                auto* parent = field<RigidBodyHandle>(platform, 0x428).ToBody();
                if (parent != body) p->NdLocatableObject::vf_1a8(reinterpret_cast<U64>(parent));
            }
        }
    }
    auto* entries = static_cast<U8*>(::operator new[](0xe0));
    for (U32 i = 0; i < 2; ++i) {
        auto* entry = entries + i * 0x70;
        field<void**>(entry, 0) = vt_14e5138 + 2;
        field<Unk_Vec4>(entry, 0x10) = _mm_setzero_ps();
        entry[0x20] = 0;
        field<void*>(entry, 0x28) = nullptr;
        field<U32>(entry, 0x30) = 0;
        entry[0x38] = g_115ae20.m_value;
        field<U32>(entry, 0x3c) = ~0u;
        _mm_storeu_ps(&field<float>(entry, 0x48), _mm_setzero_ps());
        entry[0x58] = 0;
        field<Unk_Vec4>(entry, 0x60) = _mm_setzero_ps();
        field<U32>(entry, 0x40) = i;
    }
    field<void*>(p, 0x620) = entries;
    field<void*>(p, 0x728) = slot<void*>(p, 0xb50);
    auto pos = field<Unk_Vec4>(p, 0x110);
    auto dir = forward(field<Unk_Vec4>(p, 0x120).m);
    auto ahead = _mm_add_ps(pos.m, _mm_mul_ps(dir, _mm_set1_ps(100)));
    field<Unk_Vec4>(p, 0x840) = ahead;
    for (U32 i = 0; i < 3; ++i) {
        field<Unk_Vec4>(p, 0x850 + i * 16) = ahead;
        field<U8>(p, 0x880 + i) = i == 0;
    }
    for (U32 i = 0; i < 6; ++i) {
        field<Unk_Vec4>(p, 0x890 + i * 16) = ahead;
        field<U8>(p, 0x8f0 + i) = i < 2;
    }
    field<Unk_Vec4>(p, 0x700) = pos;
    field<Unk_Vec4>(p, 0x6c0) = pos;
    field<Unk_Vec4>(p, 0x6d0) = _mm_setzero_ps();
    field<Unk_Vec4>(p, 0x710) = _mm_setr_ps(0, 1, 0, 0);
    field<U64>(p, 0x6e0) = 1;
    field<U64>(p, 0x6e8) = 1;
    field<U64>(p, 0x6f0) = 1;
    flags = (flags & 0xf3ff) | 0x400;
    field<float>(p, 0x684) = 0;
    auto& control = field<Unk_NavControl*>(p, 0x5f8);
    if (slot<bool>(p, 0xac8)) {
        control = new Unk_NavControl;
        auto* map = new NavMap;
        control->sub_089e1c0(map);
        field<void*>(control, 0x60) = field<void*>(p, 0x78);
        field<U32>(control, 0x68) = field<U32>(p, 0x8c);
    }
    auto* m = static_cast<Machine*>(::operator new(0x880));
    sub_0878d70(m);
    field<Machine*>(p, 0x600) = m;
    if (control) {
        control->sub_089e1d0(nullptr);
        sub_089e6d0(control, &pos, nav);
        control->field_2c = slot<U32>(p, 0xad0);
    }
    field<U8>(p, 0x731) = g_115ae20.m_value;
    field<U8>(p, 0x730) = g_115ae20.m_value;
    sub_0a053b0(sub_07e05f0(p), &field<U8>(p, 0x731), 0xf1a6ec92);
    sub_0a053b0(sub_07e05f0(p), &field<U8>(p, 0x730), 0x3411880a);
    field<Unk_Vec4>(p, 0x970) = _mm_setzero_ps();
    field<Locator>(p, 0x740) = field<Locator>(p, 0x110);
    auto& actions = field<Unk_NavActions*>(p, 0x610);
    actions = slot<Unk_NavActions*>(p, 0xb58);
    slot<void>(p, 0x940);
    slot<void>(p, 0x950, true);
    sub_0874660(actions, nav, control);
    result = slot<I32>(p, 0x958);
    if (result > 0) return result;
    auto* anim = sub_07dcc00(p);
    I32 status = sub_09f9160(anim, slot<U32>(p, 0x948));
    if (status > 0) return status;
    auto* modifiers = static_cast<Unk_JointModifiers*>(::operator new(0xd8));
    sub_0a0cec0(modifiers);
    field<Unk_JointModifiers*>(p, 0x618) = modifiers;
    slot<void>(p, 0x960, spawn);
    sub_0a0cf20(field<Unk_JointModifiers*>(p, 0x618), p);
    result = slot<I32>(p, 0xb30);
    if (result > 0) return result;
    sub_0a35b40(g_172e520, field<U32>(p, 0x3e0), 0, false);
    sub_0879090(machine(p), actions, control, p);
    auto& path = field<void*>(p, 0x608);
    path = nullptr;
    if (flags & 0x4000) {
        path = sub_0c81090(0x420, 16);
        __builtin_memset(path, 0, 0x420);
    }
    const float defaults[] = {1, 45, 2, 7, 7, 0, 0, 180, 180, 4.5f, 4.5f};
    __builtin_memcpy(&field<float>(p, 0x774), defaults, sizeof(defaults));
    field<U8>(p, 0x7c8) = 1;
    auto& frame = field<BoundFrame>(p, 0xd0);
    field<Unk_Vec4>(p, 0x980) = frame.GetLocatorWs().m_rot;
    flags &= ~0x200;
    field<Locator>(p, 0x950) = field<Locator>(p, 0x110);
    if (auto* info = sub_09f9630(sub_07dcc00(p))) {
        auto ws = frame.GetLocatorWs();
        auto* sys = sub_07e05f0(p);
        U8 index = 0xff;
        sub_0a053b0(sys, &index, 0x63470530);
        auto first = GetLocator(sys, index);
        sub_0a053b0(sys, &index, 0x56b68bd7);
        auto second = GetLocator(sys, index);
        auto a = localPosition(&ws, second.m_pos);
        auto b = localPosition(&ws, first.m_pos);
        auto rot = frame.GetLocatorWs().m_rot;
        Unk_Vec4 c(UnkQ_InvRotate(rot.m, slot<Unk_Vec4>(p, 0x890).m));
        sub_09e7760(&field<Unk_9e7760_State>(p, 0xa00), &a, &b, &c, &field<Unk_9e7760_Out>(info, 0x20), 0);
    }
    auto* data = static_cast<U8*>(::operator new(0x20));
    __builtin_memset(data + 8, 0, 16);
    field<U32>(data, 0x18) = ~0u;
    field<U32>(data, 0x1c) = 0;
    field<void*>(p, 0x630) = data;
    field<float>(data, 0) = 0.25f;
    field<I16>(p, 0x640) = field<Unk_AnimData*>(p, 0x158)->FindJointIndex(0xd4d0e3f2);
    field<I16>(p, 0x642) = field<Unk_AnimData*>(p, 0x158)->FindJointIndex(0xe1216d15);
    return status;
}

// @func 0x0008681a0
Unk_NavControl* sub_08681a0(const Character* p)
{
    return field<Unk_NavControl*>(p, 0x5f8);
}

// @func 0x0008681b0
void sub_08681b0(void*)
{
    // Empty in the image (ret).
}

// @func 0x0008681c0
U32 sub_08681c0(void*)
{
    return 0;
}

// @func 0x0008681d0
U32 sub_08681d0(NdGameObject* p)
{
    auto* anim = sub_07dcc00(p);
    sub_09f9640(anim);
    I32 index = field<I32>(p, 0x940);
    if (index >= field<I32>(p, 0x990)) return 0x0cf10003;
    auto* entry = field<void*>(p, 0x998 + I64(index) * 8);
    if (!entry) return 0x0cf10003;
    auto* overlays = field<Unk_AnimOverlays*>(anim, 0x48);
    if (overlays && field<U32>(entry, 0x28)) {
        U32 i = 0;
        do {
            overlays->sub_09ee180(field<U32*>(entry, 0x20)[i], false);
        } while (++i < field<U32>(entry, 0x28));
        entry = field<void*>(p, 0x998 + I64(field<I32>(p, 0x940)) * 8);
    }
    if (U32 id = field<U32>(entry, 0x38)) {
        auto* data = static_cast<const U32*>(sub_0bc4d50(id, 0xdbf88c96, nullptr));
        sub_09fb7e0(sub_07dcc00(p), data);
    }
    return 0;
}

// @func 0x0008682a0
U32 sub_08682a0(const Unk_NavCharacter* p)
{
    return field<U32>(p, 0x940);
}

// @func 0x0008682b0
U32 sub_08682b0(const Unk_NavCharacter* p)
{
    return field<U32>(p, 0x990);
}

// @func 0x0008682c0
void* sub_08682c0(const Unk_NavCharacter* p)
{
    U32 i = field<U32>(p, 0x940);
    return i < field<U32>(p, 0x990) ? field<void*>(p, 0x998 + I64(I32(i)) * 8) : nullptr;
}

// @func 0x0008682e0
U32 sub_08682e0(Unk_NavCharacter* p)
{
    const I32 status = slot<I32>(p, 0x950, 0);
    if (status > 0)
        return status;
    auto* c = controller(p, 0x30);
    using Fn = void (*)(void*, U32);
    auto fn = field<Fn>(field<void*>(c, 0), 0x128);
    fn(c, field<U32>(p, 0x940));
    return 0;
}

// @func 0x000868320
void sub_0868320(Unk_NavCharacter* p, const void* const* definitions, U32 count)
{
    RECON_ASSERT(definitions, "ppDemeanorDefinitions", NAV_CHAR_FILE, "DefineDemeanors", 0x25c);
    RECON_ASSERT(count <= 8, "numDemeanors <= MotionConfig::kMaxDemeanorCount", NAV_CHAR_FILE, "DefineDemeanors", 0x25d);
    RECON_ASSERT(count <= 10, "numDemeanors <= kMaxDemeanorSlots", NAV_CHAR_FILE, "DefineDemeanors", 0x25f);
    field<U32>(p, 0x990) = count;
    for (U32 i = 0; i < count; ++i)
        field<const void*>(p, 0x998 + size_t(i) * 8) = definitions[i];
}

// @func 0x0008684c0
const char* sub_08684c0(const Unk_NavCharacter* p, I32 index)
{
    auto* entry = field<void*>(p, 0x998 + I64(index) * 8);
    return entry ? field<const char*>(entry, 0x0) : "<EMPTY>";
}

// @func 0x0008684e0
U32 sub_08684e0(const Unk_NavCharacter* p, I32 index)
{
    auto* entry = field<void*>(p, 0x998 + I64(index) * 8);
    return entry ? field<U32>(entry, 0x8) : 0;
}

// @func 0x000868500
U32 sub_0868500(const Unk_NavCharacter* p, I32 index)
{
    auto* entry = field<void*>(p, 0x998 + I64(index) * 8);
    return entry ? field<U32>(entry, 0x10) : 0;
}

// @func 0x000868520
U32 sub_0868520(Unk_NavCharacter* p, void* anim)
{
    if (U32 status = slot<U32>(p, 0x928, anim))
        return status;
    if (auto* data = field<void*>(anim, 0x48))
        slot<void>(p, 0xa90, data);
    const I32 status = I32(sub_09f8fa0(anim, 0x41673d06));
    if (status > 0)
        return status;
    slot<void>(p, 0x930, anim);
    static_cast<Unk_AnimTreeTable*>(sub_09f9660(anim))->AllocateRemapLayers(5);
    slot<void>(p, 0x938, anim);
    return 0;
}

// @func 0x0008685a0
void sub_08685a0(void*)
{
    // Empty in the image (ret).
}

// @func 0x0008685b0
void sub_08685b0(void*)
{
    // Empty in the image (ret).
}

// @func 0x0008685c0
void sub_08685c0(Character* p)
{
    p->Character::vf_158();
}

// @func 0x0008685d0
void sub_08685d0(Character* p, I64 delta, uintptr_t lo, uintptr_t hi)
{
    auto relocate = [=](size_t offset) {
        auto& addr = field<uintptr_t>(p, offset);
        // Q14: Test the lower bound first to match the relocation checks.
        if (addr >= lo && addr && addr < hi) addr += delta;
    };
    if (auto* control = field<Unk_NavControl*>(p, 0x5f8)) {
        control->sub_089e040(delta, lo, hi);
        relocate(0x5f8);
    }
    if (machine(p)) {
        sub_08793b0(machine(p), delta, (const void*)lo, (const void*)hi);
        relocate(0x600);
    }
    if (auto* c = field<void*>(p, 0x610)) {
        slot<void>(c, 0x10, delta, lo, hi);
        relocate(0x610);
    }
    if (auto* modifiers = field<Unk_JointModifiers*>(p, 0x618)) {
        sub_0a0d200(modifiers, delta, lo, hi);
        relocate(0x618);
    }
    relocate(0x630);
    relocate(0x638);
    if (auto* obj = field<void*>(p, 0x5e8)) {
        slot<void>(obj, 0x40, delta, lo, hi);
        relocate(0x5e8);
    }
    relocate(0x658);
    relocate(0x660);
    relocate(0x620);
    relocate(0x728);
    relocate(0x908);
    if (auto* obj = field<void*>(p, 0x938)) {
        slot<void>(obj, 0x40, delta, lo, hi);
        relocate(0x938);
    }
    p->Character::vf_10(delta, lo, hi);
}

// @func 0x000868840
const Unk_ActionPack* sub_0868840(const Unk_NavCharacter* p)
{
    auto* m = machine(p);
    return field<U32>(m, 0x2e0) != 0 ? resolve(m, 0x2d8) : nullptr;
}

// @func 0x000868860
const Unk_ActionPack* sub_0868860(const Unk_NavCharacter* p)
{
    auto* m = machine(p);
    return field<U32>(m, 0x2e0) == 2 ? resolve(m, 0x2d8) : nullptr;
}

// @func 0x000868880
void* sub_0868880(const Unk_NavCharacter* p)
{
    return resolve(machine(p), 0x2dc);
}

// @func 0x0008688a0
Unk_ActionPack* sub_08688a0(Unk_NavCharacter* p)
{
    return sub_087f260(machine(p));
}

// @func 0x0008688b0
bool sub_08688b0(Unk_NavCharacter* p)
{
    using Fn = bool (*)(Unk_NavCharacter*, Unk_ActionPack*);
    auto fn = field<Fn>(field<void*>(p, 0), 0x858);
    return fn(p, resolve(machine(p), 0x2d8));
}

// @func 0x0008688f0
bool sub_08688f0(const Unk_NavCharacter* p, const Unk_ActionPack* pack)
{
    return resolve(machine(p), 0x2d8) == pack && field<U32>(machine(p), 0x2e0) != 0;
}

// @func 0x000868930
bool sub_0868930(const Unk_NavCharacter* p)
{
    auto* state = machine(p)->m_pState;
    if (!state) return false;
    auto* desc = state->field_10;
    return desc == &g_167b258 || desc == reinterpret_cast<Unk_FsmStateDesc*>(g_167b300);
}

// @func 0x000868960
Unk_ProcessFrames sub_0868960(const Unk_NavCharacter* p)
{
    Unk_ProcessFrames result;
    result.m_value = field<I32>(machine(p), 0x21c);
    return result;
}

// @func 0x000868980
Unk_ProcessFrames sub_0868980(const Unk_NavCharacter* p)
{
    Unk_ProcessFrames result;
    result.m_value = field<I32>(machine(p), 0x214);
    return result;
}

// @func 0x0008689a0
Unk_ProcessFrames sub_08689a0(const Unk_NavCharacter* p)
{
    Unk_ProcessFrames result;
    result.m_value = field<I32>(machine(p), 0x218);
    return result;
}

// @func 0x0008689c0
Unk_ProcessFrames sub_08689c0(const Unk_NavCharacter* p)
{
    Unk_ProcessFrames result;
    result.m_value = field<I32>(machine(p), 0x220);
    return result;
}

// @func 0x0008689e0
bool sub_08689e0(const Unk_NavCharacter* p)
{
    return sub_0879630(machine(p));
}

// @func 0x0008689f0
void sub_08689f0(Character* p, RigidBody* body)
{
    if (body) {
        auto* owner = sub_0a6c2d0(body);
        auto* platform = owner ? field<Unk_PlatformControl*>(owner, 0x278) : nullptr;
        if (owner && (!platform || field<RigidBodyHandle>(platform, 0x428).ToBody() != body ||
            !sub_08a1cd0(platform)))
            body = p->sub_07cdf20();
    }
    Unk_Binding binding(body);
    auto& frame = field<BoundFrame>(p, 0xd0);
    if (field<Unk_Binding>(&frame, 0) == binding) return;
    Locator oldParent(*frame.GetParentSpace());
    Locator newParent(_mm_setzero_ps(), _mm_setr_ps(0, 0, 0, 1));
    if (body) newParent = field<Locator>(body, 0);
    auto pos = UnkQ_InvRotate(newParent.m_rot.m, _mm_sub_ps(oldParent.m_pos.m, newParent.m_pos.m));
    auto q = UnkQ_Mul(UnkQ_Conj(newParent.m_rot.m), oldParent.m_rot.m);
    __m128 transform[4] = {
        UnkQ_Rotate(q, _mm_setr_ps(1, 0, 0, 0)),
        UnkQ_Rotate(q, _mm_setr_ps(0, 1, 0, 0)),
        UnkQ_Rotate(q, _mm_setr_ps(0, 0, 1, 0)),
        _mm_blend_ps(pos, _mm_set1_ps(1), 8)
    };
    p->NdLocatableObject::vf_1a8(reinterpret_cast<U64>(body));
    slot<void>(p, 0x988, transform, &oldParent, &newParent);
}

// @func 0x000868c70
void sub_0868c70(Unk_NavCharacter* p, const Unk_Mat44* transform, const Locator*, const Locator*)
{
    sub_087ef20(machine(p), transform);
    auto rotate = [transform](__m128 v) {
        auto x = _mm_mul_ps(UnkV_Splat0(v), transform->row[0].m);
        auto y = _mm_mul_ps(UnkV_Splat1(v), transform->row[1].m);
        auto z = _mm_mul_ps(UnkV_Splat2(v), transform->row[2].m);
        return _mm_add_ps(z, _mm_add_ps(x, y));
    };
    auto point = [=](Unk_Vec4& v) { v = _mm_add_ps(transform->row[3].m, rotate(v.m)); };
    point(field<Unk_Vec4>(p, 0x830));
    field<Unk_Vec4>(p, 0x710) = rotate(field<Unk_Vec4>(p, 0x710).m);
    point(field<Unk_Vec4>(p, 0x700));
    point(field<Unk_Vec4>(p, 0x6c0));
    field<Unk_Vec4>(p, 0x6b0) = rotate(field<Unk_Vec4>(p, 0x6b0).m);
    field<Unk_Vec4>(p, 0x6d0) = _mm_setzero_ps();
    point(field<Unk_Vec4>(p, 0x840));
    auto* look = field<void*>(p, 0x620);
    point(field<Unk_Vec4>(look, 0x60));
    point(field<Unk_Vec4>(look, 0xd0));
    if (auto* ray = slot<Unk_LegRaycaster*>(p, 0x680)) sub_07bb4f0(ray, transform->row);
    for (U32 i = 0; i < 3; ++i) {
        point(field<Unk_Vec4>(p, 0x850 + i * 0x10));
        point(field<Unk_Vec4>(p, 0x890 + i * 0x20));
        point(field<Unk_Vec4>(p, 0x8a0 + i * 0x20));
    }
}

// @func 0x000869130
void sub_0869130(Unk_NavCharacter* p)
{
    if (auto* control = sub_08693c0(p)) {
        sub_08990d0(&control->m_hMesh);
        control->sub_089e1d0(nullptr);
        Unk_Vec4 pos(Unk_NavCharPos110(p));
        sub_089e6d0(control, &pos, p);
    }
}

// @func 0x000869190
void sub_0869190(Unk_NavCharacter* p)
{
    if (auto* control = sub_08693c0(p)) {
        sub_08990d0(&control->m_hMesh);
        sub_087b930(machine(p));
    }
}

// @func 0x0008691d0
void sub_08691d0(Character* p, const char* file, U32 line, const char* func)
{
    auto& count = field<U8>(p, 0x5f2);
    if (!count) sub_087be20(machine(p), file, line, func);
    ++count;
}

// @func 0x000869210
void sub_0869210(Character* p, const char*, U32, const char*)
{
    auto& count = field<U8>(p, 0x5f2);
    if (count) --count;
}

// @func 0x000869230
bool sub_0869230(const Character* p)
{
    return current(machine(p)) == &g_167b2b8;
}

// @func 0x000869260
bool sub_0869260(const Unk_NavCharacter* p)
{
    return resolve(machine(p), 0x2dc) && current(machine(p)) == reinterpret_cast<Unk_FsmStateDesc*>(g_167b300);
}

// @func 0x0008692b0
U32 sub_08692b0(void*)
{
    return 0;
}

// @func 0x0008692c0
bool sub_08692c0(const Unk_NavCharacter* p)
{
    return current(machine(p)) == &g_167b258;
}

// @func 0x0008692f0
bool sub_08692f0(const Unk_NavCharacter* p)
{
    auto* state = machine(p)->m_pState;
    if (!state) return false;
    const auto* desc = state->field_10;
    return desc == reinterpret_cast<Unk_FsmStateDesc*>(g_167b300) || desc == &g_167b258 ||
           desc == &g_167b2d0 || desc == &g_167b2a0 || desc == &g_167b2e8;
}

// @func 0x000869350
bool sub_0869350(const Unk_NavCharacter* p)
{
    return sub_087cc30(machine(p));
}

// @func 0x000869360
void sub_0869360(Unk_NavCharacter* p, U32 bit)
{
    if (auto* control = sub_08693c0(p))
        control->field_2c |= (1u << (bit & 31));
}

// @func 0x000869380
void sub_0869380(Unk_NavCharacter* p, U32 bit)
{
    if (auto* control = sub_08693c0(p))
        control->field_2c &= ~(1u << (bit & 31));
}

// @func 0x0008693a0
bool sub_08693a0(const Unk_NavCharacter* p, U32 bit)
{
    auto* control = sub_08693c0(p);
    return control && (control->field_2c & (1u << (bit & 31)));
}

// @func 0x0008693c0
Unk_NavControl* sub_08693c0(const Unk_NavCharacter* p)
{
    return field<Unk_NavControl*>(p, 0x5f8);
}

// @func 0x0008693d0
void sub_08693d0(Character* p, const Unk_Vec4* pos)
{
    auto* m = machine(p);
    auto delta = _mm_sub_ps(pos->m, field<Unk_Vec4>(m, 0x2a0).m);
    if (field<float>(p, 0x7c4) >= _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(delta, delta)))) return;
    Request request;
    BoundFrame target(field<BoundFrame>(p, 0xd0));
    target.m_loc.m_pos = *pos;
    m = machine(p);
    U32 mode = field<U32>(m, field<U32>(m, 0x80) ? 0x90 : 0x3b0);
    U32 id = field<U32>(p, 0x668);
    request.reset();
    request.command = 2;
    request.target = target;
    __builtin_memcpy(request.params + 4, &id, 4);
    __builtin_memcpy(request.params + 0xc, &mode, 4);
    sub_0879700(machine(p), &request);
}

// @func 0x0008695f0
Unk_Vec4 sub_08695f0(Process* p)
{
    return _mm_loadu_ps(&field<float>(machine(p), 0x2a0));
}

// @func 0x000869610
void* sub_0869610(Character* p)
{
    return &field<U8>(p, 0x770);
}

// @func 0x000869620
void sub_0869620(Character* p, const Unk_Vec4* pos)
{
    auto* parent = field<BoundFrame>(p, 0xd0).GetParentSpace();
    const __m128 offset = _mm_sub_ps(pos->m, parent->m_pos.m);
    Unk_Vec4 local = InvRotateB(parent->m_rot.m, offset);
    sub_08693d0(p, &local);
}

// @func 0x0008696c0
void sub_08696c0(Unk_NavCharacter* p, const void* request)
{
    auto& id = field<U32>(p, 0x668);
    if (id != field<U32>(request, 8)) {
        id = field<U32>(request, 8);
        sub_0874c40(id, false);
        sub_0874c40(field<U32>(request, 8), false);
    }
    sub_0879700(machine(p), request);
}

// @func 0x000869710
void sub_0869710(Character* p, const Unk_Vec4* pos, const Unk_NavMoveParams* params)
{
    Request request;
    BoundFrame target(field<BoundFrame>(p, 0xd0));
    target.m_loc.m_pos = *pos;
    request.reset();
    request.command = 2;
    request.target = target;
    __builtin_memcpy(request.params, params, sizeof(request.params));
    sub_08696c0(reinterpret_cast<Unk_NavCharacter*>(p), &request);
}

// @func 0x0008698b0
bool sub_08698b0(Unk_NavCharacter* p, const Unk_Vec4* pos, float threshold)
{
    auto* control = sub_08693c0(p);
    if (!control) return false;
    auto* parent = field<BoundFrame>(p, 0xd0).GetParentSpace();
    return findMesh(control, parent, pos->m, threshold);
}

// @func 0x0008699c0
void sub_08699c0(Character* p, const Unk_Vec4* pos, const Unk_NavMoveParams* params)
{
    auto* parent = field<BoundFrame>(p, 0xd0).GetParentSpace();
    const __m128 offset = _mm_sub_ps(pos->m, parent->m_pos.m);
    Unk_Vec4 local = InvRotateB(parent->m_rot.m, offset);
    sub_0869710(p, &local, params);
}

// @func 0x000869a60
void MoveToActionPack(Character* p, const Unk_ActionPack* pack, const Unk_NavMoveParams* params)
{
    if (!pack) {
        RECON_ASSERT(pack, "pAp", NAV_CHAR_FILE, "MoveToActionPack", 0x472);
        return;
    }
    Request request;
    request.reset();
    request.command = 4;
    U32 handle;
    sub_0898520(&handle, pack);
    request.handle = handle;
    __builtin_memcpy(request.params, params, sizeof(request.params));
    sub_08696c0(reinterpret_cast<Unk_NavCharacter*>(p), &request);
}

// @func 0x000869c30
void sub_0869c30(Unk_NavCharacter* p, U32 id, const Unk_NavMoveParams* params)
{
    if (!id) return;
    auto* spawner = sub_07a0730(g_1524a70.field_48, id);
    if (!spawner) {
        RECON_ASSERTF(spawner, "pSpawner", NAV_CHAR_FILE, "MoveToSpawner", 0x484,
                      "Unable to find spawner %s for move to", "");
        return;
    }
    auto target = sub_0796fb0(spawner);
    Request request;
    request.reset();
    request.command = 3;
    request.field_94 = id;
    request.target = target;
    __builtin_memcpy(request.params, params, sizeof(request.params));
    sub_08696c0(p, &request);
}

// @func 0x000869e40
void sub_0869e40(Unk_NavCharacter* p, Unk_ActionPack* pack)
{
    if (pack) sub_087ba80(machine(p), pack);
}

// @func 0x000869e60
void sub_0869e60(Unk_NavCharacter* p, Unk_ActionPack* pack, U8 mode, bool force)
{
    if (!pack) return;
    auto* old = resolve(machine(p), 0x2d8);
    if (old) {
        if (old == pack && !force) return;
        auto* c = slot<void*>(field<void*>(p, 0x610), 0x20, old->m_type);
        if (c) slot<void>(c, 0xb0, 0);
    }
    sub_087ba80(machine(p), pack);
    auto* c = slot<void*>(field<void*>(p, 0x610), 0x20, pack->m_type);
    if (!c) return;
    sub_0874700(field<Unk_NavActions*>(p, 0x610));
    slot<void>(c, 0xd0, pack, U32(mode));
    Unk_BoxedValue result, args[4];
    for (auto& arg : args) {
        arg.m_type = 0;
        arg.m_value = 0;
    }
    sub_0a71ca0(&result, nullptr, 0, 0xf2fc6dce, field<Unk_ProcessHandleRec*>(p, 0x78),
                field<U32>(p, 0x8c), &args[0], &args[1], &args[2], &args[3]);
}

// @func 0x000869fc0
void sub_0869fc0(Character* p, float value)
{
    Request request;
    if (!(value >= 0.0f)) value = field<float>(p, 0x7c4);
    request.reset();
    request.command = 1;
    __builtin_memcpy(request.params, &value, sizeof(value));
    sub_0879700(machine(p), &request);
}

// @func 0x00086a100
void sub_086a100(Unk_NavCharacter* p, bool value)
{
    auto& flags = field<U16>(p, 0x5f0);
    flags = (value << 4) | (flags & 0xffef);   // Q14: new bit first, the operand order of the OR
}

// @func 0x00086a120
void sub_086a120(Unk_NavCharacter* p, U8 value)
{
    auto& flags = field<U8>(machine(p), 0x3c8);
    flags = (value << 4) | (flags & 0xef);
}

// @func 0x00086a140
void sub_086a140(Unk_NavCharacter* p, const U32* v)
{
    if (field<U8>(p, 0x5f0) & 0x10) {
        auto* m = machine(p);   // loaded before the value [V]
        field<U32>(m, 0x22c) = *v;
    }
}

// @func 0x00086a160
void* sub_086a160(Unk_NavCharacter* p)
{
    if (!resolve(machine(p), 0x2d8)) return nullptr;
    auto* pack = resolve(machine(p), 0x2d8);
    return pack == sub_087c510(machine(p)) ? &field<U8>(machine(p), 0x2f0) : nullptr;
}

// @func 0x00086a1d0
bool sub_086a1d0(Character* p, I32 index, I32 a2)
{
    if (U32(index) >= field<U32>(p, 0x990) || !field<void*>(p, 0x998 + I64(index) * 8))
        return false;
    auto* c = controller(p, 0x30);
    if (slot<I32>(c, 0x120) != index) slot<void>(c, 0x118, index, a2);
    return true;
}

// @func 0x00086a250
void sub_086a250(Unk_NavCharacter* p, U32 index, U32 a2)
{
    if (sub_086a1d0(reinterpret_cast<Character*>(p), I32(index), I32(a2))) {
        field<U32>(p, 0x940) = index;
        slot<void>(p, 0x958);
    }
}

// @func 0x00086a2e0
U32 sub_086a2e0(Unk_NavCharacter* p)
{
    return slot<U32>(controller(p, 0x38), 0x120);
}

// @func 0x00086a300
U32 sub_086a300(const Unk_NavCharacter* p)
{
    return field<U32>(machine(p), 0x3b0);
}

// @func 0x00086a310
Unk_Vec4 sub_086a310(const Unk_NavCharacter* p)
{
    return _mm_loadu_ps(&field<float>(machine(p), 0x850));
}

// @func 0x00086a3b0
void sub_086a3b0(Character* p, U32 mode)
{
    controller(p, 0x30);
    if (auto* anim = sub_07dcc00(static_cast<NdGameObject*>(p))) {
        auto* table = static_cast<Unk_AnimTreeTable*>(sub_09f9660(anim));
        I32 i = table->FindLayer(0x991e63ee);
        if (i >= 0) {
            if (mode == 1) table->SetLayerEnabledAt(i, true);
            else if (mode == 0) table->SetLayerEnabledAt(i, false);
        }
    }
}

// @func 0x00086a420
bool sub_086a420(NdGameObject* p)
{
    bool result = false;
    auto* anim = sub_07dcc00(p);
    if (anim) {
        auto* table = static_cast<Unk_AnimTreeTable*>(sub_09f9660(anim));
        I32 i = table->FindLayer(0x991e63ee);
        if (i >= 0) result = table->IsLayerEnabledAt(i);
    }
    return result;
}

// @func 0x00086a470
void sub_086a470(Unk_NavCharacter* p, const void* data)
{
    __builtin_memcpy(&field<U8>(p, 0x770), data, 0xb0);
}

// @func 0x00086a4d0
void* sub_086a4d0(Character* p)
{
    return &field<U8>(p, 0x770);
}

// @func 0x00086a4e0
U32 sub_086a4e0(Unk_NavCharacter* p)
{
    auto* c = controller(p, 0x38);
    RECON_ASSERT(c, "pLocomotionController", NAV_CHAR_FILE, "GetCurrentMtSubcategory", 0x578);
    return slot<U32>(c, 0x110);
}

// @func 0x00086a540
bool sub_086a540(Unk_NavCharacter* p, U32 mode)
{
    auto* c = controller(p, 0x38);
    RECON_ASSERT(c, "pLocomotionController", NAV_CHAR_FILE, "HasMoveSetFor", 0x580);
    return slot<bool>(c, 0xc0, mode);
}

// @func 0x00086a5b0
bool sub_086a5b0(Unk_NavCharacter* p, U32 mode)
{
    auto* c = controller(p, 0x38);
    RECON_ASSERT(c, "pLocomotionController", NAV_CHAR_FILE, "CanStrafe", 0x588);
    return slot<bool>(c, 0xc8, mode);
}

// @func 0x00086a620
bool sub_086a620(Unk_NavCharacter* p)
{
    auto* c = controller(p, 0x38);
    RECON_ASSERT(c, "pLocomotionController", NAV_CHAR_FILE, "IsStrafing", 0x598);
    return slot<bool>(c, 0x148);
}

// @func 0x00086a680
void sub_086a680(Unk_NavCharacter* p, Unk_Vec4 pos)
{
    __m128 v = _mm_blend_ps(pos.m, Unk_NavCharPos110(p), 2);
    field<U16>(p, 0x5f0) &= 0x7fff;
    _mm_storeu_ps(&field<float>(p, 0x840), v);
}

// @func 0x00086a6b0
void sub_086a6b0(Character* p, const Unk_Vec4* pos)
{
    auto* parent = field<BoundFrame>(p, 0xd0).GetParentSpace();
    __m128 local = UnkQ_InvRotate(parent->m_rot.m, _mm_sub_ps(pos->m, parent->m_pos.m));
    sub_086a680(reinterpret_cast<Unk_NavCharacter*>(p), local);
}

// @func 0x00086a760
void sub_086a760(Unk_NavCharacter* p)
{
    field<U8>(p, 0x5f1) |= 0x80;
}

// @func 0x00086a770
Unk_Vec4 sub_086a770(const Unk_NavCharacter* p)
{
    if (field<I16>(p, 0x5f0) >= 0) return _mm_loadu_ps(&field<float>(p, 0x840));
    auto dir = forward(_mm_loadu_ps(&field<float>(p, 0x120)));
    return _mm_add_ps(_mm_mul_ps(dir, _mm_set1_ps(100.0f)), Unk_NavCharPos110(p));
}

// @func 0x00086a810
Unk_Vec4 sub_086a810(Unk_NavCharacter* p)
{
    auto* parent = field<BoundFrame>(p, 0xd0).GetParentSpace();
    return _mm_add_ps(UnkQ_Rotate(parent->m_rot.m, sub_086a770(p).m), parent->m_pos.m);
}

// @func 0x00086a920
void* sub_086a920(const Unk_NavCharacter* p, U32 i)
{
    return field<U8*>(p, 0x620) + size_t(i) * 0x70;
}

// @func 0x00086a930
void sub_086a930(Unk_NavCharacter* p, const Unk_Vec4* pos, U32 priority)
{
    auto* parent = field<BoundFrame>(p, 0xd0).GetParentSpace();
    Unk_Vec4 ws = _mm_add_ps(UnkQ_Rotate(parent->m_rot.m, pos->m), parent->m_pos.m);
    sub_086aa70(p, &ws, priority);
}

// @func 0x00086aa70
void sub_086aa70(Unk_NavCharacter* p, const Unk_Vec4* pos, U32 priority)
{
    RECON_ASSERT(priority < 2, "commandPriority < kCommandPriorityCount", NAV_CHAR_FILE, "SetLookAtPositionWs", 0x5da);
    auto* entry = lookAt(p, priority);
    __builtin_memset(&field<U8>(entry, 0x48), 0, 16);
    _mm_storeu_ps(&field<float>(entry, 0x10), pos->m);
    field<U8>(entry, 0x20) = 0;
    slot<void>(entry, 0, p, pos);
}

// @func 0x00086ab30
void sub_086ab30(Unk_NavCharacter* p, Process* obj, U32 attachment, U32 priority)
{
    RECON_ASSERT(priority < 2, "commandPriority < kCommandPriorityCount", NAV_CHAR_FILE, "SetLookAtObject", 0x5e4);
    auto* entry = lookAt(p, priority);
    field<U8>(entry, 0x20) = 0;
    __builtin_memset(&field<U8>(entry, 0x48), 0, 16);
    if (obj) {
        void* block = field<void*>(obj, 0x78);   // both halves are read first [V 0x86abd2]
        const U32 uid = obj->field_8c;
        field<void*>(entry, 0x28) = block;
        field<U32>(entry, 0x30) = uid;
        field<U8>(entry, 0x38) = U8(attachment);
        sub_054de30(entry, p);
    } else {
        slot<void>(entry, 8, p);
    }
}

// @func 0x00086ac20
void sub_086ac20(Unk_NavCharacter* p, Process* obj, U32 joint, U32 priority)
{
    RECON_ASSERT(priority < 2, "commandPriority < kCommandPriorityCount", NAV_CHAR_FILE, "SetLookAtObjectJoint", 0x5ee);
    auto* entry = lookAt(p, priority);
    field<U8>(entry, 0x20) = 0;
    __builtin_memset(&field<U8>(entry, 0x48), 0, 16);
    if (obj) {
        void* block = field<void*>(obj, 0x78);   // both halves are read first [V 0x86acc2]
        const U32 uid = obj->field_8c;
        field<void*>(entry, 0x28) = block;
        field<U32>(entry, 0x30) = uid;
        field<U32>(entry, 0x3c) = joint;
        sub_054de30(entry, p);
    } else {
        slot<void>(entry, 8, p);
    }
}

// @func 0x00086ad10
void sub_086ad10(Unk_NavCharacter* p, void* a, void* b, U32 priority)
{
    RECON_ASSERT(priority < 2, "commandPriority < kCommandPriorityCount", NAV_CHAR_FILE, "SetCustomLookAt", 0x5f8);
    auto* entry = lookAt(p, priority);
    field<U8>(entry, 0x20) = 0;
    field<void*>(entry, 0x48) = a;
    field<void*>(entry, 0x50) = b;
}

// @func 0x00086adc0
void sub_086adc0(Unk_NavCharacter* p, U32 priority)
{
    RECON_ASSERT(priority < 2, "commandPriority < kCommandPriorityCount", NAV_CHAR_FILE, "DisableLookAt", 0x602);
    auto* entry = lookAt(p, priority);
    field<U8>(entry, 0x20) = 0;
    __builtin_memset(&field<U8>(entry, 0x48), 0, 16);
    slot<void>(entry, 8, p);
}

// @func 0x00086ae70
bool sub_086ae70(Process* p, U32 i)
{
    if (i >= 2) {
        auto* entries = field<U8*>(p, 0x620);
        return entries[0xc8] || entries[0x58];
    }
    U64 off = (U64)i * 0x70;
    return (field<U8*>(p, 0x620) + off)[0x58] != 0;
}

// @func 0x00086aeb0
U32 sub_086aeb0(const Unk_NavCharacter* p)
{
    auto* entries = field<U8*>(p, 0x620);
    if (entries[0xc8]) return 1;
    if (entries[0x58]) return 0;
    return 2;
}

// @func 0x00086aee0
Unk_Vec4 sub_086aee0(Character* p)
{
    using Entry = U8[0x70];   // INFERRED: look-at entries of 0x70 bytes
    auto* entries = field<Entry*>(p, 0x620);
    U32 i = sub_086aeb0(reinterpret_cast<Unk_NavCharacter*>(p));   // inlined [V]
    if (i < 2) return _mm_loadu_ps(reinterpret_cast<float*>(&entries[i][0x60]));
    auto pos = sub_086afb0(p);
    auto* parent = field<BoundFrame>(p, 0xd0).GetParentSpace();
    const __m128 offset = _mm_sub_ps(pos.m, parent->m_pos.m);
    return InvRotateB(parent->m_rot.m, offset);
}

// @func 0x00086afb0
Unk_Vec4 sub_086afb0(Character* p)
{
    auto* parent = field<BoundFrame>(p, 0xd0).GetParentSpace();
    auto loc = GetLocator(sub_07e3df0(p), field<U8>(p, 0x731));
    auto dir = forward(UnkQ_Mul(UnkQ_Conj(parent->m_rot.m), loc.m_rot.m));
    auto flat = _mm_blend_ps(dir, _mm_setzero_ps(), 0xa);
    auto sq = UnkV_Dot3(flat, flat);
    auto fallback = forward(field<Unk_Vec4>(p, 0x120).m);
    flat = _mm_blendv_ps(fallback, _mm_mul_ps(flat, UnkV_RsqrtNR(sq)),
                         _mm_cmplt_ps(_mm_set1_ps(1.0e-30f), sq));
    constexpr float limit = 0.86602f;
    if (UnkV_AllTrue(_mm_cmplt_ps(UnkV_Dot3(flat, dir), _mm_set1_ps(limit)))) {
        auto axis = cross3(dir, flat);
        axis = _mm_mul_ps(axis, UnkV_RsqrtNR(UnkV_Dot3(axis, axis)));
        auto scaled = _mm_mul_ps(axis, UnkV_SafeSqrt(_mm_set1_ps(0.25000929832458496f)));
        auto q = _mm_add_ps(_mm_blend_ps(scaled, _mm_set1_ps(limit), 8), _mm_setr_ps(0, 0, 0, 1));
        q = _mm_mul_ps(q, UnkV_RsqrtNR(UnkV_Dot4(q, q)));
        flat = UnkQ_Rotate(q, dir);
    }
    return _mm_add_ps(UnkQ_Rotate(parent->m_rot.m, flat), loc.m_pos.m);
}

// Per-mode table of NavCharacter: 3 vectors at +0x850 with valid bytes at +0x880, indexed by
// the zero-extended mode [V 0x86b39b].
typedef float Unk_NavF4[4];

// @func 0x00086b390
void sub_086b390(Character* p, const char*, U32, const char*, const Unk_Vec4* pos, I32 mode)
{
    if (U32(mode) > 2) return;
    __m128 local = pos->m;
    _mm_storeu_ps((&field<Unk_NavF4>(p, 0x850))[U32(mode)], local);
    (&field<U8>(p, 0x880))[U32(mode)] = 1;
}

// @func 0x00086b3c0
void sub_086b3c0(Character* p, const Unk_Vec4* pos, I32 i, U32 mode)
{
    auto* parent = field<BoundFrame>(p, 0xd0).GetParentSpace();
    if (U32(mode) > 2) return;
    __m128 local = UnkQ_InvRotate(parent->m_rot.m, _mm_sub_ps(pos->m, parent->m_pos.m));
    I64 index = 2 * I64(mode) + i;
    _mm_storeu_ps(&field<float>(p, 0x890 + index * 16), local);
    field<U8>(p, 0x8f0 + index) = 1;
}

// @func 0x00086b480
void sub_086b480(Character* p, const Unk_Vec4* pos, I32 i, U32 mode)
{
    if (U32(mode) > 2) return;
    __m128 local = pos->m;
    I64 index = 2 * I64(mode) + i;
    _mm_storeu_ps(&field<float>(p, 0x890 + index * 16), local);
    field<U8>(p, 0x8f0 + index) = 1;
}

// @func 0x00086b4c0
void sub_086b4c0(Character* p, const char*, U32, const char*, const Unk_Vec4* pos, I32 mode)
{
    auto* parent = field<BoundFrame>(p, 0xd0).GetParentSpace();
    if (U32(mode) > 2) return;
    __m128 local = UnkQ_InvRotate(parent->m_rot.m, _mm_sub_ps(pos->m, parent->m_pos.m));
    _mm_storeu_ps(&field<float>(p, 0x850 + mode * 16), local);
    field<U8>(p, 0x880 + mode) = 1;
}

// @func 0x00086b570
void sub_086b570(Unk_NavCharacter* p, U32 mode)
{
    if (mode == 1 || mode == 2) (&field<U8>(p, 0x880))[mode] = 0;
}

// @func 0x00086b590
Unk_Vec4 sub_086b590(Character* p)
{
    U32 mode = field<U8>(p, 0x882) ? 2 : field<U8>(p, 0x881) ? 1 : 0;
    return _mm_loadu_ps(&field<float>(p, 0x850 + mode * 16));
}

// @func 0x00086b5d0
Unk_Vec4 sub_086b5d0(Character* p)
{
    auto* parent = field<BoundFrame>(p, 0xd0).GetParentSpace();
    auto local = sub_086b590(p);
    return _mm_add_ps(UnkQ_Rotate(parent->m_rot.m, local.m), parent->m_pos.m);
}

// @func 0x00086b690
Unk_Vec4 sub_086b690(Character* p, I32 i)
{
    I64 mode = field<U8>(p, 0x8f4LL + i) ? 2 : field<U8>(p, 0x8f2LL + i) ? 1 : 0;
    return _mm_loadu_ps(&field<float>(p, 0x890 + (mode * 2 + i) * 16));
}

// @func 0x00086b6e0
Unk_Vec4 sub_086b6e0(Character* p, I32 i)
{
    auto* parent = field<BoundFrame>(p, 0xd0).GetParentSpace();
    auto local = sub_086b690(p, i);
    return _mm_add_ps(UnkQ_Rotate(parent->m_rot.m, local.m), parent->m_pos.m);
}

// @func 0x00086b7c0
U32 sub_086b7c0(const Character* p)
{
    return field<U32>(machine(p), 0x208);
}

// @func 0x00086b7d0
bool sub_086b7d0(const Unk_NavCharacter* p)
{
    return field<U32>(machine(p), 0x208) - 1 < 2;
}

// @func 0x00086b7f0
bool sub_086b7f0(const Unk_NavCharacter* p)
{
    auto* m = machine(p);
    return field<U32>(m, 0x80) || field<U32>(m, 0x120) == 1;
}

// @func 0x00086b810
bool sub_086b810(const Unk_NavCharacter* p)
{
    return current(machine(p)) == &g_167b330;
}

// @func 0x00086b840
bool sub_086b840(const Unk_NavCharacter* p)
{
    return (field<U8>(machine(p), 0x3d0) & 0x40) != 0;
}

// @func 0x00086b860
void* sub_086b860(const Unk_NavCharacter* p)
{
    return &field<U8>(machine(p), 0x440);
}

// @func 0x00086b870
float sub_086b870(const Unk_NavCharacter* p)
{
    return field<float>(machine(p), 0x430);
}

// @func 0x00086b880
bool sub_086b880(const Unk_NavCharacter* p)
{
    return sub_08795d0(machine(p));
}

// @func 0x00086b890
bool sub_086b890(const Unk_NavCharacter* p)
{
    return sub_08795c0(machine(p));
}

// @func 0x00086b8a0
bool sub_086b8a0(const Unk_NavCharacter* p)
{
    return sub_0879660(machine(p));
}

// @func 0x00086b8b0
Unk_ProcessFrames sub_086b8b0(const Character* p)
{
    return sub_08796a0(machine(p));
}

// @func 0x00086b900
void sub_086b900(void*)
{
    // Empty in the image (ret).
}

// @func 0x00086b910
void sub_086b910(Unk_NavCharacter* p)
{
    slot<void>(p, 0xa18, 5, 0);
}

// @func 0x00086b930
Locator sub_086b930(Character* p)
{
    auto& frame = field<BoundFrame>(p, 0xd0);
    if (!sub_07e3df0(p)) return frame.GetLocatorWs();
    auto* parent = frame.GetParentSpace();
    auto& local = field<Locator>(p, 0x740);
    Locator ws(_mm_add_ps(parent->m_pos.m, UnkQ_Rotate(parent->m_rot.m, local.m_pos.m)),
               UnkQ_Mul(parent->m_rot.m, local.m_rot.m));
    parent = frame.GetParentSpace();
    auto pos = localPosition(parent, ws.m_pos);
    auto q = UnkQ_Mul(UnkQ_Conj(parent->m_rot.m), ws.m_rot.m);
    auto delta = _mm_sub_ps(slot<Unk_Vec4>(p, 0x768).m, pos.m);
    auto dir = _mm_blend_ps(forward(q), unitOrZero(delta), 2);
    auto sq = UnkV_Dot3(dir, dir);
    Unk_Vec4 facing(_mm_blendv_ps(_mm_setr_ps(0, 0, 1, 0), _mm_mul_ps(dir, UnkV_RsqrtNR(sq)),
                                  _mm_cmplt_ps(_mm_set1_ps(1.0e-30f), sq)));
    Unk_Vec4 up(_mm_setr_ps(0, 1, 0, 0));
    if (__builtin_fabsf(_mm_cvtss_f32(UnkV_Dot3(facing.m, up.m))) < 0.999f) {
        auto rot = sub_0c6e230(facing, up, true);
        ws.m_pos = _mm_add_ps(parent->m_pos.m, UnkQ_Rotate(parent->m_rot.m, pos.m));
        ws.m_rot = UnkQ_Mul(parent->m_rot.m, rot.m);
    }
    return ws;
}

// @func 0x00086bdf0
Locator sub_086bdf0(NdGameObject* p)
{
    auto* parent = field<BoundFrame>(p, 0xd0).GetParentSpace();
    auto pos = _mm_loadu_ps(&field<float>(p, 0x740));
    auto rot = _mm_loadu_ps(&field<float>(p, 0x750));
    return Locator(_mm_add_ps(UnkQ_Rotate(parent->m_rot.m, pos), parent->m_pos.m),
                   UnkQ_Mul(parent->m_rot.m, rot));
}

// @func 0x00086bef0
Unk_Vec4 sub_086bef0(Unk_NavCharacter* p)
{
    auto* parent = field<BoundFrame>(p, 0xd0).GetParentSpace();
    auto pos = _mm_loadu_ps(&field<float>(p, 0x970));
    return _mm_add_ps(UnkQ_Rotate(parent->m_rot.m, pos), parent->m_pos.m);
}

// @func 0x00086bf80
void sub_086bf80(Character* p)
{
    auto& frame = field<BoundFrame>(p, 0xd0);
    frame.GetParentSpace();
    auto* action = controller(p, 0x30);
    auto* m = machine(p);
    auto* desc = current(m);
    bool refresh = true;
    if (desc && field<U32>(desc, 0x10) == 0x13086739) {
        auto* pack = resolve(m, 0x2d8);
        refresh = pack && field<U32>(pack, 8) == 0xac710200;
    } else if (desc && field<U32>(desc, 0x10) == 0x3353b841) {
        U32 mode = field<U32>(p, 0x668);
        if (field<U8>(p, 0x7c8)) {
            BoundFrame target;
            float distance = 1000000.0f;
            if (slot<bool>(g_1524a70.field_00, 0x70, 0, &target)) {
                auto pos = target.GetLocatorWs().m_pos;
                auto delta = _mm_sub_ps(frame.GetLocatorWs().m_pos.m, pos.m);
                distance = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(delta, delta)));
            }
            if (field<float>(g_15207a0, 8) > distance) mode = 0;
        }
        slot<void>(action, 0xf8, field<U8>(p, 0x7c9) ? 0 : mode);
    }
    if (refresh) slot<void>(p, 0xab0);
    float value = slot<float>(field<void*>(p, 0x3e8), 0x108);
    float limit = field<float>(g_15207a0, 4) * 0.01f;
    controller(p, 0x30);
    if (auto* anim = sub_07dcc00(p)) {
        auto* table = static_cast<Unk_AnimTreeTable*>(sub_09f9660(anim));
        I32 index = table->FindLayer(0x991e63ee);
        if (index >= 0) table->SetLayerEnabledAt(index, limit >= value);
    }
    if (auto* info = sub_09f9630(sub_07dcc00(p))) {
        field<float>(info, 0x74) = -1.0f;
        field<float>(info, 0x78) = -1.0f;
    }
}

// @func 0x00086c220
U32 sub_086c220(Unk_NavCharacter* p)
{
    U32 id = field<U32>(p, 0x668);
    if (field<U8>(p, 0x7c8)) {
        BoundFrame ref;
        float distance = 1000000.0f;
        if (slot<bool>(g_1524a70.field_00, 0x70, 0, &ref)) {
            auto other = TranslationWs(ref);
            auto pos = TranslationWs(field<BoundFrame>(p, 0xd0));
            auto delta = _mm_sub_ps(pos.m, other.m);
            distance = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3P(delta, delta))); // Q14: swapped-pair add order
        }
        if (field<float>(g_15207a0, 8) > distance) id = 0;
    }
    return field<U8>(p, 0x7c9) ? 0 : id;
}

// @func 0x00086c360
bool sub_086c360(void*)
{
    return true;
}

// @func 0x00086c370
void sub_086c370(Character* p, void* event)
{
    Unk_EffInfo info;
    auto& effects = field<void*>(p, 0x160);
    auto* handler = effects;
    bool a = slot<bool>(p, 0x3d0);
    bool b = slot<bool>(p, 0x878);
    bool c = slot<bool>(p, 0x808);
    bool d = slot<bool>(p, 0xb28);
    slot<void>(handler, 0x38, &info, event, p, &field<U64>(p, 0x6e0), &field<U8>(p, 0x6f0),
               &field<U64>(p, 0x6e8), p, a, b, c, d);
    info.field_30 = slot<Unk_EffHandle>(p, 0x830);
    if (slot<bool>(effects, 0x68, &info)) return;
    auto* linked = slot<Process*>(p, 0x718);
    auto* action = controller(p, 0x40);
    auto& tags = field<const void*>(event, 8);
    U32 id = sub_0a0c2a0(tags);
    switch (id) {
    case 0x22ab455f:
    case 0xd3a04914:
        if (action) slot<void>(action, 0x90, id == 0xd3a04914);
        break;
    case 0x6f437411:
        slot<void>(slot<void*>(p, 0x370), 0xc8);
        break;
    case 0x9f893922: {
        if (field<U8>(g_1524a70.field_00, 0x2ea9)) break;
        auto* sound = sub_0a0c330(tags, 0x89e96364);
        if (!sound) break;
        struct VoiceParams {
            Unk_EffHandle owner;
            ConversationHandle conversation;
            Unk_Vec4 pos;
            float gain, pitch;
            U32 field_38, field_3c;
            U8 flags;
        } params;
        params.pos = _mm_setzero_ps();
        params.gain = params.pitch = 3.402823466e38f;
        params.field_38 = params.field_3c = ~0u;
        params.flags = 0;
        if (auto* volume = sub_0a0c330(tags, 0x11aca8f3)) {
            float db = sub_09d4630(volume);
            params.gain = db <= -120 ? 0 : __builtin_powf(10, (db < 0 ? db : 0) / 20);
        }
        if (auto* pitch = sub_0a0c330(tags, 0x56753d3e)) params.pitch = sub_09d4630(pitch);
        auto* voice = slot<void*>(p, 0x370);
        slot<void>(voice, 0xb0, sub_09d4640(sound), 0, ~U64(0), &params);
        break;
    }
    case 0xd7166f79:
        field<U8>(p, 0x5f1) &= 0xfd;
        break;
    case 0x19a5a063:
    case 0xa291c334:
        if (linked) {
            if (auto* draw = sub_07e0050(linked)) {
                if (id == 0x19a5a063) sub_0acf840(draw, -1);
                else sub_0acfc90(draw, -1);
            }
        }
        break;
    case 0xb59109e2: {
        alignas(16) U8 storage[0xd0];
        auto* job = reinterpret_cast<Unk_CastJob*>(storage);
        sub_0935bc0(job);
        auto* sys = sub_07e05f0(p);
        auto loc = GetLocator(sys, FindAttachPoint(p, 0xf1a6ec92));
        Unk_Vec4 dir(forward(loc.m_rot.m));
        Unk_ProbeFilter28 filter{};
        filter.m_layers = 0x178a5a;
        filter.field_10 = field<void*>(p, 0x78);
        filter.field_18 = field<U32>(p, 0x8c);
        sub_0929d40("", 0, "");
        sub_0929e30(job, &loc.m_pos, &dir, &filter, 1, 6);
        Unk_951Hit hit{};
        hit.fraction = -1;
        if (sub_0929ed0(job, &hit) >= 0) {
            field<void*>(&info, 0xd8) = &hit.surface;
            field<Unk_Vec4>(&info, 0xe0) = _mm_setzero_ps();
            Unk_Vec4 up(_mm_setr_ps(0, 1, 0, 0));
            if (_mm_cvtss_f32(UnkV_Dot3(up.m, hit.normal.m)) >= 0.9f) up = _mm_setr_ps(0, 0, 1, 0);
            Locator result(hit.point.m, sub_0c6e230(hit.normal, up, true).m);
            info.m_frame = BoundFrame(result, field<Unk_Binding>(p, 0xd0));
            slot<void>(effects, 0x40, &info);
        }
        sub_0927c10(job);
        break;
    }
    case 0x441d9028:
        if (linked) {
            Unk_BoxedValue out, none{};
            sub_0a71ca0(&out, nullptr, 0, id, field<Unk_ProcessHandleRec*>(linked, 0x78),
                        field<U32>(linked, 0x8c), &none, &none, &none, &none);
        }
        break;
    case 0x65946b79:
        if (!field<U8>(field<void*>(&g_1524a70, 0x10), 0x32)) field<U8>(p, 0x5f1) |= 2;
        break;
    case 0x1f7f79:
        if (auto* tag = sub_0a0c330(tags, 0x89e96364)) {
            if (U32 msg = sub_09d4640(tag)) {
                Unk_BoxedValue sender{field<U32>(p, 0xa8), 0, 3}, none{};
                sub_0777390(&g_1642b90, msg, &sender, &none, &none, &none);
            }
        }
        break;
    default:
        if (sub_0a0c330(field<void*>(&info, 0x180), 0x8165ef26)) slot<void>(effects, 0x48, p, &info);
        else slot<void>(effects, 0x40, &info);
    }
}

// @func 0x00086cb90
void sub_086cb90(Character* p)
{
    slot<void>(p, 0x7a0);
    auto* control = field<Unk_NavControl*>(p, 0x5f8);
    U8 faction = field<U8>(p, 0x178);
    U8 playerFaction = slot<U8>(g_1524a70.field_00, 0x78, 0);
    if (g_1645f10.sub_07ce520(faction, playerFaction) && !slot<bool>(p, 0x6c0) &&
        slot<bool>(p, 0xaf0) && control && control->sub_089e190()) {
        auto* level = sub_079f680(g_1524a70.field_48, field<U32>(control, 0x14));
        if (!level || !sub_079bb70(level)) {
            sub_08737d0("An npc's (%s) NavMesh Level (%s) got unloaded out from under them; teleporting.\n",
                        slot<const char*>(p, 0x30), "");
            sub_08737d0("An npc's (%s) teleportation failed, attempting to move near to the player.\n",
                        slot<const char*>(p, 0x30));
            if (!sub_086cf60(reinterpret_cast<Unk_NavCharacter*>(p))) {
                sub_08737d0("An npc's (%s) player-teleportation failed. Killing.\n", slot<const char*>(p, 0x30));
                // Q14: the virtual target is read before its argument is computed [V 0x86ccbe].
                auto kill = (void (*)(void*, U32, bool))field<void**>(p, 0)[0xa98 / 8];
                kill(p, slot<U32>(field<void*>(p, 0x3e8), 0xb8) + 100, true);
            }
        }
    }
    sub_086d160(p);
    auto* voice = slot<void*>(p, 0x370);
    slot<void>(voice, 0x20);
    auto* anim = sub_07dcc00(p);
    if (slot<bool>(p, 0xac0))
    {
        const float weight = slot<float>(voice, 0x130) * 100;
        field<Unk_LipSyncWeight>(p, 0x820).Update(weight, anim);
    }
    slot<void>(field<void*>(p, 0x728), 0x10, p);
    auto* info = sub_09f9630(anim);
    float value = slot<float>(field<void*>(p, 0x3e8), 0x108);
    field<float>(info, 0x70) = !(value <= 1) ? 1 : value >= 0 ? value : 0;
    if (!(field<U8>(p, 0x5f1) & 0x40)) {
        Unk_AllocContext ctx{11};
        auto* path = sub_0c81270(0x420, &ctx, 16);
        field<void*>(p, 0x608) = path;
        __builtin_memset(path, 0, 0x420);
    }
    bool interrupt = slot<bool>(p, 0xb40) || slot<bool>(p, 0x9c0) || field<U8>(p, 0x5f2);
    if (interrupt) {
        if (current(machine(p)) != &g_167b2b8) {
            slot<void>(p, 0xb60);
            sub_087be20(machine(p), "", 0, "");
        }
    } else if (!slot<bool>(p, 0x6c0) && current(machine(p)) == &g_167b2b8) {
        sub_087bfd0(machine(p));
    }
    if (!slot<bool>(p, 0x6c0)) {
        if (field<void*>(p, 0x5f8))
            sub_087d450(machine(p), field<void*>(p, 0x608), (field<U16>(p, 0x5f0) & 2) != 0);
        sub_086bf80(p);
        sub_08748a0(field<Unk_NavActions*>(p, 0x610));
        slot<void>(p, 0xb78, interrupt);
    }
    if (!sub_07e05f0(p))
        RECON_ASSERTF(false, "false", NAV_CHAR_FILE, "Update", 0x8a1,
                      "Hey, you! Better check out this invalid character here.\n");
}

// @func 0x00086cf50
U32 sub_086cf50(void*)
{
    return 0;
}

// @func 0x00086cf60
bool sub_086cf60(Unk_NavCharacter* p)
{
    if (!slot<void*>(g_1524a70.field_00, 0x60, 0)) return false;
    Unk_FindNavMeshParams q;
    auto* mgr = g_1520860;
    auto* player = slot<void*>(g_1524a70.field_00, 0x60, 0);
    q.m_pos = field<BoundFrame>(player, 0xd0).GetLocatorWs().m_pos;
    q.m_radius = q.m_yThreshold = 3.402823466e38f;
    q.m_bindSpawnerId = 0;
    q.field_1c = 0;
    q.m_pPoly = nullptr;
    q.m_pMesh = nullptr;
    sub_089a6e0(mgr, &q);
    if (!q.m_pMesh || !q.m_pPoly) return false;
    auto* level = sub_079f680(g_1524a70.field_48, field<U32>(q.m_pMesh, 0x30));
    if (!level || !sub_079bb70(level)) return false;
    auto pos = sub_089b430(q.m_pPoly);
    auto local = _mm_add_ps(pos.m, field<Unk_Vec4>(q.m_pMesh, 0x50).m);
    auto& frame = field<Locator>(q.m_pMesh, 0x80);
    pos.m = _mm_add_ps(UnkQ_Rotate(frame.m_rot.m, local), frame.m_pos.m);
    Locator ws(pos.m, field<BoundFrame>(p, 0xd0).GetLocatorWs().m_rot.m);
    BoundFrame target(ws, Unk_Binding());
    slot<void>(p, 0x9f0, &target);
    return true;
}

// @func 0x00086d150
void sub_086d150(void*)
{
    // Empty in the image (ret).
}

// @func 0x00086d160
void sub_086d160(Character* p)
{
    U32 id = field<U32>(p, 0x3e0);
    if (id == ~0u || !field<void*>(p, 0x628)) return;
    auto* sys = static_cast<Unk_AttachSystem*>(sub_07e05f0(p));
    auto wet = [](Unk_WaterDetector* d) {
        if (d->m_80) return field<U8>(d, 0x30) && field<U8>(d, 0x31);
        return d->m_pResult && field<U8>(d->m_pResult, 0x38);
    };
    auto surface = [](Unk_WaterDetector* d) {
            if (d->m_80) return field<Unk_Vec4>(d, 0x40).m;
            return d->m_pResult ? field<Unk_Vec4>(d->m_pResult, 0x10).m : _mm_setzero_ps();
        };
        for (U32 i = 0;; ++i) {
        auto* entry = field<U8*>(p, 0x628) + 24 * i;
        if (!field<U32>(entry, 0) || !field<U32>(entry, 4)) return;
        U8 first = 0xff, second = 0xff;
        if (!sub_0a053b0(sys, &first, field<U32>(entry, 0))) continue;
        entry = field<U8*>(p, 0x628) + 24 * i;
        if (!sub_0a053b0(sys, &second, field<U32>(entry, 4))) continue;
        auto a = GetAttachPosition(sys, first);
        auto b = GetAttachPosition(sys, second);
        auto* base = field<U8*>(p, 0x638) + 0x120 * i;
        auto* da = reinterpret_cast<Unk_WaterDetector*>(base);
        auto* db = reinterpret_cast<Unk_WaterDetector*>(base + 0x90);
        da->Update(a, 5);
        db->Update(b, 5);
        bool wetA = wet(da), wetB = wet(db);
        if (!wetA && !wetB) continue;
        entry = field<U8*>(p, 0x628) + 24 * i;
        float v0 = field<float>(entry, 0xc), v1 = field<float>(entry, 0x14);
        if (wetA != wetB) {
            float length = distance3(a.m, b.m);
            float distance = wetA ? length - distance3(surface(da), b.m)
                                  : distance3(a.m, surface(db));
            float t = distance / length;
            t = t > 0 ? t : 0;
            if (t > 1) t = 1;
            v1 = t * v1 + v0 * (1 - t);
        }
        sub_0a35a10(g_172e520, id, false, false, field<float>(entry, 8), v0,
                    field<float>(entry, 0x10), v1, 0.07f);
    }
}

// @func 0x00086d590
void sub_086d590(Unk_NavCharacter* p)
{
    if (GetProcessDeltaTime() > 0) {
        auto* control = sub_08693c0(p);
        if (!slot<bool>(p, 0x6c0) && control)
            sub_087e730(machine(p), field<void*>(p, 0x608));
    }
}

// @func 0x00086d5f0
void sub_086d5f0(Character* p)
{
    sub_08748f0(field<Unk_NavActions*>(p, 0x610));
    if (GetProcessDeltaTime() > 0) {
        auto* control = field<Unk_NavControl*>(p, 0x5f8);
        if (!sub_07c0330(p) && !sub_0879630(machine(p)) && control) sub_086da10(p);
        sub_087e6e0(machine(p), field<void*>(p, 0x608));
        slot<void>(p, 0xb48);
    }
    float scale = field<float>(g_15207a0, 0x10);
    if (scale != 1) {
        field<float>(field<void*>(sub_07dcc00(p), 0x18), 0x60) = scale;
        if (auto* other = slot<Process*>(p, 0x718)) {
            float value = field<float>(g_15207a0, 0x10);
            field<float>(field<void*>(sub_07dcc00(other), 0x18), 0x60) = value;
        }
    }
    auto& frame = field<BoundFrame>(p, 0xd0);
    auto& rotation = field<Unk_Vec4>(p, 0x980);
    rotation = UnkQ_Mul(frame.GetParentSpace()->m_rot.m, field<Unk_Vec4>(p, 0x750).m);
    if (auto* obj = field<void*>(slot<void*>(p, 0x308), 0x40)) field<Unk_Vec4>(obj, 0x400) = rotation;
    sub_0a0d2c0(field<Unk_JointModifiers*>(p, 0x618));
    bool special = false;
    if (!slot<bool>(p, 0x6c0)) {
        auto* pack = resolve(machine(p), 0x2dc);
        special = slot<bool>(p, 0x868) && pack && !(field<U8>(pack, 0xb4) & 8);
        special = special || (field<U16>(p, 0x5f0) & 0x1000);
    }
    if (special) {
        field<U16>(p, 0x5f0) &= 0xefff;
        slot<void>(p, 0xb10);
    } else {
        slot<void>(p, 0xb18);
    }
    BoundFrame target;
    auto* anim = sub_07dcc00(p);
    auto* state = sub_09fad80(anim);
    auto* layer = sub_09fa650(anim, 0x7efa5a21);
    if (anim && state && layer && slot<float>(layer, 8) > 0 &&
        slot<bool>(field<void*>(p, 0x5e8), 0x50, &target, 0)) {
        auto loc = frame.GetLocatorWs();
        auto base = frame.GetLocatorWs();
        sub_09e6720(state, &base, &loc, slot<float>(p, 0x1a0));
        auto ws = target.GetLocatorWs();
        Unk_Vec4 weight(_mm_set1_ps(slot<float>(layer, 8)));
        auto pos = _mm_add_ps(loc.m_pos.m, _mm_mul_ps(weight.m, _mm_sub_ps(ws.m_pos.m, loc.m_pos.m)));
        auto q = sub_0cd19b0(loc.m_rot, ws.m_rot, weight).m;
        Locator result(pos, _mm_mul_ps(q, UnkV_RsqrtNR(UnkV_Dot4(q, q))));
        p->sub_07cdd90(result);
        slot<void>(p, 0x1a8, field<RigidBodyHandle>(&target, 8).ToBody());
    }
    if (auto* obj = field<void*>(p, 0x5e8)) slot<void>(obj, 0x58, p);
    p->Character::vf_340();
}

// @func 0x00086da10
void sub_086da10(Character* p)
{
    auto& frame = field<BoundFrame>(p, 0xd0);
    const auto* parent = frame.GetParentSpace();
    auto& root = field<Locator>(p, 0x110);
    field<Locator>(p, 0x950) = root;
    auto* layer = sub_09fa100(sub_07dcc00(p), 0x7339d08c);
    auto* snapshot = sub_09fbd70(layer);
    U64 tags = snapshot ? field<U64>(snapshot, 0x68) : 0;
    Unk_Vec4 origin = root.m_pos;
    auto* m = machine(p);
    frame.GetParentSpace();
    void* anim = sub_07dcc00(p);
    auto* tracks = sub_09fad80(anim);
    auto* base = sub_09fad80(anim);
    U32 mode = field<U32>(g_15207a0, 0x18);
    sub_09fe530(tracks, reinterpret_cast<Unk_AnimInstanceVisitor>(sub_0872b10), p);

    // Stack visitors share the character handle but select different animation properties.
    auto initVisitor = [p](void* visitor, void** table, int offset) {
        field<void**>(visitor, 0) = table + 2;
        field<U64>(visitor, offset) = field<U64>(p, 0x78);
        field<U32>(visitor, offset + 8) = field<U32>(p, 0x8c);
    };
    auto blendWeight = [&](void** table) {
        alignas(16) U8 visitor[0x18]{};
        initVisitor(visitor, table, 8);
        return 1.f - sub_02045d0(reinterpret_cast<Unk_14eb030*>(visitor), layer, 0.f);
    };
    alignas(16) U8 visitor[0x50]{};
    field<float>(visitor, 8) = slot<float>(p, 0x1a0);
    field<Locator>(visitor, 0x10) = root;
    initVisitor(visitor, vt_14e5158, 0x30);
    auto initial = root;
    auto target = sub_00e8b30(reinterpret_cast<Unk_AnimLayerLocatorVisitor*>(visitor), base, &initial);
    auto y = [](__m128 v) { return _mm_cvtss_f32(UnkV_Splat1(v)); };
    auto scale = [](__m128 v, float t) { return _mm_mul_ps(v, _mm_set1_ps(t)); };
    auto lerp = [=](__m128 a, __m128 b, float t) { return _mm_add_ps(a, scale(_mm_sub_ps(b, a), t)); };
    auto flat = [](__m128 v) { return _mm_blend_ps(v, _mm_setzero_ps(), 0xa); };
    auto up = _mm_setr_ps(0, 1, 0, 0);
    auto* overlay = sub_09f9d20(anim, 0x1c72996e);
    if (overlay && slot<float>(overlay, 8) > 0) {
        Locator adjustment(_mm_setzero_ps(), _mm_setr_ps(0, 0, 0, 1));
        if (sub_09e18c0(overlay, &root, &adjustment)) {
            auto dir = unitOrZero(_mm_sub_ps(target.m_pos.m, root.m_pos.m));
            float length = distanceXZ(adjustment.m_pos.m, _mm_setzero_ps());
            auto offset = _mm_add_ps(scale(dir, length), scale(up, y(adjustment.m_pos.m)));
            auto adjusted = _mm_add_ps(root.m_pos.m, offset);
            target.m_pos.m = lerp(target.m_pos.m, adjusted, slot<float>(overlay, 8));
        }
    }

    auto* special = reinterpret_cast<Unk_FsmStateDesc*>(g_167b300);
    if (current(m) == special && slot<bool>(controller(p, 0x58), 0x118)) {
        auto offset = slot<Unk_Vec4>(controller(p, 0x58), 0x120);
        target.m_pos.m = _mm_add_ps(target.m_pos.m, UnkQ_Rotate(target.m_rot.m, offset.m));
    }
    if (mode == 2) {
        auto relative = _mm_sub_ps(root.m_pos.m, field<Unk_Vec4>(p, 0x700).m);
        auto delta = _mm_sub_ps(target.m_pos.m, root.m_pos.m);
        auto velocity = slot<Unk_Vec4>(p, 0x660);
        delta = _mm_add_ps(delta, scale(velocity.m, 0.5f * GetProcessDeltaTime()));
        float height = y(relative);
        float next = height + y(delta);
        if (height > 1.5f) {
            if (next < 1.51f) delta = _mm_blend_ps(delta, _mm_set1_ps(1.51f - height), 2);
        } else if (next < 1.5f) {
            delta = _mm_blend_ps(delta, _mm_set1_ps(y(delta) + 0.05f), 2);
        }
        if (height + y(delta) > 3.f) delta = _mm_blend_ps(delta, _mm_set1_ps(3.f - height), 2);
        target.m_pos.m = _mm_add_ps(target.m_pos.m, delta);
        int index = field<U8>(p, 0x882) ? 2 : field<U8>(p, 0x881) ? 1 : 0;
        auto dir = _mm_sub_ps(field<Unk_Vec4>(p, 0x850 + index * 16).m, root.m_pos.m);
        dir = _mm_mul_ps(dir, UnkV_RsqrtNR(UnkV_Dot3(dir, dir)));
        dir = _mm_sub_ps(dir, _mm_mul_ps(up, UnkV_Dot3(dir, up)));
        auto facing = sub_0c6e230(dir, up, true);
        target.m_rot = sub_0c6e910(root.m_rot, facing, 4.f);
    }

    auto result = slot<Locator>(p, 0xa38, &target);
    auto position = result.m_pos;
    float weight = blendWeight(vt_14e51a8);
    bool constrained = false;
    if (weight > 0) {
        auto plane = field<Unk_Vec4>(p, 0x690).m;
        auto point = _mm_blend_ps(position.m, _mm_set1_ps(1.f), 8);
        float side = _mm_cvtss_f32(UnkV_Dot4(plane, point));
        if (side < 0) {
            auto normal = flat(plane);
            float length = distance3(normal, _mm_setzero_ps());
            if (length > __FLT_MIN__) {
                constrained = true;
                position.m = _mm_add_ps(position.m, scale(normal, -side * weight / length));
            }
        }
    }
    auto& flags = field<U16>(p, 0x5f0);
    if (!(tags & 8) && current(machine(p)) != special) {
        float limit = field<float>(p, 0x67c);
        if (current(machine(p)) == &g_167b330 && !slot<bool>(p, 0x9b0, 1)) {
            int index = field<int>(p, 0x940);
            if (index < field<int>(p, 0x990)) {
                if (auto* entry = field<void*>(p, 0x998 + index * 8))
                    if (field<float>(entry, 0x3c) >= 0) limit = field<float>(entry, 0x3c);
            }
        }
        auto& duration = field<float>(p, 0x66c);
        auto& elapsed = field<float>(p, 0x670);
        if (duration > 0.25f) limit = __builtin_fmaxf(0.f, limit - 0.5f * (duration - 0.25f));
        Unk_Vec4 radius(_mm_set1_ps(limit));
        bool hit;
        auto start = origin;
        auto adjusted = slot<Unk_Vec4>(p, 0xb20, &start, &position, &radius, &hit);
        if ((_mm_movemask_ps(_mm_cmpeq_ps(adjusted.m, position.m)) & 7) != 7) constrained = true;
        float dt = GetProcessDeltaTime();
        if (hit) {
            elapsed = 0;
            duration += dt;
        } else {
            elapsed += dt;
            if (elapsed > 0.5f) duration *= __builtin_powf(0.5f, dt);
        }
        position = adjusted;
    }
    if (!(tags & 8) && current(machine(p)) != special && !(flags & 0x1000) && slot<bool>(p, 0xb68))
        position = slot<Unk_Vec4>(p, 0xb70, &position);

    // Test the root and, when locomoting, up to two attachment points against the map.
    auto& ramp = field<float>(p, 0x674);
    if ((flags & 0x200) || weight > 0) {
        if (flags & 0x200) weight = 1.f;
        auto* nav = field<void*>(p, 0x5f8);
        auto* mesh = sub_08990d0(&field<Unk_NavMeshHandle>(nav, 0));
        auto* poly = sub_08991d0(&field<NavPolyHandle>(nav, 8));
        bool moving = slot<bool>(p, 0x668);
        bool testOffsets = !mesh || field<U16>(mesh, 0x10e) >= 2;
        auto* move = controller(p, 0x30);
        if (slot<bool>(field<void*>(p, 0x728), 0, p)) moving = false;
        else if (current(machine(p)) == &g_167b2b8) moving = true;
        else if (slot<bool>(move, 0x130) && !slot<bool>(move, 0x140)) moving &= testOffsets;
        else moving = testOffsets && (flags & 8) && field<U32>(machine(p), 0x3b4) > 1;
        if (current(machine(p)) == &g_167b330) slot<bool>(p, 0x9b0, 1);
        Unk_Vec4 offsets[3];
        int count = 0;
        if (moving) {
            ramp = __builtin_fminf(1.f, ramp + 2.f * GetProcessDeltaTime());
            offsets[count++].m = scale(_mm_sub_ps(field<Unk_Vec4>(p, 0x740).m, origin.m), ramp);
            for (int i = 0; i < 2; ++i) {
                U8 index = field<U8>(p, 0x732 + i);
                if (index == g_115ae20.m_value) continue;
                auto* sys = static_cast<Unk_AttachSystem*>(sub_07e05f0(p));
                auto point = localPosition(parent, GetAttachPosition(sys, index));
                offsets[count++].m = scale(_mm_sub_ps(point.m, origin.m), ramp);
            }
        }
        auto corrected = position;
        if (auto* map = field<NavMap*>(nav, 0x80)) {
            Unk_Vec4 dt(_mm_set1_ps(GetProcessDeltaTime()));
            auto candidate = position;
            for (int i = 0; i < count; ++i) {
                Unk_Vec4 sample(_mm_add_ps(candidate.m, offsets[i].m)), clipped;
                constrained |= sub_0873d30(&clipped, map, map, &sample, &sample, &dt);
                candidate.m = _mm_sub_ps(clipped.m, offsets[i].m);
            }
            void* grid = (tags & 0x1000) ? static_cast<void*>(map) : &field<U8>(map, 0xe20);
            auto start = origin;
            constrained |= sub_0873d30(&corrected, map, grid, &start, &candidate, &dt);
        }
        if (!moving) ramp = 0;
        if (auto* map = field<NavMap*>(nav, 0x80)) {
            auto gridPos = scale(_mm_sub_ps(corrected.m, field<Unk_Vec4>(map, 0x3880).m), field<float>(map, 0x3894));
            if (sub_0bf3250(&field<Unk_Bitmap2d>(map, 0xe20), reinterpret_cast<float*>(&gridPos))) {
                auto projected = sub_0874130(p, mesh, poly, &corrected, 2.f * GetProcessDeltaTime());
                auto a = unitOrZero(flat(_mm_sub_ps(corrected.m, position.m)));
                auto b = unitOrZero(flat(_mm_sub_ps(projected.m, position.m)));
                if (_mm_cvtss_f32(UnkV_Dot3(a, b)) < 0.75f) corrected = projected;
            }
        }
        position.m = lerp(position.m, corrected.m, weight);
    } else ramp = 0;

    flags = (flags & ~2) | (constrained ? 2 : 0);
    auto& correction = field<Unk_Vec4>(p, 0x6a0);
    correction.m = _mm_setzero_ps();
    if (!slot<bool>(p, 0xb38)) {
        if (!(tags & 0x200) || (flags & 0x200)) {
            if (field<U32>(p, 0x6e0)) field<float>(p, 0x678) = 0;
            else field<float>(p, 0x678) += 10.f * GetProcessDeltaTime();
        }
        float blend = (!(tags & 0x200) && (flags & 0x800)) ? 1.f : blendWeight(vt_14e51e0);
        auto adjusted = position;
        if (blend > 0) {
            auto start = origin;
            adjusted = sub_086fee0(reinterpret_cast<Unk_NavCharacter*>(p), &start, &position);
        } else {
            field<Unk_Vec4>(p, 0x6c0) = origin;
            field<Unk_Vec4>(p, 0x6d0).m = _mm_setzero_ps();
        }
        correction.m = scale(_mm_sub_ps(adjusted.m, position.m), blend);
        position.m = _mm_add_ps(position.m, correction.m);
        flags &= ~0x800;
    }
    p->sub_07cddf0(Locator(position.m, result.m_rot.m));
    sub_0870c90(p, sub_07dcc00(p));
    auto q = root.m_rot.m;
    p->sub_07cdf00(_mm_mul_ps(q, UnkV_RsqrtNR(UnkV_Dot4(q, q))));
    auto finite = [](__m128 v, int mask) {
        auto exponent = _mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
        return !(_mm_movemask_ps(_mm_cmpeq_ps(_mm_and_ps(v, exponent), exponent)) & mask);
    };
    RECON_ASSERT(finite(root.m_pos.m, 7) && finite(root.m_rot.m, 15),
                 "IsFinite(GetLocatorPs())", NAV_CHAR_FILE, "UpdateRootLocator", 0xeac);
    frame.GetLocatorWs();
    Unk_Vec4 difference(_mm_sub_ps(position.m, result.m_pos.m));
    if (distance3(difference.m, _mm_setzero_ps()) < 1000.f) {
        struct Context { Character* owner; RigidBody* body; Unk_Vec4 delta; };
        Context ctx{p, p->sub_07cdf20(), difference};
        sub_09fe4c0(sub_09fad80(sub_07dcc00(p)), reinterpret_cast<Unk_AnimInstanceVisitor>(sub_08736c0), &ctx);
    }
    float dt = GetProcessDeltaTime();
    if (dt > 0) {
        auto velocity = scale(_mm_sub_ps(root.m_pos.m, field<Unk_Vec4>(p, 0x950).m), 1.f / dt);
        auto& head = field<int>(p, 0x8f8);
        auto& tail = field<int>(p, 0x8fc);
        auto& used = field<int>(p, 0x900);
        int capacity = field<int>(p, 0x910);
        if (used == capacity) {
            if (++head >= used) head -= used;
            --used;
        }
        field<Unk_Vec4*>(p, 0x908)[tail].m = velocity;
        if (++tail == capacity) tail = 0;
        ++used;
    }
    if (auto* data = field<void*>(p, 0x260)) {
        auto* move = controller(p, 0x30);
        auto dir = _mm_setzero_ps();
        if (current(machine(p)) == special) dir = _mm_setr_ps(0, 0, 1, 0);
        else if (slot<bool>(move, 0x130) && !slot<bool>(move, 0x140)) dir = slot<Unk_Vec4>(p, 0x660).m;
        field<float>(data, 0x2c) = _mm_cvtss_f32(dir);
        field<float>(data, 0x30) = _mm_cvtss_f32(UnkV_Splat2(dir));
    }
}

// @func 0x00086f1b0
void sub_086f1b0(Character* p)
{
    auto* obj = field<void*>(slot<void*>(p, 0x308), 0x40);
    if (obj && (field<U8>(obj, 0) & 1))
        field<Unk_Vec4>(p, 0x980) = field<Unk_Vec4>(obj, 0x400);
    sub_0a0d350(field<Unk_JointModifiers*>(p, 0x618));
    if (auto* actions = field<Unk_NavActions*>(p, 0x610)) sub_0874940(actions);
    auto* process = Unk_ProcessFromHandle(field<Unk_ProcessHandleRec*>(p, 0x760), field<U32>(p, 0x768));
    if (process) {
        auto* rope = static_cast<ProcessPhysRope*>(process);
        auto grabPoint = [p](U32 id, Locator& result) -> Locator* {
            auto* layer = sub_09fad80(sub_07dcc00(p));
            alignas(16) Unk_Vec4 local[3];
            if (!sub_09df520(layer, id, local, nullptr, nullptr, 0, true)) return nullptr;
            auto ws = field<BoundFrame>(p, 0xd0).GetLocatorWs();
            result.m_pos = _mm_add_ps(UnkQ_Rotate(ws.m_rot.m, local[2].m), ws.m_pos.m);
            result.m_rot = UnkQ_Mul(ws.m_rot.m, local[1].m);
            return &result;
        };
        Locator first, second;
        auto* a = grabPoint(0x919a8ba9, first);
        auto* b = grabPoint(0x53695abf, second);
        if (!a) a = b;
        if (!b) b = a;
        if (!a && !b) {
            first = field<BoundFrame>(p, 0xd0).GetLocatorWs();
            first.m_pos = _mm_add_ps(first.m_pos.m, _mm_setr_ps(0, 1, 0, 1));
            a = b = &first;
        }
        if (a && b) sub_07ccb40(rope, p, &a->m_pos, &b->m_pos, true);
        else sub_07ccbe0(rope);
    }
    p->Character::vf_348();
}

// @func 0x00086f5f0
Process* sub_086f5f0(Unk_NavCharacter* p)
{
    return Unk_ProcessFromHandle(field<Unk_ProcessHandle>(p, 0x760));
}

// @func 0x00086f680
void sub_086f680(Character* p)
{
    auto* region = static_cast<Unk_07fde00*>(sub_07e29c0(p));
    auto pos = field<BoundFrame>(p, 0xd0).GetLocatorWs().m_pos;
    sub_07fe1f0(region, reinterpret_cast<const float*>(&pos), p, 0, 0.0f);
}

// @func 0x00086f6d0
void sub_086f6d0(Character* p)
{
    p->Character::vf_350();
    sub_07c2650(0.0f);
    sub_0a0d3e0(field<Unk_JointModifiers*>(p, 0x618));
    auto& frame = field<BoundFrame>(p, 0xd0);
    auto pos = GetAttachPosition(static_cast<Unk_AttachSystem*>(sub_07e05f0(p)), field<U8>(p, 0x730));
    auto* parent = frame.GetParentSpace();
    field<Unk_Vec4>(p, 0x970) = UnkQ_InvRotate(parent->m_rot.m, _mm_sub_ps(pos.m, parent->m_pos.m));
    auto loc = GetLocator(sub_07e05f0(p), field<U8>(p, 0x731));
    parent = frame.GetParentSpace();
    field<Unk_Vec4>(p, 0x740) = UnkQ_InvRotate(parent->m_rot.m, _mm_sub_ps(loc.m_pos.m, parent->m_pos.m));
    field<Unk_Vec4>(p, 0x750) = UnkQ_Mul(UnkQ_Conj(parent->m_rot.m), loc.m_rot.m);
    auto* owner = reinterpret_cast<Unk_NavCharacter*>(p);
    sub_054de30(field<U8*>(p, 0x620), owner);
    sub_054de30(field<U8*>(p, 0x620) + 0x70, owner);
    if (!slot<bool>(p, 0x6c0) && (field<U8>(p, 0x5f0) & 1)) field<U8>(p, 0x42) |= 0x40;
    else field<U8>(p, 0x42) &= 0xbf;
    auto* info = sub_09f9630(sub_07dcc00(p));
    if (!info) return;
    auto ws = frame.GetLocatorWs();
    auto* sys = sub_07e05f0(p);
    U8 index = 0xff;
    sub_0a053b0(sys, &index, 0x63470530);
    auto first = GetLocator(sys, index);
    sub_0a053b0(sys, &index, 0x56b68bd7);
    auto second = GetLocator(sys, index);
    Unk_Vec4 a(UnkQ_InvRotate(ws.m_rot.m, _mm_sub_ps(second.m_pos.m, ws.m_pos.m)));
    Unk_Vec4 b(UnkQ_InvRotate(ws.m_rot.m, _mm_sub_ps(first.m_pos.m, ws.m_pos.m)));
    float dt = GetProcessDeltaTime();
    auto rot = frame.GetLocatorWs().m_rot;
    Unk_Vec4 c(UnkQ_InvRotate(rot.m, slot<Unk_Vec4>(p, 0x890).m));
    sub_09e7760(&field<Unk_9e7760_State>(p, 0xa00), &a, &b, &c, &field<Unk_9e7760_Out>(info, 0x20), dt);
}

// @func 0x00086fb10
void sub_086fb10(Unk_NavCharacter* p)
{
    sub_054de30(sub_086a920(p, 0), p);
    sub_054de30(sub_086a920(p, 1), p);
}

// @func 0x00086fb50
void sub_086fb50(Character* p, const BoundFrame* source)
{
    using Fn = void (*)(Character*, RigidBody*);
    auto fn = field<Fn>(field<void*>(p, 0), 0x1a8);
    fn(p, source->m_handle.ToBody());
    p->sub_07cddf0(source->m_loc);
    auto pos = field<Unk_Vec4>(p, 0x110);
    field<Unk_Vec4>(p, 0x740) = pos;
    field<Unk_Vec4>(p, 0x750) = field<Unk_Vec4>(p, 0x120);
    field<Unk_Vec4>(p, 0x700) = pos;
    field<Unk_Vec4>(p, 0x6c0) = pos;
    field<Unk_Vec4>(p, 0x6b0).m = _mm_setr_ps(0, 1, 0, 0);
    field<Unk_Vec4>(p, 0x6d0).m = _mm_setzero_ps();
    field<U32>(p, 0x900) = field<U32>(p, 0x8fc) = field<U32>(p, 0x8f8) = 0;
    if (auto* data = field<void*>(slot<void*>(p, 0x308), 0x40)) {
        field<U32>(data, 0x198) = 0;
        _mm_storeu_ps(&field<float>(data, 0x1c0), _mm_setr_ps(0, 1, 0, 0));
        __builtin_memset(&field<U8>(data, 0x130), 0, 0x60);
        __builtin_memset(&field<U8>(data, 0x370), 0, 0x90);
    }
    field<Unk_Vec4>(p, 0x6a0).m = _mm_setzero_ps();
    Unk_BoxedValue result, args[4];
    args[0].m_type = 2;
    args[1].m_type = 6;
    args[2].m_type = 3;
    args[3].m_type = 0;
    field<U32>(&args[0], 0) = 2;
    field<U32>(&args[1], 0) = field<U32>(&args[2], 0) = 0;
    args[3].m_value = 0;
    sub_0a71ca0(&result, nullptr, 0, 0xd9cb0c6d, field<Unk_ProcessHandleRec*>(p, 0x78),
                p->field_8c, &args[0], &args[1], &args[2], &args[3]);
    sub_0869190(reinterpret_cast<Unk_NavCharacter*>(p));
}

// @func 0x00086fd20
void sub_086fd20(void*)
{
    // Empty in the image (ret).
}

// @func 0x00086fd30
void sub_086fd30(void*)
{
    // Empty in the image (ret).
}

// @func 0x00086fd40
Unk_Vec4 sub_086fd40(Unk_NavCharacter* p, const Unk_Vec4* target, const Unk_Vec4* direction)
{
    __m128 blend = _mm_mul_ps(_mm_set1_ps(GetProcessDeltaTime()), _mm_set1_ps(3.0f));
    auto& axis = field<Unk_Vec4>(p, 0x6b0).m;
    axis = _mm_add_ps(axis, _mm_mul_ps(_mm_sub_ps(direction->m, axis), blend));
    auto& position = field<Unk_Vec4>(p, 0x6c0).m;
    auto& velocity = field<Unk_Vec4>(p, 0x6d0).m;
    __m128 prev = position, goal = target->m;
    float dt = GetProcessDeltaTime();
    float x = dt * 10.0f;
    __m128 decay = _mm_set1_ps(1.0f / (((x + 1.0f) + x * (x * 0.48f)) + x * (x * (x * 0.235f))));
    __m128 delta = _mm_sub_ps(prev, goal);
    __m128 rate = _mm_set1_ps(10.0f);
    __m128 step = _mm_mul_ps(_mm_add_ps(velocity, _mm_mul_ps(delta, rate)), _mm_set1_ps(dt));
    velocity = _mm_mul_ps(_mm_sub_ps(velocity, _mm_mul_ps(step, rate)), decay);
    __m128 result = _mm_add_ps(_mm_add_ps(goal, _mm_mul_ps(_mm_add_ps(delta, step), decay)), _mm_setzero_ps());
    auto projection = UnkV_Dot3(axis, _mm_sub_ps(result, target->m));
    if (UnkV_AllTrue(_mm_cmplt_ps(_mm_set1_ps(0.25f), UnkV_Abs(projection)))) {
        velocity = _mm_setzero_ps();
        projection = _mm_min_ps(_mm_max_ps(projection, _mm_set1_ps(-0.25f)), _mm_set1_ps(0.25f));
    }
    position = _mm_add_ps(_mm_mul_ps(projection, axis), target->m);
    return position;
}

// @func 0x00086fee0
Unk_Vec4 sub_086fee0(Unk_NavCharacter* p, const Unk_Vec4* from, const Unk_Vec4* to)
{
    Unk_Vec4 result = *to;
    auto ground = field<Unk_Vec4>(p, 0x700).m;
    auto goal = _mm_blend_ps(to->m, ground, 2);
    auto& normal = field<Unk_Vec4>(p, 0x6b0).m;
    auto& smoothed = field<Unk_Vec4>(p, 0x6c0).m;
    auto& velocity = field<Unk_Vec4>(p, 0x6d0).m;
    auto adjusted = goal;
    if (!(field<U16>(p, 0x5f0) & 0x800) && field<U64>(p, 0x6e0)) {
        float rate = GetProcessDeltaTime() * 3;
        normal = _mm_add_ps(normal, _mm_mul_ps(_mm_sub_ps(field<Unk_Vec4>(p, 0x710).m, normal),
                                              _mm_set1_ps(rate)));
        float dt = GetProcessDeltaTime();
        float x = dt * 10;
        auto decay = _mm_set1_ps(1.0f / (1 + x + x * (x * 0.48f) + x * (x * (x * 0.235f))));
        auto error = _mm_sub_ps(smoothed, goal);
        auto omega = _mm_set1_ps(10);
        auto step = _mm_mul_ps(_mm_add_ps(velocity, _mm_mul_ps(error, omega)), _mm_set1_ps(dt));
        velocity = _mm_mul_ps(_mm_sub_ps(velocity, _mm_mul_ps(step, omega)), decay);
        auto pos = _mm_add_ps(goal, _mm_mul_ps(_mm_add_ps(error, step), decay));
        auto height = UnkV_Dot3(normal, _mm_sub_ps(pos, goal));
        if (__builtin_fabsf(_mm_cvtss_f32(height)) > 0.25f) {
            height = _mm_min_ps(_mm_max_ps(height, _mm_set1_ps(-0.25f)), _mm_set1_ps(0.25f));
            velocity = _mm_setzero_ps();
        }
        smoothed = _mm_add_ps(goal, _mm_mul_ps(normal, height));
        adjusted = _mm_blend_ps(result.m, smoothed, 2);
    } else {
        normal = field<Unk_Vec4>(p, 0x710).m;
        smoothed = ground;
    }
    if (g_15207a0[0xa0]) adjusted = goal;
    auto* desc = current(machine(p));
    auto& elapsed = field<float>(p, 0x684);
    auto advance = [from](__m128 target, float limit) {
        auto delta = _mm_sub_ps(target, from->m);
        auto length = UnkV_SafeSqrt(UnkV_Dot3(delta, delta));
        return _mm_add_ps(from->m, _mm_mul_ps(unitOrZero(delta), _mm_min_ps(length, _mm_set1_ps(limit))));
    };
    if (desc == &g_167b2e8 || desc == &g_167b2a0 || desc == &g_167b2d0 ||
        desc == reinterpret_cast<Unk_FsmStateDesc*>(g_167b300) || desc == &g_167b258) {
        float dy = _mm_cvtss_f32(UnkV_Splat1(_mm_sub_ps(adjusted, from->m)));
        if (field<U64>(p, 0x6e0) && __builtin_fabsf(dy) < 0.5f && !(field<U16>(p, 0x5f0) & 0x800)) {
            auto delta = _mm_sub_ps(to->m, from->m);
            auto sq = UnkV_Dot3(delta, delta);
            if (_mm_cvtss_f32(sq) > 0)
                result = advance(_mm_blend_ps(result.m, adjusted, 2), _mm_cvtss_f32(UnkV_SafeSqrt(sq)));
        }
        elapsed = 0;
    } else if (field<U64>(p, 0x6e0)) {
        if (field<U16>(p, 0x5f0) & 0x800) result = _mm_blend_ps(result.m, adjusted, 2);
        else {
            float distance = distance3(to->m, from->m);
            float step = GetProcessDeltaTime() * field<float>(p, 0x720);
            result = advance(adjusted, distance > step ? distance : step);
        }
        elapsed = 0;
    } else if (field<U16>(p, 0x5f0) & 0x400) {
        float fall = field<float>(p, 0x678) * GetProcessDeltaTime();
        result = _mm_add_ps(from->m, _mm_setr_ps(0, -fall, 0, -fall));
        elapsed += GetProcessDeltaTime();
        if (g_15207a0[0x14]) {
            result = *from;
            auto* selection = sub_0a73e90();
            auto* owner = Unk_ProcessFromHandleUnchecked(field<Unk_ProcessHandleRec*>(p, 0x78), field<U32>(p, 0x8c));
            if (owner && owner->field_80 && sub_0a73a90((const ProcessSnapshot*)owner->field_80)) {
                U32 bit = field<U32>(sub_0a73930(), 0x14);
                auto* snapshot = owner->field_80;
                if (snapshot && ((field<U64>(field<void*>(snapshot, 8), 0x20 + (bit >> 6) * 8) >> (bit & 63)) & 1) &&
                    selection->sub_0bead10(field<U32>(snapshot, 0x20))) {
                    auto* debug = field<Unk_1568970*>(&g_1524a70, 0x20);
                    if (!field<U8>(debug, 0x17)) sub_0a30870(debug, 1);
                }
            }
        }
        if (!g_15207a0[0x14] && elapsed > 3) {
            field<U8>(p, 0x5f0) &= 0xdf;
            slot<void>(p, 0x6b8);
        }
    }
    return result;
}

// @func 0x000870530
void sub_0870530(Unk_NavCharacter* p)
{
    field<U8>(p, 0x5f0) &= 0xdf;
}

// @func 0x000870540
BoundFrame sub_0870540(Unk_NavCharacter* p, BoundFrame* source)
{
    BoundFrame result(*source);
    auto yaw = [](__m128 q) {
        __m128 v = _mm_blend_ps(q, _mm_setzero_ps(), 5);
        return _mm_mul_ps(v, UnkV_RsqrtNR(UnkV_Dot4(v, v)));
    };
    U32 mode = field<U32>(p, 0x810);
    if (mode == 0) {
        result.sub_0a7c0a0(yaw(source->GetLocatorWs().m_rot.m));
    } else if (mode == 1) {
        auto& frame = field<BoundFrame>(p, 0xd0);
        if (field<Unk_Binding>(source, 0) == field<Unk_Binding>(&frame, 0)) {
            result.m_loc.m_rot = yaw(source->m_loc.m_rot.m);
        } else {
            auto* parent = frame.GetParentSpace();
            auto ws = source->GetLocatorWs();
            result.m_loc.m_rot = yaw(UnkQ_Mul(UnkQ_Conj(parent->m_rot.m), ws.m_rot.m));
        }
    }
    return result;
}

// @func 0x000870770
Locator sub_0870770(Unk_NavCharacter* p, const Locator* source)
{
    Locator result(*source);
    auto yaw = [](__m128 q) {
        __m128 v = _mm_blend_ps(q, _mm_setzero_ps(), 5);
        return _mm_mul_ps(v, UnkV_RsqrtNR(UnkV_Dot4(v, v)));
    };
    U32 mode = field<U32>(p, 0x810);
    if (mode == 0) {
        auto* parent = field<BoundFrame>(p, 0xd0).GetParentSpace();
        auto q = parent->m_rot.m;
        auto ws = _mm_add_ps(parent->m_pos.m, UnkQ_Rotate(q, source->m_pos.m));
        auto rot = yaw(UnkQ_Mul(q, source->m_rot.m));
        result.m_pos.m = UnkQ_InvRotate(q, _mm_sub_ps(ws, parent->m_pos.m));
        result.m_rot.m = UnkQ_Mul(UnkQ_Conj(q), rot);
    } else if (mode == 1) {
        result.m_rot.m = yaw(source->m_rot.m);
    }
    return result;
}

// @func 0x000870a00
Locator sub_0870a00(Unk_NavCharacter* p, const Locator* source)
{
    Locator result(*source);
    auto yaw = [](__m128 q) {
        __m128 v = _mm_blend_ps(q, _mm_setzero_ps(), 5);
        return _mm_mul_ps(v, UnkV_RsqrtNR(UnkV_Dot4(v, v)));
    };
    U32 mode = field<U32>(p, 0x810);
    if (mode == 0) {
        result.m_rot.m = yaw(source->m_rot.m);
    } else if (mode == 1) {
        auto* parent = field<BoundFrame>(p, 0xd0).GetParentSpace();
        auto q = parent->m_rot.m;
        auto local = UnkQ_InvRotate(q, _mm_sub_ps(source->m_pos.m, parent->m_pos.m));
        auto rot = yaw(UnkQ_Mul(UnkQ_Conj(q), source->m_rot.m));
        result.m_pos.m = _mm_add_ps(parent->m_pos.m, UnkQ_Rotate(q, local));
        result.m_rot.m = UnkQ_Mul(q, rot);
    }
    return result;
}

// @func 0x000870c90
void sub_0870c90(Character* p, void* anim)
{
    U8 flag = 1;
    auto* layer = const_cast<Unk_AnimStateLayer*>(sub_09fabc0(anim, 0x7339d08c));
    sub_09fe630(layer, reinterpret_cast<Unk_AnimInstanceVisitor>(sub_0870f10), &flag);
    if (flag) {
        auto result = sub_0870540(reinterpret_cast<Unk_NavCharacter*>(p), &field<BoundFrame>(p, 0xd0));
        p->sub_07cddc0(result);
    }
}

// @func 0x000870f10
bool sub_0870f10(Unk_NavCharacter* p, void*, U8* out)
{
    if (!(field<U8>(p, 0xf9) & 8)) return true;
    *out = 0;
    return false;
}

// @func 0x000870f30
void sub_0870f30(void*)
{
    // Empty in the image (ret).
}

// @func 0x000870f40
float sub_0870f40(Process* p, bool fallback)
{
    if (current(machine(p)) == &g_167b330 && !slot<bool>(p, 0x9b0, 1) && !fallback) {
        I32 i = field<I32>(p, 0x940);
        if (i < field<I32>(p, 0x990)) {
            if (auto* entry = field<void*>(p, 0x998 + I64(i) * 8)) {
                float radius = field<float>(entry, 0x3c);
                if (radius >= 0.0f) return radius;
            }
        }
    }
    return field<float>(p, 0x67c);
}

// @func 0x000870fc0
bool sub_0870fc0(Process* p)
{
    return slot<bool>(field<void*>(p, 0x728), 0, p);
}

// @func 0x000870fe0
bool sub_0870fe0(Unk_NavCharacter* p, Unk_Vec4* out, const Unk_Vec4* start, const Unk_Vec4* end, const Unk_Vec4* offsets, U32 count, bool firstGrid)
{
    auto* map = sub_08693c0(p)->m_pNavMap;
    if (!map) {
        *out = *end;
        return false;
    }
    Unk_Vec4 dt(_mm_set1_ps(GetProcessDeltaTime()));
    Unk_Vec4 adjusted(*end);
    bool changed = false;
    for (U32 i = 0; i != count; ++i) {
        Unk_Vec4 offset(offsets[i]);
        Unk_Vec4 sample(_mm_add_ps(adjusted.m, offset.m)), result;
        changed |= sub_0873d30(&result, map, map, &sample, &sample, &dt);
        adjusted.m = _mm_sub_ps(result.m, offset.m);
    }
    void* grid = firstGrid ? static_cast<void*>(map) : &field<U8>(map, 0xe20);
    return sub_0873d30(out, map, grid, start, &adjusted, &dt) | changed;
}

// @func 0x000871150
bool sub_0871150(Process* p, Unk_Vec4* out, const Unk_Vec4* start, const Unk_Vec4* end, bool firstGrid)
{
    auto* map = field<Unk_NavControl*>(p, 0x5f8)->m_pNavMap;
    if (!map) {
        *out = *end;
        return false;
    }
    void* grid = firstGrid ? static_cast<void*>(map) : &field<U8>(map, 0xe20);
    Unk_Vec4 dt(_mm_set1_ps(GetProcessDeltaTime()));
    return sub_0873d30(out, map, grid, start, end, &dt);
}

// @func 0x0008711e0
void sub_08711e0(void*)
{
    // Empty in the image (ret).
}

// @func 0x0008711f0
bool sub_08711f0(Process* p, const Unk_Vec4* pos, bool firstGrid)
{
    auto* control = field<Unk_NavControl*>(p, 0x5f8);
    if (!control) return false;
    Unk_Vec4 local(*pos);
    return !(firstGrid ? control->sub_089f960(local) : control->sub_089f900(local));
}

// @func 0x000871240
Unk_Vec4 sub_0871240(Unk_NavCharacter* p, const Unk_Vec4* start, const Unk_Vec4* end, const Unk_Vec4* offsets, U32 count, bool firstGrid)
{
    auto* map = sub_08693c0(p)->m_pNavMap;
    if (!map) return *end;
    Unk_Vec4 dt(_mm_set1_ps(GetProcessDeltaTime()));
    Unk_Vec4 adjusted(*end), result;
    for (U32 i = 0; i != count; ++i) {
        Unk_Vec4 offset(offsets[i]);
        Unk_Vec4 sample(_mm_add_ps(adjusted.m, offset.m));
        sub_0873d30(&result, map, map, start, &sample, &dt);
        adjusted.m = _mm_sub_ps(result.m, offset.m);
    }
    void* grid = firstGrid ? static_cast<void*>(map) : &field<U8>(map, 0xe20);
    sub_0873d30(&result, map, grid, start, &adjusted, &dt);
    return result;
}

// @func 0x000871370
bool sub_0871370(Unk_NavCharacter* p, Unk_Vec4* out, const Unk_Vec4* start, const Unk_Vec4* end, bool firstGrid)
{
    __m128 adjusted = end->m;
    bool ok = true;
    if (auto* map = sub_08693c0(p)->m_pNavMap) {
        auto scale = _mm_set1_ps(map->m_invCellSize);
        Unk_Vec4 a(_mm_mul_ps(_mm_sub_ps(start->m, map->m_origin.m), scale));
        Unk_Vec4 b(_mm_mul_ps(_mm_sub_ps(adjusted, map->m_origin.m), scale));
        map->sub_0886ec0(a, b);
        auto* grid = &field<Unk_Bitmap2d>(map, firstGrid ? 0 : 0xe20);
        if (!sub_0bf3250(grid, reinterpret_cast<const float*>(&b))) {
            adjusted = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(map->m_cellSize), b.m), map->m_origin.m);
        } else {
            Unk_Bitmap2dRay ray;
            _mm_storeu_ps(ray.origin, b.m);
            _mm_storeu_ps(ray.dir, _mm_sub_ps(a.m, b.m));
            sub_0bf2e90(grid, &ray, true);
            switch (ray.result & 0x7f) {
            case 2:
                adjusted = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(map->m_cellSize), _mm_loadu_ps(ray.hitPos)),
                                      map->m_origin.m);
                break;
            case 1:
                break;
            case 0:
                RECON_ASSERTF(false, "false", NAV_CHAR_FILE, "AdjustDestinationToNavMap", 0xf89,
                              "not possible because we clipped the movement vector to the bitmap above (1)");
                // fall through
            default:
                ok = false;
            }
        }
    }
    RECON_ASSERT(out, "pAdjustedPosPs", NAV_CHAR_FILE, "AdjustDestinationToNavMap", 0xfa6);
    out->m = _mm_blend_ps(adjusted, end->m, 2);
    return ok;
}

// @func 0x0008715a0
Unk_Vec4 sub_08715a0(Unk_NavCharacter* p, const Unk_Vec4* pos, const Unk_Vec4* dir, const Unk_Vec4* arg, bool* flag, bool mode)
{
    auto* parent = field<BoundFrame>(p, 0xd0).GetParentSpace();
    auto q = parent->m_rot.m;
    Unk_Vec4 origin = _mm_add_ps(UnkQ_Rotate(q, Unk_NavCharPos110(p)), parent->m_pos.m);
    auto v = _mm_loadu_ps(&field<float>(p, 0x230));
    auto speed = UnkV_SafeSqrt(UnkV_Dot3(v, v));
    auto len = UnkV_SafeSqrt(UnkV_Dot3(dir->m, dir->m));
    Unk_Vec4 scale = _mm_max_ps(speed, _mm_max_ps(_mm_mul_ps(len, _mm_set1_ps(0.95f)), _mm_set1_ps(0.1f)));
    Unk_Vec4 ws = _mm_add_ps(UnkQ_Rotate(q, pos->m), parent->m_pos.m);
    auto rotated = UnkQ_Rotate(q, dir->m);
    auto fullLength = UnkV_SafeSqrt(UnkV_Dot3(rotated, rotated));
    auto horizontal = _mm_blend_ps(unitOrZero(rotated), _mm_setzero_ps(), 2);
    Unk_Vec4 direction = _mm_mul_ps(unitOrZero(horizontal), fullLength);
    Unk_Vec4 copy(*arg);
    bool changed;
    auto result = sub_0985cd0(&ws, &direction, &origin, &scale, &copy, &changed, mode);
    if (flag) *flag = changed;
    return UnkQ_InvRotate(parent->m_rot.m, _mm_sub_ps(result.m, parent->m_pos.m));
}

// @func 0x000871960
Unk_Vec4 sub_0871960(Unk_NavCharacter* p, const Unk_Vec4* pos, const Unk_Vec4* start)
{
    Unk_Vec4 result(*pos);
     auto* map = sub_08693c0(p)->m_pNavMap;
     if (!map) return result;
     field<BoundFrame>(p, 0xd0).GetParentSpace();
     Unk_Vec4 origin(Unk_NavCharPos110(p)), candidate;
     sub_0871150(reinterpret_cast<Process*>(p), &candidate, start, &result, true);
     if (!sub_0871370(p, &result, &origin, &candidate, true)) {
         Unk_Vec4 clipped(candidate), nearPos;
         map->sub_0887650(clipped);
         result = map->sub_08abe60(reinterpret_cast<const U64*>(map), clipped, &nearPos, 240.54999f)
                ? nearPos : *start;
     }
     auto delta = _mm_sub_ps(result.m, candidate.m);
     if (_mm_cvtss_f32(UnkV_Dot3(delta, delta)) > 4.0f) result = candidate;
     return result;
}

// @func 0x000871ac0
Unk_Vec4 sub_0871ac0(Unk_NavCharacter* p, const Unk_Vec4* start, const Unk_Vec4* dir, const Unk_Vec4* arg, bool* flag, bool mode)
{
    auto result = sub_08715a0(p, start, dir, arg, flag, mode);
     auto* map = sub_08693c0(p)->m_pNavMap;
     if (!map) return result;
     field<BoundFrame>(p, 0xd0).GetParentSpace();
     Unk_Vec4 origin(Unk_NavCharPos110(p)), candidate;
     sub_0871150(reinterpret_cast<Process*>(p), &candidate, start, &result, true);
     if (!sub_0871370(p, &result, &origin, &candidate, true)) {
         Unk_Vec4 clipped(candidate), nearPos;
         map->sub_0887650(clipped);
         result = map->sub_08abe60(reinterpret_cast<const U64*>(map), clipped, &nearPos, 240.54999f)
                ? nearPos : *start;
     }
     auto delta = _mm_sub_ps(result.m, candidate.m);
     if (_mm_cvtss_f32(UnkV_Dot3(delta, delta)) > 4.0f) result = candidate;
     return result;
}

// @func 0x000871c30
void sub_0871c30(Unk_NavCharacter* p, Process* rope)
{
    sub_0871cf0(p);
    field<void*>(p, 0x760) = field<void*>(rope, 0x78);
    field<U32>(p, 0x768) = rope->field_8c;
}

// @func 0x000871cf0
void sub_0871cf0(Unk_NavCharacter* p)
{
    if (auto* old = sub_086f5f0(p))
        sub_07ccbe0(reinterpret_cast<ProcessPhysRope*>(old));
    field<void*>(p, 0x760) = nullptr;
    field<U32>(p, 0x768) = 0;
}

// @func 0x000871d90
bool sub_0871d90(const Unk_NavCharacter* p)
{
    auto* data = field<void*>(p, 0x210);
    if (!data) return false;
    auto* list = field<void**>(data, 0x78);
    if (!list || !field<U32>(data, 0x2c) || !*list) return false;
    auto* item = slot<void*>(*list, 0x30);
    return item && field<U8>(item, 0x269);
}

// @func 0x000871de0
bool sub_0871de0(Character* p)
{
    if (!g_15207a0[0x1c] || !(field<U8>(p, 0x5f0) & 0x20)) return false;
    return p->Character::vf_798();
}

// @func 0x000871e10
bool sub_0871e10(const Unk_NavCharacter* p)
{
    return (field<U8>(p, 0x5f0) & 0x40) != 0;
}

// @func 0x000871e20
void sub_0871e20(Unk_NavCharacter* p, bool value)
{
    auto& flags = field<U16>(p, 0x5f0);
    flags = (value << 6) | (flags & 0xffbf);   // Q14: new bit first, the operand order of the OR
}

// @func 0x000871e40
bool sub_0871e40(const Unk_NavCharacter* p)
{
    return (field<U8>(p, 0x5f0) & 0x80) != 0;
}

// @func 0x000871e50
void sub_0871e50(Unk_NavCharacter* p, bool value)
{
    auto& flags = field<U16>(p, 0x5f0);
    flags = (value << 7) | (flags & 0xff7f);   // Q14: new bit first, the operand order of the OR
}

// @func 0x000871e70
bool sub_0871e70(const Unk_NavCharacter* p)
{
    return (field<U8>(p, 0x5f1) & 0x01) != 0;
}

// @func 0x000871e80
float sub_0871e80(const Unk_NavCharacter* p)
{
    return field<float>(p, 0x680);
}

// @func 0x000871e90
void sub_0871e90(Unk_NavCharacter* p, float value)
{
    field<U8>(p, 0x5f1) |= 1;
    field<float>(p, 0x680) = value;
}

// @func 0x000871ea0
void sub_0871ea0(Unk_NavCharacter* p, const void* entries)
{
    field<const void*>(p, 0x628) = entries;
    U32 count = 0;
    while (field<U32>(entries, size_t(count) * 0x18)) ++count;
    // [V] 0x90 stride, two water detectors per source entry.
    struct Detector {
        alignas(8) U8 storage[0x90];
        Detector() { reinterpret_cast<Unk_WaterDetector*>(storage)->sub_0948730(); }
    };
    field<void*>(p, 0x638) = new Detector[I32(count * 2)];
}

// @func 0x000871f40
void sub_0871f40(Unk_NavCharacter* p)
{
    field<U8>(p, 0x5f0) |= 0x20;
}

// @func 0x000871f50
void sub_0871f50(Character* p)
{
    if (IsRagdollPhysicalized(p)) return;
    field<U8>(p, 0x5f0) |= 0x20;
    sub_07bfbe0(0.2f, p, true, 0);
}

// @func 0x000871f90
void sub_0871f90(Unk_NavCharacter* p, void* arg, U8 mode)
{
    if (!g_15207a0[0x1d]) slot<void>(field<void*>(p, 0x3e8), 0x18, arg, 0, U32(mode));
}

// @func 0x000871fc0
void sub_0871fc0(Unk_NavCharacter* p)
{
    sub_087b910(machine(p));
    auto& flags = field<U16>(p, 0x5f0);
    if (flags & 8) flags &= 0xfff7;
}

// @func 0x000872000
void sub_0872000(void*)
{
    // Empty in the image (ret).
}

// @func 0x000872010
void sub_0872010(void*)
{
    // Empty in the image (ret).
}

// @func 0x000872020
Unk_Vec4 sub_0872020(const Unk_NavCharacter* p)
{
    Unk_Vec4 result(_mm_setzero_ps());   // stored to the sret slot first [V]
    I32 count = field<I32>(p, 0x900);
    if (count <= 0) return result;
    I32 capacity = field<I32>(p, 0x910);
    auto* data = field<U8*>(p, 0x908);
    U32 start = field<U32>(p, 0x8f8);
    for (I32 i = 0; i < field<I32>(p, 0x900); ++i) {   // the bound is re-read (signed jl) [V]
        I32 index = I32(start + i) % capacity;
        result.m = _mm_add_ps(result.m, _mm_loadu_ps(&field<float>(data, I64(index) * 16)));
    }
    result.m = _mm_mul_ps(result.m, UnkV_RecipNR(_mm_set1_ps(float(count))));
    return result;
}

// @func 0x0008720b0
bool sub_08720b0(Unk_NavCharacter* p)
{
    auto* legs = slot<Unk_LegRaycaster*>(p, 0x688);
    if (!legs) return false;
    if (sub_07bb780(legs, 0, -1.0f)[0x71] & 0x10) return true;
    auto* hit = sub_07bb780(legs, 1, -1.0f);
    return ((field<U32>(hit, 0x70) | field<U32>(p, 0x6e0)) & 0x1000) || g_15207a0[0x73];
}

// @func 0x000872130
bool sub_0872130(Unk_NavCharacter* p)
{
    auto* m = machine(p);
    if (current(m) != reinterpret_cast<Unk_FsmStateDesc*>(g_167b300)) return false;
    auto* pack = resolve(m, 0x2dc);
    if (pack->m_type != 0xac710201) return false;
    U32 mode = field<U8>(pack, 0x1a0);
    return slot<bool>(controller(p, 0x58), 0x100, mode);
}

// @func 0x0008721b0
void sub_08721b0(Character* p, U32 mode, U32 priority)
{
    RECON_ASSERTF(priority < 3, "priority >= 0 && priority < kConfigPriorityCount", NAV_CHAR_FILE,
                  "SetStrafeMode", 0x12f9, "NavCharacter::SetStrafeMode(): Invalid priority %d", priority);
    auto& value = field<U32>(p, 0x7f4 + size_t(priority) * 4);
    if (value != mode) {
        sub_0866e80(I32(mode));
        sub_0866ea0(I32(priority));
    }
    value = mode;
}

// @func 0x000872260
void sub_0872260(Character* p, U32 priority)
{
    U32 mode = ~0u;
    if (!priority) {
        alignas(16) U8 config[0xb0];
        using Fn = void (*)(void*, Character*);
        field<Fn>(field<void*>(p, 0), 0x998)(config, p);
        mode = field<U32>(config, 0x84);
    }
    sub_08721b0(p, mode, priority);
}

// @func 0x000872360
U32 sub_0872360(const Unk_NavCharacter* p)
{
    U32 id = field<U32>(p, 0x7fc);
    if (id != ~0u) return id;
    id = field<U32>(p, 0x7f8);
    if (id != ~0u) return id;
    id = field<U32>(p, 0x7f4);
    return id == ~0u ? 0 : id;
}

// @func 0x000872390
void sub_0872390(Character* p, bool reset)
{
    sub_07bec40(p, reset ? 0 : current(machine(p)) == &g_167b330 ? 7 : 5);
}

// @func 0x0008723d0
void sub_08723d0(void*)
{
    // Empty in the image (ret).
}

// @func 0x0008723e0
Locator sub_08723e0(const Unk_NavCharacter* p, U32 joint)
{
    auto* data = field<U8*>(p, 0x158);
    if (!data) return Locator(_mm_setzero_ps(), _mm_setr_ps(0, 0, 0, 1));
    Unk_Mat44 mat;
    // 0x9f6ee0 always returns AL=1 in this build. The shared declaration is void.
    sub_09f6ee0(data + 0x28, &mat, joint);
    for (U32 i = 0; i != 3; ++i)
        mat.row[i].m = _mm_blend_ps(mat.row[i].m, _mm_setzero_ps(), 8);
    mat.row[3].m = _mm_blend_ps(mat.row[3].m, _mm_set1_ps(1.0f), 8);
    Unk_Vec4 rotation;
    sub_0cd1060(&rotation, mat);
    return Locator(mat.row[3].m, rotation.m);
}

// @func 0x0008724a0
Locator sub_08724a0(const Unk_NavCharacter* p)
{
    RECON_ASSERT(field<void*>(p, 0x158), "m_pAnimData", NAV_CHAR_FILE, "GetEyeLocBindPoseLs", 0x1419);
    if (field<U8>(p, 0x731) == g_115ae20.m_value) return Locator(_mm_setzero_ps(), _mm_setr_ps(0, 0, 0, 1));
    auto* obj = reinterpret_cast<NdGameObject*>(const_cast<Unk_NavCharacter*>(p));
    auto* system = static_cast<Unk_AttachSystem*>(sub_07e3df0(obj));
    I32 joint = sub_0a05500(system, field<U8>(p, 0x731));
    return sub_08723e0(p, joint);
}

// @func 0x0008725d0
Unk_Vec4 sub_08725d0(const Unk_NavCharacter* p)
{
    return UnkV_Splat1(sub_08724a0(p).m_pos.m);
}

// @func 0x0008726f0
void sub_08726f0(Unk_NavCharacter* p)
{
    if (!slot<bool>(field<void*>(p, 0x728), 0, p))
        slot<void>(field<void*>(p, 0x728), 8, p);
}

// @func 0x000872730
void sub_0872730(Unk_NavCharacter* p)
{
    if (slot<bool>(field<void*>(p, 0x728), 0, p))
        slot<void>(field<void*>(p, 0x728), 0x20, p, -1.0f);
}

// @func 0x000872780
void sub_0872780(Unk_NavCharacter* p)
{
    if (slot<bool>(field<void*>(p, 0x728), 0, p))
        slot<void>(field<void*>(p, 0x728), 0x18, p);
}

// @func 0x0008727c0
float sub_08727c0(Unk_NavCharacter* p)
{
    auto* c = field<void*>(p, 0x5e8);
    return c ? slot<float>(c, 0x48) : 0.0f;
}

// @func 0x0008727e0
bool sub_08727e0(Unk_NavCharacter* p, const Unk_Vec4* pos, float threshold)
{
    auto& binding = field<BoundFrame>(p, 0xd0);
    auto* parent = binding.GetParentSpace();
    auto* control = sub_08693c0(p);
    if (!control) return false;
    auto local = UnkQ_InvRotate(parent->m_rot.m, _mm_sub_ps(pos->m, parent->m_pos.m));
    return findMesh(control, binding.GetParentSpace(), local, threshold);
}

// @func 0x000872970
bool sub_0872970(const Unk_NavCharacter* p)
{
    auto* m = machine(p);
    return m && current(m) == reinterpret_cast<Unk_FsmStateDesc*>(g_167b300) && sub_0879630(m);
}

// @func 0x0008729b0
U32 sub_08729b0(void*)
{
    return 0;
}

// @func 0x0008729c0
bool sub_08729c0(Process* p)
{
    return slot<bool>(field<void*>(p, 0x728), 0, p);
}

// @func 0x0008729e0
U32 sub_08729e0(void*)
{
    return 0x41c84248;
}

// @func 0x0008729f0
bool sub_08729f0(const Unk_NavCharacter* p)
{
    return current(machine(p)) == &g_167b348;
}

// @func 0x000872a20
void sub_0872a20(Unk_NavCharacter* p, const Unk_NavCharAnimNotify* notify, const char* s1, U32 a, const char* s2)
{
    if (auto* c = controller(p, 0x30))
        slot<void>(c, 0x1b8, notify, s1, a, s2);
}

// @func 0x000872a80
void sub_0872a80(Unk_NavCharacter* p)
{
    sub_087f3e0(machine(p));
}

// @func 0x000872a90
float sub_0872a90(Unk_NavCharacter* p)
{
    if (field<void*>(p, 0x610))
        if (auto* c = controller(p, 0x60)) return slot<float>(c, 0x98);
    return 0.5f;
}

// @func 0x000872ad0
Unk_AiFrame sub_0872ad0(const Unk_NavCharacter* p)
{
    auto* m = machine(p);
    Unk_AiFrame result;
    result.m_value = m ? field<I32>(m, 0x3f4) : -0x40000000;
    return result;
}

// @func 0x000872af0
void sub_0872af0(Character* p)
{
    sub_087f420(machine(p));
}

// @func 0x000872b00
void sub_0872b00(void* p)
{
    field<U8>(p, 0x58) = 0;
}

// @func 0x000872b10
bool sub_0872b10(void* p, void*, Unk_NavCharacter* owner)
{
    if (!owner) return false;
    auto* c = controller(owner, 0x38);
    return c && slot<bool>(c, 0x188, p);
}

// @func 0x000872b50
void sub_0872b50(void*)
{
    // Empty in the image (ret).
}

// @func 0x000872b60
void sub_0872b60(void* p)
{
    sub_0c81050(p);
}

// @func 0x000872b70
bool sub_0872b70(void* p, Unk_AnimStateInstance* state, Locator* out)
{
    Locator original(_mm_setzero_ps(), _mm_setr_ps(0, 0, 0, 1));
    if (!sub_09e6c80(p, state, &original)) return false;
    auto* owner = field<Process*>(field<void*>(p, 0x30), 8);
    if (g_177157c | g_177157b) CheckProcessAccessConflict(owner);
    if (g_177157d) RecordProcessAccess(owner, "", 0, "");
    auto* actions = field<void*>(owner, 0x610);
    auto* loco = slot<void*>(actions, 0x38);
    field<BoundFrame>(owner, 0xd0).GetParentSpace();
    auto& previous = field<Locator>(p, 0x10);
    Locator adjusted(original);
    bool changed;
    if (field<U8>(state, 0xf8) & 0x40) {
        auto* c = slot<void*>(actions, 0x78);
        changed = c && slot<bool>(c, 0x90, state, &previous, &adjusted);
    } else {
        changed = slot<bool>(loco, 0x180, state, &previous, &adjusted);
    }
    if (changed) original = adjusted;
    if (!field<U32>(g_15207a0, 0x18)) original = previous;
    ++field<U32>(p, 0x44);
    *out = original;
    return true;
}

// @func 0x000872d30
Locator sub_0872d30(void* context, const Locator* a, const Locator* b, float t0, float t1, float t)
{
    return sub_09e74c0(context, a, b, t0, t1, t);
}

// @func 0x000872d50
void sub_0872d50(Locator* out, void* p, Unk_AnimStateInstance* state)
{
    auto* owner = Unk_ProcessFromHandleNoMark(field<Unk_ProcessHandleRec*>(p, 0x30), field<U32>(p, 0x38));
    // No null check on the resolved owner in the original.
    auto* parent = field<BoundFrame>(owner, 0xd0).GetParentSpace();
    auto ws = const_cast<BoundFrame&>(state->sub_09e2d40()).GetLocatorWs();
    out->m_pos.m = UnkQ_InvRotate(parent->m_rot.m, _mm_sub_ps(ws.m_pos.m, parent->m_pos.m));
    out->m_rot.m = UnkQ_Mul(UnkQ_Conj(parent->m_rot.m), ws.m_rot.m);
}

// @func 0x000872ee0
void sub_0872ee0(void* self, void* arg)
{
    auto* owner = field<Process*>(field<void*>(self, 0x30), 8);
    if (g_177157b | g_177157c) CheckProcessAccessConflict(owner);
    if (g_177157d) RecordProcessAccess(owner, "", 0, "");
    slot<void>(controller(owner, 0x38), 0x190, arg);
}

// @func 0x000872f60
Locator sub_0872f60(void* p, const Locator* source)
{
    auto* owner = Unk_ProcessFromHandleNoMark(field<Unk_ProcessHandleRec*>(p, 0x30), field<U32>(p, 0x38));
    Locator result(*source);
    auto yaw = [](__m128 q) {
        __m128 v = _mm_blend_ps(q, _mm_setzero_ps(), 5);
        return _mm_mul_ps(v, UnkV_RsqrtNR(UnkV_Dot4(v, v)));
    };
    U32 mode = field<U32>(owner, 0x810);
    if (mode == 0) {
        auto* parent = field<BoundFrame>(owner, 0xd0).GetParentSpace();
        auto q = parent->m_rot.m;
        auto ws = _mm_add_ps(parent->m_pos.m, UnkQ_Rotate(q, source->m_pos.m));
        auto rot = yaw(UnkQ_Mul(q, source->m_rot.m));
        result.m_pos.m = UnkQ_InvRotate(q, _mm_sub_ps(ws, parent->m_pos.m));
        result.m_rot.m = UnkQ_Mul(UnkQ_Conj(q), rot);
    } else if (mode == 1) {
        result.m_rot.m = yaw(source->m_rot.m);
    }
    return result;
}

// @func 0x000873260
void sub_0873260(void* p)
{
    sub_0c81050(p);
}

// @func 0x000873270
float sub_0873270(void*)
{
    return 0.0f;
}

// @func 0x000873280
bool sub_0873280(void* p, Unk_AnimStateInstance* state, float* out)
{
    U32 id = state->sub_09e2b40();
    switch (id) {
    case 0x91eff8b1:
    case 0xb7e27e70:
    case 0x1dcb7e8d:
    case 0xe5dfb0f0: {
        auto* owner = Unk_ProcessFromHandleNoMark(field<Unk_ProcessHandleRec*>(p, 8), field<U32>(p, 0x10));
        float value = 1.0f;
        if (owner && field<void*>(owner, 0x610)) {
            auto* c = controller(owner, 0x58);
            if (c) value = slot<float>(controller(owner, 0x58), 0x110);
        }
        *out = 1.0f - value;
        break;
    }
    default:
        *out = (field<U8>(state, 0xf9) & 4) ? 1.0f : 0.0f;
    }
    return true;
}

// @func 0x0008733e0
float sub_08733e0(void*, const float* a, const float* b, float, float, float t)
{
    return (1.0f - t) * *a + t * *b;
}

// @func 0x000873400
void sub_0873400(void* p)
{
    sub_0c81050(p);
}

// @func 0x000873410
float sub_0873410(void*)
{
    return 0.0f;
}

// @func 0x000873420
bool sub_0873420(void* p, Unk_AnimStateInstance* state, float* out)
{
    U32 id = state->sub_09e2b40();
    switch (id) {
    case 0x91eff8b1:
    case 0xb7e27e70:
    case 0x1dcb7e8d:
    case 0xe5dfb0f0: {
        auto* owner = Unk_ProcessFromHandleNoMark(field<Unk_ProcessHandleRec*>(p, 8), field<U32>(p, 0x10));
        float value = 1.0f;
        if (owner && field<void*>(owner, 0x610)) {
            auto* c = controller(owner, 0x58);
            if (c) value = slot<float>(c, 0x108);
        }
        *out = 1.0f - value;
        break;
    }
    case 0x8fb0e754:
    case 0x9c690f1c:
        *out = 1.0f - sub_08735b0(p);
        break;
    default:
        *out = (field<U8>(state, 0xf9) & 2) ? 1.0f : 0.0f;
    }
    return true;
}

// @func 0x000873590
float sub_0873590(void*, const float* a, const float* b, float, float, float t)
{
    return (1.0f - t) * *a + t * *b;
}

// @func 0x0008735b0
float sub_08735b0(void* p)
{
    auto* owner = Unk_ProcessFromHandleNoMark(field<Unk_ProcessHandleRec*>(p, 8), field<U32>(p, 0x10));
    if (!owner || !field<void*>(owner, 0x610)) return 1.0f;
    auto* c = controller(owner, 0x68);
    if (!c) return 1.0f;
    auto* layer = sub_09fab20(sub_07dcc00(static_cast<NdGameObject*>(owner)), 0x4f0cff90);
    float limit = layer ? 1.0f - slot<float>(const_cast<AnimLayer*>(layer), 8) : 1.0f;
    float value = slot<float>(c, 0x90);
    return value < limit ? value : limit;
}

// @func 0x0008736c0
bool sub_08736c0(Unk_AnimStateInstance* state, void*, const void* data)
{
    U64 flags = field<U64>(state, 0xf8);
    if ((flags & 0x28) && (flags & 0x80000)) {
        BoundFrame copy(state->sub_09e2d40());
        auto* target = field<RigidBody*>(data, 8);
        if (target == field<RigidBodyHandle>(&state->sub_09e2d40(), 8).ToBody()) {
            copy.m_loc.m_pos.m = _mm_add_ps(copy.m_loc.m_pos.m, _mm_loadu_ps(&field<float>(data, 0x10)));
            state->sub_09e2cc0(copy);
        }
    }
    return true;
}

// @func 0x000873750
void sub_0873750()
{
    auto id = StringToStringId("NavCharacter", true);
    auto parent = StringToStringId("Character", true);
    auto* record = reinterpret_cast<Unk_TypeRecord*>(g_167af58);
    sub_0beb8e0(record, const_cast<char*>("NavCharacter"), id, sub_0866f20, 0x10000, parent);
    __cxa_atexit(reinterpret_cast<void (*)(void*)>(sub_0bebaa0), record, g_1520448);
}

// Additional reconstruction by player8.
#include "unk/player-tu0874-more.h"

// @func 0x00086a330
void sub_086a330(Process* p, I32 mode)
{
    slot<void>(controller(p,0x40),0x90,mode);
}

// @func 0x00086a360
I32 sub_086a360(Process* p)
{
    // Tail dispatch, no direct callers. Return width inferred from the
    // adjacent controller getter at +0xa0.
    return slot<I32>(controller(p,0x48),0x98);
}

// @func 0x00086a380
I32 sub_086a380(Process* p)
{
    auto target = controller(p,0x48);
    return target ? slot<I32>(target,0xa0):0;
}

// @func 0x00086b8d0
bool sub_086b8d0(Unk_NavCharacter* p)
{
    slot<void>(controller(p,0x40),0xb0);
    return true;
}
