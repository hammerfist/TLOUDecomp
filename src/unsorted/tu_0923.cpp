// TU 923, 0x08e8f40..0x08e9432, one function. No path string.
// gamelib/ndphys inferred from the callers in the contact callback queue (TU 921).
// Type 4 contact response. Body A has already been selected by layer.
#include "unk/ndphys.h"
#include "unk/gamelib-script.h"
#include "unk/process.h"

// Data at 0x15208d0..0x15208e7. Roles inferred, original names unknown.
static float g_15208d0 = 1.0f, g_15208d4 = 1.0f, g_15208d8 = 2.5f;
static float g_15208dc = 3.0f, g_15208e0 = 3.0f, g_15208e4 = 1.0f;

template<class T> static inline T Read923(const void* p, size_t offset)
{
    T value;
    __builtin_memcpy(&value, (const uint8_t*)p + offset, sizeof(value));
    return value;
}

static inline Process* Owner923(const void* p, size_t offset)
{
    return Unk_ProcessFromHandle(Read923<Unk_ProcessHandleRec*>(p, offset),
                                 Read923<uint32_t>(p, offset + 8));
}

static inline __m128 Velocity923(__m128 linear, __m128 angular, __m128 arm)
{
    const __m128 a = _mm_mul_ps(_mm_permute_ps(angular, 0xc9), _mm_permute_ps(arm, 0xd2));
    const __m128 b = _mm_mul_ps(_mm_permute_ps(angular, 0xd2), _mm_permute_ps(arm, 0xc9));
    return _mm_add_ps(_mm_sub_ps(a, b), linear);
}

static inline float Min923(float a, float b)
{
    return _mm_cvtss_f32(_mm_min_ss(_mm_set_ss(a), _mm_set_ss(b)));
}
static inline float Max923(float a, float b)
{
    return _mm_cvtss_f32(_mm_max_ss(_mm_set_ss(a), _mm_set_ss(b)));
}

// @func 0x008e8f40
void sub_08e8f40(Unk_HkRigidBody* a, Unk_HkRigidBody* b, const Unk_ContactCallbackInfo& info)
{
    if ((Read923<uint8_t>(b, 0x15c) | 1) == 5)
        return;

    const auto* event = static_cast<const Unk_HkContactPointEvent*>(info.m_pEvent);
    __m128 point = Read923<__m128>(event->m_pContactPoint, 0);
    __m128 normal = Read923<__m128>(event->m_pContactPoint, 16);
    if (info.m_isB) {
        point = _mm_add_ps(point, _mm_mul_ps(normal, _mm_permute_ps(normal, 0xff)));
        normal = UnkQ_Conj(normal); // reverse xyz, keep the signed separation in w
    }

    // Snapshot the velocities before any callbacks can change the bodies.
    const __m128 armA = _mm_sub_ps(point, a->field_1c0);
    const __m128 armB = _mm_sub_ps(point, b->field_1c0);
    const __m128 linearA = Read923<__m128>(a, 0x230), angularA = Read923<__m128>(a, 0x240);
    const __m128 linearB = Read923<__m128>(b, 0x230), angularB = Read923<__m128>(b, 0x240);
    auto* motion = (uint8_t*)b + 0x150;
    float scale = g_15208d0;
    float mass = sub_0f6d530(motion);
    RigidBody* body = sub_0904fa0(b);
    Unk_ContactListener* listener = sub_08da690(b);
    Process* owner = nullptr;
    if (body) {
        if (!sub_090a780(body, b, a, info))
            return;
        mass *= Read923<float>(body, 0x100);
        if (mass == 0.0f)
            return;
        owner = Owner923(body, 0x88);
        if (Read923<uint8_t>(body, 0x104) & 4) {
            sub_08e3df0();
            sub_0903d50(body);
            sub_08e40f0();
        }
    } else if (listener) {
        if (!Read923<uint8_t>(listener, 0xb4))
            return;
        mass = 5.0f;
        owner = Owner923(listener, 0x30);
    }
    const bool special = owner && sub_0bebb00(owner->field_38, 0x32f2d823);
    if (special) {
        scale = g_15208d4;
        mass = sub_0f6d530(motion);
    }

    const float va = _mm_cvtss_f32(_mm_dp_ps(normal, Velocity923(linearA, angularA, armA), 0x7f));
    const float vb = _mm_cvtss_f32(_mm_dp_ps(normal, Velocity923(linearB, angularB, armB), 0x7f));
    const float relative = va - vb;
    const float attenuation = Max923(0, 1.0f - __builtin_fabsf(va) * g_15208d8);
    const float damped = (special ? g_15208e4 : 1.0f) * Min923(0, relative * attenuation);
    const float separation = _mm_cvtss_f32(_mm_permute_ps(normal, 0xff));
    const float change = Min923(0, separation * scale) + Min923(Min923(0, relative * scale), damped);
    const float limit = special ? g_15208e0 : g_15208dc;
    const float impulse = mass * Max923(change, -((sub_0f6d530(motion) / mass) * limit));
    const __m128 vector = _mm_mul_ps(_mm_set1_ps(impulse), normal);
    sub_0f69180(b);
    using Apply = void (*)(void*, const __m128*, const __m128*);
    Read923<Apply>(Read923<void*>(motion, 0), 0xb0)(motion, &vector, &point);
    if (body) {
        if (auto* fx = Read923<Unk_PhysFx*>(body, 0x48))
            sub_09336b0(fx, body, b, a, info);
    }
}
