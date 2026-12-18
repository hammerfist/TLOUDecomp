// TU 969 (0x94f4d0..0x950e6f), 10 functions, phys8.
// [I] Rope contact manifold. File name unresolved, direct callers in rope2.cpp.
// [V] Four contact slots, paired plane bits 0x10/0x20, active bits 1..8.
#include "unk/ndphys.h"
#include <string.h>

// @func 0x0094f4d0
void sub_094f4d0(Unk_RopeContacts* c, const __m128* plane, const __m128* p, const __m128* velocity, const RigidBodyHandle* h)
{
    if (c->count == 4) return;
    c->planes[c->count] = *plane;
    c->points[c->count] = *p;
    c->velocities[c->count] = *velocity;
    RigidBodyHandle& body = c->bodies[c->count];
    body.m_id = h->m_id;
    body.m_pBody = h->m_pBody;
    ++c->count;
}

namespace {
template<class T> inline void Exchange(T& a, T& b)
{
    T t = a;
    a = b;
    b = t;
}
inline __m128 Point(__m128 v) { return _mm_blend_ps(v,_mm_set1_ps(1),8); }
inline __m128 XYZ(__m128 v) { return _mm_blend_ps(v,_mm_setzero_ps(),8); }
inline __m128 Distance(__m128 plane, __m128 p)
{
    __m128 x = plane*Point(p);
    x += _mm_permute_ps(x,0x39);
    return x+_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(x),1));
}
inline bool Pair(Unk_RopeContacts* c, int i, int j, __m128 d)
{
    return UnkV_AllTrue(_mm_cmplt_ps(Distance(c->planes[i],c->points[j]),d)) &&
           UnkV_AllTrue(_mm_cmplt_ps(Distance(c->planes[j],c->points[i]),d));
}
}

// @func 0x0094f540
void sub_094f540(Unk_RopeContacts* c, uint32_t i, uint32_t j)
{
    Exchange(c->planes[i],c->planes[j]);
    Exchange(c->points[i],c->points[j]);
    Exchange(c->velocities[i],c->velocities[j]);
    Exchange(c->bodies[i].m_id,c->bodies[j].m_id);
    Exchange(c->bodies[i].m_pBody,c->bodies[j].m_pBody);
}

// @func 0x0094f5f0
void sub_094f5f0(Unk_RopeContacts* c, const __m128* radius)
{
    const __m128 zero = _mm_setzero_ps(), d = zero-*radius;
    bool a = Pair(c,0,1,d), b = Pair(c,0,2,d), e = Pair(c,1,2,d);
    bool f = Pair(c,0,3,d), g = Pair(c,1,3,d), h = Pair(c,2,3,d);
    if (a) {
        c->flags |= 0x10;
        if (b || e) { c->planes[2] = zero; h = false; }
        if (f || g) c->planes[3] = zero;
        else if (h) c->flags |= 0x20;
    } else if (b) {
        if (e) { c->planes[1] = zero; g = false; }
        if (f || h) { c->planes[3] = zero; g = false; }
        sub_094f540(c,1,2);
        c->flags |= g ? 0x30 : 0x10;
    } else if (e) {
        if (g || h) { c->planes[3] = zero; f = false; }
        sub_094f540(c,0,2);
        c->flags |= f ? 0x30 : 0x10;
    } else if (f) {
        if (g) c->planes[1] = zero;
        if (h) c->planes[2] = zero;
        sub_094f540(c,1,3);
        c->flags |= 0x10;
    } else if (g) {
        if (h) c->planes[2] = zero;
        sub_094f540(c,0,3);
        c->flags |= 0x10;
    } else if (h) {
        sub_094f540(c,0,2);
        sub_094f540(c,1,3);
        c->flags |= 0x10;
    }
    if ((c->flags&0x30) == 0x10) {
        bool third = !UnkV_AllTrue(_mm_cmpeq_ps(c->planes[2],zero));
        bool fourth = !UnkV_AllTrue(_mm_cmpeq_ps(c->planes[3],zero));
        if (!third && fourth) sub_094f540(c,2,3);
        c->count = 2+third+fourth;
    }
}

namespace {
inline __m128 Combine(__m128 a, __m128 b, __m128 p, float radius)
{
    __m128 r = _mm_set1_ps(radius);
    __m128 x = r+Distance(a,p), y = r+Distance(b,p);
    if (_mm_movemask_ps(x) || _mm_movemask_ps(y))
        return UnkV_AllTrue(_mm_cmplt_ps(y,x)) ? a : b;
    __m128 v = a*x+b*y;
    // Q14: the dot product adds the swapped pair second (vaddps x, t, swapped).
    __m128 n = XYZ(v*UnkV_RsqrtNR(UnkV_Dot3P(v,v)));
    return _mm_blend_ps(n,_mm_setzero_ps()-UnkV_Dot3(Point(p-v),n)-r,8);
}

template<bool mark> inline __m128 Project(Unk_RopeContacts* c, __m128& p, float radius, uint8_t mask)
{
    __m128 sum = _mm_setzero_ps();
    uint32_t i = 0;
    for (int j = 0; j < 2; ++j) {
        if (!(mask & c->flags & (0x10<<j))) continue;
        i = 2*j+2;
        __m128 plane = Combine(c->planes[i-2],c->planes[i-1],p,radius);
        c->combined[j] = plane;
        __m128 d = Distance(plane,p);
        // [V 0x9501a4] The masked variant uses combined[0] for both corrections.
        __m128 delta = c->combined[mark ? j : 0]*XYZ(_mm_min_ps(d,_mm_setzero_ps()));
        p -= delta;
        sum += delta*delta;
        if (mark && UnkV_AllTrue(_mm_cmple_ps(d,_mm_setzero_ps()))) c->flags |= 3<<(2*j);
    }
    for (; i < c->count; ++i) {
        __m128 d = Distance(c->planes[i],p);
        __m128 delta = c->planes[i]*XYZ(_mm_min_ps(d,_mm_setzero_ps()));
        p -= delta;
        sum += delta*delta;
        if (mark && UnkV_AllTrue(_mm_cmple_ps(d,_mm_setzero_ps()))) c->flags |= 1<<i;
    }
    return sum;
}
}

// @func 0x0094fd80
void sub_094fd80(Unk_RopeContacts* c, const __m128* p, float radius)
{
    c->combined[0] = Combine(c->planes[0],c->planes[1],*p,radius);
}

// @func 0x0094feb0
void sub_094feb0(Unk_RopeContacts* c, const __m128* p, float radius)
{
    c->combined[1] = Combine(c->planes[2],c->planes[3],*p,radius);
}

// @func 0x0094ffe0
Unk_Vec4 sub_094ffe0(Unk_RopeContacts* c, __m128* p, float radius, uint8_t mask)
{
    return Project<false>(c,*p,radius,mask);
}

// @func 0x00950390
Unk_Vec4 sub_0950390(Unk_RopeContacts* c, __m128* p, float radius)
{
    return Project<true>(c,*p,radius,0xff);
}

namespace {
inline void UpdateVelocity(__m128& v, __m128 relative, __m128 plane, bool active, const __m128* friction)
{
    __m128 vn = UnkV_Dot3(plane,relative);
    v -= plane*_mm_min_ps(vn,_mm_setzero_ps());
    if (active) v -= (relative-plane*vn)*(*friction);
}
}

// @func 0x009507a0
void sub_09507a0(Unk_RopeContacts* c, __m128* v, const __m128* friction)
{
    uint32_t i = 0;
    for (int j = 0; j < 2; ++j) {
        if (!(c->flags & (0x10<<j))) continue;
        i = j*2;
        __m128 n = c->combined[j];
        __m128 other = UnkV_Dot3(n,c->planes[i])*c->velocities[i] +
                       UnkV_Dot3(n,c->planes[i+1])*c->velocities[i+1];
        UpdateVelocity(*v,*v-other,n,c->flags&(1<<i),friction);
        i += 2;
    }
    for (; i < c->count; ++i)
        UpdateVelocity(*v,*v-c->velocities[i],c->planes[i],c->flags&(1<<i),friction);
}

// @func 0x009509d0
bool sub_09509d0(const Unk_RopeContacts* c, const RigidBodyHandle* h)
{
    auto body = h->ToBody();
    for (int i = 0; i < 4; ++i)
        if (c->bodies[i].ToBody() == body) return true;
    return false;
}

// @func 0x00950a40
void sub_0950a40(Unk_RopeContacts* c, Unk_Rope2* rope, uint32_t index, __m128* p, float radius)
{
    RigidBody* bodies[4];
    uint32_t count = c->count;
    __m128 zero = _mm_setzero_ps();
    for (uint32_t i = 0; i < count; ++i) {
        auto body = c->bodies[i].ToBody();
        if (body && (c->flags&(1<<i))) {
            __m128 q = body->m_loc.m_rot.m;
            __m128 inv = UnkQ_Conj(body->m_locPrev.m_rot.m);
            __m128 translation = UnkQ_Rotate(q,UnkQ_Rotate(inv,zero-body->m_locPrev.m_pos.m))+body->m_loc.m_pos.m;
            __m128 rotation = UnkQ_Mul(q,inv);
            __m128 plane = c->planes[i];
            __m128 normal = UnkQ_Rotate(rotation,plane);
            __m128 pos = UnkQ_Rotate(rotation,zero-plane*UnkV_Splat3(plane))+translation;
            c->planes[i] = _mm_blend_ps(normal,zero-UnkV_Dot3(normal,pos),8);
            c->points[i] = UnkQ_Rotate(rotation,c->points[i])+translation;
        } else {
            c->planes[i] = zero;
            body = nullptr;
        }
        for (uint32_t j = 0; j < i; ++j)
            if (bodies[j] == body) { body = nullptr; break; }
        bodies[i] = body;
    }
    __m128 projected = *p, r = _mm_set1_ps(radius);
    c->flags = 0;
    sub_094f5f0(c,&r);
    sub_094ffe0(c,&projected,radius,0xff);
    memset(c,0,sizeof(*c));
    for (uint32_t i = 0; i < count; ++i) {
        if (!bodies[i]) continue;
        Unk_HkRigidBody* hk;
        memcpy(&hk,bodies[i]->pad_40,sizeof(hk));
        sub_0952dd0(rope,index,&projected,hk);
    }
}
