// shared/src/gamelib/ndphys/rigid-body.cpp (TU 935). Reconstructed by phys9.
// RigidBody describes the 0x60 base shared with ndlib. Some game bodies
// extend it. Keep accesses beyond the base explicit pending full layout.
#include <stdio.h>
#include <math.h>
#include "unk/assert.h"
#include "unk/corelib-memory.h"
#include "unk/ndphys.h"
#include "unk/ndlib-util.h"
#include "unk/startup.h"
#include "unk/game-object.h"
#include "unk/mat33.h"
#include "unk/process.h"
#include "unk/game-net.h"
#include "unk/gamelib-script.h"
#include "unk/anim-layer.h"
#include "../../corelib/memory/allocator-heap.h"
// File-local: the original addresses it directly (mov [rip+g]), not through the GOT.
static uint32_t g_16cca68;
// File-local, as above [V 0x90fd24, 0x90fd85, 0x90f9f2]; the asserts name them
// s_rigidBodyQuadTreeNodesUsed and s_quadTreeLLNodesUsed.
static uint64_t g_16cca70;
static uint32_t g_16cca78;
// kQuadTreeLLCacheSize is 1 in the assert at 0x90fd5e; addressed directly, so private to this TU
// [V 0x90fd97..0x90fda4].
static Unk_CastBlock g_16cc980[1];

#define RB_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/ndphys/rigid-body.cpp"

template<class T> static inline T& Field(void* base, size_t offset)
{
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(base) + offset);
}
template<class T> static inline const T& Field(const void* base, size_t offset)
{
    return *reinterpret_cast<const T*>(static_cast<const uint8_t*>(base) + offset);
}

struct Unk_RigidBodyProbeInfo {
    uint8_t pad_00[0x40];
    Unk_HkShape* shape;
    Unk_HkRigidBody* m_pHkBody;
    uint16_t index;
    uint8_t pad_52[14];
};
static inline Unk_RigidBodyProbeInfo*& Probes()
{
    return Field<Unk_RigidBodyProbeInfo*>(g_16cdb20, 0);
}
static_assert(sizeof(Unk_RigidBodyProbeInfo) == 0x60, "probe stride");
static_assert(sizeof(RigidBody) == 0x60, "AllocateHandles stride");
enum { kMaxRigidBodyHandles = 0x2000, kBucketInvalid = 0xff };

static inline uint64_t HandleMask(uint32_t index)
{
    return uint64_t(1) << (index & 63);
}

// @func 0x009033a0
void sub_09033a0()
{
    memset(g_16cdb28, 0, 0x400);
    memset(g_16cdf28, 0, 0x400);
    memset(g_16ccb00, 0, 0xc00);
    memset(g_16cd700, 0, 0x400);

    uint32_t size = uint32_t(sub_0c7d010(0x5b));
    void* memory = sub_0c810b0(size, 128);
    AllocatorHeap heap(NULL);
    heap.sub_0c7ec20(memory, size);
    PushAllocator(reinterpret_cast<Unk_Allocator*>(&heap), "", 0, "");
    Probes() = static_cast<Unk_RigidBodyProbeInfo*>(
        sub_0c810b0(kMaxRigidBodyHandles * sizeof(Unk_RigidBodyProbeInfo), 128));
    for (uint32_t i = 0; i < kMaxRigidBodyHandles; ++i) {
        Probes()[i].index = i;
        Probes()[i].m_pHkBody = NULL;
    }
    PopAllocator();
}

// @func 0x009034c0
void sub_09034c0()
{
}

// @func 0x009034d0
void AllocateHandles(RigidBody* pBody, uint32_t count)
{
    Unk_SpinLockAcquire(&g_16cdb00.m_word);
    g_1759500[0] = NULL;
    uint32_t i;
    for (i = 1; i < Field<uint32_t>(g_1525c90, 8); ++i) {
        if (g_1759500[i])
            continue;
        pBody->m_handleIndex = i;
        g_1759500[i] = pBody;
        // Both long and short handle ids reserve zero.
        if (uint16_t(++g_16cca68) == 0)
            ++g_16cca68;
        pBody->m_handleId = g_16cca68;
        RECON_ASSERT(Field<uint8_t>(pBody, 0x57) != kBucketInvalid,
            "pBody->m_bucket != RigidBody::kBucketInvalid", RB_FILE, "AllocateHandles", 0xd2);
        RECON_ASSERT(!Probes()[pBody->m_handleIndex].m_pHkBody,
            "g_rigidBodyProbeInfo[pBody->m_handleIndex].m_pHkBody == NULL", RB_FILE, "AllocateHandles", 0xd3);
        uint64_t index = pBody->m_handleIndex;
        g_16ccb00[Field<uint8_t>(pBody, 0x57)][index >> 6] |= HandleMask(index);
        if (!--count)
            break;
        ++pBody;
    }
    RECON_ASSERT(i < Field<uint32_t>(g_1525c90, 8),
        "(i < g_gamephys.m_maxNumBodies) && \"Out of RigidBody handles - please increase kMaxRigidBodyHandles!\"",
        RB_FILE, "AllocateHandles", 0xde);
    Unk_SpinLockRelease(&g_16cdb00.m_word);
}

// @func 0x009036e0
void sub_09036e0(uint32_t index, uint64_t bucket)
{
    const uint64_t bit = index;   // Q14: widened first, for (bit >> 3) & 0x1ffffff8 [V]
    g_16ccb00[bucket][bit >> 6] |= HandleMask(index);
}

// @func 0x00903710
void FreeHandle(RigidBody& body)
{
    Unk_SpinLockAcquire(&g_16cdb00.m_word);
    RECON_ASSERT(body.m_handleId != 0, "body.m_handleId != kInvalidId", RB_FILE, "FreeHandle", 0xe7);
    RECON_ASSERT(body.m_handleIndex > 0 && body.m_handleIndex < kMaxRigidBodyHandles,
        "body.m_handleIndex > 0 && body.m_handleIndex < kMaxRigidBodyHandles", RB_FILE, "FreeHandle", 0xe8);
    RECON_ASSERT(!Probes()[body.m_handleIndex].m_pHkBody,
        "g_rigidBodyProbeInfo[body.m_handleIndex].m_pHkBody == NULL", RB_FILE, "FreeHandle", 0xe9);
    uint16_t index = body.m_handleIndex;
    g_1759500[index] = NULL;
    g_16cd700[index >> 6] &= ~HandleMask(index);
    sub_0a6c590(&body, kBucketInvalid);
    body.m_handleIndex = 0;
    body.m_handleId = 0;
    Unk_SpinLockRelease(&g_16cdb00.m_word);
}

// @func 0x009038b0
void RelocateHandle(RigidBody& body, ptrdiff_t delta, const void* lo, const void* hi)
{
    uint16_t handleIndex = body.m_handleIndex;
    RECON_ASSERT(body.m_handleId != 0, "body.m_handleId != RigidBodyHandle::kInvalidId",
        RB_FILE, "RelocateHandle", 0xf9);
    RECON_ASSERT(handleIndex > 0 && handleIndex < kMaxRigidBodyHandles,
        "handleIndex > 0 && handleIndex < kMaxRigidBodyHandles", RB_FILE, "RelocateHandle", 0xfa);
    RECON_ASSERT(g_1759500[handleIndex] == &body, "s_apRigidBody[handleIndex] == &body",
        RB_FILE, "RelocateHandle", 0xfb);
    RigidBody*& slot = g_1759500[handleIndex];
    if (slot < hi && slot >= lo && slot)
        slot = reinterpret_cast<RigidBody*>(reinterpret_cast<char*>(slot) + delta);
}

void sub_0903a20(uint32_t index, uint64_t bucket);

// @func 0x009039c0
void sub_09039c0(uint32_t index, uint8_t before, uint8_t after)
{
    if (before != kBucketInvalid)
        sub_0903a20(index, before);
    if (after != kBucketInvalid)
        sub_09036e0(index, after);
}

// @func 0x00903a20
void sub_0903a20(uint32_t index, uint64_t bucket)
{
    const uint64_t bit = index;   // Q14: widened first, for (bit >> 3) & 0x1ffffff8 [V]
    g_16ccb00[bucket][bit >> 6] &= ~HandleMask(index);
}

// @func 0x00903a50
uint32_t sub_0903a50()
{
    return g_16cca68;
}

static inline bool ValidSlot(int32_t index)
{
    const RigidBody* body = g_1759500[index];
    return body && body->m_handleIndex == index && body->m_handleId;
}

// @func 0x00903a60
void sub_0903a60(int32_t* it, bool begin)
{
    if (begin) {
        *it = 0;
        // Q14: ValidSlot written out with a 64-bit index kept beside *it [V 0x903a8d].
        for (int64_t i = 0; i < kMaxRigidBodyHandles; *it = (int32_t)++i) {
            const RigidBody* body = g_1759500[i];
            if (body && body->m_handleIndex == i && body->m_handleId)
                break;
        }
    } else {
        *it = kMaxRigidBodyHandles;
    }
}

// @func 0x00903ab0
void sub_0903ab0(int32_t* it)
{
    if (*it < kMaxRigidBodyHandles)
        do { ++*it; } while (*it < kMaxRigidBodyHandles && !ValidSlot(*it));
}

// @func 0x00903b10
RigidBody* sub_0903b10(const int32_t* it)
{
    return uint32_t(*it) < kMaxRigidBodyHandles ? g_1759500[*it] : NULL;
}

// @func 0x00903b30
void sub_0903b30(int32_t* it)
{
    if (*it >= 0)
        do { --*it; } while (*it >= 0 && !ValidSlot(*it));
}

static inline uint32_t BodyKind(const RigidBody* body)
{
    return (Field<uint32_t>(body, 0xac) >> 13) & 7;
}
static inline Unk_HkRigidBody* Entity(const RigidBody* body)
{
    return Field<Unk_HkRigidBody*>(body, 0x40);
}
static inline NdGameObject* Owner(const RigidBody* body)
{
    const Unk_ProcessHandle& h = Field<Unk_ProcessHandle>(body, 0x88);
    return reinterpret_cast<NdGameObject*>(Unk_ProcessFromHandle(h.m_pRec, h.m_id));
}

// @func 0x00907650
uint32_t sub_0907650(const RigidBody* body)
{
    return BodyKind(body) == 2 ? Field<uint32_t>(Field<void*>(body, 0xe8), 0x30) : 0;
}

// @func 0x00907670
uint32_t sub_0907670(const RigidBody* body)
{
    return BodyKind(body) == 2 ? Field<uint32_t>(Field<void*>(body, 0xe8), 0x34) : 0;
}

// @func 0x00907690
void* sub_0907690(RigidBody* body)
{
    return Field<void*>(body, 0xe0);
}

// @func 0x009076a0
void sub_09076a0(RigidBody* body, int32_t value)
{
    sub_0a6c590(body, value < 4 ? 0 : value == 4 ? 1 : 2);
}

// @func 0x009076c0
void SetSavedQualityType(RigidBody* body, uint16_t quality)
{
    if (Entity(body)) {
        RECON_ASSERT(!Field<void*>(Entity(body), 0x10), "!m_pHkBody->isAddedToWorld()",
            RB_FILE, "SetSavedQualityType", 0x5eb);
        Field<uint16_t>(Entity(body), 0x280) = quality;
    }
}

template<class Fn> static inline Fn Slot(void* object, size_t offset)
{
    return Field<Fn*>(object, 0)[offset / 8];
}
typedef void (*ShapeBoundsFn)(void*, const Unk_HkTransform*, float, Unk_HkAabb*);

// @func 0x00907730
bool sub_0907730(const RigidBody* body, Unk_Vec4* min, Unk_Vec4* max, const Locator* frame)
{
    if (!sub_08e4250() || !Entity(body))
        return false;
    Unk_HkTransform transform;
    transform.m_translation = UnkQ_InvRotate(frame->m_rot.m, _mm_sub_ps(body->m_loc.m_pos.m, frame->m_pos.m));
    __m128 rotation = UnkQ_Mul(UnkQ_Conj(frame->m_rot.m), body->m_loc.m_rot.m);
    sub_0e20300(transform.m_col, &rotation);

    Unk_HkAabb box;
    sub_08e4320();
    void* shape = Field<void*>(Entity(body), 0x20);
    Slot<ShapeBoundsFn>(shape, 0x28)(shape, &transform, 0.0f, &box);
    sub_08e43c0();
    min->m = _mm_min_ps(min->m, box.m_min);
    max->m = _mm_max_ps(max->m, box.m_max);
    return true;
}

// @func 0x009078b0
Locator sub_09078b0(const RigidBody* body)
{
    return Field<Locator>(body, 0x60);
}

static inline __m128 Cross(__m128 a, __m128 b)
{
    return _mm_sub_ps(_mm_mul_ps(_mm_permute_ps(a, 0xc9), _mm_permute_ps(b, 0xd2)),
                      _mm_mul_ps(_mm_permute_ps(a, 0xd2), _mm_permute_ps(b, 0xc9)));
}

// Inverse world-space transform. This path uses dot products and the library
// half constant, unlike the locator operations in 0x907730.
static inline Unk_HkQTransform RelativeTransform(const Locator& loc,
    const Unk_HkQTransform& ws = g_16982c0.m_ws.m_qTrans)
{
    __m128 q = ws.m_rotation;
    __m128 p = _mm_sub_ps(loc.m_pos.m, ws.m_translation);
    __m128 r = loc.m_rot.m;
    __m128 scale = _mm_add_ps(_mm_xor_ps(g_1c06690[16], _mm_set1_ps(-0.0f)), UnkV_Splat3(_mm_mul_ps(q, q)));
    __m128 t = _mm_add_ps(_mm_mul_ps(q, _mm_dp_ps(q, p, 0x7f)), _mm_mul_ps(p, scale));
    t = _mm_add_ps(_mm_mul_ps(UnkV_Splat3(q), Cross(p, q)), t);
    __m128 v = _mm_sub_ps(_mm_add_ps(_mm_mul_ps(r, UnkV_Splat3(q)), Cross(r, q)),
                          _mm_mul_ps(UnkV_Splat3(r), q));
    Unk_HkQTransform result;
    result.m_rotation = _mm_blend_ps(v, _mm_dp_ps(q, r, 0xff), 8);
    result.m_translation = _mm_add_ps(t, t);
    return result;
}

static inline Unk_HkAabb LocalBounds(const RigidBody* body)
{
    Unk_HkQTransform relative = RelativeTransform(body->m_loc);
    Unk_HkAabb box;
    sub_08e4320();
    void* shape = Field<void*>(Entity(body), 0x20);
    ShapeBoundsFn bounds = Slot<ShapeBoundsFn>(shape, 0x28);
    Unk_HkTransform transform;
    transform.m_translation = relative.m_translation;
    sub_0e20300(transform.m_col, &relative.m_rotation);
    bounds(shape, &transform, 0.0f, &box);
    sub_08e43c0();
    return box;
}

// @func 0x009078d0
void sub_09078d0(const RigidBody* body, Unk_HkAabb* out)
{
    if (!Entity(body)) {
        memset(out, 0, sizeof(*out));
    } else if (g_16982c0.m_ws.field_81) {
        *out = LocalBounds(body);
    } else {
        Unk_HkAabb box;
        sub_08e4320();
        void* broadPhase = Field<void*>(g_16982c0.m_pWorld, 0x88);
        typedef void (*BoundsFn)(void*, const void*, Unk_HkAabb*);
        Slot<BoundsFn>(broadPhase, 0x88)(broadPhase, reinterpret_cast<char*>(Entity(body)) + 0x44, &box);
        sub_08e43c0();
        *out = box;
    }
}

// @func 0x00907aa0
void sub_0907aa0(const RigidBody* body, Unk_HkAabb* out)
{
    if (Entity(body))
        *out = LocalBounds(body);
    else
        memset(out, 0, sizeof(*out));
}

struct Unk_935Joint {
    int32_t index;
    uint8_t pad_04[0x2c];
};
struct Unk_935JointList {
    uint8_t pad_00[0x18];
    Unk_935Joint* joints;
    uint32_t count;
};

static inline Unk_935JointList* JointList(const RigidBody* body)
{
    void* breakable = Field<void*>(Entity(body), 0xe8);
    return Field<Unk_935JointList*>(Field<void*>(breakable, 0x18), 0x70);
}

// @func 0x00907c10
int32_t sub_0907c10(const RigidBody* body)
{
    switch (BodyKind(body)) {
    case 3:
        return Entity(body) ? JointList(body)->joints[0].index : -1;
    case 2:
        return Field<uint16_t>(body, 0xf4);
    default: {
        void* data = Field<void*>(body, 0xe8);
        return data ? Field<int32_t>(data, 0x20) : -1;
    }
    }
}

// @func 0x00907c70
uint32_t sub_0907c70(const RigidBody* body)
{
    NdGameObject* owner = Owner(body);
    if (!owner)
        return 0;
    int32_t index = sub_0907c10(body);
    if (index < 0)
        return 0;
    return Field<uint32_t>(Field<void*>(sub_07dcab0(owner), 0x58), size_t(index) * 16);
}

// @func 0x00907d80
uint32_t sub_0907d80(const RigidBody* body)
{
    if (BodyKind(body) == 2)
        return 1;
    if (BodyKind(body) == 3)
        return Entity(body) ? JointList(body)->count : 0;
    void* data = Field<void*>(body, 0xe8);
    return data && Field<int32_t>(data, 0x20) >= 0;
}

// @func 0x00907de0
void sub_0907de0(const RigidBody* body, int32_t* indices)
{
    if (BodyKind(body) == 2) {
        *indices = Field<uint16_t>(body, 0xf4);
    } else if (BodyKind(body) == 3) {
        if (Entity(body)) {
            const Unk_935JointList* list = JointList(body);
            for (uint32_t i = 0; i < list->count; ++i)
                indices[i] = list->joints[i].index;
        }
    } else {
        void* data = Field<void*>(body, 0xe8);
        if (data && Field<int32_t>(data, 0x20) >= 0)
            *indices = Field<int32_t>(data, 0x20);
    }
}

// @func 0x00907e60
void sub_0907e60(RigidBody* body, float value)
{
    Field<float>(body, 0x100) = value;
    if (Unk_HkRigidBody* entity = Entity(body)) {
        uint32_t flags = uint32_t(Field<uint64_t>(entity, 0x18));
        if (!(flags & 0x10))
            flags = (flags & ~0x20u) | ((value == 0.0f) << 5);
        Field<uint64_t>(entity, 0x18) = flags;
    }
}

// @func 0x00907ea0
bool sub_0907ea0(const RigidBody* body)
{
    return Entity(body) && (Field<uint8_t>(Entity(body), 0x18) & 0x10);
}

// @func 0x00907ec0
void sub_0907ec0(RigidBody* body, bool enable)
{
    if (Unk_HkRigidBody* entity = Entity(body)) {
        uint64_t& flags = Field<uint64_t>(entity, 0x18);
        flags = (flags & 0xffffffcfu) | (enable << 4) |
                ((!enable && Field<float>(body, 0x100) == 0.0f) << 5);
    }
}

static inline Unk_RigidBodyData* Data(RigidBody* body)
{
    return reinterpret_cast<Unk_RigidBodyData*>(body);
}

static inline bool PendingSync(RigidBody* body)
{
    if (!Entity(body) || (Field<uint32_t>(body, 0xac) & 0x800))
        return false;
    int32_t motion = sub_08e97a0(Data(body));
    uint32_t flags = Field<uint32_t>(body, 0xac);
    if ((flags & 0x18) || motion != int32_t((flags >> 16) & 3))
        return true;
    switch (motion) {
    case 1: return (flags & 2) != 0;
    case 2: return !(Data(body)->field_56 & 1) || (flags & 2);
    case 3: return (flags & 0x26) != 0;
    default: return false;
    }
}

// @func 0x00909190
void sub_0909190(RigidBody* body)
{
    if (body->m_handleIndex) {
        bool pending = PendingSync(body);
        if (Data(body)->field_ac_b0) {
            sub_08e9790(body);
            sub_08e9780(body);
        }
        uint16_t index = body->m_handleIndex;
        if (pending)
            g_16cd700[index >> 6] |= HandleMask(index);
        else
            g_16cd700[index >> 6] &= ~HandleMask(index);
    }
    Verify(body);
}

// @func 0x00909270
void sub_0909270(RigidBody* body, bool enable)
{
    sub_08e9780(body);
    uint32_t& flags = Field<uint32_t>(body, 0xac);
    flags = (enable << 23) | (flags & ~0x800000u);
    if (Unk_PhysFx* fx = Field<Unk_PhysFx*>(body, 0x48))
        sub_0931150(fx, enable);
    sub_08e9790(body);
}

// @func 0x009094f0
void sub_09094f0(RigidBody* body, bool enable)
{
    uint32_t flags = Field<uint32_t>(body, 0xac);
    if (((flags >> 9) & 1) == enable)
        return;
    Field<uint32_t>(body, 0xac) = (flags & ~0x200u) | (enable << 9);
    Unk_HkRigidBody* entity = Entity(body);
    if (entity && !(flags & 0x40) && Field<void*>(entity, 0x10))
        Field<uint16_t>(entity, 0xf6) = 0;
}

// @func 0x00909540
int32_t sub_0909540(void* body)
{
    Unk_RigidBodyData* data = static_cast<Unk_RigidBodyData*>(body);
    int32_t current = sub_08e97a0(data);
    int32_t target = data->field_ac_16;
    // Q14: result kept in `current`, for the select order.
    if (target != current)
        current = target ? target | 4 : target;
    return current;
}

// @func 0x00909570
void sub_0909570(RigidBody* body, float a, float b)
{
    sub_08e9780(body);
    if (Field<float>(body, 0xa4) != a || Field<float>(body, 0xa8) != b) {
        Field<float>(body, 0xa4) = a;
        Field<float>(body, 0xa8) = b;
        Data(body)->field_ac_b3 = 1;
        sub_0909190(body);
    }
    sub_08e9790(body);
}

// @func 0x009095e0
uint32_t sub_09095e0(const RigidBody* body)
{
    NdGameObject* owner = Owner(body);
    return owner ? sub_07e53d0(owner) : 0;
}

// @func 0x00909670
void sub_0909670(RigidBody* body, uint32_t layer)
{
    if (Data(body)->m_layer != layer) {
        sub_08e9780(body);
        Data(body)->field_ac_b4 = 1;
        Data(body)->m_layer = layer;
        sub_0909190(body);
        sub_08e9790(body);
    }
}

// @func 0x009096c0
uint32_t sub_09096c0(const RigidBody* body)
{
    const void* node = Field<void*>(body, 0xf8);
    if (!node)
        return 0;
    uint8_t bits = Field<uint8_t>(node, 0x20);
    return (BodyKind(body) == 3 ? bits : bits >> 2) & 0xf;
}

// @func 0x00909710
void sub_0909710(RigidBody* body, bool enable)
{
    uint32_t& flags = Field<uint32_t>(body, 0xac);
    flags = (enable << 6) | (flags & ~0x40u);
}

// @func 0x00909730
bool sub_0909730(const RigidBody* body)
{
    return (Field<uint8_t>(body, 0xac) & 0x40) != 0;
}

// @func 0x00909740
bool sub_0909740()
{
    return false;
}

static inline Unk_HkShape* Shape(const RigidBody* body)
{
    return Field<Unk_HkShape*>(Entity(body), 0x20);
}

// @func 0x00909750
void* sub_0909750(void* p)
{
    RigidBody* body = static_cast<RigidBody*>(p);
    uint64_t value = 0;
    if (Entity(body)) {
        bool inWorld = Field<void*>(Entity(body), 0x10) != NULL;
        if (inWorld)
            sub_08e4320();
        sub_0928c60(Shape(body), &value);
        if (inWorld)
            sub_08e43c0();
    }
    return reinterpret_cast<void*>(value);
}

// @func 0x009097b0
void sub_09097b0(RigidBody* body, uint64_t value)
{
    if (Entity(body)) {
        bool inWorld = Field<void*>(Entity(body), 0x10) != NULL;
        if (inWorld)
            sub_08e3df0();
        Field<uint64_t>(Shape(body), 0x10) = value;
        if (inWorld)
            sub_08e40f0();
    }
}

// @func 0x00909800
void sub_0909800(RigidBody* body, uint64_t mask)
{
    if (Entity(body)) {
        uint64_t value = 0;
        bool inWorld = Field<void*>(Entity(body), 0x10) != NULL;
        if (inWorld)
            sub_08e3df0();
        sub_0928c60(Shape(body), &value);
        Field<uint64_t>(Shape(body), 0x10) = value | mask;
        if (inWorld)
            sub_08e40f0();
    }
}

// @func 0x00909880
void sub_0909880(RigidBody* body)
{
    Data(body)->field_ac_b26 = 1;
}

// Uninitialised storage for a handle that 0xa6dec0 / 0xa6df60 fills: the callers never clear it
// first.  INFERRED form (as in phys-fx.cpp).
struct Unk_RawHandle
{
    RigidBody* m_pBody;
    uint32_t   m_id;
};

// @func 0x00909890
void sub_0909890(RigidBody* body, RigidBody* platform)
{
    // Q14: raw handle storage, because the original does not clear it before the call.
    Unk_RawHandle h;
    sub_0a6dec0((RigidBodyHandle*)&h, platform);
    RigidBodyHandle& dest = Field<RigidBodyHandle>(body, 0x108);
    dest.m_id = h.m_id;
    dest.m_pBody = h.m_pBody;
    if (!platform)
        sub_0a6c7a0(body, NULL);
}

// @func 0x0090ad80
void sub_090ad80(RigidBody* body)
{
    if (Field<uint32_t>(body, 0xac) & 0x800)
        return;
    Owner(body);
    sub_08e9780(body);
    Field<uint32_t>(body, 0xac) |= 0x8000800;
    sub_0909190(body);
    sub_08e9790(body);
    sub_0908d70(body, 0);
    g_16c4980.m_bodies[g_16c4980.m_numBodies++] = body;
}

// @func 0x0090bd60
void sub_090bd60(RigidBody* body, bool enable)
{
    Unk_HkRigidBody* entity = Entity(body);
    if (entity && BodyKind(body) == 3 && Field<void*>(entity, 0x10))
        sub_0912880(Field<Unk_HkBreakableBody*>(entity, 0xe8), enable);
}

// @func 0x0090ee40
void Verify(const RigidBody* body)
{
    if (!Entity(body))
        return;
    if (!g_16cca6c) {
        // Cache the low word of the vtable pointer left after destruction.
        alignas(128) uint8_t motion[0x180];
        __m128 pos = _mm_setzero_ps();
        __m128 rot = _mm_set_ps(1, 0, 0, 0);
        sub_0f6e0f0(motion, &pos, &rot);
        RECON_ASSERT(Field<uint16_t>(motion, 0xa) == 1, "newMotion->getReferenceCount() == 1",
            RB_FILE, "Verify", 0xf92);
        Slot<void (*)(void*)>(motion, 0)(motion);
        g_16cca6c = Field<uint32_t>(motion, 0);
    }
    if (Field<uint32_t>(Entity(body), 0x150) == g_16cca6c)
        HavokDumpLog("[GOT BAD VPTR]", reinterpret_cast<char*>(Entity(body)) + 0x150);
}

// @func 0x0090ef30
void sub_090ef30()
{
    for (uint32_t i = 0; i < g_16bc980.m_numEntities; ++i) {
        if (!sub_0f69160(g_16bc980.m_entities[i]))
            sub_0f69180(g_16bc980.m_entities[i]);
    }
    g_16bc980.m_numEntities = 0;
}

// @func 0x0090ef90
void sub_090ef90()
{
    if (g_16c4980.m_numBodies) {
        Unk_CompositeBodyData* composites[4096];
        uint32_t count = 0;
        for (uint32_t i = 0; i < g_16c4980.m_numBodies; ++i)
            ApplyMotionType(g_16c4980.m_bodies[i], composites, &count);
        g_16c4980.m_numBodies = 0;
        for (uint32_t i = 0; i < count; ++i)
            sub_091d330(composites[i]);
    }
}

// @func 0x0090f040
void sub_090f040(RigidBody* body)
{
    sub_08e9780(body);
    sub_0909190(body);
    sub_08e9790(body);
}

// @func 0x0090f070
bool sub_090f070(void* p)
{
    const uint64_t index = static_cast<RigidBody*>(p)->m_handleIndex;
    return index && (g_16cd700[index >> 6] & HandleMask(index));
}

// @func 0x0090f0a0
bool sub_090f0a0()
{
    return true;
}

// @func 0x0090f0b0
void sub_090f0b0()
{
}

// @func 0x0090f0c0
void sub_090f0c0(uint32_t bucket)
{
    sub_090f0e0(&bucket, 1);
}

static inline bool RefFlag(const RigidBody* body)
{
    return (Field<uint8_t>(body, 0x104) & 4) != 0;
}

// @func 0x0090a7e0
void sub_090a7e0(RigidBody* body)
{
    if (!sub_0909730(body))
        Field<uint16_t>(Entity(body), 0xf6) = 0;
}

// @func 0x0090a7b0
void sub_090a7b0(RigidBody* body)
{
    Field<uint8_t>(body, 0x104) &= ~4;
    if (Entity(body)) {
        Field<uint16_t>(Entity(body), 0x282) = 0x3f80;
        sub_090a7e0(body);
    }
}

struct Unk_935Array {
    void* data;
    uint32_t size;
    uint32_t capacity;

    void Release(uint32_t stride)
    {
        size = 0;
        if (!(capacity & 0x80000000u))
            g_1c06680.m_vptr->vf_28(&g_1c06680, data, (capacity & 0x3fffffffu) * stride);
    }
};

static inline RigidBody* TaggedBody(Unk_HkRigidBody* entity)
{
    uint32_t tag = Field<uint32_t>(entity, 0x18);
    if ((tag & 3) != 1)
        return NULL;
    Unk_RawHandle h;
    sub_0a6df60((RigidBodyHandle*)&h, (tag >> 6) & 0x3fff);
    return ((RigidBodyHandle*)&h)->ToBody();
}

static inline bool CloseContact(void* data)
{
    void* atom = Field<void*>(data, 0x40);
    uint16_t count = Field<uint16_t>(atom, 4);
    uint8_t* map = Field<uint8_t*>(data, 0x18);
    for (uint32_t i = 0; i < count; ++i) {
        int32_t index = Field<int32_t>(data, 0x20);
        while (index > 0 && map[index - 1] != i)
            --index;
        uint8_t point = map[uint16_t(index - 1)];
        if (Field<float>(atom, 0x30 + point * 32 + 0x1c) < 0.01f)
            return true;
    }
    return false;
}

// @func 0x0090a800
void GetRefTouched(RigidBody* body, RigidBody** touched, uint32_t* numRefTouched)
{
    uint32_t count = sub_0f69b10(Entity(body));
    void** constraints = static_cast<void**>(__builtin_alloca(count * sizeof(void*) + 16));
    Unk_935Array list = {constraints, 0, count | 0x80000000u};
    sub_0f69ba0(Entity(body), &list);
    for (uint32_t i = 0; i < count; ++i) {
        void* c = constraints[i];
        Unk_HkRigidBody* other = reinterpret_cast<Unk_HkRigidBody*>(
            Field<uintptr_t>(c, 0x28) ^ Field<uintptr_t>(c, 0x30) ^ reinterpret_cast<uintptr_t>(Entity(body)));
        RigidBody* next = NULL;
        if (other && uint8_t(Field<uint8_t>(other, 0x15c) | 1) != 5)
            next = TaggedBody(other);
        bool contact = false;
        if (next && RefFlag(next)) {
            void* data = Field<void*>(constraints[i], 0x18);
            contact = Slot<int (*)(void*)>(data, 0x60)(data) == 11;
            if (contact && !CloseContact(Field<void*>(constraints[i], 0x18)))
                continue;
        } else {
            next = NULL;
        }
        c = constraints[i];
        sub_0f5c720(c, Field<void*>(c, 0x10));
        if (next) {
            sub_090a7b0(next);
            if (contact) {
                RECON_ASSERT(*numRefTouched < 256, "numRefTouched < kListMaxNumTouched",
                    RB_FILE, "GetRefTouched", 0xa64);
            } else {
                RECON_ASSERT(*numRefTouched < 256, "numRefTouched < kListMaxNumTouched",
                    RB_FILE, "GetRefTouched", 0xa6e);
            }
            touched[(*numRefTouched)++] = next;
        }
    }
    list.Release(8);
}

// @func 0x00903d50
void sub_0903d50(RigidBody* body)
{
    sub_090a7b0(body);
    if (!Entity(body))
        return;
    RigidBody* listA[256];
    RigidBody* listB[256];
    uint32_t count = 0;
    GetRefTouched(body, listA, &count);
    for (uint32_t pass = 0; count; ++pass) {
        RigidBody** src = (pass & 1) == 0 ? listA : listB;
        RigidBody** dst = (pass & 1) == 0 ? listB : listA;
        uint32_t next = 0;
        for (uint32_t i = 0; i < count; ++i)
            GetRefTouched(src[i], dst, &next);
        count = next;
    }
}

// @func 0x0090aba0
void sub_090aba0(RigidBody* body)
{
    if (RefFlag(body)) {
        sub_08e3df0();
        sub_0903d50(body);
        sub_08e40f0();
    }
}

// @func 0x0090ab60
void sub_090ab60(RigidBody* body)
{
    if (uint32_t(sub_08e97a0(Data(body))) + 1 < 2)
        Field<uint8_t>(body, 0xad) |= 0x10;
    else {
        sub_090aba0(body);
        sub_0f69180(Entity(body));
    }
}

static inline void* ContactManager(Unk_HkRigidBody* self, Unk_HkRigidBody* other)
{
    void* pair = sub_0f29100(&self->m_collidable, &other->m_collidable);
    if (pair) {
        void* manager = Field<void*>(pair, 8);
        if (manager && !Field<uint32_t>(manager, 0xc))
            return manager;
    }
    return NULL;
}
static inline bool Moving(Unk_HkRigidBody* entity)
{
    switch (Field<uint8_t>(entity, 0x15c)) {
    case 5: return false;
    case 4: {
        __m128 linear = Field<__m128>(entity, 0x230);
        __m128 angular = Field<__m128>(entity, 0x240);
        return _mm_cvtss_f32(_mm_dp_ps(linear, linear, 0x7f)) > 0.0f ||
               _mm_cvtss_f32(_mm_dp_ps(angular, angular, 0x7f)) > 0.0f;
    }
    default: {
        RigidBody* body = TaggedBody(entity);
        return !body || !RefFlag(body);
    }
    }
}

// @func 0x00909ef0
void sub_0909ef0(RigidBody* body, Unk_HkRigidBody* self, Unk_HkRigidBody* other, const void* point)
{
    if (!RefFlag(body) || uint8_t(Field<uint8_t>(self, 0x15c) | 1) == 5)
        return;
    if (Moving(other) && Field<float>(point, 0x1c) <= 0.01f) {
        sub_0903d50(body);
    } else if (void* manager = ContactManager(self, other)) {
        void* world = Field<void*>(self, 0x128);
        sub_0f5c6b0(Slot<void* (*)(void*)>(manager, 0x88)(manager), world);
    }
}

static inline void* Listener(RigidBody* body)
{
    return Field<void*>(body, 0x80);
}
static inline Unk_PhysFx* Effects(RigidBody* body)
{
    return Field<Unk_PhysFx*>(body, 0x48);
}
typedef void (*ContactFn)(void*, RigidBody*, Unk_HkRigidBody*, Unk_HkRigidBody*, const Unk_ContactCallbackInfo&);

// @func 0x0090a100
void sub_090a100(RigidBody* body, Unk_HkRigidBody*, Unk_HkRigidBody*, const Unk_ContactCallbackInfo&, bool* replay)
{
    if (Listener(body) || Effects(body) || RefFlag(body))
        *replay = true;
}

// @func 0x0090a120
void sub_090a120(RigidBody* body, Unk_HkRigidBody* self, Unk_HkRigidBody* other, const Unk_ContactCallbackInfo& info)
{
    sub_0909ef0(body, self, other, Field<void*>(info.m_pEvent, 0x20));
    if (!RefFlag(body) || uint8_t(Field<uint8_t>(self, 0x15c) | 1) == 5) {
        if (void* listener = Listener(body))
            Slot<ContactFn>(listener, 0x18)(listener, body, self, other, info);
    }
    if (Effects(body))
        sub_09336b0(Effects(body), body, self, other, info);
}

// @func 0x0090a1b0
void sub_090a1b0(RigidBody* body, Unk_HkRigidBody*, Unk_HkRigidBody*, const Unk_ContactCallbackInfo&, bool* replay)
{
    if (Listener(body) || Effects(body) || RefFlag(body))
        *replay = true;
}

static inline void ContactIds(void* manager, Unk_935Array* ids)
{
    Slot<void (*)(void*, Unk_935Array*)>(manager, 0x68)(manager, ids);
}

// @func 0x0090a5a0
void sub_090a5a0(RigidBody* body, Unk_HkRigidBody*, Unk_HkRigidBody*, const Unk_PairRemovedInfo& info, bool* replay)
{
    if (Listener(body) || Effects(body)) {
        *replay = true;
    } else if (RefFlag(body)) {
        Unk_935Array ids;   // Q14: set by member, not from a constant image [V 0x90a5d0]
        ids.data = NULL;
        ids.size = 0;
        ids.capacity = 0x80000000u;
        ContactIds(Field<void*>(info.m_pEvent, 0x28), &ids);
        if (ids.size == 1)
            *replay = true;
        ids.Release(2);
    }
}

// @func 0x0090a640
void sub_090a640(RigidBody* body, Unk_HkRigidBody* self, Unk_HkRigidBody* other, const Unk_PairRemovedInfo& info)
{
    if (RefFlag(body) && Field<void*>(info.m_pEvent, 0x28)) {
        if (void* manager = ContactManager(self, other)) {
            Unk_935Array ids;   // Q14: set by member, as in 0x90a5a0
            ids.data = NULL;
            ids.size = 0;
            ids.capacity = 0x80000000u;
            ContactIds(manager, &ids);
            if (!ids.size) {
                void* world = Field<void*>(self, 0x128);
                sub_0f8ee70(Slot<void* (*)(void*)>(manager, 0x88)(manager), world, 30);
            }
            ids.Release(2);
        }
    }
    typedef void (*RemovedFn)(void*, RigidBody*, Unk_HkRigidBody*, Unk_HkRigidBody*, const Unk_PairRemovedInfo&);
    if (void* listener = Listener(body))
        Slot<RemovedFn>(listener, 0x28)(listener, body, self, other, info);
    if (Effects(body))
        sub_0933d40(Effects(body), body, self, other, info);
}

// @func 0x0090a770
bool sub_090a770(RigidBody*, Unk_HkRigidBody*, Unk_HkRigidBody*, const Unk_ContactCallbackInfo&, bool* replay)
{
    *replay = true;
    return true;
}

// @func 0x0090a780
bool sub_090a780(RigidBody* body, Unk_HkRigidBody* self, Unk_HkRigidBody* other, const Unk_ContactCallbackInfo& info)
{
    typedef bool (*CheckFn)(void*, RigidBody*, Unk_HkRigidBody*, Unk_HkRigidBody*, const Unk_ContactCallbackInfo&);
    void* listener = Listener(body);
    return !listener || Slot<CheckFn>(listener, 0x30)(listener, body, self, other, info);
}

// @func 0x0090b2e0
bool sub_090b2e0(const RigidBody* body)
{
    return Entity(body) && !sub_0f69160(Entity(body));
}

// @func 0x0090b300
bool sub_090b300(const RigidBody* body)
{
    if (!sub_08e4250() || !Entity(body))
        return false;
    switch (Field<uint8_t>(Shape(body), 0xc)) {
    case 5:
    case 8:
        return true;
    }
    return false;
}

// @func 0x0090bc20
float sub_090bc20(const RigidBody* body)
{
    return Entity(body) ? Field<float>(Entity(body), 0xd0) : 0.0f;
}

// @func 0x0090bc40
void SetRestitution(RigidBody* body, float newRestitution)
{
    if (Entity(body)) {
        RECON_ASSERT(newRestitution >= 0.0f && newRestitution <= 1.0f,
            "newRestitution >= 0.0f && newRestitution <= 1.0f", RB_FILE, "SetRestitution", 0xb9c);
        sub_0f6b5f0(Entity(body), newRestitution);
    }
}

// @func 0x0090bcc0
void sub_090bcc0(RigidBody* body)
{
    Unk_HkRigidBody* entity = Entity(body);
    if (!entity)
        return;
    void* shape = Shape(body);
    float old = Field<float>(entity, 0x88);
    Unk_HkAabb box;
    const Unk_HkTransform* identity = reinterpret_cast<const Unk_HkTransform*>(&g_1c06690[26]);
    Slot<ShapeBoundsFn>(shape, 0x28)(shape, identity, 0.0f, &box);
    __m128 extent = _mm_sub_ps(box.m_max, box.m_min);
    __m128 shortest = _mm_min_ss(_mm_min_ss(extent, UnkV_Splat1(extent)), UnkV_Splat2(extent));
    float size = _mm_cvtss_f32(shortest);
    float scaled = size * 0.2f;
    float limit = size < 0.5f ? scaled + scaled : 0.2f;
    Field<float>(entity, 0x88) = old < limit ? old : limit;
}

// 0xe24c70 rotates a single vector. Only the first vector of each
// Unk_HkQTransform is read or written by this library entry.
static inline __m128 GameDirection(__m128 v)
{
    Unk_HkQTransform input, output;
    input.m_rotation = v;
    output.sub_0e24c70(g_16982c0.m_ws.m_qTrans, input);
    return output.m_rotation;
}

static inline void ReadVelocities(RigidBody* body)
{
    sub_08e4320();
    Unk_HkRigidBody* e = Entity(body);
    __m128 position = e->field_1a0;
    __m128 linear = Field<__m128>(e, 0x230);
    __m128 angular = Field<__m128>(e, 0x240);
    sub_08e43c0();
    const Unk_HavokWorldSpace& ws = g_16982c0.m_ws;
    linear = _mm_add_ps(GameDirection(linear), ws.field_60);
    linear = _mm_add_ps(Cross(ws.field_70, GameDirection(position)), linear);
    angular = _mm_add_ps(GameDirection(angular), ws.field_70);
    memcpy(Data(body)->field_bc, &linear, 12);
    memcpy(Data(body)->field_b0, &angular, 12);
}

// @func 0x00903e50
void sub_0903e50(RigidBody* body, const Unk_Vec4* impulse, const Unk_Vec4* torque)
{
    if (g_16ce941)
        return;
    if (!Data(body)->field_ac_b2 && sub_08e97a0(Data(body)))
        ReadVelocities(body);

    __m128 force = impulse->m;
    float inverseMass = sub_0a6cba0(body);
    for (int i = 0; i < 3; ++i)
        Data(body)->field_bc[i] += inverseMass * force[i];

    Unk_Mat33 inertia = sub_0a6ca80(body);
    __m128 moment = torque->m;
    for (int i = 0; i < 3; ++i) {
        const float* row = inertia.m[i];
        Data(body)->field_b0[i] += moment[0] * row[0] + moment[1] * row[1] + moment[2] * row[2];
    }
    Data(body)->field_ac_b2 = 1;
    sub_0909190(body);
}

struct Unk_935Impulses {
    struct Entry {
        Unk_Vec4 impulse, torque;
        RigidBodyHandle handle;
    } entries[32];
    uint32_t count;
};
static_assert(offsetof(Unk_935Impulses, count) == 0x600, "impulse queue");

// @func 0x00903b80
void sub_0903b80()
{
    if (!g_16ce330.count)
        return;
    sub_08e3df0();
    for (uint32_t i = 0; i < g_16ce330.count; ++i) {
        const Unk_935Impulses::Entry& entry = g_16ce330.entries[i];
        if (RigidBody* body = entry.handle.ToBody()) {
            sub_0903d50(body);
            sub_0903e50(body, &entry.impulse, &entry.torque);
        }
    }
    g_16ce330.count = 0;
    sub_08e40f0();
}

static inline Locator Compose(const Locator& a, const Locator& b)
{
    return Locator(_mm_add_ps(a.m_pos.m, UnkQ_Rotate(a.m_rot.m, b.m_pos.m)), UnkQ_Mul(a.m_rot.m, b.m_rot.m));
}

static inline Locator Inverse(const Locator& loc)
{
    __m128 q = UnkQ_Conj(loc.m_rot.m);
    return Locator(UnkQ_Rotate(q, _mm_sub_ps(_mm_setzero_ps(), loc.m_pos.m)), q);
}

// @func 0x00907f10
Locator sub_0907f10(const RigidBody* body, const Locator& loc)
{
    const Unk_ProcessHandle& h = Field<Unk_ProcessHandle>(body, 0x88);
    if (!h.m_pRec || !h.m_id || !h.m_pRec->m_pProcess || h.m_pRec->m_pProcess->field_8c != h.m_id)
        return loc;
    if (BodyKind(body) == 3)
        return Compose(loc, Inverse(Field<Locator>(JointList(body)->joints, 0x10)));
    if (BodyKind(body) == 2 || (BodyKind(body) == 0 && sub_0907c10(body) >= 0))
        return Compose(loc, Field<Locator>(body, 0x60));
    return loc;
}

// @func 0x00908190
Locator sub_0908190(const RigidBody* body, const Locator& loc)
{
    if (BodyKind(body) == 2 || (BodyKind(body) == 0 && Field<void*>(body, 0xe8)))
        return Compose(loc, Inverse(Field<Locator>(body, 0x60)));
    return loc;
}

// @func 0x0090b000
Locator sub_090b000(const RigidBody* body)
{
    return sub_0908190(body, body->m_loc);
}

// @func 0x0090b170
Locator sub_090b170(const RigidBody* body)
{
    return sub_0908190(body, body->m_locPrev);
}

// @func 0x0090b340
uint32_t GetAssociatedJointName(const RigidBody* body)
{
    int32_t index = sub_0907c10(body);
    if (index < 0)
        return 0;
    NdGameObject* owner = Owner(body);
    if (!owner)
        return 0;
    void* pAnimData = sub_07dea90(reinterpret_cast<Process*>(owner));
    RECON_ASSERT(pAnimData, "pAnimData", RB_FILE, "GetAssociatedJointName", 0xb04);
    void* skeleton = Field<void*>(pAnimData, 0x18);
    if (!skeleton || uint32_t(index) >= Field<uint32_t>(skeleton, 0x24))
        return 0;
    return Field<uint32_t>(Field<void*>(skeleton, 0x38), size_t(index) * 16);
}

// @func 0x00905610
void sub_0905610(RigidBody* body, const Locator& loc)
{
    uint32_t& flags = Field<uint32_t>(body, 0xac);
    if (!(flags & 0x100)) {
        flags |= 0x100;
        body->m_locPrev.m_pos.m = _mm_blend_ps(loc.m_pos.m, body->m_locPrev.m_pos.m, 8);
        body->m_locPrev.m_rot = loc.m_rot;
    } else {
        body->m_locPrev = body->m_loc;
    }
    body->m_loc.m_pos.m = _mm_blend_ps(loc.m_pos.m, body->m_loc.m_pos.m, 8);
    body->m_loc.m_rot = loc.m_rot;
}

static inline void SetBodyLoc(RigidBody* body, const Locator& input, bool mark)
{
    sub_08e9780(body);
    sub_0905610(body, sub_0907f10(body, input));
    uint32_t& flags = Field<uint32_t>(body, 0xac);
    if (mark)
        flags |= 0x8000002;
    sub_0909190(body);
    sub_08e9790(body);
}

// @func 0x0090b4b0
void sub_090b4b0(RigidBody* body, const Locator* loc)
{
    SetBodyLoc(body, *loc, true);
}

// @func 0x0090b570
void sub_090b570(RigidBody* body, const Locator* loc)
{
    SetBodyLoc(body, *loc, false);
}

static inline Unk_Vec4 CachedVelocity(const float* v)
{
    return _mm_set_ps(v[1], v[2], v[1], v[0]);
}

// @func 0x00909ab0
Unk_Vec4 sub_0909ab0(const RigidBody* body)
{
    const Unk_RigidBodyData* data = reinterpret_cast<const Unk_RigidBodyData*>(body);
    if (Entity(body) && sub_08e97a0(data) && !data->field_ac_b2)
        return sub_0a6c6e0(body);
    return CachedVelocity(data->field_b0);
}

// @func 0x00909b20
Unk_Vec4 sub_0909b20(const RigidBody* body)
{
    const Unk_RigidBodyData* data = reinterpret_cast<const Unk_RigidBodyData*>(body);
    if (Entity(body) && sub_08e97a0(data) && !data->field_ac_b2)
        return sub_0a6c600(body);
    return CachedVelocity(data->field_bc);
}

// @func 0x00909b90
void sub_0909b90(RigidBody* body, const Unk_Vec4* linear, const Unk_Vec4* angular)
{
    if (g_16ce941)
        return;
    sub_08e9780(body);
    memcpy(Data(body)->field_bc, &linear->m, 12);
    memcpy(Data(body)->field_b0, &angular->m, 12);
    Data(body)->field_ac_b2 = 1;
    sub_0909190(body);
    sub_08e9790(body);
    if (Entity(body) && Field<void*>(Entity(body), 0x10))
        sub_090aba0(body);
}

// @func 0x009098e0
void sub_09098e0(RigidBody* body)
{
    RigidBody* attached = Field<RigidBodyHandle>(body, 0x108).ToBody();
    if (!attached)
        return;
    RigidBody* platform = sub_0a6c290(attached);
    if (!platform)
        return;
    Unk_Vec4 angular = sub_0909ab0(platform);
    Unk_Vec4 linear = sub_0909b20(platform);
    __m128 offset = _mm_sub_ps(body->m_loc.m_pos.m, platform->m_loc.m_pos.m);
    linear.m = _mm_add_ps(linear.m, Cross(angular.m, offset));
    sub_0909b90(body, &linear, &angular);
    Data(body)->field_ac_b2 = 0;
}

// @func 0x00909c50
Unk_HkShape* sub_0909c50(const RigidBody* body)
{
    sub_08e4320();
    Unk_HkShape* shape = Shape(body);
    sub_08e43c0();
    return shape;
}

static inline float MotionLength(__m128 v)
{
    __m128 d = _mm_dp_ps(v, v, 0x7f);
    __m128 r = _mm_rsqrt_ps(d);
    __m128 corrected = _mm_mul_ps(_mm_mul_ps(r, _mm_set1_ps(0.5f)),
        _mm_sub_ps(_mm_set1_ps(3.0f), _mm_mul_ps(r, _mm_mul_ps(d, r))));
    return _mm_cvtss_f32(_mm_andnot_ps(_mm_cmple_ps(d, _mm_setzero_ps()), _mm_mul_ps(d, corrected)));
}

// @func 0x00909c80
void sub_0909c80(RigidBody* body, Unk_HkShape* shape)
{
    sub_08e3df0();
    Unk_HkShape* previous = Shape(body);
    Field<Unk_HkShape*>(Entity(body), 0x20) = shape;
    sub_0e26c80(shape);
    if (previous)
        reinterpret_cast<Unk_HkReferencedObject*>(previous)->sub_0e26d90();
    alignas(16) uint8_t scratch[16];
    sub_0f69e60(Entity(body), shape, scratch);
    if (void* world = Field<void*>(Entity(body), 0x10))
        sub_0f68850(Entity(body), world, shape);

    Unk_HkRigidBody* entity = Entity(body);
    void* motion = Slot<void* (*)(Unk_HkRigidBody*)>(entity, 0x30)(entity);
    body->m_loc.m_pos.m[3] = MotionLength(Field<__m128>(motion, 0x80)) + Field<float>(motion, 0xa0);
    if (body->m_handleIndex)
        Probes()[body->m_handleIndex].shape = shape;
    sub_08e40f0();
}

// @func 0x00909d80
void sub_0909d80(Unk_HkRigidBody* self, Unk_HkRigidBody* other, void* pair)
{
    void* island = Field<void*>(self, 0x128);
    if (!island)
        island = Field<void*>(other, 0x128);
    if (!pair || !island)
        return;
    void* manager = Field<void*>(pair, 8);
    if (Field<int32_t>(manager, 0xc))
        return;
    float speed = MotionLength(Field<__m128>(other, 0x230));
    float high = g_1520904, low = g_1520908;
    speed = high < speed ? high : speed;
    speed = low > speed ? low : speed;
    float factor = 1.0f - (speed - low) / (high - low);
    sub_0f5c460(manager, self, other, island, factor * g_15208fc, factor * g_1520900);
}

// @func 0x00909e50
bool sub_0909e50(Unk_HkRigidBody* entity)
{
    return Moving(entity);
}

// @func 0x00904430
void sub_0904430(void* body)
{
    sub_0904440(static_cast<Unk_RigidBodyData*>(body));
}

// @func 0x00904800
void sub_0904800(RigidBody* body, bool enable)
{
    uint16_t& bits = Field<uint16_t>(body, 0x104);
    bits = (enable << 2) | (bits & ~4);
}

// @func 0x00904820
const char* sub_0904820()
{
    return "";
}

// @func 0x00904830
const char* sub_0904830()
{
    return "";
}

// @func 0x00904840
const char* sub_0904840(uint32_t motion)
{
    static const char* const names[] = { "NonPhysical", "Fixed", "GameDriven", "PhysicsDriven",
                                         "GameDrivenPending", "PhysicsDrivenPending" };
    return motion < 6 ? names[motion] : "Invalid";
}

// @func 0x00904860
const char* sub_0904860(uint32_t motion)
{
    static const char* const names[] = { "Invalid", "Dynamic", "SphereInertia", "StabilizedSphereInertia",
        "BoxInertia", "StabilizedBoxInertia", "Keyframed", "Fixed", "ThinBoxInertia", "Character" };
    return motion < 10 ? names[motion] : "Invalid";
}

static inline void ClearProbe(RigidBody* body)
{
    uint16_t index = body->m_handleIndex;
    g_16cdb28[index >> 6] &= ~HandleMask(index);
    g_16cdf28[index >> 6] &= ~HandleMask(index);
    Unk_RigidBodyProbeInfo* probes = Probes();
    memset(&probes[index], 0, sizeof(*probes));
    probes[body->m_handleIndex].index = body->m_handleIndex;
}

// @func 0x00904e90
void sub_0904e90(RigidBody* body)
{
    sub_08e3df0();
    ClearProbe(body);
    sub_08e40f0();
    Field<uint64_t>(Entity(body), 0x18) = 0;
}

// @func 0x00904f20
void sub_0904f20(RigidBody* body)
{
    sub_08e3df0();
    ClearProbe(body);
    sub_08e40f0();
}

// @func 0x00904fa0
RigidBody* sub_0904fa0(Unk_HkRigidBody* entity)
{
    return TaggedBody(entity);
}

// @func 0x00905dc0
void sub_0905dc0(RigidBody* body, bool mode, bool reset)
{
    Locator loc;
    GetGameLocatorWs(body, &loc, mode);
    if (reset)
        Field<uint32_t>(body, 0xac) &= ~0x100u;
    sub_0905610(body, sub_0907f10(body, loc));
}

// @func 0x00907470
void sub_0907470(RigidBody* dest, Process* owner, Unk_CompositeBodyData* composite, RigidBody* src)
{
    Unk_PhysFx* fx = Effects(dest);
    memcpy(Data(dest), Data(src), sizeof(Unk_RigidBodyData));
    // Q14: both words of the owner handle are chosen by one test, then stored [V 0x90749e..0x9074bc].
    Unk_ProcessHandleRec* rec = NULL;
    uint32_t id = 0;
    if (owner) {
        rec = owner->m_pHandle;
        id = owner->field_8c;
    }
    Data(dest)->field_88 = rec;
    Data(dest)->field_90 = id;
    Field<Unk_CompositeBodyData*>(dest, 0x98) = composite;
    Field<void*>(dest, 0x80) = NULL;
    if (dest->m_handleIndex) {
        Unk_RawHandle h;   // not cleared before the call [V 0x9074e7]
        sub_0a6df60(reinterpret_cast<RigidBodyHandle*>(&h), dest->m_handleIndex);
        *reinterpret_cast<RigidBody**>(h.m_pBody) = dest;
    }
    if (Effects(dest)) {
        sub_0930f40(fx, dest, Effects(dest));
        Field<Unk_PhysFx*>(dest, 0x48) = fx;
    }
    for (uint32_t i = 0; i < g_16c4980.m_numBodies; ++i) {
        if (g_16c4980.m_bodies[i] == src)
            g_16c4980.m_bodies[i] = dest;
    }
    src->m_handleIndex = 0;
    src->m_handleId = 0;
    Data(src)->m_pHkBody = NULL;
    Data(src)->field_ac_16 = 0;
}

template<class T> static inline void RelocatePtr(T*& p, ptrdiff_t delta, const void* lo, const void* hi)
{
    if (p < hi && p >= lo && p)
        p = reinterpret_cast<T*>(reinterpret_cast<char*>(p) + delta);
}

// @func 0x00907570
void sub_0907570(RigidBody* body, ptrdiff_t delta, const void* lo, const void* hi)
{
    if (body->m_handleId)
        RelocateHandle(*body, delta, lo, hi);
    RelocatePtr(Field<void*>(body, 0x98), delta, lo, hi);
    RelocatePtr(Field<void*>(body, 0x80), delta, lo, hi);
    RelocatePtr(Field<void*>(body, 0x48), delta, lo, hi);
    for (uint32_t i = 0; i < g_16c4980.m_numBodies; ++i)
        if (g_16c4980.m_bodies[i] == body)
            RelocatePtr(g_16c4980.m_bodies[i], delta, lo, hi);
}

// @func 0x00908ce0
void sub_0908ce0(RigidBody* body, const Locator& loc)
{
    sub_0905610(body, sub_0907f10(body, loc));
}

// @func 0x0090acd0
void sub_090acd0(RigidBody* body)
{
    if (!sub_0907690(body)) {
        sub_090ad80(body);
        if (NdGameObject* owner = Owner(body))
            Slot<void (*)(NdGameObject*, RigidBody*)>(owner, 0x3a0)(owner, body);
    }
}

// Read the next bit before processing the current body. FrameSyncEnd can
// change the bitsets while the scan is in progress.
struct Unk_935BitScan {
    const uint64_t* words;
    uint32_t word;
    uint64_t pending;

    explicit Unk_935BitScan(const uint64_t* bits) : words(bits), word(0), pending(*bits) {}
    uint32_t Next()
    {
        while (!pending) {
            if (++word >= 128)
                return kMaxRigidBodyHandles;
            pending = words[word];
        }
        uint64_t bit = pending & -pending;
        pending ^= bit;
        return word * 64 + 63 - __builtin_clzll(bit);
    }
};

static inline void CopyProbe(uint32_t index, RigidBody* body)
{
    Unk_RigidBodyProbeInfo& probe = Probes()[index];
    memcpy(&probe, body, 0x40);
    if (Entity(body))
        Field<uint32_t>(&probe, 0x54) = Field<uint32_t>(Entity(body), 0x4c);
}

// @func 0x0090f6d0
void HavokSyncAllRigidBodies()
{
    RECON_ASSERT(g_1525c90[2], "g_gamephys.m_useBroadphaseForCasts", RB_FILE, "HavokSyncAllRigidBodies", 0x111e);
    if (!sub_08e4250())
        return;
    g_16b91a8 = &g_16bc980;
    g_16b91b0 = &g_16c4980;
    sub_08e3df0();
    Unk_935BitScan changes(g_16cd700);
    for (uint32_t index = changes.Next(); index < Field<uint32_t>(g_1525c90, 8); ) {
        uint32_t next = changes.Next();
        if (next < Field<uint32_t>(g_1525c90, 8)) {
            __builtin_prefetch(g_1759500[next]);
            __builtin_prefetch(reinterpret_cast<char*>(g_1759500[next]) + 0x80);
        }
        RigidBody* body = g_1759500[index];
        float time = sub_0f77200(g_16982c0.m_pWorld);
        FrameSyncEnd(Data(body), &g_16982c0.m_ws, body, Entity(body), time, g_16982c0.field_5a0);
        index = next;
    }
    Unk_935BitScan probes(g_16cdf28);
    for (uint32_t index = probes.Next(); index < Field<uint32_t>(g_1525c90, 8); ) {
        uint32_t next = probes.Next();
        if (next < Field<uint32_t>(g_1525c90, 8)) {
            __builtin_prefetch(g_1759500[next]);
            __builtin_prefetch(&Probes()[next]);
        }
        CopyProbe(index, g_1759500[index]);
        index = next;
    }
    sub_08e40f0();
}

static_assert(sizeof(Unk_CastBlock) == 0x88, "quadtree list stride");
static_assert(sizeof(Unk_CastNode) == 0x58, "quadtree node stride");

// @func 0x0090f660
void sub_090f660(Unk_CastNode* node)
{
    memset(&node->head, 0, 0x34);
    node->leaf = true;
}

// @func 0x0090f680
void sub_090f680(Unk_CastNode* node)
{
    // Q14: Form each bound from its center and half the width in that operand order.
    node->xmin = node->x - node->width * 0.5f;
    node->zmin = node->z - node->width * 0.5f;
    node->xmax = node->x + node->width * 0.5f;
    node->zmax = node->z + node->width * 0.5f;
}

// This image has one cached node and one linked-list block, at
// 0x16cca10 and 0x16cc980 respectively. The root is separate.
// @func 0x0090f9d0
void InitializeLeaf(Unk_CastNode* node, uint32_t quadrant)
{
    if (node->children[quadrant])
        return;
    RECON_ASSERTF(g_16cca70 < 1, "s_rigidBodyQuadTreeNodesUsed < kRigidBodyQuadTreeCacheSize",
        RB_FILE, "InitializeLeaf", 0x1167, "QuadTree did not allocate enough tree leaves, cache size incorrect!");
    Unk_CastNode* child = &g_16cca10[g_16cca70++];
    node->children[quadrant] = child;
    sub_090f660(child);
    child->width = node->width * 0.5f;
    float offset = child->width * 0.5f;
    if (quadrant < 4) {
        child->x = quadrant & 2 ? node->x + offset : node->x - offset;
        child->z = quadrant & 1 ? node->z + offset : node->z - offset;
    }
    sub_090f680(child);
}

// @func 0x0090fce0
void AddRigidBody(Unk_CastNode* node, uint64_t index, Unk_CastBlock** recycled)
{
    Unk_CastBlock* tail = node->tail;
    if (!tail || tail->count == 15) {
        if (recycled && *recycled) {
            tail = *recycled;
            *recycled = NULL;
        } else {
            RECON_ASSERTF(g_16cca78 < 1, "s_quadTreeLLNodesUsed < kQuadTreeLLCacheSize",
                RB_FILE, "AddRigidBody", 0x11e5,
                "QuadTree did not allocate enough linked list buckets, linked list count incorrect!");
            tail = &g_16cc980[g_16cca78++];
        }
        tail->next = NULL;
        tail->count = 0;
        if (node->head)
            node->tail->next = tail;
        else
            node->head = tail;
        node->tail = tail;
    }
    ++node->count;
    tail->indices[tail->count++] = index;
}

void sub_090fdf0(Unk_CastNode*, uint32_t);

// @func 0x0090fb60
void sub_090fb60(Unk_CastNode* node, uint32_t depth, const Unk_Vec4* sphere, uint64_t index, Unk_CastBlock** recycled)
{
    while (depth <= 5) {
        float x = sphere->m[0], z = sphere->m[2], radius = sphere->m[3];
        if (radius > __builtin_fabsf(x - node->x) || radius > __builtin_fabsf(z - node->z))
            break;
        uint32_t quadrant = 0;
        if (node->x > x)
            quadrant = z > node->z;
        else if (x > node->x)
            quadrant = z < node->z ? 2 : z > node->z ? 3 : 0;
        if (!node->children[quadrant]) {
            if (g_16cca70)
                break;
            if (node->leaf) {
                AddRigidBody(node, index, recycled);
                if (node->count >= 11)
                    sub_090fdf0(node, depth);
                return;
            }
            InitializeLeaf(node, quadrant);
        }
        ++depth;
        node = node->children[quadrant];
    }
    AddRigidBody(node, index, recycled);
}

// @func 0x0090f6c0
void sub_090f6c0(Unk_CastNode* node, uint32_t depth, const Unk_Vec4* sphere, uint64_t index)
{
    sub_090fb60(node, depth, sphere, index, NULL);
}

// @func 0x0090fdf0
void sub_090fdf0(Unk_CastNode* node, uint32_t depth)
{
    node->leaf = false;
    uint64_t* indices = static_cast<uint64_t*>(__builtin_alloca(node->count * 8 + 16));
    uint32_t count = 0;
    for (Unk_CastBlock* block = node->head; block; block = block->next) {
        if (block->count) {
            memcpy(indices + count, block->indices, block->count * 8);
            count += block->count;
        }
    }
    Unk_CastBlock* block = node->head;
    Unk_CastBlock* next = block->next;
    block->next = NULL;
    block->count = 0;
    node->count = 0;
    node->head = node->tail = NULL;
    for (uint32_t i = 0; i < count; ++i) {
        if (i + 1 < count)
            __builtin_prefetch(&Probes()[indices[i + 1]]);
        Unk_CastBlock* available = block;
        const Unk_Vec4* sphere = reinterpret_cast<const Unk_Vec4*>(&Probes()[indices[i]]);
        sub_090fb60(node, depth, sphere, indices[i], &available);
        if (block && !available) {
            block = next;
            if (next)
                next = next->next;
        }
    }
}

// @func 0x0090ff80
void sub_090ff80(const Unk_CastNode* node, bool (*visit)(const Unk_CastNode*, void*), void* user)
{
    if (visit(node, user))
        for (int i = 0; i < 4; ++i)
            if (node->children[i])
                sub_090ff80(node->children[i], visit, user);
}

// @func 0x00910010
void sub_0910010(const Unk_CastNode* node)
{
    for (int i = 0; i < 4; ++i)
        if (node->children[i])
            sub_0910010(node->children[i]);
    char text[20];
    snprintf(text, sizeof(text), "%d", int(node->count));
}

// @func 0x00910080
void sub_0910080()
{
}

// @func 0x00910090
void sub_0910090(void* object)
{
    sub_0c81050(object);
}

static inline void ResetBody(RigidBody* body, bool allocate)
{
    __m128 identity = _mm_set_ps(1, 0, 0, 0);
    __m128 zero = _mm_setzero_ps();
    uint32_t flags = Field<uint32_t>(body, 0xac) & 0xf0000080u;
    flags = (flags + (allocate << 10) + 0x8000) ^ 0x27c0410;
    // The final shuffle 0x24 drops the W lane of both positions [V 0x904290].
    body->m_loc.m_pos.m = zero;
    body->m_loc.m_rot = identity;
    body->m_locPrev.m_pos.m = zero;
    body->m_locPrev.m_rot = identity;
    Field<Locator>(body, 0x60) = Locator(zero, identity);
    Field<float>(body, 0xa4) = 1.0f;
    Field<float>(body, 0xa8) = 1.0f;
    Data(body)->field_88 = NULL;
    Data(body)->field_90 = 0;
    Field<void*>(body, 0x98) = NULL;
    Field<uint32_t>(body, 0xa0) = 0;
    Field<void*>(body, 0x48) = NULL;
    Field<void*>(body, 0xe0) = NULL;
    Field<void*>(body, 0xe8) = NULL;
    Field<uint8_t>(body, 0x57) = 2;
    Field<uint8_t>(body, 0xf2) = 0xff;
    Field<uint16_t>(body, 0xf4) = 0;
    Data(body)->m_layer = 3;
    Data(body)->m_pHkBody = NULL;
    Data(body)->m_pNode = NULL;
    Field<uint32_t>(body, 0xac) = flags;
    Field<float>(body, 0x100) = 1.0f;
    uint16_t& bits = Field<uint16_t>(body, 0x104);
    bits = (bits & 0xff7c) | 3;
    memset(Data(body)->field_b0, 0, 0x30);
    RigidBodyHandle h;
    sub_0a6dec0(&h, NULL);
    Field<RigidBodyHandle>(body, 0x108).m_id = h.m_id;
    Field<RigidBodyHandle>(body, 0x108).m_pBody = h.m_pBody;
    Data(body)->field_56 &= ~1;
    Field<uint8_t>(body, 0xaf) &= 0xcf;
    bits = (bits & 0xfc83) | 0x204;
    if (allocate)
        AllocateHandles(body, 1);
}

// @func 0x009040f0
void sub_09040f0(void* p)
{
    RigidBody* body = static_cast<RigidBody*>(p);
    Field<RigidBodyHandle>(body, 0x108).m_pBody = NULL;
    Field<RigidBodyHandle>(body, 0x108).m_id = 0;
    body->m_handleIndex = 0;
    body->m_handleId = 0;
    Field<void*>(body, 0x80) = NULL;
    Data(body)->field_88 = NULL;
    ResetBody(body, false);
}

// @func 0x00904290
void sub_0904290(RigidBody* body, bool allocate)
{
    ResetBody(body, allocate);
}

// @func 0x00904440
void sub_0904440(Unk_RigidBodyData* data)
{
    RigidBody* body = data->AsBody();
    if (Entity(body) && g_16982c0.m_pWorld) {
        if (data->m_layer == 2)
            sub_09352b0(Entity(body));
        if (Field<void*>(Entity(body), 0x10)) {
            sub_08e3df0();
            if (Field<void*>(Entity(body), 0x10))
                sub_0f736c0(g_16982c0.m_pWorld, Entity(body));
            sub_08e40f0();
        } else {
            for (uint32_t i = 0; i < g_16c4980.m_numBodies; ) {
                if (g_16c4980.m_bodies[i] == body) {
                    --g_16c4980.m_numBodies;
                    g_16c4980.m_bodies[i] = g_16c4980.m_bodies[g_16c4980.m_numBodies];
                } else {
                    ++i;
                }
            }
        }
        sub_08e9780(body);
        sub_0904e90(body);
        if (Unk_HkBreakableBody* breakable = Field<Unk_HkBreakableBody*>(Entity(body), 0xe8)) {
            void* listener = Field<void*>(&g_16982c0, 0x568);
            for (uint16_t i = 0; i < Field<uint16_t>(breakable, 0x58); ++i) {
                if (Field<void**>(breakable, 0x50)[i] == listener) {
                    sub_0e3b580(breakable, listener);
                    break;
                }
            }
        }
        sub_08e3000(Entity(body), 1);
    } else {
        sub_08e9780(body);
        if (body->m_handleId)
            sub_0904f20(body);
    }
    data->m_pHkBody = NULL;
    if (Effects(body))
        sub_0930d10(Effects(body), NULL);
    if (body->m_handleId)
        FreeHandle(*body);
    sub_08e9790(body);
    ResetBody(body, false);
}

// @func 0x00904af0
void LinkToHavokBody(RigidBody* body)
{
    Unk_HkRigidBody* entity = Entity(body);
    if (!entity)
        return;
    Field<uint64_t>(entity, 0x18) = ((body->m_handleIndex << 6) & 0xfffc0) |
        (g_16ce940 << 4) | ((Field<float>(body, 0x100) == 0.0f) << 5) | 1;
    void* motion = Slot<void* (*)(Unk_HkRigidBody*)>(entity, 0x30)(entity);
    float radius = MotionLength(Field<__m128>(motion, 0x80)) + Field<float>(motion, 0xa0);
    body->m_loc.m_pos.m[3] = radius;
    body->m_locPrev.m_pos.m[3] = radius;
    sub_08e3df0();
    uint16_t index = body->m_handleIndex;
    g_16cdb28[index >> 6] |= HandleMask(index);
    Unk_RigidBodyProbeInfo& probe = Probes()[index];
    memcpy(&probe, body, 0x40);
    probe.m_pHkBody = Entity(body);
    Field<uint16_t>(&probe, 0x52) = uint16_t(body->m_handleId);
    probe.shape = Shape(body);
    Field<uint32_t>(&probe, 0x54) = Field<uint32_t>(Entity(body), 0x4c);
    RECON_ASSERT(Probes()[body->m_handleIndex].shape, "g_rigidBodyProbeInfo[m_handleIndex].m_pShape",
        RB_FILE, "LinkToHavokBody", 0x2d1);
    sub_08e40f0();
}

static inline void RebuildTree()
{
    __m128 low = _mm_set_ps(0, 0, __FLT_MAX__, __FLT_MAX__);
    __m128 high = _mm_set_ps(0, 0, -__FLT_MAX__, -__FLT_MAX__);
    uint64_t count = 0;
    Unk_935BitScan bounds(g_16cdb28);
    for (uint32_t i = bounds.Next(); i < kMaxRigidBodyHandles; ) {
        uint32_t next = bounds.Next();
        if (next < kMaxRigidBodyHandles)
            __builtin_prefetch(&Probes()[next]);
        __m128 sphere = Field<__m128>(&Probes()[i], 0);
        __m128 center = _mm_permute_ps(sphere, 0xe8);
        __m128 radius = UnkV_Splat3(sphere);
        low = _mm_min_ps(_mm_sub_ps(center, radius), low);
        high = _mm_max_ps(_mm_add_ps(center, radius), high);
        ++count;
        i = next;
    }
    g_16cca70 = 0;
    g_16cca78 = 0;
    sub_090f660(&g_16cca80);
    if (!count)
        return;
    g_16cca80.x = (high[0] + low[0]) * 0.5f;
    g_16cca80.z = (high[1] + low[1]) * 0.5f;
    __m128 extents = _mm_sub_ps(high, low);
    g_16cca80.width = _mm_cvtss_f32(_mm_max_ss(extents, UnkV_Splat1(extents)));
    sub_090f680(&g_16cca80);
    Unk_935BitScan active(g_16cdb28);
    for (uint32_t i = active.Next(); i < kMaxRigidBodyHandles; ) {
        uint32_t next = active.Next();
        if (next < kMaxRigidBodyHandles)
            __builtin_prefetch(&Probes()[next]);
        sub_090fb60(&g_16cca80, 0, reinterpret_cast<Unk_Vec4*>(&Probes()[i]), i, NULL);
        i = next;
    }
}

// @func 0x0090f0e0
void sub_090f0e0(const uint32_t* buckets, uint32_t count)
{
    if (!sub_08e4250())
        return;
    g_16b91a8 = &g_16bc980;
    g_16b91b0 = &g_16c4980;
    sub_08e3df0();
    for (uint32_t b = 0; b < count; ++b) {
        Unk_935BitScan scan(g_16ccb00[buckets[b]]);
        for (uint32_t i = scan.Next(); i < kMaxRigidBodyHandles; ) {
            // The bucket scan rereads the current word after every sync.
            uint64_t mask = HandleMask(i);
            scan.pending = scan.words[scan.word] & ~(mask | (mask - 1));
            uint32_t next = scan.Next();
            if (next < kMaxRigidBodyHandles) {
                if (g_16cd700[next >> 6] & HandleMask(next)) {
                    __builtin_prefetch(g_1759500[next]);
                    __builtin_prefetch(reinterpret_cast<char*>(g_1759500[next]) + 0x80);
                }
                __builtin_prefetch(&Probes()[next]);
            }
            RigidBody* body = g_1759500[i];
            if (g_16cd700[i >> 6] & mask) {
                float time = sub_0f77200(g_16982c0.m_pWorld);
                FrameSyncEnd(Data(body), &g_16982c0.m_ws, body, Entity(body), time, g_16982c0.field_5a0);
            }
            CopyProbe(i, body);
            i = next;
        }
    }
    sub_08e40f0();
    if (g_1525c90[5]) {
        sub_08e4320();
        RebuildTree();
        sub_08e43c0();
    } else {
        sub_090f660(&g_16cca80);
    }
}

static inline uint32_t Filter(uint32_t group, uint32_t subGroup, uint16_t layer)
{
    return (group << 20) | (subGroup > 127 ? 0 : subGroup << 6) | layer;
}

// @func 0x00904880
void CreateHavokRigidBody(RigidBody* body, const Unk_CompositeBodyNode* node, uint32_t group, uint32_t subGroup)
{
    if (!sub_08e4250()) {
        Data(body)->m_pHkBody = NULL;
        return;
    }
    Data(body)->m_pNode = node;
    void* prototype = Field<void*>(node, 8);
    sub_08e4320();
    Field<const char*>(&g_16982c0, 0xb8) = "RigidBodyCreate";
    Data(body)->m_pHkBody = Slot<Unk_HkRigidBody* (*)(void*)>(prototype, 0x40)(prototype);
    Field<const char*>(&g_16982c0, 0xb8) = NULL;
    sub_08e43c0();
    Field<void*>(Entity(body), 0x138) = NULL;
    RECON_ASSERT(!(Field<uint8_t>(Entity(body), 0x41) & 0xf7),
        "(m_pHkBody->getCollidable()->m_forceCollideOntoPpu & (~hkpCollidable::FORCE_PPU_SHAPE_UNCHECKED)) == 0",
        RB_FILE, "CreateHavokRigidBody", 0x23e);
    if (Field<uint8_t>(&g_16982c0, 0x5d4))
        Field<uint8_t>(Entity(body), 0x41) &= 1;
    __m128 pos = body->m_loc.m_pos.m;
    sub_0f6b4d0(Entity(body), &pos);
    uint64_t shapeFlags = 0;
    sub_0928c60(Shape(body), &shapeFlags);
    Unk_HkRigidBody* e = Entity(body);
    uint32_t& filter = Field<uint32_t>(e, 0x4c);
    uint32_t oldGroup = (filter >> 6) & 127;
    if (oldGroup)
        subGroup = oldGroup;
    uint8_t flags = Field<uint8_t>(node, 0x20);
    uint16_t& layer = Data(body)->m_layer;
    if ((flags & 1) || (shapeFlags & 0x4000))
        layer = 2;
    else if (shapeFlags & 0x8000000)
        layer = 19;
    else if (shapeFlags & 0x400)
        layer = 13;
    else if ((flags & 0x3c) == 0x24) {
        if (layer == 4)
            layer = 11;
        else if (layer == 3)
            layer = 9;
    }
    filter = (filter & 0xfe000) | Filter(group, subGroup, layer);
    Field<uint32_t>(body, 0xa4) = uint32_t(Field<uint16_t>(e, 0x214)) << 16;
    Field<uint32_t>(body, 0xa8) = uint32_t(Field<uint16_t>(e, 0x216)) << 16;
    uint16_t& bits = Field<uint16_t>(body, 0x104);
    bits = (bits & ~8) | ((Field<uint8_t>(Data(body)->m_pNode, 0x20) << 2) & 8);
    LinkToHavokBody(body);
}

static inline void* AllocateHkObject(uint16_t size)
{
    void* memory = tls_m018->m_pHeap->BlockAlloc(size);
    Field<uint16_t>(memory, 8) = size;
    return memory;
}

// @func 0x00904ca0
void sub_0904ca0(RigidBody* body, Unk_HkShape* shape, uint32_t group, uint32_t subGroup)
{
    if (!sub_08e4250()) {
        Data(body)->m_pHkBody = NULL;
    } else if (shape) {
        alignas(16) uint8_t info[0xe0];
        sub_0f6bb90(info);
        Field<uint8_t>(info, 0xb4) = 4;
        Field<Unk_HkShape*>(info, 8) = shape;
        Field<float>(info, 0x94) = Field<float>(body, 0xa4);
        Field<float>(info, 0x98) = Field<float>(body, 0xa8);
        Field<const char*>(&g_16982c0, 0xb8) = "RigidBodyCreate";
        Unk_HkQTransform transform = RelativeTransform(Locator(body->m_loc.m_pos.m, g_1c06690[29]));
        Field<__m128>(info, 0x10) = transform.m_translation;
        Field<__m128>(info, 0x20) = transform.m_rotation;
        Unk_HkRigidBody* entity = static_cast<Unk_HkRigidBody*>(AllocateHkObject(0x2d0));
        sub_0f6a120(entity, info);
        Data(body)->m_pHkBody = entity;
        Field<const char*>(&g_16982c0, 0xb8) = NULL;
        Field<uint32_t>(entity, 0x4c) = Filter(group, subGroup, Data(body)->m_layer);
        LinkToHavokBody(body);
    }
}

static inline Unk_HkShape* OffsetShape(Unk_HkShape* shape, __m128 center)
{
    if (_mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(center, center))) > 0) {
        __m128 translation = _mm_blend_ps(center, _mm_setzero_ps(), 8);
        void* wrapper = AllocateHkObject(0x50);
        sub_0f3e770(wrapper, 10, shape, 1, Field<float>(shape, 0x18));
        Field<const void*>(wrapper, 0) = vt_01504fc0 + 16;
        Field<__m128>(wrapper, 0x40) = translation;
        Field<uint32_t>(wrapper, 0x30) = 0;
        reinterpret_cast<Unk_HkReferencedObject*>(shape)->sub_0e26d90();
        return static_cast<Unk_HkShape*>(wrapper);
    }
    return shape;
}

// @func 0x00904fe0
Unk_HkShape* sub_0904fe0(const Unk_Vec4* sphere)
{
    float radius = sphere->m[3];
    Unk_HkShape* shape = static_cast<Unk_HkShape*>(AllocateHkObject(0x28));
    sub_0f45f30(shape, radius);
    return OffsetShape(shape, sphere->m);
}

// @func 0x00905130
Unk_HkShape* sub_0905130(const Unk_Aabb* box)
{
    __m128 half = _mm_mul_ps(_mm_sub_ps(box->max.m, box->min.m), UnkV_RecipNR(_mm_set1_ps(2)));
    half = _mm_blend_ps(half, _mm_setzero_ps(), 8);
    Unk_HkShape* shape = static_cast<Unk_HkShape*>(AllocateHkObject(0x30));
    sub_0f3e7f0(shape, &half, g_1550968);
    return OffsetShape(shape, _mm_mul_ps(_mm_add_ps(box->min.m, box->max.m), _mm_set1_ps(0.5f)));
}

// @func 0x009052d0
bool InitFixed(RigidBody* body, void* entity, void* node, void* level)
{
    Verify(body);
    ResetBody(body, sub_08e4250() || (!entity && !level));
    bool ok = sub_08e4250();
    if (ok) {
        Unk_HkRigidBody* pHkBody = static_cast<Unk_HkRigidBody*>(entity);
        Data(body)->m_pNode = static_cast<Unk_CompositeBodyNode*>(node);
        Field<void*>(body, 0xe0) = level;
        Data(body)->m_pHkBody = pHkBody;
        LinkToHavokBody(body);
        RECON_ASSERT(pHkBody, "pHkBody", RB_FILE, "InitFixed", 0x38b);
        RECON_ASSERT(Field<uint8_t>(pHkBody, 0x15c) == 5,
            "pHkBody->getMotionType() == hkpMotion::MOTION_FIXED", RB_FILE, "InitFixed", 0x38c);
        if (Field<void*>(pHkBody, 0x10))
            Data(body)->field_ac_16 = 1;
        Data(body)->m_layer = Field<uint16_t>(pHkBody, 0x4c) & 63;
        Data(body)->field_ac_b4 = 0;
        sub_0905610(body, Locator(pHkBody->field_1a0, Field<__m128>(pHkBody, 0x1e0)));
    }
    sub_090f040(body);
    return ok;
}

static inline uint8_t BucketForPhase(int32_t phase)
{
    return phase < 4 ? 0 : phase == 4 ? 1 : 2;
}

static inline uint8_t MotionBucket(RigidBody* body)
{
    uint8_t bucket = Field<uint8_t>(body, 0x57);
    const Unk_ProcessHandle& h = Field<Unk_ProcessHandle>(body, 0x88);
    if (h.m_pRec && h.m_id) {
        Process* process = h.m_pRec->m_pProcess;
        if (process && process->field_8c == h.m_id && process->field_80 &&
            sub_0a73a90(static_cast<ProcessSnapshot*>(process->field_80))) {
            uint32_t type = Field<uint32_t>(sub_07dc960(), 0x14);
            ProcessSnapshot* snapshot = static_cast<ProcessSnapshot*>(process->field_80);
            if (snapshot && (Field<uint64_t>(snapshot->m_pTypeRecord, 0x20 + (type >> 6) * 8) & HandleMask(type)))
                return BucketForPhase(snapshot->field_4c);
        }
    }
    Unk_ScopedProcessWriteLock lock("", 0, "");
    if (NdGameObject* owner = Owner(body))
        bucket = BucketForPhase(sub_0a7a0e0(&g_1769bb0, owner));
    return bucket;
}

static inline uint32_t DefaultMotion(RigidBody* body)
{
    const Unk_CompositeBodyNode* node = Data(body)->m_pNode;
    void* prototype;
    if (BodyKind(body) == 3) {
        if (!node) {
            if (!Entity(body))
                return 1;
            void* data = Field<void*>(Field<void*>(Entity(body), 0xe8), 0x18);
            return Field<uint8_t>(data, 0x23) == 1 || (Field<uint8_t>(data, 0x20) & 0x10) ? 1 : 3;
        }
        prototype = Field<void*>(Field<void*>(node, 8), 0x30);
    } else {
        prototype = Field<void*>(node, 8);
    }
    uint8_t kind = Field<uint8_t>(prototype, 0x15c);
    return kind == 5 ? 1 : kind == 4 ? 2 : 3;
}

static inline const char* JointLabel(RigidBody* body)
{
    if (!sub_0907c70(body))
        return "???";
    sub_0907c70(body);
    return "";
}

static inline bool CanDrive(RigidBody* body)
{
    sub_08e4320();
    Unk_HkShape* shape = Shape(body);
    if (shape) {
        uint8_t type = Field<uint8_t>(shape, 0xc);
        if (type != 8 && !(Field<uint8_t>(Field<void*>(g_16982c0.m_pWorld, 0xc8), 0x222 + 4 * type) & 0x80)) {
            sub_0bedd70("Rigid body is not convex. Cannot set it physics-driven. Actor %s rigid body %s\n",
                "", JointLabel(body));
            sub_08e43c0();
            return false;
        }
    }
    sub_08e43c0();
    if (Field<float>(Entity(body), 0x22c) == 0.0f && !Field<void*>(Entity(body), 0x278)) {
        if (BodyKind(body) == 3)
            sub_0947d40(Data(body));
        sub_0bedd70("Rigid body has no mass. Cannot set it physics-driven. Actor %s rigid body %s\n",
            "", JointLabel(body));
        return false;
    }
    return true;
}

// @func 0x00908d70
bool sub_0908d70(RigidBody* body, uint32_t motion)
{
    sub_08e9780(body);
    if (motion == 8)
        motion = DefaultMotion(body);
    if (Data(body)->m_layer == 10 && (motion | 2) != 2) {
        sub_08e9790(body);
        return false;
    }
    sub_0a6c590(body, motion == 3 ? 2 : MotionBucket(body));
    if (Entity(body)) {
        if (Data(body)->field_ac_16 == motion) {
            sub_08e9790(body);
            return true;
        }
        if (motion == 3 && !CanDrive(body)) {
            sub_08e9790(body);
            return false;
        }
        if (Listener(body)) {
            sub_08e9790(body);
            typedef bool (*ChangeFn)(void*, RigidBody*, uint32_t);
            void* listener = Listener(body);
            bool accepted = Slot<ChangeFn>(listener, 0x10)(listener, body, motion);
            sub_08e9780(body);
            if (!accepted && motion) {
                sub_08e9790(body);
                return true;
            }
        }
    }
    Data(body)->field_ac_16 = motion;
    sub_0909190(body);
    sub_08e9790(body);
    return true;
}

// @func 0x009092c0
void SetKeyframedReporting(RigidBody* body, bool enable)
{
    RECON_ASSERT(Entity(body), "m_pHkBody", RB_FILE, "SetKeyframedReporting", 0x845);
    if (Data(body)->field_ac_16 != 2 && !enable)
        return;
    sub_09094f0(body, enable);
    bool inWorld = Field<void*>(Entity(body), 0x10) != NULL;
    if (inWorld)
        sub_08e3df0();
    Data(body)->field_ac_16 = 2;
    sub_0f6acc0(Entity(body), 4, 1, 0);
    if (inWorld) {
        Field<uint8_t>(Entity(body), 0x4a) = enable ? 9 : 1;
        sub_0f73d00(g_16982c0.m_pWorld, Entity(body), 0, 1);
        sub_09076a0(body, sub_0a7a0e0(&g_1769bb0, Owner(body)));
        sub_08e40f0();
    } else {
        Data(body)->field_ac_18 = enable ? 9 : 1;
    }
}

// @func 0x0090ae60
Unk_Vec4 sub_090ae60(RigidBody* body, Unk_Vec4 point)
{
    __m128 pos = body->m_loc.m_pos.m;
    __m128 offset = Entity(body) ? Field<__m128>(Entity(body), 0x1f0) : _mm_setzero_ps();
    __m128 center = _mm_add_ps(UnkQ_Rotate(body->m_loc.m_rot.m, offset), pos);
    Unk_Vec4 linear = sub_0909b20(body);
    Unk_Vec4 angular = sub_0909ab0(body);
    __m128 r = _mm_sub_ps(point.m, center);
    __m128 cross = _mm_sub_ps(_mm_mul_ps(angular.m, _mm_permute_ps(r, 9)),
                              _mm_mul_ps(r, _mm_permute_ps(angular.m, 9)));
    return _mm_add_ps(_mm_permute_ps(cross, 9), linear.m);
}

static inline Unk_Vec4 MatrixVector(const Unk_Mat33& matrix, __m128 v)
{
    __m128 out = _mm_setzero_ps();
    for (int i = 0; i < 3; ++i)
        out[i] = v[0] * matrix.m[i][0] + v[1] * matrix.m[i][1] + v[2] * matrix.m[i][2];
    return out;
}

// @func 0x0090baa0
void sub_090baa0(RigidBody* body, const Unk_Vec4* momentum, const Unk_Vec4* angularMomentum)
{
    if (g_16ce941)
        return;
    float mass = sub_0a6ca20(body);
    __m128 linear = momentum->m;
    Unk_Mat33 inverse = sub_0a6ca80(body);
    if (!g_16ce941) {
        Unk_Vec4 velocity(_mm_mul_ps(UnkV_RecipNR(_mm_set1_ps(mass)), linear));
        Unk_Vec4 omega = MatrixVector(inverse, angularMomentum->m);
        sub_0909b90(body, &velocity, &omega);
    }
}

// @func 0x0090c170
void sub_090c170(RigidBody* body)
{
    if (!Data(body)->field_ac_b2 && sub_08e97a0(Data(body)))
        ReadVelocities(body);
}

// @func 0x0090d2f0
void sub_090d2f0(RigidBody* body)
{
    NdGameObject* owner = Owner(body);
    if (owner && !(Field<uint32_t>(body, 0xac) & 0x800))
        owner->sub_07cdd90(sub_090b000(body));
}

// @func 0x0090d510
void sub_090d510(void* p)
{
    RigidBody* body = static_cast<RigidBody*>(p);
    NdGameObject* owner = Owner(body);
    if (owner && sub_07dcc00(owner) && sub_090cb60(body) > 0)
        sub_090d2f0(body);
}

// @func 0x0090d5c0
void sub_090d5c0(RigidBody* body)
{
    NdGameObject* owner = Owner(body);
    if (owner && !sub_07dcc00(owner) && sub_090cb60(body) > 0)
        sub_090d2f0(body);
}

static inline void ReplayContact(RigidBody* body, Unk_HkRigidBody* self, Unk_HkRigidBody* other,
                                 const Unk_ContactCallbackInfo& info, uint32_t i)
{
    // Build the temporary contact event around the first close point of the
    // pair. The listener receives it synchronously, before the pair callback.
    alignas(16) uint8_t output[0x30b0];
    alignas(16) uint8_t event[0x800];
    Field<uint32_t>(output, 0x3030) = 0x7f7fffee;
    Field<uint32_t>(output, 0x3050) = 0;
    Field<uint32_t>(output, 0x3054) = 0;
    Field<void*>(output, 8) = Field<void*>(self, 0x128);
    void* input = Field<void*>(g_16982c0.m_pWorld, 0xb8);
    void* manager = Field<void*>(info.m_pEvent, 0x820);
    memcpy(event, info.m_pEvent, 16);
    void* points = Field<void*>(info.m_pEvent, 0x18);
    uint8_t* point = static_cast<uint8_t*>(points) + 0x10 + i * 0x30;
    void* properties = Slot<void* (*)(void*, uint16_t)>(manager, 0x58)(manager, Field<uint16_t>(point, 0x20));
    Field<uint32_t>(event, 0x10) = 1;
    Field<void*>(event, 0x20) = point;
    Field<void*>(event, 0x28) = NULL;
    Field<void*>(event, 0x30) = properties;
    Field<uint32_t>(event, 0x38) = 0;
    Field<uint32_t>(event, 0x3c) = 0;
    Field<void*>(event, 0x40) = manager;
    Field<void*>(event, 0x48) = input;
    Field<void*>(event, 0x50) = output;
    Unk_ContactCallbackInfo contact(event, false);
    Slot<ContactFn>(Listener(body), 0x18)(Listener(body), body, self, other, contact);
}

// @func 0x0090a1d0
void sub_090a1d0(RigidBody* body, Unk_HkRigidBody* self, Unk_HkRigidBody* other, const Unk_ContactCallbackInfo& info)
{
    if (RefFlag(body) && uint8_t(Field<uint8_t>(self, 0x15c) | 1) != 5 && Moving(other)) {
        uint8_t* points = Field<uint8_t*>(info.m_pEvent, 0x18);
        uint32_t count = (Field<uint8_t*>(points, 0) - (points + 16)) / 0x30;
        for (uint32_t i = 0; i < count; ++i) {
            if (Field<float>(points, i * 0x30 + 0x2c) <= 0.01f) {
                sub_0903d50(body);
                if (Listener(body))
                    ReplayContact(body, self, other, info, i);
                break;
            }
        }
    }
    if (void* listener = Listener(body))
        Slot<ContactFn>(listener, 0x20)(listener, body, self, other, info);
    if (Effects(body))
        sub_0933920(Effects(body), body, self, other, info);
}

static inline bool QueueImpulse(RigidBody* body, const Unk_Vec4& impulse, const Unk_Vec4& torque)
{
    uint32_t i = 0;
    while (i < g_16ce330.count && g_16ce330.entries[i].handle.ToBody() != body)
        ++i;
    if (i == g_16ce330.count) {
        if (i >= 32) {
            sub_090aba0(body);
            return false;
        }
        Unk_935Impulses::Entry& entry = g_16ce330.entries[i];
        RigidBodyHandle h;
        sub_0a6dec0(&h, body);
        entry.handle.m_id = h.m_id;
        entry.handle.m_pBody = h.m_pBody;
        entry.impulse = impulse;
        entry.torque = torque;
        ++g_16ce330.count;
    } else {
        Unk_935Impulses::Entry& entry = g_16ce330.entries[i];
        entry.impulse.m = _mm_add_ps(entry.impulse.m, impulse.m);
        entry.torque.m = _mm_add_ps(entry.torque.m, torque.m);
    }
    return true;
}

static inline void AddMomentum(RigidBody* body, const Unk_Vec4& impulse, const Unk_Vec4& torque)
{
    __m128 linear = impulse.m;
    float inv = sub_0a6cba0(body);
    for (int i = 0; i < 3; ++i)
        Data(body)->field_bc[i] += inv * linear[i];
    Unk_Mat33 inertia = sub_0a6ca80(body);
    Unk_Vec4 angular = MatrixVector(inertia, torque.m);
    for (int i = 0; i < 3; ++i)
        Data(body)->field_b0[i] += angular.m[i];
    Data(body)->field_ac_b2 = 1;
    sub_0909190(body);
}

static inline void WakeEntity(RigidBody* body)
{
    sub_08e3df0();
    sub_0f69180(Entity(body));
    sub_08e40f0();
}

// @func 0x0090bda0
void sub_090bda0(RigidBody* body, Unk_Vec4 impulse, Unk_Vec4 torque)
{
    if (g_16ce941)
        return;
    if (RefFlag(body) && QueueImpulse(body, impulse, torque)) {
        if (Entity(body))
            WakeEntity(body);
        else
            Field<uint8_t>(body, 0xad) |= 0x10;
        return;
    }
    sub_08e9780(body);
    if (Entity(body))
        sub_090c170(body);
    AddMomentum(body, impulse, torque);
    sub_08e9790(body);
}

static inline __m128 PointTorque(__m128 point, __m128 center, __m128 impulse)
{
    __m128 r = _mm_sub_ps(point, center);
    return _mm_permute_ps(_mm_sub_ps(_mm_mul_ps(r, _mm_permute_ps(impulse, 9)),
                                      _mm_mul_ps(impulse, _mm_permute_ps(r, 9))), 9);
}

// @func 0x0090c2c0
void sub_090c2c0(RigidBody* body, const Unk_Vec4* point, const Unk_Vec4* impulse)
{
    if (g_16ce941 || !Entity(body) || Data(body)->field_ac_16 != 3)
        return;
    __m128 center = _mm_add_ps(UnkQ_Rotate(body->m_loc.m_rot.m, Field<__m128>(Entity(body), 0x1f0)),
                              body->m_loc.m_pos.m);
    if (RefFlag(body) && QueueImpulse(body, *impulse, PointTorque(point->m, center, impulse->m))) {
        WakeEntity(body);
        return;
    }
    sub_08e9780(body);
    sub_090c170(body);
    __m128 force = impulse->m;
    float inv = sub_0a6cba0(body);
    for (int i = 0; i < 3; ++i)
        Data(body)->field_bc[i] += inv * force[i];
    Unk_Mat33 inertia = sub_0a6ca80(body);
    Unk_Vec4 angular = MatrixVector(inertia, PointTorque(point->m, center, impulse->m));
    for (int i = 0; i < 3; ++i)
        Data(body)->field_b0[i] += angular.m[i];
    Data(body)->field_ac_b2 = 1;
    sub_0909190(body);
    sub_08e9790(body);
}

// @func 0x0090c780
void sub_090c780(RigidBody* body, const Unk_Vec4* origin, const Unk_Vec4* strength, const Unk_Vec4* radius, bool falloff)
{
    if (!Entity(body) || (Data(body)->field_ac_16 != 3 && !sub_0947730(Data(body))))
        return;
    Unk_Vec4 point;
    Unk_Vec4 pos = *origin;
    if (!sub_0929630(Entity(body), &pos, &point, radius->m[0]))
        return;
    __m128 delta = _mm_sub_ps(point.m, origin->m);
    // Q14: swapped-pair add order of the original's horizontal sum.
    __m128 distance = UnkV_SafeSqrt(UnkV_Dot3P(delta, delta));
    __m128 scale = falloff ? _mm_max_ps(_mm_setzero_ps(), _mm_sub_ps(radius->m, distance)) : _mm_set1_ps(1.0f);
    if (scale[0] == 0.0f)
        return;
    __m128 force = _mm_mul_ps(scale, strength->m);
    float mass = sub_0f6d530(reinterpret_cast<uint8_t*>(Entity(body)) + 0x150);
    __m128 direction = _mm_mul_ps(UnkV_RecipNR(distance), delta);
    Unk_Vec4 impulse(_mm_mul_ps(_mm_min_ps(force, _mm_set1_ps(mass * g_15208b8)), direction));
    Unk_ImpulseRequest req;
    req.m_point = point;
    req.field_10 = direction;
    req.field_20 = force;
    req.field_30 = force;
    req.field_40 = _mm_sub_ps(radius->m, distance);
    req.field_50 = _mm_set1_ps(0.5f);
    req.field_60 = _mm_setzero_ps();
    req.field_70 = 0;
    req.field_78 = NULL;
    if (!sub_09477b0(Data(body), &req))
        sub_090c2c0(body, &point, &impulse);
}

// @func 0x0090c9b0
bool sub_090c9b0(const RigidBody* body, Locator* loc)
{
    if (!loc || !Entity(body))
        return false;
    const Locator& old = body->m_locPrev;
    Locator relative(UnkQ_InvRotate(old.m_rot.m, _mm_sub_ps(loc->m_pos.m, old.m_pos.m)),
                     UnkQ_Mul(UnkQ_Conj(old.m_rot.m), loc->m_rot.m));
    *loc = Compose(body->m_loc, relative);
    return true;
}

static inline Locator GameLocator(__m128 p, __m128 r)
{
    const Unk_HkQTransform& ws = g_16982c0.m_ws.m_qTrans;
    __m128 q = ws.m_rotation;
    __m128 scale = _mm_add_ps(_mm_xor_ps(g_1c06690[16], _mm_set1_ps(-0.0f)), UnkV_Splat3(_mm_mul_ps(q, q)));
    __m128 t = _mm_add_ps(_mm_mul_ps(q, _mm_dp_ps(q, p, 0x7f)), _mm_mul_ps(p, scale));
    t = _mm_add_ps(_mm_mul_ps(UnkV_Splat3(q), Cross(q, p)), t);
    __m128 v = _mm_add_ps(_mm_mul_ps(q, UnkV_Splat3(r)), _mm_add_ps(_mm_mul_ps(r, UnkV_Splat3(q)), Cross(q, r)));
    __m128 w = _mm_sub_ps(UnkV_Splat3(_mm_mul_ps(r, q)), _mm_dp_ps(q, r, 0x7f));
    return Locator(_mm_add_ps(_mm_add_ps(t, t), ws.m_translation), _mm_blend_ps(v, w, 8));
}

static inline __m128 PhysicsDirection(__m128 v)
{
    Unk_HkQTransform input, output;
    input.m_rotation = v;
    output.sub_0e24cf0(g_16982c0.m_ws.m_qTrans, input);
    return output.m_rotation;
}

// @func 0x0090b620
Locator sub_090b620(RigidBody* body, const Locator& loc)
{
    const Unk_HavokWorldSpace& ws = g_16982c0.m_ws;
    __m128 linear = CachedVelocity(Data(body)->field_bc).m;
    __m128 angular = CachedVelocity(Data(body)->field_b0).m;
    Unk_HkQTransform relative = RelativeTransform(loc);
    __m128 offset = GameDirection(relative.m_translation);
    linear = PhysicsDirection(_mm_sub_ps(_mm_sub_ps(linear, Cross(ws.field_70, offset)), ws.field_60));
    angular = PhysicsDirection(_mm_sub_ps(angular, ws.field_70));
    float dt = g_16982c0.field_5a0;
    __m128 position = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(dt), linear), relative.m_translation);
    __m128 rotation = relative.m_rotation;
    __m128 square = UnkV_Dot3(angular, angular);
    __m128 inv = UnkV_RsqrtNR(square);
    __m128 speed = _mm_and_ps(_mm_mul_ps(square, inv), _mm_cmple_ps(_mm_set1_ps(__FLT_MIN__), square));
    if (!_mm_movemask_ps(_mm_add_ps(speed, _mm_set1_ps(-0.01f)))) {
        float half = dt * speed[0] * 0.5f;
        __m128 axis = _mm_blend_ps(_mm_mul_ps(angular, inv), _mm_setzero_ps(), 8);
        __m128 xyz = _mm_mul_ps(axis, _mm_set1_ps(_FSin(half, 0)));
        __m128 delta = _mm_blend_ps(_mm_set1_ps(_FSin(half, 1)), xyz, 7);
        delta = _mm_mul_ps(delta, UnkV_RsqrtNR(UnkV_Dot4(delta, delta)));
        rotation = UnkQ_Mul(rotation, delta);
    }
    return GameLocator(position, rotation);
}

static inline bool PlatformMoved(RigidBody* platform)
{
    return platform &&
        ((_mm_movemask_ps(_mm_cmpeq_ps(platform->m_loc.m_pos.m, platform->m_locPrev.m_pos.m)) & 7) != 7 ||
          _mm_movemask_ps(_mm_cmpeq_ps(platform->m_loc.m_rot.m, platform->m_locPrev.m_rot.m)) != 15);
}

static inline int32_t ConsumeChange(RigidBody* body)
{
    uint32_t& flags = Field<uint32_t>(body, 0xac);
    bool changed = (flags & 0x8000000) != 0;
    flags &= ~0x8000000u;
    return changed ? 2 : 1;
}

// @func 0x0090cb60
int32_t sub_090cb60(RigidBody* body)
{
    Unk_HkRigidBody* e = Entity(body);
    if (!e)
        return 0;
    if (Field<uint32_t>(body, 0xac) & 0x800) {
        int32_t status = ConsumeChange(body);
        if (status == 2) {
            Locator loc;
            GetGameLocatorWs(body, &loc, 1);
            sub_0908ce0(body, loc);
        }
        return status;
    }
    if (!Field<void*>(e, 0x10))
        return 0;
    uint32_t kind = Data(body)->field_ac_16;
    if (kind != 3 && !(kind == 2 && (Field<uint32_t>(body, 0xac) & 0x10000000))) {
        if (kind == 1)
            return ConsumeChange(body);
        if (kind != 2 || BodyKind(body) != 3)
            return 0;
        if (Field<void*>(body, 0xe8)) {
            void* data = Field<void*>(Field<void*>(e, 0xe8), 0x18);
            if (!(Field<uint8_t>(data, 0x20) & 4))
                return 0;
        }
        return ConsumeChange(body);
    }
    if (Effects(body)) {
        __builtin_prefetch(Effects(body));
        __builtin_prefetch(reinterpret_cast<char*>(Effects(body)) + 0x80);
    }
    RigidBody* platform = NULL;
    bool moved = false;
    bool attached = sub_08e1c40() != NULL;
    if (!attached) {
        platform = Field<RigidBodyHandle>(body, 0x108).ToBody();
        moved = PlatformMoved(platform);
    }
    bool active = sub_0f69160(Entity(body));
    bool changed = active || (Field<uint32_t>(body, 0xac) & 0x8000000) || moved;
    uint32_t& flags = Field<uint32_t>(body, 0xac);
    flags = (flags & ~0x8000000u) | (active << 27);
    if ((changed || (attached && g_16982c0.m_ws.field_80)) && !(flags & 2)) {
        e = Entity(body);
        Locator loc = GameLocator(e->field_1a0, Field<__m128>(e, 0x1e0));
        if (Field<uint8_t>(e, 0x15c) == 4) {
            sub_090c170(body);
            loc = sub_090b620(body, loc);
        } else if (moved) {
            if (Field<uint8_t>(body, 0x105) & 2)
                sub_090c9b0(platform, &loc);
            sub_0a6c7a0(body, platform);
        }
        sub_0905610(body, loc);
    }
    sub_0a6c750(body);
    return changed ? 2 : 1;
}

static inline __m128 MotionInvLength(__m128 square)
{
    __m128 r = _mm_rsqrt_ps(square);
    return _mm_mul_ps(_mm_mul_ps(r, _mm_set1_ps(0.5f)),
        _mm_sub_ps(_mm_set1_ps(3.0f), _mm_mul_ps(r, _mm_mul_ps(square, r))));
}

static inline __m128 AngularChange(__m128 now, __m128 prev, __m128 rate)
{
    __m128 v = _mm_add_ps(_mm_mul_ps(now, UnkV_Splat3(prev)),
                          _mm_sub_ps(Cross(prev, now), _mm_mul_ps(UnkV_Splat3(now), prev)));
    __m128 delta = _mm_blend_ps(v, _mm_dp_ps(now, prev, 0xff), 8);
    delta = _mm_mul_ps(delta, MotionInvLength(_mm_dp_ps(delta, delta, 0xff)));
    __m128 square = _mm_dp_ps(delta, delta, 0x7f);
    if (!(square[0] > g_1c06690[32][0]))
        return _mm_setzero_ps();
    float w = __builtin_fabsf(delta[3]);
    float angle = w >= 1.0f ? 0.0f : acosf(w);
    __m128 axis = _mm_mul_ps(delta, _mm_andnot_ps(_mm_cmple_ps(square, _mm_setzero_ps()), MotionInvLength(square)));
    if (delta[3] < 0.0f)
        axis = _mm_xor_ps(axis, _mm_set1_ps(-0.0f));
    return _mm_mul_ps(rate, _mm_mul_ps(_mm_set1_ps(angle + angle), axis));
}

// @func 0x0090d670
void sub_090d670(RigidBody* body)
{
    NdGameObject* owner = Owner(body);
    if (!owner || !Entity(body))
        return;
    sub_08e9780(body);
    bool inWorld = Field<void*>(Entity(body), 0x10) != NULL;
    uint8_t motion = inWorld ? Field<uint8_t>(Entity(body), 0x15c) : 0;
    if (motion == 4 || ((Data(body)->field_56 & 1) && motion == 5 && !(Field<uint32_t>(body, 0xac) & 0x10000000)) ||
        (!motion && !(Field<uint8_t>(owner, 0x2f0) & 0x10))) {
        if (!Data(body)->field_ac_b1) {
            Locator loc;
            GetGameLocatorWs(body, &loc, 0);
            sub_0908ce0(body, loc);
        }
        sub_0a6c750(body);
        inWorld = Field<void*>(Entity(body), 0x10) != NULL;
    }
    if (!inWorld && Data(body)->field_ac_16 != 3 && !Data(body)->field_ac_b2 && g_16982c0.field_5a0 > __FLT_EPSILON__) {
        const Unk_HavokWorldSpace& ws = g_16982c0.m_ws;
        Unk_HkQTransform now = RelativeTransform(body->m_loc, ws.m_qTrans);
        Unk_HkQTransform prev = RelativeTransform(body->m_locPrev, ws.m_qPrev);
        __m128 rate = _mm_set1_ps(g_16982c0.field_59c);
        __m128 linear = _mm_mul_ps(_mm_sub_ps(now.m_translation, prev.m_translation), rate);
        __m128 angular = AngularChange(now.m_rotation, prev.m_rotation, rate);
        linear = _mm_add_ps(GameDirection(linear), ws.field_60);
        linear = _mm_add_ps(Cross(ws.field_70, GameDirection(now.m_translation)), linear);
        angular = _mm_add_ps(GameDirection(angular), ws.field_70);
        memcpy(Data(body)->field_bc, &linear, 12);
        memcpy(Data(body)->field_b0, &angular, 12);
    }
    sub_08e9790(body);
}

// @func 0x009100a0
void sub_09100a0()
{
    g_16cc980[0].next = NULL;
    g_16cc980[0].count = 0;
    g_16cca10[0].width = 0;
    sub_090f660(&g_16cca10[0]);
    g_16cca80.width = 0;
    sub_090f660(&g_16cca80);
    memset(g_16ccb00, 0, sizeof(g_16ccb00));
    memset(g_16cd700, 0, sizeof(g_16cd700));
    __sync_lock_test_and_set(&g_16cdb00.m_word, 0);
    g_16cdb00.field_10 = 0;
    memset(g_16cdb28, 0, sizeof(g_16cdb28));
    memset(g_16cdf28, 0, 0x400);
    for (int i = 0; i < 32; ++i) {
        g_16ce330.entries[i].handle.m_pBody = NULL;
        g_16ce330.entries[i].handle.m_id = 0;
    }
    g_16ce330.count = 0;
}

static inline bool ValidOwner(const RigidBody* body)
{
    const Unk_ProcessHandle& h = Field<Unk_ProcessHandle>(body, 0x88);
    return h.m_pRec && h.m_id && h.m_pRec->m_pProcess && h.m_pRec->m_pProcess->field_8c == h.m_id;
}

static inline void SetRefGravity(RigidBody* body, bool active)
{
    Field<uint16_t>(Entity(body), 0x282) = active ? 0x3f80 : 0;
    if (active)
        Field<uint8_t>(body, 0x104) &= ~4;
}

static inline bool AddToWorld(RigidBody* body, int32_t requested, Unk_HkQTransform relative)
{
    if (requested == 1) {
        Locator fixed = GameLocator(relative.m_translation, relative.m_rotation);
        relative.m_translation = fixed.m_pos.m;
        relative.m_rotation = fixed.m_rot.m;
    }
    sub_0f6b4d0(Entity(body), &relative.m_translation);
    sub_0f6b500(Entity(body), &relative.m_rotation);
    if (requested == 2 && Field<uint8_t>(Entity(body), 0x15c) == 4 && Data(body)->field_ac_18 == 9) {
        Field<uint8_t>(Entity(body), 0x4a) = 9;
        Data(body)->field_ac_b5 = 0;
    }
    uint32_t flags = Field<uint32_t>(body, 0xac);
    __m128 linear = Field<__m128>(Entity(body), 0x230);
    __m128 angular = Field<__m128>(Entity(body), 0x240);
    bool active = !(flags & 0x20000000) && ((flags & 0x1000) ||
        _mm_cvtss_f32(_mm_dp_ps(linear, linear, 0x7f)) > 0.001f ||
        _mm_cvtss_f32(_mm_dp_ps(angular, angular, 0x7f)) > 0.001f);
    if (requested == 3 && RefFlag(body))
        SetRefGravity(body, active);
    uint32_t filterBits = Field<uint32_t>(Entity(body), 0x4c);
    RECON_ASSERT(filterBits != 0xffffffff, "filterBits != 0xffffffff", RB_FILE, "ApplyMotionType", 0xe5d);
    uint16_t index = body->m_handleIndex;
    if (Field<uint8_t>(body, 0x104) & 8) {
        Field<uint32_t>(Entity(body), 0x4c) = 0xffffffff;
        g_16cdf28[index >> 6] |= HandleMask(index);
    } else {
        g_16cdf28[index >> 6] &= ~HandleMask(index);
    }
    sub_0f74940(g_16982c0.m_pWorld, Entity(body), active);
    Field<uint32_t>(Entity(body), 0x4c) = filterBits;
    if (!Field<void*>(Entity(body), 0x10))
        return false;
    if ((Field<uint16_t>(body, 0x104) & 3) != 3)
        sub_090bd60(body, false);
    return true;
}

static inline void MakeDynamic(RigidBody* body, int32_t previous)
{
    if (Data(body)->field_ac_18 != -1) {
        RECON_ASSERT(Data(body)->field_ac_18 <= 4 || Data(body)->field_ac_18 == 7,
            "m_requestedQualityType <= HK_COLLIDABLE_QUALITY_MOVING || m_requestedQualityType == HK_COLLIDABLE_QUALITY_USER",
            RB_FILE, "ApplyMotionType", 0xeb3);
        Field<int16_t>(Entity(body), 0x280) = Data(body)->field_ac_18;
        if (uint8_t(Field<uint8_t>(Entity(body), 0x15c) | 1) != 5)
            Field<int8_t>(Entity(body), 0x4a) = Data(body)->field_ac_18;
        Data(body)->field_ac_b5 = 0;
    }
    sub_0f6acc0(Entity(body), 1, 1, 0);
    RECON_ASSERT(uint8_t(Field<uint8_t>(Entity(body), 0x15c) | 1) != 5,
        "!m_pHkBody->isFixedOrKeyframed()", RB_FILE, "ApplyMotionType", 0xec1);
    if (Field<uint8_t>(&g_16982c0, 0x60c) && !(Field<uint8_t>(body, 0xaf) & 1) &&
        Field<uint8_t>(Entity(body), 0x4a) != 2) {
        void* action = AllocateHkObject(0x58);
        sub_08e9440(action, Entity(body));
        sub_0f75440(g_16982c0.m_pWorld, action);
        reinterpret_cast<Unk_HkReferencedObject*>(action)->sub_0e26d90();
    }
    if (previous && RefFlag(body))
        SetRefGravity(body, sub_0f69160(Entity(body)));
    if (Field<uint8_t>(body, 0x104) & 0x80) {
        Unk_HkRigidBody* entity = Entity(body);
        sub_0f748d0(g_16982c0.m_pWorld, &entity, 1, 4);
        Field<uint8_t>(body, 0x104) &= 0x7f;
    }
}

// @func 0x0090e530
void ApplyMotionType(RigidBody* body, Unk_CompositeBodyData** composites, uint32_t* count)
{
    if (!Entity(body))
        return;
    RECON_ASSERT(sub_08e4420(), "HavokIsMarkedForWrite()", RB_FILE, "ApplyMotionType", 0xe11);
    Verify(body);
    int32_t old = sub_08e97a0(Data(body));
    int32_t requested = Data(body)->field_ac_16;
    if (old != requested) {
        if (void* composite = Field<void*>(body, 0x98))
            OnApplyMotionType(composite, Data(body), old, requested);
        Unk_HkQTransform relative = RelativeTransform(body->m_loc);
        if (!requested) {
            if (old) {
                Verify(body);
                sub_0f736c0(g_16982c0.m_pWorld, Entity(body));
                Verify(body);
            }
        } else {
            sub_08e9800(Entity(body), Data(body)->m_layer, false);
            Data(body)->field_ac_b4 = 0;
            if (!old && !AddToWorld(body, requested, relative)) {
                sub_090f040(body);
                return;
            }
            if (requested == 3) {
                MakeDynamic(body, old);
            } else if (requested == 2) {
                if (Data(body)->field_56 & 1) {
                    sub_0f6acc0(Entity(body), 5, 1, 0);
                    RECON_ASSERT(Field<uint8_t>(Entity(body), 0x15c) == 5,
                        "m_pHkBody->getMotionType() == hkpMotion::MOTION_FIXED", RB_FILE, "ApplyMotionType", 0xe92);
                } else {
                    sub_0f6acc0(Entity(body), 4, 1, 0);
                    RECON_ASSERT(Field<uint8_t>(Entity(body), 0x15c) == 4,
                        "m_pHkBody->getMotionType() == hkpMotion::MOTION_KEYFRAMED", RB_FILE, "ApplyMotionType", 0xe97);
                }
            } else {
                RECON_ASSERT(requested == 1, "requestedMotionType == kRigidBodyMotionTypeFixed",
                    RB_FILE, "ApplyMotionType", 0xee6);
                if (ValidOwner(body))
                    sub_0f6acc0(Entity(body), 5, 1, 0);
                else
                    RECON_ASSERT(Field<uint8_t>(Entity(body), 0x15c) == 5,
                        "m_pHkBody->getMotionType() == hkpMotion::MOTION_FIXED", RB_FILE, "ApplyMotionType", 0xeee);
            }
        }
        if (!old || !requested) {
            if (Unk_CompositeBodyData* composite = Field<Unk_CompositeBodyData*>(body, 0x98)) {
                uint32_t i = 0;
                while (i < *count && composites[i] != composite)
                    ++i;
                if (i == *count)
                    composites[(*count)++] = composite;
            }
        }
        sub_090a7e0(body);
        if (Data(body)->m_layer == 2) {
            if (requested)
                HavokRegisterFgWaterBody(Entity(body));
            else
                sub_09352b0(Entity(body));
        }
    }
    sub_090f040(body);
}

static inline NdGameObjectSnapshot* OwnerSnapshot(const RigidBody* body)
{
    if (!ValidOwner(body))
        return NULL;
    Process* process = Field<Unk_ProcessHandle>(body, 0x88).m_pRec->m_pProcess;
    if (!process->field_80 || !sub_0a73a90(static_cast<ProcessSnapshot*>(process->field_80)))
        return NULL;
    uint32_t type = Field<uint32_t>(sub_07dc960(), 0x14);
    NdGameObjectSnapshot* snapshot = static_cast<NdGameObjectSnapshot*>(process->field_80);
    if (!snapshot || !(Field<uint64_t>(snapshot->m_pTypeRecord, 0x20 + (type >> 6) * 8) & HandleMask(type)))
        return NULL;
    return snapshot;
}

static inline Locator PackedJoint(Unk_AnimDataSub28* cache, int32_t joint)
{
    const __m128* packed = sub_09f6910(cache) + joint * 3;
    __m128 a = packed[0], b = packed[1], c = packed[2], d = _mm_set_ps(1, 0, 0, 0);
    _MM_TRANSPOSE4_PS(a, b, c, d);
    Unk_Mat44 jointMatrix;
    jointMatrix.row[0] = a;
    jointMatrix.row[1] = b;
    jointMatrix.row[2] = c;
    jointMatrix.row[3] = d;
    Unk_Mat44 m = sub_0cd0c90(jointMatrix);
    __m128 pos = m.row[3].m;
    for (int i = 0; i < 3; ++i)
        m.row[i].m[3] = 0;
    m.row[3].m[3] = 1;
    Unk_Vec4 rotation;
    sub_0cd1060(&rotation, m);
    __m128 q = _mm_mul_ps(rotation.m, UnkV_RsqrtNR(UnkV_Dot4(rotation.m, rotation.m)));
    return Locator(pos, q);
}

static inline void JointLocator(RigidBody* body, Locator* out, bool local, NdGameObjectSnapshot* snapshot,
                                NdGameObject* owner)
{
    BoundFrame& frame = snapshot ? snapshot->m_boundFrame : owner->m_boundFrame;
    if (!BodyKind(body)) {
        *out = frame.GetLocatorWs();
        return;
    }
    int32_t joint = sub_0907c10(body);
    if (joint < 0)
        return;
    void* anim = snapshot ? snapshot->field_118 : sub_07dcab0(owner);
    Unk_AnimDataSub28* cache = &Field<Unk_AnimDataSub28>(anim, 0x28);
    if (snapshot) {
        RECON_ASSERTF(joint < Field<uint16_t>(cache->m_00, 0xc),
            "!pJointCache || joint < pJointCache->GetNumTotalJoints()", RB_FILE, "GetGameLocatorWs", 0x748,
            "RigidBody::GetGameLocatorWs(): '%s' asking for joint %d out of %d total joints!",
            "", joint, Field<uint16_t>(cache->m_00, 0xc));
    } else {
        RECON_ASSERTF(joint < Field<uint16_t>(cache->m_00, 0xc),
            "joint < pJointCache->GetNumTotalJoints()", RB_FILE, "GetGameLocatorWs", 0x770,
            "RigidBody::GetGameLocatorWs(): '%s' asking for joint %d out of %d total joints!",
            (owner->vf_260(), ""), joint, Field<uint16_t>(cache->m_00, 0xc));
    }
    if (!local) {
        *out = *reinterpret_cast<const Locator*>(sub_09f6a80(cache, uint32_t(joint)));
        return;
    }
    *out = frame.GetLocatorWs();
    *out = Compose(*out, PackedJoint(cache, joint));
}

// @func 0x00908300
void GetGameLocatorWs(RigidBody* body, Locator* out, int32_t local)
{
    __m128 identity = _mm_set_ps(1, 0, 0, 0);
    if (!Entity(body)) {
        *out = Locator(_mm_setzero_ps(), identity);
        return;
    }
    RECON_ASSERT(ValidOwner(body), "m_hOwner.HandleValid()", RB_FILE, "GetGameLocatorWs", 0x733);
    RECON_ASSERT(BodyKind(body) != 1 || Field<void*>(body, 0xe8),
        "m_gameLinkage != kLinkedToJoint || m_pCollPiece", RB_FILE, "GetGameLocatorWs", 0x735);
    if (NdGameObjectSnapshot* snapshot = OwnerSnapshot(body)) {
        JointLocator(body, out, uint8_t(local), snapshot, NULL);
    } else {
        Unk_ScopedProcessWriteLock lock(Data(body)->field_88, Data(body)->field_90, "", 0, "");
        JointLocator(body, out, uint8_t(local), NULL, Owner(body));
    }
    __m128 q = out->m_rot.m;
    out->m_rot.m = UnkV_NormalizeOr(q, UnkV_Dot4(q, q), identity);
}

static inline void ExportCachedJoint(Unk_AnimDataSub28* cache, JointMap939* map, int32_t joint, int32_t index)
{
    const Unk_AnimJointXform& xform = sub_09f6900(cache)[joint];
    __m128 transform[3] = {_mm_setzero_ps(), xform.m_rot.m, xform.m_trans.m};
    sub_091a060(map, joint, index, transform, 0);
}

// @func 0x0090dc50
void ExportJointMapping(RigidBody* body, JointMap939* map, int32_t motion, int32_t index)
{
    RECON_ASSERT(BodyKind(body) != 1 || Field<void*>(body, 0xe8),
        "m_gameLinkage != kLinkedToJoint || m_pCollPiece", RB_FILE, "ExportJointMapping", 0xd64);
    uint32_t flags = Field<uint32_t>(body, 0xac);
    if (flags & 0x800) {
        void* anim = sub_07dea90(Owner(body));
        Unk_AnimDataSub28* cache = &Field<Unk_AnimDataSub28>(anim, 0x28);
        if (BodyKind(body) == 1) {
            ExportCachedJoint(cache, map, Field<int32_t>(Field<void*>(body, 0xe8), 0x20), index);
        } else if (BodyKind(body) == 3) {
            Unk_935JointList* list = JointList(body);
            for (int32_t i = 0; i < int32_t(list->count); ++i)
                ExportCachedJoint(cache, map, list->joints[i].index, index);
        }
        return;
    }

    uint32_t kind = BodyKind(body);
    void* piece = Field<void*>(body, 0xe8);
    if ((motion | 2) != 3) {
        if (motion != 2)
            return;
        if (!(flags & 0x10000000) && !(kind == 3 && (!piece ||
            (Field<uint8_t>(Field<void*>(Unk_HkBreakable(Entity(body)), 0x18), 0x20) & 4)))) {
            void* composite = Field<void*>(body, 0x98);
            if (composite && Field<void*>(composite, 0x108) && kind == 1) {
                RECON_ASSERT(piece && Field<int32_t>(piece, 0x20) >= 0,
                    "m_pCollPiece && m_pCollPiece->m_nJoint >= 0", RB_FILE, "ExportJointMapping", 0xdd3);
                sub_091a070(map, Field<int32_t>(piece, 0x20), index, 0);
            }
            return;
        }
    }

    Locator identity(_mm_setzero_ps(), _mm_set_ps(1, 0, 0, 0));
    if (kind == 3) {
        void* shape = Field<void*>(Unk_HkBreakable(Entity(body)), 0x18);
        Unk_935JointList* list = Field<Unk_935JointList*>(shape, 0x70);
        if (!list)
            return;
        if (Field<uint8_t>(shape, 0x23) == 1 || (Field<uint8_t>(shape, 0x20) & 0x10)) {
            if ((flags & 0x10030000) != 0x20000) {
                const Unk_935Joint& root = list->joints[0];
                Locator locator = Compose(identity, Field<Locator>(&root, 0x10));
                sub_0919ef0(map, root.index, index, &locator, 0);
            }
            for (int32_t i = 1; i < int32_t(list->count); ++i) {
                const Unk_935Joint& joint = list->joints[i];
                const Locator& loc = Field<Locator>(&joint, 0x10);
                __m128 transform[3] = {_mm_set1_ps(1), loc.m_rot.m, loc.m_pos.m};
                sub_091a060(map, joint.index, index, transform, 0);
            }
        } else {
            for (int32_t i = 0; i < int32_t(list->count); ++i) {
                const Unk_935Joint& joint = list->joints[i];
                Locator locator = Compose(identity, Field<Locator>(&joint, 0x10));
                sub_0919ef0(map, joint.index, index, &locator, 0);
            }
        }
    } else if (kind == 1) {
        RECON_ASSERT(piece && Field<int32_t>(piece, 0x20) >= 0,
            "m_pCollPiece && m_pCollPiece->m_nJoint >= 0", RB_FILE, "ExportJointMapping", 0xd90);
        sub_0919ef0(map, Field<int32_t>(piece, 0x20), index, &identity, 0);
    } else if (kind == 0) {
        Locator locator = piece ? Compose(identity, Inverse(Field<Locator>(body, 0x60))) : identity;
        sub_0919ef0(map, -1, index, &locator, 0);
    }
}

static inline bool BeginLink(RigidBody* body, NdGameObject* owner, Unk_CompositeBodyData* composite)
{
    Verify(body);
    ResetBody(body, sub_08e4250());
    if (!sub_08e4250())
        return false;
    Data(body)->field_88 = owner ? owner->m_pHandle : NULL;
    Data(body)->field_90 = owner ? owner->field_8c : 0;
    Field<Unk_CompositeBodyData*>(body, 0x98) = composite;
    return true;
}

static inline void SetInitialLocator(RigidBody* body, NdGameObject* owner)
{
    sub_0905dc0(body, true, false);
    sub_09076a0(body, sub_0a7a0e0(&g_1769bb0, owner));
}

// @func 0x00905680
bool InitLinkedToObject(RigidBody* body, NdGameObject* owner, Unk_CompositeBodyData* composite, void* collision, Unk_HkShape* fallback)
{
    bool ok = false;
    if (BeginLink(body, owner, composite)) {
        RECON_ASSERT(Field<uint32_t>(collision, 0x24) > 0, "pCollision->m_numPieces > 0",
                     RB_FILE, "InitLinkedToObject", 0x3c9);
        void*& piece = Field<void*>(body, 0xe8);
        piece = Field<void**>(collision, 0x28)[0];
        RECON_ASSERT(piece, "m_pCollPiece", RB_FILE, "InitLinkedToObject", 0x3d6);
        if (Unk_CompositeBodyNode* node = Field<Unk_CompositeBodyNode*>(piece, 0x30)) {
            if (Field<void*>(node, 8)) {
                CreateHavokRigidBody(body, node, sub_07e53d0(owner), 0);
            } else {
                sub_0bedd70("Init RigidBody but collision data is missing -- consider using 'no-collision' option in Charter...");
                const char* name = owner->vf_30();
                owner->vf_260();
                sub_0bedd70("... obj %s, mesh %s\n", name, "");
            }
        }
        if (Field<int32_t>(piece, 0x20) >= 0) {
            void* anim = sub_07dea90(owner);
            Field<Locator>(body, 0x60) = PackedJoint(&Field<Unk_AnimDataSub28>(anim, 0x28),
                                                     Field<int32_t>(piece, 0x20));
        }
        if (fallback && !Entity(body))
            sub_0904ca0(body, fallback, sub_07e53d0(owner), 0);
        if (Entity(body)) {
            Field<uint8_t>(body, 0xad) &= 0x1f;
            SetInitialLocator(body, owner);
            ok = true;
        }
    }
    sub_090f040(body);
    return ok;
}

// @func 0x00905e90
bool sub_0905e90(RigidBody* body, NdGameObject* owner, Unk_CompositeBodyData* composite, Unk_HkShape* shape)
{
    bool ok = false;
    if (BeginLink(body, owner, composite) && owner) {
        Field<uint8_t>(body, 0xad) &= 0x1f;
        sub_0904ca0(body, shape, sub_07e53d0(owner), 0);
        SetInitialLocator(body, owner);
        ok = true;
    }
    sub_090f040(body);
    return ok;
}

// @func 0x00906350
bool sub_0906350(RigidBody* body, NdGameObject* owner, Unk_CompositeBodyData* composite, void* piece, uint32_t index)
{
    bool ok = false;
    if (BeginLink(body, owner, composite)) {
        Field<uint8_t>(body, 0xf2) = index;
        if (owner && piece) {
            Field<void*>(body, 0xe8) = piece;
            uint32_t& flags = Field<uint32_t>(body, 0xac);
            flags = (flags & ~0xe000u) | 0x2000;
            uint32_t group = sub_07e53d0(owner);
            Unk_CompositeBodyNode* node = Field<Unk_CompositeBodyNode*>(piece, 0x30);
            if (node && Field<void*>(node, 8)) {
                CreateHavokRigidBody(body, node, group, index + 1);
                SetInitialLocator(body, owner);
                ok = true;
            } else if (node) {
                sub_0bedd70("Init RigidBody but collision data is missing -- consider using 'no-collision' option in Charter");
                const char* name = owner->vf_30();
                owner->vf_260();
                sub_0bedd70("... obj %s, mesh %s, joint %u\n", name, "", index);
            }
        }
    }
    sub_090f040(body);
    return ok;
}


static inline Unk_HkShape* MakeCharacterShape(const void* spec, bool transformed)
{
    float radius = Field<float>(spec, 0x20);
    float height = Field<float>(spec, 0x24);
    if (!radius) {
        __m128 half = _mm_setr_ps(Field<float>(spec, 0x28) * 0.5f, height * 0.5f,
                                 Field<float>(spec, 0x2c) * 0.5f, 0);
        Unk_HkShape* box = static_cast<Unk_HkShape*>(AllocateHkObject(0x30));
        sub_0f3e7f0(box, &half, g_1550968);
        if (!Field<uint8_t>(&g_16982c0, 0x612))
            Field<float>(box, 0x18) = 0;
        return box;
    }
    if (!height) {
        Unk_HkShape* sphere = static_cast<Unk_HkShape*>(AllocateHkObject(0x28));
        sub_0f45f30(sphere, radius);
        return sphere;
    }
    __m128 a = _mm_setr_ps(0, height * 0.5f, 0, 0);
    __m128 b = _mm_setr_ps(0, -height * 0.5f, 0, 0);
    if (transformed) {
        const Locator& loc = Field<Locator>(spec, 0);
        __m128 center = UnkQ_Rotate(loc.m_rot.m, loc.m_pos.m);
        a = _mm_blend_ps(_mm_add_ps(center, UnkQ_Rotate(loc.m_rot.m, a)), _mm_setzero_ps(), 8);
        b = _mm_blend_ps(_mm_add_ps(center, UnkQ_Rotate(loc.m_rot.m, b)), _mm_setzero_ps(), 8);
    }
    Unk_HkShape* capsule = static_cast<Unk_HkShape*>(AllocateHkObject(0x40));
    sub_0f3edd0(reinterpret_cast<Unk_971Capsule*>(capsule), &a, &b, radius);
    return capsule;
}

static inline bool SetCharacterJoint(RigidBody* body, NdGameObject* owner, const void* source)
{
    Unk_AttachSystem* points = static_cast<Unk_AttachSystem*>(sub_07e05f0(owner));
    if (!points)
        return false;
    uint8_t point = FindPointIndexById(points, Field<uint32_t>(source, 0x30));
    if (point == 0xff) {
        owner->vf_260();
        sub_0bedd70("Invalid attach point %s for character collision in actor %s\n", "", "");
        return false;
    }
    const Locator& offset = Field<Locator>(source, 0);
    Locator& loc = Field<Locator>(body, 0x60);
    if (uint32_t joint = Field<uint32_t>(source, 0x34)) {
        int32_t jointIndex = sub_07e00e0(owner, joint);
        if (jointIndex < 0) {
            owner->vf_260();
            sub_0bedd70("Invalid joint %s for character collision in actor %s\n", "", "");
            return false;
        }
        if (sub_0a05500(points, point) != jointIndex) {
            owner->vf_260();
            sub_0bedd70("Joint %s does not match attach point %s for character collision in actor %s\n", "", "", "");
            return false;
        }
        loc = offset;
        RECON_ASSERTF(jointIndex <= 0xffff, "jointIndex <= 0xffff", RB_FILE, "InitFromCharacterCollisionBody",
                      0x4cf, "Character collision bound to joint with index higher than 65535");
        Field<uint16_t>(body, 0xf4) = jointIndex;
    } else {
        loc = Locator(UnkQ_Rotate(offset.m_rot.m, offset.m_pos.m), offset.m_rot.m);
        points = static_cast<Unk_AttachSystem*>(sub_07e05f0(owner));
        const Unk_AttachPointSpec& spec = *GetPointSpec(points, point);
        loc = Compose(spec.m_offset, loc);
        RECON_ASSERTF(spec.m_jointIndex <= 0xffff, "spec.m_jointIndex <= 0xffff", RB_FILE, "InitFromCharacterCollisionBody",
                      0x4e9, "Character collision bound to joint with index higher than 65535");
        Field<uint16_t>(body, 0xf4) = spec.m_jointIndex;
    }
    return true;
}

// @func 0x009066e0
bool InitFromCharacterCollisionBody(RigidBody* body, NdGameObject* owner, Unk_CompositeBodyData* composite, void* spec, uint32_t index, uint8_t material, bool probe, bool flag)
{
    uint32_t userData = (uint32_t(material) << 9) | (probe ? 0x4000000 : 0) | (flag ? 0x400000 : 0);
    if (spec && Field<uint8_t>(spec, 0x38)) {
        Unk_HkShape* shape = MakeCharacterShape(spec, true);
        Field<uint64_t>(shape, 0x10) = userData;
        Field<uint8_t>(body, 0xf2) = index;
        Field<void*>(body, 0xe8) = spec;
        bool ok = sub_0905e90(body, owner, composite, shape);
        reinterpret_cast<Unk_HkReferencedObject*>(shape)->sub_0e26d90();
        if (probe)
            Field<uint8_t>(body, 0x104) |= 8;
        return ok;
    }
    bool ok = false;
    if (BeginLink(body, owner, composite)) {
        Field<uint8_t>(body, 0xf2) = index;
        if (owner && SetCharacterJoint(body, owner, spec)) {
            Unk_HkShape* shape = MakeCharacterShape(spec, false);
            uint32_t& flags = Field<uint32_t>(body, 0xac);
            flags = (flags & ~0xe000u) | 0x4000;
            Field<void*>(body, 0xe8) = spec;
            Field<uint64_t>(shape, 0x10) = userData;
            sub_0904ca0(body, shape, sub_07e53d0(owner), index + 1);
            reinterpret_cast<Unk_HkReferencedObject*>(shape)->sub_0e26d90();
            sub_09076a0(body, sub_0a7a0e0(&g_1769bb0, owner));
            if (probe)
                Field<uint8_t>(body, 0x104) |= 8;
            sub_0905dc0(body, true, false);
            ok = true;
        }
    }
    sub_090f040(body);
    return ok;
}
