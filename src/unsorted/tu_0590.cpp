// TU 590. [I] Melee participant eligibility and relative scores.
// [V] Each failed eligibility check returns FLT_MAX. No recovered source path.
#include "unk/assert.h"
#include "unk/process.h"
#include "unk/game-object.h"
#include "unk/game-player.h"
#include "unk/game-ai.h"
#include "unk/nav.h"
#include "unk/script.h"

extern uint8_t g_1520308[];
bool sub_0748160(I32, const Unk_Vec4*, float);
U32 sub_08671d0(Unk_NavCharacter*);

namespace {
template<class T> T& field(void* p, int off)
{
    return *(T*)((uint8_t*)p + off);
}
template<class T, class... A> T slot(void* p, int off, A... args)
{
    return ((T(*)(void*, A...))(*(void***)p)[off / 8])(p, args...);
}
bool blocked(Character* c)
{
    auto* a = field<void*>(c, 0x610);
    return slot<bool>(field<void*>(field<void*>(a, 8), 0x18), 0x60);
}
bool configured(Character* c)
{
    RECON_ASSERT(field<void*>(c, 0xf30), "m_pConfiguration", ".\\game/ai/agent/npc.h", "GetConfiguration", 771);
    return field<void*>(field<void*>(c, 0xf30), 0x20) != nullptr;
}
__m128 position(Character* c)
{
    return c->m_boundFrame.GetLocatorWs().m_pos.m;
}
__m128 unit(__m128 v)
{
    v = _mm_blend_ps(v, _mm_setzero_ps(), 10);
    return UnkV_NormalizeOr(v, UnkV_Dot3(v, v), _mm_setr_ps(0, 0, 1, 0));
}
__m128 horizontalDistance(__m128 v)
{
    return UnkV_SafeSqrt(UnkV_Splat0(v * v) + UnkV_Splat2(v * v));
}
bool sameSide(Character* npc, Character* player)
{
    void* action = slot<void*>(player, 0x7f8);
    if (!sub_0a7f180(player, 0xbc9990a7) || !action)
        return false;
    Character* other = sub_05d51c0(action) == player ? sub_05d51e0(action) : sub_05d51c0(action);
    __m128 fromNpc = position(npc) - position(player);
    if (!other)
        return false;
    return UnkV_Dot3(unit(fromNpc), unit(position(other) - position(player)))[0] > 0.5f;
}
float adjustVisibility(Character* npc, Character* player, float score)
{
    int screen = field<int>(player, 0x27d4);
    Locator loc = slot<Locator>(npc, 0x258, 0xb7483642u);
    if (!sub_0748160(screen, &loc.m_pos, 0))
        score *= *(const float*)LookupPointer(0x79d60c0b);
    return score;
}
}

// @func 0x005ea400
void* sub_05ea400()
{
    return g_1520308;
}

// @func 0x005ea410
const void* sub_05ea410(void*, Character* npc)
{
    auto* receiver = npc ? npc->m_pHandle : nullptr;
    const U32 receiverId = npc ? npc->field_8c : 0;
    // Q14: separate argument slots with only the type and payload initialized for empty arguments.
    Unk_BoxedValue ret, a, b, c, d;
    a.m_type = 0;
    a.m_value = 0;
    b.m_type = 0;
    b.m_value = 0;
    c.m_type = 0;
    c.m_value = 0;
    d.m_type = 0;
    d.m_value = 0;
    sub_0a71ca0(&ret, nullptr, 0, 0x6584ecf7, receiver, receiverId, &a, &b, &c, &d);
    // Q14: read the low result byte only when the reply is valid.
    const U8 enabled = ret.m_type ? uint8_t(ret.m_value) : 0;
    bool special = enabled && sub_08671d0((Unk_NavCharacter*)npc) == 2;
    return sub_05ec450(special ? 0x801a7b90 : 0x327500f3, nullptr, nullptr);
}

// @func 0x005ea4f0
float sub_05ea4f0(void*, Character* npc, Character* player, const Unk_Vec4& limit)
{
    if (!npc || blocked(npc) || !player || !configured(npc))
        return __FLT_MAX__;
    __m128 d = horizontalDistance(position(npc) - position(player));
    if (_mm_movemask_ps(_mm_cmplt_ps(limit.m, d)) == 15 || sameSide(npc, player))
        return __FLT_MAX__;
    __m128 start = position(player);
    __m128 dir = unit((position(npc) - position(player)) * _mm_setr_ps(1, 0, 1, 0));
    __m128 point = start + dir * _mm_set1_ps(0.6f);
    const Locator* parent = npc->m_boundFrame.GetParentSpace();
    Unk_Vec4 local = UnkQ_InvRotate(parent->m_rot.m, point - parent->m_pos.m);
    auto* nav = sub_08681a0(npc);
    bool clear = nav->sub_089f670(local, field<Unk_Vec4>(npc, 0x110));
    float distance = horizontalDistance(position(player) - position(npc))[0];
    if (!clear)
        distance += 4.0f;
    return adjustVisibility(npc, player, distance > 0 ? 1.0f / distance : 100.0f);
}

// @func 0x005eaaf0
float sub_05eaaf0(void*, Character* npc, Character* player)
{
    if (!npc || !player || !sub_05d20a0(&field<Unk_TickStamp>(npc, 0x44a0)) || slot<bool>(npc, 0x6c0) ||
        !configured(npc) || !sub_0869260((Unk_NavCharacter*)npc) || !sub_05ec880(npc))
        return __FLT_MAX__;
    if (sub_009cde0(npc) && slot<Character*>(field<void*>(player, 0x1178), 0x78) != npc)
        return __FLT_MAX__;
    if (void* action = slot<void*>(npc, 0x7f8)) {
        Process* participants[] = {
            sub_05d51c0(action), sub_05d51e0(action),
            Unk_ProcessFromHandle(field<Unk_ProcessHandle>(action,0x248))
        };
        for (auto* p : participants)
            if (p && p != npc && p != player)
                return __FLT_MAX__;
    }
    if (!slot<bool>(npc, 0xd68, player) || sameSide(npc, player) || blocked(npc))
        return __FLT_MAX__;
    return 0;
}

// @func 0x005eaf30
float sub_05eaf30(void*, Character* npc, Character* player)
{
    if (!npc || !player || !slot<bool>(npc, 0xd68, player) || slot<bool>(npc, 0x6c0) ||
        !configured(npc) || !sub_0869260((Unk_NavCharacter*)npc) || !sub_05ec880(npc) || blocked(npc))
        return __FLT_MAX__;
    position(npc);
    position(player);
    int ticks = field<int>(field<void*>(player, 0xb0), 0x10) - field<int>(npc, 0x10bc);
    // [V] The reversed limits (100 then 0.5) are at 0x10f9d20 and 0x10f9d24.
    float score = _mm_cvtss_f32(_mm_min_ss(_mm_max_ss(_mm_set_ss(ticks / 300.0f), _mm_set_ss(100)), _mm_set_ss(0.5f)));
    return adjustVisibility(npc, player, score);
}

// @func 0x005eb0f0
Unk_Vec4 sub_05eb0f0(void*, Character* npc, Character* player)
{
    __m128 n = position(npc);
    __m128 p = position(player);
    __m128 delta = _mm_blend_ps(n - p, _mm_setzero_ps(), 10);
    // Q14: swapped-pair dot form (vaddps operand order, 0x5eb157).
    __m128 squared = UnkV_Dot3P(delta, delta);
    // The offset is clamped to unit length and always added (jbe skips only the vmulps) [V 0x5eb1a6].
    if (UnkV_SafeSqrt(squared)[0] > 1)
        delta = delta * UnkV_RsqrtNR(squared);
    return p + delta;
}
