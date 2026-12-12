// TU 932, 0x8f9b70..0x8f9fa5, 9 functions. Reconstruction by phys3.
// No source path string. Between havok-data.cpp (931) and rigid-body.cpp
// (935) in gamelib/ndphys. NdSimpleObject constructs one 0x30-byte entry per
// body at 0x7b9cf3. Calls at 0x90a570 / 0x90a744 identify slots +0x20 / +0x28.
// INFERRED: select a supporting body by accumulated contact value and
// carry its velocity changes over to the body attached to it.
#include "unk/ndphys.h"
#include "unk/game-object.h"
#include "unk/gamelib-script.h"

// TU-local argument to slot +0x68. A negative capacity means non-owned data.
struct Unk_08f9c80
{
    uint16_t* data;
    int32_t count;
    int32_t capacity;
};

static inline void SetHandle(Unk_14e7bd0* entry, RigidBody* body)
{
    RigidBodyHandle h;
    sub_0a6dec0(&h, body);
    entry->field_08.m_id = h.m_id;
    entry->field_08.m_pBody = h.m_pBody;
}

static inline void ResetEntry(Unk_14e7bd0* entry)
{
    SetHandle(entry, NULL);
    entry->field_18 = 0.0f;
    // Only x is invalidated. Constants at 0x1141830, 0x1141834 and 0x1141838.
    entry->field_20[0] = __FLT_MAX__;
}

// @func 0x008f9b70
void sub_08f9b70(Unk_14e7bd0* entry)
{
    entry->m_vptr = vt_014e7bd0 + 2;
    entry->field_08.m_pBody = NULL;
    entry->field_08.m_id = 0;
    ResetEntry(entry);
}

// @func 0x008f9be0
void sub_08f9be0(Unk_14e7bd0* entry)
{
    ResetEntry(entry);
}

// @func 0x008f9c30
void sub_08f9c30(void* entry, void* body)
{
    *(void**)((char*)body + 0x80) = entry;
    sub_09094f0((RigidBody*)body, true);
    Unk_HkRigidBody* entity = ((Unk_RigidBodyData*)body)->m_pHkBody;
    *(uint16_t*)((char*)entity + 0xf6) = 0;
}

static inline RigidBody* Platform(RigidBody* body)
{
    return ((RigidBodyHandle*)((char*)body + 0x108))->ToBody();
}

void sub_08f9c80(Unk_14e7bd0*, RigidBody*, Unk_HkRigidBody*, Unk_HkRigidBody*, void*);

// @func 0x008f9c70
void sub_08f9c70(Unk_14e7bd0* entry, RigidBody* body, Unk_HkRigidBody* self,
                 Unk_HkRigidBody* other, const Unk_ContactCallbackInfo& info)
{
    void* manager = *(void* const*)((const char*)info.m_pEvent + 0x820);
    sub_08f9c80(entry, body, self, other, manager);
}

// @func 0x008f9c80
void sub_08f9c80(Unk_14e7bd0* entry, RigidBody* body, Unk_HkRigidBody* /*self*/,
                 Unk_HkRigidBody* other, void* manager)
{
    if ((*(uint64_t*)((char*)other + 0x18) & 3) != 1)
        return;
    RigidBody* candidate = sub_0904fa0(other);
    if (!candidate)
        return;

    float sum = 0.0f;
    if (manager) {
        typedef void (*Collect)(void*, Unk_08f9c80*);
        typedef const float* (*Lookup)(void*, uint16_t);
        Unk_08f9c80 ids = { NULL, 0, (int32_t)0x80000000u };
        ((Collect)(*(void***)manager)[0x68 / 8])(manager, &ids);
        for (int64_t i = 0; i < ids.count; ++i) {
            Lookup lookup = (Lookup)(*(void***)manager)[0x58 / 8];
            sum += *lookup(manager, ids.data[i]); // UNRESOLVED: units of the first float
        }
        ids.count = 0;
        if (ids.capacity >= 0)
            g_1c06680.m_vptr->vf_28(&g_1c06680, ids.data, (2u * ids.capacity) & 0x7ffffffe);
    }

    if (entry->field_08.ToBody() == candidate) {
        entry->field_18 = sum <= 0.0f ? 0.0f : sum;
        return;
    }
    if (entry->field_18 > sum)
        return;

    RigidBody* platform = NULL;
    const Unk_RigidBodyData* data = (const Unk_RigidBodyData*)candidate;
    Process* owner = Unk_ProcessFromHandle(data->field_88, data->field_90);
    if (owner) {
        if (sub_0bebb00(owner->field_38, 0x32f2d823)) // UNRESOLVED: excluded type
            return;
        platform = Platform(candidate);
        if (!platform)
            platform = sub_07e49a0((NdGameObject*)owner);
        if (platform)
            entry->field_20 = sub_0a6c600(platform).m;
    }
    entry->field_18 = sum;
    SetHandle(entry, candidate);
    sub_0909890(body, platform);
}

// @func 0x008f9ee0
void sub_08f9ee0(Unk_14e7bd0* entry, RigidBody* body, Unk_HkRigidBody* self,
                 Unk_HkRigidBody* other, const Unk_PairRemovedInfo& info)
{
    void* manager = *(void* const*)((const char*)info.m_pEvent + 0x28);
    sub_08f9c80(entry, body, self, other, manager);
}

// @func 0x008f9ef0
void sub_08f9ef0(Unk_14e7bd0* entry, RigidBody* body)
{
    RigidBody* platform = Platform(body);
    if (!platform)
        return;
    const Unk_Vec4 current = sub_0a6c600(platform);
    if (entry->field_20[0] != __FLT_MAX__) {
        Unk_Vec4 linear = sub_0909b20(body);
        linear.m = _mm_add_ps(_mm_sub_ps(linear.m, entry->field_20), current.m);
        const Unk_Vec4 angular = sub_0909ab0(body);
        sub_0909b90(body, &linear, &angular);
    }
    entry->field_20 = current.m;
}

// D1 and D0, first two slots of vt_014e7bd0.
// @func 0x008f9f90
void sub_08f9f90(Unk_14e7bd0*) {}

// @func 0x008f9fa0
void sub_08f9fa0(Unk_14e7bd0* entry)
{
    ::operator delete(entry);
}
