#pragma once
// Shared SIMD expressions reconstructed from repeated transforms in the interaction TUs.
#include "unk/interaction-fields.h"
#include "unk/bound-frame.h"
#include <math.h>

namespace Unk_Interaction {
inline V zero() { return _mm_setzero_ps(); }
inline V up() { return _mm_setr_ps(0,1,0,0); }
inline V forward() { return _mm_setr_ps(0,0,1,0); }
inline V identity() { return _mm_setr_ps(0,0,0,1); }
inline V splat(float f) { return _mm_set1_ps(f); }
inline float x(V v) { return _mm_cvtss_f32(v); }
inline float y(V v) { return x(UnkV_Splat1(v)); }
inline float z(V v) { return x(UnkV_Splat2(v)); }
inline float dot(V a,V b) { return x(UnkV_Dot3(a,b)); }
inline V flat(V v) { return _mm_blend_ps(v,zero(),2); }
inline V unit(V v,V fallback=zero()) { return UnkV_NormalizeOr(v,UnkV_Dot3(v,v),fallback); }
inline V axisY(V q)
{
    V a=UnkV_Splat0(q), b=UnkV_Splat1(q), c=UnkV_Splat2(q), d=UnkV_Splat3(q);
    V v=_mm_unpackhi_ps(_mm_unpackhi_ps(a*b-d*c,b*c+d*a),zero()-(a*a+c*c));
    return v+v+up();
}
inline V axisZ(V q)
{
    V a=UnkV_Splat0(q), b=UnkV_Splat1(q), c=UnkV_Splat2(q), d=UnkV_Splat3(q);
    V v=_mm_unpackhi_ps(_mm_unpackhi_ps(a*c+d*b,zero()-(a*a+b*b)),b*c-d*a);
    return v+v+forward();
}
inline V cycle(V v) { return _mm_permute_ps(v,9); }
inline V cross(V a,V b) { return cycle(a*cycle(b)-cycle(a)*b); }
inline V conjugate(V q) { return _mm_xor_ps(q,_mm_setr_ps(-0.f,-0.f,-0.f,0)); }
inline V rotate(V q,V v)
{
    V t=cross(q,v);
    V r=UnkV_Splat3(q)*t+cross(q,t);
    return v+(r+r);
}
inline V product(V a,V b)
{
    V neg=zero()-a;
    V u=_mm_shuffle_ps(a,neg,0x1b);
    V v=_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(_mm_blend_ps(neg,a,9)),1));
    V w=_mm_permute_ps(_mm_blend_ps(neg,a,10),0xb1);
    return ((UnkV_Splat3(b)*a+UnkV_Splat0(b)*u)+UnkV_Splat1(b)*v)+UnkV_Splat2(b)*w;
}
inline Locator world(const void* p) { return at<BoundFrame>(p,0xd0).GetLocatorWs(); }
}
