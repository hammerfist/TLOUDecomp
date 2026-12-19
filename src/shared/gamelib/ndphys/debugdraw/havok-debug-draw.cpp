// shared/src/gamelib/ndphys/debugdraw/havok-debug-draw.cpp
// TU 966, 0x948b60..0x94a151, 35 functions. Path and HavokDebugDrawBackground
// evidenced by the assertion at 0x949e51. Other roles are INFERRED.
// Geometry is cached by frame stamp and transform. An unchanged transform
// reuses the triangle positions and normals but still refreshes colours and
// winding. Several debug entry points in this build are just a return.
#include "unk/ndphys.h"
#include "unk/process.h"
#include "unk/render.h"
#include "unk/corelib-memory.h"
#include "unk/common-audio.h"
#include "unk/assert.h"
#include "../../../corelib/memory/allocator-pool.h"

// Byte views for fields outside the declared portions of game objects.
template<typename T>
static inline T Read966(const void* p, size_t offset)
{
    T result;
    __builtin_memcpy(&result, (const uint8_t*)p + offset, sizeof(T));
    return result;
}

struct Unk_966Triangle {
    int32_t index[3];
    uint32_t material;
};
template<class T>
struct Unk_966Array {
    T* data;
    uint32_t count;
    int32_t capacity;
};
struct Unk_966Geometry {
    Unk_966Array<__m128> vertices;
    Unk_966Array<Unk_966Triangle> triangles;
};
struct Unk_966Vertex {
    float xyz[3];
    uint32_t rgba;
};
struct Unk_966Cache {
    Unk_966Geometry* geometry;
    int64_t frame;
    Unk_HkTransform transform;
    Unk_966Vertex* vertices;
    uint32_t* indices;
    uint32_t triangles, count;
    __m128* normals;
};
struct Unk_966Options {
    uint64_t mask, value;
    uint8_t field_10, field_11;
};
static_assert(sizeof(Unk_966Geometry) == 0x20, "two arrays");
static_assert(sizeof(Unk_966Cache) == 0x70, "cache allocation");
static_assert(offsetof(Unk_966Cache, normals) == 0x68, "normal array");

static inline __m128 Intensity(__m128 normal, __m128 direction)
{
    // Q14: the original adds the swapped pair first (UnkV_Dot3P).
    __m128 d = _mm_xor_ps(UnkV_Dot3P(normal, direction), _mm_set1_ps(-0.0f));
    d = _mm_add_ps(_mm_max_ps(d, _mm_setzero_ps()), _mm_setr_ps(.1f, .1f, .1f, 1));
    return _mm_min_ps(d, _mm_set1_ps(1));
}

// @func 0x00948b60
Unk_Vec4 sub_0948b60(const Unk_Vec4& direction, const Unk_Vec4& normal)
{
    return Intensity(normal.m, direction.m);
}

static inline __m128 Shade(__m128 p, __m128 n, bool selected, __m128 direction,
                           __m128 eye, bool* reverse)
{
    *reverse = _mm_movemask_ps(UnkV_Dot3(_mm_sub_ps(eye, p), n)) != 0;
    if (*reverse)
        n = _mm_xor_ps(n, _mm_set1_ps(-0.0f));
    __m128 colour = *reverse ? _mm_setr_ps(.6f, .3f, .3f, 1) : _mm_setr_ps(.4f, .4f, .6f, 1);
    if (selected)
        colour = _mm_setr_ps(.6f, .6f, 0, 1);
    return _mm_mul_ps(Intensity(n, direction), colour);
}

// @func 0x00948bb0
Unk_Vec4 sub_0948bb0(const Unk_Vec4& p, const Unk_Vec4& n, bool selected,
                     const Unk_Vec4& direction, const Unk_Vec4& eye, bool* reverse)
{
    return Shade(p.m, n.m, selected, direction.m, eye.m, reverse);
}

// @func 0x00948c60
int32_t sub_0948c60() { return 3; }

// @func 0x00948c70
int32_t sub_0948c70() { return 6; }

// @func 0x00948c80
void sub_0948c80(Unk_966Cache* cache)
{
    cache->geometry = nullptr;
    cache->frame = 0;
    cache->vertices = nullptr;
    cache->indices = nullptr;
}

template<class T>
static inline void ReleaseArray(Unk_966Array<T>& array)
{
    array.count = 0;
    if (array.capacity >= 0)
        g_1c06680.m_vptr->vf_28(&g_1c06680, array.data, uint32_t(array.capacity) * sizeof(T));
    array.data = nullptr;
    array.capacity = int32_t(0x80000000u);
}

static inline void ReleaseGeometry(Unk_966Geometry* geometry)
{
    ReleaseArray(geometry->triangles);
    ReleaseArray(geometry->vertices);
    tls_m018->m_pHeap->BlockFree(geometry, sizeof(*geometry));
}

static inline void UseDebugHeap(Unk_HkHeapAllocator** saved)
{
    sub_0916430(saved, Read966<Unk_HkHeapAllocator*>(tls_m018, 0x60), "", 0, "");
}

// @func 0x00948c90
void sub_0948c90(Unk_966Cache* cache)
{
    if (cache->geometry) {
        Unk_HkHeapAllocator* saved;
        UseDebugHeap(&saved);
        if (cache->geometry)
            ReleaseGeometry(cache->geometry);
        sub_0916470(&saved);
    }
    if (cache->vertices) sub_0c81050(cache->vertices);
    if (cache->indices) sub_0c81050(cache->indices);
    if (cache->normals) sub_0c81050(cache->normals);
}

static inline bool SameXYZ(__m128 a, __m128 b)
{
    return (_mm_movemask_ps(_mm_cmpeq_ps(a,b)) & 7) == 7;
}

// @func 0x00948db0
bool sub_0948db0(const Unk_HkTransform* a, const Unk_HkTransform* b)
{
    return SameXYZ(a->m_col[0], b->m_col[0]) && SameXYZ(a->m_col[1], b->m_col[1]) &&
           SameXYZ(a->m_col[2], b->m_col[2]) && SameXYZ(a->m_translation, b->m_translation);
}

static inline Unk_966Geometry* AllocateGeometry()
{
    auto* g = (Unk_966Geometry*)tls_m018->m_pHeap->BlockAlloc(0x20);
    g->vertices = {nullptr, 0, int32_t(0x80000000u)};
    g->triangles = {nullptr, 0, int32_t(0x80000000u)};
    return g;
}

// @func 0x00948e20
void sub_0948e20(Unk_966Cache* cache, const Unk_HkShape* shape)
{
    Unk_HkHeapAllocator* saved;
    UseDebugHeap(&saved);
    cache->geometry = AllocateGeometry();
    sub_0fa54a0(shape, cache->geometry, 0, 0);
    cache->triangles = cache->geometry->triangles.count;
    cache->count = cache->triangles * 3;
    Unk_AllocContext indexCtx = {8};
    cache->indices = (uint32_t*)sub_0c811e0(size_t(cache->count) * 4, &indexCtx);
    Unk_AllocContext vertexCtx = {8};
    cache->vertices = (Unk_966Vertex*)sub_0c811e0(size_t(cache->count) * 16, &vertexCtx);
    Unk_AllocContext normalCtx = {8};
    cache->normals = (__m128*)sub_0c811e0(size_t(cache->triangles) * 16, &normalCtx);
    // Only the three rotation columns are cleared.
    __builtin_memset(cache->transform.m_col, 0, 0x30);
    sub_0916470(&saved);
}


static inline int64_t FrameStamp()
{
    return Read966<int64_t>(g_1524a70.field_18, 0x30);
}

static inline __m128 Rotate966(const Unk_HkTransform& t, __m128 p)
{
    __m128 xy = _mm_add_ps(_mm_mul_ps(t.m_col[0], UnkV_Splat0(p)),
                           _mm_mul_ps(t.m_col[1], UnkV_Splat1(p)));
    return _mm_add_ps(_mm_mul_ps(t.m_col[2], UnkV_Splat2(p)), xy);
}

static inline __m128 Transform966(const Unk_HkTransform& t, __m128 p)
{
    return _mm_add_ps(t.m_translation, Rotate966(t, p));
}

static inline __m128 TriangleNormal(__m128 a, __m128 b, __m128 c)
{
    const __m128 u = _mm_sub_ps(b, a), v = _mm_sub_ps(c, a);
    const __m128 cross = _mm_sub_ps(_mm_mul_ps(u, _mm_permute_ps(v, 9)),
                                    _mm_mul_ps(_mm_permute_ps(u, 9), v));
    const __m128 n = _mm_permute_ps(cross, 9);
    // No zero-area guard in the image.
    return _mm_mul_ps(n, UnkV_RsqrtNR(UnkV_Dot3(n, n)));
}

static inline uint32_t Pack966(__m128 colour)
{
    colour = _mm_min_ps(_mm_max_ps(colour, _mm_setzero_ps()), _mm_set1_ps(1));
    const __m128i c = _mm_cvttps_epi32(_mm_mul_ps(colour, _mm_set1_ps(255)));
    return uint32_t(_mm_extract_epi32(c, 0)) | (uint32_t(_mm_extract_epi32(c, 1)) << 8) |
           (uint32_t(_mm_extract_epi32(c, 2)) << 16) | (uint32_t(_mm_extract_epi32(c, 3)) << 24);
}

// @func 0x00948f40
bool sub_0948f40(Unk_966Cache* cache, const Unk_HkShape* shape,
                 const Unk_HkTransform* transform, const Unk_966Options* options)
{
    const int64_t frame = FrameStamp();
    if (cache->frame == frame)
        return false;
    cache->frame = frame;
    const auto* camera = (const Unk_RenderCamera*)sub_0aa82a0(0);
    const __m128 eye = _mm_loadu_ps(camera->m_230.m);
    // Preserve the original multiplies by zero, including any non-finite lanes.
    const __m128 zero = _mm_setzero_ps();
    const __m128 direction = _mm_add_ps(_mm_mul_ps(zero, Read966<__m128>(camera, 0x30)),
        _mm_add_ps(_mm_add_ps(_mm_mul_ps(zero, Read966<__m128>(camera, 0)),
                              _mm_mul_ps(zero, Read966<__m128>(camera, 0x10))),
                   Read966<__m128>(camera, 0x20)));

    const bool keyed = shape->field_2e != 0;
    const bool shortKeys = keyed && Read966<uint32_t>(shape, 0x48) != 0;
    const uint64_t* longTable = keyed && !shortKeys ? shape->m_pKeyUserData : nullptr;
    uint64_t surface = keyed ? 0 : shape->m_userData;
    const bool same = sub_0948db0(transform, &cache->transform);
    for (uint32_t i = 0, base = 0; i < cache->triangles; ++i, base += 3) {
        Unk_966Vertex* vertices = cache->vertices + base;
        __m128 a, b, c, normal;
        if (same) {
            a = _mm_setr_ps(vertices->xyz[0], vertices->xyz[1], vertices->xyz[2], vertices->xyz[2]);
            normal = cache->normals[i];
        } else {
            const auto& triangle = cache->geometry->triangles.data[int32_t(i)];
            const auto* points = cache->geometry->vertices.data;
            a = Transform966(*transform, points[triangle.index[0]]);
            b = Transform966(*transform, points[triangle.index[1]]);
            c = Transform966(*transform, points[triangle.index[2]]);
            normal = TriangleNormal(a,b,c);
            cache->normals[i] = normal;
        }
        if (keyed) {
            const uint32_t key = (cache->geometry->triangles.data[int32_t(i)].material >> 8) & 255;
            surface = longTable ? longTable[key] : Read966<const uint32_t*>(shape, 0x40)[key];
        }
        bool reverse;
        const uint32_t colour = Pack966(Shade(a, normal, (surface & options->mask) == options->value,
                                             direction, eye, &reverse));
        if (!same) {
            __builtin_memcpy(vertices[0].xyz, &a, 12);
            __builtin_memcpy(vertices[1].xyz, &b, 12);
            __builtin_memcpy(vertices[2].xyz, &c, 12);
        }
        vertices[0].rgba = vertices[1].rgba = vertices[2].rgba = colour;
        cache->indices[base] = base;
        cache->indices[base+1] = base + 1 + reverse;
        cache->indices[base+2] = base + 1 + !reverse;
    }
    if (!same)
        cache->transform = *transform;
    // The final loop has no observable body in this build.
    if (options->field_11)
        for (uint32_t i = 0; i < cache->triangles; ++i) {}
    return true;
}

// @func 0x00949730
Unk_966Cache* sub_0949730()
{
    Unk_AllocContext ctx = {8};
    auto* cache = (Unk_966Cache*)sub_0c81190(0x70, &ctx);
    sub_0948c80(cache);
    return cache;
}

// @func 0x00949760
void sub_0949760(Unk_966Cache* cache)
{
    sub_0c7cfe0("", 0, "");
    Unk_AllocContext ctx = {8};
    sub_0c7e290(&ctx);
    if (cache) {
        sub_0948c90(cache);
        sub_0c81050(cache);
    }
}

// @func 0x009497b0
bool sub_09497b0(Unk_HkRigidBody* entity)
{
    Unk_ProcessHandle h = {};
    if (const auto* body = (const Unk_RigidBodyData*)sub_0904fa0(entity)) {
        h.m_pRec = body->field_88;
        h.m_id = body->field_90;
    } else if (const auto* listener = sub_08da690(entity)) {
        h = Read966<Unk_ProcessHandle>(listener, 0x30);
    }
    Process* process = Unk_ProcessFromHandle(h.m_pRec, h.m_id);
    StringIdSelection* selection = sub_0a73e90();
    return sub_001b080(selection, process ? process->m_pHandle : nullptr,
                      process ? process->field_8c : 0);
}

// @func 0x00949890
void sub_0949890()
{
    if (FrameStamp() != g_16e278c) {
        sub_0c84610(6);
        sub_0c84a70("Out memory drawing shape collision! Try reducing Debug Draw Distance.\n");
        g_16e278c = int32_t(FrameStamp());
    }
}

static inline __m128 ShapeSphere(const Unk_HkShape* shape, const Unk_HkTransform& transform)
{
    Unk_HkAabb box;
    typedef void (*Bounds)(const Unk_HkShape*, const __m128*, float, Unk_HkAabb*);
    auto slots = Read966<const Bounds*>(shape, 0);
    slots[5](shape, &g_1c06690[0x1a], 0.0f, &box);
    __m128 centre = _mm_mul_ps(g_1c06690[0x10], _mm_add_ps(box.m_min, box.m_max));
    __m128 half = _mm_mul_ps(g_1c06690[0x10], _mm_sub_ps(box.m_max, box.m_min));
    __m128 squared = _mm_dp_ps(half, half, 0x7f);
    __m128 r = _mm_rsqrt_ps(squared);
    __m128 t = _mm_sub_ps(_mm_set1_ps(3), _mm_mul_ps(r, _mm_mul_ps(squared, r)));
    t = _mm_mul_ps(_mm_mul_ps(r, _mm_set1_ps(.5f)), t);
    __m128 radius = _mm_andnot_ps(_mm_cmple_ps(squared, _mm_setzero_ps()), _mm_mul_ps(squared, t));
    return _mm_blend_ps(Transform966(transform, centre), radius, 8);
}

// @func 0x009498e0
void sub_09498e0(const Unk_HkShape* shape, const Unk_HkTransform* transform,
                 const Unk_966Options* options, Unk_966Cache** slot)
{
    const auto* cam = (const Unk_RenderCamera*)sub_0aa82a0(0);
    const Unk_Vec4 range(_mm_blend_ps(_mm_set1_ps(Read966<float>(&g_16982c0, 0xaac)),
                                      _mm_loadu_ps(cam->m_230.m), 7));
    const Unk_Vec4 sphere(ShapeSphere(shape, *transform));
    Unk_Vec4f bounds;
    _mm_storeu_ps(bounds.m, sphere.m);
    if (!sub_0c743f0(range, sphere) || !sub_0aaa8a0(cam, &bounds))
        return;

    Unk_HkHeapAllocator* saved;
    UseDebugHeap(&saved);
    Unk_966Cache* cache = slot ? *slot : nullptr;
    if (slot && !cache) {
        cache = sub_0949730();
        sub_0948e20(cache, shape);
        *slot = cache;
    }
    if (!cache || !sub_0948f40(cache, shape, transform, options)) {
        auto* geometry = cache ? cache->geometry : nullptr;
        if (!geometry) {
            geometry = AllocateGeometry();
            sub_0fa54a0(shape, geometry, 0, 0);
        }
        if (cache)
            cache->geometry = geometry;
        // Both field_2e paths count triangles without emitting primitives.
        if (shape->field_2e) {
            for (uint32_t i = 0; i < geometry->triangles.count; ++i) {}
        } else {
            for (uint32_t i = 0; i < geometry->triangles.count; ++i) {}
        }
        if (!cache)
            ReleaseGeometry(geometry);
    }
    sub_0916470(&saved);
}


static inline Unk_HkTransform GameTransform(__m128 q, __m128 position)
{
    const __m128 twice = _mm_add_ps(q, q);
    const __m128 yzx = _mm_permute_ps(q, 9);
    const __m128 zxy = _mm_permute_ps(q, 0x12);
    const __m128 square = _mm_mul_ps(q, twice);
    const __m128 twiceW = UnkV_Splat3(twice);
    const __m128 zero = _mm_setzero_ps();
    __m128 diag = _mm_sub_ps(_mm_set1_ps(1), _mm_permute_ps(square, 9));
    diag = _mm_sub_ps(diag, _mm_permute_ps(square, 0x12));
    __m128 plus = _mm_add_ps(_mm_mul_ps(zxy, twice), _mm_mul_ps(yzx, twiceW));
    __m128 minus = _mm_sub_ps(_mm_mul_ps(yzx, twice), _mm_mul_ps(zxy, twiceW));
    diag = _mm_blend_ps(diag, zero, 8);
    plus = _mm_blend_ps(plus, zero, 8);
    minus = _mm_blend_ps(minus, zero, 8);
    Unk_HkTransform t;
    t.m_col[0] = _mm_blend_ps(_mm_blend_ps(plus, diag, 1), minus, 4);
    t.m_col[1] = _mm_blend_ps(_mm_blend_ps(diag, minus, 1), plus, 4);
    t.m_col[2] = _mm_blend_ps(_mm_blend_ps(minus, plus, 1), diag, 4);
    t.m_translation = _mm_blend_ps(position, _mm_set1_ps(1), 8);
    return t;
}

static inline Unk_Allocator_14f44d8* DebugAllocator()
{
    Unk_AllocContext ctx = {0x17};
    return (Unk_Allocator_14f44d8*)sub_0c7d170(&ctx);
}

// @func 0x00949c60
void HavokDebugDrawBackground(Unk_HavokBackgroundData* background, const Unk_966Options* options)
{
    const bool saved = DebugAllocator()->field_40;
    DebugAllocator()->sub_0c7e5f0(false);
    const auto* body = (const Unk_RigidBodyData*)background->m_pBody;
    const auto* entity = body->m_pHkBody;
    const auto* shape = (const Unk_HkShape*)entity->m_collidable.m_shape;
    Unk_HkTransform t;
    sub_0e20300(t.m_col, (const __m128*)((const uint8_t*)entity + 0x1e0));
    const __m128 offset = Read966<__m128>(entity, 0x1f0);
    t.m_translation = _mm_sub_ps(entity->field_1c0, Rotate966(t, offset));
    __m128 position = t.m_translation, rotation;
    sub_0e22970(&rotation, &t);
    sub_08e2420(&position, &rotation);
    const auto world = GameTransform(rotation, position);
    if (shape->m_type == 0x11) {
        auto slot = (Unk_966Cache**)((uint8_t*)background + 0x40);
        sub_09498e0(shape, &world, options, slot);
    } else {
        RECON_ASSERT(false, "false",
            "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/ndphys/debugdraw/havok-debug-draw.cpp",
            "HavokDebugDrawBackground", 0x217);
    }
    DebugAllocator()->sub_0c7e5f0(saved);
}

// UNRESOLVED: original signatures for the single-ret entries below. Only
// 0x949f00 has a direct caller, which supplies six integer-class arguments.
// @func 0x00949e90
void sub_0949e90() {}

// @func 0x00949ea0
void sub_0949ea0(uint64_t* mask, uint64_t* value)
{
    const uint32_t bit = Read966<uint32_t>(&g_16982c0, 0xaa4);
    const uint32_t type = Read966<uint32_t>(&g_16982c0, 0xaa8);
    uint64_t m = type ? 0xff : 0;
    uint64_t v = uint8_t(type);
    if (bit) {
        const uint64_t flag = uint64_t(1) << (bit & 63);
        m |= flag;
        v |= flag;
    }
    *mask = m;
    *value = (m | v) ? v : 1;
}

// @func 0x00949f00
void sub_0949f00(const void*, const void*, const Unk_Vec4*, const Unk_966Options*, uint32_t, uint32_t) {}

// @func 0x00949f10
void sub_0949f10() {}

// @func 0x00949f20
void sub_0949f20() {}

// @func 0x00949f30
void sub_0949f30(const Unk_Vec4* data)
{
    const auto* camera = (const Unk_RenderCamera*)sub_0aa82a0(0);
    const __m128 b = _mm_loadu_ps(camera->m_220.m), a = data[1].m;
    const __m128 cross = _mm_sub_ps(_mm_mul_ps(_mm_permute_ps(a, 0xc9), _mm_permute_ps(b, 0xd2)),
                                    _mm_mul_ps(_mm_permute_ps(a, 0xd2), _mm_permute_ps(b, 0xc9)));
    const __m128 negative = _mm_sub_ps(_mm_setzero_ps(), _mm_dp_ps(cross, cross, 0x7f));
    if (!_mm_movemask_ps(_mm_cmplt_ps(negative, _mm_setzero_ps())))
        sub_0aa82a0(0);
}

// @func 0x00949fa0
void sub_0949fa0() {}

// @func 0x00949fb0
void sub_0949fb0() {}

// @func 0x00949fc0
void sub_0949fc0() {}

// @func 0x00949fd0
void sub_0949fd0() {}

// @func 0x00949fe0
void sub_0949fe0() {}

// @func 0x00949ff0
void sub_0949ff0() {}

static inline bool DebugBody(const Unk_RigidBodyData* body)
{
    if (!g_16ce948[1])
        return false;
    const void* p = Read966<const void*>(body->m_pHkBody, 0xe8);
    if (!p)
        return false;
    if ((Read966<uint32_t>(body, 0xac) & 0xe000) == 0x6000 && body->m_pNode)
        return true;
    const auto* info = Read966<const uint8_t*>(p, 0x18);
    return Read966<uint32_t>(info, 0x68) != 0 || info[0x23] == 1 || (info[0x20] & 0x10);
}

// @func 0x0094a000
bool sub_094a000(RigidBody* body)
{
    const auto* data = (const Unk_RigidBodyData*)sub_0a6c290(body);
    if (!data)
        return false;
    if (DebugBody(data))
        return true;
    if (Read966<uint8_t>(&g_16982c0, 0x5d7) && (Read966<uint32_t>(data, 0xac) & 0xe000) == 0x4000) {
        if (Read966<uint64_t>(data, 0xe8))
            return true;
    }
    return false;
}

// @func 0x0094a0a0
bool sub_094a0a0(const RigidBody* body)
{
    return DebugBody((const Unk_RigidBodyData*)body);
}

// @func 0x0094a100
void sub_094a100() {}

// @func 0x0094a110
void sub_094a110() {}

// @func 0x0094a120
void sub_094a120() {}

// @func 0x0094a130
void sub_094a130() {}

// @func 0x0094a140
void sub_094a140() {}

// @func 0x0094a150
void sub_094a150() {}
