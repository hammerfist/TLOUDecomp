// TU 1000 (0x975480..0x9777db), 1 function. Agent phys8.
// [I] Cloth particle response to moving collider edges, from TU 934's
// sub_08feb10 / sub_0902a10. No source path string in this TU.
#include "unk/ndphys.h"

namespace {
using V = __m128;
inline V S(float x) { return _mm_set1_ps(x); }
inline V Zero() { return _mm_setzero_ps(); }
inline V Min(V a,V b) { return _mm_min_ps(a,b); }
inline V Max(V a,V b) { return _mm_max_ps(a,b); }
inline V Rcp(V x)
{
    V r = _mm_rcp_ps(x);
    return r+r*(Zero()-(x*r+S(-1)));
}
inline V Rsqrt(V x)
{
    V r = _mm_rsqrt_ps(x);
    return r+r*S(.5f)*(Zero()-(r*r*x+S(-1)));
}
inline V Dot(V a, V b)
{
    V p = a*b;
    return UnkV_Splat0(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(p),1))+(p+_mm_permute_ps(p,0x39)));
}

// 0x975850: 16 indices per broad-phase box, processed in four groups
// of four after culling. Indices may repeat; scatter follows all reads.
struct Packet { uint16_t index[16]; };
struct Four {
    V x, y, z;
    Four operator+(Four a) const { return {x+a.x,y+a.y,z+a.z}; }
    Four operator-(Four a) const { return {x-a.x,y-a.y,z-a.z}; }
    Four operator*(V s) const { return {x*s,y*s,z*s}; }
    V Dot(Four a) const { return z*a.z+(x*a.x+y*a.y); }
    static Four Broadcast(V a) { return {UnkV_Splat0(a),UnkV_Splat1(a),UnkV_Splat2(a)}; }
    static Four Load(V a, V b, V c, V d)
    {
        _MM_TRANSPOSE4_PS(a,b,c,d);
        return {a,b,c};
    }
    static Four Gather(const V* p, const uint16_t* i)
    {
        return Load(p[i[0]],p[i[1]],p[i[2]],p[i[3]]);
    }
    void Store(V* p) const
    {
        V a = x, b = y, c = z, d = z; // 0x97760d..0x97768b duplicate Z into W
        _MM_TRANSPOSE4_PS(a,b,c,d);
        p[0] = a; p[1] = b; p[2] = c; p[3] = d;
    }
};
inline Four Cross(Four a, Four b)
{
    return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};
}

struct Bounds {
    V lo, hi;
    Four axis;
    V inv, lower, upper;

    Bounds(V a, V b, V c, V d, V radius)
    {
        lo = Min(Min(a,b),Min(c,d))-radius;
        hi = Max(Max(a,b),Max(c,d))+radius;
        // Test the four face normals of the tetrahedron swept by the edge.
        Four origin = Four::Load(a,a,a,b);
        axis = Cross(Four::Load(b,b,c,c)-origin,Four::Load(c,d,d,d)-origin);
        inv = Rsqrt(axis.Dot(axis));
        V pa = axis.Dot(Four::Broadcast(a)), pb = axis.Dot(Four::Broadcast(b));
        V pc = axis.Dot(Four::Broadcast(c)), pd = axis.Dot(Four::Broadcast(d));
        lower = Min(Min(pa,pb),Min(pc,pd))*inv-radius;
        upper = Max(Max(pa,pb),Max(pc,pd))*inv+radius;
    }

    bool Overlaps(const Packet& packet, const V* p, const V* v, V dt) const
    {
        V lows[16], highs[16];
        for (int j = 0; j < 16; ++j) {
            uint32_t i = packet.index[j];
            V start = p[i], end = start+dt*v[i];
            V mask = _mm_cmplt_ps(end,start);
            lows[j] = _mm_blendv_ps(start,end,mask);
            highs[j] = _mm_blendv_ps(end,start,mask);
        }
        for (int step = 1; step < 16; step *= 2) {
            for (int j = 0; j < 16; j += 2*step) {
                lows[j] = Min(lows[j],lows[j+step]);
                highs[j] = Max(highs[j],highs[j+step]);
            }
        }
        V outside = _mm_or_ps(_mm_cmplt_ps(highs[0],lo),_mm_cmplt_ps(hi,lows[0]));
        outside = _mm_blend_ps(outside,Zero(),8);
        Four l = Four::Broadcast(lows[0]), h = Four::Broadcast(highs[0]);
        V mn[8], mx[8];
        for (int j = 0; j < 8; ++j) {
            Four corner{j&4 ? h.x : l.x,j&2 ? h.y : l.y,j&1 ? h.z : l.z};
            mn[j] = mx[j] = axis.Dot(corner)*inv;
        }
        for (int step = 1; step < 8; step *= 2) {
            for (int j = 0; j < 8; j += 2*step) {
                mn[j] = Min(mn[j],mn[j+step]);
                mx[j] = Max(mx[j],mx[j+step]);
            }
        }
        V separated = _mm_or_ps(_mm_cmplt_ps(mx[0],lower),_mm_cmplt_ps(upper,mn[0]));
        return !_mm_movemask_ps(_mm_or_ps(outside,separated));
    }
};

inline Four Solve(Four p, Four v, V invMass, Four origin, Four edge, V invSq,
                  Four va, Four dv, V radius, V dr, V dt, V invDt, V friction, V limit)
{
    V t = Max(Zero(),Min(S(1),edge.Dot(p-origin)*invSq));
    Four offset = p-(origin+edge*t);
    V sq = offset.Dot(offset), inv = Rsqrt(sq);
    Four normal = offset*inv;
    Four relative = v-(va+dv*t);
    V vn = relative.Dot(normal);
    Four tangent = relative-normal*vn;
    V invSpeed = Rsqrt(tangent.Dot(tangent));
    V depth = (radius+dr*t)-(sq*inv+dt*vn);
    V mass = Rcp(invMass);
    V impulse = invDt*Max(Zero(),depth)*mass;
    V drag = Max((Zero()-limit)*invSpeed,Max(S(-1),(Zero()-friction)*impulse*invSpeed));
    return v+(tangent*(mass*drag)+normal*impulse)*invMass;
}
}

// @func 0x00975480
void sub_0975480(const Unk_ClothCollider* collider, __m128* p, const float* invMass, __m128* v,
                 uint32_t, const void* groups, uint32_t groupCount, uint32_t step, uint32_t steps,
                 const __m128* dt, const __m128*, const __m128* friction, const __m128* limit, __m128* scratch)
{
    const auto packets = static_cast<const Packet*>(groups);
    auto active = reinterpret_cast<uint32_t*>(scratch);
    V t0 = S(float(step)/steps), t1 = S(float(step+1)/steps);
    for (uint32_t i = 0; i < collider->field_64+collider->field_70; ++i) {
        const auto& edge = collider->field_48[i];
        auto sample = [&](int32_t j, V t) {
            V prev = collider->field_88[j];
            return prev+t*(collider->field_78[j]-prev);
        };
        V a = sample(edge.field_08,t0), b = sample(edge.field_0c,t0);
        V c = sample(edge.field_08,t1), d = sample(edge.field_0c,t1);
        if (!groupCount) continue;
        V ra = S(edge.field_00), rb = S(edge.field_04);
        Bounds bounds(a,b,c,d,Max(ra,rb));
        uint32_t n = 0;
        for (uint32_t j = 0; j < groupCount; ++j) {
            active[n] = j;
            if (bounds.Overlaps(packets[j],p,v,*dt)) ++n;
        }
        if (!n) continue;
        V invDt = Rcp(*dt), va = (c-a)*invDt, vb = (d-b)*invDt;
        V invSq = Rcp(Dot(b-a,b-a));
        for (uint32_t j = 0; j < n; ++j) {
            const uint16_t* indices = packets[active[j]].index;
            V result[16];
            for (int k = 0; k < 16; k += 4) {
                const uint16_t* idx = indices+k;
                V massInv = _mm_setr_ps(invMass[idx[0]],invMass[idx[1]],invMass[idx[2]],invMass[idx[3]]);
                Four velocity = Solve(Four::Gather(p,idx),Four::Gather(v,idx),massInv,
                                      Four::Broadcast(a),Four::Broadcast(b-a),invSq,
                                      Four::Broadcast(va),Four::Broadcast(vb-va),
                                      ra,rb-ra,*dt,invDt,*friction,*limit);
                velocity.Store(result+k);
            }
            for (int k = 0; k < 16; ++k) v[indices[k]] = result[k];
        }
    }
}
