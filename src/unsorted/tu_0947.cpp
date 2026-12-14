// TU 947, 0x0927420..0x0927aa5, eight functions. No source path evidence.
// Between havok-phantom.cpp and collision-cast.cpp. The callbacks in vt_14e8338
// feed the contact queue at g_havok+0x520 (relocation at 0x1512ea8).
// Empty shared library slots 0x927a70 and 0x927a80 added by opus-fin-1.
#include "unk/ndphys.h"

struct Unk_947Listener {
    virtual void vf_00();
    virtual void vf_08() = 0;
    virtual void vf_10() = 0;
    virtual ~Unk_947Listener();
    virtual void vf_28(Unk_HkContactPointEvent*);
    virtual void vf_30(const Unk_HkPairRemovedEvent*);
    virtual void vf_38(const Unk_HkCollisionAddedEvent*);
};

// Empty virtual slots (a single 'ret'), each shared with library vtables; no callers.
// UNRESOLVED: owning class and any unused arguments beyond the receiver (opus-fin-1).
// @func 0x00927a70
void sub_0927a70(void*) {}

// @func 0x00927a80
void sub_0927a80(void*) {}

// @func 0x00927a90 sym=_ZN15Unk_947ListenerD1Ev
// @func 0x00927aa0 sym=_ZN15Unk_947ListenerD0Ev
Unk_947Listener::~Unk_947Listener() {}

static inline Unk_ContactCallbackQueue* Queue()
{
    return reinterpret_cast<Unk_ContactCallbackQueue*>((uint8_t*)&g_16982c0 + 0x520);
}

static inline void CheckJoint(Unk_HkRigidBody* body, bool& queue)
{
    if (auto* joint = sub_08da690(body)) {
        const uint32_t index = GetBodyIndex(joint, body);
        uint8_t* entries;
        __builtin_memcpy(&entries, (uint8_t*)joint + 0x58, 8);
        const uint8_t* entry = entries ? entries + index * size_t(0x60) : nullptr;
        // The original still reads +0x48 for a null array. This overwrites
        // the earlier body's decision, including when the slot is empty.
        void* listener;
        __builtin_memcpy(&listener, entry + 0x48, 8);
        queue = listener != nullptr;
    }
}

static inline uint32_t OwnerBits(const Unk_HkRigidBody* body)
{
    uint32_t bits;
    __builtin_memcpy(&bits, body->pad_00 + 0x18, 4);
    return bits;
}

static inline bool RejectLayer(uint32_t layer, uint32_t other, uint32_t bits,
                               const Unk_HkContactPointEvent* event)
{
    if (!((1ull << layer) & 0xe0) || !((1ull << other) & 0x178a18) || (bits & 0x33) == 1)
        return false;
    if ((bits & 0x13) != 1)
        sub_08e8730(Queue(), event);
    return true;
}

static inline bool BackFace(const Unk_HkCdBody* leaf, const Unk_HkContactPointEvent* event, bool flip)
{
    auto* props = (uint8_t*)event->m_pProperties;
    const uint64_t key = leaf->m_shapeKey;
    __builtin_memcpy(props + 8, &key, 8);
    __m128 normal;
    __builtin_memcpy(&normal, (const uint8_t*)event->m_pContactPoint + 0x10, 16);
    if (flip)
        normal = _mm_xor_ps(normal, _mm_set1_ps(-0.0f));
    if (static_cast<const Unk_HkShape*>(leaf->m_shape)->m_type != 2)
        return false;
    const auto* triangle = static_cast<const Unk_HkTriangleShape*>(leaf->m_shape);
    const __m128 u = _mm_sub_ps(triangle->m_vertices[1], triangle->m_vertices[0]);
    const __m128 v = _mm_sub_ps(triangle->m_vertices[2], triangle->m_vertices[0]);
    const __m128 cross = _mm_sub_ps(
        _mm_mul_ps(_mm_permute_ps(u, 0xc9), _mm_permute_ps(v, 0xd2)),
        _mm_mul_ps(_mm_permute_ps(u, 0xd2), _mm_permute_ps(v, 0xc9)));
    __m128 local;
    sub_0e249b0(&local, leaf->m_motion, &normal);
    return _mm_cvtss_f32(_mm_dp_ps(cross, local, 0x7f)) < 0.0f;
}

// @func 0x00927420
void Unk_947Listener::vf_28(Unk_HkContactPointEvent* event)
{
    const auto* first = event->m_bodies[0];
    const auto* second = event->m_bodies[1];
    Unk_HkRigidBody* bodies[] = {Unk_RootOwner(first), Unk_RootOwner(second)};
    const uint32_t a = bodies[0]->m_collidable.m_filterInfo;
    const uint32_t b = bodies[1]->m_collidable.m_filterInfo;
    const uint32_t x = OwnerBits(bodies[0]), y = OwnerBits(bodies[1]);
    if (((a ^ b) >= 0x100000 && ((a & 63) == 13 || (b & 63) == 13)) ||
        RejectLayer(a & 63, b & 63, y, event) || RejectLayer(b & 63, a & 63, x, event)) {
        event->rejected = 1;
        return;
    }
    const bool jointA = (x & 3) == 2, jointB = (y & 3) == 2;
    if (!g_1525c90[1] && (jointA || jointB)) {
        if (BackFace(jointA ? second : first, event, !jointA)) {
            event->rejected = 1;
            return;
        }
    }
    if (!jointA && !jointB)
        ((uint8_t*)event->m_pProperties)[0x13] |= 0x10;
    bool queue = false;
    for (unsigned i = 0; i < 2; ++i) {
        if (auto* body = sub_0904fa0(bodies[i]))
            sub_090a100(body, bodies[i], bodies[1-i], Unk_ContactCallbackInfo(event, i != 0), &queue);
        else
            CheckJoint(bodies[i], queue);
    }
    if (queue) Queue()->AddAdd(event, false);
}

// @func 0x00927820
void Unk_947Listener::vf_38(const Unk_HkCollisionAddedEvent* event)
{
    Unk_HkRigidBody* bodies[] = {event->m_pCollidableA->GetOwner(), event->m_pCollidableB->GetOwner()};
    bool queue = false;
    for (unsigned i = 0; i < 2; ++i) {
        if (auto* body = sub_0904fa0(bodies[i]))
            sub_090a1b0(body, bodies[i], bodies[1-i], Unk_ContactCallbackInfo(event, i != 0), &queue);
        else
            CheckJoint(bodies[i], queue);
    }
    if (queue) Queue()->AddProcess(event);
}

// @func 0x00927950
void Unk_947Listener::vf_30(const Unk_HkPairRemovedEvent* event)
{
    bool queue = false;
    for (unsigned i = 0; i < 2; ++i) {
        auto* const& self = i ? event->m_pEntityB : event->m_pEntityA;
        auto* const& other = i ? event->m_pEntityA : event->m_pEntityB;
        if (auto* body = sub_0904fa0(self))
            sub_090a5a0(body, self, other, Unk_PairRemovedInfo(event), &queue);
        else
            CheckJoint(self, queue);
    }
    if (queue) Queue()->AddRemove(event);
}


// @func 0x00927a60
void Unk_947Listener::vf_00() {}
