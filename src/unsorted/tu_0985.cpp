#include <math.h>
// TU 985, 0x961000..0x964e95, 23 functions. Original path unresolved.
// Leg IK from adjacent TUs and MoveLegIkNew job registration at 0x964e20.
#include "unk/move-leg-ik-new.h"
#include "../shared/corelib/job/job-system.h"

namespace {
struct FindGroundArgs
{
    Unk_Vec4 input, current, previous;
    Unk_IkGroundModel* model;
};

struct UpdateFeetArgs
{
    Locator ankle[2];
    void* state;
    Unk_14e9008* self;
};

inline void Dispatch(Unk_JobHandle* handle, Unk_JobDesc* jobs, U64 count)
{
    __sync_lock_test_and_set(&handle->field_20, count);
    sub_0c6a820(handle, count);
    Unk_JobArray* queue = sub_0c6aa30(count, 3, 63);
    sub_0c6abd0(queue, jobs, count);
    sub_0c6ab40(queue);
}

inline void Finish(Unk_14e9008* self)
{
    if (self->job) {
        sub_0c6b090(self->job, 0, 0);
        self->job = nullptr;
    }
}
}

namespace {
inline void SpringHeight(Unk_14e36d0* state, int i, Unk_Vec4& pos, float base)
{
    float& last = i ? state->m_e78 : state->m_e74;
    float& velocity = i ? state->m_e80 : state->m_e7c;
    float target = pos.m[1];
    bool& initialized = i ? state->m_e71 : state->m_e70;
    if (!initialized) {
        initialized = true;
        last = target;
        velocity = 0;
        return;
    }
    float d = target - base;
    if (d > 0 ? last - base > d : d > last - base)
        last = target;
    float low = target < base ? target - 0.3f : base - 0.3f;
    float high = target > base ? target + 0.3f : base + 0.3f;
    last = last > low ? last : low;
    last = last < high ? last : high;

    float dt = GetProcessDeltaTime();
    float k = g_1520ab4, x = dt * k;
    float decay = 1.f / (1.f + x + x * (x * 0.48f) + x * (x * (x * 0.235f)));
    float diff = last - target;
    float step = dt * (velocity + k * diff);
    velocity = decay * (velocity - k * step);
    last = target + decay * (diff + step);
    pos.m[1] = last;
}
}

#include "unk/scripted-leg-ik.h"

namespace {
inline __m128 AxisZ(__m128 q)
{
    float x = q[0], y = q[1], z = q[2], w = q[3];
    float yz = y*z - w*x;
    return _mm_setr_ps(2*(x*z + w*y), 2*yz, 1 - 2*(x*x + y*y), 2*yz);
}

inline __m128 AnkleAxis(Unk_14e9008* self, U32 i)
{
    __m128 axis = AxisZ(Unk_ScriptedIk::rotation(self->leg[i]).m);
    return i ? axis : _mm_setzero_ps() - axis;
}

inline float Weight(Unk_14e9008* self, Unk_14e36d0* state)
{
    return reinterpret_cast<ILegIk*>(self)->vf_48(reinterpret_cast<Unk_LegIkScaleSource*>(state));
}

inline const U8* GroundRecord(Unk_14e36d0* state, U32 i)
{
    return sub_07bb780(reinterpret_cast<Unk_LegRaycaster*>(state->m_raycaster), i, -1.f);
}

inline Unk_Vec4 CharacterPosition(Character* object)
{
    return reinterpret_cast<BoundFrame*>(reinterpret_cast<U8*>(object) + 0xd0)->GetLocatorWs().m_pos;
}

inline Unk_Vec4 RotationBetween(__m128 from, __m128 to)
{
    float dot = UnkV_Dot3(from, to)[0];
    const __m128 identity = _mm_setr_ps(0, 0, 0, 1);
    if (!(dot < 0.999999f))
        return identity;
    __m128 mixed = from * _mm_permute_ps(to, 9) - to * _mm_permute_ps(from, 9);
    __m128 cross = _mm_permute_ps(mixed, 9);
    float len = UnkV_SafeSqrt(UnkV_Dot3(cross, cross))[0];
    if (!(len > 0.00001f))
        return dot < 0 ? _mm_setr_ps(0, 1, 0, 0) : identity;
    float c = 0.5f + 0.5f * dot, s = 0.5f - 0.5f * dot;
    __m128 result = cross * _mm_set1_ps(((s <= 0 ? 0.f : __builtin_sqrtf(s)) / len));
    result[3] = c <= 0 ? 0.f : __builtin_sqrtf(c);
    return result;
}
}

// @func 0x00961000
void sub_0961000(Unk_14e9008* self, Process* object)
{
    reinterpret_cast<ILegIk*>(self)->ILegIk::vf_20();
    self->selected = -1;
    Unk_IkGroundModel empty;
    sub_0967820(&empty);
    self->ground[0] = self->ground[1] = empty;

    U32 right = sub_07e00e0(object, 0xc00a46f7);
    U32 rightA = sub_07e00e0(object, 0xe1216d15);
    U32 rightB = sub_07e00e0(object, 0xfbe2ed54);
    U32 left = sub_07e00e0(object, 0xf273a70c);
    U32 leftA = sub_07e00e0(object, 0xd4d0e3f2);
    U32 leftB = sub_07e00e0(object, 0xce1363b3);
    auto* control = sub_07dcc00(reinterpret_cast<NdGameObject*>(object));
    auto* cache = static_cast<Unk_AnimDataSub28*>(sub_09f88d0(control));
    auto relative = [cache](U32 parent, U32 child) {
        auto* a = sub_09f6a80(cache, parent);
        auto* b = sub_09f6a80(cache, child);
        auto inv = UnkQ_Conj(a[1].m);
        return Locator(Unk_ScriptedIk::rotate(inv, b[0].m - a[0].m),
                       Unk_ScriptedIk::compose(inv, b[1].m));
    };
    self->local[0] = relative(left, leftA);
    self->secondary[0] = relative(left, leftB);
    self->local[1] = relative(right, rightA);
    self->secondary[1] = relative(right, rightB);
    self->valid[1] = self->valid[0] = false;
}

// @func 0x00961670
void sub_0961670(Unk_14e9008*, void*, Unk_14e36d0* state, Unk_Vec4& pos, float base)
{
    SpringHeight(state, 0, pos, base);
}

// @func 0x009617e0
void sub_09617e0(Unk_14e9008*, void*, Unk_14e36d0* state, Unk_Vec4& pos, float base)
{
    SpringHeight(state, 1, pos, base);
}

// @func 0x00961950
Unk_Vec4 sub_0961950(const Unk_Vec4& pos)
{
    alignas(16) U8 storage[0xd0]; // complete cast job [V 0x961950], Unk_CastJob is only the base
    auto* job = reinterpret_cast<Unk_CastJob*>(storage);
    sub_0935bc0(job);
    sub_0935c70(job, 1, 1, 2, 7, nullptr, 0);
    Unk_CastProbe90 ray = {};
    ray.field_30 = -1.f;
    ray.field_40.m = ray.field_50.m = ray.field_60.m = ray.field_70.m = _mm_setzero_ps();
    ray.m_start = pos;
    ray.m_start.m[1] += 2.5f;
    ray.m_dir.m = _mm_setr_ps(0.f, -5.f, 0.f, -5.f);
    sub_0929d40("", 0, "");
    Unk_ProbeFilter28 filter = {0x10001a};
    sub_0929fd0(job, &ray, 1, &filter, 0, 1);
    sub_0927f80(job);
    sub_092a090(job, &ray, 1);
    Unk_Vec4 out = pos;
    if (ray.field_30 >= 0.f)
        out.m[1] = ray.field_40.m[1];
    sub_0927c10(job);
    return out;
}

// @func 0x00961af0
Unk_Vec4 sub_0961af0(Unk_14e9008* self, Character* object, Unk_14e36d0* state,
                       const Unk_Vec4& plane, U32 i, const Locator& ankle, bool* planted,
                       bool, float base)
{
    const U8* record = GroundRecord(state, i);
    *planted = record[2];
    Unk_Vec4 point = CharacterPosition(object);
    auto* frame = reinterpret_cast<BoundFrame*>(const_cast<U8*>(record) + 0x10);
    if (*planted) {
        Unk_Vec4 n = AxisZ(frame->GetLocatorWs().m_rot.m);
        auto up = _mm_setr_ps(0, 1, 0, 0);
        if (UnkV_Dot3(n.m, up)[0] <= 0.3f)
            n.m = up;
        sub_0924c90(frame->GetLocatorWs().m_pos, n, ankle.m_pos,
                    ankle.m_pos.m + _mm_setr_ps(0, -1, 0, 0), nullptr, &point);
    }

    auto pos = Unk_ScriptedIk::rotate(ankle.m_rot.m, self->local[i].m_pos.m) + ankle.m_pos.m;
    auto hit = sub_0967620(&self->ground[i], pos);
    if (hit.m_hit)
        point = hit.m_pos;
    self->point[i] = point;
    self->valid[i] = true;
    Unk_Vec4 normal = AxisZ(frame->GetLocatorWs().m_rot.m);
    sub_0962030(self, state, state, normal, i, plane, Weight(self, state));
    Unk_Vec4 result = ankle.m_pos;
    result.m[1] = point.m[1];
    SpringHeight(state, i, result, base);
    float d = result.m[1] - base;
    auto target = ankle.m_pos.m + _mm_setr_ps(0, d, 0, d);
    return ankle.m_pos.m + (target - ankle.m_pos.m) * _mm_set1_ps(Weight(self, state));
}

// @func 0x00962030
void sub_0962030(Unk_14e9008* self, void*, Unk_14e36d0* state, Unk_Vec4& normal,
                 U32 i, const Unk_Vec4& plane, float weight)
{
    using Unk_ScriptedIk::compose;
    normal = sub_0962950(self, normal, plane);
    Unk_Vec4 axis = AnkleAxis(self, i);
    bool& ready = i ? state->m_ed0 : state->m_e9c;
    auto& current = i ? state->m_ef0 : state->m_eb0;
    auto& velocity = i ? state->m_f00 : state->m_ec0;
    if (!ready) {
        (i ? state->m_ee0 : state->m_ea0) = normal;
        current = normal;
        ready = true;
    } else {
        float dt = GetProcessDeltaTime();
        float k = g_1520ab8, x = dt*k;
        float decay = 1.f / (1.f + x + x*(x*0.48f) + x*(x*(x*0.235f)));
        __m128 diff = current.m - normal.m;
        __m128 step = (velocity.m + diff*_mm_set1_ps(k)) * _mm_set1_ps(dt);
        velocity.m = (velocity.m - step*_mm_set1_ps(k)) * _mm_set1_ps(decay);
        __m128 filtered = (diff + step) * _mm_set1_ps(decay) + normal.m;
        current.m = UnkV_NormalizeOr(filtered, UnkV_Dot3(filtered, filtered), normal.m);
    }

    Unk_Vec4 z = _mm_setr_ps(0, 0, 1, 0);
    auto reference = sub_0c6e230(plane, z, true);
    auto goal = sub_0c6e230(current, z, true);
    auto blended = sub_0cd19b0(reference, goal, _mm_set1_ps(weight));
    auto ankle = sub_0c6e230(axis, z, true);
    auto delta = compose(UnkQ_Conj(reference.m), blended.m);
    self->target[i].m = AxisZ(compose(ankle.m, delta));
    sub_0a17480(self->leg[i], self->leg[i]->m_joints[3]);
}

// @func 0x00962950
Unk_Vec4 sub_0962950(Unk_14e9008*, const Unk_Vec4& a, const Unk_Vec4& b)
{
    float dot = _mm_cvtss_f32(UnkV_Dot3(a.m, b.m));
    dot = dot > -1.f ? dot : -1.f;
    float angle = __builtin_acosf(dot < 1.f ? dot : 1.f);
    float degrees = angle * 57.29578f;
    if (!(degrees > 45.f))
        return a;
    float t = (degrees - 45.f) / degrees;
    float denom = sinf(angle);
    __m128 dir = b.m * _mm_set1_ps((sinf((1.f - t) * angle) / denom))
               + a.m * _mm_set1_ps((sinf(t * angle) / denom));
    return UnkV_NormalizeOr(dir, UnkV_Dot3(dir, dir), a.m);
}

// @func 0x00962ab0
void sub_0962ab0(Unk_14e9008* self, void* object, Unk_LegIkState* state,
                 const Unk_Vec4& left, const Unk_Vec4& right)
{
    reinterpret_cast<ILegIk*>(self)->ILegIk::DoLegIk(object, state, Unk_Vec4(left), Unk_Vec4(right));
    __m128 axis[2] = {AnkleAxis(self, 0), AnkleAxis(self, 1)};
    for (int i = 0; i < 2; ++i) {
        auto rotation = RotationBetween(axis[i], self->target[i].m);
        auto* chain = self->leg[i];
        sub_0a186c0(chain, chain->m_joints[3], rotation, true);
    }
}

// @func 0x00962eb0
void sub_0962eb0(Unk_14e9008* self, Character* object, Unk_14e36d0* state, bool)
{
    Finish(self);
    Unk_Vec4 origin = CharacterPosition(object);
    bool left = GroundRecord(state, 0)[0], right = GroundRecord(state, 1)[0];
    Unk_Vec4 plane = sub_0965490(object);
    auto distance = UnkV_Dot4(plane.m, _mm_blend_ps(origin.m, _mm_set1_ps(1), 8));
    Unk_Vec4 center = origin.m - plane.m * distance;
    if (!left || !right)
        return;

    Locator ankle[2];
    Unk_Vec4 point[2];
    for (int i = 0; i < 2; ++i) {
        auto* chain = self->leg[i];
        auto* joint = sub_0a17480(chain, chain->m_joints[3]);
        ankle[i] = Locator(joint[0].m, joint[1].m);
    }
    for (int i = 0; i < 2; ++i) {
        const auto& pos = ankle[i].m_pos;
        sub_0924c90(center, plane, pos, pos.m + _mm_setr_ps(0, -1, 0, 0), nullptr, &point[i]);
    }
    auto a = sub_0961af0(self, object, state, plane, 0, ankle[0], &self->planted[0], false, point[0].m[1]);
    state->sub_07ef750(self->planted[0]);
    auto b = sub_0961af0(self, object, state, plane, 1, ankle[1], &self->planted[1], false, point[1].m[1]);
    state->sub_07ef760(self->planted[1]);
    reinterpret_cast<ILegIk*>(self)->DoLegIk(object, reinterpret_cast<Unk_LegIkState*>(state), a, b);
}

// @func 0x009647e0
void sub_09647e0(Unk_14e9008* self)
{
    float left = self->height[0], right = self->height[1];
    if (left >= 0) {
        if (!(right >= 0) || right >= left)
            self->selected = 0;
        else
            self->selected = 1;
    } else if (right >= 0) {
        self->selected = 1;
    }
}

// @func 0x00964820
void sub_0964820(Unk_14e9008* self)
{
    Unk_AllocContext ctx = {11};
    auto* jobs = new (&ctx, 64) Unk_JobDesc[2];
    auto* handle = sub_0c6a5e0("", 0, "", 0);
    int count = 0;
    for (int i = 0; i < 2; ++i) {
        if (self->height[i] >= 0) {
            auto* a = new (&ctx) FindGroundArgs;
            a->previous = self->previous[i].GetLocatorWs().m_pos;
            a->current = self->frame[i].GetLocatorWs().m_pos;
            a->input = self->input[i];
            a->model = &self->ground[i];
            jobs[count++] = {MoveLegIkNewFindGroundJob, reinterpret_cast<U64>(a),
                             {reinterpret_cast<U64>(handle)}, 0};
        }
    }
    Dispatch(handle, jobs, count);
    sub_0c6b090(handle, 0, 0);
}

// @func 0x00964a20
bool sub_0964a20(Unk_14e9008*)
{
    return false;
}

// @func 0x00964a30
void MoveLegIkNewFindGroundJob(uint64_t arg)
{
    auto* a = reinterpret_cast<FindGroundArgs*>(arg);
    sub_0966c20(a->model, a->input, a->current, a->previous);
}

// @func 0x00964a50
void sub_0964a50(Unk_14e9008* self, void* state)
{
    Finish(self);
    self->job = sub_0c6a5e0("", 0, "", 0);
    Unk_AllocContext jobCtx = {11};
    auto* job = new (&jobCtx, 64) Unk_JobDesc;
    Unk_AllocContext argsCtx = {11};
    auto* a = new (&argsCtx) UpdateFeetArgs;
    for (int i = 0; i < 2; ++i) {
        auto* chain = self->leg[i];
        auto* joint = sub_0a17480(chain, chain->m_joints[3]);
        a->ankle[i] = Locator(joint[0].m, joint[1].m);
    }
    a->state = state;
    a->self = self;
    *job = {MoveLegIkNewUpdateFeetPlantedJob, reinterpret_cast<U64>(a),
            {reinterpret_cast<U64>(self->job)}, 0};
    Dispatch(self->job, job, 1);
}

// @func 0x00964b90
void MoveLegIkNewUpdateFeetPlantedJob(uint64_t arg)
{
    auto* a = reinterpret_cast<UpdateFeetArgs*>(arg);
    void* state = a->state;
    Unk_14e9008* self = a->self;
    Locator left = a->ankle[0], right = a->ankle[1];
    sub_09631f0(self, state, false, left, right);
}

// @func 0x00964be0
Unk_14e9008::Unk_14e9008() : table(vt_014e9008 + 2), job(nullptr)
{
    sub_0967820(&ground[0]);
    sub_0967820(&ground[1]);
    selected = -1;
}

// @func 0x00964c60
void sub_0964c60(Unk_14e9008* self)
{
    self->table = vt_014e9008 + 2;
    Finish(self);
}

// @func 0x00964ca0
void sub_0964ca0(Unk_14e9008* self)
{
    self->table = vt_014e9008 + 2;
    // The deleting path releases the job without clearing its slot.
    if (self->job)
        sub_0c6b090(self->job, 0, 0);
    sub_0c81050(self);
}

// INFERRED: an inline helper returning the frame's world position by value; the frame
// order of 0x964ce0 (locator above the position copy) shows a by-value step [V 0x964d2f].
static inline Unk_Vec4 FramePosWs(BoundFrame& frame)
{
    return frame.GetLocatorWs().m_pos;
}

// @func 0x00964ce0
Unk_IkGroundHit sub_0964ce0(Unk_14e9008* self)
{
    I32 i = self->selected;
    if (i >= 0)
        return sub_0967620(&self->ground[i], FramePosWs(self->frame[i]));
    Unk_IkGroundHit result;
    result.m_hit = false;
    return result;
}

// @func 0x00964d50
void sub_0964d50(Unk_14e9008* self, Unk_IkGroundHit* hits)
{
    for (int i = 0; i < 2; ++i) {
        if (self->height[i] >= 0)
            hits[i] = sub_0967620(&self->ground[i], FramePosWs(self->frame[i]));
        else
            hits[i].m_hit = false;
    }
}

// @func 0x00964e20
void sub_0964e20()
{
    // Q14: written 3280 first; the scheduler emits the 3288 pair first [V 0x964e47].
    g_16e3280[0] = 0x14643f16;
    g_16e3280[1] = 0x2195b1f1;
    g_16e3288[0] = 0xd4d0e3f2;
    g_16e3288[1] = 0xe1216d15;
    g_16e3290[0] = 0xce1363b3;
    g_16e3290[1] = 0xfbe2ed54;
    sub_0002570(&g_16e3298, "MoveLegIkNewFindGroundJob", MoveLegIkNewFindGroundJob);
    sub_0002570(&g_16e32b0, "MoveLegIkNewUpdateFeetPlantedJob", MoveLegIkNewUpdateFeetPlantedJob);
}


namespace {
inline void SelectFirstPlant(Unk_14e9008* self)
{
    float l = self->height[0], r = self->height[1];
    if (l >= 0.f)
        self->selected = (r >= 0.f && r < l) ? 1 : 0;
    else if (r >= 0.f)
        self->selected = 1;
}

inline float ClampPlantPhase(float t)
{
    return t <= 1.f ? (t >= 0.f ? t : 0.f) : 1.f;
}

inline void CheckFootGround(Unk_14e9008* self, U32 i, const Unk_Vec4& pos)
{
    auto* model = &self->ground[i];
    if (sub_0967810(model)) {
        auto hit = sub_0967620(model,pos);
        auto closest = hit.m_hit ? hit.m_pos : sub_0967b60(model,pos);
        __m128 d = pos.m - closest.m;
        if (!(UnkV_Dot3(d,d)[0] <= .49f)) {
            Unk_IkGroundModel cleared;
            sub_0967820(&cleared);
            *model = cleared;
        }
    }
    if (self->valid[i] && sub_0967810(model))
        sub_0967860(model,self->point[i]);
}
}

// @func 0x009631f0
void sub_09631f0(Unk_14e9008* self, void* state, bool, Locator& left, Locator& right)
{
    auto* actor = (Character*)state;
    auto* ctrl = sub_07dcc00(actor);
    auto* info = *(const U8**)((U8*)ctrl + 0x18);
    auto* source = *(const void* const*)(info + 0x18);
    auto* layer = (Unk_AnimStateLayer*)sub_09fade0(ctrl);
    auto* inst = sub_09fbd30(layer);
    ScopedTempAllocator temp("",0,"");
    // Use the animation snapshot embedded at instance+0x90. Only the private
    // copy is stepped, so the two lookahead samples leave live phases intact.
    auto* live = (Unk_AnimStateSnapshot*)((U8*)inst + 0x90);
    U32 originalSize = live->m_pHeap->m_numBytes;
    U32 bytes = 0, nodes = 0;
    live->sub_0a066f0(&bytes,&nodes);
    bytes += sub_0988990();
    if (!g_1520abc) {
        bytes = originalSize;
        nodes = live->m_pHeap->GetMaxNodeCount();
    }
    Unk_SnapshotNodeHeap heap;
    Unk_AnimStateSnapshot snap = *live;
    auto* memory = new U8[bytes];
    heap.Init(memory,bytes,nodes,123);
    if (g_1520abc) {
        auto* root = live->GetNodeByIndex(live->m_rootIndex);
        snap.m_rootIndex = root->Clone(&heap,live->m_pHeap);
    } else {
        auto* old = live->m_pHeap->m_reloHeap.m_pRecords;
        __builtin_memcpy(memory,old,originalSize);
        uintptr_t lo = (uintptr_t)old;
        heap.Relocate((intptr_t)((uintptr_t)memory-lo),lo,lo+originalSize);
    }
    snap.m_pHeap = &heap;
    auto* key = (Unk_AnimEvalKey*)sub_09fa790(ctrl);
    auto* context = *(const void* const*)(info + 0x20);
    auto binding = actor->sub_07cdf80();
    float phase = inst->sub_09e2e50();
    float end = phase + 2.f * snap.m_88;
    float wrap = ClampPlantPhase(end-1.f);
    for (int i=0; i<2; ++i) {
        float gap = self->height[i] - phase;
        if (gap <= 0.f || gap > .5f)
            self->countdown[i] = .2f;
        else if (self->countdown[i] > 0.f)
            self->countdown[i] -= GetProcessDeltaTime();
    }
    self->height[0] = self->height[1] = -1.f;
    self->selected = -1;
    auto base = actor->m_boundFrame.GetLocatorWs();
    sub_0963e60(self,&snap,base,inst->sub_09e2d40(),source,key,context,binding,
                phase,ClampPlantPhase(end));
    SelectFirstPlant(self);
    if (wrap > 0 && (self->height[0] < 0 || self->height[1] < 0)) {
        U32 rootId = 0x76655cc5;
        auto sample = [&](float t) {
            alignas(16) Unk_AnimEvalResult result;
            snap.RefreshPhasesAndBlends(true,key,t);
            snap.Evaluate(key,&rootId,1,&result,false,false,nullptr,false,phase);
            return Locator(_mm_load_ps((float*)&result.m_bytes[32]),_mm_load_ps((float*)&result.m_bytes[16]));
        };
        auto from = sample(phase);
        auto to = sample(1.f);
        __m128 delta = UnkQ_InvRotate(from.m_rot.m,to.m_pos.m - from.m_pos.m);
        __m128 inv = _mm_xor_ps(from.m_rot.m,_mm_setr_ps(-0.f,-0.f,-0.f,0.f));
        Locator next(base.m_pos.m + UnkQ_Rotate(base.m_rot.m,delta),
                     UnkQ_Mul(base.m_rot.m,UnkQ_Mul(inv,to.m_rot.m)));
        sub_0963e60(self,&snap,next,inst->sub_09e2d40(),source,key,context,binding,0.f,wrap);
        if (self->selected < 0)
            SelectFirstPlant(self);
    }
    self->input[0].m = UnkQ_Rotate(left.m_rot.m,self->local[0].m_pos.m) + left.m_pos.m;
    self->input[1].m = UnkQ_Rotate(right.m_rot.m,self->local[1].m_pos.m) + right.m_pos.m;
    if (self->height[0] >= 0.f || self->height[1] >= 0.f)
        sub_0964820(self);
    CheckFootGround(self,0,base.m_pos);
    CheckFootGround(self,1,base.m_pos);
}


namespace {
// [V] The Evaluate output is 0x30 bytes, with rotation at +0x10 and translation at +0x20.
inline Locator LegSampleLocator(const Unk_AnimEvalResult& result)
{
    return Locator(_mm_loadu_ps(reinterpret_cast<const float*>(result.m_bytes + 0x20)),
                   _mm_loadu_ps(reinterpret_cast<const float*>(result.m_bytes + 0x10)));
}
inline Locator LegRelativeSample(const Locator& a, const Locator& b)
{
    auto inverse = UnkQ_Conj(a.m_rot.m);
    return Locator(Unk_ScriptedIk::rotate(inverse, b.m_pos.m - a.m_pos.m),
                   Unk_ScriptedIk::compose(inverse, b.m_rot.m));
}
}

// @func 0x00963e60
void sub_0963e60(Unk_14e9008* self, Unk_AnimStateSnapshot* snap,
                 const Locator& base, const BoundFrame& frame, const void* source,
                 Unk_AnimEvalKey* key, const void* context, const Unk_Binding& binding,
                 float start, float end)
{
    ScopedTempAllocator temp("", 0, "");
    Unk_Tu1126Array events;
    sub_0a0cbe0(&events);
    sub_0a0cbf0(&events, 200);
    snap->sub_09d0050(key, false, true, false, reinterpret_cast<Unk_AnimPhaseOut*>(&events), start, end);

    const U32 rootId = 0x76655cc5;
    auto evaluate = [&](const U32* id, Unk_AnimEvalResult& out, float phase) {
        return snap->Evaluate(key, id, 1, &out, snap->m_flip, false, nullptr, false, phase);
    };
    snap->RefreshPhasesAndBlends(true, key, start);
    alignas(16) Unk_AnimEvalResult initial;
    evaluate(&rootId, initial, start);

    for (U32 n = 0; n < events.m_count; ++n) {
        auto record = static_cast<U8*>(sub_0a0ccd0(&events, n));
        auto data = *reinterpret_cast<void**>(record + 8);
        if (sub_0a0c2a0(data) != 0x6ea107c4 || sub_0a0c410(data) != 3)
            continue;
        auto skel = static_cast<const U32*>(source)[0x50 / 4];
        auto entry = sub_09d7100(skel, static_cast<const U32*>(context)[1],
                                *reinterpret_cast<U32*>(record), true);
        if (!entry)
            continue;
        float duration = sub_09dc0a0(entry->field_28, 1.f);
        float time = sub_0a0c2b0(data);
        auto tag = sub_0a0c330(data, 0xb726ce12);
        if (!tag)
            continue;
        float phase = time / duration;
        U32 id = sub_09d4640(tag);
        for (U32 i = 0; i < 2; ++i) {
            U32 side = snap->m_flip ? 1 - i : i;
            if (id != g_16e3288[side] && id != g_16e3290[side])
                continue;
            if (!(self->height[i] < 0))
                continue;

            snap->RefreshPhasesAndBlends(true, key, phase);
            alignas(16) Unk_AnimEvalResult sample;
            evaluate(&rootId, sample, phase);
            Locator delta = LegRelativeSample(LegSampleLocator(initial), LegSampleLocator(sample));
            Locator root = Unk_ScriptedIk::world(base, delta);
            if (snap->m_flags & 8) {
                const U32 anchorId = 0xeb87513f;
                evaluate(&anchorId, sample, phase);
                auto anchor = LegSampleLocator(sample);
                auto inverse = UnkQ_Conj(anchor.m_rot.m);
                Locator local(Unk_ScriptedIk::rotate(inverse, _mm_setzero_ps() - anchor.m_pos.m), inverse);
                root = Unk_ScriptedIk::world(const_cast<BoundFrame&>(frame).GetLocatorWs(), local);
            }

            // [V] 0x1512fd0 points at g_16e3280. Only a successful foot sample commits the phase.
            if (evaluate(&g_16e3280[side], sample, phase) != 1)
                continue;
            self->height[i] = phase;
            self->previous[i] = BoundFrame(root, binding);
            Locator foot = Unk_ScriptedIk::world(root, LegSampleLocator(sample));
            self->frame[i] = BoundFrame(Unk_ScriptedIk::world(foot, self->local[i]), binding);
            if (self->height[0] >= 0 && self->height[1] >= 0)
                return;
        }
    }
}
