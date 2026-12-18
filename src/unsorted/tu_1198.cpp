// TU 1198, 0xa6c090..0xa6cd08, 26 functions. Reconstruction by phys1.
// No source path string. Between havok-cast-filter.cpp and the group filter
// in ndlib/ndphys [I]. Game-side rigid body queries and motion conversions.
//
// The low two bits at entity +0x18 select the game owner. Tag 1 uses the
// game body itself, tag 2 the jointed body returned by sub_08da690. The
// latter has a process handle at +0x30 and arrays with different strides
// at +0x58 (body, 0x60) and +0x60 (record of unresolved type, 0x50).
#include "unk/nd-tu-statics.h"
#include "unk/ndphys.h"
#include "unk/process.h"
#include "unk/mat33.h"

// @func 0x00a6c090 sym=_ZL11sub_0a6c090PcmPKcz
// @func 0x00a6c150 sym=_ZL11sub_0a6c150PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a6c090, sub_0a6c150)

// Inferred accessors for fields outside the partial shared declarations.
template<class T> static inline T ReadAt(const void* p, size_t offset)
{
    T value;
    __builtin_memcpy(&value, (const uint8_t*)p + offset, sizeof(value));
    return value;
}

static inline Unk_HkRigidBody* Entity(const RigidBody* body)
{
    return ((const Unk_RigidBodyData*)body)->m_pHkBody;
}

static inline uint64_t Tag(const Unk_HkRigidBody* e)
{
    return ReadAt<uint64_t>(e, 0x18);
}

// @func 0x00a6c270
RigidBody* sub_0a6c270(RigidBody* body)
{
    Unk_HkRigidBody* e = Entity(body);
    return e && (Tag(e) & 3) == 1 ? body : NULL;
}

// @func 0x00a6c290
RigidBody* sub_0a6c290(RigidBody* body)
{
    Unk_HkRigidBody* e = Entity(body);
    return e && (Tag(e) & 3) == 1 ? body : NULL;
}

// @func 0x00a6c2b0
bool sub_0a6c2b0(const RigidBody* body)
{
    Unk_HkRigidBody* e = Entity(body);
    return e && ReadAt<void*>(e, 0x10);
}

static inline const Unk_ProcessHandle* OwnerHandle(const RigidBody* body)
{
    Unk_HkRigidBody* e = Entity(body);
    if (!e)
        return NULL;
    switch (ReadAt<uint32_t>(e, 0x18) & 3) {
    case 1:
        return (const Unk_ProcessHandle*)((const uint8_t*)body + 0x88);
    case 2:
        if (Unk_ContactListener* joint = sub_08da690(e))
            return (const Unk_ProcessHandle*)((uint8_t*)joint + 0x30);
    }
    return NULL;
}

// @func 0x00a6c2d0
Process* sub_0a6c2d0(const RigidBody* body)
{
    const Unk_ProcessHandle* h = OwnerHandle(body);
    return h ? Unk_ProcessFromHandle(*h) : NULL;
}

// @func 0x00a6c3a0
Unk_ProcessHandle sub_0a6c3a0(const RigidBody* body)
{
    const Unk_ProcessHandle* h = OwnerHandle(body);
    if (h)
        return {h->m_pRec, h->m_id};
    return {};
}

static inline RigidBody* LookupBody(Unk_HkRigidBody* e)
{
    if (!e)
        return NULL;
    uint64_t tag = Tag(e);
    if ((tag & 3) == 1)
        return sub_0904fa0(e);
    if ((tag & 3) == 2) {
        Unk_ContactListener* joint = sub_08da690(e);
        if (joint) {
            uint8_t* base = ReadAt<uint8_t*>(joint, 0x58);
            if (base)
                return (RigidBody*)(base + ((tag >> 18) & 255) * 0x60);
        }
    }
    return NULL;
}

// @func 0x00a6c400
RigidBody* sub_0a6c400(void* entity)
{
    return LookupBody((Unk_HkRigidBody*)entity);
}

// @func 0x00a6c460
RigidBody* sub_0a6c460(Unk_HkRigidBody* entity)
{
    return LookupBody(entity);
}

// UNRESOLVED: sole caller at 0x7dfc1c supplies a pointer and tests al.
// @func 0x00a6c4c0
bool sub_0a6c4c0(const void*)
{
    return false;
}

// @func 0x00a6c4d0
void* sub_0a6c4d0(const RigidBody* body)
{
    Unk_HkRigidBody* e = Entity(body);
    if (!e)
        return NULL;
    if ((Tag(e) & 3) == 1) {
        uint32_t flags = ReadAt<uint32_t>(body, 0xac);
        if ((flags & 0xe000) == 0x6000) {
            if (void* p = ReadAt<void*>(body, 0xe8))
                return ReadAt<void*>(p, 0);
        }
        if ((flags & 0xc000) == 0x4000)
            return NULL;
        if (void* p = ReadAt<void*>(body, 0xe8))
            if (void* q = ReadAt<void*>(p, 0x30))
                return ReadAt<void*>(q, 0x18);
        return NULL;
    }
    Unk_ContactListener* joint = sub_08da690(e);
    if (!joint)
        return NULL;
    uint32_t i = GetBodyIndex(joint, Entity(body));
    uint8_t* base = ReadAt<uint8_t*>(joint, 0x60);
    return base ? base + size_t(i) * 0x50 : NULL;
}

// @func 0x00a6c590
void sub_0a6c590(RigidBody* body, uint32_t value)
{
    uint8_t& old = ((uint8_t*)body)[0x57];
    if (old != value) {
        if (body->m_handleIndex)
            sub_09039c0(body->m_handleIndex, old, (uint8_t)value);
        old = (uint8_t)value;
    }
}

// @func 0x00a6c5d0
uint32_t sub_0a6c5d0(const RigidBody* body)
{
    if (!Entity(body))
        return 0;
    sub_08e4320();
    Unk_HkRigidBody* e = Entity(body);
    sub_08e43c0();
    return e->m_collidable.m_filterInfo & 63;
}

// @func 0x00a6c600
Unk_Vec4 sub_0a6c600(const RigidBody* body)
{
    if (!Entity(body))
        return _mm_setzero_ps();
    sub_08e4320();
    Unk_HkRigidBody* e = Entity(body);
    __m128 r;   // [V 0xa6c66c] frame order: r above velocity above position
    __m128 velocity = ReadAt<__m128>(e, 0x230);
    __m128 position = e->field_1a0;
    sub_08e43c0();

    const Unk_HavokWorldSpace& ws = g_16982c0.m_ws;
    sub_0e24c70(&velocity, &ws.m_qTrans.m_rotation, &velocity);
    velocity = _mm_add_ps(velocity, ws.field_60);
    sub_0e24c70(&r, &ws.m_qTrans.m_rotation, &position);
    __m128 w = ws.field_70;
    __m128 cross = _mm_sub_ps(_mm_mul_ps(_mm_permute_ps(w, 0xc9), _mm_permute_ps(r, 0xd2)),
                              _mm_mul_ps(_mm_permute_ps(w, 0xd2), _mm_permute_ps(r, 0xc9)));
    return _mm_add_ps(cross, velocity);
}

// @func 0x00a6c6e0
Unk_Vec4 sub_0a6c6e0(const RigidBody* body)
{
    if (!Entity(body))
        return _mm_setzero_ps();
    sub_08e4320();
    __m128 velocity = ReadAt<__m128>(Entity(body), 0x240);
    sub_08e43c0();
    const Unk_HavokWorldSpace& ws = g_16982c0.m_ws;
    sub_0e24c70(&velocity, &ws.m_qTrans.m_rotation, &velocity);
    return _mm_add_ps(velocity, ws.field_70);
}

// @func 0x00a6c750
void sub_0a6c750(RigidBody* body)
{
    if (!g_1524c08[9]) {
        Unk_PhysFx* fx = ReadAt<Unk_PhysFx*>(body, 0x48);
        if (fx && Entity(body))
            sub_0931970(fx);
    }
}

// @func 0x00a6c780
void* sub_0a6c780(const RigidBody* body)
{
    Unk_HkRigidBody* e = Entity(body);
    return e && ReadAt<void*>(e, 0x10) ? (uint8_t*)e + 0x1b0 : NULL;
}

// @func 0x00a6c7a0
void sub_0a6c7a0(RigidBody* body, const RigidBody* other)
{
    Unk_HkRigidBody* e = Entity(body);
    if (e && uint8_t(ReadAt<uint8_t>(e, 0x15c) | 1) != 5)
        *(void**)((uint8_t*)e + 0x278) = other ? sub_0a6c780(other) : NULL;
}

// INFERRED: no caller. Transpose the three input axes, dropping their fourth
// components and filling the last row with the homogeneous identity row.
// @func 0x00a6c7f0
Unk_Mat44 sub_0a6c7f0(const Unk_Mat34& input)
{
    Unk_Mat44 result;
    for (int i = 0; i < 3; ++i)
        result.row[i] = _mm_setr_ps(input.m[0][i], input.m[1][i], input.m[2][i], 0);
    result.row[3] = _mm_setr_ps(0, 0, 0, 1);
    return result;
}

// Motion vtable slots +0x30/+0x38 and +0x50/+0x58 fill a local or
// world-space tensor respectively [I: paired local and world getters].
static inline void MotionMatrix(void* motion, size_t slot, __m128* columns)
{
    typedef void (*GetMatrix)(void*, __m128*);
    ReadAt<GetMatrix>(ReadAt<void*>(motion, 0), slot)(motion, columns);
}

static inline Unk_Mat33 ToGameSpace(__m128* columns)
{
    __m128 rotation[3];
    // Relocation 0x1512ea8 points to g_16982c0.
    sub_0e20300(rotation, &g_16982c0.m_ws.m_qTrans.m_rotation);
    sub_0e1e900(columns, rotation);
    Unk_Mat33 m;
    for (int row = 0; row < 3; ++row)
        for (int col = 0; col < 3; ++col)
            m.m[row][col] = columns[col][row];
    return m;
}

// @func 0x00a6c8e0
Unk_Mat33 sub_0a6c8e0(RigidBody* body)
{
    if (!Entity(body)) {
        Unk_Mat33 identity;
        sub_0c73470(&identity);
        return identity;
    }
    __m128 columns[3];
    if (sub_0f6d530((uint8_t*)Entity(body) + 0x150) > 0) {
        MotionMatrix((uint8_t*)Entity(body) + 0x150, 0x38, columns);
    } else if (sub_0f6b370(Entity(body))) {
        MotionMatrix(sub_0f6b370(Entity(body)), 0x30, columns);
        sub_0e1e900(columns, (const __m128*)((uint8_t*)Entity(body) + 0x170));
    } else {
        __builtin_memcpy(columns, g_1c06690 + 0x1a, sizeof(columns));
    }
    return ToGameSpace(columns);
}

// INFERRED: mass, not its reciprocal. The helper divides a constant
// by motion +0xdc, whereas sub_0a6cba0 below reads that field directly.
// @func 0x00a6ca20
float sub_0a6ca20(RigidBody* body)
{
    if (!Entity(body))
        return 0;
    float mass = sub_0f6d530((uint8_t*)Entity(body) + 0x150);
    if (mass > 0)
        return mass;
    if (!sub_0f6b370(Entity(body)))
        return 0;
    return sub_0f6d530(sub_0f6b370(Entity(body)));
}

// INFERRED: inverse inertia. Unlike sub_0a6c8e0, both fallback paths use zeros.
// @func 0x00a6ca80
Unk_Mat33 sub_0a6ca80(RigidBody* body)
{
    Unk_HkRigidBody* e = Entity(body);
    if (!e)
        return {};
    __m128 columns[3];
    if (ReadAt<float>(e, 0x22c) > 0) {
        MotionMatrix((uint8_t*)e + 0x150, 0x58, columns);
    } else if (sub_0f6b370(e)) {
        MotionMatrix(sub_0f6b370(Entity(body)), 0x50, columns);
        sub_0e1e900(columns, (const __m128*)((uint8_t*)Entity(body) + 0x170));
    } else {
        columns[0] = columns[1] = columns[2] = _mm_setzero_ps();
    }
    return ToGameSpace(columns);
}

// @func 0x00a6cba0
float sub_0a6cba0(RigidBody* body)
{
    Unk_HkRigidBody* e = Entity(body);
    if (!e)
        return 0;
    float value = ReadAt<float>(e, 0x22c);
    if (value != 0) // unordered also returns the original value
        return value;
    if (sub_0f6b370(e)) {
        float other = ReadAt<float>(sub_0f6b370(Entity(body)), 0xdc);
        if (other > 0)
            return other;
    }
    return 0;
}

// @func 0x00a6cc00
void sub_0a6cc00(RigidBody* body, uint8_t value)
{
    uint8_t& flags = ((Unk_RigidBodyData*)body)->field_56;
    flags = (flags & 0xfe) | value;
}

static inline Unk_Vec4 CenterAt(const RigidBody* body, const Locator& loc)
{
    Unk_HkRigidBody* e = Entity(body);
    __m128 pos = loc.m_pos.m;
    if (e)
        pos = _mm_add_ps(pos, UnkQ_Rotate(loc.m_rot.m, ReadAt<__m128>(e, 0x1f0)));
    return pos;
}

// @func 0x00a6cc10
Unk_Vec4 sub_0a6cc10(const RigidBody* body)
{
    return CenterAt(body, body->m_loc);
}

// @func 0x00a6cc90
Unk_Vec4 sub_0a6cc90(const RigidBody* body, const Locator& loc)
{
    return CenterAt(body, loc);
}
