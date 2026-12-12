// gamelib/ndphys [I] TU 1003, 0x979940..0x97b163, 12 functions. Agent phys8.
// No path in this TU. [N] HavokSphereCastJob names at registration, [V] probe strides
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
        __m128 r = _mm_add_ps(from, entry.center);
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

extern const void* const vt_014e94f0[];
extern const void* const vt_015044a0[];

struct Unk_1003Input {
    uint8_t bytes_00[0x10];
    uint32_t field_10, field_14;
    Unk_CastCollisionFilter* filter;
    uint8_t bytes_20[0x40];
    __m128 delta;
    uint32_t field_70;
    float length;
    void* field_78;

    void CopyWorld(Unk_CastCollisionFilter* f)
    {
        const auto src = Read<const uint8_t*>(g_16982c0.m_pWorld,0xb8);
        __builtin_memcpy(this,src,0x2c);
        __builtin_memcpy(bytes_20+0x10,src+0x30,0x30);
        filter = f;
    }
    void* Init(Unk_CastCollisionFilter* f, const Unk_958Sphere& probe, __m128 path)
    {
        CopyWorld(f);
        const void* src = Read<void*>(g_16982c0.m_pWorld,0xb8);
        field_10 = probe.field_24;
        field_70 = probe.field_20;
        field_78 = Read<void*>(src,0x90);
        delta = path;
        __m128 n = _mm_dp_ps(path,path,0x7f);
        __m128 r = _mm_rsqrt_ps(n);
        __m128 factor = _mm_sub_ps(_mm_set1_ps(3),_mm_mul_ps(r,_mm_mul_ps(n,r)));
        r = _mm_mul_ps(_mm_mul_ps(r,_mm_set1_ps(0.5f)),factor);
        length = _mm_cvtss_f32(_mm_andnot_ps(_mm_cmple_ps(n,_mm_setzero_ps()),_mm_mul_ps(n,r)));
        return Read<void*>(src,0);
    }
};
static_assert(sizeof(Unk_1003Input) == 0x80, "linear cast input");
void sub_0f384e0(void*, void*, Unk_Rec_948ac0*, const __m128*, void*, Unk_1003Input*,
                 void*, void*, Unk_1003Collector*, Unk_1003Collector*);
bool sub_097a0a0(const Unk_CastNode*, void*);
void sub_097a680(Unk_CastCollisionFilter*, Unk_958Sphere*, Unk_Rec_948ac0*, const uint64_t*,
                 Unk_1003Collector*);

namespace {
struct Unk_1003Grid {
    Unk_1003Collector* collector;
    Unk_Segment line;
    __m128 radius;
    Unk_FlatSegment flat;
    __m128 corners[4];
    Unk_Rec_948ac0* sphere;
    Unk_1003Input* input;
    Unk_CastCollisionFilter filter;
    void* dispatcher;
    uint32_t blocks;

    bool Overlaps(const Unk_CastNode& node, __m128 point) const
    {
        const float x = point[0], z = point[2];
        if (node.xmin < x && x < node.xmax && node.zmin < z && z < node.zmax)
            return true;
        // [V 0x97a14c] The corner comparisons use lane 0 for both distances.
        float a = node.xmin-x, b = x-node.xmax, c = node.zmin-x, d = x-node.zmax;
        float rr = radius[0]*radius[0];
        return rr > b*b + c*c || rr > a*a + c*c || rr > b*b + d*d || rr > a*a + d*d;
    }
    bool Intersects(const Unk_CastNode& node) const
    {
        if (Overlaps(node,flat.from)) return true;
        if (!(flat.length[0] > 0)) return false;
        if (Overlaps(node,flat.to)) return true;
        __m128 lo = corners[0], hi = lo;
        for (int i = 1; i < 4; ++i) {
            lo = _mm_min_ps(lo,corners[i]);
            hi = _mm_max_ps(hi,corners[i]);
        }
        return !(node.xmax < lo[0] || hi[0] < node.xmin || node.zmax < lo[2] || hi[2] < node.zmin);
    }
};
static_assert(__builtin_offsetof(Unk_1003Grid,blocks) == 0x180, "sphere block count");
inline void Query(Unk_CastEntry& e, void* dispatcher, Unk_Rec_948ac0* sphere,
                  Unk_1003Input* input, Unk_1003Collector* collector)
{
    using QueryFn = void (*)(Unk_Rec_948ac0*,Unk_Rec_948ac0*,Unk_1003Input*,Unk_1003Collector*,
                             Unk_1003Collector*);
    uint8_t kind = Read<uint8_t>(dispatcher,0x2b0 + e.shape->m_type);
    auto fn = Read<QueryFn>(dispatcher,0xc60 + kind * 0x28);
    Unk_HkTransform transform;
    transform.m_translation = e.center;
    sub_0e20300(transform.m_col,&e.rotation);
    Unk_Rec_948ac0 other(e.shape,&transform);
    sub_0948b50(&other,&transform);
    other.field_2c = e.filter;
    __builtin_memcpy(&other.m_30,(const uint8_t*)e.body+0x50,0x38);
    collector->collidable = &e.body->m_collidable;
    fn(sphere,&other,input,collector,collector->field_49 ? collector : nullptr);
}
}

// @func 0x00979980
void sub_0979980(Unk_CastBatch* batch, uint32_t index)
{
    uint32_t flags = batch->flags;
    uint32_t setting = Read<uint32_t>(&g_16982c0,0x62c);
    auto probes = (Unk_958Sphere*)batch->probes;
    auto& p = probes[index];
    p.field_20 = Read<uint32_t>(&g_16982c0,0x5a8);
    p.field_24 = Read<uint32_t>(&g_16982c0,0x5ac);
    p.capacity = probes->capacity;
    p.hits = (Unk_950SphereHit*)batch->hits + index * p.capacity;
    Unk_CastCollisionFilter filter(batch->filters[index]);
    alignas(8) uint8_t shape[0x28];
    sub_0f45f30(shape,p.from[3]);
    Unk_HkTransform transform;
    for (unsigned i = 0; i < 3; ++i) transform.m_col[i] = g_1c06690[0x1a+i];
    transform.m_translation = p.from;
    Unk_Rec_948ac0 sphere(shape,&transform);
    sub_0948b50(&sphere,&transform);
    sphere.field_2c = p.filterInfo;

    Unk_1003Collector c;
    c.vptr = vt_014e94f0+2;
    c.fraction = _mm_cvtss_f32(_mm_castsi128_ps(_mm_cvtsi32_si128(0x7f7fffee)));
    c.hits = p.hits;
    c.capacity = p.capacity;
    c.count = 0;
    c.from = p.from;
    c.to = p.to;
    c.field_40 = setting;
    c.radius = p.from[3];
    c.field_48 = flags & 0x40;
    c.field_49 = flags & 0x10;
    c.field_4a = flags & 0x90;
    c.collidable = nullptr;

    if (g_1525c90[2]) {
        struct {
            const void* const* vptr;
            uint8_t pad_08[0x44];
            uint32_t field_4c;
            uint8_t pad_50[0x60];
            uint32_t field_b0;
            uint8_t pad_b4[0xfc];
        } query;
        query.vptr = vt_015044a0+2;
        query.field_4c = 0;
        query.field_b0 = 0x34000000;
        Unk_1003Input input;
        input.CopyWorld(&filter);
        void* world = g_16982c0.m_pWorld;
        sub_0f384e0(&query,Read<void*>(world,0x88),&sphere,&p.to,(uint8_t*)&filter+0x10,
                    &input,Read<void*>(Read<void*>(world,0xb8),0x90),nullptr,&c,c.field_49 ? &c : nullptr);
        sub_097a680(&filter,&p,&sphere,g_16cdf28,&c);
    } else if (g_1525c90[5]) {
        Unk_1003Grid grid;
        __builtin_memcpy((uint8_t*)&grid.filter+0x30,(uint8_t*)&filter+0x30,0x38);
        grid.collector = &c;
        grid.line.Init(p.from,p.to);
        grid.radius = _mm_permute_ps(p.from,0xff);
        grid.flat.Init(grid.line);
        __m128 dir = grid.flat.direction;
        __m128 side = _mm_shuffle_ps(dir,_mm_setzero_ps(),0xe2);
        side = _mm_mul_ps(grid.radius,_mm_permute_ps(side,0xd8));
        __m128 step = _mm_mul_ps(dir,grid.line.length);
        grid.corners[0] = _mm_add_ps(grid.flat.from,side);
        grid.corners[1] = _mm_sub_ps(grid.flat.from,side);
        grid.corners[2] = _mm_add_ps(grid.corners[0],step);
        grid.corners[3] = _mm_add_ps(grid.corners[1],step);
        Unk_1003Input input;
        grid.sphere = &sphere;
        grid.input = &input;
        grid.dispatcher = input.Init(&grid.filter,p,grid.line.delta);
        grid.blocks = 0;
        sub_090ff80(&g_16cca80,sub_097a0a0,&grid);
    } else {
        sub_097a680(&filter,&p,&sphere,g_16cdb28,&c);
    }
    p.count = c.count;
}

// @func 0x0097a0a0
bool sub_097a0a0(const Unk_CastNode* node, void* arg)
{
    auto& grid = *(Unk_1003Grid*)arg;
    if (!grid.Intersects(*node)) return false;
    for (auto block = node->head; block; block = block->next) {
        ++grid.blocks;
        for (uint32_t i = 0; i < block->count; ++i) {
            if (i+1 < block->count) __builtin_prefetch(&Entry(block->indices[i+1]));
            auto& e = Entry(block->indices[i]);
            if (grid.line.Accept(e,grid.filter)) {
                Query(e,grid.dispatcher,grid.sphere,grid.input,grid.collector);
                grid.line.Clip(grid.collector->fraction);
            }
        }
    }
    return true;
}

// @func 0x0097a680
void sub_097a680(Unk_CastCollisionFilter* filter, Unk_958Sphere* p, Unk_Rec_948ac0* sphere,
                 const uint64_t* mask, Unk_1003Collector* collector)
{
    Unk_Segment line;
    line.Init(p->from,p->to);
    Unk_1003Input input;
    void* dispatcher = input.Init(filter,*p,line.delta);
    Unk_MaskIterator it = {mask,0,0};
    uint32_t next = it.Next();
    while (next < Read<uint32_t>(g_1525c90,8)) {
        uint32_t index = next;
        next = it.Next();
        if (next < 8192) __builtin_prefetch(&Entry(next));
        auto& e = Entry(index);
        if (line.Accept(e,*filter)) {
            Query(e,dispatcher,sphere,&input,collector);
            line.Clip(collector->fraction);
        }
    }
}


decltype(&sub_097c1e0) g_1c0e2f0;
Unk_JobNameRecord g_16e4378, g_16e4390, g_16e43a8;
void HavokSphereCastJobDoFinishJob(uint64_t);

// @func 0x00979940
void HavokSphereCastJobDoSphereCastWork(uint64_t arg)
{
    auto task = (Unk_CastTask*)arg;
    auto batch = task->batch;
    uint32_t last = task->first + 8;
    if (last > batch->count) last = batch->count;
    for (uint32_t i = task->first; i < last; ++i)
        sub_0979980(batch, i);
}

// @func 0x0097ac50
void sub_097ac50(void*) {}

// @func 0x0097ac60
void HavokSphereCastJobDoSphereCast(uint64_t arg)
{
    auto batch = (Unk_CastBatch*)arg;
    sub_08e4320();
    g_1c0e2f0 = sub_097c1e0;
    uint32_t n = sub_0936f70(batch->count);
    for (uint32_t i = 0; i < n; ++i) {
        batch->tasks[i].batch = batch;
        batch->tasks[i].first = i * 8;
    }
    if (n <= 1) {
        HavokSphereCastJobDoSphereCastWork((uint64_t)batch->tasks);
        HavokSphereCastJobDoFinishJob(arg);
        return;
    }

    uintptr_t buf = (uintptr_t)__builtin_alloca((n-1)*sizeof(Unk_JobDesc) + 63);
    auto desc = (Unk_JobDesc*)((buf+63) & ~uintptr_t(63));
    for (uint32_t i = 0; i < n-1; ++i) {
        desc[i] = {};
        desc[i].field_00 = HavokSphereCastJobDoSphereCastWork;
        desc[i].field_08 = (uint64_t)&batch->tasks[i+1];
        desc[i].field_10[0] = (uint64_t)batch->counter;
        desc[i].field_38 = 0x30;
    }
    uint32_t priority = ICollCastJob::sub_0927f40(batch->flags);
    sub_0c6ad30(desc,n-1,nullptr,"",0,"",priority,0x3f);
    HavokSphereCastJobDoSphereCastWork((uint64_t)batch->tasks);
    Unk_JobDesc done = {};
    done.field_00 = HavokSphereCastJobDoFinishJob;
    done.field_08 = arg;
    done.field_10[1] = (uint64_t)batch->counter;
    done.field_10[3] = 1;
    sub_0c6ad30(&done,1,nullptr,"",0,"",priority-1,0x3f);
}

// @func 0x0097aef0
void HavokSphereCastJobDoFinishJob(uint64_t arg)
{
    sub_08e43c0();
    auto counter = g_16d8ba8;
    sub_0c6a820(counter,__atomic_sub_fetch(&counter->field_20,1,__ATOMIC_SEQ_CST));
    counter = ((Unk_CastBatch*)arg)->counter;
    sub_0c6a820(counter,__atomic_sub_fetch(&counter->field_20,1,__ATOMIC_SEQ_CST));
}

// @func 0x0097af40
void sub_097af40(Unk_CastJob* p)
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
                                                 sub_0936f70(batch->count));
    auto counter = g_16d8ba8;
    sub_0c6a820(counter,__atomic_add_fetch(&counter->field_20,1,__ATOMIC_SEQ_CST));
    if (batch->flags & 2) {
        HavokSphereCastJobDoSphereCast((uint64_t)batch);
    } else {
        Unk_JobDesc desc = {};
        desc.field_00 = HavokSphereCastJobDoSphereCast;
        desc.field_08 = (uint64_t)batch;
        desc.field_10[1] = Read<uint64_t>(&g_16982c0,0x4a0);
        desc.field_38 = 0x101;
        sub_0c6ad30(&desc,1,nullptr,job->field_98,job->field_a8,job->field_a0,
                    ICollCastJob::sub_0927f40(job->field_44 & 0xffff),0x3f);
    }
}

// @func 0x0097b090
void sub_097b090(void* p)
{
    if (p) tls_m018->m_pHeap->BlockFree(p,0x20);
}

// @func 0x0097b110
void sub_097b110()
{
    sub_0002570(&g_16e4378,"HavokSphereCastJobDoSphereCastWork",HavokSphereCastJobDoSphereCastWork);
    sub_0002570(&g_16e4390,"HavokSphereCastJobDoSphereCast",HavokSphereCastJobDoSphereCast);
    sub_0002570(&g_16e43a8,"HavokSphereCastJobDoFinishJob",HavokSphereCastJobDoFinishJob);
}

// @func 0x0097b0e0
void sub_097b0e0(Unk_1003Collector* collector, const void* input)
{
    g_1c0e2f0(input,collector);
}

// @func 0x0097b100
void sub_097b100(Unk_1003Collector* collector)
{
    collector->count = 0;
    collector->fraction = _mm_cvtss_f32(_mm_castsi128_ps(_mm_cvtsi32_si128(0x7f7fffee)));
}
