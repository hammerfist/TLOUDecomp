// shared/src/gamelib/ndphys/rope/rope2.cpp, TU 967, 0x94a160..0x94f37b.
// 46 functions. Agent phys8. [N] Path and key point terminology from assertions.
// [V] Particle arrays and solver entry points shared with TUs 969, 970, 1007, 1008.
// Public void* entry points preserve the TU 808 declarations for the embedded rope.
#include "unk/game-object.h"
#include "unk/ndphys.h"
#include "unk/msg.h"
#include "unk/assert.h"
#include <string.h>
#include <math.h>
inline void* operator new(size_t, void* p) noexcept { return p; }

void* sub_0c810b0(size_t size, uint32_t align);
float g_1520a7c = 0.5f, g_1520a80 = 0.3f, g_1520a84 = 0.3f, g_1520a88 = 0.8f;
float g_1520a8c = 0.1f, g_1520a90 = 1.0f, g_1520a94 = 0.3f;
float g_1520a98 = 0.05f, g_1520a9c = 0.01f;
uint32_t g_1520aa0 = 20;
bool g_1520aa8 = true;
float g_16e2794;

namespace {
const char kFile[] = "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/ndphys/rope/rope2.cpp";
const char kDistance[] = "ropeDist < m_pRopeDist[m_numPoints-1] + 0.01f";
template<class T> T* Allocate(uint32_t count)
{
    return (T*)sub_0c810b0(count*sizeof(T),16);
}

inline uint32_t Find(const float* distances, uint32_t count, float d)
{
    uint32_t i = 1;
    while (i < count && d > distances[i]) ++i;
    return i;
}

inline __m128 Interpolate(const __m128* values, const float* distances, uint32_t i, float d)
{
    float t = (d-distances[i-1])/(distances[i]-distances[i-1]);
    return values[i-1]+(values[i]-values[i-1])*_mm_set1_ps(t);
}

template<class T> inline void Relocate(T*& p, intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    uintptr_t x = (uintptr_t)p;
    if (x < hi && x >= lo && x) p = (T*)(x+delta);
}
}

// @func 0x0094a1d0
void sub_094a1d0(Unk_Rope2* r)
{
    r->active = false;
    r->field_49 = false;
    r->asleep = false;
    r->mask = 0xfffffe;
}

// @func 0x0094a160
void sub_094a160(void* p)
{
    auto r = (Unk_Rope2*)p;
    r->owner.m_pRec = nullptr;
    r->owner.m_id = 0;
    r->field_58 = nullptr;
    r->positions = r->velocities = r->previous = r->field_b8 = nullptr;
    r->contacts = nullptr;
    r->flags = nullptr;
    r->bounds.m_min = _mm_set1_ps(__FLT_MAX__);
    r->bounds.m_max = _mm_set1_ps(-__FLT_MAX__);
    r->receiver = nullptr;
    sub_094a1d0(r);
}

// @func 0x0094aa30
void sub_094aa30(Unk_Rope2* r)
{
    __m128 lo = r->positions[0], hi = lo;
    for (uint32_t i = 0; i < r->count; ++i) {
        __m128 pos = r->positions[i], prev = r->previous[i], next = pos+r->step*r->velocities[i];
        lo = _mm_min_ps(_mm_min_ps(_mm_min_ps(lo,pos),prev),next);
        hi = _mm_max_ps(_mm_max_ps(_mm_max_ps(hi,pos),prev),next);
    }
    __m128 margin = _mm_set1_ps(r->radius+0.001f);
    r->bounds.m_min = _mm_min_ps(_mm_min_ps(_mm_set1_ps(__FLT_MAX__),lo),hi)-margin;
    r->bounds.m_max = _mm_max_ps(_mm_max_ps(_mm_set1_ps(-__FLT_MAX__),lo),hi)+margin;
}

// @func 0x0094a1f0
void sub_094a1f0(Unk_Rope2* r, Process* owner, float length, float radius, float spacing)
{
    sub_094a1d0(r);
    r->owner.m_pRec = owner ? owner->m_pHandle : nullptr;
    r->owner.m_id = owner ? owner->field_8c : 0;
    r->length = length;
    r->radius = radius;
    r->field_18 = 0;
    r->field_1c = g_1520a80;
    r->field_20 = g_1520a84;
    r->stiffness = g_1520a8c;
    r->anglePerUnit = g_16e2794;
    r->field_2c = g_1520a90;
    r->field_30 = 1;
    r->field_34 = 1;
    r->spacing = spacing;
    r->iterationScale = g_1520a94;
    r->field_4c = 0;
    r->keyTolerance = spacing*g_1520a7c;
    r->capacity = (uint32_t)(int64_t)(length/r->keyTolerance + 1.5f);
    r->keyCapacity = r->capacity < 30 ? r->capacity : 30;
    r->positions = Allocate<__m128>(r->capacity);
    r->velocities = Allocate<__m128>(r->capacity);
    r->previous = Allocate<__m128>(r->capacity);
    r->field_b8 = Allocate<__m128>(r->capacity);
    r->distances = Allocate<float>(r->capacity);
    auto contacts = Allocate<Unk_RopeContacts>(r->capacity);
    for (uint32_t i = 0; i < r->capacity; ++i) new (contacts+i) Unk_RopeContacts;
    r->contacts = contacts;
    r->flags = Allocate<uint8_t>(r->capacity);
    r->keyPositions = Allocate<__m128>(r->keyCapacity);
    r->keyVelocities = Allocate<__m128>(r->keyCapacity);
    r->keyDistances = Allocate<float>(r->keyCapacity);
    r->keyFlags = Allocate<uint8_t>(r->keyCapacity);
    r->edgePositions = Allocate<__m128>(r->capacity);
    r->edgeDistances = Allocate<float>(r->capacity);
    r->edgeFlags = Allocate<uint8_t>(r->capacity);
    r->ignoredCount = 0;
    r->ignored = new RigidBodyHandle[10];
    r->receiver = new Unk_1008Receiver;
    r->field_180 = _mm_setzero_ps();
    r->idleFrames = 0;
    r->mask = 0xfffffe;
    r->asleep = false;
    r->field_4b = false;

    auto resolve = [r]() { return Unk_ProcessFromHandle(r->owner.m_pRec,r->owner.m_id); };
    if (resolve() && sub_07cd6c0(resolve()))
        sub_07cd6c0(resolve())->m_boundFrame.GetLocatorWs();

    r->distances[0] = 0;
    r->count = 1;
    uint32_t intervals = (uint32_t)(int64_t)(r->length/r->spacing + 0.5f);
    if (intervals != 1) {
        float stride = r->length/(int32_t)intervals;
        for (uint32_t i = 1; i < intervals; ++i)
            r->distances[i] = stride*i;
        r->count = intervals;
    }
    r->distances[r->count++] = r->length;
    memset(r->velocities,0,r->capacity*sizeof(__m128));
    memset(r->field_b8,0,r->capacity*sizeof(__m128));
    memset(r->contacts,0,r->capacity*sizeof(Unk_RopeContacts));
    r->keyCount = 0;
    r->edgeCount = 0;
    r->prevStep = r->prevInverseStep = _mm_setzero_ps();
    sub_094aa30(r);
    r->field_58 = "";
    r->active = true;
}

// @func 0x0094ab30
void sub_094ab30(Unk_Rope2* r, const __m128* a, const __m128* b)
{
    r->positions[0] = *a;
    for (uint32_t i = 1; i < r->count-1; ++i)
        r->positions[i] = *a+(*b-*a)*_mm_set1_ps(r->distances[i]/r->length);
    r->positions[r->count-1] = *b;
    memcpy(r->previous,r->positions,r->count*sizeof(__m128));
}

// @func 0x0094abe0
void sub_094abe0(Unk_Rope2* r)
{
    memcpy(r->previous,r->positions,r->count*sizeof(__m128));
    memset(r->velocities,0,r->count*sizeof(__m128));
    memset(r->field_b8,0,r->count*sizeof(__m128));
}

// @func 0x0094ac40
void sub_094ac40(void* p, int64_t delta, uintptr_t lo, uintptr_t hi)
{
    auto r = (Unk_Rope2*)p;
    Relocate(r->receiver,delta,lo,hi);
    Relocate(r->positions,delta,lo,hi);
    Relocate(r->velocities,delta,lo,hi);
    Relocate(r->previous,delta,lo,hi);
    Relocate(r->field_b8,delta,lo,hi);
    Relocate(r->distances,delta,lo,hi);
    Relocate(r->contacts,delta,lo,hi);
    Relocate(r->flags,delta,lo,hi);
    Relocate(r->keyPositions,delta,lo,hi);
    Relocate(r->keyVelocities,delta,lo,hi);
    Relocate(r->keyDistances,delta,lo,hi);
    Relocate(r->keyFlags,delta,lo,hi);
    Relocate(r->edgePositions,delta,lo,hi);
    Relocate(r->edgeDistances,delta,lo,hi);
    Relocate(r->edgeFlags,delta,lo,hi);
    Relocate(r->ignored,delta,lo,hi);
}

// @func 0x0094ae40
Unk_Vec4 sub_094ae40(void* p, float d)
{
    auto r = (Unk_Rope2*)p;
    uint32_t i = Find(r->distances,r->count,d);
    if (i < r->count) return Interpolate(r->positions,r->distances,i,d);
    RECON_ASSERT(d < r->distances[r->count-1]+0.01f,kDistance,kFile,"GetPos",222);
    return r->positions[r->count-1];
}

// @func 0x0094af50
Unk_Vec4 sub_094af50(Unk_Rope2* r, float d)
{
    uint32_t i = Find(r->distances,r->count,d);
    if (i < r->count) return Interpolate(r->velocities,r->distances,i,d);
    RECON_ASSERT(d < r->distances[r->count-1]+0.01f,kDistance,kFile,"GetVel",237);
    return r->velocities[r->count-1];
}

// @func 0x0094b060
Unk_Vec4 sub_094b060(Unk_Rope2* r, float d)
{
    uint32_t i = Find(r->keyDistances,r->keyCount,d);
    if (i < r->keyCount) return Interpolate(r->keyVelocities,r->keyDistances,i,d);
    return r->keyVelocities[r->keyCount-1];
}

// @func 0x0094b100
void SetKeyframedPosWithFlags(Unk_Rope2* r, float d, const __m128* pos, const __m128* vel, uint8_t flags)
{
    uint32_t i = 0;
    while (i < r->keyCount && d > r->keyTolerance+r->keyDistances[i]) ++i;
    if (i == r->keyCount) {
        RECON_ASSERT(r->keyCount < r->keyCapacity,"m_numKeyPoints < m_maxNumKeyPoints",kFile,
                     "SetKeyframedPosWithFlags",267);
        ++r->keyCount;
    } else if (__builtin_fabsf(d-r->keyDistances[i]) > r->keyTolerance) {
        RECON_ASSERT(r->keyCount < r->keyCapacity,"m_numKeyPoints < m_maxNumKeyPoints",kFile,
                     "SetKeyframedPosWithFlags",272);
        memmove(r->keyDistances+i+1,r->keyDistances+i,4*(r->keyCount-i));
        memmove(r->keyPositions+i+1,r->keyPositions+i,16*(r->keyCount-i));
        memmove(r->keyVelocities+i+1,r->keyVelocities+i,16*(r->keyCount-i));
        memmove(r->keyFlags+i+1,r->keyFlags+i,r->keyCount-i);
        ++r->keyCount;
    } else if (d > r->keyDistances[i]) {
        return;
    }
    r->keyDistances[i] = d;
    r->keyPositions[i] = *pos;
    r->keyVelocities[i] = *vel;
    r->keyFlags[i] = flags|1;
}

// @func 0x0094b320
void sub_094b320(float d, void* p, const void* a, const void* b, uint8_t flags)
{
    SetKeyframedPosWithFlags((Unk_Rope2*)p,d,(const __m128*)a,(const __m128*)b,flags|8);
}

// @func 0x0094b330
void sub_094b330(float d, void* p, const Unk_Vec4* pos, uint32_t flags)
{
    __m128 zero = _mm_setzero_ps();
    SetKeyframedPosWithFlags((Unk_Rope2*)p,d,&pos->m,&zero,flags);
}

// @func 0x0094b360
Unk_Vec4 GetStraightPos(Unk_Rope2* r, float d)
{
    uint32_t i = Find(r->edgeDistances,r->edgeCount,d);
    RECON_ASSERT(i < r->edgeCount,"ii < m_numEdgePoints",kFile,"GetStraightPos",311);
    return Interpolate(r->edgePositions,r->edgeDistances,i,d);
}

float sub_08e41b0();
void sub_08e41d0(Unk_Vec4*);
static inline Unk_Vec4 Gravity967()
{
    Unk_Vec4 g;
    sub_08e41d0(&g);
    return g;
}

namespace {
// Q14: the original adds the swapped pair first (UnkV_Dot3P).
inline float Distance(__m128 v) { return UnkV_SafeSqrt(UnkV_Dot3P(v,v))[0]; }
inline float EdgeLength(Unk_Rope2* r, __m128 pos, __m128 end, float a, float b)
{
    uint32_t i = 0;
    while (i < r->edgeCount && a > r->edgeDistances[i]) ++i;
    float length = 0;
    for (; i < r->edgeCount && b > r->edgeDistances[i]; ++i) {
        length += Distance(r->edgePositions[i]-pos);
        pos = r->edgePositions[i];
    }
    return length+Distance(end-pos);
}
}

// @func 0x0094b440
float sub_094b440(Unk_Rope2* r, float a, float b)
{
    __m128 start = sub_094ae40(r,a).m;
    __m128 end = sub_094ae40(r,b).m;
    return EdgeLength(r,start,end,a,b);
}

// @func 0x0094b7c0
float sub_094b7c0(Unk_Rope2* r, const __m128* start, const __m128* end, float a, float b)
{
    return EdgeLength(r,*start,*end,a,b);
}

// @func 0x0094c050
void sub_094c050(void* p)
{
    auto r = (Unk_Rope2*)p;
    r->asleep = false;
    r->idleFrames = 0;
}

// @func 0x0094e390
void sub_094e390(Unk_Rope2* r, uint32_t first, uint32_t last, const __m128* step)
{
    if (first <= last) {
        __m128 inv = UnkV_RecipNR(*step);
        for (uint32_t i = first; i <= last; ++i)
            if (!(r->flags[i] & 1))
                r->velocities[i] = inv*(r->positions[i]-r->previous[i]);
    }
    sub_097f8b0(r,first,last);
}

// @func 0x0094e420
__m128 sub_094e420(Unk_Rope2* r)
{
    __m128 hash = _mm_setzero_ps();
    for (uint32_t i = 0; i < r->count; ++i) {
        auto planes = (const __m128*)&r->contacts[i];
        for (int j = 0; j < 4; ++j)
            hash = _mm_xor_ps(_mm_permute_ps(hash,0x93),planes[j]);
    }
    return hash;
}

// @func 0x0094e480
Unk_Vec4 sub_094e480(Unk_Rope2* r)
{
    __m128 max = _mm_setzero_ps();
    for (uint32_t i = 0; i < r->count; ++i)
        max = _mm_max_ps(max,UnkV_Abs(r->velocities[i]));
    return UnkV_Splat0(UnkV_HSum3P(max)); // Q14: swapped-pair add order
}

// @func 0x0094e4f0
void sub_094e4f0(Unk_Rope2*, const __m128* points, float* distances, const uint8_t* flags,
                 void*, const uint32_t* count)
{
    int32_t prev = -1;
    for (uint32_t i = 0; i < *count; ++i) {
        if (!(flags[i] & 1)) continue;
        if (prev >= 0 && (flags[i] & 2)) {
            float total = 0;
            for (uint32_t j = prev+1; j <= i; ++j)
                total += Distance(points[j-1]-points[j]);
            float scale = (distances[i]-distances[prev])/total;
            float length = 0;
            for (uint32_t j = prev+1; j < i; ++j) {
                length += Distance(points[j-1]-points[j]);
                distances[j] = distances[prev]+scale*length;
            }
        }
        prev = i;
    }
}

// @func 0x0094e700
void sub_094e700(Unk_Rope2* r, const __m128* a, const __m128* b)
{
    r->bounds.m_min = _mm_set1_ps(__FLT_MAX__);
    r->bounds.m_max = _mm_set1_ps(-__FLT_MAX__);
    r->bounds.m_min = _mm_min_ps(r->bounds.m_min,*a);
    r->bounds.m_max = _mm_max_ps(r->bounds.m_max,*a);
    r->bounds.m_min = _mm_min_ps(r->bounds.m_min,*b);
    __m128 margin = _mm_set1_ps(r->radius+0.001f);
    __m128 hi = _mm_max_ps(r->bounds.m_max,*b);
    r->bounds.m_min -= margin;
    r->bounds.m_max = hi+margin;
}

// @func 0x0094e780
Unk_Vec4 sub_094e780(Unk_Rope2* r)
{
    __m128 sum = _mm_setzero_ps();
    for (uint32_t i = 0; i < r->count; ++i)
        sum += r->velocities[i]*r->velocities[i];
    return UnkV_Splat0(UnkV_HSum3P(sum)); // Q14: swapped-pair add order
}

// @func 0x0094e7e0
Unk_Vec4 sub_094e7e0(Unk_Rope2* r)
{
    __m128 g = Gravity967().m;
    __m128 sum = _mm_setzero_ps();
    for (uint32_t i = 0; i < r->count; ++i)
        sum -= _mm_castsi128_ps(_mm_and_si128(_mm_castps_si128(g),_mm_set_epi32(0,-1,-1,-1)))*
               _mm_blend_ps(r->positions[i],_mm_set1_ps(1),8);
    return UnkV_Splat1(sum);
}

// @func 0x0094e870
void sub_094e870(Unk_Rope2*) {}

// @func 0x0094e880
void sub_094e880(Unk_Rope2* r, uint32_t first, uint32_t last, const __m128* step, const __m128* initial)
{
    __m128 inv = UnkV_RecipNR(*step);
    for (uint32_t i = first; i < last; ++i) {
        if (r->flags[i] & 1) continue;
        __m128 adjust = (r->positions[i+1]-initial[i+1])*_mm_set1_ps(g_1520a88);
        r->velocities[i] = inv*(r->positions[i]-r->previous[i])-inv*adjust;
    }
    if (!(r->flags[last] & 1))
        r->velocities[last] = inv*(r->positions[last]-r->previous[last]);
    sub_097f8b0(r,first,last);
}

// @func 0x0094e990
void sub_094e990(Unk_Rope2* r, uint32_t first, uint32_t last)
{
    __m128 factor = _mm_min_ps(_mm_set1_ps(1),_mm_set1_ps(r->field_2c)*r->step);
    for (uint32_t i = 0; i < r->count; ++i)
        if (!(r->flags[i] & 1))
            sub_09507a0(r->contacts+i,r->velocities+i,&factor);
    sub_097f8b0(r,first,last);
}

// @func 0x0094ea40
void sub_094ea40(Unk_Rope2* r)
{
    for (uint32_t i = 0; i < r->count; ++i)
        if (r->flags[i] & 1)
            r->velocities[i] = (r->positions[i]-r->previous[i])*r->inverseStep;
}

// @func 0x0094ef40
void sub_094ef40(Unk_Rope2* r)
{
    // [V 0x94ef80] Inclusive upper bound here and at 0x94eff0.
    const uint8_t* flags = r->flags;   // loaded once [V 0x94ef40]
    for (uint32_t i = 0; i <= r->count; ++i)
        if (!(flags[i] & 1)) r->previous[i] = r->positions[i];
}

// @func 0x0094ef90
void sub_094ef90(Unk_Rope2* r)
{
    memcpy(r->field_b8,r->velocities,r->count*sizeof(__m128));
}

// @func 0x0094efb0
void sub_094efb0(Unk_Rope2* r)
{
    const uint8_t* flags = r->flags;
    for (uint32_t i = 0; i <= r->count; ++i)
        if (flags[i] & 1) r->previous[i] = r->positions[i];
}

// @func 0x0094f000
void sub_094f000(Unk_Rope2* r, uint32_t first, uint32_t last, const __m128* step)
{
    // Q14: Use the rope flag table captured at the start of this pass.
    const auto* flags = r->flags;
    for (uint32_t i = first; i <= last; ++i)
        if (!(flags[i] & 3)) r->positions[i] += r->velocities[i] * *step;
}

// @func 0x0094f1e0
bool sub_094f1e0(Unk_Rope2* r, RigidBody* body)
{
    for (uint32_t i = 0; i < r->ignoredCount; ++i)
        if (r->ignored[i].ToBody() == body) return true;
    return false;
}

static inline void RemoveBody(Unk_Rope2* r, uint32_t i)
{
    --r->ignoredCount;
    memmove(r->ignored+i,r->ignored+i+1,(r->ignoredCount-i)*sizeof(RigidBodyHandle));
}

// @func 0x0094f250
void sub_094f250(Unk_Rope2* r)
{
    for (uint32_t i = 0; i < r->ignoredCount; ) {
        if (r->ignored[i].ToBody()) ++i;
        else RemoveBody(r,i);
    }
}

// @func 0x0094f050
void sub_094f050(void* p, void* body)
{
    auto r = (Unk_Rope2*)p;
    if (sub_094f1e0(r,(RigidBody*)body)) return;
    // [V 0x94f0aa] The unsigned branch skips cleanup and assertion when already full.
    if (r->ignoredCount && r->ignoredCount <= 9) {
        sub_094f250(r);
        RECON_ASSERTF(r->ignoredCount < 10,"m_numIgnoreCollisionBodies < kMaxNumIgnoreCollisionBodies",
                     kFile,"AddIgnoreCollisionBody",1268,
                     "Too many Rope ignore collision bodies. Increase kMaxNumIgnoreCollisionBodies");
    }
    auto& out = r->ignored[r->ignoredCount];
    RigidBodyHandle h;
    sub_0a6dec0(&h,(RigidBody*)body);
    out.m_id = h.m_id;
    out.m_pBody = h.m_pBody;
    ++r->ignoredCount;
}

// @func 0x0094f2f0
void sub_094f2f0(void* p, void* body)
{
    auto r = (Unk_Rope2*)p;
    for (uint32_t i = 0; i < r->ignoredCount; ++i) {
        if (r->ignored[i].ToBody() == body) {
            RemoveBody(r,i);
            return;
        }
    }
}

extern uint8_t g_16e2798[];

// @func 0x0094eab0
void sub_094eab0(Unk_Rope2* r, uint32_t first, uint32_t last, const __m128* step)
{
    __m128 damping = _mm_set1_ps(r->field_1c);
    __m128 drag = _mm_set1_ps(r->field_20);
    __m128 dt = *step;
    __m128 gravity = (_mm_set1_ps(r->field_30)*Gravity967().m) * *step;
    const auto d = r->distances;
    const auto p = r->positions;
    auto v = r->velocities;
    __m128 w = _mm_set1_ps(d[first+1]-d[first]);
    __m128 center = p[first]*w, mean = v[first]*w;
    for (uint32_t i = first+1; i < last; ++i) {
        w = _mm_set1_ps(d[i+1]-d[i-1]);
        center += p[i]*w;
        mean += v[i]*w;
    }
    w = _mm_set1_ps(d[last]-d[last-1]);
    float span = d[last]-d[first];
    __m128 norm = UnkV_RecipNR(_mm_set1_ps(span+span));
    center = (center+p[last]*w)*norm + _mm_setzero_ps();
    mean = (mean+v[last]*w)*norm;

    // [V 0x94ec7e] Symmetric inertia matrix. Its inverse is multiplied by a
    // literal zero angular momentum vector at 0x94edb8, including for non-finite terms.
    float xx = 0, yy = 0, zz = 0, xy = 0, xz = 0, yz = 0;
    for (uint32_t i = first; i <= last; ++i) {
        __m128 offset = p[i]-center;
        float x = offset[0], y = offset[1], z = offset[2];
        xx += y*y+z*z;
        yy += x*x+z*z;
        zz += x*x+y*y;
        xy += y*(0-x);
        xz += z*(0-x);
        yz += z*(0-y);
    }
    float det = xx*yy*zz - yz*(xx*yz) - xz*(xz*yy) - xy*(xy*zz) + (xy+xy)*xz*yz;
    __m128 omega = _mm_setzero_ps();
    if (det > __FLT_EPSILON__) {
        float inv = 1/det;
        float a = (yy*zz-yz*yz)*inv*0.0f;
        float b = (xz*yz-xy*zz)*inv*0.0f;
        float c = (xx*zz-xz*xz)*inv*0.0f;
        float e = (xy*yz-xz*yy)*inv*0.0f;
        float f = (xy*xz-xx*yz)*inv*0.0f;
        float h = (xx*yz-xy*xy)*inv*0.0f;
        omega = _mm_setr_ps(e+(a+b),f+(b+c),h+(e+f),f+(b+c));
    }
    __m128 one = _mm_set1_ps(1);
    damping = _mm_min_ps(one,dt*damping);
    drag *= dt;
    for (uint32_t i = first; i <= last; ++i) {
        if (r->flags[i] & 3) continue;
        __m128 offset = p[i]-center;
        __m128 spin = _mm_permute_ps(omega*_mm_permute_ps(offset,9)-_mm_permute_ps(omega,9)*offset,9);
        __m128 speed = gravity+v[i];
        speed -= damping*((speed-mean)-spin);
        v[i] = speed*UnkV_RsqrtNR(drag*UnkV_Dot3(speed,speed)+one);
    }
}

// @func 0x0094da90
void sub_094da90(Unk_Rope2* r)
{
    uint32_t n = r->count;
    if (n == 1) return;
    uint32_t i = 0;
    do {
        while (i < n && (r->flags[i] & 3)) ++i;
        if (i == n) break;
        uint32_t first = i ? i-1 : 0;
        if (i <= 1) i = 1;
        while (i < n && !(r->flags[i] & 3)) ++i;
        if (i == n) i = first < n-1 ? n-1 : n;
        if (i > first && i < n) {
            __m128 dt = r->step;
            sub_094eab0(r,first,i,&dt);
            n = r->count;
        }
    } while (i < n-1);
}

// @func 0x0094db70
void sub_094db70(Unk_Rope2* r)
{
    // Q14: Capture the inclusive end and integration step before updating the rope.
    const uint32_t last = r->count - 1;
    __m128 step = r->step;
    sub_094f000(r, 0, last, &step);
}

// @func 0x0094dbd0
void sub_094dbd0(Unk_Rope2* r)
{
    sub_094aa30(r);
    if (g_16e2798[1] || r->field_4b) {
        memset(r->contacts,0,r->count*sizeof(Unk_RopeContacts));
        return;
    }
    sub_08e4320();
    for (uint32_t i = 0; i < r->count; ++i)
        sub_0950a40(r->contacts+i,r,i,r->positions+i,r->radius);
    memset(r->contacts+r->count,0,(r->capacity-r->count)*sizeof(Unk_RopeContacts));
    sub_0982480(r->receiver,r,&r->bounds);
    Unk_Vec4 lo(r->bounds.m_min), hi(r->bounds.m_max);
    sub_0938080(&lo,&hi,r->receiver,r->mask & 0x1000fa);
    sub_09824a0(r->receiver);
    sub_08e43c0();
    for (uint32_t i = 0; i < r->count; ++i) {
        __m128 radius = _mm_set1_ps(r->radius);
        sub_094f5f0(r->contacts+i,&radius);
    }
}

// @func 0x0094de30
void sub_094de30(Unk_Rope2* r)
{
    for (uint32_t i = 0; i < r->count; ++i)
        if ((r->flags[i]&3) == 2)
            r->positions[i] = GetStraightPos(r,r->distances[i]).m;
}

// @func 0x0094df80
void sub_094df80(Unk_Rope2* r)
{
    __m128 hash = sub_094e420(r);
    if (_mm_movemask_ps(_mm_cmpeq_ps(hash,r->field_180)) == 15) {
        __m128 speed = sub_094e480(r).m;
        if (!r->asleep) {
            if (_mm_movemask_ps(_mm_cmplt_ps(speed,_mm_set1_ps(g_1520a98))) == 15) {
                ++r->idleFrames;
                if (!g_16e2798[3] && r->idleFrames >= g_1520aa0) r->asleep = true;
            } else {
                r->idleFrames = 0;
            }
            return;
        }
        if (_mm_movemask_ps(_mm_cmplt_ps(_mm_set1_ps(g_1520a9c),speed)) != 15) return;
    }
    sub_094c050(r);
    r->field_180 = hash;
}

namespace {
inline bool BeginStep(Unk_Rope2* r)
{
    if (!sub_08e4250() || g_16e2798[0] || !r->keyCount) return false;
    r->step = _mm_set1_ps(sub_08e41b0());
    if (_mm_movemask_ps(_mm_cmpeq_ps(r->step,_mm_setzero_ps())) == 15) return false;
    r->inverseStep = UnkV_RecipNR(r->step);
    return true;
}
}

// @func 0x0094e0e0
void sub_094e0e0(Unk_Rope2* r)
{
    if (!BeginStep(r)) return;
    memset(r->contacts,0,r->count*sizeof(Unk_RopeContacts));
    sub_094e390(r,0,r->count-1,&r->step);
    sub_094df80(r);
    r->prevStep = r->step;
    r->prevInverseStep = r->inverseStep;
}


// @func 0x0094c060
void sub_094c060(Unk_Rope2* r, __m128* points, float* distances, uint8_t* flags, Unk_RopeContacts* contacts, uint32_t* count)
{
    *count = 0;
    if (!r->keyCount) return;
    points[0] = r->keyPositions[0];
    distances[0] = r->keyDistances[0];
    flags[0] = r->keyFlags[0] & ~2;
    ++*count;
    for (uint32_t i = 1; i < r->keyCount; ++i) {
        float a = r->keyDistances[i-1], b = r->keyDistances[i];
        uint8_t f = r->keyFlags[i];
        if (r->field_34 && EdgeLength(r,r->keyPositions[i-1],r->keyPositions[i],a,b) >= b-a)
            f |= 2;
        if (!(f & 0x10) && (f & 0x22)) {
            uint32_t first = 1;
            while (a >= r->distances[first]) ++first;
            f &= 0x12;
            if (b > r->distances[first]) {
                uint32_t last = first;
                while (b > r->distances[last+1] && last < r->count-1) ++last;
                sub_097f9e0(r,first,last);
                __m128 start = r->keyPositions[i-1], out;
                float outD;
                while (first <= last && sub_0953c50(r,&start,r->keyPositions+i,a,b,first,last,&out,&outD,contacts+*count)) {
                    start = out;
                    a = outD;
                    if (outD-distances[*count-1] > r->keyTolerance && b-outD > r->keyTolerance) {
                        points[*count] = out;
                        distances[*count] = outD;
                        flags[*count] = f | 4;
                        ++*count;
                    }
                    while (outD >= r->distances[first]) ++first;
                }
            }
        }
        if (b-distances[*count-1] > r->keyTolerance) {
            points[*count] = r->keyPositions[i];
            distances[*count] = b;
            flags[*count] = f | r->keyFlags[i];
            ++*count;
        }
    }
}

// @func 0x0094c580
void sub_094c580(Unk_Rope2* r, const __m128* points, const float* edgeD, const uint8_t* edgeFlags, uint32_t n)
{
    ScopedTempAllocator temp("",0,"");
    auto p = new __m128[r->capacity];
    auto v = new __m128[r->capacity];
    auto d = new float[r->capacity];
    memset(p,0,16*r->capacity);
    memset(v,0,16*r->capacity);
    memset(d,0,4*r->capacity);
    uint32_t edge = 0;
    if (edgeD[0] == 0) {
        p[0] = points[0];
        v[0] = (edgeFlags[0]&8) ? sub_094b060(r,0).m : (points[0]-sub_094ae40(r,0).m)*r->inverseStep;
        r->flags[0] = edgeFlags[0];
        edge = 1;
    } else {
        p[0] = sub_094ae40(r,edgeD[0]).m;
        v[0] = sub_094af50(r,edgeD[0]).m;
        r->flags[0] = 0;
    }
    d[0] = 0;
    uint32_t count = 1;
    float prev = 0, next = 0;
    while (r->length-0.0001f > prev) {
        __m128 from = p[count-1], old = v[count-1], end, vel;
        while (edge < n && !(edgeFlags[edge]&0x13)) ++edge;
        float endD;
        uint8_t f;
        if (edge < n) {
            end = points[edge];
            endD = edgeD[edge];
            f = edgeFlags[edge];
            vel = (f&8) ? sub_094b060(r,endD).m : (end-sub_094ae40(r,endD).m)*r->inverseStep;
            ++edge;
        } else {
            endD = r->length;
            end = sub_094ae40(r,endD).m;
            vel = sub_094af50(r,endD).m;
            f = 0;
        }
        float span = endD-d[count-1];
        while (next-prev <= 0.01f) next += r->spacing;
        while (endD-next > 0.01f) {
            d[count] = next;
            if (f&0x12) {
                __m128 t = _mm_set1_ps((next-prev)/span);
                p[count] = from+(end-from)*t;
                v[count] = old+(vel-old)*t;
            } else {
                p[count] = sub_094ae40(r,next).m;
                v[count] = sub_094af50(r,next).m;
            }
            r->flags[count] = ((f>>4)&1)|(f&2);
            ++count;
            next += r->spacing;
        }
        d[count] = endD;
        p[count] = end;
        v[count] = vel;
        r->flags[count] = f;
        ++count;
        prev = endD;
    }
    RECON_ASSERT(count < r->capacity,"numPoints < m_maxNumPoints",kFile,"Discretize",686);
    edge = 0;
    while (edge < n && (edgeFlags[edge]&7) != 4) ++edge;
    float target = edge < n ? edgeD[edge] : r->length;
    for (uint32_t i = 0; i < count-1; ++i) {
        if (d[i+1] > target) {
            if (!(r->flags[i]&7)) r->flags[i] |= 4;
            if (target > d[i]) {
                ++i;
                if (!(r->flags[i]&7)) r->flags[i] |= 4;
            }
            while (edge < n && (!(edgeFlags[edge]&4) || d[i] >= edgeD[edge])) ++edge;
            target = edge < n ? edgeD[edge] : r->length;
        }
    }
    for (uint32_t i = 0; i < count; ++i) {
        r->previous[i] = sub_094ae40(r,d[i]).m;
        r->field_b8[i] = sub_094af50(r,d[i]).m;
    }
    memcpy(r->positions,p,16*count);
    memcpy(r->velocities,v,16*count);
    memcpy(r->distances,d,4*count);
    r->count = count;
}

// @func 0x0094b920
void sub_094b920(Unk_Rope2* r)
{
    if (!BeginStep(r)) return;
    if (g_16e2798[3] && r->asleep) sub_094c050(r);
    if (r->asleep) {
        sub_094dbd0(r);
        sub_094df80(r);
        if (!r->asleep) {
            memcpy(r->previous,r->positions,16*r->count);
            sub_094ef90(r);
            sub_097f8c0(r);
        }
    } else {
        {
            ScopedTempAllocator temp("",0,"");
            auto points = new __m128[r->capacity];
            auto d = new float[r->capacity];
            auto flags = new uint8_t[r->capacity];
            auto contacts = new Unk_RopeContacts[r->capacity];
            uint32_t count = 0;
            sub_094c060(r,points,d,flags,contacts,&count);
            if (count && g_1520aa8) sub_09550a0(r,points,flags,d,contacts,&count);
            sub_094c580(r,points,d,flags,count);
            sub_094da90(r);
            sub_094db70(r);
            sub_094dbd0(r);
            count = 0;
            sub_094c060(r,points,d,flags,contacts,&count);
            memcpy(r->edgePositions,points,16*count);
            memcpy(r->edgeDistances,d,4*count);
            memcpy(r->edgeFlags,flags,count);
            r->edgeCount = count;
            sub_094de30(r);
        }
        sub_097f8c0(r);
        sub_094df80(r);
    }
    r->prevStep = r->step;
    r->prevInverseStep = r->inverseStep;
}
