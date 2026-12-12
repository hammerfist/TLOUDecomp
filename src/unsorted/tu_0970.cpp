// TU 970 (0x950e70..0x953420), 9 functions, phys8.
// [I] Rope2 particle contacts with sphere, box, capsule and triangle shapes.
// No path string. [V] Callers in TU 1008 and TU 969. Middleware calls external.
#include "unk/ndphys.h"

__m128 g_16e29c0, g_16e29d0;
uint8_t g_16e29e0;
uint16_t g_16e29e2;

// @func 0x009533f0
void sub_09533f0()
{
    g_16e29e0 = 1;
    g_16e29e2 = 0;
    g_16e29c0 = _mm_set1_ps(0.5f);
    g_16e29d0 = _mm_set1_ps(1e-15f);
}

namespace {
template<class T> inline T Read(const void* ptr, unsigned offset)
{
    T result;
    __builtin_memcpy(&result,(const uint8_t*)ptr+offset,sizeof(T));
    return result;
}
inline __m128 Cross(__m128 a, __m128 b)
{
    return _mm_permute_ps(a*_mm_permute_ps(b,9)-b*_mm_permute_ps(a,9),9);
}
inline __m128 Point(__m128 v) { return _mm_blend_ps(v,_mm_set1_ps(1),8); }
inline __m128 XYZ(__m128 v) { return _mm_blend_ps(v,_mm_setzero_ps(),8); }
inline __m128 Plane(__m128 n, __m128 p)
{
    return _mm_blend_ps(n,_mm_setzero_ps()-UnkV_Dot3(n,p),8);
}
inline bool Restricted(const Unk_HkRigidBody* body)
{
    return (0xe0ull >> (Read<uint8_t>(body,0x4c)&63))&1;
}
inline bool Restricted(RigidBodyHandle* h)
{
    auto body = h->ToBody();
    return body && Restricted(Read<Unk_HkRigidBody*>(body,0x40));
}

// [V 0x95152d, 0x95222d] A single ray result is reused across the particle loop.
struct Sweep {
    const Unk_HkShape* shape;
    __m128 prev, delta, q;
    Unk_971Ray ray;
    Unk_971Hit hit;
    explicit Sweep(RigidBody* body)
    {
        shape = (const Unk_HkShape*)Read<Unk_HkRigidBody*>(body,0x40)->m_collidable.m_shape;
        prev = body->m_locPrev.m_pos.m;
        delta = body->m_loc.m_pos.m-prev;
        q = body->m_loc.m_rot.m;
        ray.filter = 0;
        ray.field_28 = ray.field_30 = 0;
        hit.fraction = 1;
        hit.field_14 = hit.keys[0] = -1;
        hit.level = 0;
    }
    __m128 Test(Unk_Rope2* rope, uint32_t i)
    {
        __m128 p = rope->positions[i];
        ray.from = UnkQ_InvRotate(q,rope->previous[i]-prev);
        ray.to = UnkQ_InvRotate(q,p-delta-prev);
        using Cast = bool (*)(const Unk_HkShape*,const Unk_971Ray*,Unk_971Hit*);
        if (!Read<Cast>(Read<void*>(shape,0),0x30)(shape,&ray,&hit)) return p;
        __m128 a = rope->previous[i];
        return a+_mm_set1_ps(hit.fraction)*(rope->positions[i]-a)+_mm_set1_ps(1-hit.fraction)*delta;
    }
};
}

// @func 0x00950e70
void sub_0950e70(Unk_Rope2* r, const __m128* sphere, const __m128* v, const __m128* w, RigidBodyHandle* h)
{
    __m128 center = *sphere;
    __m128 radius = _mm_set1_ps(r->radius);
    __m128 margin = radius*g_16e29c0;
    bool limited = Restricted(h);
    radius += UnkV_Splat3(center);
    for (uint32_t i = 0; i < r->count; ++i) {
        if (limited && r->field_4c > r->distances[i]) continue;
        __m128 p = r->positions[i], d = p-center;
        __m128 n = XYZ(UnkV_NormalizeOr(d,UnkV_Dot3(d,d),_mm_setr_ps(0,1,0,0)));
        __m128 plane = _mm_blend_ps(n,_mm_setzero_ps()-UnkV_Dot3(center,n)-radius,8);
        __m128 x = plane*Point(p);
        x += _mm_permute_ps(x,0x39);
        x += _mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(x),1));
        if (UnkV_AllTrue(_mm_cmplt_ps(x,margin))) {
            __m128 offset = radius*plane;
            __m128 contact = center+offset, velocity = Cross(*w,offset)+*v;
            sub_094f4d0(r->contacts+i,&plane,&contact,&velocity,h);
        }
    }
}

namespace {
inline void Box(Unk_RopeContacts* c, __m128 p, const Locator* loc, __m128 extent, float radius,
                const __m128* v, const __m128* w, RigidBodyHandle* h, bool test)
{
    __m128 local = UnkQ_InvRotate(loc->m_rot.m,p-loc->m_pos.m);
    __m128 d = UnkV_Abs(local)-extent;
    if (test && (_mm_movemask_ps(_mm_cmplt_ps(d,_mm_set1_ps(0.02f)))&7) != 7) return;
    int mask = _mm_movemask_ps(_mm_cmplt_ps(_mm_permute_ps(d,0x12),d));
    int first, second;
    if ((mask&3) == 1) {
        first = 0; second = (mask&4) ? 2 : 1;
    } else if ((mask&6) == 2) {
        first = 1; second = (mask&1) ? 0 : 2;
    } else {
        first = 2; second = (mask&2) ? 1 : 0;
    }
    __m128 sign = _mm_and_ps(local,_mm_set1_ps(-0.0f));
    __m128 unit = _mm_or_ps(sign,_mm_set1_ps(1)), size = _mm_or_ps(sign,extent);
    for (int j = 0; j < 2; ++j) {
        int axis = j ? second : first;
        __m128 select = _mm_castsi128_ps(_mm_cmpeq_epi32(_mm_setr_epi32(0,1,2,3),_mm_set1_epi32(axis)));
        if (axis == second && !UnkV_AllTrue(_mm_cmple_ps(_mm_set1_ps(-radius),_mm_and_ps(select,d)))) break;
        __m128 n = UnkQ_Rotate(loc->m_rot.m,_mm_and_ps(select,unit));
        __m128 contact = loc->m_pos.m+UnkQ_Rotate(loc->m_rot.m,_mm_and_ps(select,size));
        __m128 plane = Plane(n,contact);
        __m128 velocity = Cross(*w,contact-loc->m_pos.m)+*v;
        sub_094f4d0(c,&plane,&contact,&velocity,h);
    }
}
}

// @func 0x00951290
void sub_0951290(Unk_Rope2* r, const Locator* loc, const __m128* extent, const __m128* v, const __m128* w, RigidBodyHandle* h)
{
    bool limited = Restricted(h);
    float radius = r->radius;
    __m128 size = _mm_set1_ps(radius)+*extent;
    Sweep sweep(h->ToBody());
    for (uint32_t i = 0; i < r->count; ++i) {
        if (limited && r->field_4c > r->distances[i]) continue;
        if (!sub_09509d0(r->contacts+i,h))
            Box(r->contacts+i,sweep.Test(r,i),loc,size,radius,v,w,h,true);
    }
}

// @func 0x00951a30
void sub_0951a30(Unk_Rope2* r, uint32_t i, const __m128* p, const Locator* loc, const __m128* extent,
                 const __m128* v, const __m128* w, RigidBodyHandle* h)
{
    Box(r->contacts+i,*p,loc,_mm_set1_ps(r->radius)+*extent,r->radius,v,w,h,false);
}


namespace {
struct Capsule {
    __m128 axis, center, half;
    Capsule(__m128 a, __m128 b)
    {
        __m128 d = b-a, n = UnkV_Dot3(d,d), inv = UnkV_RsqrtNR(n);
        __m128 small = _mm_cmple_ps(n,g_16e29d0);
        half = _mm_andnot_ps(small,n*inv)*g_16e29c0;
        axis = _mm_andnot_ps(small,d*inv);
        center = a+d*g_16e29c0;
    }
    void Add(Unk_RopeContacts* c, __m128 p, __m128 radius, const __m128* v, const __m128* w,
             RigidBodyHandle* h, bool test, __m128 margin) const
    {
        __m128 d = p-center;
        __m128 along = _mm_min_ps(_mm_max_ps(UnkV_Dot3(axis,d),_mm_setzero_ps()-half),half);
        __m128 offset = axis*along;
        d -= offset;
        __m128 n = UnkV_Dot3(d,d), inv = UnkV_RsqrtNR(n);
        __m128 small = _mm_cmple_ps(n,g_16e29d0);
        __m128 normal = d*inv;
        __m128 contact = center+offset+radius*normal;
        __m128 plane = Plane(_mm_andnot_ps(small,XYZ(normal)),Point(contact));
        if (test && !UnkV_AllTrue(_mm_cmplt_ps(_mm_andnot_ps(small,n*inv)-radius,margin))) return;
        __m128 velocity = Cross(*w,contact-center)+*v;
        sub_094f4d0(c,&plane,&contact,&velocity,h);
    }
};
}

// @func 0x00951e90
void sub_0951e90(Unk_Rope2* r, const __m128* a, const __m128* b, const __m128* radius,
                 const __m128* v, const __m128* w, RigidBodyHandle* h)
{
    bool limited = Restricted(h);
    Capsule capsule(*a,*b);
    Sweep sweep(h->ToBody());
    for (uint32_t i = 0; i < r->count; ++i) {
        if (limited && r->field_4c > r->distances[i]) continue;
        if (sub_09509d0(r->contacts+i,h)) continue;
        __m128 width = _mm_set1_ps(r->field_18*r->distances[i]+r->radius);
        capsule.Add(r->contacts+i,sweep.Test(r,i),width+*radius,v,w,h,true,width*g_16e29c0);
    }
}

// @func 0x00952450
void sub_0952450(Unk_Rope2* r, uint32_t i, const __m128* p, const __m128* a, const __m128* b,
                 const __m128* radius, const __m128* v, const __m128* w, RigidBodyHandle* h)
{
    Capsule(*a,*b).Add(r->contacts+i,*p,_mm_set1_ps(r->radius)+*radius,v,w,h,false,_mm_setzero_ps());
}

// @func 0x00952640
void sub_0952640(Unk_Rope2* r, const __m128* a, const __m128* b, const __m128* c, RigidBodyHandle* h)
{
    bool limited = Restricted(h);
    const __m128 vertex[] = {*a,*b,*c};
    const __m128 zero = _mm_setzero_ps();
    __m128 edge[3], side[3], length[3];
    for (int k = 0; k < 3; ++k) {
        __m128 d = vertex[(k+1)%3]-vertex[k], n = UnkV_Dot3(d,d);
        edge[k] = UnkV_NormalizeOr(d,n,_mm_setr_ps(1,0,0,0));
        length[k] = UnkV_SafeSqrt(n);
    }
    __m128 normal = Cross(edge[0],zero-edge[2]);
    normal = UnkV_NormalizeOr(normal,UnkV_Dot3(normal,normal),_mm_setr_ps(0,1,0,0));
    for (int k = 0; k < 3; ++k) side[k] = Cross(normal,edge[k]);
    __m128 radius = _mm_set1_ps(r->radius);
    __m128 plane = _mm_blend_ps(normal,zero-radius-UnkV_Dot3(*a,normal),8);
    __m128 center = (*a+*b+*c)*_mm_set1_ps(1.0f/3.0f)+radius*normal;
    __m128 tolerance = _mm_set1_ps(-0.001f-r->radius);
    __m128 margin = _mm_set1_ps(r->radius+0.01f);
    for (uint32_t i = 0; i < r->count; ++i) {
        if (limited && r->field_4c > r->distances[i]) continue;
        __m128 p = Point(r->positions[i]), d = UnkV_Dot4(p,plane);
        __m128 delta = UnkV_Dot3(normal,p-r->previous[i]);
        __m128 prev = UnkV_Dot3(normal,r->positions[i ? i-1 : 0]-p);
        __m128 next = UnkV_Dot3(normal,r->positions[i+1 < r->count ? i+1 : i]-p);
        __m128 approach = _mm_min_ps(zero,_mm_min_ps(delta,_mm_min_ps(prev,next)));
        if (!UnkV_AllTrue(_mm_cmplt_ps(UnkV_Abs(d),margin-approach))) continue;
        int outside = -1;
        bool reject = false;
        for (int k = 0; k < 3; ++k) {
            __m128 s = UnkV_Dot3(side[k],p-vertex[k]);
            if (!UnkV_AllTrue(_mm_cmple_ps(tolerance,s))) reject = true;
            if (outside < 0 && _mm_movemask_ps(_mm_cmplt_ps(s,zero))) outside = k;
        }
        if (reject) continue;
        if (outside >= 0) {
            int k = outside;
            __m128 projected = p-normal*(d+radius);
            __m128 along = UnkV_Dot3(p-vertex[k],edge[k]);
            if (_mm_cvtss_f32(along) < 0 || UnkV_AllTrue(_mm_cmplt_ps(length[k],along))) {
                int end = _mm_cvtss_f32(along) < 0 ? k : (k+1)%3;
                __m128 diff = projected-vertex[end];
                if (!UnkV_AllTrue(_mm_cmplt_ps(UnkV_Dot3(diff,diff),tolerance*tolerance))) continue;
            }
        }
        __m128 velocity = zero;
        sub_094f4d0(r->contacts+i,&plane,&center,&velocity,h);
    }
}

// @func 0x00953030
void sub_0953030(Unk_Rope2* r, uint32_t i, const __m128* p, const Unk_HkShape* shape, const Unk_HkTransform* t,
                 const __m128* v, const __m128* w, RigidBodyHandle* h)
{
    if (shape->m_type == 3) {
        __m128 size = Read<__m128>(shape,0x20), pos = t->m_translation, q;
        sub_0e22970(&q,t);
        Locator loc(pos,q);
        __m128 linear = *v, angular = *w;
        sub_0951a30(r,i,p,&loc,&size,&linear,&angular,h);
    } else if (shape->m_type == 4) {
        __m128 pos = t->m_translation, q;
        sub_0e22970(&q,t);
        __m128 a = pos+UnkQ_Rotate(q,Read<__m128>(shape,0x20));
        __m128 b = pos+UnkQ_Rotate(q,Read<__m128>(shape,0x30));
        __m128 center = (Point(a)+Point(b))*_mm_set1_ps(0.5f);
        __m128 linear = Cross(*w,center-pos)+*v;
        __m128 radius = _mm_set1_ps(Read<float>(shape,0x18));
        sub_0952450(r,i,p,&a,&b,&radius,&linear,w,h);
    }
}


namespace {
inline __m128 HkCross(__m128 a, __m128 b)
{
    return _mm_sub_ps(_mm_mul_ps(_mm_permute_ps(a,0xc9),_mm_permute_ps(b,0xd2)),
                      _mm_mul_ps(_mm_permute_ps(a,0xd2),_mm_permute_ps(b,0xc9)));
}

inline __m128 Rotate(const __m128* col, __m128 v)
{
    __m128 xy = _mm_add_ps(_mm_mul_ps(col[0],_mm_permute_ps(v,0)),
                           _mm_mul_ps(col[1],_mm_permute_ps(v,0x55)));
    return _mm_add_ps(_mm_mul_ps(col[2],_mm_permute_ps(v,0xaa)),xy);
}

}

// @func 0x00952dd0
void sub_0952dd0(Unk_Rope2* r, uint32_t i, const __m128* p, Unk_HkRigidBody* entity)
{
    if (Restricted(entity) && (r->flags[i]&2)) return;
    const auto shape = (const Unk_HkShape*)entity->m_collidable.m_shape;
    Unk_HkTransform t;
    sub_0e20300(t.m_col,(const __m128*)((const uint8_t*)entity+0x1e0));
    t.m_translation = _mm_sub_ps(entity->field_1c0,Rotate(t.m_col,Read<__m128>(entity,0x1f0)));
    __m128 angular = Read<__m128>(entity,0x240);
    __m128 linear = _mm_add_ps(HkCross(angular,_mm_sub_ps(entity->field_1a0,entity->field_1c0)),
                               Read<__m128>(entity,0x230));

    auto& ws = g_16982c0.m_ws;
    Unk_HkTransform world;
    world.m_translation = ws.m_qTrans.m_translation;
    const auto q = &ws.m_qTrans.m_rotation;
    sub_0e20300(world.m_col,q);
    t.sub_0e20990(world,t);
    sub_0e24c70(&linear,q,&linear);
    linear = _mm_add_ps(linear,ws.field_60);
    __m128 offset;
    sub_0e24c70(&offset,q,&t.m_translation);
    linear = _mm_add_ps(HkCross(ws.field_70,offset),linear);
    sub_0e24c70(&angular,q,&angular);
    angular = _mm_add_ps(angular,ws.field_70);
    RigidBodyHandle handle;
    sub_0a6dec0(&handle,sub_0a6c460(entity));
    sub_0953030(r,i,p,shape,&t,&linear,&angular,&handle);
}
