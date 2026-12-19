// TU 599. [I] Sample ten indexed camera tracks and test visibility with batches
// of sphere casts. [V] Entry strides 0x10, 0x20, 0x30. No source path recovered.
#include <stddef.h>
#include <stdint.h>
#include "unk/assert.h"
#include "unk/msg.h"
#include "unk/bound-frame.h"
#include "unk/anim-layer.h"
#include "unk/ndphys.h"
#include "unk/ndlib-io.h"
#include "unk/ndlib-util.h"

extern uint8_t g_15eec6a, g_15eec6b, g_181a770[];
extern "C" int sprintf(char*, const char*, ...);
float sub_07404a0(const Unk_Vec4&);

template<class T> struct Unk_List599
{
    uint32_t count, capacity;
    T* data;

    void push(const T& value)
    {
        RECON_ASSERTF(count < capacity, "m_size < m_allocSize",
                      "../../shared/src\\corelib/containers/list-array.h", "PushBack", 196,
                      "ListArray: m_size(%u) met or exceeded m_allocSize(%u)", count, capacity);
        data[count] = value;   // stored before the size is bumped [V 0x606a79, 0x606a7d]
        ++count;
    }
};
struct Unk_Tracks599
{
    uint32_t count;
    Unk_9f99e0_Entry** tracks;
};
struct Unk_Test599
{
    Unk_Vec4 point, normal, origin, axis, radius, threshold;
    uint8_t planeEnabled, axisEnabled;
};
struct Unk_Probe599
{
    uint8_t job[0xd0];
    int end[10];
};
struct Unk_Set599
{
    bool (**table)(Unk_Set599*, int);
    uint64_t field08;
    Unk_Probe599 probes;
    uint64_t field108;
    Unk_Test599* filter;
    bool bypass;
    bool skip[10];
};
struct Unk_Request599
{
    Unk_Tracks599* sequence;
    uint32_t skeleton;
    float phase;
    uint8_t mode;
    Locator loc;
    const Locator* anchor;
    bool bypass;
};
struct Unk_Sample599
{
    Unk_Vec4 camera, target, direction;
};
struct Unk_Phase599
{
    Unk_9f99e0_Entry* anim;
    float phase;
};

template<class T> static inline T& at599(void* p, int offset)
{
    return *(T*)((uint8_t*)p + offset);
}
static inline void* data599(Unk_9f99e0_Entry* anim)
{
    return at599<void*>(anim, 0x28);
}
static inline __m128 length599(__m128 v)
{
    return UnkV_SafeSqrt(UnkV_Dot3(v, v));
}
// Q14: the same length with the swapped pair added as `vaddps x, swapped, t`.
static inline __m128 length599P(__m128 v)
{
    return UnkV_SafeSqrt(UnkV_Dot3P(v, v));
}
static inline __m128 forward599(__m128 rot)
{
    return UnkQ_Rotate(rot, _mm_setr_ps(0, 0, 1, 0));
}
// Local z axis of a quaternion in the expanded form the original inlines at 0x6056a2:
// 2 (xz + wy, yz - wx, -(xx + yy)) + (0, 0, 1, 0).
static inline __m128 axisZ599(__m128 q)
{
    __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    __m128 sq = _mm_mul_ps(q, q);
    __m128 a = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    __m128 c = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    __m128 n = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat0(sq), UnkV_Splat1(sq)));
    __m128 v = _mm_unpackhi_ps(_mm_unpackhi_ps(a, n), c);
    v = _mm_add_ps(v, v);
    return _mm_add_ps(v, _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
}

// @func 0x00604c50
bool sub_0604c50(const Unk_Sample599* a, const Unk_Sample599* b)
{
    // The lengths are compared as splatted vectors (all four lanes).
    return UnkV_AllTrue(_mm_cmplt_ps(length599P(b->camera.m - a->camera.m), _mm_set1_ps(0.15f))) &&
           UnkV_AllTrue(_mm_cmplt_ps(length599P(b->target.m - a->target.m), _mm_set1_ps(0.25f)));
}

// @func 0x00604d40
uint32_t sub_0604d40(const Unk_Tracks599* list)
{
    uint32_t total = 0;
    for (uint32_t i = 0; i < list->count; ++i) {
        auto* anim = list->tracks[i];
        if (anim && data599(anim))
            total += at599<uint16_t>(data599(anim), 0x22);
    }
    return total;
}

static inline Locator transform599(const Locator& base, __m128 pos, __m128 rot)
{
    Locator result;
    result.m_pos = base.m_pos.m + UnkQ_Rotate(base.m_rot.m, pos);
    result.m_rot = UnkQ_Mul(base.m_rot.m, rot);
    return result;
}

// ABI: RDI is the hidden Locator result. XMM2 at 0x604e36 is a local, loaded
// from the channel translation at 0x604e0d. The CFG-only path via 0x604e14
// requires a null anchor, which has already cleared AL with SETNE. The test
// at 0x604e1c therefore jumps to 0x604f3a instead. Two scalar phase arguments.
// @func 0x00604d90
Locator sub_0604d90(Unk_9f99e0_Entry* anim, uint32_t skeleton, uint8_t mode,
                    const Locator& base, const Locator* anchor, float phase, float previous)
{
    Unk_AnimChannelRequest req = {};
    req.m_pAnim = anim;
    req.m_channel = anchor ? 0xeb87513f : 0x76655cc5;
    req.m_phase = phase;
    req.field_20 = mode;
    Unk_AnimJointSqt current;
    bool valid = sub_09f3640(skeleton, &req, &current);
    if (anchor && valid) {
        __m128 inv = UnkQ_Conj(current.m_rot.m);
        return transform599(*anchor, UnkQ_Rotate(inv, _mm_setzero_ps() - current.m_trans.m), inv);
    }
    if (anchor) {
        req.m_channel = 0x76655cc5;
        sub_09f3640(skeleton, &req, &current);
    }
    req.m_phase = previous;
    Unk_AnimJointSqt prev;
    sub_09f3640(skeleton, &req, &prev);
    __m128 inv = UnkQ_Conj(prev.m_rot.m);
    return transform599(base, UnkQ_Rotate(inv, current.m_trans.m - prev.m_trans.m),
                         UnkQ_Mul(inv, current.m_rot.m));
}

// @func 0x00605180
void sub_0605180(Unk_Probe599* probes, Unk_List599<int>* output)
{
    auto* job = (Unk_CastJob*)probes->job;
    if (!sub_0937210(job))
        return;
    ((ICollCastJob*)job)->sub_0927f80();
    for (int i = 0; i < 10; ++i) {
        int begin = i ? probes->end[i - 1] : 0;
        int end = probes->end[i];
        bool clear = begin != end;
        for (int j = begin; j < end; ++j) {
            if (sub_0937810(job, j, 0)) {
                if (g_15eec6a || g_15eec6b) {
                    sub_09376d0(job, j);
                    sub_09376f0(job, j);
                    char label[128];
                    sprintf(label, "%d", i);
                    sub_09376d0(job, j);
                    sub_09376f0(job, j);
                }
                clear = false;
                break;
            }
            if (g_15eec6b) {
                sub_09376d0(job, j);
                sub_09376f0(job, j);
                sub_09376d0(job, j);
                sub_0937710(job, j);
            }
        }
        if (clear)
            output->push(i);
    }
}

// @func 0x00605740
Unk_Vec4 sub_0605740(void*, const Unk_Vec4& origin, const Unk_Vec4& axis, const Unk_Vec4& point)
{
    // Q14: the original adds the swapped pair as `vaddps x, swapped, t` in these sums.
    __m128 t = UnkV_Dot3P(axis.m, point.m - origin.m) * UnkV_RecipNR(UnkV_Dot3P(axis.m, axis.m));
    return length599P(point.m - (origin.m + axis.m * t));
}

// @func 0x00605570
bool sub_0605570(const Unk_Test599* test, const Locator& loc)
{
    const __m128 side = UnkV_Dot3(_mm_sub_ps(loc.m_pos.m, test->point.m), test->normal.m);
    return _mm_movemask_ps(_mm_cmplt_ps(_mm_setzero_ps(), side)) == 0xf;   // all four lanes [V 0x60559b]
}

// @func 0x006055b0
bool sub_06055b0(const Unk_Test599* test, const Locator& loc)
{
    auto d = sub_0605740(nullptr, test->origin, test->axis, loc.m_pos);
    if (_mm_movemask_ps(_mm_cmplt_ps(d.m, test->radius.m)) != 15)
        return false;
    // Q14: the swapped pair is added as `vaddps x, swapped, t`.
    __m128 dot = UnkV_Dot3P(test->axis.m, _mm_setzero_ps() - axisZ599(loc.m_rot.m));
    return _mm_movemask_ps(_mm_cmplt_ps(test->threshold.m, dot)) == 15;
}

// @func 0x00605390
bool sub_0605390(const Unk_Test599* test, const Locator& loc)
{
    if (test->planeEnabled && !sub_0605570(test, loc))
        return false;
    return !test->axisEnabled || !sub_06055b0(test, loc);
}

// @func 0x00605820
int sub_0605820(Unk_Set599* self, const Unk_Tracks599* list, uint32_t skeleton, uint8_t mode,
                Locator base, const Locator* anchor, float phase)
{
    if (!list->tracks[0])
        return 0;
    ScopedTempAllocator temp("", 0, "");
    uint32_t count = sub_0604d40(list);
    Unk_List599<Unk_Phase599> times = {0, count, count ? new Unk_Phase599[count] : nullptr};
    Locator* roots = count ? new Locator[count] : nullptr;
    auto* first = list->tracks[0];
    float next = __builtin_floorf(count * phase) / count + at599<float>(data599(first), 0x24);
    times.push({first, phase});
    if (count > 1) {
        for (uint32_t i = 0; i < list->count; ++i) {
            auto* anim = list->tracks[i];
            if (i)
                next = 0;
            while (next < 1.0f) {
                times.push({anim, next});
                next += at599<float>(data599(anim), 0x24);
            }
        }
    }
    for (uint32_t i = 0; i < times.count; ++i) {
        auto& current = times.data[i];
        float previous = phase;
        if (i)
            previous = times.data[i - 1].anim == current.anim ? times.data[i - 1].phase : 0;
        roots[i] = sub_0604d90(current.anim, skeleton, mode, i ? roots[i - 1] : base,
                              anchor, current.phase, previous);
    }

    int total = 0;
    float maxFov = 0;
    Unk_List599<Unk_Sample599>* batches[10] = {};
    for (int i = 0; i < 10; ++i) {
        uint32_t channel = sub_0be8750(0x47ca5e64, i + 1, true);
        uint32_t lens = sub_0be8750(0x7954bd4d, i + 1, true);
        sub_0be8750(0x5562016d, i + 1, true);
        self->skip[i] = false;
        if (!self->table[0](self, i) || !sub_09f2960(list->tracks[0], channel))
            continue;
        self->skip[i] = self->bypass;
        if (self->skip[i])
            continue;

        auto* batch = new Unk_List599<Unk_Sample599>;
        batch->count = 0;
        batch->capacity = times.count;
        batch->data = times.count ? new Unk_Sample599[times.count] : nullptr;
        batches[i] = batch;
        for (uint32_t j = 0; j < times.count; ++j) {
            Unk_AnimChannelRequest req = {};
            req.m_pAnim = times.data[j].anim;
            req.m_phase = times.data[j].phase;
            req.field_20 = mode;
            req.m_channel = channel;
            Unk_AnimJointSqt camera, params;
            sub_09f3640(skeleton, &req, &camera);
            req.m_channel = lens;
            req.field_21 = 1;
            if (sub_09f3640(skeleton, &req, &params) && __builtin_fabsf(params.m_trans.m[0]) < 0.5f) {
                if (batch->count)
                    break;
                continue;
            }

            Locator loc = transform599(roots[j], camera.m_trans.m, camera.m_rot.m);
            if (g_15eec6a) {
                char label[128];
                sprintf(label, "%d", i);
            }
            if (!batch->count && self->filter && !sub_0605390(self->filter, loc))
                break;
            Unk_Sample599 sample;
            sample.camera = loc.m_pos;
            sample.target = roots[j].m_pos.m + _mm_setr_ps(0, 1.4f, 0, 1.4f);
            sample.direction = _mm_setzero_ps() - forward599(loc.m_rot.m);
            float fov = sub_07404a0(params.m_scale);
            if (!batch->count || !sub_0604c50(&batch->data[batch->count - 1], &sample))
                batch->push(sample);
            if (fov > maxFov)
                maxFov = fov;
        }
        total += batch->count;
    }
    if (total <= 0)
        return total;
    auto* job = (Unk_CastJob*)self->probes.job;
    sub_0936fc0(job, total, 1, 2, 7, nullptr, 0);
    float nearClip = at599<float>(g_181a770, 0x20);
    float radius = __builtin_tanf(maxFov * 0.5f * 0.017453292f) * nearClip / at599<float>(&g_179f820, 0x18);
    Unk_ProbeFilter28 filter = {};
    filter.m_layers = 0x10001a;
    int index = 0;
    for (int i = 0; i < 10; ++i) {
        auto* batch = batches[i];
        self->probes.end[i] = index + (batch ? batch->count : 0);
        if (!batch)
            continue;
        for (uint32_t j = 0; j < batch->count; ++j) {
            auto& sample = batch->data[j];
            Unk_Vec4 start = sample.camera.m + sample.direction.m * _mm_set1_ps(at599<float>(g_181a770, 0x20));
            sub_0937240(job, index, &start, &sample.target);
            sub_09375a0(job, index, &filter);
            sub_09372b0(job, index++, radius);
        }
    }
    return total;
}

// @func 0x00606940
void sub_0606940(Unk_Set599* self, const Unk_Request599* request)
{
    self->bypass = request->bypass;
    if (request->sequence) {
        int count = sub_0605820(self, request->sequence, request->skeleton, request->mode,
                                request->loc, request->anchor, request->phase);
        sub_09370e0((Unk_CastJob*)self->probes.job, "", 0, "", count);
    }
}

// @func 0x006069c0
void sub_06069c0(Unk_Set599* self, Unk_List599<int>* output)
{
    if (sub_0937210((Unk_CastJob*)self->probes.job))
        sub_0605180(&self->probes, output);
    for (int i = 0; i < 10; ++i)
        if (self->skip[i])
            output->push(i);
}
