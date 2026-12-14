#include "unk/simd-vec.h"
namespace {
inline __m128 rotate1(__m128 x) {return _mm_permute_ps(x,0x39);}
inline __m128 rotate2(__m128 x) {return _mm_permute_ps(x,0x4e);}
inline __m128 rotate3(__m128 x) {return _mm_permute_ps(x,0x93);}
// Cyclic pairs of columns. Each lane omits its own column in the
// expansion of a third-order minor.
struct Minors {
    __m128 x,y,z;
    Minors(__m128 a,__m128 b) {
        auto shifted=rotate1(a);
        auto p=_mm_mul_ps(shifted,b);
        auto q=_mm_mul_ps(shifted,rotate2(b));
        auto r=_mm_mul_ps(shifted,rotate3(b));
        x=_mm_sub_ps(rotate1(q),rotate2(p));
        y=_mm_sub_ps(rotate2(r),r);
        z=_mm_sub_ps(q,rotate1(p));
    }
    __m128 expand(__m128 row) const {
        auto sum=_mm_add_ps(_mm_mul_ps(rotate2(row),y),_mm_mul_ps(rotate1(row),x));
        return _mm_add_ps(_mm_mul_ps(rotate3(row),z),sum);
    }
};
static __m128 determinant(__m128 first,__m128 minor) {
    auto products=_mm_mul_ps(first,minor);
    auto pairs=_mm_add_ps(products,rotate2(products));
    return UnkV_Splat0(_mm_sub_ps(pairs,UnkV_Splat1(pairs)));
}
static Unk_Mat44 adjugate(const Unk_Mat44& m,bool inverse) {
    auto a=m.row[0].m,b=m.row[1].m,c=m.row[2].m,d=m.row[3].m;
    Minors bottom(c,d),top(a,b);
    auto odd=_mm_setr_ps(0.f,-0.f,0.f,-0.f);
    auto even=_mm_setr_ps(-0.f,0.f,-0.f,0.f);
    auto first=bottom.expand(b);
    auto p=_mm_xor_ps(first,odd);
    auto q=_mm_xor_ps(bottom.expand(a),even);
    auto r=_mm_xor_ps(top.expand(d),odd);
    auto s=_mm_xor_ps(top.expand(c),even);
    if(inverse) {
        auto det=determinant(a,first);
        auto estimate=_mm_rcp_ps(det);
        auto error=_mm_sub_ps(_mm_setzero_ps(),_mm_add_ps(_mm_mul_ps(estimate,det),_mm_set1_ps(-1)));
        auto scale=_mm_add_ps(estimate,_mm_mul_ps(estimate,error));
        p=_mm_mul_ps(p,scale);
        q=_mm_mul_ps(q,scale);
        r=_mm_mul_ps(r,scale);
        s=_mm_mul_ps(s,scale);
    }
    _MM_TRANSPOSE4_PS(p,q,r,s);
    return {{p,q,r,s}};
}
}

// @func 0x00cd0c90
Unk_Mat44 sub_0cd0c90(const Unk_Mat44& m) {return adjugate(m,true);}

// @func 0x00cd0e50
Unk_Mat44 sub_0cd0e50(const Unk_Mat44& m) {return adjugate(m,false);}

// @func 0x00cd0fc0
Unk_Vec4 sub_0cd0fc0(const Unk_Mat44& m) {
    Minors bottom(m.row[2].m,m.row[3].m);
    return determinant(m.row[0].m,bottom.expand(m.row[1].m));
}
