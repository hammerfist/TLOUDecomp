// shared/src/gamelib/ndphys/destruction.cpp (TU 936).
// Breakable shape hierarchy, replacement events and game-side destruction hooks.
// Event and property roles inferred from the access patterns.
#include "unk/ndphys.h"
#include "unk/level.h"
#include "unk/corelib-memory.h"
#include "unk/assert.h"
#include "unk/process.h"
#include "unk/text.h"
#include "unk/bound-frame.h"
#include "unk/gamelib-script.h"
#include "unk/state-script.h"
#include "unk/game-object.h"
#include "unk/sfx-process.h"
#include "unk/ndlib-util.h"

#define DESTRUCTION_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/ndphys/destruction.cpp"

template<class T> static inline T Read936(const void* p, size_t offset)
{
    T result;
    __builtin_memcpy(&result, (const uint8_t*)p + offset, sizeof(T));
    return result;
}

template<class T> static inline void Write936(void* p, size_t offset, T value)
{
    __builtin_memcpy((uint8_t*)p + offset, &value, sizeof(T));
}

static inline const void* ShapeProperties(const Unk_HkBreakableShape* shape)
{
    return sub_0e3afc0((const uint8_t*)shape + 0x78, 0xf0001013);
}

// @func 0x00910410
void sub_0910410(const Unk_HkBreakableShape* shape, int32_t* count, int32_t* extra)
{
    if (shape->m_numChildren) {
        for (int32_t i = 0; i < shape->m_numChildren; ++i)
            sub_0910410(shape->m_children[i].m_pShape, count, extra);
    } else if (shape->field_23 == 1) {
        ++*extra;
    } else {
        if (ShapeProperties(shape)) {
            const uint8_t* p = (const uint8_t*)ShapeProperties(shape);
            if ((uint32_t)sub_0e3aa90(p ? p + 16 : nullptr, 0xf0240008, 0))
                return;
        }
        ++*count;
    }
}

// @func 0x009104d0
void sub_09104d0(const Unk_HkBreakableShape* shape, int32_t* count)
{
    if (!shape->m_numChildren) {
        ++*count;
        return;
    }
    for (int32_t i = 0; i < shape->m_numChildren; ++i)
        sub_09104d0(shape->m_children[i].m_pShape, count);
}

// @func 0x00910530
void sub_0910530(const Unk_HkBreakableShape* shape, int32_t* count)
{
    ++*count;
    for (int32_t i = 0; i < shape->m_numChildren; ++i)
        sub_09104d0(shape->m_children[i].m_pShape, count);
}

// @func 0x00910590
void sub_0910590(const Unk_HkBreakableShape* shape, int32_t* count)
{
    if (shape->m_numChildren) {
        for (int32_t i = 0; i < shape->m_numChildren; ++i)
            sub_0910590(shape->m_children[i].m_pShape, count);
    } else if (shape->field_23 != 1 && !(Read936<const uint8_t*>(shape, 0x88)[12] & 1)) {
        ++*count;
    }
}

// @func 0x00910610
int32_t CountMaxBreakableRigidBodies(const Unk_HavokProtoBreakable* proto)
{
    RECON_ASSERT(proto->m_pRoot, "pProto->m_pBreakableBody", DESTRUCTION_FILE, "CountMaxBreakableRigidBodies", 0x6a);
    auto shape = (const Unk_HkBreakableShape*)proto->m_pRoot->field_18;
    if (shape->field_20 & 4)
        return 1;
    int32_t count = 0, extra = 0;
    sub_0910410(shape, &count, &extra);
    return count ? count + extra : 1;
}

// @func 0x009106a0
int32_t CountBreakableShapes(const Unk_HavokProtoBreakable* proto)
{
    RECON_ASSERT(proto->m_pRoot, "pProto->m_pBreakableBody", DESTRUCTION_FILE, "CountBreakableShapes", 0x7b);
    int32_t count = 0;
    sub_0910530((const Unk_HkBreakableShape*)proto->m_pRoot->field_18, &count);
    return count;
}

static inline void RemoveIndex(uint32_t* indices, uint32_t* count, uint32_t index)
{
    for (uint32_t i = 0; i < *count; ++i) {
        if (indices[i] == index) {
            // Q14: read and decrement as two statements, for the store order.
            indices[i] = indices[*count - 1];
            --*count;
            break;
        }
    }
}

static inline void AddIndex(uint32_t* indices, uint32_t* count, uint32_t index)
{
    for (uint32_t i = 0; i < *count; ++i)
        if (indices[i] == index)
            return;
    indices[(*count)++] = index;
}

// @func 0x00910750
void sub_0910750(const Unk_HkBreakableShape* shape, uint32_t* a, uint32_t* na, uint32_t* b, uint32_t* nb)
{
    auto p = (const uint8_t*)ShapeProperties(shape);
    if (!p)
        return;
    uint64_t bits = sub_0e3aa90(p + 16, 0xf0240005, 0);
    if (!bits)
        return;
    uint16_t first = bits >> 16;
    uint16_t second = bits >> 32;
    if (first) {
        RemoveIndex(b, nb, first - 1);
        AddIndex(a, na, first - 1);
    }
    if (second) {
        RemoveIndex(a, na, second - 1);
        AddIndex(b, nb, second - 1);
    }
    if ((uint8_t)bits)
        for (int32_t i = 0; i < shape->m_numChildren; ++i)
            sub_0910750(shape->m_children[i].m_pShape, a, na, b, nb);
}

// @func 0x009108f0
void sub_09108f0(const Unk_HkBreakableShape* shape, uint32_t* a, uint32_t* na, uint32_t* b, uint32_t* nb)
{
    auto p = (const uint8_t*)ShapeProperties(shape);
    if (!p)
        return;
    uint64_t bits = sub_0e3aa90(p + 16, 0xf0240005, 0);
    if (!bits)
        return;
    uint16_t first = bits >> 16;
    uint16_t second = bits >> 32;
    if ((shape->field_20 & 7) != 2) {
        if (first) {
            RemoveIndex(b, nb, first - 1);
            AddIndex(a, na, first - 1);
        }
        if (second) {
            RemoveIndex(a, na, second - 1);
        }
    }
    if ((uint8_t)bits)
        for (int32_t i = 0; i < shape->m_numChildren; ++i)
            sub_09108f0(shape->m_children[i].m_pShape, a, na, b, nb);
}

struct Unk_Replacement936 {
    Unk_HkBreakableBody* body;
    uint64_t field_08;
};
template<class T> struct Unk_Array936 {
    T* data;
    int32_t count;
    int32_t capacity;
};
struct Unk_BreakEvent936 {
    void* world;
    Unk_HkBreakableBody* original;
    Unk_Array936<Unk_Replacement936>* replacements;
    void* field_18;
    uint64_t kind;
    const uint8_t* options;
};

// @func 0x00910a70
void sub_0910a70(void* state, const Unk_BreakEvent936* event)
{
    // Q14: both arrays and counts are read before the NULL test.
    auto b = Read936<uint32_t*>(state, 0xd0);
    uint32_t nb = Read936<uint32_t>(state, 0xc8);
    auto a = Read936<uint32_t*>(state, 0xe0);
    uint32_t na = Read936<uint32_t>(state, 0xd8);
    if (!b)
        return;
    sub_0910750(event->original->m_pShape, a, &na, b, &nb);
    for (int32_t i = 0; i < event->replacements->count; ++i)
        sub_09108f0(event->replacements->data[i].body->m_pShape, a, &na, b, &nb);
    // Q14: both counts are read before the first store [V 0x910b12].
    uint32_t newB = nb, newA = na;
    Write936(state, 0xc8, newB);
    Write936(state, 0xd8, newA);
    Write936(state, 0xe8, newB);
}

// @func 0x00914200
void sub_0914200(uint8_t* p)
{
    p[5] = 0;
    Write936(p, 1, 0);
}

static bool IsSelected936(const RigidBody* body)
{
    StringIdSelection* selection = sub_0a73e90();
    Process* proc = Unk_ProcessFromHandle(Read936<Unk_ProcessHandleRec*>(body, 0x88),
                                          Read936<uint32_t>(body, 0x90));
    if (!proc || !proc->m_pHandle || !proc->field_8c)
        return false;
    Process* live = proc->m_pHandle->m_pProcess;
    if (!live || live->field_8c != proc->field_8c || !live->field_80 ||
        !sub_0a73a90((const ProcessSnapshot*)live->field_80))
        return false;
    uint32_t bit = Read936<uint32_t>(sub_0a73930(), 0x14);
    auto snapshot = (const ProcessSnapshot*)live->field_80;
    return snapshot &&
           (Read936<uint64_t>(snapshot->m_pTypeRecord, 0x20 + (bit >> 6) * 8) & (1ull << (bit & 63))) &&
           selection->sub_0bead10(Read936<uint32_t>(snapshot, 0x20));
}

// @func 0x00914210
void sub_0914210(Unk_DMenuItem*, bool selected)
{
    int32_t cursor;
    sub_0903a60(&cursor, false);
    int32_t end = cursor;
    sub_0903a60(&cursor, true);
    for (; cursor != end; sub_0903ab0(&cursor)) {
        auto body = sub_0a6c270(sub_0903b10(&cursor));
        auto data = (Unk_RigidBodyData*)body;
        if (!body || (selected && !IsSelected936(body)) || !sub_0947730(data))
            continue;
        ((uint8_t*)body)[0x104] |= 3;
        sub_090bd60(body, true);
        Unk_Vec4 a = {}, b = {};
        sub_0947be0(data, &a, &b, false, false, 10001.0f);
    }
}

// @func 0x00914440
bool sub_0914440(Unk_DMenuItem* item, int32_t msg)
{
    if (msg != 4)
        return false;
    sub_0914210(item, true);
    return true;
}

// @func 0x00914460
bool sub_0914460(Unk_DMenuItem* item, int32_t msg)
{
    if (msg != 4)
        return false;
    sub_0914210(item, false);
    return true;
}

// @func 0x00914480
void sub_0914480(Unk_DMenu* menu)
{
    auto toggle = [menu](const char* label, int i) {
        auto item = (Unk_DMenuItem*)::operator new(0xa0);
        sub_0a29830(item, label, (bool*)&g_16ce948[i]);
        sub_0a2dcc0(menu, item);
    };
    auto separator = [menu]() {
        // Separators use only the 0x90-byte common item prefix.
        void* storage = ::operator new(0x90);
        auto item = (Unk_DMenuItem*)storage;
        sub_0a29510(item);
        sub_0a2dcc0(menu, item);
    };
    auto action = [menu](const char* label, Unk_DMenuCallback cb) {
        auto item = (Unk_DMenuItem*)::operator new(0xa0);
        sub_0a2c830(item, label, cb, 0, 0);
        sub_0a2dcc0(menu, item);
    };
    toggle("Disable Destruction", 0);
    separator();
    toggle("Debug draw", 1);
    toggle("  Draw shape names", 2);
    toggle("  Draw strength", 3);
    toggle("  Draw damage", 4);
    toggle("Print Broken Pieces to TTY", 5);
    separator();
    action("Disintegrate Selected Actors", sub_0914440);
    action("Disintegrate All Actors", sub_0914460);
}

// @func 0x00914650
void sub_0914650(void* p)
{
    if (p)
        tls_m018->m_pHeap->BlockFree(p, 8);
}

// Empty virtual slots. Parameter lists unresolved.
// @func 0x009146a0
void sub_09146a0() {}

// @func 0x009146b0
void sub_09146b0() {}

// @func 0x009146c0
void sub_09146c0() {}

// @func 0x009146d0
void sub_09146d0() {}

// @func 0x009146e0
void sub_09146e0() {}

// @func 0x009146f0
void sub_09146f0() {}

// @func 0x00914700
void sub_0914700() {}

// @func 0x00914710
void sub_0914710() {}

// @func 0x00914720
void sub_0914720() {}

// @func 0x00914730
void* sub_0914730(void* a, void*, void* c)
{
    sub_0e3b530(c, a);
    return a;
}

// @func 0x00914750
void sub_0914750(void* p)
{
    sub_0c81050(p);
}

// @func 0x00914760
void sub_0914760() {}

// @func 0x00914770
void sub_0914770(void* p)
{
    if (p)
        tls_m018->m_pHeap->BlockFree(p, 8);
}

// @func 0x009147c0
void sub_09147c0(void* p)
{
    sub_0e607e0(p);
    if (p)
        tls_m018->m_pHeap->BlockFree(p, 0x48);
}

// @func 0x00914810
void* sub_0914810(void* self, void* arg)
{
    if (auto existing = Read936<void*>(self, 0x38))
        return existing;
    void* obj = Unk_HkReferencedObject::operator new(0x30);
    sub_0e65d60(obj, arg, Read936<void*>(arg, 0x28));
    Write936(obj, 0, vt_014e7e28 + 0x10);
    Write936(obj, 16, vt_014e7e28 + 0x60);
    auto old = Read936<Unk_HkReferencedObject*>(self, 0x38);
    if (old && old != obj)
        old->sub_0e26d90();
    Write936(self, 0x38, obj);
    return obj;
}

// @func 0x009148a0
void sub_09148a0(void* p)
{
    sub_0e65e10(p);
}

// @func 0x009148b0
void sub_09148b0(void* p)
{
    sub_0e65e10(p);
    Unk_HkReferencedObject::operator delete(p);
}

static inline bool CanBreak936(void* arg, uint16_t flags)
{
    if (g_16ce948[0])
        return false;
    auto body = sub_0904fa0(Read936<Unk_HkRigidBody*>(arg, 0));
    return body && (Read936<uint16_t>(body, 0x104) & flags) == flags;
}

// @func 0x009148f0
int32_t sub_09148f0(void* p, void* arg)
{
    return CanBreak936(arg, 1) ? sub_0e66160(p, arg) : 1;
}

// @func 0x00914940
int32_t sub_0914940(void* p, void* arg, void* a, void* b)
{
    return CanBreak936(arg, 3) ? sub_0e65fc0(p, arg, a, b) : 1;
}

// @func 0x009149b0
int32_t sub_09149b0(void* p, void* arg, void* a)
{
    return CanBreak936(arg, 3) ? sub_0e65fe0(p, arg, a) : 1;
}

// @func 0x00914a20
void sub_0914a20(uint8_t* p)
{
    sub_09148a0(p - 16);
}

// @func 0x00914a30
void sub_0914a30(uint8_t* p)
{
    sub_09148b0(p - 16);
}

// @func 0x00914a80
int32_t sub_0914a80(uint8_t* p, void* arg, void* a, void* b)
{
    return sub_0914940(p - 16, arg, a, b);
}

// @func 0x00914af0
int32_t sub_0914af0(uint8_t* p, void* arg, void* a)
{
    return sub_09149b0(p - 16, arg, a);
}

// @func 0x00914b60
void sub_0914b60() {}

// @func 0x00914b70
void sub_0914b70(void* p)
{
    Unk_HkReferencedObject::operator delete(p);
}

// @func 0x00914bb0
uint32_t sub_0914bb0(void*, void*, const uint8_t* v)
{
    return 2u | !((1ull << v[0x4c]) & 0xe0);
}

static inline Unk_HkRigidBody* Entity936(const Unk_HkBreakableBody* body)
{
    return Read936<Unk_HkRigidBody*>(body, 0x30);
}

static inline void* DestructionWorld936()
{
    return Read936<void*>(&g_16982c0, 0x560);
}

template<class T> static inline T Slot936(void* p, size_t offset)
{
    return Read936<T>(Read936<void*>(p, 0), offset);
}

// @func 0x00912710
void sub_0912710(void*, const Unk_BreakEvent936* event)
{
    if (event->kind == 1) {
        for (int32_t i = 0; i < event->replacements->count; ++i) {
            struct { uint8_t type; Unk_HkRigidBody* entity; } op;
            op.type = 2;
            op.entity = Entity936(event->replacements->data[i].body);
            sub_0f73cf0(Read936<void*>(event->world, 0x10), &op);
        }
    }
    if (event->kind == 2) {
        for (int32_t i = 0; i < event->replacements->count; ++i)
            sub_0912880(event->replacements->data[i].body, false);
    }
    if (!event->kind && event->original) {
        auto original = Entity936(event->original);
        if (!original || Read936<uint8_t>(original, 0x15c) != 4)
            return;
        for (int32_t i = 0; i < event->replacements->count; ++i) {
            auto entity = Entity936(event->replacements->data[i].body);
            if (Read936<uint8_t>(entity, 0x15c) == 4) {
                auto p = Read936<void*>(g_16982c0.m_pWorld, 0xb8);
                sub_0e23720(Read936<void*>(entity, 0x30), Read936<float>(p, 0x60), Read936<float>(p, 0x6c));
            }
        }
    }
}

// Temporary arrays in these callbacks use the router's stack unless they grow.
template<class T> struct ScopedArray936 : Unk_Array936<T> {
    T* stack;
    int32_t reserved;
    int32_t bytes() const { return (reserved * sizeof(T) + 127) & ~127u; }
    explicit ScopedArray936(int32_t n) : stack(nullptr), reserved(n)
    {
        if (n) {
            auto r = tls_m018;
            auto current = Read936<uint8_t*>(r, 0x18);
            if (bytes() <= Read936<int32_t>(r, 0x10) && current + bytes() <= Read936<uint8_t*>(r, 0x20)) {
                stack = (T*)current;
                Write936(r, 0x18, current + bytes());
            } else {
                stack = (T*)sub_0e25270(r, bytes());
            }
        }
        this->data = stack;
        this->count = 0;
        this->capacity = n | 0x80000000u;
    }
    ~ScopedArray936()
    {
        if (stack == this->data)
            this->count = 0;
        auto r = tls_m018;
        if (bytes() <= Read936<int32_t>(r, 0x10) &&
            (uintptr_t)stack + bytes() == Read936<uintptr_t>(r, 0x18) &&
            stack != Read936<void*>(r, 0x28))
            Write936(r, 0x18, stack);
        else
            sub_0e25650(r, stack, bytes());
        this->count = 0;
        if (this->capacity >= 0)
            g_1c06680.m_vptr->vf_28(&g_1c06680, this->data, (this->capacity & 0x3fffffff) * sizeof(T));
    }
};

// @func 0x00912f80
void sub_0912f80(void* p)
{
    auto obj = Read936<void*>(p, 0x18);
    if (Slot936<int32_t(*)(void*)>(obj, 0x60)(obj) != 11) {
        Slot936<void(*)(void*, float)>(obj, 0x20)(obj, 3.402820018375656e+38f);
        return;
    }
    ScopedArray936<uint16_t> active(Read936<uint16_t>(Read936<void*>(obj, 0x40), 4));
    for (int32_t i = 0; i < Read936<int32_t>(obj, 0x20); ++i) {
        if (Read936<uint8_t*>(obj, 0x18)[i] == 0xff)
            continue;
        if (active.count == (active.capacity & 0x3fffffff))
            sub_0e1c080(&g_1c06680, &active, 2);
        active.data[active.count++] = i;
    }
    for (int32_t i = 0; i < active.count; ++i) {
        uint8_t index = Read936<uint8_t*>(obj, 0x18)[active.data[i]];
        auto table = Read936<uint8_t*>(obj, 0x40);
        auto entry = table + 0x30 + Read936<uint16_t>(table, 6) * 32 + table[10] * index;
        float value = 0;
        uint8_t encoded;
        sub_0e34c00(&encoded, &value);
        entry[0x13] &= ~2;
        entry[0x12] = encoded;
    }
}

// @func 0x00912880
void sub_0912880(Unk_HkBreakableBody* body, bool enable)
{
    sub_08e3df0();
    auto entity = Entity936(body);
    auto manager = Read936<void*>(DestructionWorld936(), 0x38);
    if (enable) {
        sub_0f670b0(manager, entity);
    } else {
        sub_0f67100(manager, entity);
        ScopedArray936<void*> entries(sub_0f69b10(entity));
        sub_0f69ba0(entity, &entries);
        for (int32_t i = 0; i < entries.count; ++i)
            sub_0912f80(entries.data[i]);
    }
    sub_08e40f0();
}

// @func 0x00912a10
void sub_0912a10(void*, Unk_HkBreakableBody* body)
{
    auto shape = body->m_pShape;
    Slot936<void(*)(void*, int32_t)>(shape, 0x38)(shape, 0);
    Slot936<void(*)(void*, void*)>(shape, 0x48)(shape, Read936<void*>(DestructionWorld936(), 0x18));
    if (auto game = sub_0904fa0(Entity936(body))) {
        ((uint8_t*)game)[0xaf] |= 8;
        if (shape->field_23 == 1 || (shape->field_20 & 0x10))
            sub_0946700((Unk_RigidBodyData*)game, shape);
    }
}

// @func 0x00912a80
void sub_0912a80() {}

// @func 0x00912a90
void sub_0912a90(void*, void* island)
{
    auto bodies = (Unk_Array936<Unk_HkRigidBody*>*)((uint8_t*)island + 0x60);
    for (int32_t i = 0; i < bodies->count; ++i) {
        auto entity = bodies->data[i];
        if (Read936<uint8_t>(entity, 0x15c) == 4 || !Unk_HkBreakable(entity) ||
            Unk_HkBreakable(entity)->m_pShape->m_numChildren ||
            (Read936<uint8_t>(entity, 0x4a) & ~1) != 2)
            return;
    }
    for (int32_t i = 0; i < bodies->count; ++i) {
        auto entity = bodies->data[i];
        auto props = (const uint8_t*)ShapeProperties(Unk_HkBreakable(entity)->m_pShape);
        if (props && (uint32_t)sub_0e3aa90(props + 16, 0x49ee3a9b, 0))
            return;
        auto link = Read936<uint8_t*>(entity, 0xf8);
        for (uint16_t j = 0; j < Read936<uint16_t>(entity, 0x100); ++j, link += 0x40) {
            auto other = (Unk_HkRigidBody*)((uintptr_t)entity ^ Read936<uintptr_t>(link, 8) ^
                                            Read936<uintptr_t>(link, 16));
            if (Read936<uint8_t>(other, 0x15c) == 5 && Unk_HkBreakable(other) &&
                Unk_HkBreakable(other)->m_pShape->m_numChildren)
                return;
        }
    }
    for (int32_t i = 0; i < bodies->count; ++i) {
        auto game = sub_0904fa0(bodies->data[i]);
        RECON_ASSERT(game, "pBody", DESTRUCTION_FILE, "islandDeactivatedCallback", 0x338);
        auto handle = (RigidBodyHandle*)((uint8_t*)game + 0x108);
        if (handle->ToBody() && (Read936<uint8_t>(handle->ToBody(), 0x56) & 1)) {
            sub_0a6cc00(game, 1);
            ((uint8_t*)game)[0xaf] |= 0x10;
            sub_0908d70(game, 2);
        } else {
            sub_0908d70(game, 1);
        }
    }
}

static void* NewListener936(const uint8_t* vtable)
{
    auto obj = Unk_HkReferencedObject::operator new(16);
    Write936(obj, 10, uint16_t(1));
    Write936(obj, 0, vtable + 16);
    return obj;
}

static void Assign936(void* owner, size_t offset, void* value)
{
    if (value)
        sub_0e26c80(value);
    if (auto old = Read936<Unk_HkReferencedObject*>(owner, offset))
        old->sub_0e26d90();
    Write936(owner, offset, value);
}

// @func 0x00912c90
void sub_0912c90()
{
    g_16982c0.field_b8 = "hkdWorld";
    auto listener = (Unk_HkReferencedObject*)NewListener936(vt_014f5b98);
    alignas(16) uint8_t config[0x48];
    sub_0e606e0(config, g_16982c0.m_pWorld, listener);
    Write936(config, 0, vt_014e7de8 + 16);
    auto factory = Unk_HkReferencedObject::operator new(0x40);
    sub_0e4d800(factory);
    Assign936(config, 0x30, factory);
    auto world = Unk_HkReferencedObject::operator new(0xb8);
    sub_0e60a70(world, config);
    Write936(&g_16982c0, 0x560, world);
    Assign936(Read936<void*>(world, 0x38), 0x50, NewListener936(vt_014e7ea8));
    Read936<Unk_HkReferencedObject*>(Read936<void*>(DestructionWorld936(), 0x38), 0x50)->sub_0e26d90();
    Read936<Unk_HkReferencedObject*>(config, 0x30)->sub_0e26d90();
    listener->sub_0e26d90();

    void* callback = Read936<void*>(&g_16982c0, 0x568);
    if (!callback) {
        struct Listener {
            const uint8_t* vptr;
            Listener() : vptr(vt_014e7cf0 + 16) {}
        };
        static Listener instance;
        callback = &instance;
        Write936(&g_16982c0, 0x568, callback);
    }
    auto list = (uint8_t*)DestructionWorld936() + 0x58;
    uint32_t count = Read936<uint16_t>(list, 8);
    uint32_t capacity = Read936<uint16_t>(list, 10) & 0x3fff;
    if (count + 1 > capacity)
        sub_0e1c200(list, capacity * 2 > count + 1 ? capacity * 2 : count + 1, 8);
    auto data = Read936<void**>(list, 0);
    sub_0e266c0(data + 1, data, count * 8);
    sub_0e266c0(Read936<void*>(list, 0), &callback, 8);
    Write936(list, 8, uint16_t(count + 1));
    sub_0f76a90(g_16982c0.m_pWorld, g_1520918);
    sub_0e607e0(config);
}

// @func 0x00912f00
void sub_0912f00() {}

// @func 0x00912f10
void sub_0912f10(void* config)
{
    sub_0e607e0(config);
}

// @func 0x00912f20
void sub_0912f20()
{
    if (auto world = (Unk_HkReferencedObject*)DestructionWorld936()) {
        g_16982c0.field_b8 = "hkdWorld";
        world->sub_0e26d90();
        Write936(&g_16982c0, 0x560, (void*)nullptr);
        sub_0f76b00(g_16982c0.m_pWorld, g_1520918);
    }
}

// @func 0x009131d0
void sub_09131d0(float dt)
{
    sub_0e649f0(DestructionWorld936(), dt);
}

// @func 0x009131f0
void* sub_09131f0()
{
    return DestructionWorld936();
}

// @func 0x00913200
void sub_0913200() {}

// @func 0x00913210
RigidBody* sub_0913210(void* owner, int32_t joint)
{
    for (uint32_t i = 0; i < Read936<uint32_t>(owner, 0x10); ++i) {
        auto body = Read936<Unk_RigidBodyData*>(owner, 0x48) + i;
        if ((Read936<uint32_t>(body, 0xac) & 0xe000) == 0x2000 &&
            sub_0907c10(body->AsBody()) == joint)
            return body->AsBody();
    }
    return nullptr;
}

// @func 0x009132a0
void sub_09132a0(const Unk_HkBreakableShape* shape, void* owner, uint16_t* count)
{
    auto data = Read936<const uint8_t*>(shape, 0x88);
    if (!(data[12] & 1)) {
        for (int32_t i = 0; i < shape->m_numChildren; ++i)
            sub_09132a0(shape->m_children[i].m_pShape, owner, count);
        return;
    }
    ++*count;
    if (data[12] & 4) {
        if (auto body = sub_0913210(owner, Read936<uint16_t>(data, 8))) {
            sub_0909670(body, 10);
            sub_0908d70(body, 2);
        }
    }
}

// @func 0x009133b0
void sub_09133b0(void* owner)
{
    for (uint32_t i = 0; i < Read936<uint32_t>(owner, 0x10); ++i) {
        auto body = Read936<Unk_RigidBodyData*>(owner, 0x48) + i;
        if ((Read936<uint32_t>(body, 0xac) & 0xe000) != 0x6000)
            continue;
        auto breakable = Unk_HkBreakable(body->m_pHkBody);
        uint16_t count = 0;
        sub_09132a0(breakable->m_pShape, owner, &count);
        if ((int16_t)count <= 0)
            continue;
        auto manager = Read936<void*>(breakable, 0x10);
        if (!manager)
            manager = Read936<void*>(DestructionWorld936(), 0x20);
        uint16_t n = Read936<uint16_t>(manager, 0x28);
        auto items = Read936<void**>(manager, 0x20);
        uint16_t j = 0;
        while (j < n && items[j] != g_1520920)
            ++j;
        if (j == n)
            sub_0e4d470(manager, g_1520920);
    }
}

// @func 0x009134b0
void sub_09134b0(void* owner, int32_t joint)
{
    if (auto body = sub_0913210(owner, joint))
        sub_0908d70(body, 0);
}

static inline Process* Owner936(const RigidBody* game)
{
    return Unk_ProcessFromHandle(Read936<Unk_ProcessHandleRec*>(game, 0x88), Read936<uint32_t>(game, 0x90));
}

static inline Process* Access936(const RigidBody* game)
{
    auto proc = Read936<Unk_ProcessHandleRec*>(game, 0x88)->m_pProcess;
    if (g_177157b | g_177157c)
        CheckProcessAccessConflict(proc);
    if (g_177157d)
        RecordProcessAccess(proc, "", 0, "");
    __builtin_ia32_lfence();
    proc->field_46 = 1;
    __builtin_ia32_sfence();
    return proc;
}

// @func 0x00913550
void sub_0913550(Unk_HkBreakableBody* body, int32_t joint)
{
    auto game = sub_0904fa0(Entity936(body));
    if (game && Owner936(game)) {
        sub_09134b0(Read936<void*>(Access936(game), 0x210), joint);
        sub_07e7530((NdGameObject*)Owner936(game), joint);
    }
}

using Piece936 = Unk_HkBreakableShapeChild;
using Pieces936 = Unk_Array936<Piece936>;
struct Unk_PieceLists936 {
    Pieces936* leaves;
    Pieces936* pending;
    Pieces936* parents;
};

static inline void AppendPiece936(Pieces936* list, const Piece936& entry)
{
    if (list->count == (list->capacity & 0x3fffffff))
        sub_0e1c080(&g_1c06680, list, sizeof(entry));
    __builtin_memcpy(list->data + list->count++, &entry, 0x34);
}

// @func 0x00913750
void sub_0913750(Unk_PieceLists936* lists, int32_t joint)
{
    auto pending = lists->pending;
    auto parents = lists->parents;
    int32_t first = parents->count;
    for (int32_t i = 0; i < pending->count;) {
        const auto& item = pending->data[i];
        auto shape = item.m_pShape;
        auto data = Read936<const void*>(shape, 0x88);
        if (shape->field_23 == 1 || !data || Read936<uint16_t>(data, 8) != joint) {
            ++i;
            continue;
        }
        AppendPiece936(shape->m_numChildren ? parents : lists->leaves, item);
        if (--pending->count != i)
            pending->data[i] = pending->data[pending->count];
    }
    for (int32_t i = first; i < parents->count; ++i) {
        auto shape = parents->data[i].m_pShape;
        for (int32_t j = 0; j < shape->m_numChildren; ++j) {
            const auto& parent = parents->data[i];
            const auto& child = shape->m_children[j];
            alignas(16) Piece936 entry = {};
            entry.m_pShape = child.m_pShape;
            uint8_t a = Read936<uint8_t>(&parent, 0x28);
            uint8_t b = Read936<uint8_t>(&child, 0x28);
            Write936(&entry, 0x28, a > b ? a : b);
            Write936(&entry, 0x2a, uint16_t(0xffff));
            sub_0e21620(&entry, &parent, &child);
            Write936(&entry, 0x2a, uint16_t(i ? -1 : j));
            Write936(&entry, 0x2c, Read936<uint32_t>(&parent, 0x2c));
            Write936(&entry, 0x32, uint16_t(i));
            AppendPiece936(child.m_pShape->field_23 == 1 ? pending :
                           child.m_pShape->m_numChildren ? parents : lists->leaves, entry);
        }
    }
}

// @func 0x00913cb0
void sub_0913cb0(const Unk_HkBreakableShape* shape, uint32_t* count,
                 void* mapping, int32_t group, int32_t index)
{
    if (shape->field_23 == 1 || (mapping && sub_0e17d60(mapping, index) != group))
        return;
    // Q14: loop inside the if, leaf case in the else, for the block order.
    if (shape->m_numChildren) {
        for (int32_t i = 0; i < shape->m_numChildren; ++i)
            sub_0913cb0(shape->m_children[i].m_pShape, count, nullptr, 0, 0);
    } else {
        ++*count;
    }
}

struct Unk_PieceEvent936 {
    void* context;
    Unk_PieceLists936* lists;
    void* mapping;
    bool changed;
};

// @func 0x00913d40
void sub_0913d40(void*, Unk_PieceEvent936* event)
{
    auto leaves = event->lists->leaves;
    if (!leaves->count)
        return;
    auto pending = event->lists->pending;
    struct Joint {
        bool detach;
        uint32_t id, threshold, count;
        int32_t group;
    } joints[10];
    uint32_t n = 0;
    auto find = [&](uint32_t id) -> Joint* {
        for (uint32_t i = 0; i < n; ++i)
            if (joints[i].id == id)
                return &joints[i];
        return nullptr;
    };
    for (int pass = 0; pass < 2; ++pass) {
        auto items = pass ? pending : leaves;
        for (int32_t i = 0; i < items->count; ++i) {
            auto data = Read936<const uint8_t*>(items->data[i].m_pShape, 0x88);
            if (!data || !(data[12] & 1))
                continue;
            uint32_t id = Read936<uint16_t>(data, 8);
            Joint* entry = find(id);
            if (!entry) {
                entry = &joints[n++];
                entry->detach = data[12] & 4;
                entry->id = id;
                entry->threshold = Read936<uint16_t>(data, 10);
                entry->count = 0;
                entry->group = pass && event->mapping ? sub_0e17d60(event->mapping, i) : 0;
            }
            if (!pass)
                entry->threshold = 0x7fff;
        }
    }
    for (int32_t i = 0; i < pending->count && n; ++i) {
        auto shape = pending->data[i].m_pShape;
        auto data = Read936<const uint8_t*>(shape, 0x88);
        if (data && (data[12] & 2)) {
            if (auto entry = find(Read936<uint16_t>(data, 8)))
                sub_0913cb0(shape, &entry->count, event->mapping, entry->group, i);
        }
    }
    for (uint32_t i = 0; i < n; ++i) {
        const auto& joint = joints[i];
        if (joint.count >= joint.threshold)
            continue;
        if (joint.detach)
            sub_0913550(Read936<Unk_HkBreakableBody*>(event->context, 0x78), joint.id);
        sub_0913750(event->lists, joint.id);
        auto body = Read936<Unk_HkBreakableBody*>(event->context, 0x78);
        auto proc = Owner936(sub_0904fa0(Entity936(body)));
        auto skel = Read936<void*>(sub_07dea90(proc), 0x18);
        auto names = Read936<void*>(skel, 0x38);
        Unk_BoxedValue owner = { Read936<uint32_t>(proc, 0xa8), 0, 3 };
        Unk_BoxedValue name = { Read936<uint32_t>(names, 16 * joint.id), 0, 3 };
        Unk_BoxedValue unused0 = {}, unused1 = {};
        sub_0777390(&g_1642b90, 0xac0ba2f7, &owner, &name, &unused0, &unused1);
        event->changed = true;
        g_16ce950 = 1;
    }
}

static inline __m128 Cross936(__m128 a, __m128 b)
{
    return _mm_sub_ps(_mm_mul_ps(_mm_permute_ps(a, 0xc9), _mm_permute_ps(b, 0xd2)),
                      _mm_mul_ps(_mm_permute_ps(a, 0xd2), _mm_permute_ps(b, 0xc9)));
}

// @func 0x00910b40
bool sub_0910b40(const Unk_HkRigidBody* entity, int32_t joint, Locator* out)
{
    auto data = Unk_HkBreakable(entity)->m_pShape->field_70;
    int32_t count = Read936<int32_t>(data, 0x20);
    for (int32_t i = 0; i < count; ++i) {
        auto key = data->field_18 + 12 * i;
        if (*key != joint)
            continue;
        auto& world = g_16982c0.m_ws.m_qTrans;
        __m128 q = world.m_rotation;
        __m128 p = entity->field_1a0;
        __m128 r = Read936<__m128>(entity, 0x1e0);
        __m128 scale = _mm_add_ps(_mm_xor_ps(g_1c06690[16], _mm_set1_ps(-0.0f)),
                                  UnkV_Splat3(_mm_mul_ps(q, q)));
        __m128 t = _mm_add_ps(_mm_mul_ps(q, _mm_dp_ps(q, p, 0x7f)), _mm_mul_ps(p, scale));
        t = _mm_add_ps(_mm_mul_ps(UnkV_Splat3(q), Cross936(q, p)), t);
        t = _mm_add_ps(_mm_add_ps(t, t), world.m_translation);
        __m128 rot = _mm_add_ps(_mm_mul_ps(UnkV_Splat3(r), q),
                                _mm_add_ps(_mm_mul_ps(r, UnkV_Splat3(q)), Cross936(q, r)));
        rot = _mm_blend_ps(rot, _mm_sub_ps(UnkV_Splat3(_mm_mul_ps(r, q)), _mm_dp_ps(q, r, 0x7f)), 8);
        out->m_pos.m = _mm_add_ps(t, UnkQ_Rotate(rot, Read936<__m128>(key, 16)));
        out->m_rot.m = UnkQ_Mul(rot, Read936<__m128>(key, 32));
        return true;
    }
    return false;
}

static inline Unk_ProcessHandle Handle936(Process* proc)
{
    Unk_ProcessHandle handle = {};
    if (proc) {
        handle.m_pRec = proc->m_pHandle;
        handle.m_id = proc->field_8c;
    }
    return handle;
}

static void PlayJointSound936(Process* proc, void* anim, uint32_t sound, int32_t joint, bool requireName)
{
    if (!sound)
        return;
    auto names = Read936<uint8_t*>(Read936<void*>(anim, 0x18), 0x38);
    uint32_t name = Read936<uint32_t>(names + 16 * joint, 0);
    if (!name && requireName)
        return;
    alignas(16) uint8_t storage[sizeof(Unk_SfxSpawnInfo)];
    auto info = (Unk_SfxSpawnInfo*)storage;
    sub_0702e10(info, sound, Handle936(proc), 0, name, 3);
    sub_0a80bb0(info, nullptr);
}

static void AttachFx936(Process* proc, void* joints, Unk_RigidBodyData* body, int32_t joint, uint32_t effect)
{
    struct {
        uint32_t effect;
        uint8_t pad[12];
        Locator loc;
        Unk_ProcessHandle owner;
        RigidBodyHandle body;
        bool flag;
    } args;
    args.owner = Handle936(proc);
    args.effect = effect;
    sub_0a6dec0(&args.body, body->AsBody());
    args.flag = false;
    if (!sub_0910b40(body->m_pHkBody, joint, &args.loc))
        args.loc = *sub_09f6a80(joints, joint);
    Unk_SpawnInfo_14ed1f0 info(0x3d0bd91d, g_1769bb0.field_f8, nullptr, &args);
    sub_0a80bb0(&info, nullptr);
}

// @func 0x00910d40
void sub_0910d40(Unk_RigidBodyData* body, Process* proc)
{
    if ((Read936<uint32_t>(body, 0xac) & 0xe000) != 0x6000)
        return;
    auto data = Read936<void*>(body, 0xe8);
    if (!data || !Read936<void*>(data, 0x10))
        return;
    int32_t joint = *sub_0946fa0(body)->m_pShape->field_70->field_18;
    auto anim = (uint8_t*)sub_07dea90(proc);
    PlayJointSound936(proc, anim, Read936<uint32_t>(Read936<void*>(data, 0x10), 12), joint, true);
    if (uint32_t effect = Read936<uint32_t>(Read936<void*>(data, 0x10), 16))
        AttachFx936(proc, anim + 0x28, body, joint, effect);
}

// @func 0x00911130
void SpawnNodeBreaksFx(const Unk_HkBreakableShape* shape, Process* proc)
{
    auto data = Read936<void*>(shape, 0x88);
    if (!data || !Read936<void*>(data, 0x18))
        return;
    int32_t joint = *shape->field_70->field_18;
    auto anim = (uint8_t*)sub_07dea90(proc);
    PlayJointSound936(proc, anim, Read936<uint32_t>(Read936<void*>(data, 0x18), 12), joint, false);
    auto fx = Read936<void*>(data, 0x18);
    if (!Read936<uint32_t>(fx, 16))
        return;
    uint32_t attach = Read936<uint32_t>(fx, 20);
    void* joints = anim + 0x28;
    if (!attach) {
        auto loc = sub_09f6a80(joints, joint);
        Unk_Binding binding;
        BoundFrame frame(*loc, binding);
        sub_08cffe0(g_16970f0, &frame, Read936<uint32_t>(Read936<void*>(data, 0x18), 16),
                    nullptr, 0, DESTRUCTION_FILE, 0x194);
        return;
    }
    int32_t target = sub_07e00e0(proc, attach);
    if (target < 0) {
        sub_0bedd70("Invalid particle attach joint %s for node breaks event\n", "");
        return;
    }
    auto composite = Read936<void*>(proc, 0x210);
    for (uint32_t i = 0; i < Read936<uint32_t>(composite, 16); ++i) {
        auto body = Read936<Unk_RigidBodyData*>(composite, 0x48) + i;
        uint32_t count = sub_0907d80(body->AsBody());
        RECON_ASSERT(count < 128, "jointCnt < 128", DESTRUCTION_FILE, "SpawnNodeBreaksFx", 0x16f);
        int32_t indices[128];
        sub_0907de0(body->AsBody(), indices);
        for (uint32_t j = 0; j < count; ++j) {
            if (indices[j] == target) {
                AttachFx936(proc, joints, body, target, Read936<uint32_t>(Read936<void*>(data, 0x18), 16));
                return;
            }
        }
    }
    sub_0bedd70("No rigid body at particle attach joint %s for node breaks event\n", "");
}

// @func 0x009116a0
void sub_09116a0(const Unk_HkBreakableShape* shape, const Unk_HkRigidBody* entity)
{
    auto data = Read936<void*>(shape, 0x88);
    while (!data && shape->m_numChildren > 0) {
        shape = shape->m_children[0].m_pShape;
        data = Read936<void*>(shape, 0x88);
    }
    if (data) {
        auto sound = Read936<uint32_t*>(data, 0x20);
        if (sound && *sound) {
            alignas(16) uint8_t storage[sizeof(Unk_SfxSpawnInfo)];
            auto info = (Unk_SfxSpawnInfo*)storage;
            sub_0703250(info, *sound, Unk_Vec4(Read936<__m128>(entity, 0x1c0)), 0);
            sub_0a80bb0(info, nullptr);
        }
    }
}

static inline bool FixedOrKeyframed936(const Unk_HkRigidBody* body)
{
    return (Read936<uint8_t>(body, 0x15c) | 1) == 5;
}

static inline void MotionCall936(Unk_HkRigidBody* body, size_t slot, const void* vector)
{
    sub_0f69180(body);
    auto motion = (uint8_t*)body + 0x150;
    Slot936<void(*)(void*, const void*)>(motion, slot)(motion, vector);
}

static void CopyMotion936(Unk_HkRigidBody* src, Unk_Replacement936& replacement)
{
    auto entity = Entity936(replacement.body);
    if (Read936<uint8_t>(entity, 0x15c) == 5) {
        sub_0f6acc0(entity, 4, 1, 0);
        entity = Entity936(replacement.body);
    }
    if (!FixedOrKeyframed936(entity))
        return;
    auto old = Read936<__m128*>(src, 0x30);
    auto next = Read936<__m128*>(entity, 0x30);
    __m128 delta = _mm_sub_ps(next[4], old[4]);
    __m128 q = old[6], r = next[6];
    __m128 rel = _mm_sub_ps(_mm_add_ps(_mm_mul_ps(r, UnkV_Splat3(q)), Cross936(r, q)),
                            _mm_mul_ps(q, UnkV_Splat3(r)));
    rel = _mm_blend_ps(rel, _mm_dp_ps(q, r, 0xff), 8);
    for (int i = 4; i <= 8; ++i)
        next[i] = old[i];
    for (int i = 4; i <= 5; ++i)
        next[i] = _mm_blend_ps(_mm_add_ps(delta, next[i]), next[i], 8);
    for (int i = 6; i <= 7; ++i)
        next[i] = UnkQ_Mul(next[i], rel);
    sub_0e20300(next, next + 6);
    __m128 p = _mm_add_ps(_mm_mul_ps(next[0], UnkV_Splat0(next[8])),
                          _mm_mul_ps(next[1], UnkV_Splat1(next[8])));
    next[3] = _mm_sub_ps(next[4], _mm_add_ps(_mm_mul_ps(next[2], UnkV_Splat2(next[8])), p));
    MotionCall936(Entity936(replacement.body), 0x88, (uint8_t*)src + 0x230);
    MotionCall936(Entity936(replacement.body), 0x90, (uint8_t*)src + 0x240);
}

static inline __m128 Unit936(__m128 v)
{
    __m128 length2 = _mm_dp_ps(v, v, 0x7f);
    return _mm_mul_ps(v, _mm_andnot_ps(_mm_cmple_ps(length2, _mm_setzero_ps()), _mm_rsqrt_ps(length2)));
}

static void Impulse936(Unk_HkRigidBody* body, __m128 center)
{
    __m128 d = _mm_sub_ps(Read936<__m128>(body, 0x1c0), center);
    d = _mm_blend_ps(d, _mm_andnot_ps(_mm_set1_ps(-0.0f), d), 2);
    d = _mm_add_ps(Unit936(d), _mm_setr_ps(0, 0.2f, 0, 0));
    __m128 linear = _mm_mul_ps(_mm_set1_ps(g_152090c), d);
    MotionCall936(body, 0xa8, &linear);
    __m128 axis = Cross936(_mm_setr_ps(0, 1, 0, 0), d);
    __m128 angular = _mm_mul_ps(Unit936(axis), _mm_set1_ps(g_1520910));
    MotionCall936(body, 0xb8, &angular);
}

// @func 0x00911730
void sub_0911730(void*, Unk_BreakEvent936* event)
{
    auto replacements = event->replacements;
    if (g_16ce948[5]) {
        for (int32_t i = 0; i < replacements->count; ++i) {
            uint64_t text[4];
            auto shape = replacements->data[i].body->m_pShape;
            sub_0e1dbb0(text, "");
            sub_0e415c0(shape, text);
            sub_0e1dda0(text);
        }
    }
    auto original = Entity936(event->original);
    auto game = sub_0904fa0(original);
    Process* proc = game ? Owner936(game) : nullptr;
    if (!proc) {
        event->kind = 1;
        return;
    }
    auto body = (Unk_RigidBodyData*)game;
    uint8_t index = Read936<uint8_t>(body, 0xf2);
    auto composite = Read936<Unk_CompositeBodyData*>(game, 0x98);
    RECON_ASSERTF(composite, "pComposite", DESTRUCTION_FILE, "beforeBreakableBodyReplaced",
                  0x1d4, "pComposite is NULL");
    sub_0f736c0(g_16982c0.m_pWorld, original);
    sub_0928940(original);
    if (Read936<uint8_t>(original, 0x15c) == 4) {
        for (int32_t i = 0; i < replacements->count; ++i)
            CopyMotion936(original, replacements->data[i]);
    }
    for (int32_t i = 0; i < replacements->count; ++i) {
        auto piece = replacements->data[i].body;
        auto entity = Entity936(piece);
        if (!FixedOrKeyframed936(entity) && !piece->m_pShape->field_23)
            Write936(entity, 0x4a, uint8_t(3));
    }
    sub_0922a40(composite);
    sub_0910a70(composite, event);

    // Reinitialising the original body replaces its physics entity. Preserve
    // platform attachment, listener and per-body settings across this change.
    uint16_t flags = Read936<uint16_t>(game, 0x104) & 2;
    bool a = sub_0909730(game);
    bool b = sub_0907ea0(game);
    float value = Read936<float>(game, 0x100);
    auto platform = ((RigidBodyHandle*)((uint8_t*)game + 0x108))->ToBody();
    uint16_t layer = Read936<uint16_t>(game, 0xf0);
    uint8_t flag56 = Read936<uint8_t>(game, 0x56);
    uint16_t motion = Read936<uint16_t>(original, 0x280);
    void* listener = Read936<void*>(game, 0x80);
    auto restore = [&](RigidBody* target) {
        Write936(target, 0x104, uint16_t((Read936<uint16_t>(target, 0x104) & ~2) | flags));
        sub_090bd60(target, flags != 0);
        sub_0909890(target, platform);
    };
    auto first = Entity936(replacements->data[0].body);
    sub_0947490(body, first);
    restore(game);
    sub_0909710(game, a);
    sub_0907ec0(game, b);
    sub_0907e60(game, value);

    if (replacements->count <= 1 && (Unk_HkBreakable(first)->m_pShape->field_20 & 7) == 2) {
        if (FixedOrKeyframed936(first))
            Write936(first, 0x280, motion);
        auto piece = replacements->data[0].body;
        sub_09116a0(piece->m_pShape, Entity936(piece));
        return;
    }
    uint8_t options = event->options ? event->options[1] : 0;
    bool removeDynamic = options & 1;
    bool silent = options & 2;
    if (removeDynamic) {
        if (!FixedOrKeyframed936(Entity936(replacements->data[0].body)))
            sub_090ad80(game);
    } else if (!silent) {
        sub_0910d40(body, proc);
    }
    if (!flags)
        event->kind = 2;
    uint32_t previousCount = composite->m_numBodies;
    for (int32_t i = 1; i < replacements->count; ++i) {
        auto entity = Entity936(replacements->data[i].body);
        uint32_t slot = sub_091e380(composite);
        RECON_ASSERT(slot != 0xffffffff, "iBody != CompositeBody::kInvalidBodyIndex",
                     DESTRUCTION_FILE, "beforeBreakableBodyReplaced", 0x24e);
        auto next = composite->m_pBodies + slot;
        sub_0946fd0(next, proc, composite, entity, slot, flag56 & 1, layer, listener);
        restore(next->AsBody());
        if (FixedOrKeyframed936(entity))
            Write936(entity, 0x280, motion);
        else if (removeDynamic)
            sub_090ad80(next->AsBody());
        if (!removeDynamic && !silent)
            sub_0910d40(next, proc);
    }
    auto nodes = (Pieces936*)event->field_18;
    if (!silent && !removeDynamic && nodes) {
        for (int32_t i = 0; i < nodes->count; ++i)
            if (Read936<uint8_t>(nodes->data + i, 0x30) != 0xff)
                SpawnNodeBreaksFx(nodes->data[i].m_pShape, proc);
    }
    if (removeDynamic) {
        for (int32_t i = 0; i < replacements->count;) {
            auto piece = replacements->data[i].body;
            if (FixedOrKeyframed936(Entity936(piece))) {
                ++i;
            } else {
                ((Unk_HkReferencedObject*)piece)->sub_0e26d90();
                if (--replacements->count != i)
                    replacements->data[i] = replacements->data[replacements->count];
            }
        }
    }
    if ((g_16ce950 & 1) && replacements->count > 0) {
        __m128 center = Read936<__m128>(original, 0x1c0);
        for (int32_t i = 0; i < replacements->count; ++i)
            Impulse936(Entity936(replacements->data[i].body), center);
    }
    g_16ce950 = 0;
    if (listener) {
        using Notify = void(*)(void*, Process*, uint32_t, uint32_t, int32_t);
        Slot936<Notify>(listener, 0x38)(listener, proc, index, previousCount, replacements->count);
    }
    bool preferred = false;
    uint32_t best = 0;
    for (int32_t i = 0; i < replacements->count; ++i) {
        auto shape = replacements->data[i].body->m_pShape;
        int32_t count = 0;
        sub_0910590(shape, &count);
        if (shape->field_23 == 1 || (shape->field_20 & 0x10)) {
            preferred = true;
            best = count;
        } else if (!preferred && (uint32_t)count > best) {
            best = count;
        }
    }
    Unk_Event msg;
    sub_00134e0(&msg, 0xba75f277, proc->m_pHandle, proc->field_8c);
    RECON_ASSERT(msg.m_numParams < 64, "m_numParams < kMaxFixedParams",
                 ".\\ndlib/process/event.h", "PushParam", 0xb8);
    msg.m_params[msg.m_numParams++] = {best, 0, 2};
    sub_0a72050(&msg, proc, false);
    sub_0a72680(&msg);
}
