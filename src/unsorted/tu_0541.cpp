// Pathless player TU 541. [V] accessed offsets, [I] unnamed roles. Reconstruction by player9.
#include "unk/player-facing-action.h"

// @func 0x00537b70
void sub_0537b70(void* self, Character* player)
{
    auto& target = *(Unk_476f30**)((U8*)self + 0x10);
    if (!target)
        return;

    auto* layer = sub_09fad80(sub_07dcc00(player));
    BoundFrame frame;
    sub_09ce530(layer, &frame);
    auto* anchor = target;
    anchor->sub_0477110();
    __m128 pos = anchor->m_000.GetLocatorWs().m_pos.m;
    __m128 delta = _mm_sub_ps(pos, player->m_boundFrame.GetLocatorWs().m_pos.m);
    delta = _mm_blend_ps(delta, _mm_setzero_ps(), 0xa);
    __m128 forward = UnkQ_Rotate(frame.GetLocatorWs().m_rot.m, _mm_setr_ps(0, 0, 1, 0));
    Unk_Vec4 facing = UnkV_NormalizeOr(delta, UnkV_Dot3(delta, delta), forward);
    frame.sub_0a7c0a0(sub_0c6e0b0(facing));
    sub_09ce640(layer, &frame);
}

// @func 0x00537d40
void sub_0537d40(void* self, I64 delta, uintptr_t low, uintptr_t high)
{
    auto& addr = *(uintptr_t*)((U8*)self + 0x10);
    if (addr && addr >= low && addr < high)
        addr += delta;
}
