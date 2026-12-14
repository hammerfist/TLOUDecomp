// TU 1011, 0x985af0..0x985f90 (3 functions), reconstructed by pending7. Path unresolved.
#include "unk/nd-tu-statics.h"
// @func 0x00985af0 sym=_ZL11sub_0985af0PcmPKcz
// @func 0x00985bb0 sym=_ZL11sub_0985bb0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0985af0, sub_0985bb0)

#include "unk/simd-vec.h"

// Earliest forward interception, clamped to the permitted travel distance.
// The final flag is passed by both known callers but is unused in this body.

// @func 0x00985cd0
Unk_Vec4 sub_0985cd0(const Unk_Vec4* target,const Unk_Vec4* velocity,
                      const Unk_Vec4* origin,const Unk_Vec4* speed,
                      const Unk_Vec4* limit,bool* valid,bool) {
    auto all=[](__m128 bits){ return _mm_movemask_ps(bits)==15; };
    auto small=[](__m128 v){ return _mm_movemask_ps(UnkV_Abs(v)-_mm_set1_ps(.001f))!=0; };
    __m128 vv=UnkV_Dot3(velocity->m,velocity->m);
    if (all(_mm_cmplt_ps(vv,_mm_set1_ps(.00001f)))) {
        if (valid) *valid=true;
        return *target;
    }
    __m128 zero=_mm_setzero_ps(),len=UnkV_SafeSqrt(vv);
    __m128 invLen=all(_mm_cmpgt_ps(len,zero)) ? UnkV_RecipNR(len) : zero;
    __m128 cap=_mm_min_ps(_mm_max_ps(limit->m,zero),_mm_set1_ps(100.f));
    __m128 d=target->m-origin->m;
    __m128 a=vv-speed->m*speed->m;
    __m128 b=UnkV_Dot3(d,velocity->m);
    b+=b;
    __m128 c=UnkV_Dot3(d,d),time=zero;
    bool solved=false;
    if (small(a)) {
        if (!small(b)) {
            time=-(c*UnkV_RecipNR(b));
            solved=all(_mm_cmpge_ps(time,zero));
        }
    } else {
        __m128 disc=b*b-c*(a*_mm_set1_ps(4.f));
        __m128 inv=UnkV_RecipNR(a+a);
        if (all(_mm_cmpgt_ps(disc,zero))) {
            __m128 root=UnkV_SafeSqrt(disc);
            __m128 t0=inv*(root-b),t1=inv*(-b-root);
            time=_mm_min_ps(t0,t1);
            if (all(_mm_cmplt_ps(time,zero))) time=_mm_max_ps(t0,t1);
            solved=all(_mm_cmpge_ps(time,zero));
        } else if (all(_mm_cmpeq_ps(disc,zero))) {
            time=-(b*inv);
            solved=all(_mm_cmpge_ps(time,zero));
        }
    }
    if (valid) *valid=solved;
    return target->m+velocity->m*(solved ? invLen*_mm_min_ps(len*time,cap) : zero);
}
