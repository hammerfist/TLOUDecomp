// Shared scripted IK operations inferred from 0x95f5d0 and 0x965ff0 (player9).
#pragma once
#include "unk/process.h"
#include "unk/game-object.h"
#include "unk/leg-ik.h"

namespace Unk_ScriptedIk {
inline __m128 rotate(__m128 q, __m128 v)
{
    auto yzx = [](__m128 a) { return _mm_permute_ps(a, 9); };
    auto mixed = _mm_sub_ps(_mm_mul_ps(q, yzx(v)), _mm_mul_ps(v, yzx(q)));
    auto cross = yzx(mixed);
    auto second = _mm_sub_ps(_mm_mul_ps(q, yzx(cross)), yzx(_mm_mul_ps(q, mixed)));
    auto offset = _mm_add_ps(_mm_mul_ps(_mm_permute_ps(q, 0xff), cross), yzx(second));
    return _mm_add_ps(v, _mm_add_ps(offset, offset));
}
inline __m128 compose(__m128 a, __m128 b)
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

inline Locator world(const Locator& parent, const Locator& local)
{
    auto pos = _mm_add_ps(rotate(parent.m_rot.m, local.m_pos.m), parent.m_pos.m);
    return Locator(pos, compose(parent.m_rot.m, local.m_rot.m));
}

inline Unk_AnimStateLayer* layer(U8* character)
{
    return sub_09fad80(sub_07dcc00(reinterpret_cast<NdGameObject*>(character)));
}

template<class Chain>
inline Unk_Vec4 rotation(Chain* chain)
{
    return sub_0a17480(chain, chain->m_joints[3])[1];
}

template<class Chain>
inline void applyRotation(Chain* chain, const Unk_Vec4& old, const Unk_Vec4& target)
{
    const auto inverse = _mm_xor_ps(old.m, _mm_setr_ps(-0.0f, -0.0f, -0.0f, 0.0f));
    sub_0a186c0(chain, chain->m_joints[3], Unk_Vec4(compose(target.m, inverse)), true);
}

inline void solveArms(U8* character, const Locator& parent, float blend, Unk_ArmIkChain* left,
                      Unk_ArmIkChain* right, bool reuseLayer)
{
    Unk_Vec4 before[2] = {rotation(left), rotation(right)};
    bool validL, validR;
    auto* state = layer(character);
    auto l = sub_09ce820(state, 0x0f007061, &validL, nullptr, nullptr);
    auto r = sub_09ce820(reuseLayer ? state : layer(character), 0x7f9f0b1b, &validR, nullptr, nullptr);
    if (!validL || !validR)
        return;

    Locator goals[2] = {world(parent, l), world(parent, r)};
    Unk_ArmIkChain* chains[2] = {left, right};
    Unk_ArmIkRequest requests[2];
    for (int i = 0; i < 2; ++i) {
        requests[i].m_pChain = chains[i];
        requests[i].m_target = goals[i].m_pos;
        requests[i].m_blend = blend;
        SolveArmIk(&requests[i]);
    }
    const Unk_Vec4 weight(_mm_set1_ps(blend));
    for (int i = 0; i < 2; ++i) {
        auto target = sub_0cd19b0(before[i], goals[i].m_rot, weight);
        applyRotation(chains[i], before[i], target);
    }
}
}
