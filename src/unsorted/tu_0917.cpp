// TU 917 (0x8dc430..0x8e1bff), 1 function. Agent phys8.
// [I] Segment closest approach, called by feature-db.cpp and rope2 (TU 971).
// No path in the TU. [V] The 47 interior paths build the same 3x3 system
// after testing endpoint and edge regions. +0xc of the result is untouched.
#include "unk/feature.h"

namespace {
using V = Unk_Vec3;
inline V Add(V a, V b) { return {a.x+b.x,a.y+b.y,a.z+b.z}; }
inline V Sub(V a, V b) { return {a.x-b.x,a.y-b.y,a.z-b.z}; }
inline V Scale(V a, float t) { return {a.x*t,a.y*t,a.z*t}; }
inline float Dot(V a, V b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
inline V Cross(V a, V b)
{
    return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};
}
inline float Sqrt(float x) { return __builtin_sqrtf(x); }
inline float MaxOne(float t) { return t > 1 ? 1 : t; }
}

// @func 0x008dc430
float sub_08dc430(Unk_SegSegResult* out, const Unk_FeatureSeg* a, const Unk_FeatureSeg* b)
{
    auto finish = [&](float s, float t, V delta) {
        out->field_00 = s;
        out->field_04 = t;
        return out->m_dist = Sqrt(Dot(delta,delta));
    };
    // Orient v backwards so that D(s,t) = d + s*u + t*v.
    V u = Sub(a->m_p1,a->m_p0), v = Sub(b->m_p0,b->m_p1);
    V d = Sub(a->m_p0,b->m_p0);
    float uu = Dot(u,u), vv = Dot(v,v);
    constexpr float epsilon = 1e-8f;
    if (uu < epsilon) {
        if (vv < epsilon) return finish(0,0,d);
        float t = Dot(v,Sub(b->m_p0,a->m_p0))/vv;
        if (t < 0) return finish(0,0,d);
        if (t > 1) return finish(0,1,Sub(a->m_p0,b->m_p1));
        return finish(0,t,Sub(a->m_p0,Sub(b->m_p0,Scale(v,t))));
    }
    if (vv < epsilon) {
        V offset = Sub(b->m_p0,a->m_p0);
        float s = Dot(u,offset)/uu;
        if (s < 0) return finish(0,0,offset);
        if (s > 1) return finish(1,0,Sub(b->m_p0,a->m_p1));
        return finish(s,0,Sub(b->m_p0,Add(a->m_p0,Scale(u,s))));
    }

    V n = Cross(u,v);
    float nn = Dot(n,n);
    if (nn < epsilon) {
        V offset = Sub(b->m_p0,a->m_p0);
        if (Dot(u,v) > 0) {
            V sum = Add(u,v);
            float t = Dot(offset,sum)/Dot(sum,sum);
            t = t > 1 ? 1 : t >= 0 ? t : 0;
            return finish(t,t,Sub(Scale(sum,t),offset));
        }
        V diff = Sub(u,v);
        float projection = Dot(offset,diff), sq = Dot(diff,diff);
        float denom = Sqrt(vv)*Sqrt(sq);
        if (projection > 0) {
            float s = MaxOne(projection/(sq-denom));
            return finish(s,0,Sub(Scale(u,s),offset));
        }
        float t = MaxOne(-projection/denom);
        return finish(0,t,Sub(Scale(v,t),offset));
    }

    V e = Sub(a->m_p0,b->m_p1), f = Sub(a->m_p1,b->m_p0), g = Sub(a->m_p1,b->m_p1);
    float ug = Dot(u,g), ve = Dot(v,e), ud = Dot(u,d), vf = Dot(v,f);
    if (ug-uu >= 0 && ve <= 0) return finish(0,1,e);
    if (vf+vv <= 0 && ug <= 0) return finish(1,1,g);
    if (ud+uu <= 0 && vf >= 0) return finish(1,0,f);
    if (ve-vv >= 0 && ud >= 0) return finish(0,0,d);
    V x = Cross(u,n), y = Cross(v,n);
    if (ve > 0 && ve-vv < 0 && Dot(e,y) >= 0) {
        float t = 1-ve/vv;
        return finish(0,t,Add(d,Scale(v,t)));
    }
    if (ug > 0 && ug-uu < 0 && Dot(g,x) >= 0) {
        float s = 1-ug/uu;
        return finish(s,1,Add(e,Scale(u,s)));
    }
    if (vf < 0 && vf+vv > 0 && Dot(f,y) <= 0) {
        float t = -vf/vv;
        return finish(1,t,Add(f,Scale(v,t)));
    }
    if (ud < 0 && ud+uu > 0 && Dot(d,x) <= 0) {
        float s = -ud/uu;
        return finish(s,0,Add(d,Scale(u,s)));
    }

    Unk_Mat33 basis = {{{u.x,v.x,n.x},{u.y,v.y,n.y},{u.z,v.z,n.z}}};
    auto inv = sub_0c73490(basis);
    auto solve = [&](int row) {
        return -d.x*inv.m[row][0]-d.y*inv.m[row][1]-d.z*inv.m[row][2];
    };
    out->field_00 = solve(0);
    out->field_04 = solve(1);
    return out->m_dist = __builtin_fabsf(solve(2)*Sqrt(nn));
}
