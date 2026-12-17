// TU 950, 0x0928b80..0x0929d39, 18 functions. Reconstruction by phys8.
// No source path string. Between rigid-body-tracker.cpp and cloth-body-simulate.cpp.
// INFERRED: gamelib/ndphys, from the ray and sphere job callers in TU 958.
// Rays have a key per level. Sphere casts pass only a single child key.
// A type-0x11 shape can supply per-key user data, including a zero value.
// The stack buffers imply a maximum of eight levels. No depth check in the image.
#include "unk/ndphys.h"
#include "unk/process.h"
#include "unk/startup.h"
#include "unk/simd-vec.h"

typedef uint32_t U32;
typedef uint64_t U64;
typedef Unk_HkShape Shape;
typedef Unk_HkShapeContainer Container;
typedef Unk_958RayHit Ray;
typedef Unk_950SphereHit Sphere;

template<class T>
static inline T Read950(const void* base, size_t offset)
{
    T value;
    __builtin_memcpy(&value, (const uint8_t*)base + offset, sizeof(value));
    return value;
}

template<class Fn>
static inline Fn ShapeSlot(const Shape* shape, size_t offset)
{
    return Read950<Fn>(Read950<const void*>(shape, 0), offset);
}

static inline const Container* GetContainer(const Shape* shape)
{
    typedef const Container* (*Slot)(const Shape*);
    return ShapeSlot<Slot>(shape, 0x78)(shape);
}

static inline const Shape* RootShape(const Unk_HkCollidable* c)
{
    return static_cast<const Shape*>(c->m_shape);
}

static inline const Container* FindMesh(const Ray* hit, U32* level, uint8_t buffers[][512])
{
    if (!hit->collidable)
        return NULL;
    const Shape* shape = RootShape(hit->collidable);
    for (U32 i = 0; shape; ++i) {
        if (shape->m_type == 0x11) {
            *level = i;
            return GetContainer(shape);
        }
        if (hit->keys[i] == ~0u || !GetContainer(shape))
            break;
        shape = GetContainer(shape)->vf_30(hit->keys[i], buffers[i]);
    }
    return NULL;
}

// @func 0x00928b80
const Container* sub_0928b80(const Ray* hit, U32* level)
{
    alignas(16) uint8_t buffers[8][512];
    return FindMesh(hit, level, buffers);
}

// @func 0x00928c40
const Container* sub_0928c40(const Sphere* hit)
{
    if (!hit->collidable)
        return NULL;
    const Shape* shape = RootShape(hit->collidable);
    return shape->m_type == 0x11 ? GetContainer(shape) : NULL;
}

// @func 0x00928c60
bool sub_0928c60(const Shape* shape, U64* out)
{
    if ((shape->m_type == 0x11 && shape->field_2e) || !shape->m_userData)
        return false;
    *out = shape->m_userData;
    return true;
}

static inline U64 MeshUserData(const Shape* shape, U32 key)
{
    if (!shape->field_2e)
        return shape->m_userData;
    U32 index = sub_0fa5500(shape, key);
    return shape->m_pKeyUserData[index];
}

// @func 0x00928c90
bool sub_0928c90(const Shape* shape, U32 key, U64* out)
{
    alignas(16) uint8_t buffer[512];
    if (shape->m_type != 0x11 && !shape->m_userData) {
        if (key == ~0u || !GetContainer(shape))
            return false;
        shape = GetContainer(shape)->vf_30(key, buffer);
        if (!shape)
            return false;
        key = ~0u;
    }
    if (shape->m_type == 0x11)
        *out = MeshUserData(shape, key);
    else if (shape->m_userData)
        *out = shape->m_userData;
    else
        return false;
    return true;
}

// @func 0x00928d60
bool sub_0928d60(const Ray* hit, U64* out)
{
    if (!hit->collidable)
        return false;
    alignas(16) uint8_t buffers[8][512];
    const Shape* shape = RootShape(hit->collidable);
    for (U32 i = 0; shape; ++i) {
        U32 key = hit->keys[i];
        if (shape->m_type == 0x11) {
            *out = MeshUserData(shape, key);
            return true;
        }
        if (shape->m_userData) {
            *out = shape->m_userData;
            return true;
        }
        if (key == ~0u || !GetContainer(shape))
            break;
        shape = GetContainer(shape)->vf_30(hit->keys[i], buffers[i]);
    }
    return false;
}

// @func 0x00928e30
bool sub_0928e30(const Shape* shape, U32 key, U64* out)
{
    return sub_0928c90(shape, key, out);
}

// @func 0x00928e40
bool sub_0928e40(const Ray* hit, U32* out)
{
    sub_08e4320();
    const Unk_HkCollidable* c = hit->collidable;
    if (c) {
        U32 root = c->GetOwner()->m_collidable.m_filterInfo;
        *out = root;
        alignas(16) uint8_t buffers[8][512];
        const Shape* shape = RootShape(c);
        for (U32 i = 0; shape; ++i) {
            U32 key = hit->keys[i];
            if (const Container* container = GetContainer(shape)) {
                U32 child = container->vf_28(key);
                U32 layer = child & 63;
                U32 id = (child >> 6) & 127;
                U32 reject = (child >> 13) & 127;
                if (!layer) layer = root & 63;
                if (!id) id = (root >> 6) & 127;
                if (!reject) reject = (root >> 13) & 127;
                *out = (root & 0xfff00000) | layer | (id << 6) | (reject << 13);
                break;
            }
            // The original repeats the virtual query despite the preceding null result.
            if (hit->keys[i] == ~0u || !GetContainer(shape))
                break;
            shape = GetContainer(shape)->vf_30(hit->keys[i], buffers[i]);
        }
    }
    sub_08e43c0();
    return c != NULL;
}

// @func 0x00928fc0
void sub_0928fc0(const Unk_HkCollidable* c, Unk_ProbeHitObject* hit)
{
    Unk_HkRigidBody* entity = c->GetRigidBody();
    if (!entity)
        return;
    RigidBody* body = sub_0904fa0(entity);
    Unk_ContactListener* listener = sub_08da690(entity);
    if (!body && !listener)
        return;
    const uint8_t* owner = body ? (const uint8_t*)body + 0x88 : (const uint8_t*)listener + 0x30;
    Unk_ProcessHandleRec* rec = Read950<Unk_ProcessHandleRec*>(owner, 0);
    U32 pid = Read950<U32>(owner, 8);
    // The local handle overlay actually stores two pointers. Invalidation clears
    // the game body only. The physics entity remains available at +0x18.
    __builtin_memcpy((uint8_t*)hit + 0x18, &entity, sizeof(entity));
    hit->m_hBody.m_pBody = body;
    hit->m_rec = rec;
    hit->m_pid = pid;
    if (!rec || !pid || !rec->m_pProcess || rec->m_pProcess->field_8c != pid) {
        hit->m_hBody.m_pBody = NULL;
        hit->m_rec = NULL;
        hit->m_pid = 0;
    }
}

// @func 0x00929070
U64 sub_0929070(const Unk_HkRigidBody* entity, U32 key)
{
    U64 value = 0;
    sub_0928c90(RootShape(&entity->m_collidable), key, &value);
    return value;
}

// The two triangle readers compose the body and world transforms, then use a
// different rotation formula on each vertex. Keep the 0x09 shuffle's w lane.
static inline __m128 Cross950(__m128 a, __m128 b)
{
    return _mm_sub_ps(_mm_mul_ps(_mm_permute_ps(a, 0xc9), _mm_permute_ps(b, 0xd2)),
                      _mm_mul_ps(_mm_permute_ps(a, 0xd2), _mm_permute_ps(b, 0xc9)));
}

static inline __m128 TransformVertex(__m128 q, __m128 t, __m128 p)
{
    __m128 u = _mm_sub_ps(_mm_mul_ps(q, _mm_permute_ps(p, 9)), _mm_mul_ps(_mm_permute_ps(q, 9), p));
    __m128 v = _mm_permute_ps(u, 9);
    __m128 w = _mm_sub_ps(_mm_mul_ps(q, _mm_permute_ps(v, 9)), _mm_permute_ps(_mm_mul_ps(q, u), 9));
    __m128 delta = _mm_add_ps(_mm_mul_ps(UnkV_Splat3(q), v), _mm_permute_ps(w, 9));
    return _mm_add_ps(t, _mm_add_ps(p, _mm_add_ps(delta, delta)));
}

static inline bool CopyTriangle(const Shape* child, const Unk_HkCollidable* c, Unk_Vec4* out)
{
    __m128 t = _mm_setzero_ps();
    __m128 q = _mm_setr_ps(0, 0, 0, 1);
    if (const Unk_HkRigidBody* body = c->GetRigidBody()) {
        const Unk_HkQTransform& ws = g_16982c0.m_ws.m_qTrans;
        __m128 a = ws.m_rotation;
        __m128 b = Read950<__m128>(body, 0x1e0);
        __m128 p = body->field_1a0;
        __m128 coeff = _mm_add_ps(_mm_xor_ps(g_1c06690[0x10], _mm_set1_ps(-0.0f)),
                                  UnkV_Splat3(_mm_mul_ps(a, a)));
        __m128 r = _mm_add_ps(_mm_mul_ps(a, _mm_dp_ps(a, p, 0x7f)), _mm_mul_ps(p, coeff));
        r = _mm_add_ps(_mm_mul_ps(UnkV_Splat3(a), Cross950(a, p)), r);
        t = _mm_add_ps(_mm_add_ps(r, r), ws.m_translation);
        __m128 xyz = _mm_add_ps(_mm_mul_ps(b, UnkV_Splat3(a)), Cross950(a, b));
        xyz = _mm_add_ps(_mm_mul_ps(UnkV_Splat3(b), a), xyz);
        __m128 w = _mm_sub_ps(UnkV_Splat3(_mm_mul_ps(b, a)), _mm_dp_ps(a, b, 0x7f));
        q = _mm_blend_ps(xyz, w, 8);
    }
    const Unk_HkTriangleShape* tri = reinterpret_cast<const Unk_HkTriangleShape*>(child);
    for (U32 i = 0; i < 3; ++i)
        out[i].m = TransformVertex(q, t, tri->m_vertices[i]);
    return true;
}

// @func 0x009290a0
bool sub_09290a0(const Sphere* hit, Unk_Vec4* triangle)
{
    if (!hit->collidable)
        return false;
    const Shape* shape = RootShape(hit->collidable);
    if (shape->m_type != 0x11)
        return false;
    const Container* mesh = GetContainer(shape);
    if (!mesh || hit->key == ~0u)
        return false;
    alignas(16) uint8_t buffer[512];
    const Shape* child = mesh->vf_30(hit->key, buffer);
    return child && CopyTriangle(child, hit->collidable, triangle);
}

// @func 0x00929330
bool sub_0929330(const Ray* hit, Unk_Vec4* triangle)
{
    U32 depth;
    alignas(16) uint8_t buffers[8][512];
    const Container* mesh = FindMesh(hit, &depth, buffers);
    if (!mesh || hit->keys[depth] == ~0u)
        return false;
    const Shape* child = mesh->vf_30(hit->keys[depth], buffers[0]);
    return child && CopyTriangle(child, hit->collidable, triangle);
}


static inline void WorldTransform(const Unk_HkRigidBody* entity, Unk_HkTransform& out)
{
    __builtin_memcpy(&out, (const uint8_t*)entity + 0x170, sizeof(out));
    const Unk_HkQTransform& ws = g_16982c0.m_ws.m_qTrans;
    Unk_HkTransform world;
    world.m_translation = ws.m_translation;
    sub_0e20300(world.m_col, &ws.m_rotation);
    out.sub_0e20990(world, out);
}


// @func 0x00929630
bool sub_0929630(const Unk_HkRigidBody* entity, const Unk_Vec4* center, Unk_Vec4* out, float radius)
{
    const Unk_Vec4 saved = *center;
    sub_08e4320();
    Unk_HkTransform transform;
    WorldTransform(entity, transform);
    const Unk_Vec4 p = saved;
    Unk_950Contact hit;
    bool ok = sub_0929830(RootShape(&entity->m_collidable), &transform, &p, &hit, radius);
    sub_08e43c0();
    if (ok)
        out->m = hit.point;
    return ok;
}

// @func 0x00929740
bool sub_0929740(const Unk_HkRigidBody* entity, const Unk_Vec4* center, Unk_950Contact* out, float radius)
{
    sub_08e4320();
    Unk_HkTransform transform;
    WorldTransform(entity, transform);
    const Unk_Vec4 p = *center;
    bool ok = sub_0929830(RootShape(&entity->m_collidable), &transform, &p, out, radius);
    sub_08e43c0();
    return ok;
}

// TU-local stack view of the query collector. Library-owned implementation.
// UNRESOLVED: concrete collector and dispatcher types. +0x30 is the validity test.
struct Unk_950Collector {
    const void* const* vptr;
    U32 field_08;
    U32 pad_0c;
    Unk_950Contact contact;
};
static_assert(offsetof(Unk_950Collector, contact) == 0x10, "contact data");

// @func 0x00929830
bool sub_0929830(const Shape* shape, Unk_HkTransform* transform, const Unk_Vec4* center,
                 Unk_950Contact* out, float radius)
{
    Unk_950Collector collector;
    collector.field_08 = 0x7f7fffee;
    collector.vptr = vt_1504530 + 2;
    typedef void (*Reset)(Unk_950Collector*);
    reinterpret_cast<Reset>(const_cast<void*>(vt_1504530[5]))(&collector);

    sub_08e4320();
    alignas(8) uint8_t sphere[0x28];
    sub_0f45f30(sphere, radius);
    Unk_HkTransform local;
    local.m_col[0] = g_1c06690[0x1a];
    local.m_col[1] = g_1c06690[0x1b];
    local.m_col[2] = g_1c06690[0x1c];
    local.m_translation = center->m;
    Unk_Rec_948ac0 a(sphere, &local);
    sub_0948b50(&a, &local);
    Unk_Rec_948ac0 b(const_cast<Shape*>(shape), transform);
    sub_0948b50(&b, transform);

    const uint8_t* input = Read950<const uint8_t*>(g_16982c0.m_pWorld, 0xb8);
    const uint8_t* dispatcher = Read950<const uint8_t*>(input, 0);
    U32 index = dispatcher[0x2b0 + sphere[0x0c] * 0x23 + shape->m_type];
    typedef void (*Query)(Unk_Rec_948ac0*, Unk_Rec_948ac0*, const void*, Unk_950Collector*);
    Query query = Read950<Query>(dispatcher, 0xc58 + index * 0x28);
    query(&a, &b, input, &collector);
    sub_08e43c0();

    if (!Read950<U64>(&collector.contact, 0x20))
        return false;
    __builtin_memcpy(out, &collector.contact, 0x3c);
    return true;
}

// Shape-type dispatch from 0x11452dc. The wrapper case recurses but discards
// the result, returning the original zero (0x929b84..0x929ba5).
// @func 0x00929aa0
float sub_0929aa0(const Shape* shape)
{
    switch (shape->m_type) {
    case 0: case 4:
        return Read950<float>(shape, 0x18) * 0.3f;
    case 1: case 3: case 5: case 10: case 11:
        return Read950<float>(shape, 0x18);
    case 8: {
        typedef U32 (*First)(const Shape*);
        typedef U32 (*Next)(const Shape*, U32);
        typedef const Shape* (*Child)(const Shape*, U32, void*);
        alignas(16) uint8_t buffer[512];
        float result = 100000.0f;
        for (U32 key = ShapeSlot<First>(shape, 0xc0)(shape); key != ~0u;
             key = ShapeSlot<Next>(shape, 0xc8)(shape, key)) {
            const Shape* child = ShapeSlot<Child>(shape, 0xa8)(shape, key, buffer);
            float value = sub_0929aa0(child);
            result = result < value ? result : value;
        }
        return result;
    }
    case 14:
        sub_0929aa0(Read950<const Shape*>(shape, 0x20));
        break;
    }
    return 0.0f;
}

// @func 0x00929bc0
void sub_0929bc0(Unk_HkRigidBody* body)
{
    float radius = sub_0929aa0(RootShape(&body->m_collidable));
    if (radius != 0.0f) {
        float twice = radius + radius;
        float value = 0.032f < twice ? 0.032f : twice;
        __builtin_memcpy((uint8_t*)body + 0x88, &value, sizeof(value));
    }
}

// @func 0x00929c00
void sub_0929c00(Unk_HkRigidBody* entity, Unk_ImpulseRequest* request, const Unk_Vec4* scale)
{
    RigidBody* body = sub_0904fa0(entity);
    Unk_ContactListener* listener = sub_08da690(entity);
    Unk_Vec4 impulse;   // INFERRED: function scope (its slot is not shared with the else branch's locals)
    if (body) {
        __m128 original = request->field_20.m;
        request->field_20.m = _mm_mul_ps(original, scale->m);
        if (!sub_09477b0(reinterpret_cast<Unk_RigidBodyData*>(body), request)) {
            impulse.m = _mm_mul_ps(UnkV_Splat0(original), request->field_10.m);
            sub_090c2c0(body, &request->m_point, &impulse);
        }
    } else if (listener) {
        Unk_Vec4 point = request->m_point;
        Unk_Vec4 impulse2(_mm_mul_ps(request->field_20.m, request->field_10.m));
        sub_08d5100(listener, entity, &point, &impulse2);
    }
}

// @func 0x00929cc0
bool sub_0929cc0(const Unk_HkCollidable* c)
{
    Unk_AllocContext context = { Read950<U32>(&g_16982c0, 0x40) };
    Unk_Allocator* heap = sub_0c7d170(&context);
    typedef bool (*Contains)(Unk_Allocator*, const void*);
    Contains contains = reinterpret_cast<Contains>(heap->vtbl->slot_50[4]);
    if (contains(heap, c) && c->m_shape)
        return true;
    Unk_HkRigidBody* entity = c->GetRigidBody();
    if (!entity)
        return false;
    RigidBody* body = sub_0904fa0(entity);
    Unk_ContactListener* listener = sub_08da690(entity);
    return body || listener;
}
