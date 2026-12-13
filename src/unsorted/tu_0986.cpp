// TU 986. Original path unknown. Animated ground plane used by the leg IK solvers.
#include "unk/leg-ik-plane.h"
#include "unk/scripted-leg-ik.h"
#include "unk/msg.h"
#include "unk/ndphys.h"

namespace {
inline Unk_965070 Sample(const Unk_9f99e0_Entry* anim, bool flip, float phase)
{
    Locator loc(_mm_setzero_ps(), _mm_setr_ps(0, 0, 0, 1));
    Unk_965070 result;
    if (sub_09dc5f0(anim->m_skelId, anim, 0x1ac7bf35, &loc, flip, false, 0, phase)) {
        auto q = loc.m_rot.m;
        float x = q[0], y = q[1], z = q[2], w = q[3];
        float yz = y*z + w*x;
        result.normal.m = _mm_setr_ps(2*(x*y - w*z), 1 - 2*(x*x + z*z), 2*yz, -2*(x*x + z*z));
        Unk_Vec4 point = _mm_setzero_ps();
        sub_0924c90(loc.m_pos, result.normal, _mm_setr_ps(0, 100, 0, 100),
                    _mm_setr_ps(0, -100, 0, -100), nullptr, &point);
        result.offset = 0.f - point.m[1];
    }
    return result;
}

inline Unk_965070 Blend(const Unk_965070& a, const Unk_965070& b, float t)
{
    Unk_965070 result;
    result.offset = (1.f - t) * a.offset + t * b.offset;
    auto u = a.normal.m, v = b.normal.m;
    auto dot = _mm_max_ps(UnkV_Dot3(u, v), _mm_set1_ps(-1.f));
    float angle = __builtin_acosf(_mm_min_ps(dot, _mm_set1_ps(1.f))[0]);
    float sine = __builtin_sinf(angle);
    if (sine < 1.17549435e-38f) {
        auto lerp = u * _mm_set1_ps((1.f - t)) + v * _mm_set1_ps(t);
        result.normal.m = UnkV_NormalizeOr(lerp, UnkV_Dot3(lerp, lerp), v);
    } else {
        auto sum = u * _mm_set1_ps(__builtin_sinf((1.f - t)*angle)) + v * _mm_set1_ps(__builtin_sinf(t*angle));
        result.normal.m = sum * UnkV_RecipNR(_mm_set1_ps(sine));
    }
    return result;
}
}

// @func 0x00964ea0
Unk_965070 sub_0964ea0(const Unk_965070& a, const Unk_965070& b, float t)
{
    return Blend(a, b, t);
}

// @func 0x00965070
Unk_965070 sub_0965070(const Unk_9f99e0_Entry* anim, bool flip, float phase)
{
    return Sample(anim, flip, phase);
}

// @func 0x009651b0
Unk_965070 sub_09651b0(const Unk_9f99e0_Entry* anim, const Unk_AnimStateSnapshot* snap, float phase)
{
    return Sample(anim, snap->m_flip, phase);
}

// @func 0x009652f0
Unk_Vec4 sub_09652f0(const Unk_9f99e0_Entry* anim, bool flip, float phase)
{
    auto plane = Sample(anim, flip, phase);
    auto point = _mm_setr_ps(0, -plane.offset, 0, -plane.offset);
    return _mm_blend_ps(plane.normal.m, _mm_setzero_ps() - UnkV_Dot3(plane.normal.m, point), 8);
}

// @func 0x00965490
Unk_Vec4 sub_0965490(Character* object)
{
    Unk_14e90b8 visitor;
    auto* layer = sub_09fad80(sub_07dcc00(reinterpret_cast<NdGameObject*>(object)));
    auto plane = sub_09655c0(&visitor, layer, Unk_965070());
    auto* frame = reinterpret_cast<BoundFrame*>(reinterpret_cast<U8*>(object) + 0xd0);
    auto loc = frame->GetLocatorWs();
    auto normal = Unk_ScriptedIk::rotate(loc.m_rot.m, plane.normal.m);
    auto point = loc.m_pos.m + _mm_setr_ps(0, 1, 0, 0) * _mm_set1_ps(-plane.offset);
    return _mm_blend_ps(normal, _mm_setzero_ps() - UnkV_Dot3(normal, point), 8);
}

// @func 0x009655c0
Unk_965070 sub_09655c0(Unk_14e90b8* visitor, const Unk_AnimStateLayer* layer,
                        const Unk_965070& initial)
{
    Unk_965070 result = initial;
    if (!layer)
        return result;
    U32 tracks = layer->m_numTracks;
    for (U32 i = tracks; i != 0; --i) {
        auto* track = layer->m_ppTracks[i - 1];
        if (!track)
            continue;
        auto value = result;
        U32 count = track->m_numInstances;
        for (U32 j = count; j != 0; --j) {
            auto* instance = track->sub_09b7380(j - 1);
            Unk_965070 next;
            if (instance && visitor->vf_18(instance, &next)) {
                float a = j == count ? 1.f : instance->m_148;
                float b = j == count ? 1.f : instance->m_154;
                value = visitor->vf_20(value, next, b < a ? b : a, a, b);
            }
        }
        float weight = i == tracks ? 1.f : track->sub_09b7760();
        float current = i == tracks ? 1.f : track->sub_09b7790();
        float target = i == tracks ? 1.f : track->sub_09b77c0();
        result = visitor->vf_20(result, value, weight, current, target);
    }
    return result;
}

// @func 0x00965810 sym=_ZN11Unk_14e90b8D1Ev
// @func 0x00965820 sym=_ZN11Unk_14e90b8D0Ev
Unk_14e90b8::~Unk_14e90b8() {}

// @func 0x00965830
Unk_965070 Unk_14e90b8::vf_10()
{
    return Unk_965070();
}

// @func 0x00965850
bool Unk_14e90b8::vf_18(Unk_AnimStateInstance* instance, Unk_965070* out)
{
    ScopedTempAllocator scope("", 0, "");
    Unk_14e90f0 visitor;
    auto* snap = instance->GetSnapshot();
    // The wrapper at 0xa06770 forwards the node result in rax. Its current declaration is void.
    auto* root = snap->GetNodeByIndex(snap->m_rootIndex);
    auto* plane = static_cast<Unk_14e9120*>(root->vf_c8(&visitor, snap));
    *out = plane ? plane->value : Unk_965070();
    return true;
}

// @func 0x009658e0
Unk_965070 Unk_14e90b8::vf_20(const Unk_965070& a, const Unk_965070& b, float, float t, float)
{
    return Blend(a, b, t);
}

// @func 0x00965ab0 sym=_ZN11Unk_14e90f0D1Ev
// @func 0x00965ac0 sym=_ZN11Unk_14e90f0D0Ev
Unk_14e90f0::~Unk_14e90f0() {}

// @func 0x00965ad0
Unk_14e9120* Unk_14e90f0::vf_10(const Unk_9f99e0_Entry* anim, const Unk_AnimStateSnapshot* snap, float phase)
{
    if (!anim)
        return nullptr;
    auto* result = new Unk_14e9120;
    result->value = Sample(anim, snap->m_flip, phase);
    return result;
}

// @func 0x00965c90
Unk_14e9120* Unk_14e90f0::vf_18(Unk_14e9120* a, Unk_14e9120* b, float t)
{
    if (!a || !b)
        return a ? a : b;
    auto* result = new Unk_14e9120;
    result->value = Blend(a->value, b->value, t);
    return result;
}

// @func 0x00965ea0 sym=_ZN11Unk_14e9120D1Ev
// @func 0x00965eb0 sym=_ZN11Unk_14e9120D0Ev
Unk_14e9120::~Unk_14e9120() {}
