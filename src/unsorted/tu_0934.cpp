// TU 934 (0x8fd820..0x903399), 32 functions. Agent phys8.
// [I] Cloth simulation from cloth-body.h assertions and callers in TU 929.
// No TU path. Parameter names inferred from array strides and vector operations.
#include "unk/ndphys.h"
#include "unk/assert.h"
#include "unk/startup.h"
#include <string.h>

namespace {
inline __m128 S(float x) { return _mm_set1_ps(x); }
inline __m128 Zero() { return _mm_setzero_ps(); }
inline __m128 Dot(__m128 a, __m128 b)
{
    __m128 p = a*b;
    return UnkV_Splat0(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(p),1))+(p+_mm_permute_ps(p,0x39)));
}
inline __m128 YZX(__m128 a) { return _mm_permute_ps(a,9); }
inline __m128 Cross(__m128 a, __m128 b) { return YZX(a*YZX(b)-YZX(a)*b); }
inline __m128 Rcp(__m128 x)
{
    __m128 r = _mm_rcp_ps(x);
    return r+r*(Zero()-(x*r+S(-1)));
}
inline __m128 Rsqrt(__m128 x)
{
    __m128 r = _mm_rsqrt_ps(x);
    return r+r*S(.5f)*(Zero()-(r*r*x+S(-1)));
}
inline __m128 Length(__m128 sq, __m128 inv)
{
    return _mm_and_ps(sq*inv,_mm_cmple_ps(S(1.17549435e-38f),sq));
}
inline __m128 Unit(__m128 x, __m128 sq, __m128 inv)
{
    return _mm_blendv_ps(Zero(),x*inv,_mm_cmplt_ps(S(1e-30f),sq));
}
}

// @func 0x009027c0
void sub_09027c0(__m128* lo, __m128* hi, const __m128* positions, const __m128* velocities,
                 uint32_t count, const __m128* dt, const __m128* padding)
{
    *lo = *positions;
    *hi = *positions;
    // Q14: load the timestep once after the nonempty check, before either output changes again.
    if (count) {
        const __m128 step = *dt;
        for (uint32_t i = 0; i < count; ++i) {
            __m128 p = positions[i], end = p+step*velocities[i];
            *lo = _mm_min_ps(_mm_min_ps(*lo,p),end);
            *hi = _mm_max_ps(_mm_max_ps(*hi,p),end);
        }
    }
    __m128 pad = _mm_permute_ps(*padding,0xfb);
    *lo -= pad;
    *hi += pad;
}

// @func 0x00902ec0
__m128* sub_0902ec0(__m128* result, const __m128* velocity, const float* invMass, uint32_t n)
{
    *result = Zero();
    for (uint32_t i = 0; i < n; ++i) {
        __m128 mass = invMass[i] == 0 ? Zero() : Rcp(S(invMass[i]));
        *result += Dot(velocity[i],velocity[i])*mass;
    }
    return result;
}


// @func 0x00902f60
void sub_0902f60(__m128* p, const Unk_934Bary* map, uint32_t n)
{
    for (uint32_t i = 0; i < n; ++i) {
        const auto& m = map[i];
        __m128 u = S(m.u), v = S(m.v);
        p[m.dst] = u*p[m.a]+v*p[m.b]+(S(1)-u-v)*p[m.c];
    }
}


// @func 0x008fe560
void sub_08fe560(const __m128*, const __m128* p, __m128* f, const Unk_934Spring* edges, const float* rest,
                 uint32_t count, uint32_t edgeCount, const __m128* base, const __m128* springScale)
{
    for (uint32_t i = 0; i < count; ++i) f[i] = *base;
    if (!edgeCount) return;
    __m128 scale = *springScale;
    for (uint32_t i = 0; i < edgeCount; ++i) {
        const auto& e = edges[i];
        __m128 d = p[e.b]-p[e.a], sq = Dot(d,d), inv = Rsqrt(sq);
        __m128 force = Unit(d,sq,inv)*(scale*S(e.stiffness)*(Length(sq,inv)-S(rest[i])));
        f[e.a] += force;
        f[e.b] -= force;
    }
}

// @func 0x008fe690
void sub_08fe690(const __m128*, const __m128* p, const __m128* v, __m128* f, const Unk_934Bend* bends,
                 uint32_t bendCount, const __m128* bendScale, const __m128* damping)
{
    for (uint32_t i = 0; i < bendCount; ++i) {
        const auto& e = bends[i];
        __m128 cross = Cross(p[e.c]-p[e.d],p[e.b]-p[e.a]);
        __m128 sq = Dot(cross,cross);
        __m128 normal = Unit(cross,sq,Rsqrt(sq));
        __m128 wc = S(e.wc), wd = S(e.wd), wa = S(e.wa), wb = S(e.wb);
        __m128 delta = p[e.c]*wc+p[e.d]*wd+p[e.a]*wa+p[e.b]*wb-normal*S(e.offset);
        __m128 speed = v[e.c]*wc+v[e.d]*wd+v[e.a]*wa+v[e.b]*wb;
        __m128 force = *damping*speed+*bendScale*S(e.stiffness)*delta;
        f[e.c] -= wc*force;
        f[e.d] -= wd*force;
        f[e.a] -= wa*force;
        f[e.b] -= wb*force;
    }
}

// @func 0x008fe870
void sub_08fe870(const __m128*, const __m128* v, __m128* f, uint32_t count, const __m128* drag)
{
    // Q14: Use this loop form to match the index and address calculation.
    if (!count) return;
    const auto coefficient = _mm_loadu_ps((const float*)drag);
    for (; count; --count, ++v, ++f) {
        const auto resistance = coefficient * _mm_loadu_ps((const float*)v);
        _mm_storeu_ps((float*)f, _mm_loadu_ps((const float*)f) - resistance);
    }
}

// @func 0x00902fd0
void sub_0902fd0(const __m128* dt, const __m128* p, __m128* v, const float* invMass,
                 uint32_t count, const Unk_934Spring* edges, const float* rest,
                 uint32_t edgeCount, const Unk_934Bend* bends, uint32_t bendCount,
                 __m128* f, const __m128* base, const __m128* springScale,
                 const __m128* bendScale, const __m128* damping, const __m128* drag)
{
    sub_08fe560(dt,p,f,edges,rest,count,edgeCount,base,springScale);
    sub_08fe690(dt,p,v,f,bends,bendCount,bendScale,damping);
    sub_08fe870(dt,v,f,count,drag);
    for (uint32_t i = 0; i < count; ++i) v[i] += *dt*(S(invMass[i])*f[i]);
}

// @func 0x00903370
void sub_0903370(const __m128* dt, __m128* p, const __m128* v, uint32_t count)
{
    // Q14: Use this loop form to match the index and address calculation.
    if (!count) return;
    const auto step = _mm_loadu_ps((const float*)dt);
    for (; count; --count, ++v, ++p) {
        const auto offset = step * _mm_loadu_ps((const float*)v);
        _mm_storeu_ps((float*)p, offset + _mm_loadu_ps((const float*)p));
    }
}

void sub_0927060(Unk_946Matrix*, uint32_t, const Unk_946Influence*, uint32_t, Unk_Vec4*, Unk_Vec4*, uint32_t);

namespace {
inline __m128 Transform(const __m128* m, __m128 p)
{
    return m[3]+(UnkV_Splat2(p)*m[2]+(m[0]*UnkV_Splat0(p)+UnkV_Splat1(p)*m[1]));
}
struct Arena {
    uint8_t* next;
    uint32_t remaining;
    void* Alloc(uint32_t size)
    {
        RECON_ASSERT(size <= remaining,"alloc_size <= m_remaining",".\\gamelib/ndphys/cloth-body.h","Alloc",43);
        void* p = next;
        next += size;
        remaining -= size;
        return p;
    }
};
}

// @func 0x00902540
void sub_0902540(__m128* p, uint32_t count, const __m128* matrix)
{
    for (uint32_t i = 0; i < count; ++i) p[i] = Transform(matrix,p[i]);
}

// @func 0x009025a0
void sub_09025a0(__m128* p, __m128* v, uint32_t count, const __m128* matrix, const __m128* dt)
{
    if (!count) return;
    __m128 inv = Rcp(*dt);
    for (uint32_t i = 0; i < count; ++i) {
        __m128 prev = p[i];
        p[i] = Transform(matrix,prev);
        v[i] += (prev-p[i])*inv;
    }
}

// @func 0x00902630
void sub_0902630(__m128* p, const Unk_946Matrix* matrices, uint32_t matrixCount,
                 const Unk_946Influence* influences, const __m128* matrix,
                 const __m128* src, uint32_t count, void* scratch, uint32_t bytes, uint32_t stride)
{
    Arena a{(uint8_t*)scratch,bytes};
    auto copy = (Unk_946Matrix*)a.Alloc(matrixCount*48);
    auto tmp = (Unk_Vec4*)a.Alloc((16*count+48)&~63u);
    memcpy(p,src,count*sizeof(__m128));
    memcpy(copy,matrices,size_t(matrixCount)*48);
    sub_0927060(copy,matrixCount,influences,count,tmp,(Unk_Vec4*)p,stride);
    sub_0902540(p,count,matrix);
}

// @func 0x00902840
void sub_0902840(const __m128* p, __m128* v, const float* invMass, const __m128* start,
                 const __m128* step, uint32_t count, uint32_t divisions)
{
    if (!count) return;
    uint32_t stride = 2*(divisions+1);
    uint32_t rows = count/stride;
    for (uint32_t i = 0; i < count; ++i) {
        uint32_t col = i%stride;
        __m128 sum = Zero();
        for (uint32_t row = 0; row < rows; ++row) {
            uint32_t j = col+row*stride;
            if (i == j) continue;
            __m128 d = p[i]-p[j];
            sum += d*Rcp(Dot(d,d));
        }
        v[i] += sum*(*start-S(float(col))* *step)*S(invMass[i]);
    }
}

// @func 0x00901150
void sub_0901150(const __m128* dt, __m128* target, float* rest, const Unk_946Matrix* matrices,
                 uint32_t matrixCount, const Unk_946Influence* influences, const __m128* frame,
                 const __m128* p, const __m128* src, uint32_t count, const Unk_934Spring* edges,
                 uint32_t edgeCount, void* scratch, uint32_t bytes, uint32_t stride)
{
    Arena a{(uint8_t*)scratch,bytes};
    auto copy = (Unk_946Matrix*)a.Alloc(matrixCount*48);
    auto tmp = (Unk_Vec4*)a.Alloc((16*count+48)&~63u);
    auto skinned = (__m128*)a.Alloc((16*count+48)&~63u);
    memcpy(skinned,src,count*sizeof(__m128));
    memcpy(copy,matrices,size_t(matrixCount)*48);
    sub_0927060(copy,matrixCount,influences,count,tmp,(Unk_Vec4*)skinned,stride);
    if (count) {
        __m128 inv = Rcp(*dt);
        for (uint32_t i = 0; i < count; ++i)
            target[i] = (Transform(frame,skinned[i])-p[i])*inv;
    }
    if (g_16e18f0[0x1c]) {
        for (uint32_t i = 0; i < edgeCount; ++i) {
            __m128 d = skinned[edges[i].a]-skinned[edges[i].b];
            __m128 sq = Dot(d,d);
            rest[i] = Length(sq,Rsqrt(sq))[0];
        }
    } else {
        for (uint32_t i = 0; i < edgeCount; ++i) rest[i] = edges[i].field_04;
    }
}

namespace {
inline void BlendVelocity(__m128* v, const __m128* target, const float* weights, uint32_t count,
                          float cutoff, float exponent)
{
    float threshold = 1-*reinterpret_cast<const float*>(g_16e18f0+0xc0);
    for (uint32_t i = 0; i < count; ++i) {
        float w = 1-weights[i];
        if (w > threshold) w = 1;
        float t = __builtin_powf(w < 1-cutoff ? w : 1-cutoff,exponent);
        v[i] = target[i]+(v[i]-target[i])*S(t);
    }
}
}

// @func 0x00900f20
void sub_0900f20(const __m128* dt, __m128* v, float* rest, const __m128* p, const __m128* src,
                 const float* weights, uint32_t count, const Unk_946Matrix* matrices,
                 uint32_t matrixCount, const Unk_934Spring* edges, uint32_t edgeCount,
                 const Unk_946Influence* influences, const __m128* frame, uint32_t index,
                 uint32_t steps, void* scratch, uint32_t bytes, uint32_t stride,
                 float cutoff, float exponent)
{
    Arena a{(uint8_t*)scratch,bytes};
    auto target = (__m128*)a.Alloc(count*16);
    __m128 remaining = S(float(steps-index))* *dt;
    sub_0901150(&remaining,target,rest,matrices,matrixCount,influences,frame,p,src,count,edges,
                edgeCount,a.next,a.remaining,stride);
    if (count) BlendVelocity(v,target,weights,count,cutoff,exponent/steps);
}

namespace {
inline __m128 SafeRcp(__m128 x) { return x[0] == 0 ? Zero() : Rcp(x); }
inline __m128 Norm(__m128 x) { __m128 sq = Dot(x,x); return Length(sq,Rsqrt(sq)); }
inline __m128 Abs(__m128 x) { return _mm_andnot_ps(S(-0.f),x); }
}

namespace {
inline float SolveEdges(const __m128* dt, __m128* delta, const __m128* p, const __m128* v,
                        const __m128* extra, const Unk_934Spring* edges, const float* rest,
                        const float* invMass, uint32_t edgeCount, const __m128* tolerance,
                        const __m128* strength, bool stretchOnly)
{
    float total = 0;
    for (uint32_t i = 0; i < edgeCount; ++i) {
        const auto& e = edges[i];
        __m128 va = delta[e.a], vb = delta[e.b];
        __m128 x = v[e.a], y = v[e.b];
        if (extra) {
            x += extra[e.a];
            y += extra[e.b];
        }
        __m128 d = (p[e.b]+*dt*(vb+y)) - (p[e.a]+*dt*(va+x));
        __m128 sq = Dot(d,d), inv = Rsqrt(sq);
        __m128 length = Length(sq,inv);
        __m128 axis = stretchOnly ? Unit(d,sq,inv) : d*SafeRcp(length);
        __m128 target = S(rest[i]), diff = length-target;
        __m128 sign = _mm_or_ps(_mm_and_ps(_mm_cmplt_ps(diff,Zero()),S(-1)),
                                _mm_and_ps(_mm_cmple_ps(Zero(),diff),S(1)));
        __m128 error = _mm_max_ps(Zero(),Abs(diff)-target*(S(e.field_0c)* *tolerance))*sign;
        if (stretchOnly) error = _mm_max_ps(Zero(),diff-target*(S(e.field_0c)* *tolerance));
        __m128 a = S(invMass[e.a]), b = S(invMass[e.b]);
        __m128 scale = SafeRcp(a+b)* *strength;
        __m128 dv = axis*error;
        delta[e.a] = va+dv*(a*scale)*Rcp(*dt);
        delta[e.b] = vb+(Zero()-dv)*(b*scale)*Rcp(*dt);
        total += Abs(error)[0]*Rcp(target)[0];
    }
    return total/edgeCount;
}
}

// @func 0x00900b90
float sub_0900b90(const __m128* dt, const __m128* p, __m128* v, __m128* delta,
                  const Unk_934Spring* edges, const float* rest, const float* invMass,
                  uint32_t count, uint32_t edgeCount, const __m128* tolerance,
                  const __m128* strength, const __m128* maximum)
{
    memset(delta,0,count*sizeof(__m128));
    float result = SolveEdges(dt,delta,p,v,nullptr,edges,rest,invMass,edgeCount,tolerance,strength,false);
    for (uint32_t i = 0; i < count; ++i) {
        __m128 d = delta[i];
        v[i] += d*(*maximum*Rcp(_mm_max_ps(Norm(d),*maximum)));
    }
    return result;
}

void sub_0975480(const Unk_ClothCollider*, __m128*, const float*, __m128*, uint32_t,
                 const void*, uint32_t, uint32_t, uint32_t, const __m128*, const __m128*,
                 const __m128*, const __m128*, __m128*);

// @func 0x00902a10
void sub_0902a10(__m128* result, void*, __m128* p, __m128* v, const float* invMass, const float* weights,
                 void*, uint32_t count, const Unk_934Spring* edges, float* rest, uint32_t edgeCount,
                 void*, uint32_t, const void* faces, uint32_t faceCount, const __m128* src,
                 const Unk_946Matrix* matrices, uint32_t matrixCount, const Unk_946Influence* influences,
                 const Unk_ClothCollider* collider, void* scratch, uint32_t bytes, const __m128* tolerance,
                 const __m128* strength, uint32_t mode, void*, const __m128* base, void*, void*, void*,
                 void*, uint32_t iterations, void*, const __m128* dt, const __m128* cutoff,
                 uint32_t stride, float exponent)
{
    for (uint32_t i = 0; i < count; ++i) v[i] = S(weights[i])* *base;
    __m128 identity[] = {_mm_setr_ps(1,0,0,0),_mm_setr_ps(0,1,0,0),_mm_setr_ps(0,0,1,0),_mm_setr_ps(0,0,0,1)};
    Arena a{(uint8_t*)scratch,bytes};
    auto tmp = (__m128*)a.Alloc(count*16);
    sub_0901150(dt,tmp,rest,matrices,matrixCount,influences,identity,p,src,count,edges,edgeCount,
                a.next,a.remaining,stride);
    if (count) BlendVelocity(v,tmp,weights,count,(*cutoff)[0],exponent);
    if (mode == 5) {
        for (uint32_t i = 0; i < iterations; ++i) {
            __m128 maximum = S(100);
            sub_0900b90(dt,p,v,tmp,edges,rest,invMass,count,edgeCount,tolerance,strength,&maximum);
        }
    }
    __m128 one = S(1), zero = Zero(), limit = S(10000);
    sub_0975480(collider,p,invMass,v,count,faces,faceCount,0,1,dt,&one,&zero,&limit,tmp);
    sub_0903370(dt,p,v,count);
    *result = S(1000);
}

namespace {
inline __m128 Weighted(const Unk_934Bend& e, const __m128* p)
{
    return S(e.wc)*p[e.c]+S(e.wd)*p[e.d]+S(e.wa)*p[e.a]+S(e.wb)*p[e.b];
}
}

// @func 0x008fe8a0
void sub_08fe8a0(const __m128* dt, const __m128* x, __m128* f, const Unk_934Spring* edges, uint32_t edgeCount,
                 const Unk_934Bend* bends, uint32_t bendCount, const __m128* springScale, float scale)
{
    for (uint32_t i = 0; i < edgeCount; ++i) {
        const auto& e = edges[i];
        __m128 df = (x[e.b]-x[e.a])*(*dt* *springScale*S(e.stiffness));
        f[e.a] += df;
        f[e.b] -= df;
    }
    for (uint32_t i = 0; i < bendCount; ++i) {
        const auto& e = bends[i];
        __m128 df = S(scale*e.stiffness)* *dt*Weighted(e,x);
        __m128 a = f[e.a], b = f[e.b], c = f[e.c], d = f[e.d];
        f[e.c] = c-S(e.wc)*df;
        f[e.d] = d-S(e.wd)*df;
        f[e.a] = a-S(e.wa)*df;
        f[e.b] = b-S(e.wb)*df;
    }
}

// @func 0x008fe9f0
void sub_08fe9f0(const __m128* dt, const __m128* v, __m128* f, const Unk_934Bend* bends,
                 uint32_t bendCount, uint32_t count, const __m128* drag, const __m128* damping)
{
    for (uint32_t i = 0; i < count; ++i) f[i] -= *drag*v[i]* *dt;
    for (uint32_t i = 0; i < bendCount; ++i) {
        const auto& e = bends[i];
        __m128 df = *damping* *dt*Weighted(e,v);
        f[e.c] -= S(e.wc)*df;
        f[e.d] -= S(e.wd)*df;
        f[e.a] -= S(e.wa)*df;
        f[e.b] -= S(e.wb)*df;
    }
}

// @func 0x008fdf30
void sub_08fdf30(const __m128* dt, const __m128* p, const __m128* v, __m128* f, const float* invMass,
                 const Unk_934Spring* edges, const float* rest, uint32_t edgeCount, const Unk_934Bend* bends,
                 uint32_t bendCount, uint32_t count, const __m128* base, const __m128* springScale,
                 const __m128* drag, const __m128* bendScale, const __m128* damping)
{
    sub_08fe560(dt,p,f,edges,rest,count,edgeCount,base,springScale);
    sub_08fe690(dt,p,v,f,bends,bendCount,bendScale,damping);
    sub_08fe870(dt,v,f,count,drag);
    sub_08fe8a0(dt,v,f,edges,edgeCount,bends,bendCount,springScale,(*bendScale)[0]);
    for (uint32_t i = 0; i < count; ++i) f[i] = *dt*(S(invMass[i])*f[i]);
}

// @func 0x008fe370
void sub_08fe370(const __m128* dt, const __m128* x, __m128* out, const float* invMass,
                 const Unk_934Spring* edges, const float*, uint32_t edgeCount,
                 const Unk_934Bend* bends, uint32_t bendCount, uint32_t count, uint32_t padded,
                 const __m128* springScale, const __m128* drag, const __m128* bendScale, const __m128* damping)
{
    memset(out,0,count*sizeof(__m128));
    sub_08fe9f0(dt,x,out,bends,bendCount,count,drag,damping);
    __m128 sq = *dt* *dt;
    sub_08fe8a0(&sq,x,out,edges,edgeCount,bends,bendCount,springScale,(*bendScale)[0]);
    for (uint32_t i = 0; i < padded; ++i) {
        __m128 w = S(invMass[i]);
        out[i] = w*x[i]-w*w*out[i];
    }
}

namespace {
inline float Inner(const __m128* x, const __m128* y, uint32_t n)
{
    __m128 sum = Zero();
    for (uint32_t i = 0; i < n; ++i) sum += x[i]*y[i];
    return sum[2]+(sum[0]+sum[1]);
}
inline float Ratio(float n, float d) { return d == 0 ? n*0 : n/d; }
}


// @func 0x008fd820
void sub_08fd820(const __m128* dt, const __m128* p, __m128* v, __m128* x, const float* invMass,
                  const Unk_934Spring* edges, const float* rest, uint32_t edgeCount, const Unk_934Bend* bends,
                  uint32_t bendCount, uint32_t count, uint32_t iterations, const __m128* base,
                  const __m128* springScale, const __m128* drag, const __m128* bendScale, const __m128* damping,
                  const __m128* tolerance, float* elapsed)
{
    uint32_t padded = (count+7)&~7u;
    __m128* residual = x+padded;
    __m128* direction = residual+padded;
    __m128* product = direction+padded;
    uint64_t start = __builtin_ia32_rdtsc();
    for (uint32_t i = count; i < padded; ++i)
        x[i] = residual[i] = direction[i] = product[i] = Zero();
    sub_08fdf30(dt,p,v,residual,invMass,edges,rest,edgeCount,bends,bendCount,count,
                base,springScale,drag,bendScale,damping);
    for (uint32_t i = 0; i < count; ++i) direction[i] = x[i] = Zero();
    auto apply = [&](const __m128* a) {
        sub_08fe370(dt,a,product,invMass,edges,rest,edgeCount,bends,bendCount,count,
                    padded,springScale,drag,bendScale,damping);
    };
    apply(x);
    for (uint32_t i = 0; i < count; ++i) residual[i] -= product[i];
    float previous = 0, error = 100.f/count;
    for (uint32_t k = 0; k < iterations && error > (*tolerance)[0]; ++k) {
        float norm = Inner(residual,residual,padded);
        __m128 beta = S(Ratio(norm,previous));
        for (uint32_t i = 0; i < padded; ++i) direction[i] = beta*direction[i]+residual[i];
        apply(direction);
        __m128 alpha = S(Ratio(norm,Inner(direction,product,count)));
        for (uint32_t i = 0; i < count; ++i) {
            residual[i] -= alpha*product[i];
            x[i] += alpha*direction[i];
        }
        error = norm/count;
        previous = norm;
    }
    for (uint32_t i = 0; i < count; ++i) v[i] += S(invMass[i])*x[i];
    uint64_t ticks = __builtin_ia32_rdtsc()-start;
    *elapsed += float(ticks/g_153d958)+float(ticks%g_153d958)/float(g_153d958);
}


// @func 0x008ff8c0
void sub_08ff8c0(const __m128* dt, const __m128* p, __m128* v, const float*, uint32_t count,
                 const Unk_934Face* faces, uint32_t faceCount, __m128* normals, const __m128* drag)
{
    memset(normals,0,count*sizeof(__m128));
    for (uint32_t i = 0; i < faceCount; ++i) {
        const auto& t = faces[i];
        __m128 n = Cross(p[t.b]-p[t.a],p[t.c]-p[t.a]);
        normals[t.a] += n;
        normals[t.b] += n;
        normals[t.c] += n;
    }
    for (uint32_t i = 0; i < count; ++i) {
        __m128 n = normals[i];
        n *= Rsqrt(Dot(n,n));
        v[i] += *dt*(n*(*drag*(Zero()-Dot(v[i],n))));
    }
}

// @func 0x008ffa70
float sub_08ffa70(const __m128* dt, const __m128* p, __m128* v, const float*, const Unk_934Tether* tethers,
                  uint32_t count, void*, const __m128* maximum)
{
    for (uint32_t i = 0; i < count; ++i) {
        uint32_t j = tethers[i].index;
        __m128 d = (*dt*v[i]+p[i])-(*dt*v[j]+p[j]);
        __m128 length = Norm(d);
        __m128 offset = Zero()-_mm_max_ps(Zero(),length-S(tethers[i].length));
        __m128 dv = (d*SafeRcp(length))*offset*Rcp(*dt);
        v[i] += dv*(*maximum*Rcp(_mm_max_ps(Norm(dv),*maximum)));
    }
    return 0;
}

// @func 0x008ffc50
float sub_08ffc50(const __m128* dt, const __m128* p, __m128* v, const Unk_934Spring* edges, const float* rest,
                  const float* invMass, __m128* delta, uint32_t count, uint32_t edgeCount,
                  const __m128* tolerance, const __m128* strength, const __m128* maximum, uint32_t mode)
{
    if (mode != 5) return 500;
    return sub_0900b90(dt,p,v,delta,edges,rest,invMass,count,edgeCount,tolerance,strength,maximum);
}

// @func 0x00900250
float sub_0900250(const __m128* dt, __m128* delta, const __m128* p, const __m128* v,
                  const Unk_934Spring* edges, const float* rest, const float* invMass, uint32_t edgeCount,
                  const __m128* tolerance, const __m128* strength)
{
    return SolveEdges(dt,delta,p,v,nullptr,edges,rest,invMass,edgeCount,tolerance,strength,false);
}

// @func 0x00900950
float sub_0900950(const __m128* dt, __m128* delta, const __m128* p, const __m128* v,
                  const Unk_934Spring* edges, const float* rest, const float* invMass, uint32_t edgeCount,
                  const __m128* tolerance, const __m128* strength)
{
    return SolveEdges(dt,delta,p,v,nullptr,edges,rest,invMass,edgeCount,tolerance,strength,true);
}

// @func 0x009004d0
float sub_09004d0(const __m128* dt, __m128* delta, const __m128* p, const __m128* v, __m128* scratch,
                  const Unk_934Spring* edges, const float* rest, const float* invMass,
                  const uint16_t* indices, uint32_t numIndices, uint32_t count, uint32_t edgeCount,
                  const __m128* tolerance, const __m128* strength, const __m128* maximum)
{
    memset(scratch,0,count*sizeof(__m128));
    float result = SolveEdges(dt,scratch,p,v,delta,edges,rest,invMass,edgeCount,tolerance,strength,false);
    for (uint32_t i = 0; i < (indices ? numIndices : count); ++i) {
        uint32_t j = indices ? indices[i] : i;
        __m128 d = scratch[j];
        delta[j] += d*(*maximum*Rcp(_mm_max_ps(Norm(d),*maximum)));
    }
    return result;
}

// @func 0x008ffd00
float sub_08ffd00(const __m128* dt, __m128* delta, const __m128* p, const __m128* v,
                  const Unk_934Spring* edges, const float* rest, const float* invMass, __m128* scratch,
                  const uint16_t* indices, uint32_t numIndices, uint32_t count, uint32_t edgeCount,
                  const __m128* tolerance, const __m128* strength, const __m128* maximum, uint32_t mode)
{
    switch (mode) {
    case 3: return sub_0900250(dt,delta,p,v,edges,rest,invMass,edgeCount,tolerance,strength);
    case 5: return sub_09004d0(dt,delta,p,v,scratch,edges,rest,invMass,indices,numIndices,count,
                               edgeCount,tolerance,strength,maximum);
    case 6: return sub_0900950(dt,delta,p,v,edges,rest,invMass,edgeCount,tolerance,strength);
    default: return 500;
    }
}

namespace {
inline __m128 Rotate(const __m128* m, __m128 x)
{
    __m128 v = UnkV_Splat2(x)*m[2]+(UnkV_Splat0(x)*m[0]+UnkV_Splat1(x)*m[1]);
    return _mm_blend_ps(v,Zero(),8);
}
inline void Invert(const __m128* m, __m128* inv)
{
    __m128 a = Cross(m[1],m[2]), b = Cross(m[2],m[0]), c = Cross(m[0],m[1]);
    __m128 scale = _mm_blend_ps(Rcp(Dot(c,m[2])),Zero(),8);
    __m128 lo = _mm_unpacklo_ps(a,b), hi = _mm_unpackhi_ps(a,b);
    inv[0] = _mm_shuffle_ps(lo,c,4);
    inv[1] = _mm_shuffle_ps(lo,c,0x1e);
    inv[2] = _mm_shuffle_ps(hi,c,0x24);
    inv[3] = Rotate(inv,Zero()-m[3])*scale+_mm_setr_ps(0,0,0,1);
    for (int k = 0; k < 3; ++k) inv[k] *= scale;
}
inline void Skin(const __m128* rows, const uint16_t* influences, __m128* m)
{
    for (int i = 0; i < 3; ++i) {
        m[i] = rows[3*influences[1]+i]*S(influences[0]*(1.f/65535.f));
        for (int j = 1; j < 4; ++j)
            m[i] += rows[3*influences[2*j+1]+i]*S(influences[2*j]*(1.f/65535.f));
    }
    m[3] = _mm_setr_ps(0,0,0,1);
    _MM_TRANSPOSE4_PS(m[0],m[1],m[2],m[3]);
}
}

// @func 0x00901460
void sub_0901460(__m128* p, __m128* v, const __m128* current, const __m128* previous,
                 const uint16_t* influences, const __m128* frame, const __m128* oldFrame,
                 const void*, uint32_t count, uint32_t stride)
{
    if (!count) return;
    __m128 invFrame[4];
    Invert(oldFrame,invFrame);
    for (uint32_t i = 0; i < count; ++i, influences += 2*stride) {
        __m128 old[4], inv[4], next[4];
        Skin(previous,influences,old);
        Skin(current,influences,next);
        Invert(old,inv);
        p[i] = Transform(frame,Transform(next,Transform(inv,Transform(invFrame,p[i]))));
        v[i] = Rotate(frame,Rotate(next,Rotate(inv,Rotate(invFrame,v[i]))));
    }
}

// @func 0x00901a50
void sub_0901a50(__m128* v, const Unk_934Face* faces, uint32_t faceCount, const __m128* p,
                 const float* invMass, const __m128* wind, const __m128*, const __m128* drag,
                 const __m128* boost, const __m128* dt)
{
    for (uint32_t i = 0; i < faceCount; ++i) {
        const auto& t = faces[i];
        __m128 mean = (v[t.a]+v[t.b]+v[t.c])*S(.333333f);
        __m128 n = Cross(p[t.b]-p[t.a],p[t.c]-p[t.a]);
        __m128 scale = (*boost+S(1))*((Dot(n,*wind-*drag*mean)*S(10000))*S(.2f));
        __m128 impulse = *dt*(scale*(n*Rsqrt(Dot(n,n))));
        v[t.a] += S(invMass[t.a])*impulse;
        v[t.b] += S(invMass[t.b])*impulse;
        v[t.c] += S(invMass[t.c])*impulse;
    }
}

static_assert(sizeof(Unk_934Basis) == 64 && sizeof(Unk_934Binding) == 48, "cloth map strides");

// @func 0x00901c00
void sub_0901c00(__m128* out, const __m128* frame, const __m128* bind, const __m128* p,
                 uint32_t count, const Unk_934Face* faces, const Unk_934Basis* basis, uint32_t faceCount,
                 const Unk_934Binding* map, uint32_t mapCount, void* scratch, uint32_t bytes)
{
    Arena a{(uint8_t*)scratch,bytes};
    auto normals = (__m128*)a.Alloc(count*16);
    auto tangents = (__m128*)a.Alloc(count*16);
    auto bitangents = (__m128*)a.Alloc(count*16);
    auto refs = (uint32_t*)a.Alloc(count*4);
    memset(normals,0,count*sizeof(__m128));
    memset(tangents,0,count*sizeof(__m128));
    memset(bitangents,0,count*sizeof(__m128));
    memset(refs,0,count*sizeof(uint32_t));
    for (uint32_t i = 0; i < faceCount; ++i) {
        const auto& f = faces[i];
        const auto& b = basis[i];
        __m128 pos[] = {p[f.a],p[f.b],p[f.c]};
        __m128 n = Cross(pos[1]-pos[0],pos[2]-pos[0]);
        for (int j = 0; j < 3; ++j) {
            uint32_t k = b.index[j];
            const float* uv = b.uv[j];
            __m128 u = pos[(j+1)%3]-pos[j], v = pos[(j+2)%3]-pos[j];
            normals[k] += n;
            tangents[k] += u*S(uv[0])+v*S(uv[1]);
            bitangents[k] += u*S(uv[2])+v*S(uv[3]);
            ++refs[k];
        }
    }
    auto normalize = [](__m128 v) { return v*Rsqrt(Dot(v,v)); };
    for (uint32_t i = 0; i < count; ++i) {
        normals[i] = normalize(normals[i]);
        tangents[i] *= Rcp(S(float(refs[i])));
        bitangents[i] *= Rcp(S(float(refs[i])));
    }
    for (uint32_t i = 0; i < mapCount; ++i) {
        const auto& m = map[i];
        const auto& f = faces[m.face];
        const auto indices = basis[m.face].index;
        __m128 u = S(m.u), v = S(m.v), w = S(1)-u-v;
        __m128 pos = v*p[f.c]+(u*p[f.b]+w*p[f.a]);
        auto interpolate = [&](const __m128* x) {
            return v*x[indices[2]]+(u*x[indices[1]]+w*x[indices[0]]);
        };
        __m128 t = interpolate(tangents), b = interpolate(bitangents), n = normalize(interpolate(normals));
        __m128 local[4];
        for (int j = 0; j < 3; ++j) {
            const float* axis = m.axis[j];
            __m128 dir = normalize(S(axis[0])*t+S(axis[1])*b+S(axis[2])*n);
            local[j] = Rotate(frame,dir);
        }
        local[3] = Transform(frame,pos);
        uint32_t offset = 3*m.index;
        __m128 x = bind[offset], y = bind[offset+1], z = bind[offset+2], h = _mm_setr_ps(0,0,0,1);
        _MM_TRANSPOSE4_PS(x,y,z,h);
        x = Rotate(local,x);
        y = Rotate(local,y);
        z = Rotate(local,z);
        h = Transform(local,h);
        _MM_TRANSPOSE4_PS(x,y,z,h);
        out[offset] = x;
        out[offset+1] = y;
        out[offset+2] = z;
    }
}

void sub_08e6a60(Unk_ClothCollider*, __m128*, const float*, __m128*, uint32_t, uint32_t, uint32_t,
                 const __m128*, const __m128*, const __m128*, const __m128*);
void sub_08e6f90(Unk_ClothCollider*, const Unk_934Face*, uint32_t, const Unk_934Spring*, uint32_t,
                 __m128*, const float*, __m128*, uint32_t, uint32_t, uint32_t,
                 const __m128*, const __m128*, const __m128*, const __m128*);

// @func 0x008feb10
float sub_08feb10(void*, const __m128* dt, Unk_ClothCollider* collider, __m128* p, __m128* v,
                  const float* invMass, __m128* tmp, uint32_t count, const Unk_934Tether* tethers,
                  const Unk_934Spring* edges, const float* rest, uint32_t edgeCount,
                  const Unk_934Face* faces, uint32_t faceCount, const void* contacts, uint32_t contactCount,
                  uint32_t step, const __m128* tolerance, const __m128* strength, uint32_t mode,
                  const __m128* field_80, uint32_t steps, const __m128* field_90, const __m128* field_98,
                  const __m128* field_a0, uint32_t iterations, uint32_t collisionPasses,
                  uint32_t edgePasses, uint32_t, const __m128* drag, float* elapsed)
{
    uint64_t start = __builtin_ia32_rdtsc();
    __m128 maximum = S(10000);
    if (collider) {
        if (collider->field_64) {
            maximum = S(collider->field_48[0].field_00);
            for (uint32_t i = 0; i < collider->field_64; ++i) {
                const auto& edge = collider->field_48[i];
                maximum = _mm_min_ps(_mm_min_ps(maximum,S(edge.field_00)),S(edge.field_04));
            }
        }
        maximum = maximum*S(.95f)*Rcp(S(float(edgePasses))* *dt);
    }
    bool extended = *reinterpret_cast<const int32_t*>((const uint8_t*)g_1524a70.field_00+0x2f78) > 1;
    auto collide = [&]() {
        if (!collider) return;
        if (extended) {
            sub_08e6f90(collider,faces,faceCount,edges,edgeCount,p,invMass,v,count,step,steps,
                        dt,field_80,field_90,field_a0);
        } else {
            for (uint32_t i = 0; i < collisionPasses; ++i) {
                if (contactCount)
                    sub_0975480(collider,p,invMass,v,count,contacts,contactCount,step,steps,
                                dt,field_80,field_90,field_98,tmp);
                else
                    sub_08e6a60(collider,p,invMass,v,count,step,steps,dt,field_80,field_90,field_a0);
            }
        }
    };
    collide();
    if (_mm_movemask_ps(_mm_cmplt_ps(Zero(),*drag)) == 15)
        sub_08ff8c0(dt,p,v,invMass,count,faces,faceCount,tmp,drag);
    float error = 10000;
    for (uint32_t i = 0; i < iterations; ++i) {
        if (g_16e18f0[0x1a])
            sub_08ffa70(dt,p,v,invMass,tethers,count,tmp,&maximum);
        for (uint32_t j = 0; j < edgePasses; ++j)
            error = sub_08ffc50(dt,p,v,edges,rest,invMass,tmp,count,edgeCount,tolerance,strength,&maximum,mode);
        collide();
    }
    uint64_t ticks = __builtin_ia32_rdtsc()-start;
    elapsed[1] += float(ticks/g_153d958)+float(ticks%g_153d958)/float(g_153d958);
    return error;
}
