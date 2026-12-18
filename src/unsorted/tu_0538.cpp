// Pathless player TU 538. [V] accessed offsets, [I] unnamed roles. Reconstruction by player9.
#include "unk/player-strafe-action.h"

namespace {
template<class T> inline T& at(void* p, size_t offset)
{
    return *reinterpret_cast<T*>(static_cast<U8*>(p) + offset);
}
inline Unk_Vec4 horizontal(__m128 delta)
{
    __m128 flat = _mm_blend_ps(delta, _mm_setzero_ps(), 0xa);
    return UnkV_NormalizeOr(flat, UnkV_Dot3(flat, flat), _mm_setr_ps(0, 0, 1, 0));
}
}

// [V] D1 and D0 occupy the first two slots at 0x14bd7d8. No member cleanup.
// The remaining slots use the shared action table, referenced by address above.
struct Unk_14bd7c8 {
    U8 data[0x58];
    virtual ~Unk_14bd7c8();
};

// @func 0x005347a0
void sub_05347a0(void* storage, const BoundFrame& frame, const Unk_Vec4& dir, U32 state)
{
    auto* update = ::operator new(0x140);
    at<const uintptr_t*>(update, 0) = vt_14b5b38 + 2;
    sub_06fa6c0(&at<U8>(update, 0x10), state, 2, frame, 0.2f, 0.2f, 0.2f, 0, 2, 1);
    auto* move = ::operator new(0x10);
    at<const uintptr_t*>(move, 0) = vt_14b9048 + 2;
    at<U8>(move, 8) = at<U8>(move, 9) = 1;
    auto* finish = new Unk_14b8cc0(state);
    auto* action = new (storage) Unk_14b9260(move);
    action->m_pFinishCondition = finish;
    action->m_pUpdate = update;
    sub_049a280(action);
    at<const uintptr_t*>(action, 0) = vt_14bd7c8 + 2;
    at<Unk_Vec4>(action, 0x50) = dir;
}

// @func 0x005348c0
Character* sub_05348c0(Character* p, const Unk_Vec4* direction)
{
    Unk_NpcManagerAccess access;
    U32 count = at<U32>(access.m_pMgr, 0);
    Unk_Vec4 origin = p->m_boundFrame.GetLocatorWs().m_pos;
    float best = __FLT_MAX__;
    Character* result = nullptr;
    for (U32 i = 0; i < count; ++i) {
        auto* npc = static_cast<Character*>(sub_00c9250(access.m_pMgr, i));
        if (!npc || !g_1645f10.sub_07ce550(at<U8>(p, 0x178), at<U8>(npc, 0x178)))
            continue;
        void* health = at<void*>(npc, 0x3e8);
        if (at<bool (*)(void*)>(at<void*>(health, 0), 0x28)(health))
            continue;
        auto& targets = at<Unk_TargetManager>(g_1512a18, size_t(at<U32>(p, 0x27d4)) * 0x43a0);
        if (!targets.sub_04b40b0(static_cast<Unk_Targetable*>(sub_07e27b0(npc))))
            continue;
        __m128 delta = _mm_sub_ps(npc->m_boundFrame.GetLocatorWs().m_pos.m, origin.m);
        float dot = UnkV_Dot3(horizontal(delta).m, direction->m)[0];
        __m128 flat = _mm_blend_ps(delta, _mm_setzero_ps(), 0xa);
        float distance = UnkV_SafeSqrt(UnkV_Dot3(flat, flat))[0];
        if (dot > 0.866f && distance < best) {
            best = distance;
            result = npc;
        }
    }
    return result;
}

// @func 0x00534ba0
Unk_MoveAction* sub_0534ba0(Character* p, Unk_Vec4* direction, U32, U32 state)
{
    if (auto* other = sub_05348c0(p, direction)) {
        p->m_boundFrame.GetLocatorWs();
        other->m_boundFrame.GetLocatorWs();
        auto pos = other->m_boundFrame.GetLocatorWs().m_pos;
        *direction = horizontal(_mm_sub_ps(pos.m, p->m_boundFrame.GetLocatorWs().m_pos.m));
    }
    p->m_boundFrame.GetLocatorWs();
    p->m_boundFrame.GetLocatorWs();
    __m128 yaw = _mm_setr_ps(0, sinf(0), 0, cosf(0));
    Unk_Vec4 dir = UnkQ_Rotate(yaw, direction->m);
    BoundFrame frame(p->m_boundFrame);
    frame.sub_0a7c0a0(sub_0c6e230(dir, _mm_setr_ps(0, 1, 0, 0), true));
    auto* storage = ::operator new(0x60);
    sub_05347a0(storage, frame, dir, state);
    return static_cast<Unk_MoveAction*>(storage);
}

// @func 0x00534ec0
Unk_MoveAction* sub_0534ec0(Character* p, const Unk_Vec4* dir)
{
    Unk_Vec4 copy = *dir;
    return sub_0534ba0(p, &copy, 0, 0x08672949);
}

// @func 0x00534ef0
Unk_MoveAction* sub_0534ef0(Character* p, const Unk_Vec4* dir)
{
    Unk_Vec4 copy = *dir;
    return sub_0534ba0(p, &copy, 0, 0x16ca5e3f);
}

// @func 0x00534f20
void sub_0534f20(Unk_14b9260* action, void* owner)
{
    at<U8>(action->m_pUpdate, 0x135) = 2;
    sub_049a220(action, owner);
}

// @func 0x00534f30
void sub_0534f30(Unk_14b9260* action, Character* player)
{
    sub_049a4b0(action, player);
    if ((action->m_state | 1) == 3) return;
    sub_05005b0(&at<Unk_Vec4>(action, 0x50), player, true);
}

// @func 0x00534f70 sym=_ZN11Unk_14bd7c8D1Ev
// @func 0x00534f80 sym=_ZN11Unk_14bd7c8D0Ev
Unk_14bd7c8::~Unk_14bd7c8() {}
