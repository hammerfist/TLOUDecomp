// TU 584, 0x5c76e0..0x5d1e22 (130 functions). No unique source-path string.
// Script bindings identified by the registration records at 0x5d0800.
// Reconstruction by player9. [I] Local accessors for the character and NPC
// component offsets, shared across calls to the same virtual slots.
#include "unk/player-tu0584.h"
#include <float.h>
#include <math.h>

namespace {
template<class T>
T& field(void* object, size_t offset)
{
    return *reinterpret_cast<T*>(static_cast<U8*>(object) + offset);
}

template<class Result, class... Args>
Result slot(void* object, size_t offset, Args... args)
{
    using Method = Result (*)(void*, Args...);
    return field<Method>(field<void*>(object, 0), offset)(object, args...);
}

void* counters(void* npc)
{
    return field<void*>(field<void*>(field<void*>(npc, 0x610), 8), 0x18);
}

void* history(void* npc)
{
    return slot<void*>(counters(npc), 0xe0);
}

void* reaction(void* npc)
{
    return slot<void*>(field<void*>(npc, 0x610), 0x60);
}
} // namespace

namespace {
__m128 forwardVector(__m128 q)
{
    const __m128 x = UnkV_Splat0(q);
    const __m128 y = UnkV_Splat1(q);
    const __m128 z = UnkV_Splat2(q);
    const __m128 w = UnkV_Splat3(q);
    const __m128 square = _mm_mul_ps(q, q);
    const __m128 xxYY = _mm_add_ps(UnkV_Splat0(square), UnkV_Splat1(square));
    const __m128 xzWY = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    const __m128 yzWX = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    const __m128 forward = _mm_setr_ps(0, 0, 1, 0);
    const __m128 direction = _mm_unpackhi_ps(_mm_unpackhi_ps(xzWY, _mm_sub_ps(_mm_setzero_ps(), xxYY)), yzWX);
    return _mm_add_ps(_mm_add_ps(direction, direction), forward);
}

__m128 rightVector(__m128 q)
{
    const __m128 x = UnkV_Splat0(q);
    const __m128 y = UnkV_Splat1(q);
    const __m128 z = UnkV_Splat2(q);
    const __m128 w = UnkV_Splat3(q);
    const __m128 square = _mm_mul_ps(q, q);
    const __m128 yyZZ = _mm_add_ps(UnkV_Splat1(square), UnkV_Splat2(square));
    const __m128 xzWY = _mm_sub_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    const __m128 xyWZ = _mm_add_ps(_mm_mul_ps(x, y), _mm_mul_ps(w, z));
    const __m128 direction = _mm_unpackhi_ps(_mm_unpackhi_ps(_mm_sub_ps(_mm_setzero_ps(), yyZZ), xzWY), xyWZ);
    return _mm_add_ps(_mm_add_ps(direction, direction), _mm_set_ss(1.0f));
}


bool inStickRange(__m128 stick, __m128 right, __m128 forward, float low, float high)
{
    const float x = _mm_cvtss_f32(UnkV_Dot3(stick, right));
    const float z = _mm_cvtss_f32(UnkV_Dot3(stick, forward));
    float angle = fmodf(atan2f(x, z) * 57.29578f, 360.0f);
    if (angle < -180.0f)
        angle += 360.0f;
    else if (angle > 180.0f)
        angle -= 360.0f;
    return low <= angle && angle <= high;
}
} // namespace

namespace {
float length3(__m128 v)
{
    return _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(v, v)));
}
} // namespace

namespace {
float horizontalLength(__m128 v)
{
    const auto square = _mm_mul_ps(v, v);
    return _mm_cvtss_f32(UnkV_SafeSqrt(_mm_add_ps(UnkV_Splat0(square), UnkV_Splat2(square))));
}

__m128 flatUnit(__m128 v, __m128 fallback)
{
    const auto flat = _mm_blend_ps(v, _mm_setzero_ps(), 10);
    return UnkV_NormalizeOr(flat, UnkV_Dot3(flat, flat), fallback);
}
} // namespace

// $script::facing-angle-in-range?
// @func 0x005c76e0
Unk_ScriptValue sub_05c76e0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 4);
    auto* object = args.sub_0812890(g_1520710, g_1520714);
    auto* target = args.sub_0812890(g_1520710, g_1520714);
    const float low = args.NextFloat(0.0f, g_1520714);
    const float high = args.NextFloat(0.0f, g_1520714);
    const bool usePoints = args.sub_08119d0(false, g_1520714);
    if (!object || !target)
        return Unk_SV(0);
    auto& frame = field<BoundFrame>(object, 0xd0);
    const auto z = _mm_setr_ps(0, 0, 1, 0);
    const auto x = _mm_set_ss(1.0f);
    auto forward = flatUnit(forwardVector(frame.GetLocatorWs().m_rot.m), z);
    if (usePoints) {
        void* attachments = sub_07e05f0(object);
        Unk_AttachIndex a(0xff), b(0xff);
        if (attachments && sub_0a053b0(attachments, &a, 0xc2c715dc) && sub_0a053b0(attachments, &b, 0x7141cb0e)) {
            const auto first = GetLocator(attachments, a).m_pos.m;
            const auto second = GetLocator(attachments, b).m_pos.m;
            const auto delta = _mm_blend_ps(_mm_sub_ps(first, second), _mm_setzero_ps(), 2);
            const auto dir = UnkV_NormalizeOr(delta, UnkV_Dot3(delta, delta), x);
            const auto side = _mm_mul_ps(_mm_permute_ps(dir, 9), _mm_setr_ps(0, 1, 0, 0));
            forward = _mm_permute_ps(_mm_sub_ps(_mm_mul_ps(dir, x), side), 9);
        }
    }
    const auto right = flatUnit(rightVector(frame.GetLocatorWs().m_rot.m), x);
    const auto pos = field<BoundFrame>(target, 0xd0).GetLocatorWs().m_pos.m;
    const auto direction = flatUnit(_mm_sub_ps(pos, frame.GetLocatorWs().m_pos.m), z);
    const float angle = atan2f(_mm_cvtss_f32(UnkV_Dot3(direction, right)),
                               _mm_cvtss_f32(UnkV_Dot3(direction, forward))) * 57.29578f;
    return Unk_SV(high >= angle && angle >= low);
}

// $script::stick-angle-in-range?
// @func 0x005c7bc0
Unk_ScriptValue sub_05c7bc0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 4);
    Character* player = sub_0042de0(&args, g_1520710, g_1520714);
    auto* object = args.sub_0812890(g_1520710, g_1520714);
    const float low = args.NextFloat(0.0f, g_1520714);
    const float high = args.NextFloat(0.0f, g_1520714);
    auto* state = sub_05e3fa0();
    if (!player || !object || !state)
        return Unk_SV(0);
    const auto stick = field<Unk_Vec4>(state, 0x3c0).m;
    if (!(_mm_cvtss_f32(UnkV_Dot3(stick, stick)) > 0.0f))
        return Unk_SV(0);
    const auto target = field<BoundFrame>(object, 0xd0).GetLocatorWs().m_pos.m;
    const auto delta = _mm_sub_ps(target, player->m_boundFrame.GetLocatorWs().m_pos.m);
    const auto forward = UnkV_NormalizeOr(delta, UnkV_Dot3(delta, delta), _mm_setzero_ps());
    const auto side = _mm_sub_ps(_mm_mul_ps(forward, _mm_set_ss(1.0f)),
                                 _mm_mul_ps(_mm_permute_ps(forward, 9), _mm_setr_ps(0, 1, 0, 0)));
    return Unk_SV(inStickRange(stick, _mm_permute_ps(side, 9), forward, low, high));
}

// $script::stick-player-angle-in-range?
// @func 0x005c7e30
Unk_ScriptValue sub_05c7e30(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 3);
    Character* player = sub_0042de0(&args, g_1520710, g_1520714);
    const float low = args.NextFloat(0.0f, g_1520714);
    const float high = args.NextFloat(0.0f, g_1520714);
    auto* state = sub_05e3fa0();
    if (!player || !state)
        return Unk_SV(0);
    const auto stick = field<Unk_Vec4>(state, 0x3c0).m;
    if (!(_mm_cvtss_f32(UnkV_Dot3(stick, stick)) > 0.0f))
        return Unk_SV(0);
    const auto q = player->m_boundFrame.GetLocatorWs().m_rot.m;
    return Unk_SV(inStickRange(stick, rightVector(q), forwardVector(q), low, high));
}

// $script::character-on-screen?
// @func 0x005c8070
Unk_ScriptValue sub_05c8070(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    auto* object = args.sub_0812890(g_1520710, g_1520714);
    if (!object)
        return Unk_SV(0);
    const auto position = slot<Locator>(object, 0x258, 0xb7483642u).m_pos;
    return Unk_SV(sub_0748160(0, &position, 0.0f));
}

// $script::distance-closing?
// @func 0x005c8100
Unk_ScriptValue sub_05c8100(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    auto* a = static_cast<Character*>(args.sub_0812940(g_1520710, g_1520714));
    auto* b = static_cast<Character*>(args.sub_0812940(g_1520710, g_1520714));
    if (!a || !b)
        return Unk_SV(0);
    const auto* parent = a->m_boundFrame.GetParentSpace();
    const auto local = slot<Unk_Vec4>(a, 0x660);
    const auto velocity = UnkQ_Rotate(parent->m_rot.m, local.m);
    const auto start = a->m_boundFrame.GetLocatorWs().m_pos.m;
    const auto delta = _mm_sub_ps(start, b->m_boundFrame.GetLocatorWs().m_pos.m);
    return Unk_SV(_mm_cvtss_f32(UnkV_Dot3(delta, velocity)) < 0.0f);
}

// $script::against-low-cover-dir?
// @func 0x005c82a0
Unk_ScriptValue sub_05c82a0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    void* data = args.sub_0811b90(g_1520710, g_1520714);
    const U32 dir = args.sub_0811a10(0, g_1520714);
    U16 result = 0;   // a U16 flag per direction (bits 2, 4, 6) [V 0x5c833c]
    switch (dir)
    {
    case 0: result = (field<U16>(data, 0x390) >> 2) & 1; break;
    case 1: result = (field<U16>(data, 0x390) >> 4) & 1; break;
    case 2: result = (field<U16>(data, 0x390) >> 6) & 1; break;
    }
    return Unk_SV(result);
}

// $script::against-wall-dir?
// @func 0x005c8360
Unk_ScriptValue sub_05c8360(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    void* data = args.sub_0811b90(g_1520710, g_1520714);
    const U32 dir = args.sub_0811a10(0, g_1520714);
    U64 result = 0;   // a flag per direction (bits 3, 5, 7), chosen by a switch [V 0x5c83ba]
    // Q14: bits 3 and 5 are tested as booleans and bit 7 is shifted out, the forms that give
    // the original's 32-bit (0x5c83d5, 0x5c83fd) and 64-bit (0x5c83e9) bit extracts.
    switch (dir)
    {
    case 0: result = (field<U16>(data, 0x390) & 8) != 0; break;
    case 1: result = (field<U16>(data, 0x390) & 0x20) != 0; break;
    case 2: result = (field<U16>(data, 0x390) >> 7) & 1; break;
    }
    return Unk_SV(result);
}

// $script::collision-between-attacker-and-target?
// @func 0x005c8420
Unk_ScriptValue sub_05c8420(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    void* data = args.sub_0811b90(g_1520710, g_1520714);
    return Unk_SV((field<U16>(data, 0x390) >> 0) & 1);
}

// $script::get-wall-impact-angle
// @func 0x005c8490
Unk_ScriptValue sub_05c8490(int argc, Unk_ScriptValue* argv, const void* self)
{
    float result = 0.0f;   // one field per direction, chosen by a switch [V 0x5c84e8]
    {
        // Q14: the argument iterator is scoped so that it is destroyed before the value is
        // boxed (the original keeps the float across the destructor call, 0x5c851d).
        ScriptArgIterator args(argc, argv, self, 2);
        void* data = args.sub_0811b90(g_1520710, g_1520714);
        const U32 dir = args.sub_0811a10(0, g_1520714);
        switch (dir)
        {
        case 0: result = field<float>(data, 0x1e0); break;
        case 1: result = field<float>(data, 0x1e4); break;
        case 2: result = field<float>(data, 0x1e8); break;
        }
    }
    return Unk_SVFloat(result);
}

// $script::get-wall-impact-distance
// @func 0x005c8540
Unk_ScriptValue sub_05c8540(int argc, Unk_ScriptValue* argv, const void* self)
{
    float result = -1.0f;   // one field per direction, chosen by a switch [V 0x5c8598]
    {
        // Q14: the argument iterator is scoped so that it is destroyed before the value is
        // boxed (the original keeps the float across the destructor call, 0x5c85d3).
        ScriptArgIterator args(argc, argv, self, 2);
        void* data = args.sub_0811b90(g_1520710, g_1520714);
        const U32 dir = args.sub_0811a10(0, g_1520714);
        switch (dir)
        {
        case 0: result = field<float>(data, 0x1f0); break;
        case 1: result = field<float>(data, 0x1f4); break;
        case 2: result = field<float>(data, 0x1f8); break;
        }
    }
    return Unk_SVFloat(result);
}

// $script::get-wall-object-dir
// @func 0x005c8600
Unk_ScriptValue sub_05c8600(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    void* data = args.sub_0811b90(g_1520710, g_1520714);
    if (!data)
        return Unk_SV(0);
    const U32 dir = args.sub_0811a10(0, g_1520714);
    if (dir > 2)
        return Unk_SV(0);
    // One handle per direction from +0x200, indexed in 64 bits [V 0x5c8671].
    const auto& handle = *(const Unk_ProcessHandle*)((U8*)data + 0x200 + 16 * (size_t)dir);
    auto* target = Unk_ProcessFromHandle(handle);
    return Unk_SV(target ? target->field_a8 : 0);
}

// $script::wall-within-anim-range?
// @func 0x005c8710
Unk_ScriptValue sub_05c8710(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 5);
    void* data = args.sub_0811b90(g_1520710, g_1520714);
    auto* actor = static_cast<Character*>(args.sub_0812940(g_1520710, g_1520714));
    const auto id = args.sub_0811a90(0, g_1520714);
    const float before = args.NextFloat(0.0f, g_1520714);
    const float after = args.NextFloat(0.0f, g_1520714);
    const auto* anim = sub_09f99e0(sub_07dcc00(actor), id);
    if (!anim) {
        args.sub_08118f0("melee animation not found: '%s'\n", "");
        return Unk_SV(0);
    }
    const U32 skeleton = slot<U32>(actor, 0x2c0, 0);
    auto& frame = actor->m_boundFrame;
    const auto from = frame.GetLocatorWs();
    Locator out;
    if (!sub_09dce40(skeleton, anim, &from, &out, false, 0.0f))
        return Unk_SV(0);
    // Preserve the additional frame refreshes at 0x5c8820..0x5c89c0.
    frame.GetLocatorWs();
    const auto start = frame.GetLocatorWs().m_pos.m;
    frame.GetLocatorWs();
    frame.GetLocatorWs();
    frame.GetLocatorWs();
    if (!(field<U8>(data, 0x391) & 3))
        return Unk_SV(0);
    const float distance = length3(_mm_sub_ps(out.m_pos.m, start));
    const auto pos = frame.GetLocatorWs().m_pos.m;
    auto& wall = field<BoundFrame>(data, 0x140);
    const float wallDistance = length3(_mm_sub_ps(wall.GetLocatorWs().m_pos.m, pos));
    wall.GetLocatorWs();
    return Unk_SV(wallDistance >= distance - before && distance + after >= wallDistance);
}

// $script::off-ledge?
// @func 0x005c8a40
Unk_ScriptValue sub_05c8a40(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    void* data = args.sub_0811b90(g_1520710, g_1520714);
    return Unk_SV((field<U16>(data, 0x390) & 2) != 0);
}

// $script::attacker-blocking-defender?
// @func 0x005c8ab0
Unk_ScriptValue sub_05c8ab0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    auto* attacker = static_cast<Character*>(args.sub_0812940(g_1520710, g_1520714));
    auto* defender = static_cast<Character*>(args.sub_0812940(g_1520710, g_1520714));
    if (!attacker || !defender || field<U32>(attacker, 0x30) != 0xa5a63e9b)
        return Unk_SV(0);
    auto* action = slot<Process*>(history(defender), 0x20);
    if (action && sub_05d4840(action, attacker) && (sub_05d4110(action)[0x18] & 2))
        return Unk_SV(1);
    return Unk_SV(0);
}

// $script::on-slope-up?
// @func 0x005c8b90
Unk_ScriptValue sub_05c8b90(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    auto* a = static_cast<Character*>(args.sub_0812940(g_1647b94, g_1520714));
    auto* b = static_cast<Character*>(args.sub_0812940(g_1647b94, g_1520714));
    if (!a || !b)
        return Unk_SV(0);
    const auto y = UnkV_Splat1(b->m_boundFrame.GetLocatorWs().m_pos.m);
    const auto height = _mm_sub_ss(y, UnkV_Splat1(a->m_boundFrame.GetLocatorWs().m_pos.m));
    const auto end = b->m_boundFrame.GetLocatorWs().m_pos.m;
    const auto delta = _mm_mul_ps(_mm_sub_ps(end, a->m_boundFrame.GetLocatorWs().m_pos.m), _mm_setr_ps(1, 0, 1, 0));
    const auto length = UnkV_SafeSqrt(UnkV_Dot3(delta, delta));
    const float angle = atan2f(_mm_cvtss_f32(height), _mm_cvtss_f32(length)) * 57.29578f;
    return Unk_SV(fabsf(angle - 30.0f) < 20.0f);
}

// $script::on-slope-down?
// @func 0x005c8d30
Unk_ScriptValue sub_05c8d30(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    auto* a = static_cast<Character*>(args.sub_0812940(g_1647b94, g_1520714));
    auto* b = static_cast<Character*>(args.sub_0812940(g_1647b94, g_1520714));
    if (!a || !b)
        return Unk_SV(0);
    const auto y = UnkV_Splat1(b->m_boundFrame.GetLocatorWs().m_pos.m);
    const auto height = _mm_sub_ss(y, UnkV_Splat1(a->m_boundFrame.GetLocatorWs().m_pos.m));
    const auto end = b->m_boundFrame.GetLocatorWs().m_pos.m;
    const auto delta = _mm_mul_ps(_mm_sub_ps(end, a->m_boundFrame.GetLocatorWs().m_pos.m), _mm_setr_ps(1, 0, 1, 0));
    const auto length = UnkV_SafeSqrt(UnkV_Dot3(delta, delta));
    const float angle = atan2f(_mm_cvtss_f32(height), _mm_cvtss_f32(length)) * 57.29578f;
    return Unk_SV(fabsf(angle + 30.0f) < 20.0f);
}

// $script::npc-unaware-of-character?
// @func 0x005c90d0
Unk_ScriptValue sub_05c90d0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    Character* npc = sub_00431f0(&args, g_1520710, g_1520714, true);
    auto* actor = static_cast<Character*>(args.sub_0812940(g_1520710, g_1520714));
    if (!npc || !actor)
        return Unk_SV(0);
    auto* entity = sub_00bab90(npc, {actor->m_pHandle, actor->field_8c});
    return Unk_SV(!entity || field<I32>(entity, 0x50) <= 1);
}

// $script::get-character-health
// @func 0x005c9190
Unk_ScriptValue sub_05c9190(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    auto* actor = static_cast<Character*>(args.sub_0812940(g_1647b94, g_1520714));
    return Unk_SV(actor ? slot<I32>(field<void*>(actor, 0x3e8), 0xb0) : -1);
}

// $script::player-in-stealth?
// @func 0x005c9c90
Unk_ScriptValue sub_05c9c90(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    Character* player = sub_0042de0(&args, g_1520710, g_1520714);
    return Unk_SV(player && sub_0472f90(&field<U8>(player, 0x2528)));
}

// $script::player-is-running?
// @func 0x005c9d10
Unk_ScriptValue sub_05c9d10(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    Character* player = sub_0042de0(&args, g_1520710, g_1520714);
    if (!player)
        return Unk_SV(0);
    U64 result = 0;   // cleared before the switch, set to 1 by the cases [V 0x5c9d7d, 0x5c9dfe]
    switch (sub_09cd890(sub_09fa100(sub_07dcc00(player), 0x7339d08c))) {
    case 0xfd739138:
    case 0x18b42c6c:
    case 0x8decea42:
    case 0x9c07ca40:
    case 0xb857b091:
    case 0xd09ce775:
    case 0xe6bbf5a7:
    case 0xf5bf837b:
    case 0xb9ae580b:
    case 0xc8c8cbeb:
    case 0xc9312371:
    case 0x5c0ed202:
    case 0x5b13eea7:
        result = 1;
        break;
    }
    return Unk_SV(result);
}

// $script::set-player-anim-rate-multiplier
// @func 0x005c9e20
Unk_ScriptValue sub_05c9e20(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    const float value = args.NextFloat(1.0f, g_1520714);
    auto* rate = &field<float>(g_15f8988, 4);
    const float initial = 1.0f;
    sub_0bcbaa0(rate, &initial);
    // Q14: the duration sits in its own 8-aligned slot: a one-member object, not a scalar.
    struct { I32 m_value; } duration = {30};
    sub_0bca690(0x78047738, rate, &value, 100, &duration.m_value, 1.0f);
    return Unk_SV(0);
}

// $script::not-on-slope?
// @func 0x005c9ed0
Unk_ScriptValue sub_05c9ed0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    auto* a = static_cast<Character*>(args.sub_0812940(g_1520710, g_1520714));
    auto* b = static_cast<Character*>(args.sub_0812940(g_1520710, g_1520714));
    if (!a || !b)
        return Unk_SV(0);
    const auto end = b->m_boundFrame.GetLocatorWs().m_pos.m;
    const auto start = a->m_boundFrame.GetLocatorWs().m_pos.m;
    const auto height = UnkV_Splat1(_mm_sub_ps(end, start));
    const auto delta = _mm_blend_ps(_mm_sub_ps(start, end), _mm_setzero_ps(), 10);
    const auto length = UnkV_SafeSqrt(UnkV_Dot3(delta, delta));
    const float angle = atan2f(_mm_cvtss_f32(height), _mm_cvtss_f32(length)) * 57.29578f;
    return Unk_SV(!(fabsf(angle) > 10.0f));
}

// $script::player-in-run?
// @func 0x005ca040
Unk_ScriptValue sub_05ca040(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    Character* player = sub_0042de0(&args, g_1520710, g_1520714);
    return Unk_SV(player && sub_09cd890(sub_09fad80(sub_07dcc00(player))) == 0x25a767cf);
}

// $script::clear-successive-punches
// @func 0x005ca230
Unk_ScriptValue sub_05ca230(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    Character* player = sub_0042de0(&args, g_1520710, g_1520714);
    if (player)
        slot<void>(field<void*>(player, 0x1170), 0x1d0);
    return Unk_SV(0);
}

// $script::get-successive-punches
// @func 0x005ca2a0
Unk_ScriptValue sub_05ca2a0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    Character* player = sub_0042de0(&args, g_1520710, g_1520714);
    return Unk_SV(player ? slot<U32>(field<void*>(player, 0x1170), 0x1d8) : 0);
}

// $script::get-num-counters-performed
// @func 0x005ca320
Unk_ScriptValue sub_05ca320(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    Character* npc = sub_00431f0(&args, g_1520710, g_1520714, true);
    return Unk_SV(npc ? slot<I32>(counters(npc), 0xa8) : 0);
}

// $script::increment-num-counters-performed
// @func 0x005ca3a0
Unk_ScriptValue sub_05ca3a0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    Character* npc = sub_00431f0(&args, g_1520710, g_1520714, true);
    if (npc)
        slot<void>(counters(npc), 0xb0);
    return Unk_SV(0);
}

// $script::get-current-num-punches-for-stun
// @func 0x005ca490
Unk_ScriptValue sub_05ca490(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    Character* npc = sub_00431f0(&args, g_1520710, g_1520714, true);
    if (!npc)
        return Unk_SV(0);
    sub_0c84610(2);
    const U32 current = slot<U32>(history(npc), 0x60);
    const U32 limit = slot<U32>(history(npc), 0x68);
    sub_0c84640("Stun ammount: %d/%d\n", current, limit);
    return Unk_SV(slot<U32>(history(npc), 0x60));
}

// $script::get-num-punches-needed-for-stun
// @func 0x005ca590
Unk_ScriptValue sub_05ca590(int, Unk_ScriptValue*, const void*)
{
    return Unk_SV(100);
}

// $script::clear-num-punches-for-stun
// @func 0x005ca5a0
Unk_ScriptValue sub_05ca5a0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    Character* npc = sub_00431f0(&args, g_1520710, g_1520714, true);
    if (npc)
        slot<void>(history(npc), 0x78);
    return Unk_SV(0);
}

// $script::character-attacking-character?
// @func 0x005cadf0
Unk_ScriptValue sub_05cadf0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 3);
    auto* a = static_cast<Character*>(args.sub_0812940(g_1520710, g_1520714));
    auto* b = static_cast<Character*>(args.sub_0812940(g_1520710, g_1520714));
    if (!a || !b)
        return Unk_SV(0);
    const I32 time = args.sub_08119f0(0, g_1520714);
    auto* action = slot<Process*>(a, 0x7f8);
    if (!action || !(sub_05d4110(action)[0x18] & 0x20))
        return Unk_SV(0);
    const auto& target = field<Unk_ProcessHandle>(action, 0x248);
    if (Unk_ProcessFromHandle(target) != b)
        return Unk_SV(0);
    if (time > 0) {
        auto* track = sub_05d5290(action, a);
        if (track) {
            const float current = slot<float>(track, 0x48);
            const float phase = float(time) + current;
            if (phase > slot<float>(track, 0x50))
                return Unk_SV(0);
        }
    }
    return Unk_SV(1);
}

// $script::david-is-blocking?
// @func 0x005cb0b0
Unk_ScriptValue sub_05cb0b0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    Character* npc = sub_00431f0(&args, g_1520710, g_1520714, true);
    U64 result=0;   // Q14: the result is defaulted before the test, as the original zeroes it first
    if (npc) result=slot<bool>(reaction(npc), 0xd8);
    return Unk_SV(result);
}

// $script::t1-swap-head
// @func 0x005cb880
Unk_ScriptValue sub_05cb880(int, Unk_ScriptValue*, const void*)
{
    // The registered native is a constant-zero return in this build.
    return Unk_SV(0);
}

// $script::get-num-punches-before-block
// @func 0x005cbb70
Unk_ScriptValue sub_05cbb70(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    Character* npc = sub_00431f0(&args, g_1520710, g_1520714, true);
    return Unk_SV(npc ? slot<I32>(history(npc), 0x90) : 10000);
}

// $script::get-num-punches-landed
// @func 0x005cbc00
Unk_ScriptValue sub_05cbc00(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    Character* npc = sub_00431f0(&args, g_1520710, g_1520714, true);
    return Unk_SV(npc ? slot<I32>(counters(npc), 0x98) : 0);
}

// $script::increment-num-blocks
// @func 0x005cbc80
Unk_ScriptValue sub_05cbc80(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    Character* npc = sub_00431f0(&args, g_1520710, g_1520714, true);
    if (npc)
        slot<void>(history(npc), 0x80);
    return Unk_SV(0);
}

// $script::should-npc-sync-player?
// @func 0x005cc150
Unk_ScriptValue sub_05cc150(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    Character* player = sub_0042de0(&args, g_1520710, g_1520714);
    auto* actor = static_cast<Character*>(args.sub_0812940(g_1520710, g_1520714));
    if (!player || !actor)
        return Unk_SV(0);
    const auto velocity = field<Unk_Vec4>(player, 0x1e90).m;
    const float speed = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(velocity, velocity)));
    const auto pos = actor->m_boundFrame.GetLocatorWs().m_pos.m;
    const auto delta = _mm_sub_ps(pos, player->m_boundFrame.GetLocatorWs().m_pos.m);
    const auto flat = _mm_blend_ps(delta, _mm_setzero_ps(), 10);
    const auto dir = UnkV_NormalizeOr(flat, UnkV_Dot3(flat, flat), _mm_setr_ps(0, 0, 1, 0));
    const auto forward = forwardVector(player->m_boundFrame.GetLocatorWs().m_rot.m);
    return Unk_SV(speed <= 2.5f || _mm_cvtss_f32(UnkV_Dot3(forward, dir)) >= 0.7f);
}

// @func 0x005cc910
void sub_05cc910(Character* actor, float cooldown)
{
    if (!actor)
        return;
    auto* physics = field<void*>(actor, 0x210);
    auto* bodies = physics ? field<void**>(physics, 0x78) : nullptr;
    if (bodies && field<U32>(physics, 0x2c) && bodies[0]) {
        void* jointed = bodies[0];
        for (U32 i = 0; i < sub_08d2850(jointed); ++i) {
            auto* base = field<U8*>(jointed, 0x58);
            auto* body = base ? base + size_t(i) * 0x60 : nullptr;
            auto* sound = field<void*>(body, 0x48);
            if (sound)
                field<float>(sound, 0x28) = cooldown;
        }
    }
    if (slot<void*>(actor, 0x388) && field<void*>(slot<void*>(actor, 0x388), 0x48)) {
        auto* sound = field<void*>(slot<void*>(actor, 0x388), 0x48);
        field<float>(sound, 0x28) = cooldown;
    }
}

// $script::set-ragdoll-phys-sound-cooldown
// @func 0x005cca00
Unk_ScriptValue sub_05cca00(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    auto* actor = static_cast<Character*>(args.sub_0812940(g_1647b94, g_1520714));
    sub_05cc910(actor, args.NextFloat(1.0f, g_1520714));
    return Unk_SV(0);
}

// $script::player-delay-air-punch
// @func 0x005ccc70
Unk_ScriptValue sub_05ccc70(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    Character* player = sub_0042de0(&args, g_1647b94, g_1520714);
    if (player) {
        auto* control = field<void*>(player, 0x1170);
        // The slot is read before the duration is looked up [V 0x5ccccb].
        auto fn = field<void (*)(void*, float)>(*(void**)control, 0x1f0);
        fn(control, *static_cast<const float*>(LookupPointer(0xa084d0d1)));
    }
    return Unk_SV(0);
}

// $script::character-blocking?
// @func 0x005ccde0
Unk_ScriptValue sub_05ccde0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    auto* actor = static_cast<Character*>(args.sub_0812940(g_1520710, g_1520714));
    if (!actor)
        return Unk_SV(0);
    if (Unk_NetIsNetGame() && !sub_03eb200(g_15d5d40)) {
        const U32 bit = field<U32>(g_15dfea8, 0x14);
        void* type = field<void*>(actor, 0x38);
        if ((field<U64>(type, 0x20 + (bit / 64) * 8) >> (bit & 63)) & 1) {
            auto* tracker = sub_03f4800(g_15d5d40, actor);
            return Unk_SV(tracker && sub_0388f20(tracker));
        }
    }
    auto* action = slot<Process*>(actor, 0x7f8);
    return Unk_SV(action && (sub_05d4110(action)[0x18] & 2));
}

// $script::is-playing-hit-reaction?
// @func 0x005cd260
Unk_ScriptValue sub_05cd260(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    Character* npc = sub_00431f0(&args, g_1647b94, g_1520714, true);
    return Unk_SV(npc && slot<bool>(reaction(npc), 0x60));
}

// $script::time-since-hit-reaction
// @func 0x005cd2e0
Unk_ScriptValue sub_05cd2e0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    Character* npc = sub_00431f0(&args, g_1647b94, g_1520714, true);
    if (!npc)
        return Unk_SVFloat(FLT_MAX);
    const auto time = slot<Unk_ProcessFrames>(reaction(npc), 0x138);
    return Unk_SVFloat(float(time.m_value) / 300.0f);
}

// $script::set-attack-done
// @func 0x005cd400
Unk_ScriptValue sub_05cd400(int, Unk_ScriptValue*, const void*)
{
    sub_05e1970();
    return Unk_SV(0);
}

// $script::physicalize-ragdoll
// @func 0x005cd550
Unk_ScriptValue sub_05cd550(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    auto* actor = static_cast<Character*>(args.sub_0812940(g_1520710, g_1520714));
    if (actor)
        sub_07bfbe0(0.2f, actor, true, 0);
    return Unk_SV(0);
}

// $script::is-ambushing?
// @func 0x005cd5d0
Unk_ScriptValue sub_05cd5d0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    auto* actor = static_cast<Character*>(args.sub_0812940(g_1520710, g_1520714));
    if (auto* special = sub_0139a00(actor))
        return Unk_SV(sub_0136c90(special));
    if (!sub_0bebb00(field<const Unk_TypeRecord*>(actor, 0x38), 0xac6f8fdd) || sub_00a07a0(actor) != 0x16)
        return Unk_SV(0);
    auto* entity = sub_009c740(actor);
    if (!entity)
        return Unk_SV(0);
    const auto& target = field<Unk_ProcessHandle>(entity, 0x38);
    if (!sub_046ef40(Unk_ProcessFromHandle(target.m_pRec, target.m_id)))
        return Unk_SV(0);
    if (sub_020c9f0(entity, sub_020ca10(entity, -1)).m_value < 901)
        return Unk_SV(0);
    const auto pos = field<Unk_Vec4>(entity, 0x1d0).m;
    const auto delta = _mm_sub_ps(pos, actor->m_boundFrame.GetLocatorWs().m_pos.m);
    const auto square = _mm_mul_ps(delta, delta);
    const auto distanceSq = _mm_add_ps(UnkV_Splat0(square), UnkV_Splat2(square));
    return Unk_SV(_mm_cvtss_f32(distanceSq) > 9.0f && !sub_009f640(actor));
}

// $script::target-in-anim-range?
// @func 0x005cd7b0
Unk_ScriptValue sub_05cd7b0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 4);
    auto* actor = static_cast<Character*>(args.sub_0812940(g_1520710, g_1520714));
    auto* target = static_cast<Character*>(args.sub_0812940(g_1520710, g_1520714));
    void* data = args.sub_0811b90(g_1520710, g_1520714);
    args.sub_08119d0(false, g_1520714);
    if (!actor || !target || !data || !field<void*>(data, 0x20))
        return Unk_SV(0);
    auto* control = sub_07dcc00(actor);
    const auto* anim = sub_09f99e0(control, field<U32>(field<void*>(data, 0x20), 8));
    if (!anim)
        return Unk_SV(0);
    const float duration = float(anim->field_28->field_22) * anim->field_28->field_2c;
    Locator start, point, end;
    const bool hasStart = sub_09dc5f0(slot<U32>(actor, 0x2c0, 0), anim, 0xeb87513f, &start, false, false, 0, 0.0f);
    const bool hasPoint = sub_09dc5f0(slot<U32>(actor, 0x2c0, 0), anim, 0x47882ff8, &point, false, false, 0, 1.0f);
    // The third sample's return value is ignored by the caller at 0x5cd7b0.
    sub_09dc5f0(slot<U32>(actor, 0x2c0, 0), anim, 0xeb87513f, &end, false, false, 0, 1.0f);
    if (!hasStart)
        return Unk_SV(0);
    auto pos = start.m_pos.m;
    if (hasPoint) {
        const auto local = UnkQ_InvRotate(end.m_rot.m, _mm_sub_ps(point.m_pos.m, end.m_pos.m));
        pos = _mm_add_ps(pos, UnkQ_Rotate(start.m_rot.m, local));
    }
    float range = horizontalLength(_mm_sub_ps(_mm_setzero_ps(), pos));
    const auto velocity = _mm_blend_ps(_mm_setzero_ps(), field<Unk_Vec4>(target, 0x230).m, 5);
    const auto other = target->m_boundFrame.GetLocatorWs().m_pos.m;
    const float distance = horizontalLength(_mm_sub_ps(other, actor->m_boundFrame.GetLocatorWs().m_pos.m));
    const float rate = range * _mm_cvtss_f32(UnkV_RecipNR(_mm_set1_ps(duration)));
    // The extra term at 0x5cdbed uses the zeroed register even when speed exceeds rate.
    if (length3(velocity) > rate)
        range = duration * 0.0f + (range + 0.0f);
    return Unk_SV(range >= distance);
}

// $script::get-target-dist-from-locator
// @func 0x005cdc30
Unk_ScriptValue sub_05cdc30(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 4);
    auto* actor = static_cast<Character*>(args.sub_0812940(g_1520710, g_1520714));
    auto* target = static_cast<Character*>(args.sub_0812940(g_1520710, g_1520714));
    void* data = args.sub_0811b90(g_1520710, g_1520714);
    const auto channel = args.NextStringId(g_1520710, g_1520714);
    args.sub_08119d0(false, g_1520714);
    if (!actor || !target || !data || !field<void*>(data, 0x20))
        return Unk_SVFloat(1000.0f);
    auto* control = sub_07dcc00(actor);
    const auto* anim = sub_09f99e0(control, field<U32>(field<void*>(data, 0x20), 8));
    Locator local;
    if (!anim || !sub_09dc5f0(slot<U32>(actor, 0x2c0, 0), anim, channel, &local, false, false, 0, 0.0f))
        return Unk_SVFloat(1000.0f);
    const auto world = actor->m_boundFrame.GetLocatorWs();
    const auto end = _mm_add_ps(UnkQ_Rotate(world.m_rot.m, local.m_pos.m), world.m_pos.m);
    const auto pos = target->m_boundFrame.GetLocatorWs().m_pos.m;
    const auto start = actor->m_boundFrame.GetLocatorWs().m_pos.m;
    const auto segment = _mm_sub_ps(end, start);
    const auto delta = _mm_sub_ps(pos, start);
    const auto square = UnkV_Dot3(segment, segment);
    if (_mm_cvtss_f32(square) < FLT_EPSILON)
        return Unk_SVFloat(length3(delta));
    const auto projection = _mm_mul_ss(UnkV_Dot3(delta, segment), UnkV_RecipNR(square));
    const float t = _mm_cvtss_f32(projection);
    const float clamped = t <= 1.0f ? (t >= 0.0f ? t : 0.0f) : 1.0f;
    return Unk_SVFloat(length3(_mm_sub_ps(delta, _mm_mul_ps(segment, _mm_set1_ps(clamped)))));
}

// $script::get-locator-from-attack
// @func 0x005cdfb0
Unk_ScriptValue sub_05cdfb0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 4);
    auto* actor = static_cast<Character*>(args.sub_0812940(g_1520710, g_1520714));
    void* data = args.sub_0811b90(g_1520710, g_1520714);
    const auto channel = args.NextStringId(g_1520710, g_1520714);
    args.sub_08119d0(false, g_1520714);
    const Unk_AllocContext context = {11};
    auto* result = new (sub_0c81270(0x60, &context, 16)) BoundFrame();
    if (actor && data && field<void*>(data, 0x20)) {
        *result = actor->m_boundFrame;
        auto* control = sub_07dcc00(actor);
        const auto id = field<U32>(field<void*>(data, 0x20), 8);
        const auto* anim = sub_09f99e0(control, id);
        Locator local;
        if (anim && sub_09dc5f0(slot<U32>(actor, 0x2c0, 0), anim, channel, &local, false, false, 0, 0.0f)) {
            const auto world = actor->m_boundFrame.GetLocatorWs();
            const auto pos = _mm_add_ps(UnkQ_Rotate(world.m_rot.m, local.m_pos.m), world.m_pos.m);
            result->SetLocatorWs(Locator(pos, UnkQ_Mul(world.m_rot.m, local.m_rot.m)));
        }
    }
    return Unk_SVPtr(result);
}

// $script::target-in-cover-move-range?
// @func 0x005ce210
Unk_ScriptValue sub_05ce210(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 4);
    auto* actor = static_cast<Character*>(args.sub_0812940(g_1520710, g_1520714));
    auto* target = static_cast<Character*>(args.sub_0812940(g_1520710, g_1520714));
    void* data = args.sub_0811b90(g_1520710, g_1520714);
    const auto channel = args.NextStringId(g_1520710, g_1520714);
    args.sub_08119d0(false, g_1520714);
    auto* player = sub_049c950(actor);
    if (!data || !target || !player || !field<void*>(data, 0x20))
        return Unk_SVFloat(1000.0f);
    // [I] Cover slot +0x118 returns a locator followed by a validity flag.
    struct CoverSample {
        Locator locator;
        bool valid;
    };
    const auto cover = slot<CoverSample>(field<void*>(player, 0x1190), 0x118);
    if (!cover.valid)
        return Unk_SVFloat(1000.0f);
    auto* control = sub_07dcc00(actor);
    const auto* anim = sub_09f99e0(control, field<U32>(field<void*>(data, 0x20), 8));
    Locator root, sample;
    if (!anim || !sub_09dc5f0(slot<U32>(actor, 0x2c0, 0), anim, 0xeb87513f, &root, false, false, 0, 0.0f) ||
        !sub_09dc5f0(slot<U32>(actor, 0x2c0, 0), anim, channel, &sample, false, false, 0, 0.0f))
        return Unk_SVFloat(1000.0f);
    const auto local = UnkQ_InvRotate(root.m_rot.m, _mm_sub_ps(sample.m_pos.m, root.m_pos.m));
    const auto pos = _mm_add_ps(UnkQ_Rotate(cover.locator.m_rot.m, local), cover.locator.m_pos.m);
    const auto delta = _mm_sub_ps(pos, target->m_boundFrame.GetLocatorWs().m_pos.m);
    const auto square = _mm_mul_ps(delta, delta);
    const auto xz = _mm_add_ps(UnkV_Splat0(square), UnkV_Splat2(square));
    return Unk_SVFloat(_mm_cvtss_f32(UnkV_SafeSqrt(xz)));
}

// @func 0x005ce620
Process* sub_05ce620(Character* actor)
{
    auto* action = slot<Process*>(actor, 0x7f8);
    if (!action)
        return nullptr;
    auto* a = sub_05d51c0(action);
    auto* b = sub_05d51e0(action);
    const auto& handle = field<Unk_ProcessHandle>(action, 0x248);
    auto* other = Unk_ProcessFromHandle(handle);
    if (a && a != actor)
        return a;
    if (b && b != actor)
        return b;
    return other != actor ? other : nullptr;
}

// @func 0x005cea80
bool sub_05cea80(Character* a, Character* b)
{
    Character* actors[] = {a, b};
    for (auto* actor : actors) {
        auto* action = actor ? slot<Process*>(actor, 0x7f8) : nullptr;
        if (!action)
            continue;
        if (sub_05d4110(action)[0x18] & 0x40)
            return true;
        auto* target = sub_05d51e0(action);
        auto* health = target ? field<void*>(target, 0x3e8) : nullptr;
        if (health && slot<bool>(health, 0x28))
            return true;
    }
    return false;
}

// @func 0x005ceb50
bool sub_05ceb50(Character* a, Character* b)
{
    Character* actors[] = {a, b};
    for (auto* actor : actors) {
        auto* action = actor ? slot<Process*>(actor, 0x7f8) : nullptr;
        if (action && (sub_05d4110(action)[0x1a] & 0x10))
            return true;
    }
    return false;
}

// $script::net-enemy-player-nearby?
// @func 0x005ced30
Unk_ScriptValue sub_05ced30(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    auto* actor = static_cast<Character*>(args.sub_0812940(g_1520710, g_1520714));
    const float radius = args.NextFloat(0.0f, g_1520714);
    if (!actor)
        return Unk_SV(0);
    const auto pos = actor->m_boundFrame.GetLocatorWs().m_pos.m;
    const auto radiusSq = _mm_set1_ps(radius * radius);
    for (U32 i = 0; i < 8; ++i) {
        auto* tracker = sub_03ec900(g_15d5d40, i);
        if (!tracker)
            continue;
        const auto& handle = field<Unk_ProcessHandle>(tracker, 8);
        auto* other = Unk_ProcessFromHandle(handle.m_pRec, handle.m_id);
        if (!other || !g_1645f10.sub_07ce550(field<U8>(actor, 0x178), field<U8>(other, 0x178)))
            continue;
        const auto delta = _mm_sub_ps(field<BoundFrame>(other, 0xd0).GetLocatorWs().m_pos.m, pos);
        if (!_mm_movemask_ps(_mm_sub_ps(radiusSq, UnkV_Dot3(delta, delta))))
            return Unk_SV(1);
    }
    return Unk_SV(0);
}

// $script::is-player-being-attacked?
// @func 0x005cfca0
Unk_ScriptValue sub_05cfca0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    Character* player = sub_0042de0(&args, g_1520710, g_1520714);
    if (!player)
        return Unk_SV(0);
    Unk_NpcManagerAccess access;
    const U32 count = access.m_pMgr->m_numNpc;
    for (U32 i = 0; i < count; ++i) {
        auto* npc = sub_00c9250(access.m_pMgr, i);
        if (!npc || !g_1645f10.sub_07ce550(field<U8>(npc, 0x178), field<U8>(player, 0x178)))
            continue;
        auto* action = slot<Process*>(npc, 0x7f8);
        if (action) {
            const auto& handle = field<Unk_ProcessHandle>(action, 0x248);
            if (Unk_ProcessFromHandle(handle) == player || sub_05d51e0(action) == player)
                return Unk_SV(1);
        } else if (sub_05ae050(npc)) {
            // This path exits even if the comparison is false (0x5cfee6).
            return Unk_SV(slot<Process*>(npc, 0xb90) == player);
        }
    }
    return Unk_SV(0);
}

// $script::knockback-enemies
// @func 0x005d0270
Unk_ScriptValue sub_05d0270(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 5);
    auto* actor = static_cast<Character*>(args.sub_0812940(g_1520710, g_1520714));
    void* data = args.sub_0811b90(g_1520710, g_1520714);
    const float a = args.NextFloat(0.0f, g_1520714);
    const float b = args.NextFloat(0.0f, g_1520714);
    const float c = args.NextFloat(0.0f, g_1520714);
    if (actor && data)
        sub_0514c30(actor, data, a, b, c);
    return Unk_SV(0);
}

// $script::is-frenzy-timer-blocked?
// @func 0x005d0340
Unk_ScriptValue sub_05d0340(int, Unk_ScriptValue*, const void*)
{
    const I32* stamp = &field<I32>(g_15f8988, 0x60);
    return Unk_SV(float(*stamp) / 300.0f > 0.0f && !sub_0a750e0(stamp));
}

// $script::is-in-force-search?
// @func 0x005d0380
Unk_ScriptValue sub_05d0380(int, Unk_ScriptValue*, const void*)
{
    return Unk_SV(g_15761d0[0x1ac]);
}

// $script::player-crouched-under-object?
// @func 0x005d0420
Unk_ScriptValue sub_05d0420(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    Character* player = sub_0042de0(&args, g_1520710, g_1520714);
    if (!player)
        return Unk_SV(0);
    switch (sub_0a7f240(player)) {
    case 0xb67442a2:
    case 0xf60bc7de:
    case 0x3494d726:
    case 0x12d842c0:
        return Unk_SV(!(field<float>(player, 0x28b4) > field<float>(player, 0x28bc)));
    }
    return Unk_SV(0);
}

// $script::can-player-play-full-body-reaction?
// @func 0x005d04d0
Unk_ScriptValue sub_05d04d0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    auto* object = args.sub_0812890(g_1520710, g_1520714);
    auto* player = sub_046ef40(object);
    return Unk_SV(player && slot<bool>(player, 0x960));
}

// $script::player-holding-npc?
// @func 0x005d0550
Unk_ScriptValue sub_05d0550(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    Character* npc = sub_00431f0(&args, g_1520710, g_1520714, true);
    auto* player = GetPlayer(0);
    return Unk_SV(npc && player && slot<Character*>(field<void*>(player, 0x1178), 0x78) == npc);
}

// $script::character-on-slope?
// @func 0x005d05e0
Unk_ScriptValue sub_05d05e0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    auto* actor = static_cast<Character*>(args.sub_0812940(g_1520710, g_1520714));
    bool steep = false;   // one boxed bool for both paths [V 0x5d0657]
    if (actor) {
        const auto normal = slot<Unk_Vec4>(actor, 0x890);
        steep = _mm_cvtss_f32(UnkV_Splat1(normal.m)) < 0.94f;
    }
    return Unk_SV(steep);
}

// $script::is-local-player?
// @func 0x005d0790
Unk_ScriptValue sub_05d0790(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    auto* actor = static_cast<Character*>(args.sub_0812940(g_1520710, g_1520714));
    return Unk_SV(sub_049c990(actor) != nullptr);
}

// TU 584 additions
#include "unk/player-melee-action.h"
#include "unk/game-weapon.h"
#include "unk/corelib-memory.h"

void sub_06c9de0(MeleeWeapon*, U32);
void sub_00c08a0(Character*);
void sub_00c01b0(Process*);
void sub_00bd0e0(Character*, bool);
bool sub_00a3c90(Character*);
float sub_0c6f700();
void sub_05e38e0(void*);
void sub_05ee280(U32);
void sub_05e18d0(void*);
struct Unk_05b2d60;
void sub_05aed20(Unk_05b2d60*, Process*);
void setHistory584(void*, U32, U32, void*, bool) __asm__("_ZN16Unk_MeleeHistory3SetEjjPvb");
void sub_041bf50(Unk_NetPlayerTracker*, Unk_NetPlayerTracker*);
void sub_041c090(Unk_NetPlayerTracker*, Unk_NetPlayerTracker*);
Process* sub_067ac20(U32, void*, const Locator&, const Unk_Vec4&, U32, U32, U32);

namespace {
Process* character584(ScriptArgIterator& args, int required = g_1520710)
{
    return (Process*)args.sub_0812940(required, g_1520714);
}
bool npc584(void* ch)
{
    return ch && Unk_TypeRecordIsA(field<void*>(ch, 0x38), g_156feb0);
}
bool recent584(void* ch)
{
    // [V] 0xb1630 and 0xb1650 read the same NPC history object.
    auto data = field<void*>(ch, 0xf40);
    auto now = field<U32>(field<void*>(ch, 0xb0), 0x10);
    auto age = I32(now - field<U32>(data, 0xe4));
    return age < I32(field<float>(g_15f5110, 0x78)*300) &&
           g_1645f10.sub_07ce520(field<U8>(data, 0xe0), sub_0062b50(0));
}
}

// @func 0x005ca0d0
bool sub_05ca0d0(Process* ch)
{
    return npc584(ch) && recent584(ch);
}

// $script::shot-for-steel-fist?
// @func 0x005ca170
Unk_ScriptValue sub_05ca170(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    auto npc = sub_00431f0(&args, g_1520710, g_1520714, true);
    return Unk_SV(npc && recent584(npc));
}


// $script::invalidate-melee-command-queue
// @func 0x005ca420
Unk_ScriptValue sub_05ca420(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    if (auto p = sub_0042de0(&args, g_1520710, g_1520714))
        slot<void>(field<void*>(p, 0x1170), 0x158);
    return Unk_SV(0);
}

// @func 0x005ca630
Process* sub_05ca630(Process* ch)
{
    auto item = slot<Process*>(ch, 0x720);
    if (!item) return nullptr;
    if (auto player = sub_049c990(ch))
        if (slot<bool>(field<void*>(player, 0x1088), 0x288)) return nullptr;
    auto& owner = field<Unk_ProcessHandle>(item, 0x3e0);
    if (Unk_ProcessFromHandle(owner.m_pRec, owner.m_id) != ch) return nullptr;
    auto points = (Unk_AttachSystem*)sub_07e3df0((NdGameObject*)ch);
    if (!points) return nullptr;
    auto spec = GetPointSpec(points, Unk_AttachIndex(field<U8>(item, 0x544)));
    auto id = field<U32>((void*)spec, 0x20);
    return id == 0xe446a2ce || id == 0x61a48e01 ? item : nullptr;
}

// $script::get-weapon-anim-type
// @func 0x005ca750
Unk_ScriptValue sub_05ca750(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    auto ch = character584(args);
    auto item = ch ? sub_05ca630(ch) : nullptr;
    return Unk_SV(item ? I32(sub_06c11b0(item)) : 0);
}


// $script::get-weapon-id
// @func 0x005ca7d0
Unk_ScriptValue sub_05ca7d0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    auto ch = character584(args);
    auto item = ch ? sub_05ca630(ch) : nullptr;
    return Unk_SV(item ? sub_06c0f30(item) : 0);
}

// @func 0x005ca850
bool sub_05ca850(Process* p)
{
    auto item = p ? sub_05ca630(p) : nullptr;
    return item && field<U16>(item, 0x710);
}

// $script::weapon-has-crafting-mods?
// @func 0x005ca880
Unk_ScriptValue sub_05ca880(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    return Unk_SV(sub_05ca850(character584(args, g_1647b94)));
}

static MeleeWeapon* item584(Process* p)
{
    return p ? sub_06c93a0(slot<Process*>(p, 0x720)) : nullptr;
}

// $script::weapon-remove-crafting-mods
// @func 0x005ca900
Unk_ScriptValue sub_05ca900(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    if (auto item = item584(character584(args))) slot<void>(item, 0x730, 0, 0);
    return Unk_SV(0);
}


// $script::get-melee-weapon-initial-health
// @func 0x005ca990
Unk_ScriptValue sub_05ca990(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    auto item = item584(character584(args));
    return Unk_SV(item ? sub_06c97c0(item) : 0);
}

// $script::get-melee-weapon-health
// @func 0x005caa20
Unk_ScriptValue sub_05caa20(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    auto item = item584(character584(args));
    return Unk_SV(item ? slot<U32>(item, 0x740) : 0);
}

// $script::get-melee-weapon-initial-upgrade-health
// @func 0x005caab0
Unk_ScriptValue sub_05caab0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    auto item = item584(character584(args));
    return Unk_SV(item ? U32(sub_06c97d0(item)) : 0);
}

// $script::get-melee-weapon-upgrade-health
// @func 0x005cab40
Unk_ScriptValue sub_05cab40(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    auto item = item584(character584(args));
    return Unk_SV(item ? slot<U32>(item, 0x748) : 0);
}


// $script::decrement-melee-weapon-health
// @func 0x005cabd0
Unk_ScriptValue sub_05cabd0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    auto ch = character584(args);
    auto delta = args.sub_0811a10(0, g_1520714);
    if (auto item = item584(ch)) sub_06c9de0(item, delta);
    return Unk_SV(0);
}


// $script::holding-pistol?
// @func 0x005cac70
Unk_ScriptValue sub_05cac70(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    auto item = slot<Process*>(character584(args), 0x720);
    auto type = item ? sub_06c11b0(item) : 0;
    return Unk_SV(type == 1 || type == 4);
}


// $script::holding-longgun?
// @func 0x005cad00
Unk_ScriptValue sub_05cad00(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    auto item = sub_05ca630(character584(args));
    U64 result=0;   // Q14: the result is defaulted before the test, as the original zeroes it first
    if (item) result=sub_06c1220(item) == 1;
    return Unk_SV(result);
}


// $script::holding-no-weapon?
// @func 0x005cad80
Unk_ScriptValue sub_05cad80(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    return Unk_SV(!sub_05ca630(character584(args)));
}


// $script::get-npc-melee-chance
// @func 0x005cafa0
Unk_ScriptValue sub_05cafa0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 4);
    float value = args.sub_08119f0(0, g_1520714);
    float lo = args.sub_08119f0(0, g_1520714);
    float hi = args.sub_08119f0(0, g_1520714);
    float scale = args.NextFloat(0, g_1520714);
    if (!(value >= lo)) return Unk_SV(0);
    // [V] Both divisions by the span are present at 0x5cb043 and 0x5cb04b.
    float span = hi - lo;
    float base = scale * __builtin_fminf(1, __builtin_fmaxf(0, (value / span - lo) / span));
    return Unk_SVFloat(base + sub_0c6f700() * (1 - base));
}


// $script::player-take-npc-weapon
// @func 0x005cb130
Unk_ScriptValue sub_05cb130(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    auto p = sub_0042de0(&args, g_1520710, g_1520714);
    auto npc = sub_00431f0(&args, g_1520710, g_1520714, true);
    if (!p || !npc) return Unk_SV(0);
    auto item = slot<Process*>(npc, 0x718);
    if (!item) return Unk_SV(0);
    U32 info[10] = {};
    info[0] = sub_06c0f30(item);
    auto spawn = field<void*>(npc, 0xec8);
    RECON_ASSERT(spawn, "m_pSpawnInfo", ".\\game/ai/agent/npc.h", "GetSpawnInfo", 768);
    info[1] = field<I16>(spawn, 0x86);
    info[5] = field<U16>(item, 0x710);
    info[6] = info[7] = ~0u;
    auto loc = field<BoundFrame>(item, 0xd0).GetLocatorWs();
    slot<void>(field<void*>(p, 0x1088), 0x210, info, 1, 0, 0, 0, 0, &loc);
    sub_00c08a0(npc);
    return Unk_SV(0);
}

static ProcessWeaponBase* selected584(Process* player)
{
    auto inventory = field<void*>(player, 0x1088);
    // The 0x108 slot is loaded before the 0x90 call that supplies its argument [V 0x5cb329].
    return field<ProcessWeaponBase*(*)(void*,I32)>(field<void*>(inventory, 0), 0x108)(inventory, slot<I32>(inventory, 0x90));
}

// $script::get-player-weapon-locator
// @func 0x005cb2c0
Unk_ScriptValue sub_05cb2c0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    auto p = sub_049c950(character584(args));
    auto item = p ? selected584(p) : nullptr;
    auto anim = item ? sub_07dcc00(item) : nullptr;
    auto joints = anim ? sub_09f88d0(anim) : nullptr;
    if (!joints || !field<U16>(field<void*>(joints, 0), 0xc)) return Unk_SV(0);
    auto loc = sub_09f6a80(joints, 0);
    Unk_AllocContext context = {11};
    return Unk_SVPtr(new (sub_0c81270(0x60, &context, 16)) BoundFrame(*loc, Unk_Binding()));
}


// $script::break-weapon
// @func 0x005cb3d0
Unk_ScriptValue sub_05cb3d0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 3);
    auto ch = character584(args);
    Unk_Vec4 zero(_mm_setzero_ps());
    auto dir = (const Unk_Vec4*)args.sub_0812430(&zero, g_1520714);
    float speed = args.NextFloat(0, g_1520714);
    auto player = sub_049c950(ch);
    auto npc = player ? nullptr : sub_0095ba0(ch);
    if (!player && !npc) return Unk_SV(0);
    auto item = player ? selected584(player) : slot<ProcessWeaponBase*>(npc, 0x718);
    if (!item) {
        if (player) args.sub_08118f0("break-weapon: player has no weapon in his hands");
        else args.sub_08118f0("break-weapon: npc %s has no weapon in his hands", "");
        return Unk_SV(0);
    }
    item->sub_06c3bf0();
    if (player) slot<void>(field<void*>(player, 0x1088), 0x238, item);
    else sub_00c01b0(ch);
    if (item->sub_06c3b60())
        item->sub_06c3d50(field<BoundFrame>(ch, 0xd0).GetLocatorWs(), false, *dir, speed);
    return Unk_SV(0);
}

// $script::set-weapon-broken
// @func 0x005cb610
Unk_ScriptValue sub_05cb610(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    auto ch = character584(args);
    auto player = sub_049c950(ch);
    auto npc = player ? nullptr : sub_0095ba0(ch);
    if (!player && !npc) return Unk_SV(0);
    auto item = player ? selected584(player) : slot<ProcessWeaponBase*>(npc, 0x718);
    if (!item) {
        if (player) args.sub_08118f0("set-weapon-broken: player has no weapon in his hands");
        else args.sub_08118f0("set-weapon-broken: npc %s has no weapon in his hands", "");
        return Unk_SV(0);
    }
    item->sub_06c3bf0();
    return Unk_SV(0);
}


// $script::shiv-will-break?
// @func 0x005cb5a0
Unk_ScriptValue sub_05cb5a0(int argc, Unk_ScriptValue* argv, const void* self)
{
    auto p = GetPlayer(0);
    if (!p) return Unk_SV(0);
    // +0x11c0 is read again for the second call [V 0x5cb5ce].
    auto count = slot<I32>(field<void*>(p, 0x11c0), 0xa8, 0x2ce414c0);
    auto unit = slot<I32>(field<void*>(p, 0x11c0), 0xc0, 0x2ce414c0);
    return Unk_SV((count - 1) % unit == 0);
}


// $script::kill-weapon
// @func 0x005cb700
Unk_ScriptValue sub_05cb700(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    auto ch = character584(args);
    if (auto p = sub_049c950(ch)) {
        // The inventory's slots +0x108 and +0x220 are both read before the calls [V 0x5cb766].
        auto inventory = field<void*>(p, 0x1088);
        auto getItem = field<ProcessWeaponBase* (*)(void*, I32)>(*(void**)inventory, 0x108);
        auto kill = field<void (*)(void*, ProcessWeaponBase*, int)>(*(void**)inventory, 0x220);
        kill(inventory, getItem(inventory, slot<I32>(inventory, 0x90)), 0);
    }
    else if (auto npc = sub_0095ba0(ch)) sub_00c08a0(npc);
    return Unk_SV(0);
}


// $script::start-slomo-weapon-shimmer
// @func 0x005cb7c0
Unk_ScriptValue sub_05cb7c0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    sub_0042de0(&args, g_1520710, g_1520714);
    return Unk_SV(0);
}

// $script::stop-weapon-shimmer
// @func 0x005cb820
Unk_ScriptValue sub_05cb820(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    sub_0042de0(&args, g_1520710, g_1520714);
    return Unk_SV(0);
}


// $script::spawn-attached-grenade
// @func 0x005cb890
Unk_ScriptValue sub_05cb890(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    auto ch = (Process*)args.sub_0812890(g_1520710, g_1520714);
    if (!ch) return Unk_SV(0);
    float duration = args.NextFloat(0, g_1520714);
    auto loc = field<BoundFrame>(ch, 0xd0).GetLocatorWs();
    auto entity = sub_067ac20(0xc1b35827, nullptr, loc, Unk_Vec4(_mm_setzero_ps()), 0xe56b3ba7, 0, 0);
    if (entity) {
        Unk_BoxedValue reply, events[4] = {};
        Unk_ProcessHandle owner = {};
        owner.m_pRec = ch->m_pHandle;
        owner.m_id = ch->field_8c;
        sub_0becb20(Unk_AsBoxed(events), owner);
        events[1].m_type = 2;
        events[1].m_value = I32(duration*300);
        sub_0a71ca0(&reply, nullptr, 0, 0x2a858e04, entity->m_pHandle, entity->field_8c,
                    events, events+1, events+2, events+3);
    }
    return Unk_SV(0);
}


// $script::configured-to-throw-grenades?
// @func 0x005cba30
Unk_ScriptValue sub_05cba30(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    auto npc = sub_00431f0(&args, g_1520710, g_1520714, true);
    return Unk_SV(npc && sub_00a3c90(npc));
}


// $script::npc-auto-fire
// @func 0x005cbab0
Unk_ScriptValue sub_05cbab0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    auto npc = sub_00431f0(&args, g_1520710, g_1520714, true);
    float value = args.NextFloat(FLT_MAX, g_1520714);
    auto item = npc ? slot<void*>(npc, 0x720) : nullptr;
    if (item && sub_06c1730(item))
        if (auto state = field<void*>(npc, 0xf60)) slot<void>(state, 0x58, 0, value);
    return Unk_SV(0);
}


// $script::start-melee-action
// @func 0x005cbd10
Unk_ScriptValue sub_05cbd10(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 7);
    auto ref = (BoundFrame*)args.sub_0811b90(g_1520710, g_1520714);
    auto a = character584(args, g_1647b94);
    auto b = character584(args, g_1647b94);
    auto key = args.NextStringId(g_1520710, g_1520714);
    bool flag = args.sub_08119d0(false, g_1520714);
    auto c = character584(args, g_1647b94);
    auto other = args.sub_0812890(g_1647b94, g_1520714);
    auto rec = (U32*)LookupPointerOrDefault(key, nullptr);
    if (!ref || (!a && !b) || !rec) return Unk_SV(0);
    if ((b && field<void*>(rec, 0x28)) || (a && field<void*>(rec, 0x20))) {
        Unk_Action598 action;
        sub_05e38e0(&action);
        field<BoundFrame>(&action, 0x60) = *ref;
        field<BoundFrame>(&action, 0) = field<BoundFrame>(&action, 0x60);
        action.record = rec;
        field<Process*>(&action, 0xc8) = a;
        action.target = b;
        field<Process*>(&action, 0xd8) = c;
        field<bool>(&action, 0x124) = flag;
        field<void*>(&action, 0xf8) = other;
        sub_05dfc70(&action);
    } else {
        auto first = a ? slot<const char*>(a, 0x30) : "none";
        auto second = b ? slot<const char*>(b, 0x30) : "none";
        args.sub_08118f0("start-melee-action: melee move '%s' has no roles for '%s' and '%s'\n", "", first, second);
    }
    return Unk_SV(0);
}


// $script::set-melee-dir-spawner
// @func 0x005cbf10
Unk_ScriptValue sub_05cbf10(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    // Q14: each value sits in its own 8-aligned slot: one-member objects, not scalars.
    struct { U32 m_value; } id = {args.NextStringId(g_1520710, g_1520714)};
    struct { I32 m_value; } duration = {0};
    sub_0bca830(0xd279ffaa, &field<U32>(g_15f8988, 0x48), &id.m_value, 100, &duration.m_value, 1);
    return Unk_SV(0);
}

// $script::set-melee-end-dir-spawner
// @func 0x005cbfa0
Unk_ScriptValue sub_05cbfa0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    // Q14: each value sits in its own 8-aligned slot: one-member objects, not scalars.
    struct { U32 m_value; } id = {args.NextStringId(g_1520710, g_1520714)};
    struct { I32 m_value; } duration = {0};
    sub_0bca830(0x46d44279, &field<U32>(g_15f8988, 0x4c), &id.m_value, 100, &duration.m_value, 1);
    return Unk_SV(0);
}

// $script::set-melee-override-ap-spawner
// @func 0x005cc030
Unk_ScriptValue sub_05cc030(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    // Q14: each value sits in its own 8-aligned slot: one-member objects, not scalars.
    struct { U32 m_value; } id = {args.NextStringId(g_1520710, g_1520714)};
    struct { I32 m_value; } duration = {0};
    sub_0bca830(0x4f696bc4, &field<U32>(g_15f8988, 0x50), &id.m_value, 100, &duration.m_value, 1);
    return Unk_SV(0);
}

// $script::set-melee-override-end-ap-spawner
// @func 0x005cc0c0
Unk_ScriptValue sub_05cc0c0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    // Q14: each value sits in its own 8-aligned slot: one-member objects, not scalars.
    struct { U32 m_value; } id = {args.NextStringId(g_1520710, g_1520714)};
    struct { I32 m_value; } duration = {0};
    sub_0bca830(0xc51547b3, &field<U32>(g_15f8988, 0x54), &id.m_value, 100, &duration.m_value, 1);
    return Unk_SV(0);
}


// $script::get-melee-mirror-from-character
// @func 0x005cc3b0
Unk_ScriptValue sub_05cc3b0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    auto ch = character584(args);
    bool result = false;   // one return of a bool [V 0x5cc422]
    if (ch) {
        auto state = sub_09fbd50(sub_09fad80(sub_07dcc00((NdGameObject*)ch)));
        result = field<U8>(state, 0x12c) & 1;
    }
    return Unk_SV(result);
}


// $script::increment-melee-move-frequency-count
// @func 0x005cc8b0
Unk_ScriptValue sub_05cc8b0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    sub_05ee280(args.NextStringId(g_1520710, g_1520714));
    return Unk_SV(0);
}


// $script::set-phys-sound-cooldown-for-weapons
// @func 0x005cca80
Unk_ScriptValue sub_05cca80(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    auto ch = character584(args, g_1647b94);
    float cooldown = args.NextFloat(1, g_1520714);
    if (ch) sub_05cc910(slot<Character*>(ch, 0x718), cooldown);
    return Unk_SV(0);
}

static void abort584(void* ch)
{
    if (npc584(ch)) slot<void>(history(ch), 0x18);
    else if (ch && field<U32>(ch, 0x30) == 0xa5a63e9b)
        slot<void>(field<void*>(ch, 0x1170), 0xe0);
}

// $script::abort-melee-action
// @func 0x005ccb20
Unk_ScriptValue sub_05ccb20(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    abort584(character584(args));
    return Unk_SV(0);
}


// $script::npc-drop-weapons
// @func 0x005ccbe0
Unk_ScriptValue sub_05ccbe0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    auto npc = sub_00431f0(&args, g_1647b94, g_1520714, true);
    bool flag = args.sub_08119d0(false, g_1520714);
    if (npc) sub_00bd0e0(npc, flag);
    return Unk_SV(0);
}


// $script::npc-abort-melee-action
// @func 0x005ccd00
Unk_ScriptValue sub_05ccd00(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    auto npc = sub_00431f0(&args, g_1647b94, g_1520714, true);
    if (npc && slot<void*>(npc, 0x718)) abort584(npc);
    return Unk_SV(0);
}


// $script::get-melee-history
// @func 0x005ccee0
Unk_ScriptValue sub_05ccee0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    auto ch = character584(args);
    auto id = args.NextStringId(g_1520710, g_1520714);
    if (ch) {
        if (auto data = slot<void*>(ch, 0x818)) {
            for (U32 i = 0; i < field<U32>(data, 0x100); ++i)
                if (field<U32>(data, i*4) == id)
                    return Unk_SV(field<I32>(data, 0x80 + i*4));
        } else args.sub_08118f0("\t\t\"get-melee-history\" - %s doesn't have a melee history\n", slot<const char*>(ch, 0x30));
    }
    return Unk_SV(0);
}


// $script::set-melee-history
// @func 0x005ccfd0
Unk_ScriptValue sub_05ccfd0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 3);
    auto ch = character584(args);
    auto id = args.NextStringId(g_1520710, g_1520714);
    auto value = args.sub_08119f0(0, g_1520714);
    if (ch) {
        if (auto data = slot<void*>(ch, 0x818)) setHistory584(data, id, value, ch, true);
        else args.sub_08118f0("\t\t\"set-melee-history\" - %s doesn't have a melee history\n", slot<const char*>(ch, 0x30));
    }
    return Unk_SV(0);
}


// $script::npc-request-melee-help
// @func 0x005cd0b0
Unk_ScriptValue sub_05cd0b0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    auto a = character584(args, g_1647b94);
    auto b = character584(args, g_1647b94);
    auto player = [](Process* p) { return p && field<U32>(p, 0x30) == 0xa5a63e9b; };
    auto p = player(a) ? a : player(b) ? b : nullptr;
    auto npc = npc584(a) ? a : npc584(b) ? b : nullptr;
    if (!p) p = (Process*)GetPlayer(0);
    if (npc && p) {
        auto data = slot<Unk_05b2d60*>(field<void*>(p, 0x1170), 0x260);
        sub_05aed20(data, slot<Process*>(p, 0x7f8));
    }
    return Unk_SV(0);
}


// $script::do-melee-event
// @func 0x005cd200
Unk_ScriptValue sub_05cd200(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    if (auto event = args.sub_0811b70(nullptr, g_1520714)) sub_05e18d0((void*)event);
    return Unk_SV(0);
}


// $script::get-current-melee-action-name
// @func 0x005cd380
Unk_ScriptValue sub_05cd380(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    auto ch = character584(args, g_1647b94);
    auto action = ch ? slot<void*>(ch, 0x7f8) : nullptr;
    return Unk_SV(action ? field<U32>(action, 0x228) : 0);
}


// $script::set-melee-behavior-type
// @func 0x005cd410
Unk_ScriptValue sub_05cd410(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    auto ch = character584(args, g_1647b94);
    auto type = args.sub_08119f0(0, g_1520714);
    if (auto npc = sub_0095ba0(ch)) slot<void>(history(npc), 0x58, type);
    return Unk_SV(0);
}


// $script::get-melee-status
// @func 0x005cd4c0
Unk_ScriptValue sub_05cd4c0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    auto ch = character584(args);
    Unk_AllocContext context = {11};   // built on the stack [V 0x5cd515]
    auto status = (Unk_MeleeStatus*)sub_0c81190(16, &context);
    sub_05ed1d0(ch, status);
    return Unk_SVPtr(status);
}


// $script::in-melee-forced?
// @func 0x005ce560
Unk_ScriptValue sub_05ce560(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 0);
    return Unk_SV(g_15f8988[0x42]);
}


// $script::force-in-melee
// @func 0x005ce5b0
Unk_ScriptValue sub_05ce5b0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 0);
    U8 active = 1;
    I32 duration = 30;
    sub_0bca420(0x4fb88618, g_15f8988 + 0x42, &active, 100, &duration, 1);
    return Unk_SV(0);
}


// $script::net-offer-melee-assist
// @func 0x005ce720
Unk_ScriptValue sub_05ce720(int argc, Unk_ScriptValue* argv, const void* self)
{
    if (!g_15dee08[0x32]) return Unk_SV(0);
    ScriptArgIterator args(argc, argv, self, 2);
    auto ch = character584(args);
    auto npc = character584(args);
    if (ch && npc) {
        if (auto p = sub_05ce620((Character*)npc)) {
            auto a = sub_03f4800(g_15d5d40, ch);
            auto b = sub_03f4800(g_15d5d40, p);
            if (a && b) sub_041bf50(b, a);
        }
    }
    return Unk_SV(0);
}

// $script::net-cancel-melee-assist
// @func 0x005ce800
Unk_ScriptValue sub_05ce800(int argc, Unk_ScriptValue* argv, const void* self)
{
    if (!g_15dee08[0x32]) return Unk_SV(0);
    ScriptArgIterator args(argc, argv, self, 2);
    auto ch = character584(args);
    auto npc = character584(args);
    if (ch && npc) {
        if (auto p = sub_05ce620((Character*)npc)) {
            auto a = sub_03f4800(g_15d5d40, ch);
            auto b = sub_03f4800(g_15d5d40, p);
            if (a && b) sub_041c090(b, a);
        }
    }
    return Unk_SV(0);
}


// $script::net-melee-start-block
// @func 0x005ce8e0
Unk_ScriptValue sub_05ce8e0(int argc, Unk_ScriptValue* argv, const void* self)
{
    if (!g_15dee08[0x32]) return Unk_SV(0);
    ScriptArgIterator args(argc, argv, self, 1);
    auto ch = character584(args);
    auto tracker = ch ? sub_03f4800(g_15d5d40, ch) : nullptr;
    auto action = tracker ? slot<Process*>(ch, 0x7f8) : nullptr;
    auto rec = action ? sub_05d4110(action) : nullptr;
    auto clip = rec ? field<void*>((void*)rec, 0x20) : nullptr;
    if (clip) {
        auto anim = sub_07dcc00((NdGameObject*)ch);
        if (auto entry = sub_09f99e0(anim, field<U32>(clip, 8))) {
            I32 end = field<I32>(g_15c2aa0, 0x10) + I32(sub_09dc500(entry) * 300);
            sub_041c2f0(tracker, &end);
        }
    }
    return Unk_SV(0);
}


// $script::net-melee-stop-block
// @func 0x005ce9f0
Unk_ScriptValue sub_05ce9f0(int argc, Unk_ScriptValue* argv, const void* self)
{
    if (!g_15dee08[0x32]) return Unk_SV(0);
    ScriptArgIterator args(argc, argv, self, 1);
    auto ch = character584(args);
    if (auto tracker = ch ? sub_03f4800(g_15d5d40, ch) : nullptr) {
        // Q14: the value sits in its own 8-aligned slot: a one-member object, not a scalar.
        struct { I32 m_value; } end = {0};
        sub_041c2f0(tracker, &end.m_value);
    }
    return Unk_SV(0);
}


// $script::melee-finisher?
// @func 0x005cebc0
Unk_ScriptValue sub_05cebc0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    auto a = character584(args);
    auto b = character584(args, g_1647b94);
    return Unk_SV(sub_05cea80((Character*)a, (Character*)b));
}


// $script::melee-breaker?
// @func 0x005cec50
Unk_ScriptValue sub_05cec50(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    auto a = character584(args);
    auto b = character584(args, g_1647b94);
    auto breaker = [](Process* ch) {
        auto action = ch ? slot<Process*>(ch, 0x7f8) : nullptr;
        if (action && (sub_05d4110(action)[0x1a] & 0x10)) return true;
        return false;
    };
    bool result = breaker(a);
    if (!result && b) result = breaker(b);
    return Unk_SV(result);
}


#include "unk/feature.h"
#include "unk/gamelib-player.h"
#include "unk/facts.h"
#include "unk/sfx-process.h"
bool sub_05e4bf0(BoundFrame*, BoundFrame*, void**, void*, const U8*, Unk_MeleeProbeResult*, Process*,
                 Process*, Process*, Process*, Unk_Vec4*, bool, void*, void*);
bool sub_05f5ec0(const Locator&, U32, float);
extern Unk_ProcessHandle g_15f8978;
extern U8 g_1565d90[];
void sub_0c84a70(const char*, ...);
I32 give584(void*, Process*, U32) __asm__("_ZN15Unk_PropControl8GivePropEP7Processj");
I32 g_15f7da8, g_15f7dac, g_15f7db0, g_15f7db4;


// $script::characters-in-melee?
// @func 0x005c8ed0
Unk_ScriptValue sub_05c8ed0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    auto a = character584(args);
    auto b = character584(args, g_1647b94);
    auto paired = [](Process* ch, Process* other) {
        auto action = slot<Process*>(ch, 0x7f8);
        if (!action) return false;
        if (sub_05d4840(action, (Character*)other)) return true;
        auto& h = field<Unk_ProcessHandle>(action, 0x248);
        return Unk_ProcessFromHandle(h) == other;
    };
    return Unk_SV(a && b && (paired(a,b) || paired(b,a)));
}


// $script::improv-pick-up-nearby?
// @func 0x005c9210
Unk_ScriptValue sub_05c9210(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 7);
    auto rec = (const U8*)args.sub_0811b90(g_1520710, g_1520714);
    auto probe = (Unk_MeleeProbeResult*)args.sub_0811b90(g_1520710, g_1520714);
    auto a = character584(args);
    auto b = character584(args);
    auto id = args.NextStringId(g_1520710, g_1520714);
    bool mirror = args.sub_08119d0(false, g_1520714);
    auto key = args.NextStringId(g_1520710, g_1520714);
    if (!rec || !probe || !a) return Unk_SV(0);
    auto anim = sub_09f99e0(sub_07dcc00((NdGameObject*)a), id);
    Locator src, dest;
    bool first = sub_09dc5f0(slot<U32>(a, 0x2c0, 0), anim, 0xeb87513f, &src, mirror, false, 0, 0);
    bool second = sub_09dc5f0(slot<U32>(a, 0x2c0, 0), anim, 0xbfd56e6b, &dest, mirror, false, 0, 0);
    if (!first || !second) return Unk_SV(0);
    BoundFrame start, end;
    void* attachment;
    U8 aux[16] = {};
    Unk_Vec4 dir(_mm_setzero_ps());
    sub_05e4bf0(&start, &end, &attachment, aux, rec, probe, a, b, nullptr, nullptr, &dir, mirror, nullptr, nullptr);
    auto base = end.GetLocatorWs();
    auto inverse = UnkQ_Conj(src.m_rot.m);
    auto pos = UnkQ_Rotate(inverse, dest.m_pos.m - src.m_pos.m);
    auto rot = UnkQ_Mul(inverse, dest.m_rot.m);
    Locator loc(base.m_pos.m + UnkQ_Rotate(base.m_rot.m, pos), UnkQ_Mul(base.m_rot.m, rot));
    return Unk_SV(sub_05f5ec0(loc, key, .5f));
}

static const Locator* joint584(Process* ch, U32 id)
{
    auto cache = sub_09f88d0(sub_07dcc00((NdGameObject*)ch));
    return sub_09f6a80(cache, sub_07e00e0(ch, id));
}

// $script::target-near-edge-locator?
// @func 0x005c9680
Unk_ScriptValue sub_05c9680(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 6);
    auto player = sub_0042de0(&args, g_1520710, g_1520714);
    auto target = character584(args);
    auto id = args.NextStringId(g_1520710, g_1520714);
    float height = args.NextFloat(0, g_1520714);
    float radius = args.NextFloat(0, g_1520714);
    float span = args.NextFloat(0, g_1520714);
    if (!player || !target || !id) return Unk_SV(0);
    auto ref = sub_044cfb0((Process*)player)->GetLocatorWs();
    auto entry = sub_09f99e0(sub_07dcc00((NdGameObject*)target), id);
    Locator src;
    if (!entry || !sub_09dc5f0(slot<U32>(target, 0x2c0, 0), entry, 0xeb87513f, &src, false, false, 0, 0))
        return Unk_SV(0);
    auto local = UnkQ_Rotate(UnkQ_Conj(src.m_rot.m), _mm_setzero_ps() - src.m_pos.m);
    auto origin = ref.m_pos.m + UnkQ_Rotate(ref.m_rot.m, local);
    auto& frame = field<BoundFrame>(target, 0xd0);
    if (__builtin_fabsf((origin - frame.GetLocatorWs().m_pos.m)[1]) > height) return Unk_SV(0);
    auto first = joint584(target, 0xc00a46f7)->m_pos.m;
    auto second = joint584(target, 0xf273a70c)->m_pos.m;
    auto motion = frame.sub_0a7c430().m_pos.m;
    auto start = ref.m_pos.m;
    auto end = start + forwardVector(ref.m_rot.m) * _mm_set1_ps(span);
    auto vec = [](__m128 v) { return Unk_Vec3{v[0],v[1],v[2]}; };
    Unk_FeatureSeg segment{vec(start), vec(end)};
    auto near = [&](__m128 point) {
        Unk_FeatureSeg same{vec(point), vec(point)};
        Unk_SegSegResult nearest;
        sub_08dc430(&nearest, &segment, &same);
        auto closest = start * _mm_set1_ps(1-nearest.field_00) + end * _mm_set1_ps(nearest.field_00);
        return horizontalLength(closest-point) <= radius;
    };
    bool left = near(first + motion);
    bool right = near(second + motion);
    return Unk_SV(left || right);
}


// $script::back-attack-check
// @func 0x005cc440
Unk_ScriptValue sub_05cc440(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    auto a = character584(args, g_1647b94);
    auto b = character584(args, g_1647b94);
    if (!a || !b) return Unk_SV(0);
    auto& frame = field<BoundFrame>(b, 0xd0);
    auto delta = frame.GetLocatorWs().m_pos.m - field<BoundFrame>(a, 0xd0).GetLocatorWs().m_pos.m;
    auto dir = flatUnit(delta, _mm_setr_ps(0,0,1,0));
    if ((slot<bool>(b, 0x880) || slot<bool>(a, 0x880)) && field<U32>(a, 0x30) == 0xa5a63e9b) {
        auto axis = sub_07f9960((U8*)a + 0x1e30).m;
        axis = _mm_blend_ps(axis, _mm_setzero_ps(), 2);
        axis = UnkV_NormalizeOr(axis, UnkV_Dot3(axis, axis), dir);
        if (__builtin_fabsf(UnkV_Dot3(dir, axis)[0]) > .5f) return Unk_SV(0);
    }
    auto forward = forwardVector(frame.GetLocatorWs().m_rot.m);
    if (UnkV_Dot3(dir, forward)[0] >= 0) return Unk_SV(1);
    if (npc584(b) && slot<bool>(counters(b), 0x60)) return Unk_SV(0);
    auto down = _mm_setzero_ps() - UnkQ_Rotate(joint584(b, 0xb5afab6e)->m_rot.m, _mm_setr_ps(0,1,0,0));
    if (!(fabsf(down[1]) < .7f)) return Unk_SV(0);
    return Unk_SV(UnkV_Dot3(flatUnit(down,forward), dir)[0] >= .5f);
}


// $script::melee-observer-dialog
// @func 0x005cef30
Unk_ScriptValue sub_05cef30(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    auto id = args.NextStringId(g_1520710, g_1520714);
    auto action = Unk_ProcessFromHandle(g_15f8978.m_pRec, g_15f8978.m_id);
    if (!action) {
        args.sub_08118f0("Calling melee-observer-dialog-event outside of melee!\n");
        return Unk_SV(0);
    }
    auto a = sub_05d51c0(action);
    auto b = sub_05d51e0(action);
    auto c = sub_05d51a0(action);
    auto subject = (Process*)(a ? a : b);
    U8 first = a ? field<U8>(a, 0x178) : 0xff;
    U8 second = b ? field<U8>(b, 0x178) : 0xff;
    FactEntry entries[8] = {};
    FactDictionary facts = {entries, 8, 0};
    auto add = [&](U32 key, U32 type, U32 value) {
        Unk_BoxedValue box = {};
        box.m_type = type;
        box.m_value = value;
        FactEntry entry(key, box);
        sub_0007480(&facts, &entry);
    };
    add(0xa8ae319d, 3, field<U32>(action, 0x228));
    if (a) {
        add(0x1206b35d, 3, field<U32>(a, 0xa8));
        add(0x1206b35d, 3, field<U32>(a, 0xa8));
    }
    if (b) add(0x789da084, 3, field<U32>(b, 0xa8));
    if (c) add(0x4ee0bdde, 3, field<U32>(c, 0xa8));
    Unk_NpcManagerAccess access;
    auto count = field<U32>(access.m_pMgr, 0);
    for (U32 i = 0; i < count; ++i) {
        auto npc = (Character*)sub_00c9250(access.m_pMgr, i);
        if (npc == a || npc == b || npc == c) continue;
        Unk_ProcessHandle handle = {};
        if (subject) {
            handle.m_pRec = subject->m_pHandle;
            handle.m_id = subject->field_8c;
        }
        auto entity = sub_00bab90(npc, handle);
        Unk_AiFrame limit;
        limit.m_value = g_15f7db0;
        if (!entity || !sub_020d0c0(entity, -1, limit)) continue;
        auto faction = field<U8>(npc, 0x178);
        add(0xb16a03e2, 1, g_1645f10.sub_07ce520(faction, first));
        add(0x3b706365, 1, g_1645f10.sub_07ce520(faction, second));
        add(0xf2ed0d31, 1, g_1645f10.sub_07ce520(faction, second));
        sub_0017270(g_1565d90, id, npc, &facts, &g_16207d0, nullptr);
    }
    return Unk_SV(0);
}


// $script::embed-weapon-in-target
// @func 0x005cf710
Unk_ScriptValue sub_05cf710(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 3);
    auto owner = character584(args);
    auto target = character584(args);
    auto id = args.NextStringId(g_1520710, g_1520714);
    if (!owner || !target) {
        args.sub_08118f0("embed-weapon-in-target: Characters not present");
        return Unk_SV(0);
    }
    auto item = slot<ProcessWeaponBase*>(owner, 0x720);
    if (!item) {
        args.sub_08118f0("embed-weapon-in-target: No weapon present.");
        return Unk_SV(0);
    }
    Unk_WeaponSpawnData data;
    data.m_78 = sub_06c0f30(item);
    auto world = field<BoundFrame>(item, 0xd0).GetLocatorWs();
    __builtin_memcpy(&data.m_00, &world, sizeof(Locator));
    __builtin_memcpy(&data.m_90, (U8*)item+0x700, 11);
    data.m_a0 = field<U16>(item, 0x710);
    Locator local(_mm_setzero_ps(), _mm_setr_ps(0,0,0,1));
    Unk_AttachIndex point(g_115ae20.m_value);
    if (sub_0a053b0(sub_07e05f0(target), &point, id)) {
        auto base = GetLocator(sub_07e05f0(target), point);
        auto inverse = UnkQ_Conj(base.m_rot.m);
        local.m_pos.m = UnkQ_Rotate(inverse, world.m_pos.m - base.m_pos.m);
        local.m_rot.m = UnkQ_Mul(inverse, world.m_rot.m);
    }
    __builtin_memcpy(&data.m_65, &point, 1);
    __builtin_memcpy(&data.m_20, &local, sizeof(Locator));
    data.m_40 = uintptr_t(target->m_pHandle);
    data.m_48 = target->field_8c;
    data.m_5c = 0x19d64d2a;
    data.m_89 = 1;
    auto notify = [](Process* p, U32 value) {
        Unk_BoxedValue reply, event[4] = {};
        event[0].m_type = 3;
        event[0].m_value = value;
        sub_0a71ca0(&reply, nullptr, 0, 0x084eae82, p->m_pHandle, p->field_8c, event, event+1, event+2, event+3);
    };
    if (auto spawned = sub_06be8f0(&data)) {
        notify(spawned, 0x706f28f4);
        if (auto npc = sub_0095ba0(target)) give584(field<void*>(npc, 0xf28), spawned, 0);
    } else {
        sub_0c84610(6);
        sub_0c84a70("Failed spawning weapon process\n");
    }
    notify((Process*)item, 0xfa1704d8);
    item->sub_06c3bf0();
    return Unk_SV(0);
}


// $script::get-melee-wall-pat
// @func 0x005cfef0
Unk_ScriptValue sub_05cfef0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    auto ch = character584(args);
    auto action = ch ? slot<void*>(ch, 0x7f8) : nullptr;
    return Unk_SV(action ? field<U8>(action, 0x3b8) : 0);
}


// $script::did-melee-move-hit?
// @func 0x005cff70
Unk_ScriptValue sub_05cff70(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 4);
    auto ch = character584(args);
    auto target = character584(args);
    auto frame = (BoundFrame*)args.sub_0811b90(g_1520710, g_1520714);
    float tolerance = args.NextFloat(0, g_1520714);
    if (!ch || !target || !frame) return Unk_SV(0);
    auto pos = field<BoundFrame>(target, 0xd0).GetLocatorWs().m_pos.m;
    auto end = frame->GetLocatorWs().m_pos.m;
    if (horizontalLength(pos - end) < tolerance) return Unk_SV(1);
    auto start = field<BoundFrame>(ch, 0xd0).GetLocatorWs().m_pos.m;
    auto axis = flatUnit(end-start, _mm_setzero_ps());
    auto offset = pos - start;
    float along = UnkV_Dot3(axis, offset)[0];
    if (!(along > 0) || horizontalLength(start-end) < along) return Unk_SV(0);
    return Unk_SV(tolerance >= fabsf(axis[2]*offset[0] - axis[0]*offset[2]));
}


// $script::set-melee-camera-light
// @func 0x005d0390
Unk_ScriptValue sub_05d0390(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    // Q14: each value sits in its own 8-aligned slot: one-member objects, not scalars.
    struct { U32 m_value; } mode = {U32(args.sub_0811a90(0, g_1520714))};
    struct { I32 m_value; } duration = {300};
    auto& current = field<U32>(g_15f5110, 0x328);
    current = mode.m_value;
    sub_0bca830(0xa4c58c69, &current, &mode.m_value, 100, &duration.m_value, 1);
    return Unk_SV(0);
}


// $script::get-scaled-melee-damage
// @func 0x005d0670
Unk_ScriptValue sub_05d0670(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    auto amount = args.sub_08119f0(0, g_1520714);
    auto ch = character584(args);
    return Unk_SV(ch ? sub_05edc80(ch, amount) : amount);
}


// $script::clear-cached-melee-surprise
// @func 0x005d0700
Unk_ScriptValue sub_05d0700(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    if (auto npc = sub_00431f0(&args, g_1520710, g_1520714, true))
        slot<void>(history(npc), 0xc0);
    return Unk_SV(0);
}


// [V] Registration records at 0x15f7db8..0x15f8910, 0x18 bytes each.
Unk_ScriptNativeRecord g_15f7db8[122];

// @func 0x005d0800
void sub_05d0800()
{
    g_15f7da8 = 0;
    g_15f7dac = 150;
    g_15f7db0 = g_15f7db4 = 300;
    RECON_REGISTER_NATIVE(g_15f7db8[0], "facing-angle-in-range?", sub_05c76e0);
    RECON_REGISTER_NATIVE(g_15f7db8[1], "stick-angle-in-range?", sub_05c7bc0);
    RECON_REGISTER_NATIVE(g_15f7db8[2], "stick-player-angle-in-range?", sub_05c7e30);
    RECON_REGISTER_NATIVE(g_15f7db8[3], "character-on-screen?", sub_05c8070);
    RECON_REGISTER_NATIVE(g_15f7db8[4], "distance-closing?", sub_05c8100);
    RECON_REGISTER_NATIVE(g_15f7db8[5], "against-low-cover-dir?", sub_05c82a0);
    RECON_REGISTER_NATIVE(g_15f7db8[6], "against-wall-dir?", sub_05c8360);
    RECON_REGISTER_NATIVE(g_15f7db8[7], "collision-between-attacker-and-target?", sub_05c8420);
    RECON_REGISTER_NATIVE(g_15f7db8[8], "get-wall-impact-angle", sub_05c8490);
    RECON_REGISTER_NATIVE(g_15f7db8[9], "get-wall-impact-distance", sub_05c8540);
    RECON_REGISTER_NATIVE(g_15f7db8[10], "get-wall-object-dir", sub_05c8600);
    RECON_REGISTER_NATIVE(g_15f7db8[11], "wall-within-anim-range?", sub_05c8710);
    RECON_REGISTER_NATIVE(g_15f7db8[12], "off-ledge?", sub_05c8a40);
    RECON_REGISTER_NATIVE(g_15f7db8[13], "attacker-blocking-defender?", sub_05c8ab0);
    RECON_REGISTER_NATIVE(g_15f7db8[14], "on-slope-up?", sub_05c8b90);
    RECON_REGISTER_NATIVE(g_15f7db8[15], "on-slope-down?", sub_05c8d30);
    RECON_REGISTER_NATIVE(g_15f7db8[16], "characters-in-melee?", sub_05c8ed0);
    RECON_REGISTER_NATIVE(g_15f7db8[17], "npc-unaware-of-character?", sub_05c90d0);
    RECON_REGISTER_NATIVE(g_15f7db8[18], "get-character-health", sub_05c9190);
    RECON_REGISTER_NATIVE(g_15f7db8[19], "improv-pick-up-nearby?", sub_05c9210);
    RECON_REGISTER_NATIVE(g_15f7db8[20], "target-near-edge-locator?", sub_05c9680);
    RECON_REGISTER_NATIVE(g_15f7db8[21], "player-in-stealth?", sub_05c9c90);
    RECON_REGISTER_NATIVE(g_15f7db8[22], "player-is-running?", sub_05c9d10);
    RECON_REGISTER_NATIVE(g_15f7db8[23], "set-player-anim-rate-multiplier", sub_05c9e20);
    RECON_REGISTER_NATIVE(g_15f7db8[24], "not-on-slope?", sub_05c9ed0);
    RECON_REGISTER_NATIVE(g_15f7db8[25], "player-in-run?", sub_05ca040);
    RECON_REGISTER_NATIVE(g_15f7db8[26], "shot-for-steel-fist?", sub_05ca170);
    RECON_REGISTER_NATIVE(g_15f7db8[27], "clear-successive-punches", sub_05ca230);
    RECON_REGISTER_NATIVE(g_15f7db8[28], "get-successive-punches", sub_05ca2a0);
    RECON_REGISTER_NATIVE(g_15f7db8[29], "get-num-counters-performed", sub_05ca320);
    RECON_REGISTER_NATIVE(g_15f7db8[30], "increment-num-counters-performed", sub_05ca3a0);
    RECON_REGISTER_NATIVE(g_15f7db8[31], "invalidate-melee-command-queue", sub_05ca420);
    RECON_REGISTER_NATIVE(g_15f7db8[32], "get-current-num-punches-for-stun", sub_05ca490);
    RECON_REGISTER_NATIVE(g_15f7db8[33], "get-num-punches-needed-for-stun", sub_05ca590);
    RECON_REGISTER_NATIVE(g_15f7db8[34], "clear-num-punches-for-stun", sub_05ca5a0);
    RECON_REGISTER_NATIVE(g_15f7db8[35], "get-weapon-anim-type", sub_05ca750);
    RECON_REGISTER_NATIVE(g_15f7db8[36], "get-weapon-id", sub_05ca7d0);
    RECON_REGISTER_NATIVE(g_15f7db8[37], "weapon-has-crafting-mods?", sub_05ca880);
    RECON_REGISTER_NATIVE(g_15f7db8[38], "weapon-remove-crafting-mods", sub_05ca900);
    RECON_REGISTER_NATIVE(g_15f7db8[39], "get-melee-weapon-initial-health", sub_05ca990);
    RECON_REGISTER_NATIVE(g_15f7db8[40], "get-melee-weapon-health", sub_05caa20);
    RECON_REGISTER_NATIVE(g_15f7db8[41], "get-melee-weapon-initial-upgrade-health", sub_05caab0);
    RECON_REGISTER_NATIVE(g_15f7db8[42], "get-melee-weapon-upgrade-health", sub_05cab40);
    RECON_REGISTER_NATIVE(g_15f7db8[43], "decrement-melee-weapon-health", sub_05cabd0);
    RECON_REGISTER_NATIVE(g_15f7db8[44], "holding-pistol?", sub_05cac70);
    RECON_REGISTER_NATIVE(g_15f7db8[45], "holding-longgun?", sub_05cad00);
    RECON_REGISTER_NATIVE(g_15f7db8[46], "holding-no-weapon?", sub_05cad80);
    RECON_REGISTER_NATIVE(g_15f7db8[47], "character-attacking-character?", sub_05cadf0);
    RECON_REGISTER_NATIVE(g_15f7db8[48], "get-npc-melee-chance", sub_05cafa0);
    RECON_REGISTER_NATIVE(g_15f7db8[49], "david-is-blocking?", sub_05cb0b0);
    RECON_REGISTER_NATIVE(g_15f7db8[50], "player-take-npc-weapon", sub_05cb130);
    RECON_REGISTER_NATIVE(g_15f7db8[51], "get-player-weapon-locator", sub_05cb2c0);
    RECON_REGISTER_NATIVE(g_15f7db8[52], "break-weapon", sub_05cb3d0);
    RECON_REGISTER_NATIVE(g_15f7db8[53], "shiv-will-break?", sub_05cb5a0);
    RECON_REGISTER_NATIVE(g_15f7db8[54], "set-weapon-broken", sub_05cb610);
    RECON_REGISTER_NATIVE(g_15f7db8[55], "kill-weapon", sub_05cb700);
    RECON_REGISTER_NATIVE(g_15f7db8[56], "start-slomo-weapon-shimmer", sub_05cb7c0);
    RECON_REGISTER_NATIVE(g_15f7db8[57], "stop-weapon-shimmer", sub_05cb820);
    RECON_REGISTER_NATIVE(g_15f7db8[58], "t1-swap-head", sub_05cb880);
    RECON_REGISTER_NATIVE(g_15f7db8[59], "spawn-attached-grenade", sub_05cb890);
    RECON_REGISTER_NATIVE(g_15f7db8[60], "configured-to-throw-grenades?", sub_05cba30);
    RECON_REGISTER_NATIVE(g_15f7db8[61], "npc-auto-fire", sub_05cbab0);
    RECON_REGISTER_NATIVE(g_15f7db8[62], "get-num-punches-before-block", sub_05cbb70);
    RECON_REGISTER_NATIVE(g_15f7db8[63], "get-num-punches-landed", sub_05cbc00);
    RECON_REGISTER_NATIVE(g_15f7db8[64], "increment-num-blocks", sub_05cbc80);
    RECON_REGISTER_NATIVE(g_15f7db8[65], "start-melee-action", sub_05cbd10);
    RECON_REGISTER_NATIVE(g_15f7db8[66], "set-melee-dir-spawner", sub_05cbf10);
    RECON_REGISTER_NATIVE(g_15f7db8[67], "set-melee-end-dir-spawner", sub_05cbfa0);
    RECON_REGISTER_NATIVE(g_15f7db8[68], "set-melee-override-ap-spawner", sub_05cc030);
    RECON_REGISTER_NATIVE(g_15f7db8[69], "set-melee-override-end-ap-spawner", sub_05cc0c0);
    RECON_REGISTER_NATIVE(g_15f7db8[70], "should-npc-sync-player?", sub_05cc150);
    RECON_REGISTER_NATIVE(g_15f7db8[71], "get-melee-mirror-from-character", sub_05cc3b0);
    RECON_REGISTER_NATIVE(g_15f7db8[72], "back-attack-check", sub_05cc440);
    RECON_REGISTER_NATIVE(g_15f7db8[73], "increment-melee-move-frequency-count", sub_05cc8b0);
    RECON_REGISTER_NATIVE(g_15f7db8[74], "set-ragdoll-phys-sound-cooldown", sub_05cca00);
    RECON_REGISTER_NATIVE(g_15f7db8[75], "set-phys-sound-cooldown-for-weapons", sub_05cca80);
    RECON_REGISTER_NATIVE(g_15f7db8[76], "abort-melee-action", sub_05ccb20);
    RECON_REGISTER_NATIVE(g_15f7db8[77], "npc-drop-weapons", sub_05ccbe0);
    RECON_REGISTER_NATIVE(g_15f7db8[78], "player-delay-air-punch", sub_05ccc70);
    RECON_REGISTER_NATIVE(g_15f7db8[79], "npc-abort-melee-action", sub_05ccd00);
    RECON_REGISTER_NATIVE(g_15f7db8[80], "character-blocking?", sub_05ccde0);
    RECON_REGISTER_NATIVE(g_15f7db8[81], "get-melee-history", sub_05ccee0);
    RECON_REGISTER_NATIVE(g_15f7db8[82], "set-melee-history", sub_05ccfd0);
    RECON_REGISTER_NATIVE(g_15f7db8[83], "npc-request-melee-help", sub_05cd0b0);
    RECON_REGISTER_NATIVE(g_15f7db8[84], "do-melee-event", sub_05cd200);
    RECON_REGISTER_NATIVE(g_15f7db8[85], "is-playing-hit-reaction?", sub_05cd260);
    RECON_REGISTER_NATIVE(g_15f7db8[86], "time-since-hit-reaction", sub_05cd2e0);
    RECON_REGISTER_NATIVE(g_15f7db8[87], "get-current-melee-action-name", sub_05cd380);
    RECON_REGISTER_NATIVE(g_15f7db8[88], "set-attack-done", sub_05cd400);
    RECON_REGISTER_NATIVE(g_15f7db8[89], "set-melee-behavior-type", sub_05cd410);
    RECON_REGISTER_NATIVE(g_15f7db8[90], "get-melee-status", sub_05cd4c0);
    RECON_REGISTER_NATIVE(g_15f7db8[91], "physicalize-ragdoll", sub_05cd550);
    RECON_REGISTER_NATIVE(g_15f7db8[92], "is-ambushing?", sub_05cd5d0);
    RECON_REGISTER_NATIVE(g_15f7db8[93], "target-in-anim-range?", sub_05cd7b0);
    RECON_REGISTER_NATIVE(g_15f7db8[94], "get-target-dist-from-locator", sub_05cdc30);
    RECON_REGISTER_NATIVE(g_15f7db8[95], "get-locator-from-attack", sub_05cdfb0);
    RECON_REGISTER_NATIVE(g_15f7db8[96], "target-in-cover-move-range?", sub_05ce210);
    RECON_REGISTER_NATIVE(g_15f7db8[97], "in-melee-forced?", sub_05ce560);
    RECON_REGISTER_NATIVE(g_15f7db8[98], "force-in-melee", sub_05ce5b0);
    RECON_REGISTER_NATIVE(g_15f7db8[99], "net-offer-melee-assist", sub_05ce720);
    RECON_REGISTER_NATIVE(g_15f7db8[100], "net-cancel-melee-assist", sub_05ce800);
    RECON_REGISTER_NATIVE(g_15f7db8[101], "net-melee-start-block", sub_05ce8e0);
    RECON_REGISTER_NATIVE(g_15f7db8[102], "net-melee-stop-block", sub_05ce9f0);
    RECON_REGISTER_NATIVE(g_15f7db8[103], "melee-finisher?", sub_05cebc0);
    RECON_REGISTER_NATIVE(g_15f7db8[104], "melee-breaker?", sub_05cec50);
    RECON_REGISTER_NATIVE(g_15f7db8[105], "net-enemy-player-nearby?", sub_05ced30);
    RECON_REGISTER_NATIVE(g_15f7db8[106], "melee-observer-dialog", sub_05cef30);
    RECON_REGISTER_NATIVE(g_15f7db8[107], "embed-weapon-in-target", sub_05cf710);
    RECON_REGISTER_NATIVE(g_15f7db8[108], "is-player-being-attacked?", sub_05cfca0);
    RECON_REGISTER_NATIVE(g_15f7db8[109], "get-melee-wall-pat", sub_05cfef0);
    RECON_REGISTER_NATIVE(g_15f7db8[110], "did-melee-move-hit?", sub_05cff70);
    RECON_REGISTER_NATIVE(g_15f7db8[111], "knockback-enemies", sub_05d0270);
    RECON_REGISTER_NATIVE(g_15f7db8[112], "is-frenzy-timer-blocked?", sub_05d0340);
    RECON_REGISTER_NATIVE(g_15f7db8[113], "is-in-force-search?", sub_05d0380);
    RECON_REGISTER_NATIVE(g_15f7db8[114], "set-melee-camera-light", sub_05d0390);
    RECON_REGISTER_NATIVE(g_15f7db8[115], "player-crouched-under-object?", sub_05d0420);
    RECON_REGISTER_NATIVE(g_15f7db8[116], "can-player-play-full-body-reaction?", sub_05d04d0);
    RECON_REGISTER_NATIVE(g_15f7db8[117], "player-holding-npc?", sub_05d0550);
    RECON_REGISTER_NATIVE(g_15f7db8[118], "character-on-slope?", sub_05d05e0);
    RECON_REGISTER_NATIVE(g_15f7db8[119], "get-scaled-melee-damage", sub_05d0670);
    RECON_REGISTER_NATIVE(g_15f7db8[120], "clear-cached-melee-surprise", sub_05d0700);
    RECON_REGISTER_NATIVE(g_15f7db8[121], "is-local-player?", sub_05d0790);
}
