// shared/src/gamelib/ndphys/havok-base.cpp (TU 919, 0x8e2930..0x8e4a74).
// Game-side world setup, listeners, deferred disposal and locking. The job
// counter is positive for recursive writes, negative for readers. A separate
// word at +0x4c0 uses its high bit for exclusive ownership. A read inside
// the same job's write lock does not take a second lock.
// Names HavokInit, HavokClose and Destroy come from assertion strings.
// HavokInitMainThread is the job name at 0x8e4a54. Other roles INFERRED.
#include <stdio.h>
#include "unk/ndphys.h"
#include "unk/process.h"
#include "unk/job.h"
#include "unk/render.h"
#include "unk/ndlib-io.h"
#include "unk/anim-layer.h"
#include "unk/assert.h"

#define HAVOK_BASE_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/ndphys/havok-base.cpp"

template<class T>
static inline T Read919(const void* p, size_t offset)
{
    T value;
    __builtin_memcpy(&value, (const uint8_t*)p + offset, sizeof(T));
    return value;
}

template<class T>
static inline void Set919(void* p, size_t offset, T value)
{
    __builtin_memcpy((uint8_t*)p + offset, &value, sizeof(T));
}

struct Unk_919Listener {
    struct Slots {
        void (*vf_00)(Unk_919Listener*);
        void (*vf_08)(Unk_919Listener*);
        void (*vf_10)(Unk_919Listener*);
        uint8_t (*vf_18)(Unk_919Listener*);
        uint32_t (*vf_20)(Unk_919Listener*, char*, uint32_t, uint8_t);
        void (*vf_28)(Unk_919Listener*);
        void (*vf_30)(Unk_919Listener*, void*);
    };
    const Slots* vptr;
    Unk_919Listener *next, *prev;
};
static Unk_919Listener g_1698260;
static __m128 g_1698250, g_1698280;
static bool g_1698290;
static Unk_JobNameRecord g_1698298;

// @func 0x008e2930
void sub_08e2930(Unk_919Listener* node)
{
    node->next = node;
    node->next = g_1698260.next;
    node->prev = &g_1698260;
    node->next->prev = node;
    node->prev->next = node;
}

// @func 0x008e2960
void sub_08e2960(Unk_919Listener* node)
{
    node->next->prev = node->prev;
    node->prev->next = node->next;
    node->next = node->prev = nullptr;
}

// @func 0x008e2980
void sub_08e2980(Unk_Havok*)
{
    for (auto* p = g_1698260.next; p != &g_1698260; p = p->next)
        p->vptr->vf_00(p);
}

// @func 0x008e29c0
void sub_08e29c0(Unk_Havok*)
{
    for (auto* p = g_1698260.next; p != &g_1698260; p = p->next)
        p->vptr->vf_08(p);
}

// @func 0x008e2a00
void sub_08e2a00(Unk_Havok*)
{
    for (auto* p = g_1698260.next; p != &g_1698260; p = p->next)
        p->vptr->vf_10(p);
}

// @func 0x008e2a40
bool sub_08e2a40(Unk_Havok*)
{
    uint32_t n = 0;
    for (auto* p = g_1698260.next; p != &g_1698260; p = p->next)
        n += p->vptr->vf_18(p);
    return n != 0;
}

// @func 0x008e2a90
uint32_t sub_08e2a90(Unk_Havok*, char* buffer, uint32_t size, uint8_t flag)
{
    uintptr_t cur = uintptr_t(buffer), end = cur + size;
    for (auto* p = g_1698260.next; p != &g_1698260; p = p->next)
        cur += p->vptr->vf_20(p, (char*)cur, cur < end ? uint32_t(end - cur) : 0, flag);
    return uint32_t(cur - uintptr_t(buffer));
}

// @func 0x008e2b20
void sub_08e2b20(Unk_Havok*)
{
    for (auto* p = g_1698260.next; p != &g_1698260; p = p->next)
        p->vptr->vf_28(p);
}

// @func 0x008e2b60
void sub_08e2b60(Unk_Havok*, void* arg)
{
    for (auto* p = g_1698260.next; p != &g_1698260; p = p->next)
        p->vptr->vf_30(p, arg);
}

// @func 0x008e2ba0
void sub_08e2ba0(void* settings)
{
    const uint32_t defaults[8] = {1850, 600, 600, 1024, 256, 256, 16, 8192};
    Set919<uint8_t>(settings, 4, 0);
    Set919<uint32_t>(settings, 0, 0);
    __builtin_memcpy((uint8_t*)settings + 8, defaults, sizeof(defaults));
    Set919<uint8_t>(settings, 0x28, 0);
    Set919<uint32_t>(settings, 0x2c, 8);
    Set919<float>(settings, 0x30, .6f);
    Set919<float>(settings, 0x34, 1);
    Set919<uint8_t>(settings, 0x38, 0);
    Set919<uint8_t>(settings, 0x39, 0);
    Set919<uint32_t>(settings, 0x3c, 0);
}

static inline Unk_ContactCallbackQueue* ContactQueue(Unk_Havok* h)
{
    return (Unk_ContactCallbackQueue*)((uint8_t*)h + 0x520);
}

// @func 0x008e2be0
void sub_08e2be0(Unk_Havok* h)
{
    sub_08e2ba0(h);
    sub_0914bd0((uint8_t*)h + 0x40);
    h->m_ws.m_hBody.m_pBody = nullptr;
    h->m_ws.m_hBody.m_id = 0;
    h->m_ws.m_hPrevBody.m_pBody = nullptr;
    h->m_ws.m_hPrevBody.m_id = 0;
    h->m_worldCounter = nullptr;
    h->m_finalShutdown = false;
    h->field_4d1 = 0;
    h->field_4f8 = nullptr;
    Set919<uint8_t>(h, 0x508, 0);
    h->field_4d8 = nullptr;
    h->m_pWorld = nullptr;
    h->field_4e8 = nullptr;
    Set919(h, 0x510, _mm_setzero_ps());
    sub_08e8150(ContactQueue(h));
    Set919(h, 0x560, _mm_setzero_ps());
    h->field_570 = _mm_setzero_ps();
    Set919<uint32_t>(h, 0x580, 1);
    Set919(h, 0x588, _mm_setzero_ps());
    Set919<uint8_t>(h, 0x598, 0);
    h->field_59c = 30;
    h->field_5a0 = 1.0f / 30;
    Set919<float>(h, 0x5a4, .001f);
    Set919<float>(h, 0x5a8, __FLT_EPSILON__);
    Set919<float>(h, 0x5ac, __FLT_EPSILON__);
    Set919<float>(h, 0x5b0, .001f);
    h->field_5c0 = _mm_setr_ps(0, -9.8f, 0, -9.8f);
    h->field_5d0 = 20;
    __builtin_memset((uint8_t*)h + 0x5e2, 0, 3);
    Set919<uint32_t>(h, 0x5e8, 0);
    Set919<uint8_t>(h, 0x5dc, 0);
    Set919<uint64_t>(h, 0x5d4, 0);
    Set919<uint16_t>(h, 0x5ec, 0x101);
    __builtin_memset((uint8_t*)h + 0x5ee, 0, 3);
    Set919<uint8_t>(h, 0x5f1, 1);
    Set919<uint32_t>(h, 0x5f2, 0);
    Set919<float>(h, 0x5f8, .8f);
    Set919<float>(h, 0x5fc, 10);
    __builtin_memset((uint8_t*)h + 0x600, 0, 5);
    Set919<float>(h, 0x608, 80);
    Set919<uint16_t>(h, 0x60c, 0x101);
    __builtin_memset((uint8_t*)h + 0x60e, 0, 5);
    Set919(h, 0x614, _mm_setr_epi32(3, 2, 0, 5));
    Set919<uint8_t>(h, 0x624, 0);
    h->field_628 = 64;
    Set919<float>(h, 0x62c, 1.5f);
    for (int i = 0; i < 2; ++i) {
        auto* record = i ? h->field_660 : h->field_630;
        record[0] = 0;
        record[2] = record[3] = ~0u;
        record[4] = record[5] = record[6] = 0;
        record[8] = record[9] = 0;
        Set919<float>(record, 0x28, .25f);
    }
    h->field_690 = h->field_691 = h->field_692 = 0;
    h->m_numBackgrounds = h->m_numFgWater = 0;
    h->field_aac = 500;
    Set919<float>(h, 0xab0, 1);
    Set919<uint16_t>(h, 0xab4, 0x100);
    Set919<uint8_t>(h, 0xab6, 1);
    __builtin_memset((uint8_t*)h + 0xab7, 0, 5);
    Set919(h, 0xac0, _mm_setzero_ps());
    h->field_ad0 = 0;
    g_1698260.next = g_1698260.prev = &g_1698260;
}

// @func 0x008e2ef0
void sub_08e2ef0(void* object)
{
    for (int i = 4; i >= 0; --i)
        sub_0e24d90((uint8_t*)object + 0xe8 + i * 0x80);
}

struct Unk_919Border {
    const uint8_t* vptr;
    uint8_t pad_08[8];
    const uint8_t* interfaces[3];
    uint8_t pad_28[0x50];
};

// @func 0x008e2f40
void sub_08e2f40(Unk_919Border* b)
{
    sub_0f7bb50(b, g_16982c0.m_pWorld, 2, 0);
    b->vptr = vt_014e76b0 + 0x10;
    b->interfaces[0] = vt_014e76b0 + 0x70;
    b->interfaces[1] = vt_014e76b0 + 0xa0;
    b->interfaces[2] = vt_014e76b0 + 0xd0;
}

// @func 0x008e2fa0
void sub_08e2fa0(Unk_919Border* self, Unk_HkRigidBody* entity)
{
    if (!entity || !Read919<uint64_t>(entity, 0x10))
        return;
    if (RigidBody* body = sub_0904fa0(entity))
        return sub_090acd0(body);
    if (auto* jointed = sub_08da690(entity))
        sub_08d86a0(jointed);
    sub_0f7c440(self, entity);
}

struct Unk_919Pending {
    struct Entry { Unk_HkRigidBody* object; uint32_t due, kind; };
    struct Slots { void (*destroy)(Unk_919Pending*, Unk_HkRigidBody*, uint32_t); };
    const Slots* vptr;
    Entry entries[8192];
    uint64_t occupied[128];
};
static_assert(offsetof(Unk_919Pending, occupied) == 0x20008, "deferred disposal mask");
static Unk_919Pending g_1698da0;

static inline uint32_t Frame919() { return Read919<uint32_t>(g_1524a70.field_18, 0x30); }

// @func 0x008e3000
void sub_08e3000(Unk_HkRigidBody* object, uint8_t kind)
{
    // Lowest clear bit over the whole mask, -1 when every slot is taken.
    uint64_t found = ~0ull;
    for (uint64_t i = 0; i < 128; ++i) {
        uint64_t bits = g_1698da0.occupied[i];
        uint64_t available = ~bits & (bits + 1);
        if (available) {
            found = (i << 6 | 63) - _lzcnt_u64(available);
            break;
        }
    }
    uint32_t index = (uint32_t)found;
    if (index >= 8192)
        return;
    g_1698da0.occupied[index / 64] |= uint64_t(1) << (index & 63);
    auto& e = g_1698da0.entries[index];
    e.object = object;
    e.kind = kind;
    e.due = Frame919() + 2;
}

static inline void RemoveRef(const void* p)
{
    ((Unk_HkReferencedObject*)p)->sub_0e26d90();
}

// @func 0x008e30a0
void sub_08e30a0(Unk_HkRigidBody* object, uint32_t kind, Unk_HkShape* shape)
{
    if (kind == 1 && object->m_collidable.m_shape == shape) {
        RemoveRef(object->m_collidable.m_shape);   // the loaded field is passed [V]
        object->m_collidable.m_shape = nullptr;
    }
}

static inline uint32_t NextPending(const Unk_919Pending* q, uint32_t first)
{
    for (uint32_t i = first >> 6; i < 128; ++i) {
        uint64_t mask = q->occupied[i] & (~uint64_t(0) << (first & 63));
        if (mask)
            return i * 64 + __builtin_ctzll(mask);
        first = 0;
    }
    return ~0u;
}

// @func 0x008e30d0
void sub_08e30d0(Unk_HkShape* shape)
{
    uint32_t index = NextPending(&g_1698da0, 0);
    while (index < 8192) {
        auto& e = g_1698da0.entries[index];
        index = NextPending(&g_1698da0, index + 1);
        sub_08e30a0(e.object, e.kind, shape);
    }
}

void HavokInit();
static void HavokInitMainThread(uint64_t);
void sub_08e3ec0(Unk_919Pending*, bool);

// @func 0x008e3200
void sub_08e3200() { g_1698290 = true; }

// @func 0x008e3210
void sub_08e3210()
{
    if (g_1698290) {
        HavokInit();
        g_1698290 = false;
    }
}


struct alignas(16) Unk_919WorldInfo {
    const uint8_t* vptr;
    uint8_t pad_08[8];
    __m128 gravity;
    uint32_t field_20, field_24;
    uint8_t pad_28, field_29, pad_2a[6];
    __m128 boundsMin, boundsMax;
    uint8_t pad_50[8];
    void *field_58, *field_60;
    uint8_t pad_68[0x10];
    void* field_78;
    uint8_t pad_80[8];
    float field_88, field_8c;
    int32_t iterations;
    uint8_t pad_94[0xed - 0x94], field_ed, pad_ee[2];
    uint32_t field_f0;
};
static_assert(offsetof(Unk_919WorldInfo, field_f0) == 0xf0, "world setup");

static inline void ReleaseField(void*& p)
{
    if (p) RemoveRef(p);
    p = nullptr;
}

static inline void ReleaseWorldInfo(Unk_919WorldInfo* info)
{
    info->vptr = vt_014e7800 + 0x10;
    ReleaseField(info->field_78);
    ReleaseField(info->field_60);
    ReleaseField(info->field_58);
}

static inline void RegisterAgents(void* dispatcher)
{
    sub_0f39750(dispatcher);
    sub_0f35d60(dispatcher, 0);
    sub_0f15f60(dispatcher);
    sub_0f21490(dispatcher);
    sub_0f35d60(dispatcher, 1);
    sub_0f35d60(dispatcher, 0);
    sub_0f1a6b0(dispatcher);
    sub_0f35d60(dispatcher, 1);
    sub_0f196c0(dispatcher);
    sub_0f233a0(dispatcher);
    sub_0f35d60(dispatcher, 0);
    sub_0f21e50(dispatcher);
    sub_0f35d60(dispatcher, 1);
    sub_0f1fb70(dispatcher);
    sub_0f1eb60(dispatcher);
    sub_0f1cf40(dispatcher);
    sub_0f29bd0(dispatcher, 0x17, 0x17);
    sub_0f29c90(dispatcher);
    sub_0f1e5f0(dispatcher);
    sub_0f1c900(dispatcher);
}

static inline void RefreshMeshes(bool login)
{
    for (int32_t i = 0; i < g_171fad0; ++i) {
        const auto& entry = g_17164d0[i];
        if (!entry.m_pCollision) continue;
        auto* collection = (Unk_HavokProtoCollection*)entry.m_pCollision;
        if (login) {
            uint32_t id = 0;
            if (Read919<uint32_t>(collection, 0x20) >= 0x1007)
                id = Read919<uint32_t>(collection, 0x60);
            else if (entry.m_pMesh)
                id = Read919<uint32_t>(entry.m_pMesh, 0x28);
            sub_08f7820(collection, id, entry.m_pPackageName);
        } else {
            // The caller also loads the package name into RSI. The callee ignores it.
            sub_08f8030(collection);
        }
    }
    for (uint32_t i = 0; i < g_1721400; ++i) {
        const auto& skel = g_171fc00[i];
        if (void* ragdoll = Read919<void*>(skel.m_pSkel, 0x48)) {
            if (login) HavokLoginRagdoll(ragdoll, skel.m_pName);
            else sub_08f99c0(ragdoll, skel.m_pName);
        }
    }
}

struct Unk_919ListenerObject {
    const uint8_t* vptr;
    Unk_919ListenerObject() : vptr(vt_014e8338 + 0x10) {}
};

// @func 0x008e3240
void HavokInit()
{
    auto& h = g_16982c0;
    if (h.m_finalShutdown || h.m_pWorld)
        return;

    h.m_worldCounter = sub_0c6a5e0("", 0, "", 0);
    __atomic_exchange_n(&h.field_4b0, -1, __ATOMIC_SEQ_CST);
    __atomic_exchange_n(&h.field_4c0, 0, __ATOMIC_SEQ_CST);
    sub_0917680(0);
    Set919<uint8_t>(&h, 0x84, 0);
    const __m128 gravity = _mm_setr_ps(0, -9.8f, 0, -9.8f);
    sub_0bcbb60(&h.field_5c0, &gravity);
    sub_08e1c60();
    sub_0915330();
    typedef void (*SetEnabled)(void*, uint32_t, bool);
    Read919<const SetEnabled*>(g_1c06a18, 0)[5](g_1c06a18, 0x68c4e1dc, false);

    h.field_b8 = "hkpWorld";
    Unk_919WorldInfo info;
    sub_0f7b020(&info);
    info.iterations = Read919<int32_t>(&h, 0x2c);
    info.field_88 = Read919<float>(&h, 0x30);
    info.field_8c = Read919<float>(&h, 0x34);
    info.gravity = h.field_5c0;
    info.field_29 = info.field_ed = 3;
    info.boundsMin = _mm_mul_ps(g_1698280, _mm_set1_ps(-.5f));
    info.boundsMax = _mm_mul_ps(g_1698280, _mm_set1_ps(.5f));
    info.field_20 = Read919<uint32_t>(&h, 0x24);
    info.field_f0 = h.field_628;
    info.field_24 = 0x7f7fffee;
    auto* world = (Unk_HkWorld*)Unk_HkReferencedObject::operator new(0x440);
    sub_0f779e0(world, &info, 0x132dbdc);
    h.m_pWorld = world;
    ReleaseWorldInfo(&info);
    RECON_ASSERT(h.m_pWorld, "g_havok.m_pWorld", HAVOK_BASE_FILE, "HavokInit", 0x2c4);
    sub_0948a80();
    h.field_4e8 = Read919<void*>(h.m_pWorld, 0x38);

    h.field_b8 = "HavokBroadPhaseBorder";
    auto* border = (Unk_919Border*)Unk_HkReferencedObject::operator new(0x78);
    sub_08e2f40(border);
    h.field_4f0 = border;
    sub_0f79760(h.m_pWorld, border);
    RemoveRef(h.field_4f0);
    static Unk_919ListenerObject g_16982b0;
    sub_0f76eb0(h.m_pWorld, &g_16982b0);

    sub_08e8180(ContactQueue(&h), Read919<uint8_t*>(&h, 0x3c8),
                Read919<uint32_t>(&h, 0x14) << 10);
    sub_0912c90();
    h.field_b8 = "RegisterAllAgents";
    RegisterAgents(Read919<void*>(h.m_pWorld, 0xc8));
    havokInitCollisionFilters();
    sub_0948a90();

    Unk_JobDesc desc = {};
    desc.field_00 = HavokInitMainThread;
    Unk_JobHandle* job;
    sub_0c6ad30(&desc, 1, &job, "", 0, "", 3, 1);
    sub_0c6b090(job, 0, 0);
    sub_0948a80();
    ICollCastJob::sub_0928300();
    sub_093b910();

    const uint32_t kb = Read919<uint32_t>(&h, 0x400);
    if (kb) {
        uint8_t* broadPhase = Read919<uint8_t*>(h.m_pWorld, 0x88);
        h.field_b8 = "broad phase nodes";
        const uint32_t required = (kb << 10) / 24;
        const uint32_t capacity = Read919<uint32_t>(broadPhase, 0xbc) & 0x3fffffff;
        if (capacity < required)
            sub_0e1bfd0(&g_1c06680, broadPhase + 0xb0,
                        capacity * 2 > required ? capacity * 2 : required, 24);
    }
    sub_0926f50();
    sub_0948a90();
    sub_096b7a0();
    g_15f7683[1] = g_15f7683[0] = 0;
    const uint8_t off = 0;
    sub_0bcb980(g_15f7683, &off);
    sub_0bcb980(g_15f7683 + 1, &off);
    auto* setting = (float*)(g_16e18f0 + 0x6c);
    sub_0bcbaa0(setting, setting);
    h.field_b8 = "Init Done";
    sub_08e2980(&h);
    sub_0915d20();
    h.field_b8 = nullptr;
    for (uint32_t i = 0; i < h.m_numBackgrounds; ++i) {
        auto* background = h.m_backgrounds[i];
        HavokLoginLevelInternal(background->m_pLevel, background);
    }
    RefreshMeshes(true);
    sub_0917690();
}

struct Unk_919QueueInfo {
    struct Array { void* data; int32_t count, capacity; };
    uint8_t pad_00[12];
    uint32_t workers;
    Array groups;
    uint32_t field_20;
};

static inline void DropQueueArray(Unk_919QueueInfo::Array& a, uint32_t stride)
{
    a.count = 0;
    if (a.capacity >= 0)
        g_1c06680.m_vptr->vf_28(&g_1c06680, a.data, uint32_t(a.capacity) * stride);
    a.data = nullptr;
    a.capacity = int32_t(0x80000000u);
}

// @func 0x008e38f0
static void HavokInitMainThread(uint64_t)
{
    sub_0948a80();
    auto& h = g_16982c0;
    h.field_b8 = "hkJobQueue";
    Unk_919QueueInfo info;
    sub_0e32920(&info);
    info.field_20 = 20;
    const auto workers = Read919<uint64_t>(sub_0c6b4a0(), 0x30);
    info.workers = workers <= 6 ? uint32_t(workers) : 6;
    auto* queue = (Unk_940Queue*)Unk_HkReferencedObject::operator new(0x420);
    sub_0e329d0(queue, &info);
    Set919(queue, 0, vt_014e82f8 + 0x10);
    h.field_4d8 = queue;
    sub_0f7b830(queue);
    sub_0e33080(h.field_4d8, Read919<uint32_t>(&h, 0x18), 3);
    sub_0948a90();
    auto* arrays = (Unk_919QueueInfo::Array*)info.groups.data;
    for (int32_t n = info.groups.count; n > 0; --n)
        DropQueueArray(arrays[n-1], 4);
    DropQueueArray(info.groups, 16);
}

// @func 0x008e3a60
void sub_08e3a60(Unk_919WorldInfo* info)
{
    ReleaseWorldInfo(info);
}

// @func 0x008e3ac0
void HavokClose(bool finalShutdown)
{
    auto& h = g_16982c0;
    RECON_ASSERT(!h.m_finalShutdown, "!g_havok.m_finalShutdown", HAVOK_BASE_FILE, "HavokClose", 0x356);
    h.m_finalShutdown = finalShutdown;
    if (!h.m_pWorld) {
        if (finalShutdown)
            Set919<uint8_t>(&h, 0x84, 0);
        return;
    }
    Set919<uint8_t>(&h, 0x84, 0);
    h.field_ac8 += 2;
    h.field_acc += 2;
    sub_08e3df0();
    ICollCastJob::sub_0928340();
    sub_0f721c0(h.m_pWorld);
    RefreshMeshes(false);
    for (uint32_t i = 0; i < h.m_numBackgrounds; ++i) {
        auto* background = h.m_backgrounds[i];
        sub_08f7600(background->m_pLevel, background);
    }
    sub_08eb010();
    sub_0926f60();
    h.field_b8 = "TestRays";
    sub_0935740();
    sub_08e3ec0(&g_1698da0, true);
    RECON_ASSERT(!h.m_numFgWater, "g_havok.m_numFgWater == 0", HAVOK_BASE_FILE, "HavokClose", 0x398);
    h.field_b8 = "hkJobQueue";
    delete h.field_4d8;
    h.field_4d8 = nullptr;
    sub_0912f20();
    h.field_b8 = "hkpWorld";
    RemoveRef(h.m_pWorld);
    h.m_pWorld = nullptr;
    h.field_4e8 = nullptr;
    if (h.field_500) {
        RemoveRef(h.field_500);
        h.field_500 = nullptr;
    }
    h.field_b8 = nullptr;
    sub_08e29c0(&h);
    HavokAllocClose(finalShutdown);
    sub_0914d30((uint8_t*)&h + 0x40);
    sub_08e40f0();
    sub_0c6a740(h.m_worldCounter);
    h.m_worldCounter = nullptr;
}


static constexpr uint64_t kWriter = uint64_t(1) << 63;

static inline void ChangeCount(Unk_JobHandle* job, int64_t delta)
{
    sub_0c6a820(job, __atomic_add_fetch(&job->field_20, delta, __ATOMIC_SEQ_CST));
}

// @func 0x008e3df0
void sub_08e3df0()
{
    auto& h = g_16982c0;
    if (!h.m_pWorld) return;
    if (__atomic_load_n(&h.field_4b0, __ATOMIC_SEQ_CST) == GetActiveJobId()) {
        ChangeCount(h.m_worldCounter, 1);
        return;
    }
    uint64_t expected;
    do {
        sub_0c6b160(h.m_worldCounter, 0, 0);
        expected = 0;
    } while (!__atomic_compare_exchange_n(&h.field_4c0, &expected, kWriter, false,
                                          __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST));
    ChangeCount(h.m_worldCounter, 1);
    __atomic_exchange_n(&h.field_4b0, GetActiveJobId(), __ATOMIC_SEQ_CST);
    if (h.m_pWorld) {
        sub_0948a80();
        sub_090ef30();
        sub_090ef90();
    }
}

// @func 0x008e3ec0
void sub_08e3ec0(Unk_919Pending* q, bool all)
{
    uint32_t next = NextPending(q, 0);
    if (next >= 8192) return;
    const uint32_t frame = all ? 0 : Frame919();
    while (next < 8192) {
        const uint32_t index = next;
        next = NextPending(q, index + 1);
        auto& e = q->entries[index];
        if (all || frame >= e.due) {
            q->vptr->destroy(q, e.object, e.kind);
            q->occupied[index >> 6] &= ~(uint64_t(1) << (index & 63));
            e.object = nullptr;
        }
    }
}

// @func 0x008e40f0
void sub_08e40f0()
{
    auto& h = g_16982c0;
    if (!h.m_pWorld) return;
    auto* job = h.m_worldCounter;
    const uint64_t before = __atomic_fetch_sub(&job->field_20, 1, __ATOMIC_SEQ_CST);
    sub_0c6a820(job, before - 1);
    if (before == 1) {
        sub_0948a90();
        __atomic_exchange_n(&h.field_4b0, -1, __ATOMIC_SEQ_CST);
        __atomic_exchange_n(&h.field_4c0, 0, __ATOMIC_SEQ_CST);
    }
}

// @func 0x008e4160
void sub_08e4160(const Unk_Vec4& ref)
{
    g_16982c0.field_570 = ref.m;
}

// @func 0x008e4180
void sub_08e4180()
{
    sub_08e3ec0(&g_1698da0, false);
}

// @func 0x008e4190
int32_t* sub_08e4190(int32_t* out)
{
    *out = g_1524a70.field_18->field_90.m_frame;
    return out;
}

// @func 0x008e41b0
float sub_08e41b0() { return g_16982c0.field_5a0; }

// @func 0x008e41c0
float sub_08e41c0() { return g_16982c0.field_59c; }

// @func 0x008e41d0
// Writes through the caller's buffer without returning it in rax: an out parameter, not an sret.
void sub_08e41d0(Unk_Vec4* out) { *out = g_16982c0.field_5c0; }

// @func 0x008e41f0
uint32_t sub_08e41f0() { return g_16982c0.field_ac8; }

// @func 0x008e4200
uint32_t sub_08e4200() { return g_16982c0.field_acc; }

// @func 0x008e4210
bool sub_08e4210()
{
    // Q14: Read the frame step before testing for a world.
    const float frameStep = Read919<float>(g_1524a70.field_18, 0x60);
    return (g_16982c0.m_pWorld != nullptr) & (frameStep != 0.0f);
}

// @func 0x008e4250
bool sub_08e4250() { return g_16982c0.m_pWorld != nullptr; }

// @func 0x008e4270
uint32_t sub_08e4270() { return sub_0a6d100(); }

// @func 0x008e4280
void sub_08e4280(uint32_t group)
{
    if (group)
        sub_0a6d1a0(group);
}

// @func 0x008e4290
void sub_08e4290(const Unk_Vec4& gravity)
{
    // UNRESOLVED: the type of the second word; the duration sits in an 8-byte slot [V 0x8e42bb].
    struct { uint32_t value; uint32_t unk; } duration;
    duration.value = 30;
    sub_0bca900(0x3f336bec, &g_16982c0.field_5c0, &gravity.m, 100, &duration.value, 1.0f);
    g_16982c0.field_5c0 = gravity.m;
}

// @func 0x008e42f0
void sub_08e42f0(int32_t iterations)
{
    const float reciprocal = 1.0f / float(iterations);
    Set919(&g_16982c0, 0x2c, iterations);
    Unk_HkWorld* world = g_16982c0.m_pWorld;
    Set919(world, 0x3dc, iterations);
    Set919(world, 0x3e8, reciprocal);
}

// Q14: returns the old value, which the caller compares again [V 0x8e438d..0x8e4391].
static inline uint64_t ExchangeIfEqual(uint64_t* p, uint64_t expected, uint64_t value)
{
    __atomic_compare_exchange_n(p, &expected, value, false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
    return expected;
}

// @func 0x008e4320
void sub_08e4320()
{
    auto& h = g_16982c0;
    if (!h.m_pWorld || __atomic_load_n(&h.field_4b0, __ATOMIC_SEQ_CST) == GetActiveJobId())
        return;
    uint64_t readers;
    do {
        sub_0c6b160(h.m_worldCounter, 0, 1);
        readers = __atomic_load_n(&h.field_4c0, __ATOMIC_SEQ_CST) & ~kWriter;
    } while (ExchangeIfEqual(&h.field_4c0, readers, readers + 1) != readers);
    ChangeCount(h.m_worldCounter, -1);
    sub_0948aa0();
}

// @func 0x008e43c0
void sub_08e43c0()
{
    auto& h = g_16982c0;
    if (!h.m_pWorld || __atomic_load_n(&h.field_4b0, __ATOMIC_SEQ_CST) == GetActiveJobId())
        return;
    ChangeCount(h.m_worldCounter, 1);
    sub_0948ab0();
    __atomic_fetch_sub(&h.field_4c0, 1, __ATOMIC_SEQ_CST);
}

// @func 0x008e4420
bool sub_08e4420()
{
    return __atomic_load_n(&g_16982c0.field_4b0, __ATOMIC_SEQ_CST) == GetActiveJobId();
}

// @func 0x008e4450
const char* sub_08e4450(const void* body)
{
    return body ? (const char*)(Read919<uintptr_t>(body, 0xb0) & ~uintptr_t(1)) : "???";
}

// @func 0x008e4470
void sub_08e4470() {}

// @func 0x008e4480
uint32_t sub_08e4480(char* buffer, uint32_t size, uint8_t flag)
{
    uintptr_t begin = uintptr_t(buffer), end = begin + size;
    const uint32_t used = sub_08e2a90(&g_16982c0, buffer, size, flag);
    uintptr_t cur = begin + used;
    cur += snprintf((char*)cur, used < size ? size - used : 0,
                    "TOTAL RIGID BODIES:        %3u bodies\n", sub_0934ab0());
    const uint64_t sphere = Read919<uint64_t>(g_1520930, 0x28);
    cur += snprintf((char*)cur, cur < end ? uint32_t(end - cur) : 0,
                    "\nSphere Phantoms:    %2u (max %2u/%2u)\n", uint32_t(sphere), uint32_t(sphere >> 32), 0u);
    const uint64_t capsule = Read919<uint64_t>(g_1520930, 0x30);
    cur += snprintf((char*)cur, cur < end ? uint32_t(end - cur) : 0,
                    "Capsule Phantoms:   %2u (max %2u/%2u)\n\n", uint32_t(capsule), uint32_t(capsule >> 32), 0u);
    return uint32_t(cur - begin);
}

// @func 0x008e45b0
float sub_08e45b0(const Unk_HkRigidBody* body)
{
    const __m128 d = _mm_sub_ps(g_16982c0.field_570, body->field_1a0);
    const float distance = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3P(d, d)) /* Q14: swapped-pair add order */);
    if (g_15208c4 >= distance)
        return 1.0f;
    return 1.0f - (distance - g_15208c4) / g_15208c8;
}

// @func 0x008e4660
bool sub_08e4660(Unk_HkRigidBody* body)
{
    return g_15208cc > sub_08e45b0(body);
}

// Complete and deleting destructors for the game-side border. The base is
// the library routine at 0xf7c0b0. Secondary interface thunks adjust this.
// @func 0x008e4720
void sub_08e4720(Unk_919Border* b) { sub_0f7c0b0(b); }

// @func 0x008e4730
void sub_08e4730(Unk_919Border* b)
{
    sub_0f7c0b0(b);
    Unk_HkReferencedObject::operator delete(b);
}

// @func 0x008e4770
void sub_08e4770(void* p) { sub_08e4720((Unk_919Border*)((uint8_t*)p - 0x10)); }

// @func 0x008e4780
void sub_08e4780(void* p) { sub_08e4730((Unk_919Border*)((uint8_t*)p - 0x10)); }

// @func 0x008e47d0
void sub_08e47d0() {}

// @func 0x008e47e0
void sub_08e47e0(void* p) { sub_08e4720((Unk_919Border*)((uint8_t*)p - 0x18)); }

// @func 0x008e47f0
void sub_08e47f0(void* p) { sub_08e4730((Unk_919Border*)((uint8_t*)p - 0x18)); }

// @func 0x008e4840
void sub_08e4840(void* p) { sub_08e4720((Unk_919Border*)((uint8_t*)p - 0x20)); }

// @func 0x008e4850
void sub_08e4850(void* p) { sub_08e4730((Unk_919Border*)((uint8_t*)p - 0x20)); }

// @func 0x008e48a0
void sub_08e48a0() {}

// @func 0x008e48b0
uint32_t sub_08e48b0() { return 0; }

// @func 0x008e48c0
void Destroy(Unk_919Pending*, Unk_HkRigidBody* victim, uint32_t kind)
{
    RECON_ASSERT(victim, "pVictim", HAVOK_BASE_FILE, "Destroy", 0x165);
    if (kind == 1) {
        if (void* extra = Read919<void*>(victim, 0xe8))
            RemoveRef(extra);
    }
    RemoveRef(victim);
}

// @func 0x008e4930
void sub_08e4930(Unk_919WorldInfo* info)
{
    ReleaseWorldInfo(info);
    Unk_HkReferencedObject::operator delete(info);
}

// @func 0x008e49c0
void sub_08e49c0()
{
    g_1698250 = _mm_setr_ps(0, 0, 0, 1);
    g_1698260.next = g_1698260.prev = nullptr;
    g_1698260.vptr = (const Unk_919Listener::Slots*)(vt_014e77a0 + 0x10);
    sub_08e2be0(&g_16982c0);
    __cxa_atexit(sub_08e2ef0, &g_16982c0, g_1520448);
    g_1698280 = _mm_setr_ps(7000, 2500, 7000, 0);
    __builtin_memset(g_1698da0.occupied, 0, sizeof(g_1698da0.occupied));
    g_1698da0.vptr = (const Unk_919Pending::Slots*)(vt_014e77e8 + 0x10);
    sub_0002570(&g_1698298, "HavokInitMainThread", HavokInitMainThread);
}
