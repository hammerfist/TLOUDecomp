// Pathless player TU 545. [V] accessed offsets, [I] unnamed roles. Reconstruction by player9.
#include "unk/player-ragdoll-action.h"

namespace {
template<typename T> T& field(void* p, size_t offset)
{
    return *(T*)((U8*)p + offset);
}
U32 now() { return field<U32>(sub_0a74fc0(), 0x10); }
bool& active(Character* p) { return g_15f5450[field<U32>(p, 0x27d4)]; }
void* firstBody(Character* p)
{
    void* body = p->field_210;
    if (!body)
        return nullptr;
    void** list = field<void**>(body, 0x78);
    return list && field<U32>(body, 0x2c) ? list[0] : nullptr;
}
Unk_14e87b8* ragdoll(void* body)
{
    return ((Unk_14e87b8*(*)(void*))(*(void***)body)[5])(body);
}
float weight(void* layer) { return ((float(*)(void*))(*(void***)layer)[1])(layer); }
}

// @func 0x00541b90
void* sub_0541b90(I32 screen)
{
    auto* p = new Unk_14bddc0;
    p->fadeStart = 0;
    p->pending = p->requested = false;
    p->start = 0;
    g_15f5450[screen] = false;
    return p;
}

// @func 0x00541bf0 sym=_ZN11Unk_14bddc0D1Ev
Unk_14bddc0::~Unk_14bddc0()
{
}

// @func 0x00541c10 sym=_ZN11Unk_14bddc0D0Ev

// @func 0x00541c40
void Unk_14bddc0::vf_18(intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    MoveActionController::vf_18(delta, lo, hi);
}

// @func 0x00541c50
void Unk_14bddc0::vf_30()
{
    active(m_pOwner) = true;
    pending = true;
    requested = false;
    fadeStart = 0;
    start = now();
    void* body = firstBody(m_pOwner);
    if (!body)
        return;
    Unk_14e87b8* rag = ragdoll(body);
    if (!rag)
        return;

    field<U32>(rag, 0x118) = g_15202bc;
    for (int i = 0; i != 9; ++i) {
        void* slots = field<void*>(m_pOwner, 0x1088);
        auto get = (NdGameObject*(*)(void*, int))(*(void***)slots)[0x108 / 8];
        if (auto* object = get(slots, i))
            sub_09406c0(rag, (Unk_CompositeBodyData*)object->field_210);
    }
}

// @func 0x00541eb0
void Unk_14bddc0::vf_38()
{
    active(m_pOwner) = false;
    sub_07c0020(0.3f, m_pOwner);
    void* layer = sub_09fa230(sub_07dcc00(m_pOwner), 0x4f0cff90);
    if (!layer || !(weight(layer) > 0.001f))
        sub_07bff10(m_pOwner);
}

// @func 0x00541f30
void Unk_14bddc0::vf_40()
{
    if (!firstBody(m_pOwner))
        return;
    auto* layer = sub_09fa100(sub_07dcc00(m_pOwner), 0x4f0cff90);
    bool blending = layer && weight(layer) > 0.001f;
    if (!blending) {
        void* body = **(void***)((U8*)m_pOwner->field_210 + 0x78);
        __m128 step = field<__m128>(ragdoll(body), 0x100);
        // Q14: the original adds the swapped pair as `vaddps x, swapped, t`.
        __m128 len = UnkV_SafeSqrt(UnkV_Dot3P(step, step));
        if (_mm_cvtss_f32(len) > 0.001f) {
            __m128 limit = _mm_mul_ps(_mm_set1_ps(GetProcessDeltaTime()), _mm_set1_ps(0.8f));
            step = _mm_mul_ps(step, _mm_mul_ps(_mm_min_ps(limit, len), UnkV_RecipNR(len)));
        }
        Character* p = m_pOwner;
        __m128 pos = p->m_boundFrame.GetLocatorWs().m_pos.m;
        p->sub_07cde20(Unk_Vec4(_mm_add_ps(step, pos)));
    }
    if (active(m_pOwner) && !blending && requested && !pending) {
        FadeOutRagdollPower(g_15202b8, m_pOwner);
        fadeStart = now();
    }
    if (active(m_pOwner)) {
        if (IsRagdollPhysicalized(m_pOwner))
            pending = false;
        else
            sub_07bfbe0(0.2f, m_pOwner, true, 0);
    }
}

// @func 0x00542160
bool Unk_14bddc0::vf_48()
{
    return fadeStart && I32(now() - fadeStart) > I32(g_15202b8 * 300.0f);
}

// @func 0x005421b0
bool Unk_14bddc0::vf_50()
{
    return active(m_pOwner);
}

// @func 0x005421d0
void Unk_14bddc0::vf_58()
{
    requested = true;
}
