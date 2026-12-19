// shared/src/gamelib/ndphys/composite-body.cpp (TU 939).
// Joint mapping and management of composite bodies. Body, constraint and
// jointed-body roles inferred from the access patterns and assertions.
#include "unk/assert.h"
#include "unk/ndphys.h"
#include "unk/ndlib-util.h"
#include "unk/game-object.h"
#include "unk/gamelib-script.h"
#include "unk/process.h"
#include "unk/anim-layer.h"

#define COMPOSITE_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/ndphys/composite-body.cpp"

using Composite939 = Unk_CompositeBodyData;
using Body939 = Unk_RigidBodyData;
template<class T> static inline T& Field939(void* p, size_t offset)
{
    return *(T*)((U8*)p + offset);
}
template<class T> static inline const T& Field939(const void* p, size_t offset)
{
    return *(const T*)((const U8*)p + offset);
}
template<class T> static inline T Slot939(void* p, size_t offset)
{
    return Field939<T>(Field939<void*>(p, 0), offset);
}

struct Joint939 {
    I32 joint;
    I32 body;
    __m128 transform[3];
    U32 flags;
};
struct JointMap939 {
    Joint939* entries;
    U32 count;
    U32 range;
    U32 capacity;
    bool dirty;
};
using Compare939 = I32(*)(const Joint939*, const Joint939*);

// @func 0x00919e10
void sub_0919e10(JointMap939* map, U32 capacity)
{
    if (capacity)
        map->entries = (Joint939*)sub_0c810b0(sizeof(Joint939) * capacity, 16);
    else
        map->entries = nullptr;
    map->count = 0;
    map->range = 0;
    map->capacity = capacity;
}

// @func 0x00919e60
void sub_0919e60(JointMap939* dest, const JointMap939* src)
{
    dest->capacity = src->capacity;
    dest->count = src->count;
    dest->range = src->range;
    if (dest->capacity) {
        dest->entries = (Joint939*)sub_0c810b0(sizeof(Joint939) * dest->capacity, 16);
        __builtin_memcpy(dest->entries, src->entries, sizeof(Joint939) * dest->count);
    } else {
        dest->entries = nullptr;
    }
}

// @func 0x00919ed0
void sub_0919ed0(JointMap939* map, intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    uintptr_t p = (uintptr_t)map->entries;
    if (p && p >= lo && p < hi)
        map->entries = (Joint939*)(p + delta);
}

// @func 0x00919f30
void sub_0919f30(JointMap939* map, I32 joint, I32 body, const __m128* transform, U32 flags)
{
    U32 i = 0;
    for (; i < map->count; ++i) {
        auto& row = map->entries[i];
        if (row.joint == 0x7fff)
            break;
        if (row.joint == joint && row.body == body) {
            for (U32 k = 0; k < 3; ++k) row.transform[k] = transform[k];   // row by row [V 0x919fee]
            return;
        }
    }
    if (i == map->count) {
        RECON_ASSERT(i < map->capacity, "m_numJoints < m_maxNumJoints", COMPOSITE_FILE, "AddJoint", 0x9f);
        ++map->count;
    }
    auto& row = map->entries[i];
    row.joint = joint;
    row.body = body;
    for (U32 k = 0; k < 3; ++k) row.transform[k] = transform[k];   // row by row [V 0x919fee]
    row.flags = flags;
    map->dirty = true;
}

// @func 0x00919ef0
void sub_0919ef0(JointMap939* map, I32 joint, I32 body, const Locator* loc, U32 flags)
{
    __m128 transform[] = { _mm_set1_ps(1), loc->m_rot.m, loc->m_pos.m };
    sub_0919f30(map, joint, body, transform, flags);
}

// @func 0x0091a060
void sub_091a060(JointMap939* map, I32 joint, I32 body, const __m128* transform, U32 flags)
{
    sub_0919f30(map, joint, body, transform, flags | 1);
}

// @func 0x0091a070
void sub_091a070(JointMap939* map, I32 joint, I32 body, U32 flags)
{
    // Bit 1 marks a mapping whose transform payload is left uninitialised.
    __m128 unused[3];
    sub_0919f30(map, joint, body, unused, flags | 2);
}

// @func 0x0091a090
void sub_091a090(JointMap939* map, I32 body)
{
    for (U32 i = 0; i < map->count; ++i)
        if (map->entries[i].body == body)
            map->entries[i].joint = 0x7fff;
    map->dirty = true;
}

// @func 0x0091a0d0
I32 sub_091a0d0(const Joint939* a, const Joint939* b)
{
    return a->joint < b->joint ? -1 : 1;
}

static inline void Swap939(Joint939& a, Joint939& b)
{
    Joint939 temp = a;
    a = b;
    b = temp;
}

// @func 0x00922f30
// bigsort.h quicksort instance for the 0x50-byte joint record.
void sub_0922f30(Joint939* entries, U32 n, Compare939 compare, I32* stack, U32 bufferSize)
{
    I32 lo = 0, hi = I32(n) - 1, top = 0;
    for (;;) {
        if (hi - lo < 7) {
            for (I32 i = lo + 1; i <= hi; ++i) {
                Joint939 key = entries[i];
                I32 j = i;
                while (j > 0 && compare(entries + j - 1, &key) > 0) {
                    entries[j] = entries[j - 1];
                    --j;
                }
                entries[j] = key;
            }
            if (!top)
                return;
            hi = stack[top--];
            lo = stack[top--];
            continue;
        }
        auto& mid = entries[lo + 1];
        Swap939(entries[(lo + hi) >> 1], mid);
        if (compare(entries + lo, entries + hi) > 0)
            Swap939(entries[lo], entries[hi]);
        if (compare(&mid, entries + hi) > 0)
            Swap939(mid, entries[hi]);
        if (compare(entries + lo, &mid) > 0)
            Swap939(entries[lo], mid);
        Joint939 pivot = mid;
        I32 i = lo + 1, j = hi;
        for (;;) {
            do { ++i; } while (i <= j && compare(entries + i, &pivot) < 0);
            do { --j; } while (j >= i && compare(entries + j, &pivot) > 0);
            if (j < i)
                break;
            Swap939(entries[i], entries[j]);
        }
        mid = entries[j];
        entries[j] = pivot;
        top += 2;
        RECON_ASSERT(top <= (I32)bufferSize, "jstack <= (I32)bufferSize",
                     ".\\corelib/util/bigsort.h", "QuickSort", 0x4f);
        if (hi - i + 1 >= j - lo) {
            stack[top] = hi;
            stack[top - 1] = i;
            hi = j - 1;
        } else {
            stack[top] = j - 1;
            stack[top - 1] = lo;
            lo = i;
        }
    }
}

// @func 0x0091a220
void sub_091a220(Joint939* entries, U32 n, Compare939 compare)
{
    if (n >= 2) {
        size_t bytes = n * sizeof(Joint939);
        // Q14: 16 spare bytes, then rounded up to 16 [V 0x91a239..0x91a24c].
        auto stack = (uintptr_t)__builtin_alloca(bytes + 16);
        sub_0922f30(entries, n, compare, (I32*)((stack + 15) & ~(uintptr_t)15), bytes);
    }
}

// @func 0x0091a0f0
void sub_091a0f0(JointMap939* map)
{
    if (!map->dirty)
        return;
    sub_091a220(map->entries, map->count, sub_091a0d0);
    while (map->count && map->entries[map->count - 1].joint == 0x7fff)
        --map->count;
    for (U32 i = 1; i < map->count;) {
        if (map->entries[i].joint == map->entries[i - 1].joint) {
            __builtin_memmove(map->entries + i, map->entries + i + 1, (map->count - i - 1) * sizeof(Joint939));
            --map->count;
        } else {
            ++i;
        }
    }
    map->range = map->count ? map->entries[map->count - 1].joint + 1 : 0;
    map->dirty = false;
}

// @func 0x0091a260
void sub_091a260(Composite939* self)
{
    auto p = (U8*)self;
    Field939<U32>(p, 0) = 0;
    __builtin_memset(p + 8, 0, 0x48);
    Field939<I32>(p, 0x50) = -1;
    for (int i = 0xb8; i <= 0xd8; i += 16) {
        Field939<U32>(p, i) = 0;
        Field939<void*>(p, i + 8) = nullptr;
    }
    __builtin_memset(p + 0x70, 0, 32);
    Field939<I32>(p, 0xec) = -1;
    Field939<I32>(p, 0xf0) = -1;
    __builtin_memset(p + 0x98, 0, 32);
    __builtin_memset(p + 0xf8, 0, 0x2c);
    __builtin_memset(p + 0x128, 0, 16);
    p[2] = 8;
    Field939<U16>(p, 0) = 0x4080;
}

static inline void* Jointed939(Composite939* self, U64 i)
{
    auto array = Field939<void**>(self, 0x78);
    return array ? array[i] : nullptr;
}

// @func 0x0091a310
void sub_091a310(Composite939* self)
{
    for (U64 i = 0; i < Field939<U32>(self, 0x2c); ++i) {
        auto p = Field939<void**>(self, 0x78)[i];
        if (p)
            Slot939<void(*)(void*)>(p, 8)(p);
    }
}

// @func 0x0091a360
void* sub_091a360(const Unk_CompositeBody* self, U32 index)
{
    return self->field_80 && index < self->field_38 ? (U8*)self->field_80 + (U64)index*0xac0 : nullptr;
}

struct FxEntry939 { I32 joint; Unk_PhysFx* fx; };

// @func 0x0091a390
void sub_091a390(Composite939* self, RigidBody* body, I32 joint)
{
    auto& fx = Field939<Unk_PhysFx*>(body, 0x48);
    if (fx) {
        sub_0930d10(fx, nullptr);
        fx = nullptr;
    }
    const U32 count = Field939<U32>(self, 0xb8);
    for (U64 i = 0; i < count; ++i) {
        FxEntry939* entries = Field939<FxEntry939*>(self, 0xc0);
        if (entries[i].joint == joint) {
            sub_0930d10(entries[i].fx, body);
            fx = entries[i].fx;
            break;
        }
    }
}

// @func 0x0091a680
void sub_091a680() {}

#include "unk/memory.h"

static Unk_ProcessHandle g_16cea80[256];
static RigidBodyHandle g_16cfa80[256];
static RigidBodyHandle g_16d0a80[2048];
static U64 g_16d8a80;
static U64 g_16d8a90 __attribute__((used));  // Cleared at 0x923820.
static U32 g_16d8aa0, g_16d8aa4, g_16d8aa8;

// @func 0x00923790
void sub_0923790()
{
    // Each loop clears only the pointer and id at +0 and +8.
    for (auto& h : g_16cea80) {
        h.m_pRec = nullptr;
        h.m_id = 0;
    }
    for (auto& h : g_16cfa80) {
        h.m_pBody = nullptr;
        h.m_id = 0;
    }
    for (auto& h : g_16d0a80) {
        h.m_pBody = nullptr;
        h.m_id = 0;
    }
    __atomic_exchange_n(&g_16d8a80, 0, __ATOMIC_SEQ_CST);
    g_16d8a90 = 0;
}

// Uninitialised storage for a handle that 0xa6dec0 fills: the caller never clears it first.
// INFERRED form (as in phys-fx.cpp).
struct Unk_RawHandle
{
    RigidBody* m_pBody;
    U32        m_id;
};

// Flag bits at +0x00 of a composite body, a 24-bit unit followed by a separate byte: bits 17 and
// 18 are read as `byte[2] << 16` and then masked [V 0x922cc0, 0x91fdf5].  File-local view.
struct Unk_CompositeFlags
{
    U32 b0 : 2;
    U32 b2 : 1;    // [V 0x91e46a] low 16 bits read as one word
    U32 b3 : 14;
    U32 b17 : 1;   // [V] registered for the post-step pass (0x922cb0)
    U32 b18 : 1;   // [V] registered for the frame-sync-end pass (0x91fde0)
    U32 b19 : 5;
    U8  byte3;
};

// @func 0x0091c670
void sub_091c670(Composite939* self, RigidBody* platform)
{
    auto& old = Field939<RigidBodyHandle>(self, 0x118);
    if (old.ToBody() == platform)
        return;
    Unk_RawHandle h;
    sub_0a6dec0((RigidBodyHandle*)&h, platform);
    // Q14: one 12-byte copy instead of two member stores; the id is stored first [V 0x91c6a6].
    memcpy(&old, &h, 12);
    for (U32 i = 0; i < self->m_numBodies; ++i)
        sub_0909890(self->m_pBodies[i].AsBody(), platform);
    if (auto key = Field939<Unk_CompositeKeyframeController*>(self, 0x100))
        key->sub_0925000(platform);
}

// @func 0x0091c710
U32 sub_091c710(const Composite939* self, I32 joint)
{
    if (joint >= 0) {
        for (U32 i = 0; i < self->m_numBodies; ++i) {
            auto body = self->m_pBodies[i].AsBody();
            I32 n = sub_0907d80(body);
            if (n <= 0)
                continue;
            // Q14: 16 spare bytes, then rounded up to 16 [V 0x91c761..0x91c781].
            auto stack = (uintptr_t)__builtin_alloca(n * sizeof(I32) + 16);
            auto list = (I32*)((stack + 15) & ~(uintptr_t)15);
            sub_0907de0(body, list);
            for (I32 j = 0; j < n; ++j)
                if (list[j] == joint)
                    return i;
        }
    }
    return ~0u;
}

// @func 0x0091dc00
void sub_091dc00(Composite939* self, void* listener)
{
    for (U32 i = 0; i < self->m_numBodies; ++i)
        Field939<void*>(self->m_pBodies + i, 0x80) = listener;
}

// @func 0x0091dc40
void sub_091dc40(Composite939* self, U32 value)
{
    for (U32 i = 0; i < self->m_numBodies; ++i) {
        auto body = self->m_pBodies + i;
        if (body)
            Field939<U32>(body, 0xa0) = value;
    }
}

// @func 0x0091dc70
void sub_091dc70(Composite939* self, U32 index)
{
    for (U64 i = 0; i < Field939<U32>(self, 0x2c); ++i)
        if (auto jointed = Jointed939(self, i))
            sub_08d59b0(jointed, index);
    Field939<U32>(self, 0x30) = index;
}

// @func 0x0091dcd0
void sub_091dcd0(Unk_ProcessHandleRec* rec, U32 pid)
{
    // Q14: indexed loop instead of a range-for, for the loop form.
    for (U32 i = 0; i < 256; ++i) {
        auto& h = g_16cea80[i];
        if (h.m_pRec == rec && h.m_id == pid) {
            h.m_pRec = nullptr;
            h.m_id = 0;
            return;
        }
    }
}

// @func 0x0091dd10
void sub_091dd10(Composite939* self, I32 value)
{
    for (U64 i = 0; i < self->m_numBodies; ++i)
        sub_09076a0(self->m_pBodies[i].AsBody(), value);
}

// @func 0x0091dd60
void sub_091dd60(void* pSelf, U32 layer)
{
    Composite939* self = (Composite939*)pSelf;
    U32 count = self->m_numBodies;
    for (U32 i = 0; i < count; ++i) {
        auto body = self->m_pBodies[i].AsBody();
        U32 target = layer;
        if ((layer == 3 || layer == 4) && sub_09096c0(body) == 9) {
            if (layer == 3)
                return;
            target = 11;
        }
        sub_0909670(body, target);
    }
    if (auto p = Field939<void*>(self, 0x108))
        sub_08fab80(p, layer);
    for (U32 i = 0; i < Field939<U32>(self, 0x2c); ++i) {
        auto jointed = Jointed939(self, i);
        if (!jointed)
            continue;
        if (!i || !(Field939<U16>(self, 0) & 1))
            sub_08d4b90(jointed, layer);
    }
}

// @func 0x0091deb0
// As 0x91dd60, skipping bodies and jointed bodies of layer 13.
void sub_091deb0(Composite939* self, U32 layer)
{
    U32 count = self->m_numBodies;
    for (U32 i = 0; i < count; ++i) {
        auto body = self->m_pBodies[i].AsBody();
        if (Field939<U16>(body, 0xf0) == 13)
            continue;
        U32 target = layer;
        if ((layer == 3 || layer == 4) && sub_09096c0(body) == 9) {
            if (layer == 3)
                return;
            target = 11;
        }
        sub_0909670(body, target);
    }
    if (auto p = Field939<void*>(self, 0x108))
        sub_08fab80(p, layer);
    for (U32 i = 0; i < Field939<U32>(self, 0x2c); ++i) {
        auto jointed = Jointed939(self, i);
        if (!jointed || Field939<U32>(jointed, 0x84) == 13)
            continue;
        if (!i || !(Field939<U16>(self, 0) & 1))
            sub_08d4b90(jointed, layer);
    }
}

// @func 0x0091e040
void sub_091e040(Composite939* self, U32 layer)
{
    for (U64 i = 1; i < Field939<U32>(self, 0x2c); ++i)
        if (auto p = Jointed939(self, i))
            sub_08d4b90(p, layer);
}

// @func 0x0091e0a0
void sub_091e0a0(Composite939* self, U64 mask)
{
    U32 n = self->m_numBodies;
    for (U32 i = 0; i < n; ++i)
        sub_0909800(self->m_pBodies[i].AsBody(), mask);
}

// @func 0x0091e0f0
void sub_091e0f0(Composite939* self, bool enable)
{
    U32 n = self->m_numBodies;
    for (U32 i = 0; i < n; ++i) {
        auto body = self->m_pBodies + i;
        if (body)
            sub_0909710(body->AsBody(), enable);
    }
}

// @func 0x0091e140
void sub_091e140(Composite939* self, I32 joint)
{
    Field939<I32>(self, 0xec) = joint;
    Field939<I32>(self, 0xf0) = -1;
    if (joint >= 0) {
        U32 index = sub_091c710(self, joint);
        if (index != ~0u && sub_0909540(self->m_pBodies + index) == 3)
            Field939<I32>(self, 0xf0) = Field939<I32>(self, 0xec);
    }
}

// @func 0x0091e1a0
I32 sub_091e1a0(const Composite939* self, const RigidBody* body)
{
    if (body)
        for (U32 i = 0; i < self->m_numBodies; ++i)
            if (self->m_pBodies[i].AsBody() == body)
                return i;
    return -1;
}

// @func 0x0091e1e0
U32 sub_091e1e0(const Composite939* self)
{
    return Field939<U32>(self, 0x34);
}

// @func 0x0091e1f0
Body939* sub_091e1f0(Composite939* self)
{
    return self->m_pBodies + Field939<U32>(self, 0x34);
}

// @func 0x0091e200
RigidBody* sub_091e200(Composite939* self, I32 joint)
{
    if (joint < 0)
        return nullptr;
    U32 index = sub_091c710(self, joint);
    if (index != ~0u)
        return self->m_pBodies[index].AsBody();
    for (U32 i = 0; i < Field939<U32>(self, 0x2c); ++i) {
        auto jointed = Jointed939(self, i);
        for (U32 j = 0; j < sub_08d2850(jointed); ++j) {
            if (sub_08d5cb0(jointed, j) == joint) {
                auto bodies = Field939<RigidBody*>(jointed, 0x58);
                return bodies ? bodies + j : nullptr;
            }
        }
    }
    return nullptr;
}

// @func 0x0091e340
U32 sub_091e340(const Composite939* self, U32 id)
{
    if (!id)
        return ~0u;
    I32 joint = sub_07e00e0(Field939<Process*>(self, 8), id);
    return joint < 0 ? ~0u : sub_091c710(self, joint);
}

// @func 0x0091e380
U32 sub_091e380(Composite939* self)
{
    if (Field939<U32>(self, 0x14) <= self->m_numBodies)
        return ~0u;
    return self->m_numBodies++;
}

// @func 0x0091e460
void sub_091e460(Composite939* self)
{
    if (Field939<Unk_CompositeFlags>(self, 0).b2 || !Field939<void*>(self, 0x98))
        return;
    auto anim = sub_07dcab0(Field939<NdGameObject*>(self, 8));
    auto skel = Field939<void*>(anim, 0x98);
    if (!skel)
        skel = Field939<void*>(anim, 0x18);
    U32 n = Field939<U16>(Field939<void*>(skel, 0x28), 0x18);
    for (U32 i = 0; i < n; ++i)
        Field939<__m128*>(self, 0x98)[i] = _mm_setzero_ps();
    for (U32 i = 0; i < Field939<U32>(self, 0x2c); ++i)
        sub_08d28e0((Unk_14e87b8*)Jointed939(self, i), Field939<uint64_t*>(self, 0x98));
}

// @func 0x0091e3a0
void sub_091e3a0(Composite939* self, Unk_14e87b8* other)
{
    auto jointed = Field939<void**>(self, 0x78)[0];
    // rsi forwarded by 0x45c39 into Rag::vf_20 (TakeOver).
    Slot939<void(*)(void*, Unk_14e87b8*)>(jointed, 0x20)(jointed, other);
    Field939<U32>(self, 0x50) = Field939<U32>(Field939<void**>(self, 0x78)[0], 0x7c);
    sub_091e460(self);
}

// @func 0x0091e500
void sub_091e500(Composite939* self, bool enable)
{
    sub_091dd60(self, enable ? 3 : 9);
}

// @func 0x0091e520
bool sub_091e520(const Composite939* self)
{
    return self->m_numBodies && self->m_pBodies;
}

// @func 0x0091e540
void sub_091e540(Composite939* self, bool enable)
{
    for (U32 i = 0; i < self->m_numBodies; ++i) {
        auto body = self->m_pBodies + i;
        if (body)
            SetKeyframedReporting(body->AsBody(), enable);
    }
}

// @func 0x0091fde0
void RegisterForFrameSyncEnd(Composite939* self)
{
    if (Field939<Unk_CompositeFlags>(self, 0).b18)
        return;
    Unk_SpinLockAcquire((int64_t*)&g_16d8a80);
    RECON_ASSERT(g_16d8aa8 < 2048, "s_numFrameSyncEndBodies < kMaxFrameSyncEndBodies",
                 COMPOSITE_FILE, "RegisterForFrameSyncEnd", 0xecc);
    auto& slot = g_16d0a80[g_16d8aa8++];
    Unk_RawHandle h;
    sub_0a6dec0((RigidBodyHandle*)&h, (RigidBody*)self->m_pBodies);
    slot.m_id = h.m_id;
    slot.m_pBody = h.m_pBody;
    Field939<Unk_CompositeFlags>(self, 0).b18 = 1;
    Unk_SpinLockRelease((int64_t*)&g_16d8a80);
}

// @func 0x00921c70
U32 sub_0921c70()
{
    return g_16d8aa0;
}

static bool ValidOwner939(const Unk_ProcessHandle& h)
{
    return h.m_pRec && h.m_id && h.m_pRec->m_pProcess && h.m_pRec->m_pProcess->field_8c == h.m_id;
}

// @func 0x00921c80
Unk_955Owner* GetJointedBodyOwner(U32 index, bool compact)
{
    RECON_ASSERT(index < 256, "ii < kMaxJointedBodyOwners", COMPOSITE_FILE, "GetJointedBodyOwner", 0xad1);
    auto& h = g_16cea80[index];
    if (compact && index < g_16d8aa0 - 1 && !ValidOwner939(h)) {
        auto& last = g_16cea80[--g_16d8aa0];
        if (ValidOwner939(last)) {
            h.m_id = last.m_id;
            h.m_pRec = last.m_pRec;
            auto p = Unk_ProcessFromHandle(h.m_pRec, h.m_id);
            sub_091dc70(Field939<Composite939*>(p, 0x210), index);
        }
    }
    auto p = Unk_ProcessFromHandle(h.m_pRec, h.m_id);
    return p ? Field939<Unk_955Owner*>(p, 0x210) : nullptr;
}

// @func 0x00921e90
U32 sub_0921e90(Composite939* self)
{
    U32 total = 0;
    U32 n = self->m_numBodies;
    for (U32 i = 0; i < n; ++i) {
        auto body = self->m_pBodies + i;
        // Q14: conditional value instead of an if: the original adds 0 for a null body.
        total += body ? sub_090f070(body) : false;
    }
    return total;
}

// @func 0x00921ee0
Composite939* sub_0921ee0(Unk_HkRigidBody* entity)
{
    if (!entity || (Field939<U32>(entity, 24) & 3) != 2)
        return nullptr;
    return (Composite939*)GetJointedBodyOwner((Field939<U32>(entity, 24) >> 2) & 1023, true);
}

// @func 0x00921f10
const Composite939* sub_0921f10(const Unk_HkRigidBody* entity)
{
    if (!entity || (Field939<U32>(entity, 24) & 3) != 2)
        return nullptr;
    return (Composite939*)GetJointedBodyOwner((Field939<U32>(entity, 24) >> 2) & 1023, true);
}

// @func 0x00921f40
bool sub_0921f40(const void* item, const void* const* list, U32 count)
{
    for (U32 i = 0; i < count; ++i)
        if (list[i] == item)
            return true;
    return false;
}

static bool Stationary939(Unk_HkRigidBody* entity, bool fallback)
{
    if ((Field939<U8>(entity, 0x15c) | 1) != 5)
        return fallback;
    for (int i = 0x230; i <= 0x240; i += 16) {
        __m128 v = Field939<__m128>(entity, i);
        if (_mm_cvtss_f32(_mm_dp_ps(v, v, 0x7f)) > 0)
            return false;
    }
    return true;
}

// @func 0x00921f70
bool sub_0921f70(void* constraint)
{
    auto a = Field939<Unk_HkRigidBody*>(constraint, 0x28);
    if (!Field939<void*>(a, 16))
        return true;
    auto b = Field939<Unk_HkRigidBody*>(constraint, 0x30);
    if (b && !Field939<void*>(b, 16))
        return true;
    auto first = sub_0904fa0(a);
    bool idleA = first && (Field939<U8>(first, 0x104) & 4);
    auto second = b ? sub_0904fa0(b) : nullptr;
    bool idleB = second && (Field939<U8>(second, 0x104) & 4);
    if (!idleA && !idleB)
        return false;
    if (Stationary939(a, idleA) && Stationary939(b, idleB))
        return true;
    RigidBody* pair[] = {first, second};
    for (auto body : pair) {
        if (body && (Field939<U8>(body, 0x104) & 4)) {
            sub_08e3df0();
            sub_0903d50(body);
            sub_08e40f0();
        }
    }
    return false;
}

struct Constraint939 {
    bool active;
    I32 first;
    I32 second;
};
struct Motion939 {
    bool active;
    U8 pad[47];
};

// @func 0x00922100
void sub_0922100(Composite939* self)
{
    auto platform = Field939<NdGameObject*>(self, 8)->sub_07cdf20();
    auto entity = platform ? Field939<Unk_HkRigidBody*>(platform, 0x40) : nullptr;
    auto& state = Field939<Motion939*>(self, 0x130);
    __builtin_memset(state, 0, (self->m_numBodies + 1) * sizeof(Motion939));
    for (U32 i = 0; i < Field939<U32>(self, 0x40); ++i) {
        auto& info = Field939<Constraint939*>(self, 0x128);
        info[i].active = false;
        auto constraint = Field939<void**>(self, 0x88)[i];
        auto data = Field939<void*>(constraint, 0x18);
        I32 type = Slot939<I32(*)(void*)>(data, 0x60)(data);
        // Q14: the type tests (distinct constants) are written in reverse of the emitted order (2, 6, 7) [V]
        if (!(type == 7 ? sub_0f61d50(data) :
              type == 6 ? Field939<U8>(data, 0xb2) != 0 :
              type == 2 && Field939<U8>(data, 0xc2) != 0))
            continue;
        info[i].active = true;
        auto first = Field939<Unk_HkRigidBody*>(constraint, 0x28);
        I32 index = sub_091e1a0(self, sub_0904fa0(first));
        info[i].first = index;
        state[index].active = true;
        auto second = Field939<Unk_HkRigidBody*>(constraint, 0x30);
        if (second == Field939<void*>(&g_16982c0, 0x4e8)) {
            info[i].second = -1;
        } else {
            index = second == entity ? (I32)self->m_numBodies : sub_091e1a0(self, sub_0904fa0(second));
            info[i].second = index;
            state[index].active = true;
        }
    }
}

// @func 0x00922a40
void sub_0922a40(Composite939* self)
{
    if (Field939<I32>(sub_07dea90(Field939<Process*>(self, 8)), 0x80) != -4)
        Field939<I32>(sub_07dea90(Field939<Process*>(self, 8)), 0x80) = -1;
}

// @func 0x00922ab0
void SetAnimBlend(Composite939* self, U32 index, float blend)
{
    if (index == ~0u) {
        for (U32 i = 0; i < self->m_numBodies; ++i)
            SetAnimBlend(self, i, blend);
        return;
    }
    RECON_ASSERT(index < Field939<U32>(self, 0x14), "bodyIndex < m_numMaxBodies", COMPOSITE_FILE, "SetAnimBlend", 0xdfa);
    Field939<float*>(self, 0xf8)[index] = 0;
    Field939<float*>(self, 0x70)[index] = blend;
    Field939<U8>(self, 1) |= 8;
}

// @func 0x00922b70
void SetAnimBlendRate(Composite939* self, U32 index, float rate)
{
    if (index == ~0u) {
        for (U32 i = 0; i < self->m_numBodies; ++i)
            SetAnimBlendRate(self, i, rate);
        return;
    }
    RECON_ASSERT(index < Field939<U32>(self, 0x14), "bodyIndex < m_numMaxBodies", COMPOSITE_FILE, "SetAnimBlendRate", 0xde9);
    Field939<float*>(self, 0xf8)[index] = rate;
    Field939<U8>(self, 1) |= 8;
}

// @func 0x00922a80
void sub_0922a80(Composite939* self, U32 index, float time)
{
    if (time == 0)
        SetAnimBlend(self, index, 1);
    else
        SetAnimBlendRate(self, index, 1 / time);
}

// @func 0x00922c20
void sub_0922c20(Composite939* self, U32 index, float time)
{
    if (time == 0)
        SetAnimBlend(self, index, 0);
    else
        SetAnimBlendRate(self, index, -1 / time);
}

// @func 0x00922c50
void sub_0922c50(Composite939* self)
{
    auto& key = Field939<Unk_CompositeKeyframeController*>(self, 0x100);
    if (!key) {
        key = new Unk_CompositeKeyframeController;
        key->sub_0924ea0(self, Field939<U32>(self, 0x14));
    }
}

// @func 0x00922ca0
void sub_0922ca0() {}

// @func 0x00922cb0
void RegisterForPostHavokStep(Composite939* self)
{
    if (Field939<Unk_CompositeFlags>(self, 0).b17)
        return;
    RECON_ASSERT(g_16d8aa4 < 256, "s_numPostHavokStepBodies < kMaxPostHavokStepBodies",
                 COMPOSITE_FILE, "RegisterForPostHavokStep", 0xeae);
    auto& slot = g_16cfa80[g_16d8aa4++];
    Unk_RawHandle h;
    sub_0a6dec0((RigidBodyHandle*)&h, (RigidBody*)self->m_pBodies);
    slot.m_id = h.m_id;
    slot.m_pBody = h.m_pBody;
    Field939<Unk_CompositeFlags>(self, 0).b17 = 1;
}

// @func 0x00922d60
void sub_0922d60()
{
    for (U32 i = 0; i < g_16d8aa4; ++i) {
        auto body = g_16cfa80[i].ToBody();
        auto self = body ? Field939<Composite939*>(body, 0x98) : nullptr;
        if (self && Field939<void*>(self, 0x108)) {
            sub_08fd810(Field939<void*>(self, 0x108));
            Field939<U8>(self, 2) &= ~2;
        }
    }
    g_16d8aa4 = 0;
}

// @func 0x00922de0
void sub_0922de0(Composite939* self)
{
    if (Field939<U16>(self, 0) & 0x100) {
        U32 active = 0;
        for (U32 i = 0; i < Field939<U32>(self, 0x40); ++i) {
            void* constraint = Field939<void**>(self, 0x88)[i];
            if (sub_0f8f010(constraint, 30)) {
                if (sub_0921f70(constraint))
                    ++active;
                else
                    sub_0f5c720(constraint, Field939<void*>(Field939<void*>(constraint, 0x28), 0x128));
            }
        }
        Field939<U8>(self, 1) = (Field939<U8>(self, 1) & ~1) | (active != 0);
    }
    if (auto key = Field939<Unk_CompositeKeyframeController*>(self, 0x100))
        sub_0925bc0(key);
}

// @func 0x00922ec0
void sub_0922ec0()
{
    for (U32 i = 0; i < g_16d8aa8; ++i) {
        auto body = g_16d0a80[i].ToBody();
        auto self = body ? Field939<Composite939*>(body, 0x98) : nullptr;
        if (self) {
            sub_0922de0(self);
            Field939<U8>(self, 2) &= ~4;
        }
    }
    g_16d8aa8 = 0;
}

// @func 0x00920610
void sub_0920610(Composite939* self)
{
    auto anim = sub_07dea90(Field939<Process*>(self, 8));
    if (Field939<U8>(anim, 2) == 2 && Field939<U32>(self, 0x60))
        sub_09c7650(anim, 3);
}

// @func 0x00920650
void sub_0920650(Composite939* self, bool enable)
{
    auto& flags = Field939<U16>(self, 0);
    if (!(flags & 64) && enable)
        Field939<U32>(self, 0xc8) = Field939<U32>(self, 0xe8);
    flags = (flags & ~0x440) | (enable ? 64 | ((flags << 1) & 0x400) : 0);
}

// @func 0x009206a0
void sub_09206a0(Composite939* self)
{
    auto& processed = Field939<U32>(self, 0x28);
    processed = 0;
    if (Field939<U32>(self, 0x18) + Field939<U32>(self, 0x24)) {
        U32 count = self->m_numBodies;
        for (U32 i = 0; i < count; ++i) {
            auto body = self->m_pBodies + i;
            if (i + 1 < count) {
                __builtin_prefetch(body + 1);
                __builtin_prefetch((U8*)(body + 1) + 128);
            }
            __builtin_prefetch(body);
            __builtin_prefetch((U8*)body + 128);
            ++processed;
            sub_090d670(body->AsBody());
        }
    }
    for (U32 i = 0; i < Field939<U32>(self, 0x2c); ++i) {
        auto jointed = Jointed939(self, i);
        if (!jointed)
            continue;
        ++processed;
        Slot939<void(*)(void*)>(jointed, 0x40)(jointed);
        auto owner = Field939<NdGameObject*>(self, 8);
        if (sub_0bebb00(Field939<void*>(owner, 0x38), 0x32f2d823) && i) {
            auto body = sub_07e49a0(Field939<NdGameObject*>(self, 8));
            sub_08d56a0(jointed, body ? Field939<Unk_HkRigidBody*>(body, 0x40) : nullptr);
        }
    }
}

// @func 0x00920a90
void sub_0920a90(Composite939* self)
{
    sub_09206a0(self);
}

// @func 0x00920e40
bool sub_0920e40(Composite939* self)
{
    if (Field939<U16>(self, 0) & 4)
        return true;
    for (U32 i = 0; i < Field939<U32>(self, 0x2c); ++i) {
        auto p = Field939<void**>(self, 0x78)[i];
        I32 type = Field939<I32>(p, 0x7c);
        if (type == 3 || (type == 2 && Field939<I32>(p, 0x80) > 1))
            return true;
    }
    return false;
}

// @func 0x00920e90
void sub_0920e90(Composite939* self)
{
    auto anim = sub_07dcab0(Field939<NdGameObject*>(self, 8));
    auto skel = Field939<void*>(anim, 0x98);
    if (!skel)
        skel = Field939<void*>(anim, 0x18);
    U16 n = Field939<U16>(Field939<void*>(skel, 0x28), 0x18);
    for (I32 i = 0; i < n; ++i)
        Field939<__m128*>(self, 0x98)[i] = _mm_setzero_ps();
}

// @func 0x00920ef0
bool sub_0920ef0(Composite939* self)
{
    U32 n = Field939<U32>(self, 0x2c);
    for (U64 i = 0; i < n; ++i) {
        // Q14: Jointed939 written out, list tested for NULL before the index [V 0x920f1a].
        auto list = Field939<void**>(self, 0x78);
        if (!sub_08d5aa0(list && Field939<U32>(self, 0x2c) > i ? list[i] : nullptr))
            return false;
    }
    return true;
}

// @func 0x00920f60
bool sub_0920f60(Composite939* self)
{
    U32 n = self->m_numBodies;
    for (U32 i = 0; i < n; ++i)
        if (!sub_090b2e0(self->m_pBodies[i].AsBody()))
            return false;
    return true;
}

// @func 0x00921690
void sub_0921690()
{
    if (g_16d8ab0[0])
        RECON_ASSERTF(false, "false", COMPOSITE_FILE, "ApplyPoseNode", 0xa08, "Not implemented");
}

// @func 0x00921700
void sub_0921700(Composite939* self, bool enable)
{
    U16 flags = Field939<U16>(self, 0);
    bool active = enable && sub_0920e40(self) && (flags & 8);
    Field939<U16>(self, 0) = (flags & ~4) | (active ? 4 : 0);
}

// @func 0x00921780
void sub_0921780(Composite939* self, bool enable)
{
    for (U32 i = 0; i < self->m_numBodies; ++i) {
        auto body = self->m_pBodies[i].AsBody();
        sub_08e9780(body);
        auto& flags = Field939<U32>(body, 0xac);
        flags = (flags & ~0x02000000u) | (U32(enable) << 25);
        sub_08e9790(body);
    }
    for (U32 i = 0; i < Field939<U32>(self, 0x2c); ++i)
        Field939<bool>(Field939<void**>(self, 0x78)[i], 0xb1) = enable;
}

// @func 0x00921840
void sub_0921840(Composite939* self, bool enable)
{
    for (U32 i = 0; i < self->m_numBodies; ++i)
        sub_0907ec0(self->m_pBodies[i].AsBody(), enable);
}

// @func 0x00921890
void sub_0921890(Composite939* self, float value)
{
    for (U32 i = 0; i < self->m_numBodies; ++i)
        sub_0907e60(self->m_pBodies[i].AsBody(), value);
}

// @func 0x009218e0
void sub_09218e0(Composite939* self)
{
    auto owner = Field939<NdGameObject*>(self, 8);
    auto anim = sub_07dea90(owner);
    auto base = Field939<void*>(anim, 0x18);
    auto target = Field939<void*>(anim, 0x98);
    if (!target)
        target = base;
    auto skel = Field939<Unk_RsxSkel*>(target, 0x28);
    auto source = Field939<Unk_JointParams*>(sub_09f88d0(sub_07dcc00(owner)), 8);
    auto& output = Field939<Unk_JointParams*>(self, 0xa0);
    __builtin_memcpy(output, sub_09bb0b0(skel), skel->m_numJoints * sizeof(Unk_JointParams));
    auto mask = Field939<U64*>(self, 0x98);
    if (source && mask) {
        if (base != target) {
            auto remap = sub_09d4130(Field939<U32>(base, 0x50), Field939<U32>(target, 0x50));
            if (remap) {
                for (U32 i = 0; i < skel->m_numJoints; ++i) {
                    auto row = (const U8*)remap->m_pTable;
                    for (U32 j = 0; j < remap->field_20; ++j, row += 42) {
                        if (Field939<I16>(row, 0x26) == (I32)i) {
                            I32 from = Field939<I16>(row, 0x24);
                            if (from >= 0)
                                output[i] = source[from];
                            break;
                        }
                    }
                }
            }
        } else {
            for (U32 i = 0; i < skel->m_numJoints; ++i)
                if (mask[i / 64] & (0x8000000000000000ull >> (i & 63)))
                    output[i] = source[i];
        }
    }
    Field939<U16>(self, 0) = (Field939<U16>(self, 0) & ~24) | 8;
}

// @func 0x00921ae0
bool sub_0921ae0(Composite939* self)
{
    for (U32 i = 0; i < Field939<U32>(self, 0x2c); ++i) {
        // Q14: pointer-plus-index form keeps the original's base/index registers.
        auto p = *(Field939<void**>(self, 0x78) + i);
        if (Slot939<void*(*)(void*)>(p, 0x28)(p))
            return true;
    }
    return false;
}

// @func 0x00921b30
void* sub_0921b30(Composite939* self)
{
    auto p = Field939<void**>(self, 0x78)[0];
    return Slot939<U8*(*)(void*)>(p, 0x28)(p) + 0x130;
}

// @func 0x00921b50
void sub_0921b50(Composite939* self, const Unk_Vec4* origin, const Unk_Vec4* strength,
                 const Unk_Vec4* radius, bool falloff)
{
    for (U32 i = 0; i < self->m_numBodies; ++i) {
        Unk_Vec4 p = *origin, s = *strength, r = *radius;
        sub_090c780(self->m_pBodies[i].AsBody(), &p, &s, &r, falloff);
    }
    for (U32 i = 0; i < Field939<U32>(self, 0x2c); ++i) {
        Unk_Vec4 p = *origin, s = *strength, r = *radius;
        sub_08d5320(Jointed939(self, i), &p, &s, &r, falloff);
    }
}

// @func 0x00922300
void sub_0922300(Composite939* self)
{
    U32 active = 0;
    for (U32 i = 0; i < Field939<U32>(self, 0x40); ++i) {
        void* c = Field939<void**>(self, 0x88)[i];
        if (!sub_0f8f010(c, 30))
            continue;
        if (sub_0921f70(c))
            ++active;
        else
            sub_0f5c720(c, Field939<void*>(Field939<void*>(c, 0x28), 0x128));
    }
    Field939<U8>(self, 1) = (Field939<U8>(self, 1) & ~1) | (active != 0);
}

// @func 0x009223b0
void sub_09223b0(Composite939* self, I32 joint)
{
    sub_08e3df0();
    auto& count = Field939<U32>(self, 0x3c);
    auto& active = Field939<U32>(self, 0x40);
    auto& limit = Field939<U32>(self, 0x44);
    auto& list = Field939<Unk_HkReferencedObject**>(self, 0x88);
    if (joint < 0) {
        for (U32 i = 0; i < active; ++i) {
            auto c = list[i];
            auto entity = Field939<Unk_HkRigidBody*>(c, 0x28);
            sub_0f75700(g_16982c0.m_pWorld, c);
            sub_0f69180(entity);
            c->sub_0e26d90();
        }
        count = 0;
        active = 0;
        limit = 0;
    } else {
        for (U32 i = 0; i < count; ++i) {
            auto c = list[i];
            auto entity = Field939<Unk_HkRigidBody*>(c, 0x28);
            auto body = sub_0904fa0(entity);
            if (!body || sub_0907c10(body) != joint)
                continue;
            if (i < active) {
                sub_0f75700(g_16982c0.m_pWorld, c);
                list[i] = list[active - 1];
                list[active - 1] = list[count - 1];
                --active;
                sub_0f69180(entity);
            } else {
                list[i] = list[count - 1];
            }
            c->sub_0e26d90();
            --count;
            if (i < limit)
                --limit;
        }
    }
    sub_08e40f0();
}

// @func 0x00922520
void sub_0922520(Composite939* self, bool enable, I32 joint)
{
    for (U32 i = 0; i < self->m_numBodies; ++i) {
        auto body = self->m_pBodies[i].AsBody();
        if (joint < 0 || joint == sub_0907c10(body)) {
            auto& flags = Field939<U16>(body, 0x104);
            flags = (flags & ~3) | (enable ? 3 : 0);
            sub_090bd60(body, enable);
        }
    }
}

// @func 0x00922620
void sub_0922620(Composite939* self, bool enable, I32 joint)
{
    // Q14: select the joint-filtered path before iterating. The all-body
    // path advances at pointer width and does not query joint ids.
    if (joint >= 0) {
        for (U32 i = 0; i < self->m_numBodies; ++i) {
            auto body = self->m_pBodies[i].AsBody();
            if (joint == sub_0907c10(body)) {
                auto& flags = Field939<U16>(body, 0x104);
                flags = (flags & ~2) | (enable ? 2 : 0);
                sub_090bd60(body, enable);
            }
        }
    } else {
        for (U64 i = 0; i < self->m_numBodies; ++i) {
            auto body = self->m_pBodies[i].AsBody();
            auto& flags = Field939<U16>(body, 0x104);
            flags = (flags & ~2) | (enable ? 2 : 0);
            sub_090bd60(body, enable);
        }
    }
}

// @func 0x00922720
void sub_0922720(Composite939* self, U32 motion, I32 joint, bool reset)
{
    // Q14: test reset once after the empty-body check and advance after each body.
    if (!self->m_numBodies)
        return;
    U32 i = 0;
    if (reset) {
        do {
            auto body = self->m_pBodies[i].AsBody();
            if (sub_0907c10(body) == joint) {
                sub_090ab60(body);
                sub_0908d70(body, motion);
            }
        } while (++i < self->m_numBodies);
    } else {
        do {
            auto body = self->m_pBodies[i].AsBody();
            if (sub_0907c10(body) == joint)
                sub_0908d70(body, motion);
        } while (++i < self->m_numBodies);
    }
}

// @func 0x009227d0
I32 sub_09227d0(Composite939* self, I32 joint)
{
    for (U32 i = 0; i < self->m_numBodies; ++i) {
        auto body = self->m_pBodies + i;
        if (body->field_ac_16 != 3 && !sub_0947730(body))
            continue;
        I32 n = sub_0907d80(body->AsBody());
        if (n <= 0)
            continue;
        auto list = (I32*)__builtin_alloca(n * sizeof(I32));
        sub_0907de0(body->AsBody(), list);
        for (I32 j = 0; j < n; ++j)
            if (list[j] == joint)
                return i;
    }
    return -1;
}

// @func 0x009228b0
I32 sub_09228b0(Composite939* self, const Unk_Vec4* point)
{
    I32 index = -1;
    float best = 10000000;
    for (U32 i = 0; i < self->m_numBodies; ++i) {
        auto body = self->m_pBodies + i;
        if (body->field_ac_16 != 3 && !sub_0947730(body))
            continue;
        // Q14: hit declared first, so the copy of the point sits below it on the stack [V 0x92292d].
        Unk_Vec4 hit;   // sub_0929630 writes one vector [V 0x929630]
        Unk_Vec4 p = *point;
        if (sub_0929630(body->m_pHkBody, &p, &hit, 1000)) {
            auto v = _mm_sub_ps(point->m, hit.m);
            float d = _mm_cvtss_f32(UnkV_HSum3P(_mm_mul_ps(v, v)));
            if (d < best) {
                best = d;
                index = i;
            }
        }
    }
    return index;
}

// @func 0x009229b0
I32 sub_09229b0(Composite939* self, I32 joint)
{
    for (U32 i = 0; i < self->m_numBodies; ++i) {
        auto body = self->m_pBodies + i;
        if ((Field939<U32>(body, 0xac) & 0xe000) == 0x6000 && sub_0947700(body, joint))
            return i;
    }
    return -1;
}

// @func 0x0091a420
void sub_091a420(Composite939* self, void* protos)
{
    auto& count = Field939<U32>(self, 0xb8);
    count = 0;
    auto anim = sub_07dea90(Field939<Process*>(self, 8));
    auto skel = Field939<void*>(anim, 0x98);
    if (!skel) skel = Field939<void*>(anim, 0x18);
    auto& data = Field939<U8*>(protos, 0);
    auto& size = Field939<U32>(protos, 8);
    for (U32 i = 0; i < size; ++i)
        count += Field939<U32>(data + 0xa0 * i, 8);
    auto& entries = Field939<FxEntry939*>(self, 0xc0);
    entries = new FxEntry939[count];
    count = 0;
    for (U32 i = 0; i < size; ++i) {
        auto proto = data + 0xa0 * i;
        for (U32 k = 0; k < Field939<U32>(proto, 8); ++k) {
            U32 name = Field939<U32*>(proto, 0)[k];
            for (I32 j = 0; j < Field939<I32>(skel, 0x24); ++j) {
                if (Field939<U32*>(skel, 0x38)[j * 4] != name) continue;
                entries[count].joint = j;
                auto fx = new Unk_PhysFx;
                entries[count].fx = fx;
                sub_0930aa0(fx, nullptr, (const Unk_PhysFxProto*)proto);
                ++count;
                break;
            }
        }
    }
}

static inline Body939* AllocateBodies939(U32 count, U32 alignment = 64)
{
    auto mem = (U8*)sub_0c810b0(16 + sizeof(Body939) * count, alignment);
    Field939<U64>(mem, 8) = count;
    auto bodies = (Body939*)(mem + 16);
    for (U32 i = 0; i < count; ++i)
        sub_09040f0(bodies + i);
    return bodies;
}

template<bool T1>
static inline U32 InitCharacter939(Composite939* self, void* info, U32* successful)
{
    auto& coll = Field939<void*>(info, T1 ? 0x48 : 0x40);
    auto name = T1 ? "InitFromCharacterCollArrayT1" : "InitFromCharacterCollArray";
    RECON_ASSERT(coll && !Field939<void*>(info, T1 ? 0x40 : 0x48),
        T1 ? "!info.m_pCharColl && info.m_pCharCollT1" : "info.m_pCharColl && !info.m_pCharCollT1",
        COMPOSITE_FILE, name, T1 ? 0x196 : 0x177);
    U32 count = Field939<U32>(coll, 0);
    Field939<U32>(self, 0x24) = Field939<U32>(self, 0x14) = self->m_numBodies = count;
    if (count) {
        self->m_pBodies = AllocateBodies939(count);
        for (U32 i = 0; i < self->m_numBodies; ++i) {
            auto entry = Field939<U8*>(coll, 8) + i * 0x40;
            auto body = self->m_pBodies + i;
            RECON_ASSERT(body, "pBody", COMPOSITE_FILE, name, T1 ? 0x1a4 : 0x185);
            if (InitFromCharacterCollisionBody(body->AsBody(), Field939<NdGameObject*>(self, 8),
                    self, entry, i, entry[0x39], entry[0x3a], Field939<U8>(info, 0x5c)))
                ++*successful;
        }
    }
    return 0;
}

// @func 0x0091a690
U32 InitFromCharacterCollArray(Composite939* self, void* info, U32* successful)
{
    return InitCharacter939<false>(self, info, successful);
}

// @func 0x0091a840
U32 InitFromCharacterCollArrayT1(Composite939* self, void* info, U32* successful)
{
    return InitCharacter939<true>(self, info, successful);
}

// @func 0x0091aa00
U32 InitBodiesFromArtItem(Composite939* self, Unk_HavokProtoCollection* coll, U32 index)
{
    for (U32 i = 0; i < coll->m_numPieces; ++i, ++index) {
        auto body = self->m_pBodies + index;
        RECON_ASSERT(body, "pBody", COMPOSITE_FILE, "InitBodiesFromArtItem", 0x1b9);
        if (!sub_0906350(body->AsBody(), Field939<NdGameObject*>(self, 8), self, coll->field_28[i], index))
            sub_0904440(body);
        else
            sub_091a390(self, body->AsBody(), sub_0907c10(body->AsBody()));
    }
    for (U32 i = 0; i < coll->m_numBreakableBodies; ++i, ++index) {
        auto body = self->m_pBodies + index;
        RECON_ASSERT(body, "pBody", COMPOSITE_FILE, "InitBodiesFromArtItem", 0x1cb);
        if (!sub_0946dd0(body, Field939<Process*>(self, 8), self, coll->field_38[i], index)) {
            sub_0904440(body);
            continue;
        }
        sub_091a390(self, body->AsBody(), sub_0907c10(body->AsBody()));
        if (auto keys = Field939<U32*>(self, 0xd0)) {
            sub_0910750((const Unk_HkBreakableShape*)coll->field_38[i]->m_pRoot->field_18,
                        keys, &Field939<U32>(self, 0xc8), Field939<U32*>(self, 0xe0),
                        &Field939<U32>(self, 0xd8));
            Field939<U32>(self, 0xd8) = 0;
        }
    }
    return index;
}

using Ref939 = Unk_HkReferencedObject;

// @func 0x0091af80
Ref939* sub_091af80(Ref939* data, bool clone)
{
    if (auto result = sub_0f63680(data)) return result;
    if (!clone) {
        sub_0e26c80(data);
        return data;
    }
    Ref939* result;
    switch (Slot939<I32(*)(void*)>(data, 0x60)(data)) {
    case 12: {
        auto child = sub_091af80(Field939<Ref939*>(data, 0x30), true);
        if (!child) child = Field939<Ref939*>(data, 0x30);
        result = (Ref939*)Ref939::operator new(0x48);
        sub_0f62800(result, child);
        child->sub_0e26d90();
        Field939<U32>(result, 0x3c) = Field939<U32>(data, 0x3c);
        Field939<U8>(result, 0x40) = Field939<U8>(data, 0x40);
        Field939<U8>(result, 0x41) = Field939<U8>(data, 0x41);
        break;
    }
    case 13: {
        auto child = sub_091af80(sub_0f63030(data), true);
        if (!child) child = sub_0f63030(data);
        result = (Ref939*)Ref939::operator new(0x40);
        sub_0f62df0(result, child);
        child->sub_0e26d90();
        Field939<U32>(result, 0x38) = Field939<U32>(data, 0x38);
        break;
    }
    default:
        return sub_0f63c00(data);
    }
    Field939<U64>(result, 0x10) = Field939<U64>(data, 0x10);
    return result;
}

// @func 0x0091ad20
U32 InitConstraintsFromArtItem(Composite939* self, Unk_HavokProtoCollection* coll,
                               U32 index, U32 startBody)
{
    sub_08e3df0();
    for (U32 i = 0; i < coll->field_44; ++i) {
        auto item = coll->field_48[i];
        auto body = self->m_pBodies + (startBody + Field939<I16>(item, 0x10));
        auto a = body->m_pHkBody;
        if (!a) continue;
        Unk_HkRigidBody* b = nullptr;
        I16 id = Field939<I16>(item, 0x12);
        if (id >= 0) {
            b = self->m_pBodies[startBody + id].m_pHkBody;
            if (!b) continue;
        }
        g_16982c0.field_b8 = "Constraints Clone";
        auto proto = item->m_pRoot;
        auto data = sub_091af80(Field939<Ref939*>(proto, 0x18),
                                !b || Unk_HkBreakable(a) || Unk_HkBreakable(b));
        auto instance = (Ref939*)Ref939::operator new(0x70);
        sub_0f5e260(instance, a, b, data, Field939<U8>(proto, 0x38));
        auto& list = Field939<Ref939**>(self, 0x88);
        list[index] = instance;
        data->sub_0e26d90();
        RECON_ASSERT(list[index], "m_ppConstraints[iCompoCon]", COMPOSITE_FILE, "InitConstraintsFromArtItem", 0x242);
        Field939<void**>(self, 0x90)[index] = proto;
        g_16982c0.field_b8 = nullptr;
        if (auto fx = Field939<void*>(body, 0x48))
            if (Field939<I32>(Field939<void*>(fx, 0x20), 0x18) > 0)
                Field939<U8>(instance, 0x39) = 1;
        ++index;
    }
    sub_08e40f0();
    return index;
}

// @func 0x0091b0e0
void sub_091b0e0(Composite939* self, void* jointed)
{
    U32 n = sub_08d2850(jointed);
    for (U32 i = 0; i < n; ++i) {
        auto base = Field939<RigidBody*>(jointed, 0x58);
        sub_091a390(self, base ? base + i : nullptr, sub_08d5cb0(jointed, i));
    }
}

void UpdatePhysicalizedConstraints(Composite939*);

// @func 0x0091d330
void sub_091d330(Composite939* self)
{
    UpdatePhysicalizedConstraints(self);
    if (auto controller = Field939<void*>(self, 0x108))
        sub_08fbad0(controller, (U8*)self + 0x58);
}

#include "unk/msg.h"

// @func 0x0091c240
void sub_091c240(Composite939* self)
{
    auto& count = Field939<U32>(self, 0x3c);
    for (U32 i = 0; i < count; ++i) {
        auto instance = Field939<Ref939**>(self, 0x88)[i];
        auto data = Field939<void*>(instance, 0x18);
        I32 kind = Slot939<I32(*)(void*)>(data, 0x60)(data);
        // Q14: the two motor pointers go through one variable, so they share one NULL test [V 0x91c2a7].
        if (kind != 7) {
            void* motor;
            if (kind == 2)
                motor = Field939<void*>(data, 0xd0);
            else if (kind == 6)
                motor = Field939<void*>(data, 0xc0);
            else
                continue;
            if (!motor)
                continue;
        }
        Field939<void*>(self, 0x128) = ::operator new[](size_t(count) * 12);
        // The pointer is stored before the block is cleared [V 0x91c2ee].
        const size_t bytes = size_t(Field939<U32>(self, 0x14) + 1) * sizeof(Motion939);
        void* motions = ::operator new[](bytes);
        Field939<void*>(self, 0x130) = motions;
        memset(motions, 0, bytes);
        return;
    }
}

// @func 0x0091c310
bool InitRagdollController(Composite939* self)
{
    auto& controller = Field939<void*>(self, 0x108);
    if (controller) return true;
    auto& art = Field939<void*>(self, 0x110);
    RECON_ASSERT(art, "m_pArtItem", COMPOSITE_FILE, "InitRagdollController", 0xe53);
    if (Field939<U32>(art, 0x54) == 1) {
        auto collision = Field939<void*>(art, 0x58);
        if ((Field939<U8>(collision, 8) & 1) && Field939<U32>(collision, 0) == self->m_numBodies) {
            controller = ::operator new(0x68);
            SetQualityType(controller, self);
            return true;
        }
    }
    sub_0bedd70("Collision in %s cannot be used as ragdoll", Field939<const char*>(art, 0));
    return false;
}

static inline U8* ZeroArray939(size_t size)
{
    auto p = (U8*)sub_0c810b0(size, 16);
    __builtin_memset(p, 0, size);
    return p;
}

// @func 0x0091c3d0
void sub_091c3d0(Composite939* self, void* skel)
{
    auto layout = Field939<void*>(skel, 0x28);
    U16 n = Field939<U16>(layout, 0x18);
    U16 m = Field939<U16>(layout, 0xc);
    U16 k = Field939<U16>(layout, 0x10);
    Field939<U32>(self, 0xb0) = Field939<U32>(layout, 4);
    auto& joints = Field939<U8*>(self, 0x98);
    // Q14: ZeroArray939 written out: each pointer is stored before its block is cleared.
    joints = (U8*)sub_0c810b0(n * 16, 16);
    memset(joints, 0, n * 16);
    auto& arrayA0 = Field939<U8*>(self, 0xa0);
    arrayA0 = (U8*)sub_0c810b0((m + 1) * 48, 16);
    memset(arrayA0, 0, (m + 1) * 48);
    arrayA0 += 48;
    auto& arrayA8 = Field939<U8*>(self, 0xa8);
    if (k) {
        arrayA8 = (U8*)sub_0c810b0(k * 4, 16);
        memset(arrayA8, 0, k * 4);
    } else {
        arrayA8 = nullptr;
    }
    Field939<U32>(self, 0xb0) = Field939<U32>(layout, 4);
    auto anim = sub_07dcab0(Field939<NdGameObject*>(self, 8));
    auto ownerSkel = Field939<void*>(anim, 0x98);
    if (!ownerSkel) ownerSkel = Field939<void*>(anim, 0x18);
    U16 num = Field939<U16>(Field939<void*>(ownerSkel, 0x28), 0x18);
    for (U32 i = 0; i < num; ++i)
        __builtin_memset(joints + i * 16, 0, 16);
}

// @func 0x0091c500
bool sub_091c500(Composite939* self, U32 type)
{
    auto& current = Field939<U32>(self, 0x50);
    if (current == type) return true;
    if (auto controller = Field939<void*>(self, 0x108)) {
        current = type;
        sub_08fb5d0(controller, type);
        return true;
    }
    bool success = true;
    U32 motion = !g_1525c90[1] && (self->field_00_lo & 1) && type == 3 ? 0 : type;
    U32 count = self->m_numBodies;
    for (U32 i = 0; i < count; ++i) {
        auto body = self->m_pBodies + i;
        if (body) success &= sub_0908d70(body->AsBody(), motion);
    }
    bool split = self->field_00_lo & 1;
    U32 first = split && type == 2 ? 0 : type;
    U32 rest = split && type == 3 ? 2 : type;
    for (U32 i = 0; i < Field939<U32>(self, 0x2c); ++i)
        if (auto j = Jointed939(self, i))
            success &= sub_08d4830(j, i ? rest : first);
    self->field_00_lo |= 0x20;
    current = type;
    return success;
}

// @func 0x0091c920
void DestroyAllRigidBodies(Composite939* self)
{
    if (!self->m_numBodies) return;
    RECON_ASSERT(self->m_pBodies, "m_aBody", COMPOSITE_FILE, "DestroyAllRigidBodies", 0x475);
    sub_08e3df0();
    {
        ScopedTempAllocator alloc("", 0, "");
        auto active = new Unk_HkRigidBody*[self->m_numBodies];
        U32 count = 0;
        for (U32 i = 0; i < self->m_numBodies; ++i) {
            auto entity = self->m_pBodies[i].m_pHkBody;
            if (Field939<Unk_HkWorld*>(entity, 0x10)) active[count++] = entity;
        }
        sub_0f72980(g_16982c0.m_pWorld, active, count);
    }
    for (U32 i = 0; i < self->m_numBodies; ++i)
        sub_0904440(self->m_pBodies + i);
    sub_08e40f0();
    self->m_numBodies = 0;
}

// @func 0x0091c7d0
void DestroyCompositeBody(Composite939* self)
{
    sub_091c500(self, 0);
    sub_08e3df0();
    DestroyAllRigidBodies(self);
    auto& n = Field939<U32>(self, 0x2c);
    auto& jointed = Field939<void**>(self, 0x78);
    RECON_ASSERT(!n || jointed, "m_numJointedBodies == 0 || m_apJointedBody",
                 COMPOSITE_FILE, "DestroyCompositeBody", 0x454);
    for (U32 i = 0; i < n; ++i)
        Slot939<void(*)(void*)>(jointed[i], 0x18)(jointed[i]);
    U32 num = n;
    n = 0;
    auto& count = Field939<U32>(self, 0x3c);
    auto& list = Field939<Ref939**>(self, 0x88);
    for (U32 i = 0; i < count; ++i) {
        list[i]->sub_0e26d90();
        list[i] = nullptr;
    }
    count = 0;
    auto& clothCount = Field939<U32>(self, 0x38);
    for (U32 i = 0; i < clothCount; ++i)
        sub_08edfd0((Unk_ClothBody*)(Field939<U8*>(self, 0x80) + 0xac0 * i));
    clothCount = 0;
    sub_08e40f0();
    for (U32 i = 0; i < num; ++i)
        if (auto p = jointed[i])
            Slot939<void(*)(void*)>(p, 8)(p);
}

// @func 0x0091ca50
void sub_091ca50(Composite939* self, NdGameObject* owner, void* protos, Composite939* src)
{
    __builtin_memcpy(self, src, 0x138);
    Field939<NdGameObject*>(self, 8) = owner;
    sub_07e5410(owner, Field939<NdGameObject*>(src, 8));
    auto& capacity = Field939<U32>(self, 0x14);
    self->m_pBodies = AllocateBodies939(capacity, 16);
    auto copyArray = [&](U32 offset, size_t size, size_t used) {
        auto& dst = Field939<void*>(self, offset);
        dst = sub_0c810b0(size, 16);
        __builtin_memcpy(dst, Field939<void*>(src, offset), used);
    };
    auto& count = Field939<U32>(self, 0x3c);
    copyArray(0x88, count * 8ull, count * 8ull);
    copyArray(0x90, count * 8ull, count * 8ull);
    sub_091a420(self, protos);
    for (U32 i = 0; i < self->m_numBodies; ++i) {
        sub_091a390(self, self->m_pBodies[i].AsBody(), sub_0907c10(src->m_pBodies[i].AsBody()));
        sub_0907470(self->m_pBodies[i].AsBody(), (Process*)owner, self, src->m_pBodies[i].AsBody());
    }
    sub_0919e60(&Field939<JointMap939>(self, 0x58), &Field939<JointMap939>(src, 0x58));
    copyArray(0x70, capacity * 4ull, self->m_numBodies * 4ull);
    copyArray(0xf8, capacity * 4ull, self->m_numBodies * 4ull);
    using Key = Unk_CompositeKeyframeController;
    if (Field939<Key*>(src, 0x100)) {
        auto key = new Key;
        Field939<Key*>(self, 0x100) = key;
        key->sub_0924f10(self, Field939<Key*>(src, 0x100));
    }
    if (Field939<void*>(src, 0x108)) {
        auto ragdoll = ::operator new(0x68);
        Field939<void*>(self, 0x108) = ragdoll;
        sub_08fa730(ragdoll, self, Field939<void*>(src, 0x108));
    }
    sub_091c240(self);
    if (auto records = Field939<void*>(self, 0x128))
        __builtin_memcpy(records, Field939<void*>(src, 0x128), Field939<U32>(self, 0x40) * 12ull);
    Field939<U32>(src, 0x50) = 0;
    src->m_numBodies = 0;
    Field939<U32>(src, 0x3c) = 0;
}

// Flag word of a rigid body (+0x104); only bit 9 is named here.  File-local view.  [V 0x91ce90]
struct BodyFlags939 {
    U16 low : 9;
    U16 bit9 : 1;   // [V 0x91ce98] set from sub_091ce70's argument [I role]
    U16 high : 6;
};

// @func 0x0091ce70
void sub_091ce70(Composite939* self, bool enable)
{
    for (U32 i = 0; i < self->m_numBodies; ++i)
        Field939<BodyFlags939>(self->m_pBodies[i].AsBody(), 0x104).bit9 = enable;
}

#include "unk/bound-frame.h"

// @func 0x0091ceb0
void OnApplyMotionType(void* composite, Body939* body, I32 oldType, I32 type)
{
    auto self = (Composite939*)composite;
    auto& physics = Field939<U32>(self, 0x1c);
    auto& game = Field939<U32>(self, 0x18);
    auto& deformable = Field939<U32>(self, 0x20);
    auto& tracked = Field939<I32>(self, 0xec);
    if (tracked >= 0) {
        U32 count = sub_0907d80(body->AsBody());
        auto joints = (I32*)__builtin_alloca(count * sizeof(I32) + 16);
        sub_0907de0(body->AsBody(), joints);
        for (U32 i = 0; i < count; ++i) {
            if (joints[i] != tracked) continue;
            Field939<I32>(self, 0xf0) = type == 3 ? tracked : -1;
            break;
        }
    }
    if (type == 3) ++physics;
    else if (oldType == 3) {
        RECON_ASSERT(physics, "m_numPhysicsDrivenBodies > 0", COMPOSITE_FILE, "OnApplyMotionType", 0x510);
        --physics;
    }
    U32 flags = Field939<U32>(body, 0xac);
    if ((flags & 0xe000) == 0x6000) {
        bool was = oldType == 1 || oldType == 2;
        bool now = type == 1 || type == 2;
        if (!was && now) ++deformable;
        else if (was && !now) {
            RECON_ASSERT(deformable, "m_numDeformableBodies > 0", COMPOSITE_FILE, "OnApplyMotionType", 0x51f);
            --deformable;
        }
    }
    if (flags & 0x10000000) {
        if (type == 2) ++physics;
        else if (oldType == 2) {
            RECON_ASSERT(physics, "m_numPhysicsDrivenBodies > 0", COMPOSITE_FILE, "OnApplyMotionType", 0x52c);
            --physics;
        }
    } else {
        if (type == 2) ++game;
        else if (oldType == 2) {
            RECON_ASSERT(game, "m_numGameDrivenBodies > 0", COMPOSITE_FILE, "OnApplyMotionType", 0x538);
            --game;
        }
    }
    auto& inactive = flags & 0x800 ? physics : Field939<U32>(self, 0x24);
    if (!type) ++inactive;
    else if (!oldType) --inactive;

    I32 index = -1;
    for (U32 i = 0; i < self->m_numBodies; ++i) {
        if (body != self->m_pBodies + i) continue;
        index = i;
        break;
    }
    RECON_ASSERT(index != -1, "bodyIndex != kInvalidBodyIndex", COMPOSITE_FILE, "OnApplyMotionType", 0x55c);
    auto& map = Field939<JointMap939>(self, 0x58);
    U32 before = map.count;
    sub_091a090(&map, index);
    ExportJointMapping(body->AsBody(), &map, type, index);
    U32 after = map.count;
    auto& owner = Field939<Process*>(self, 8);
    if (!before && after) {
        if (auto key = Field939<Unk_CompositeKeyframeController*>(self, 0x100))
            key->sub_09259e0();
        auto anim = sub_07dea90(owner);
        if (self->field_00_lo & 0x40) {
            sub_09c7650(anim, 3);
        } else if (Field939<U8>(anim, 0) & 0x80) {
            Locator root = Field939<BoundFrame>(owner, 0xd0).GetLocatorWs();
            auto pose = sub_07dea90(owner);
            auto& joints = Field939<Unk_AnimDataSub28>(pose, 0x28);
            for (U32 i = 0; i < Field939<U16>(Field939<void*>(pose, 0x28), 0xe); ++i) {
                Unk_AnimJointSqt local;
                sub_09dd2d0(&joints, &local, i, Field939<Locator*>(pose, 0x38) + i, &root);
                sub_09f7160(&joints, i, (const Unk_AnimJointXform*)&local);
            }
            Field939<U8>(anim, 0) &= 0x7f;
        }
    } else {
        auto anim = sub_07dea90(owner);
        if (before && !after && (self->field_00_lo & 0x40) &&
            !sub_0bebb00(Field939<void*>(owner, 0x38), 0x32f2d823))
            sub_09c7650(anim, 2);
    }
}

// @func 0x0091e590
bool sub_091e590(Composite939* self)
{
    auto anim = sub_07dea90(Field939<Process*>(self, 8));
    auto joints = &Field939<Unk_AnimDataSub28>(anim, 0x28);
    U32 num = Field939<U16>(Field939<void*>(anim, 0x28), 0xe);
    auto marked = (U8*)__builtin_alloca(num + 16);
    bool changed = false;
    auto scaleSubtrees = [&](U32 offset, float scale) {
        __builtin_memset(marked, 0, num);
        for (U32 i = 0; i < Field939<U32>(self, offset); ++i) {
            U32 root = Field939<U32*>(self, offset + 8)[i];
            for (U32 j = root; j < num; ++j) {
                if (j != root && !marked[sub_09f6e20(joints, j)]) continue;
                auto local = *sub_09f6c50(joints, j);
                Field939<__m128>(&local, 0) = _mm_set1_ps(scale);
                sub_09f7160(joints, j, &local);
                marked[j] = 1;
            }
            changed = true;
        }
    };
    if (Field939<U32>(self, 0xd8) && !(self->field_00_lo & 0x40))
        scaleSubtrees(0xd8, 1.f);
    Field939<U32>(self, 0xd8) = 0;
    if (Field939<U32>(self, 0xc8)) {
        scaleSubtrees(0xc8, 0.f);
        if (!(self->field_00_lo & 0x40)) Field939<U32>(self, 0xc8) = 0;
    }
    return changed;
}

// @func 0x0091f990
void sub_091f990(Composite939* self)
{
    for (U32 i = 0; i < self->m_numBodies; ++i) {
        auto body = self->m_pBodies[i].AsBody();
        if ((Field939<U32>(body, 0xac) & 0x30000) != 0x30000) continue;
        Locator loc;
        GetGameLocatorWs(body, &loc, 0);
        sub_090b4b0(body, &loc);
        Unk_Vec4 linear(_mm_setzero_ps()), angular(_mm_setzero_ps());
        sub_0909b90(body, &linear, &angular);
    }
    if (auto key = Field939<Unk_CompositeKeyframeController*>(self, 0x100))
        key->sub_09259e0();
}

static inline __m128 Conjugate939(__m128 q)
{
    return _mm_xor_ps(q, _mm_set_ps(0.f, -0.f, -0.f, -0.f));
}

static inline __m128 Product939(__m128 a, __m128 b)
{
    __m128 cross = _mm_sub_ps(_mm_mul_ps(_mm_shuffle_ps(a, a, 0xc9), _mm_shuffle_ps(b, b, 0xd2)),
                              _mm_mul_ps(_mm_shuffle_ps(a, a, 0xd2), _mm_shuffle_ps(b, b, 0xc9)));
    __m128 v = _mm_add_ps(_mm_mul_ps(_mm_shuffle_ps(b,b,0xff), a),
                          _mm_add_ps(_mm_mul_ps(_mm_shuffle_ps(a,a,0xff), b), cross));
    return _mm_blend_ps(v, _mm_sub_ps(_mm_mul_ps(a,b), _mm_dp_ps(a,b,0x7f)), 8);
}

// @func 0x0091fa50
void sub_091fa50(Composite939* self)
{
    auto& owner = Field939<NdGameObject*>(self, 8);
    auto bound = owner->sub_07cdf20();
    auto& state = Field939<Motion939*>(self, 0x130);
    for (U32 i = 0; i < self->m_numBodies; ++i) {
        if (!state[i].active) continue;
        auto body = self->m_pBodies[i].AsBody();
        Locator loc;
        GetGameLocatorWs(body, &loc, 0);
        auto xform = sub_0907f10(body, loc);
        Field939<Locator>(state + i, 0x10) = xform;
    }
    auto root = state + self->m_numBodies;
    if (root->active)
        Field939<Locator>(root, 0x10) = bound ? Field939<Locator>(bound, 0) :
                                             Field939<BoundFrame>(owner, 0xd0).GetLocatorWs();
    for (U32 i = 0; i < Field939<U32>(self, 0x40); ++i) {
        auto& info = Field939<Constraint939*>(self, 0x128)[i];
        if (!info.active) continue;
        auto qa = Field939<__m128>(state + info.first, 0x20);
        auto qb = info.second == -1 ? _mm_set_ps(1,0,0,0) : Field939<__m128>(state + info.second, 0x20);
        auto relative = Product939(Conjugate939(qb), qa);
        auto instance = Field939<Ref939**>(self, 0x88)[i];
        auto data = Field939<void*>(instance, 0x18);
        I32 kind = Slot939<I32(*)(void*)>(data, 0x60)(data);
        if (kind == 7) {
            __m128 rotation[3];
            sub_0e20300(rotation, &relative);
            sub_0f61bd0(data, rotation);
        } else if (kind == 2) {
            __m128 a, b, rest, angle;
            sub_0e22970(&a, &Field939<Unk_HkTransform>(data, 0x30));
            sub_0e22970(&b, &Field939<Unk_HkTransform>(data, 0x70));
            auto q = Product939(Conjugate939(b), Product939(relative, a));
            auto axis = _mm_set_ss(1.f);
            sub_0e22e70(&q, &axis, &rest, &angle);
            Field939<float>(data, 0xcc) = _mm_cvtss_f32(angle);
        }
    }
}

// @func 0x0091fef0
void sub_091fef0(Composite939* self)
{
    bool moving = false, full = true, zero = true;
    if (self->m_numBodies) {
        auto owner = Field939<void*>(self, 8);
        float dt = Field939<float>(Field939<void*>(owner, 0xb0), 0x18);
        auto weight = Field939<float*>(self, 0x70);
        auto rate = Field939<float*>(self, 0xf8);
        for (U32 i = 0; i < self->m_numBodies; ++i) {
            float t = weight[i] + dt * rate[i];
            if (!(t < 1.f)) {
                t = 1.f;
                zero = false;
            } else if (t > 0) {
                zero = full = false;
            } else {
                t = 0;
                full = false;
            }
            weight[i] = t;
            if ((rate[i] < 0 && t > 0) || (rate[i] > 0 && t < 1))
                moving = true;
            else rate[i] = 0;
        }
    }
    self->field_00_lo = (self->field_00_lo & 0xc7ff) | (moving << 11) | (full << 12) | (zero << 13);
}

static inline __m128 ReciprocalRoot939(__m128 x)
{
    auto r = _mm_rsqrt_ps(x);
    auto correction = _mm_sub_ps(_mm_set1_ps(3.f), _mm_mul_ps(r, _mm_mul_ps(x,r)));
    return _mm_andnot_ps(_mm_cmple_ps(x, _mm_setzero_ps()),
                         _mm_mul_ps(_mm_mul_ps(r, _mm_set1_ps(.5f)), correction));
}

static inline __m128 AlignAxis939(__m128* basis, __m128 target, __m128 half)
{
    auto axis = basis[0];
    auto dot = _mm_dp_ps(axis, target, 0x7f);
    if (!(_mm_cvtss_f32(dot) >= -.99999f)) {
        __m128 q;
        sub_0e22980(&q, basis);
        return q;
    }
    auto cosineSq = _mm_add_ps(half, _mm_mul_ps(dot, half));
    auto reciprocal = ReciprocalRoot939(cosineSq);
    auto cross = _mm_sub_ps(_mm_mul_ps(_mm_shuffle_ps(axis,axis,0xc9), _mm_shuffle_ps(target,target,0xd2)),
                            _mm_mul_ps(_mm_shuffle_ps(axis,axis,0xd2), _mm_shuffle_ps(target,target,0xc9)));
    auto scale = _mm_mul_ps(half, reciprocal);
    if (_mm_cvtss_f32(dot) < -.999f) {
        auto sineSq = _mm_sub_ps(cosineSq, dot);
        scale = _mm_mul_ps(ReciprocalRoot939(_mm_dp_ps(cross,cross,0x7f)),
                           _mm_mul_ps(sineSq, ReciprocalRoot939(sineSq)));
    }
    return _mm_blend_ps(_mm_mul_ps(cross, scale), _mm_mul_ps(cosineSq, reciprocal), 8);
}

// @func 0x00920020
void sub_0920020(Composite939* self)
{
    sub_08e4320();
    auto half = g_1c06690[16];
    for (U32 i = 0; i < Field939<U32>(self, 0x44); ++i) {
        auto c = Field939<void**>(self, 0x88)[i];
        if (!Field939<void*>(c, 0x10)) continue;
        auto a = Field939<Unk_HkRigidBody*>(c, 0x28);
        auto b = Field939<Unk_HkRigidBody*>(c, 0x30);
        auto first = sub_0904fa0(a);
        auto second = sub_0904fa0(b);
        if (!first || !second || (Field939<U8>(a, 0x15c) | 1) == 5) continue;
        Locator loc;
        if (Field939<U8>(b, 0x15c) == 4) {
            GetGameLocatorWs(second, &loc, 0);
            sub_0907f10(second, loc);
        } else loc = Field939<Locator>(second, 0);
        Unk_HkTransform world;
        world.m_translation = loc.m_pos.m;
        sub_0e20300(world.m_col, &loc.m_rot.m);
        auto data = Field939<void*>(c, 0x18);
        auto kind = [&]() { return Slot939<I32(*)(void*)>(data, 0x60)(data); };
        if (kind() == 12 && Field939<U8*>(Field939<void*>(c, 0x60), 0x30)[Field939<U16>(data, 0x38)])
            continue;
        Unk_HkTransform pivotB, pivotA;
        sub_0f645c0(data, 1, &pivotB);
        pivotB.sub_0e20990(world, pivotB);
        sub_0f645c0(data, 0, &pivotA);
        auto rotation = Product939(g_16982c0.m_ws.m_qTrans.m_rotation, Field939<__m128>(a, 0x1e0));
        if (kind() == 2 || kind() == 1) {
            __m128 cols[3], basis[3];
            sub_0e20300(cols, &rotation);
            sub_0e1e860(basis, cols, pivotA.m_col);
            auto adjust = AlignAxis939(basis, pivotB.m_col[0], half);
            rotation = Product939(adjust, rotation);
        }
        __m128 delta;
        sub_0e24c70(&delta, &rotation, &pivotA.m_translation);
        loc.m_pos.m = _mm_sub_ps(pivotB.m_translation, delta);
        loc.m_rot.m = rotation;
        sub_0905610(first, loc);
    }
    sub_08e43c0();
}

// @func 0x009204d0
void sub_09204d0(Composite939* self, Unk_AnimDataSub28* joints, const Unk_AnimJointXform* targets)
{
    auto& map = Field939<JointMap939>(self, 0x58);
    for (U32 i = map.entries[0].joint < 0; i < map.count; ++i) {
        U32 index = map.entries[i].joint;
        auto from = sub_09f6c50(joints, index);
        auto& to = targets[index];
        auto weight = _mm_set1_ps(Field939<float*>(self, 0x70)[map.entries[i].body]);
        Unk_AnimJointXform pose;
        pose.m_trans.m = _mm_add_ps(from->m_trans.m, _mm_mul_ps(_mm_sub_ps(to.m_trans.m, from->m_trans.m), weight));
        pose.m_rot = sub_0cd19b0(from->m_rot, to.m_rot, weight);
        pose.m_scale.m = _mm_add_ps(from->m_scale.m, _mm_mul_ps(_mm_sub_ps(to.m_scale.m, from->m_scale.m), weight));
        sub_09f7160(joints, index, &pose);
    }
}

#include "unk/startup.h"

// @func 0x009207b0
void UpdateCloth(Composite939* self)
{
    auto anim = sub_07dea90(Field939<Process*>(self, 8));
    struct Label { U32 index, value; };
    auto& labels = Field939<Label*>(anim, 0x130);
    auto& n = Field939<U32>(anim, 0x138);
    if (!g_16e18f0[0]) {
        RECON_ASSERT(!labels, "pAnimData->m_pClothSkinningBoneMatsLabels == NULL",
                     COMPOSITE_FILE, "UpdateCloth", 0x8cb);
        RECON_ASSERT(!n, "pAnimData->m_numClothSkinningBoneMatsLabels == 0",
                     COMPOSITE_FILE, "UpdateCloth", 0x8cc);
        Field939<void*>(anim, 0x128) = nullptr;
        return;
    }
    auto& count = Field939<U32>(self, 0x38);
    bool useLabels = g_16e18f0[1] && g_16e18f0[2];
    n = useLabels ? count : 0;
    if (!count) return;
    RECON_ASSERT(!labels, "pAnimData->m_pClothSkinningBoneMatsLabels == NULL",
                 COMPOSITE_FILE, "UpdateCloth", 0x8ad);
    if (useLabels) {
        Unk_AllocContext ctx = {0x31};
        labels = (Label*)sub_0c812c0(count * sizeof(Label), &ctx, 8);
    }
    for (U32 i = 0; i < count; ++i) {
        auto body = (Unk_ClothBody*)(Field939<U8*>(self, 0x80) + 0xac0 * i);
        if (useLabels) {
            labels[i].index = 0xffffffff;
            labels[i].value = 0xbadfaded;
            n = count;
        }
        auto& simulation = Field939<void*>(body, 0x158);
        if ((self->field_00_lo & 0x80) && simulation) {
            auto ownerAnim = sub_07dea90(Field939<Process*>(body, 0x4e0));
            auto pose = Field939<Locator*>(ownerAnim, 0x38);
            auto root = sub_08ecbc0(body);
            Unk_Vec4 dt(_mm_set1_ps(GetProcessDeltaTime()));
            sub_08e5240(simulation, &root, pose, &dt);
        }
        sub_08f12d0(body);
    }
}

// @func 0x00920aa0
void sub_0920aa0(Composite939* self, intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    auto fix = [&](uintptr_t& p) {
        if (p && p >= lo && p < hi) p += delta;
    };
    auto field = [&](U32 offset) { fix(Field939<uintptr_t>(self, offset)); };
    field(8);
    for (U32 i = 0; i < self->m_numBodies; ++i) {
        auto body = self->m_pBodies + i;
        if (body) sub_0907570(body->AsBody(), delta, (const void*)lo, (const void*)hi);
    }
    field(0x48);
    for (U32 i = 0; i < Field939<U32>(self, 0x2c); ++i) {
        if (auto p = Jointed939(self, i))
            Slot939<void(*)(void*, intptr_t, uintptr_t, uintptr_t)>(p, 0x88)(p, delta, lo, hi);
        fix(Field939<uintptr_t*>(self, 0x78)[i]);
    }
    for (U32 i = 0; i < Field939<U32>(self, 0x38); ++i) {
        if (auto cloth = Field939<U8*>(self, 0x80))
            sub_08edff0((Unk_ClothBody*)(cloth + 0xac0 * i), delta, lo, hi);
    }
    field(0x80);
    field(0x78);
    field(0x88);
    field(0x98);
    field(0xa0);
    field(0xa8);
    for (U32 i = 0; i < Field939<U32>(self, 0xb8); ++i)
        fix(Field939<uintptr_t>(Field939<FxEntry939*>(self, 0xc0) + i, 8));
    field(0xc0);
    field(0xe0);
    field(0xd0);
    sub_0919ed0(&Field939<JointMap939>(self, 0x58), delta, lo, hi);
    field(0x70);
    field(0xf8);
    if (auto key = Field939<Unk_CompositeKeyframeController*>(self, 0x100)) {
        key->sub_0924fb0(delta, lo, hi);
        field(0x100);
    }
    if (auto controller = Field939<void*>(self, 0x108)) {
        sub_08faac0(controller, delta, lo, hi);
        field(0x108);
    }
    field(0x128);
    field(0x130);
}

static inline __m128 Rotate939(__m128 q, __m128 v)
{
    auto cross = [](__m128 a, __m128 b) {
        auto c = _mm_sub_ps(_mm_mul_ps(a, _mm_shuffle_ps(b,b,9)),
                            _mm_mul_ps(b, _mm_shuffle_ps(a,a,9)));
        return _mm_shuffle_ps(c,c,9);
    };
    auto c = cross(q, v);
    auto d = _mm_add_ps(_mm_mul_ps(_mm_shuffle_ps(q,q,0xff), c), cross(q,c));
    return _mm_add_ps(v, _mm_add_ps(d,d));
}

// @func 0x00920fd0
void sub_0920fd0(Composite939* self)
{
    auto& owner = Field939<Process*>(self, 8);
    if (self->field_00_lo & 0x20) {
        self->field_00_lo &= ~0x20;
        if (!(self->field_00_lo & 4) && Field939<U32>(owner, 0x8c))
            sub_091e460(self);
    }
    if (self->field_00_lo & 4) return;
    if (sub_0920ef0(self)) {
        auto& root = Field939<Unk_JointParams*>(self, 0xa0)[-1];
        auto loc = Field939<BoundFrame>(owner, 0xd0).GetLocatorWs();
        if (self->field_00_lo & 0x10) {
            auto delta = _mm_sub_ps(root.m_trans, loc.m_pos.m);
            float distanceSq = _mm_cvtss_f32(_mm_dp_ps(delta, delta, 0x71));
            float dot = _mm_cvtss_f32(_mm_dp_ps(root.m_rot, loc.m_rot.m, 0xf1));
            if (distanceSq < .00001f && __builtin_fabsf(dot) > .999f) return;
        }
        root.m_trans = loc.m_pos.m;
        root.m_rot = loc.m_rot.m;
        self->field_00_lo |= 0x10;
    } else self->field_00_lo &= ~0x10;
    auto anim = sub_07dea90(owner);
    auto skel = Field939<void*>(anim, 0x98);
    if (!skel) skel = Field939<void*>(anim, 0x18);
    auto desc = Field939<Unk_RsxSkel*>(skel, 0x28);
    auto bind = sub_09bb0b0(desc);
    auto hierarchy = desc->GetHierarchy();
    auto& pose = Field939<Unk_JointParams*>(self, 0xa0);
    for (U32 i = 0; i < desc->m_numJoints; ++i) {
        I32 p = hierarchy[i].m_parent;
        pose[i] = bind[i];
        if (p < 0) continue;
        pose[i].m_rot = Product939(pose[p].m_rot, bind[i].m_rot);
        pose[i].m_trans = _mm_add_ps(pose[p].m_trans, Rotate939(pose[p].m_rot, bind[i].m_trans));
    }
    auto& count = Field939<U32>(self, 0x2c);
    for (I32 i = (I32)count - 1; i >= 0; --i)
        sub_08d3220((U32)i < count ? Jointed939(self, i) : nullptr, (U8*)self + 0x98);
    for (I32 i = desc->m_numJoints - 1; i > 0; --i) {
        I32 p = hierarchy[i].m_parent;
        auto inverse = Conjugate939(pose[p].m_rot);
        pose[i].m_rot = Product939(inverse, pose[i].m_rot);
        if ((self->field_00_lo & 2) && p)
            pose[i].m_trans = bind[i].m_trans;
        else
            pose[i].m_trans = Rotate939(inverse, _mm_sub_ps(pose[i].m_trans, pose[p].m_trans));
    }
    self->field_00_lo |= 8;
}

static inline __m128 InverseRotate939(const __m128* columns, __m128 x)
{
    return _mm_or_ps(_mm_or_ps(_mm_dp_ps(columns[0],x,0x71), _mm_dp_ps(columns[1],x,0x72)),
                     _mm_dp_ps(columns[2],x,0x74));
}

static inline bool Contains939(void** list, U32 count, void* item)
{
    for (U32 i = 0; i < count; ++i)
        if (list[i] == item) return true;
    return false;
}

static inline void OrderConstraints939(Composite939* self, Unk_HkRigidBody* anchor)
{
    auto& list = Field939<void**>(self, 0x88);
    U32 active = Field939<U32>(self, 0x40);
    auto sorted = (void**)__builtin_alloca(active * sizeof(void*) + 16);
    U32 n = 0;
    for (U32 i = 0; i < active; ++i) {
        auto root = list[i];
        auto parent = Field939<void*>(root, 0x30);
        if (!parent || Field939<U8>(parent, 0x15c) != 4 || Contains939(sorted, n, root))
            continue;
        // Walk up the keyframed chain, then gather dependent constraints breadth first.
        for (;;) {
            void* next = nullptr;
            for (U32 k = 0; k < Field939<U16>(parent, 0x100); ++k) {
                auto c = Field939<void*>(Field939<U8*>(parent, 0xf8) + 64 * k, 0);
                if (!c) continue;
                auto p = Field939<void*>(c, 0x30);
                if (p && Field939<U8>(p, 0x15c) == 4 && Contains939(list, active, c)) {
                    next = c;
                    break;
                }
            }
            if (!next) break;
            root = next;
            parent = Field939<void*>(root, 0x30);
            if (parent == anchor) break;
        }
        U32 start = n;
        sorted[n++] = root;
        for (U32 j = start; j < n; ++j) {
            auto entity = Field939<void*>(sorted[j], 0x28);
            for (I32 k = 0; k < Field939<I32>(entity, 0x110); ++k) {
                auto c = Field939<void**>(entity, 0x108)[k];
                if (!Contains939(sorted, n, c) && Contains939(list, active, c))
                    sorted[n++] = c;
            }
        }
    }
    Field939<U32>(self, 0x44) = n;
    for (U32 i = 0; i < active; ++i)
        if (!Contains939(sorted, n, list[i])) sorted[n++] = list[i];
    __builtin_memcpy(list, sorted, n * sizeof(void*));
}

// @func 0x0091d370
void UpdatePhysicalizedConstraints(Composite939* self)
{
    auto& owner = Field939<NdGameObject*>(self, 8);
    auto bound = owner->sub_07cdf20();
    auto anchor = bound ? Field939<Unk_HkRigidBody*>(bound, 0x40) : nullptr;
    auto loc = Field939<BoundFrame>(owner, 0xd0).GetLocatorWs();
    Unk_HkTransform frame;
    sub_0e20300(frame.m_col, &loc.m_rot.m);
    frame.m_translation = loc.m_pos.m;
    if (anchor) {
        Unk_HkTransform base;
        sub_0e20300(base.m_col, &Field939<__m128>(bound, 0x10));
        base.m_translation = Field939<__m128>(bound, 0);
        sub_0e20c80(&frame, &base, &frame);
    } else {
        auto& world = g_16982c0.m_ws.m_qTrans;
        __m128 columns[3];
        sub_0e20300(columns, &world.m_rotation);
        auto p = InverseRotate939(columns, frame.m_translation);
        frame.m_translation = InverseRotate939(columns, _mm_sub_ps(p, world.m_translation));
        for (auto& axis : frame.m_col)
            axis = InverseRotate939(columns, axis);
    }
    auto& list = Field939<void**>(self, 0x88);
    auto& active = Field939<U32>(self, 0x40);
    bool changed = false;
    for (U32 i = 0; i < active;) {
        if (Field939<void*>(list[i], 0x10)) {
            ++i;
            continue;
        }
        auto item = list[i];
        list[i] = list[--active];
        list[active] = item;
        changed = true;
    }
    for (U32 i = active; i < Field939<U32>(self, 0x3c); ++i) {
        auto c = list[i];
        auto a = Field939<void*>(c, 0x28);
        auto b = Field939<void*>(c, 0x30);
        if (!Field939<void*>(a, 0x10)) continue;
        if (b) {
            if (!Field939<void*>(b, 0x10)) continue;
        } else {
            auto data = Field939<void*>(c, 0x18);
            RECON_ASSERTF(sub_0f641b0(data), "hkpConstraintDataUtils::constraintSupportsPivotGetSet(pData)",
                          COMPOSITE_FILE, "UpdatePhysicalizedConstraints", 0xb81, "Unsupported constraint in '%s'",
                          Slot939<const char*(*)(void*)>(owner, 0x30)(owner));
            if (anchor) {
                if (!Field939<void*>(anchor, 0x10)) continue;
                sub_0f5eff0(c, 0, anchor);
            }
            Unk_HkTransform pivot;
            sub_0f645c0(data, 1, &pivot);
            pivot.sub_0e20990(frame, pivot);
            sub_0f644e0(data, &pivot, 1);
            if (Slot939<I32(*)(void*)>(data, 0x60)(data) == 7) {
                auto rotation = &Field939<__m128>(data, 0xd0);
                sub_0e1e860(rotation, frame.m_col, rotation);
            }
        }
        if (!(self->field_00_lo & 0x200)) {
            auto data = Field939<void*>(c, 0x18);
            I32 type = Slot939<I32(*)(void*)>(data, 0x60)(data);
            if ((type == 2 && Field939<U8>(data, 0xc2)) || (type == 6 && Field939<U8>(data, 0xb2))
                || (type == 7 && sub_0f61d50(data)))
                self->field_00_lo |= 0x200;
        }
        sub_0f752f0(g_16982c0.m_pWorld, c);
        if (sub_0921f70(c)) {
            sub_0f5c6b0(c, Field939<void*>(Field939<void*>(c, 0x28), 0x128));
            self->field_00_lo |= 0x100;
        }
        auto displaced = list[active];
        list[active] = c;
        list[i] = displaced;
        ++active;
        changed = true;
    }
    if ((self->field_00_lo & 0x240) == 0x240) self->field_00_lo |= 0x400;
    if (changed) OrderConstraints939(self, anchor);
    if (self->field_00_lo & 0x400) sub_0922100(self);
}

#include "unk/script.h"
#include "unk/ndlib-fx.h"

static inline void RegisterOwner939(Composite939* self)
{
    U32 index = g_16d8aa0;
    if (index == 256) {
        for (index = 0; index < 256; ++index)
            if (!ValidOwner939(g_16cea80[index])) break;
        RECON_ASSERTF(index < 256, "foundSlot", COMPOSITE_FILE, "Init", 0x38c,
                      "Out of JointedBody (ragdoll) instances!");
        if (index == 256) return;
    } else ++g_16d8aa0;
    Field939<U32>(self, 0x30) = index;
    auto owner = Field939<Process*>(self, 8);
    auto& h = g_16cea80[index];
    h.m_pRec = owner ? Field939<Unk_ProcessHandleRec*>(owner, 0x78) : nullptr;
    h.m_id = owner ? owner->field_8c : 0;
}

static inline U32 InitJointed939(Composite939* self, void* info, void* skel)
{
    U32 added = 0;
    auto& count = Field939<U32>(self, 0x2c);
    auto& bodies = Field939<void**>(self, 0x78);
    if (Field939<U8>(info, 0x5b)) {
        auto setup = Field939<void*>(info, 0x60);
        if (!setup && skel) setup = Field939<void*>(skel, 0x48);
        if (setup) {
            auto resource = Field939<void*>(setup, 8);
            auto extra = Field939<U32>(setup, 4) >= 2 ? Field939<void*>(setup, 0x18) : nullptr;
            if (resource) {
                count = sub_08d1380(resource);
                if (count) {
                    bodies = new void*[count];
                    RegisterOwner939(self);
                }
                added = InitJointedBodies(Field939<Process*>(self, 8), bodies, resource, count,
                        Field939<U32>(self, 0x30), 0, self->field_00_lo & 1, 0, extra,
                        Field939<U8>(info, 0x59), Field939<U8>(info, 0x5a), Field939<void*>(setup, 0x20),
                        0, Field939<U32>(info, 0x74), Field939<float>(info, 0x50), Field939<float>(info, 0x54));
            }
        }
    }
    if (count) {
        sub_091c3d0(self, skel);
        if (Field939<void*>(info, 0x18))
            sub_091b0e0(self, count ? Jointed939(self, 0) : nullptr);
    }
    return added;
}

static inline void InitCloth939(Composite939* self, void* info, U32& status)
{
    auto& owner = Field939<Process*>(self, 8);
    U32 extra = g_16e18f0[0x148] && Field939<U32>(owner, 0x30) == 0xa5a63e9b;
    auto& count = Field939<U32>(info, 0x38);
    if (!(count + extra)) return;
    auto source = Field939<Process*>(info, 0x30);
    if (!source) source = owner;
    Field939<U8>(sub_07dea90(owner), 1) |= 0x40;
    if (Field939<U8>(g_1524a70.field_00, 0x2f7d))
        Field939<float>(sub_07dea90(owner), 0x13c) = 1.5f;
    U32 n = count + extra;
    Field939<U32>(self, 0x38) = n;
    auto storage = (U8*)::operator new[](n * size_t(0xac0));
    for (U32 i = 0; i < n; ++i)
        sub_08ebae0((Unk_ClothBody*)(storage + 0xac0 * i));
    auto& cloth = Field939<U8*>(self, 0x80);
    cloth = storage;
    status = 0;
    U32 used = 0;
    for (U32 i = 0; i < count; ++i) {
        auto body = (Unk_ClothBody*)(cloth + 0xac0 * used);
        auto proto = Field939<void**>(info, 0x20)[i];
        auto loc = Field939<BoundFrame>(owner, 0xd0).GetLocatorWs();
        auto config = Field939<void**>(info, 0x28)[i];
        auto pose = Field939<Locator*>(sub_07dea90(source), 0x38);
        if (sub_08ebe00(body, proto, &loc, owner, config, source, pose, used)) ++used;
    }
    Field939<U32>(self, 0x38) = used + extra;
    AddClothOwner(owner);
}

static inline void InitPlatform939(Composite939* self)
{
    auto attached = sub_07e49a0(Field939<NdGameObject*>(self, 8));
    if (!attached) return;
    auto platform = sub_0a6c290(attached);
    RECON_ASSERT(platform, "pPlatformBody", COMPOSITE_FILE, "Init", 0x41f);
    sub_091c670(self, platform);
    for (U32 i = 0; i < self->m_numBodies; ++i) {
        sub_09098e0(self->m_pBodies[i].AsBody());
        if ((Field939<U32>(self->m_pBodies + i, 0xac) & 0x30000) != 0x10000) continue;
        if (Field939<U8>(platform, 0x56) & 1) {
            sub_0a6cc00(self->m_pBodies[i].AsBody(), 1);
            Field939<U32>(self->m_pBodies + i, 0xac) |= 0x10000000;
        }
        sub_0908d70(self->m_pBodies[i].AsBody(), 2);
    }
}

using Collection939 = Unk_HavokProtoCollection;

static inline Collection939* LookupCollection939(U32 name)
{
    return (Collection939*)sub_09cb4d0(name);
}

static inline Collection939* PieceCollection939(void* draw, U32 i)
{
    auto entry = Field939<U8*>(draw, 0x18) + 0x210 * i;
    if (!entry[0x205]) return nullptr;
    auto piece = Field939<void*>(entry, 0x10);
    return piece ? LookupCollection939(Field939<U32>(piece, 0x18)) : nullptr;
}

static inline bool InitArt939(Composite939* self, void* info, void* anim, I32& joint, U32& success, I32& joints)
{
    auto skel = Field939<void*>(anim, 0x18);
    if (skel) {
        auto id = Field939<U32>(info, 0xc);
        if (id) joint = sub_09c78a0(anim, id);
        if (joint < 0) {
            auto record = sub_079f6c0(g_1524a70.field_48, sub_09d1470(Field939<U32>(skel, 0x50)));
            if (record && Field939<U32>(record, 0x330))
                joint = sub_09c78a0(anim, Field939<U32>(record, 0x330));
        }
    }
    auto& owner = Field939<Process*>(self, 8);
    auto draw = sub_07e0050(owner);
    if (!draw) return false;
    auto& count = Field939<U32>(self, 0x3c);
    self->m_numBodies = count = 0;
    U32 pieces = Field939<U32>(draw, 0x20);
    auto& art = Field939<Collection939*>(self, 0x110);
    art = Field939<Collection939*>(info, 0x68);
    if (!pieces && !art) art = LookupCollection939(Field939<U32>(info, 8));
    if (!art && Field939<U8>(info, 0x58) && Field939<U8>(info, 0x5b)) {
        if (skel) {
            auto id = sub_09d1470(Field939<U32>(skel, 0x50));
            art = LookupCollection939(id);
            if (!art) art = LookupCollection939(sub_0be8610(id, "-ragdoll", true));
        }
        if (!art) {
            Slot939<void(*)(void*)>(owner, 0x260)(owner);
            sub_0bedd70("Could not find ragdoll data for %s\n", "");
            return false;
        }
    }
    U32 extra = 0, keys = 0;
    auto measure = [&](Collection939* c) {
        self->m_numBodies += c->m_numPieces;
        joints += c->m_numPieces;
        for (U32 i = 0; i < c->m_numBreakableBodies; ++i) {
            ++self->m_numBodies;
            extra += CountMaxBreakableRigidBodies(c->field_38[i]) - 1;
            auto proto = c->field_38[i];
            keys += Field939<U32>(proto, 0x3c);
            sub_09104d0((const Unk_HkBreakableShape*)proto->m_pRoot->field_18, &joints);
        }
        count += c->field_44;
    };
    if (art) measure(art);
    else for (U32 i = 0; i < pieces; ++i)
        if (auto c = PieceCollection939(draw, i)) measure(c);
    auto& capacity = Field939<U32>(self, 0x14);
    capacity = self->m_numBodies + extra;
    if (!capacity) return true;
    self->m_pBodies = AllocateBodies939(capacity);
    if (count) {
        Field939<void*>(self, 0x88) = sub_0c810b0(count * 8ull, 16);
        Field939<void*>(self, 0x90) = sub_0c810b0(count * 8ull, 16);
    }
    if (keys) {
        Field939<void*>(self, 0xd0) = sub_0c810b0(keys * 4ull, 16);
        Field939<void*>(self, 0xe0) = sub_0c810b0(keys * 4ull, 16);
    }
    U32 bodies = 0, constraints = 0;
    auto append = [&](Collection939* c) {
        U32 start = bodies;
        bodies = InitBodiesFromArtItem(self, c, start);
        if (c->field_44)
            constraints = InitConstraintsFromArtItem(self, c, constraints, start);
        if (Field939<U32>(c, 0x20) >= 0x1005 && Field939<I32>(c, 0x50) >= 0 && Field939<I32>(self, 0xec) == -1)
            Field939<I32>(self, 0xec) = Field939<I32>(c, 0x50);
    };
    if (art) append(art);
    else for (U32 i = 0; i < pieces; ++i)
        if (auto c = PieceCollection939(draw, i)) append(c);
    self->m_numBodies = success = Field939<U32>(self, 0x24) = bodies;
    count = constraints;
    if (count) sub_091c240(self);
    return true;
}

// @func 0x0091b1d0
U32 sub_091b1d0(Composite939* self, void* info)
{
    const U32 failure = 0xcf60005;
    auto& capacity = Field939<U32>(self, 0x14);
    RECON_ASSERT(!self->m_numBodies && !capacity, "m_numBodies == 0 && m_numMaxBodies == 0",
                 COMPOSITE_FILE, "Init", 0x270);
    auto owner = Field939<Process*>(info, 0);
    if (!owner) {
        Field939<U32>(self, 0x34) = 0;
        return failure;
    }
    Field939<Process*>(self, 8) = owner;
    self->field_00_lo = (self->field_00_lo & ~1) | Field939<U8>(info, 0x58);
    auto anim = sub_07dea90(owner);
    if (!anim) return failure;
    auto skel = Field939<void*>(anim, 0x98);
    if (!skel) skel = Field939<void*>(anim, 0x18);
    self->field_00_lo |= 0x40;
    if (auto fx = Field939<void*>(info, 0x18)) sub_091a420(self, fx);
    U32 success = 0, status = failure;
    I32 joint = -1, joints = 0;
    if (Field939<U32>(info, 0x74)) {
        self->field_00_lo |= 1;
    } else if (Field939<void*>(info, 0x40)) {
        self->field_00_lo |= 1;
        status = InitFromCharacterCollArray(self, info, &success);
    } else if (Field939<void*>(info, 0x48)) {
        self->field_00_lo |= 1;
        status = InitFromCharacterCollArrayT1(self, info, &success);
    } else if (auto count = Field939<U32>(info, 0x14)) {
        self->m_numBodies = capacity = Field939<U32>(self, 0x24) = count;
        self->m_pBodies = AllocateBodies939(count);
        for (U32 i = 0; i < self->m_numBodies; ++i)
            RECON_ASSERT(self->m_pBodies + i, "pBody", COMPOSITE_FILE, "Init", 0x2b0);
        success = self->m_numBodies;
        status = 0;
    } else if (g_1525c90[1] || !(self->field_00_lo & 1)) {
        if (!InitArt939(self, info, anim, joint, success, joints)) return failure;
    }
    Field939<U32>(self, 0xe8) = Field939<U32>(self, 0xc8);
    if (g_1525c90[1]) {
        if (Field939<U8>(info, 0x58) && Field939<U8>(info, 0x5b) && !InitRagdollController(self))
            return failure;
    } else success += InitJointed939(self, info, skel);
    Field939<U8*>(self, 0x70) = ZeroArray939(capacity * 4ull);
    Field939<U8*>(self, 0xf8) = ZeroArray939(capacity * 4ull);
    self->field_00_lo |= 0x2000;
    if ((self->field_00_lo & 1) && g_1525c90[1] && Field939<U8>(info, 0x5b))
        if (auto controller = Field939<void*>(self, 0x108))
            joints += sub_08fabc0(controller);
    sub_0919e10(&Field939<JointMap939>(self, 0x58), joints);
    if (!g_1525c90[1] && (self->field_00_lo & 1)) {
        Field939<U32>(self, 0x50) = 0;
        status = 0;
    } else if (success) {
        Field939<U32>(self, 0x50) = 0;
        sub_091c500(self, Field939<U32>(info, 0x10));
        status = 0;
    }
    if (!Field939<U8>(info, 0x70))
        for (U32 i = 0; i < self->m_numBodies; ++i)
            sub_0905dc0(self->m_pBodies[i].AsBody(), false, true);
    InitCloth939(self, info, status);
    InitPlatform939(self);
    Field939<U32>(self, 0x34) = joint == -1 ? 0 : sub_091c710(self, joint);
    return status;
}

static inline Locator Compose939(const Locator& parent, __m128 rotation, __m128 translation)
{
    Locator result;
    result.m_pos.m = _mm_add_ps(parent.m_pos.m, Rotate939(parent.m_rot.m, translation));
    result.m_rot.m = Product939(parent.m_rot.m, rotation);
    return result;
}

static inline Locator Mapped939(Composite939* self, const Joint939& entry)
{
    auto& body = Field939<Locator>(self->m_pBodies + entry.body, 0);
    return Compose939(body, entry.transform[1], entry.transform[2]);
}

static inline void LocalToWorld939(Unk_AnimDataSub28* joints, U32 i, const Locator& root, bool useBind)
{
    auto p = sub_09f6e20(joints, i);
    auto parent = p < 0 && !useBind ? root : *(const Locator*)sub_09f6a80(joints, U32(p));
    auto local = *sub_09f6c50(joints, i);
    if (useBind) {
        local.m_trans = sub_09f6900(joints)[i].m_trans;
        sub_09f7160(joints, i, &local);
    }
    auto loc = Compose939(parent, local.m_rot.m, local.m_trans.m);
    sub_09f6c30(joints, i, &loc);
}

// @func 0x0091e840
bool sub_091e840(Composite939* self)
{
    for (U32 i = 0; i < Field939<U32>(self, 0x2c); ++i) {
        auto body = Field939<void**>(self, 0x78)[i];
        Slot939<void(*)(void*)>(body, 0x38)(body);
    }
    auto& map = Field939<JointMap939>(self, 0x58);
    sub_091a0f0(&map);
    if (!map.count) {
        self->field_00_b16 = 1;
        return false;
    }
    auto& owner = Field939<NdGameObject*>(self, 8);
    if (Field939<U8>(self, 2) & 8)
        sub_091c670(self, owner->sub_07cdf20());
    bool changed = (Field939<U32>(self, 0xd8) || Field939<U32>(self, 0xc8)) && sub_091e590(self);
    if (self->field_00_lo & 0x8000) {
        if (self->field_00_lo & 0x40) sub_091f990(self);
        self->field_00_lo &= ~0x8000;
    }
    I32 level = 0;
    U32 n = self->m_numBodies;
    for (U32 i = 0; i < n; ++i) {
        if (i + 1 < n) {
            __builtin_prefetch(self->m_pBodies + i + 1);
            __builtin_prefetch((U8*)(self->m_pBodies + i + 1) + 0x80);
        }
        I32 value = sub_090cb60(self->m_pBodies[i].AsBody());
        if (value > level) level = value;
    }
    self->field_00_b16 = level < 2;
    if (auto controller = Field939<void*>(self, 0x108)) sub_08fc9e0(controller);
    if (level < 2 && !(self->field_00_lo & 0x840)) return changed;
    if (self->field_00_lo & 0x400) sub_091fa50(self);
    if (auto key = Field939<Unk_CompositeKeyframeController*>(self, 0x100))
        if (self->field_00_lo & 0x4000) key->sub_0925a60();
    if (self->field_00_lo & 0x100) RegisterForFrameSyncEnd(self);
    if (self->field_00_lo & 0x800) sub_091fef0(self);
    if (self->field_00_lo & 0x1000) return false;
    if (Field939<U32>(self, 0x44)) sub_0920020(self);

    ScopedTempAllocator alloc("", 0, "");
    auto anim = sub_07dea90((Process*)owner);
    auto joints = &Field939<Unk_AnimDataSub28>(anim, 0x28);
    Unk_AnimJointXform* original = nullptr;
    if (!(self->field_00_lo & 0x2000)) {
        auto size = map.range * sizeof(Unk_AnimJointXform);
        original = (Unk_AnimJointXform*)::operator new[](size);
        __builtin_memcpy(original, Field939<void*>(anim, 0x30), size);
    }
    U32 start = 0;
    if (map.entries[0].joint == -1) {
        owner->sub_07cdd90(Mapped939(self, map.entries[0]));
        start = 1;
    } else if (Field939<I32>(self, 0xf0) >= 0) {
        I32 tracked = Field939<I32>(self, 0xf0);
        for (U32 i = 0; i < map.count; ++i) {
            auto& entry = map.entries[i];
            if (entry.joint != tracked) continue;
            auto base = Mapped939(self, entry);
            Unk_Mat44 m;
            sub_09f6e60(joints, &m, tracked);
            for (U32 j = 0; j < 3; ++j)
                m.row[j].m = _mm_blend_ps(m.row[j].m, _mm_setzero_ps(), 8);
            m.row[3].m = _mm_blend_ps(m.row[3].m, _mm_set1_ps(1.f), 8);
            Unk_Vec4 rotation;
            sub_0cd1060(&rotation, m);
            owner->sub_07cdd90(Compose939(base, rotation.m, m.row[3].m));
            break;
        }
    }
    auto words = (size_t(map.range) + 63) >> 6;
    auto mapped = new U64[words]();
    for (U32 i = start; i < map.count; ++i) {
        auto& entry = map.entries[i];
        if (!entry.flags) {
            auto loc = Mapped939(self, entry);
            sub_09f6c30(joints, entry.joint, &loc);
        } else if (entry.flags & 1) {
            sub_09f7160(joints, entry.joint, (const Unk_AnimJointXform*)entry.transform);
            continue;
        } else if (!(entry.flags & 2)) continue;
        mapped[entry.joint >> 6] |= U64(1) << (entry.joint & 63);
    }
    auto root = Field939<BoundFrame>(owner, 0xd0).GetLocatorWs();
    for (U32 i = 0; i < map.range; ++i) {
        if (mapped[i >> 6] & (U64(1) << (i & 63))) {
            auto world = (const Locator*)sub_09f6a80(joints, i);
            Unk_AnimJointSqt local;
            sub_09dd2d0(joints, &local, i, world, &root);
            sub_09f7160(joints, i, (const Unk_AnimJointXform*)&local);
        } else LocalToWorld939(joints, i, root, false);
    }
    if ((self->field_00_lo & 2) && !Field939<U32>(self, 0x18) && !Field939<U32>(self, 0x44))
        for (U32 i = 1; i < map.range; ++i)
            LocalToWorld939(joints, i, root, true);
    U32 first = map.range;
    if (!(self->field_00_lo & 0x2000)) {
        sub_09204d0(self, joints, original);
        first = 0;
    }
    if (!(self->field_00_lo & 0x40))
        for (U32 i = first; i < Field939<Unk_RsxSkel*>(joints, 0)->m_numJoints; ++i)
            LocalToWorld939(joints, i, root, false);
    return true;
}
