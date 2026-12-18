// gamelib/ndphys [I] TU 1006, 0x97c730..0x97e403, 15 functions. Agent phys8.
// No path in this TU. [N] HavokRayCastJob names at registration, [V] probe strides
// and batch layout shared with TU 958. Middleware calls are external interfaces.
#include "unk/ndphys.h"
#include "unk/simd-vec.h"
#include "unk/assert.h"
#include "../shared/corelib/job/job-system.h"

namespace {
template<class T> inline T Read(const void* ptr, unsigned offset)
{
    T result;
    __builtin_memcpy(&result, (const uint8_t*)ptr + offset, sizeof(T));
    return result;
}

struct Unk_Segment {
    __m128 from, to, delta, limit, length, direction;
    void Init(__m128 a, __m128 b)
    {
        from = a;
        to = b;
        delta = _mm_sub_ps(b, a);
        __m128 n = UnkV_Dot3(delta, delta);
        limit = length = UnkV_SafeSqrt(n);
        direction = UnkV_NormalizeOr(delta, n, _mm_setr_ps(1,0,0,0));
    }
    bool Accept(const Unk_CastEntry& entry, const Unk_CastCollisionFilter& filter) const
    {
        __m128 d = _mm_sub_ps(entry.center, from);
        __m128 t = _mm_min_ps(limit, _mm_max_ps(_mm_setzero_ps(), UnkV_Dot3(d, direction)));
        __m128 v = _mm_sub_ps(_mm_mul_ps(direction, t), d);
        __m128 r = entry.center;
        __m128 rr = _mm_permute_ps(_mm_mul_ps(r, r), 0xff);
        if (_mm_movemask_ps(_mm_cmple_ps(UnkV_Dot3(v,v), rr)) != 15)
            return false;
        if (!filter.sub_0a6ba20(entry.filter) || !entry.shape || !Read<uint64_t>(entry.body, 0x10))
            return false;
        uint64_t data;
        return !sub_0928c60(entry.shape, &data) || filter.sub_0a6ba50(data);
    }
    void Clip(float fraction)
    {
        limit = _mm_min_ps(limit, _mm_mul_ps(_mm_set1_ps(fraction), length));
    }
};

struct Unk_FlatSegment {
    __m128 from, to, direction, length;
    void Init(const Unk_Segment& line)
    {
        from = _mm_blend_ps(line.from, _mm_setzero_ps(), 2);
        to = _mm_blend_ps(line.to, _mm_setzero_ps(), 2);
        __m128 delta = _mm_sub_ps(to, from);
        __m128 n = UnkV_Dot3(delta,delta);
        direction = UnkV_NormalizeOr(delta,n,_mm_setr_ps(1.414f,0,1.414f,0));
        length = UnkV_SafeSqrt(n);
    }
};

inline Unk_CastEntry& Entry(uint64_t index)
{
    return Read<Unk_CastEntry*>(g_16cdb20, 0)[index];
}

// [V] Fetch the next index before calling into the shape. The two masks hold 8192 bits each.
struct Unk_MaskIterator {
    const uint64_t* mask;
    uint32_t word;
    uint64_t bits;
    uint32_t Next()
    {
        while (!bits) {
            if (word == 128) return 8192;
            bits = mask[word++];
        }
        uint32_t index = (word - 1) * 64 + __builtin_ctzll(bits);
        bits &= bits - 1;
        return index;
    }
};
}

using Unk_RayCompare = int32_t (*)(const Unk_958RayHit*, const Unk_958RayHit*);
struct Unk_1006Collector {
    const void* const* vptr;
    float fraction;
    uint32_t pad_0c;
    Unk_958RayHit* hits;
    Unk_958RayHit* next;
    int32_t capacity, count;
    const Unk_HkCollidable* collidable;
    bool rejectBackFace, stopWhenFull;
};
struct Unk_1006Grid {
    Unk_1006Collector* collector;
    Unk_Segment line;
    Unk_FlatSegment flat;
    uint8_t pad_b0[8];
    Unk_CastCollisionFilter filter;
    uint32_t tested;
};
static_assert(__builtin_offsetof(Unk_1006Grid, tested) == 0x120, "node statistics");

extern const void* const vt_014e9520[];
extern const void* const vt_015044d0[];
void sub_0e24970(__m128*, const void*, const __m128*);
void sub_0f38830(void*, void*, Unk_958Ray*, Unk_CastCollisionFilter*, void*, Unk_1006Collector*);
void sub_097c980(Unk_CastBatch*, uint32_t);
bool sub_097cd40(const Unk_CastNode*, void*);
void sub_097d180(Unk_CastCollisionFilter*, Unk_958Ray*, const uint64_t*, Unk_1006Collector*);
void sub_097d5f0(Unk_958RayHit*, uint32_t, Unk_RayCompare);
void sub_097dae0(Unk_958RayHit*, uint32_t, Unk_RayCompare, int32_t*, uint64_t);

// @func 0x0097c730
int32_t sub_097c730(const Unk_958RayHit* a, const Unk_958RayHit* b)
{
    return b->fraction > a->fraction ? -1 : 1;
}

// @func 0x0097c750
void sub_097c750(const Unk_HkCdBody* body, const Unk_958RayHit* input, Unk_1006Collector* c)
{
    float sign = 1.0f;
    if (((const Unk_HkShape*)body->m_shape)->m_type == 2) {
        const __m128* v = ((const Unk_HkTriangleShape*)body->m_shape)->m_vertices;
        __m128 a = _mm_sub_ps(v[1],v[0]);
        __m128 b = _mm_sub_ps(v[2],v[0]);
        __m128 n = _mm_sub_ps(_mm_mul_ps(_mm_permute_ps(a,0xc9), _mm_permute_ps(b,0xd2)),
                              _mm_mul_ps(_mm_permute_ps(a,0xd2), _mm_permute_ps(b,0xc9)));
        sub_0e24970(&n, body->m_motion, &n);
        if (_mm_cvtss_f32(_mm_dp_ps(n,input->normal,0x7f)) < 0.0f) {
            if (c->rejectBackFace) return;
            sign = -1.0f;
        }
    }

    Unk_958RayHit* out = c->next;
    if (c->count < c->capacity) {
        ++c->count;
        ++c->next;
    } else if (input->fraction >= out->fraction) {
        return;
    }
    out->normal = _mm_mul_ps(_mm_set1_ps(sign), input->normal);
    __builtin_memcpy(&out->fraction, &input->fraction, 8);
    out->collidable = c->collidable ? c->collidable : (const Unk_HkCollidable*)body->GetRoot();
    int32_t depth = 0;
    for (auto p = body->m_parent; p; p = p->m_parent)
        ++depth;
    // The sentinel can occupy the word at +0x40 following the eight keys.
    uint32_t end = ~0u;
    __builtin_memcpy((uint8_t*)out + 0x20 + 4*depth, &end, 4);
    while (depth) {
        out->keys[--depth] = body->m_shapeKey;
        body = body->m_parent;
    }
    if (c->count == c->capacity) {
        c->next = c->hits;
        for (int32_t i = 1; i < c->count; ++i)
            if (c->hits[i].fraction > c->next->fraction)
                c->next = c->hits + i;
        c->fraction = c->stopWhenFull ? 0.0f : c->next->fraction;
    }
}

// @func 0x0097c980
void sub_097c980(Unk_CastBatch* batch, uint32_t index)
{
    Unk_1006Grid grid;
    auto& filter = grid.filter;
    {
        Unk_CastCollisionFilter tmp(batch->filters[(batch->flags & 0x200) ? 0 : index]);
        __builtin_memcpy((uint8_t*)&filter + 0x30, (uint8_t*)&tmp + 0x30, 0x38);
    }
    auto probes = (Unk_958Ray*)batch->probes;
    auto& ray = probes[index];
    ray.count = 0;
    ray.capacity = probes->capacity;
    ray.hits = (Unk_958RayHit*)batch->hits + index * ray.capacity;
    Unk_1006Collector collector = {vt_014e9520+2, 1.0f, 0, ray.hits, ray.hits,
        (int32_t)ray.capacity, 0, nullptr, bool(batch->flags & 32), bool(batch->flags & 0x2000)};
    if (g_1525c90[2]) {
        ray.field_20 = 1;
        // 16-byte aligned, 0x70 bytes: the original keeps it at rbp-0x270 (collector at -0x200) and
        // Havok stores a vector to +0x30 with vmovaps (0xf387be, reached through 0xf38830).
        struct alignas(16) {
            const void* const* vptr;
            uint8_t pad_08[0x48];
            uint64_t field_50;
            uint8_t field_58[16];
        } query;
        query.vptr = vt_015044d0+2;
        query.field_50 = 0;
        __builtin_memset(query.field_58, 0, 16);
        sub_0f38830(&query, Read<void*>(g_16982c0.m_pWorld,0x88), &ray, &filter, nullptr, &collector);
        if (collector.fraction > 0)
            sub_097d180(&filter, &ray, g_16cdf28, &collector);
    } else if (g_1525c90[5]) {
        grid.collector = &collector;
        grid.line.Init(ray.from,ray.to);
        grid.flat.Init(grid.line);
        grid.tested = 0;
        sub_090ff80(&g_16cca80, sub_097cd40, &grid);
    } else {
        sub_097d180(&filter, &ray, g_16cdb28, &collector);
    }
    ray.count = collector.count;
    if (collector.count >= 2)
        sub_097d5f0(ray.hits, ray.count, sub_097c730);
}

namespace {
struct Unk_LocalRay {
    __m128 from, to;
    uint64_t field_20, field_28;
    void* filter;

    static __m128 Local(__m128 p, const Unk_HkTransform& t)
    {
        p = _mm_sub_ps(p,t.m_translation);
        return _mm_or_ps(_mm_or_ps(_mm_dp_ps(t.m_col[0],p,0x71),_mm_dp_ps(t.m_col[1],p,0x72)),
                         _mm_dp_ps(t.m_col[2],p,0x74));
    }
    void Cast(Unk_CastEntry& e, __m128 a, __m128 b, Unk_1006Collector* collector)
    {
        Unk_HkTransform transform;
        transform.m_translation = e.center;
        sub_0e20300(transform.m_col, &e.rotation);
        from = Local(a,transform);
        to = Local(b,transform);
        using CastFn = void (*)(Unk_HkShape*,const Unk_LocalRay*,Unk_HkCollidable*,Unk_1006Collector*);
        Read<CastFn>(Read<void*>(e.shape,0),0x38)(e.shape,this,&e.body->m_collidable,collector);
    }
};
}

// @func 0x0097cd40
bool sub_097cd40(const Unk_CastNode* node, void* arg)
{
    auto& grid = *(Unk_1006Grid*)arg;
    float x = grid.flat.from[0], z = grid.flat.from[2];
    if (grid.flat.length[0] > 0) {
        __m128 inv = UnkV_RecipNR(grid.flat.direction);
        float lo = (node->xmin - x) * inv[0], hi = (node->xmax - x) * inv[0];
        if ((hi < lo ? hi : lo) > (node->zmax - z) * inv[2])
            return false;
    } else if (!(node->xmin < x && x < node->xmax && node->zmin < z && z < node->zmax)) {
        return false;
    }
    Unk_LocalRay input;
    input.field_20 = input.field_28 = 0;
    input.filter = (uint8_t*)&grid.filter + 0x20;
    __m128 a = grid.line.from, b = grid.line.to;
    for (auto block = node->head; block; block = block->next) {
        grid.tested += block->count;
        for (uint32_t i = 0; i < block->count; ++i) {
            if (i+1 < block->count) __builtin_prefetch(&Entry(block->indices[i+1]));
            auto& e = Entry(block->indices[i]);
            if (grid.line.Accept(e,grid.filter)) {
                input.Cast(e,a,b,grid.collector);
                grid.line.Clip(grid.collector->fraction);
            }
        }
    }
    return true;
}

// @func 0x0097d180
void sub_097d180(Unk_CastCollisionFilter* filter, Unk_958Ray* ray, const uint64_t* mask,
                 Unk_1006Collector* collector)
{
    Unk_Segment line;
    line.Init(ray->from, ray->to);
    Unk_LocalRay input;
    input.field_20 = input.field_28 = 0;
    input.filter = filter ? (uint8_t*)filter + 0x20 : nullptr;
    Unk_MaskIterator it = {mask,0,0};
    uint32_t next = it.Next();
    while (next < Read<uint32_t>(g_1525c90,8)) {
        uint32_t index = next;
        next = it.Next();
        if (next < 8192) __builtin_prefetch(&Entry(next));
        auto& e = Entry(index);
        if (line.Accept(e,*filter)) {
            input.Cast(e,ray->from,ray->to,collector);
            if (collector->fraction == 0) break;
            line.Clip(collector->fraction);
        }
    }
}

// @func 0x0097d5f0
void sub_097d5f0(Unk_958RayHit* hits, uint32_t count, Unk_RayCompare compare)
{
    if (count < 2) return;
    uint64_t size = count * sizeof(*hits);
    sub_097dae0(hits,count,compare,(int32_t*)__builtin_alloca(size),size);
}


decltype(&sub_097c750) g_1c0e2f8;
Unk_JobNameRecord g_16e43c0, g_16e43d8, g_16e43f0;
void HavokRayCastJobDoFinishJob(uint64_t);

// @func 0x0097c940
void HavokRayCastJobDoRayCastWork(uint64_t arg)
{
    auto task = (Unk_CastTask*)arg;
    auto batch = task->batch;
    // Q14: Cap the batch count by the end of this sixteen-ray task.
    uint32_t last = batch->count;
    if (task->first + 16 < last) last = task->first + 16;
    for (uint32_t i = task->first; i < last; ++i)
        sub_097c980(batch, i);
}

// @func 0x0097d630
void sub_097d630(void*) {}

// @func 0x0097d640
void HavokRayCastJobDoRayCast(uint64_t arg)
{
    auto batch = (Unk_CastBatch*)arg;
    sub_08e4320();
    g_1c0e2f8 = sub_097c750;
    uint32_t n = sub_0935c30(batch->count);
    for (uint32_t i = 0; i < n; ++i) {
        batch->tasks[i].batch = batch;
        batch->tasks[i].first = i * 16;
    }
    if (n <= 1) {
        HavokRayCastJobDoRayCastWork((uint64_t)batch->tasks);
        HavokRayCastJobDoFinishJob(arg);
        return;
    }

    uintptr_t buf = (uintptr_t)__builtin_alloca((n-1)*sizeof(Unk_JobDesc) + 63);
    auto desc = (Unk_JobDesc*)((buf+63) & ~uintptr_t(63));
    for (uint32_t i = 0; i < n-1; ++i) {
        desc[i] = {};
        desc[i].field_00 = HavokRayCastJobDoRayCastWork;
        desc[i].field_08 = (uint64_t)&batch->tasks[i+1];
        desc[i].field_10[0] = (uint64_t)batch->counter;
        desc[i].field_38 = 0x30;
    }
    uint32_t priority = ICollCastJob::sub_0927f40(batch->flags);
    sub_0c6ad30(desc,n-1,nullptr,"",0,"",priority,0x3f);
    HavokRayCastJobDoRayCastWork((uint64_t)batch->tasks);
    Unk_JobDesc done = {};
    done.field_00 = HavokRayCastJobDoFinishJob;
    done.field_08 = arg;
    done.field_10[1] = (uint64_t)batch->counter;
    done.field_10[3] = 1;
    sub_0c6ad30(&done,1,nullptr,"",0,"",priority-1,0x3f);
}

// @func 0x0097d8d0
void HavokRayCastJobDoFinishJob(uint64_t arg)
{
    sub_08e43c0();
    auto counter = g_16d8ba8;
    sub_0c6a820(counter,__atomic_sub_fetch(&counter->field_20,1,__ATOMIC_SEQ_CST));
    counter = ((Unk_CastBatch*)arg)->counter;
    sub_0c6a820(counter,__atomic_sub_fetch(&counter->field_20,1,__ATOMIC_SEQ_CST));
}

// @func 0x0097d920
void sub_097d920(Unk_CastJob* p)
{
    auto job = (ICollCastJob*)p;
    auto batch = (Unk_CastBatch*)job->field_60;
    batch->flags = job->field_44 & 0xffff;
    batch->count = job->field_50;
    batch->probes = Read<void*>(p,0xb0);
    batch->hits = Read<void*>(p,0xb8);
    batch->filters = Read<const Unk_CastFilterParams*>(p,0xc0);
    batch->tasks = (Unk_CastTask*)(batch+1);
    batch->counter = job->field_80 = sub_0c6a5e0(job->field_98,job->field_a8,job->field_a0,
                                                 sub_0935c30(batch->count));
    auto counter = g_16d8ba8;
    sub_0c6a820(counter,__atomic_add_fetch(&counter->field_20,1,__ATOMIC_SEQ_CST));
    if (batch->flags & 2) {
        HavokRayCastJobDoRayCast((uint64_t)batch);
    } else {
        Unk_JobDesc desc = {};
        desc.field_00 = HavokRayCastJobDoRayCast;
        desc.field_08 = (uint64_t)batch;
        desc.field_10[1] = Read<uint64_t>(&g_16982c0,0x4a0);
        desc.field_38 = 0x101;
        sub_0c6ad30(&desc,1,nullptr,job->field_98,job->field_a8,job->field_a0,
                    ICollCastJob::sub_0927f40(job->field_44 & 0xffff),0x3f);
    }
}

// @func 0x0097da90
void sub_097da90(void* p)
{
    if (p) tls_m018->m_pHeap->BlockFree(p,0x30);
}

// @func 0x0097e3b0
void sub_097e3b0()
{
    sub_0002570(&g_16e43c0,"HavokRayCastJobDoRayCastWork",HavokRayCastJobDoRayCastWork);
    sub_0002570(&g_16e43d8,"HavokRayCastJobDoRayCast",HavokRayCastJobDoRayCast);
    sub_0002570(&g_16e43f0,"HavokRayCastJobDoFinishJob",HavokRayCastJobDoFinishJob);
}

// @func 0x0097da70
void sub_097da70(Unk_1006Collector* c, const Unk_HkCdBody* body, const Unk_958RayHit* input)
{
    g_1c0e2f8(body,input,c);
}

namespace {
inline void CopyHit(Unk_958RayHit& dst, const Unk_958RayHit& src)
{
    // [V] +0x44 is padding. +0x40 follows the key array and is copied.
    __builtin_memmove(&dst,&src,0x44);
    dst.collidable = src.collidable;
}
inline void SwapHits(Unk_958RayHit& a, Unk_958RayHit& b)
{
    Unk_958RayHit tmp;
    CopyHit(tmp,a);
    CopyHit(a,b);
    CopyHit(b,tmp);
}
}

// @func 0x0097dae0
void sub_097dae0(Unk_958RayHit* hits, uint32_t count, Unk_RayCompare compare,
                 int32_t* stack, uint64_t bufferSize)
{
    int32_t left = 0, right = count-1, jstack = 0;
    Unk_958RayHit pivot;
    for (;;) {
        if (right-left < 7) {
            for (int32_t i = left+1; i <= right; ++i) {
                CopyHit(pivot,hits[i]);
                int32_t j = i-1;
                while (j >= 0 && compare(hits+j,&pivot) > 0) {
                    CopyHit(hits[j+1],hits[j]);
                    --j;
                }
                CopyHit(hits[j+1],pivot);
            }
            if (!jstack) break;
            right = stack[jstack--];
            left = stack[jstack--];
            continue;
        }

        SwapHits(hits[(left+right)/2], hits[left+1]);
        if (compare(hits+left,hits+right) > 0) SwapHits(hits[left],hits[right]);
        if (compare(hits+left+1,hits+right) > 0) SwapHits(hits[left+1],hits[right]);
        if (compare(hits+left,hits+left+1) > 0) SwapHits(hits[left],hits[left+1]);
        int32_t i = left+1, j = right;
        CopyHit(pivot,hits[i]);
        for (;;) {
            do { ++i; } while (i <= j && compare(hits+i,&pivot) < 0);
            do { --j; } while (j >= i && compare(hits+j,&pivot) > 0);
            if (j < i) break;
            SwapHits(hits[i],hits[j]);
        }
        CopyHit(hits[left+1],hits[j]);
        CopyHit(hits[j],pivot);
        jstack += 2;
        RECON_ASSERT(jstack <= (int32_t)bufferSize, "jstack <= (I32)bufferSize",
                     ".\\corelib/util/bigsort.h", "QuickSort", 79);
        if (right-i+1 >= j-left) {
            stack[jstack] = right;
            stack[jstack-1] = i;
            right = j-1;
        } else {
            stack[jstack] = j-1;
            stack[jstack-1] = left;
            left = i;
        }
    }
}
