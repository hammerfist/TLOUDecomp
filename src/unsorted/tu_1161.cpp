// TU 1161, 0xa32c90..0xa338bd (9 functions), reconstructed by pending7. Path unresolved.
#include "unk/nd-tu-statics.h"
// @func 0x00a32c90 sym=_ZL11sub_0a32c90PcmPKcz
// @func 0x00a32d50 sym=_ZL11sub_0a32d50PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a32c90, sub_0a32d50)

#include "unk/nd-wind.h"
using namespace Wind1161;

// @func 0x00a32e70
void sub_0a32e70(void* wind,float base,float strength,float offset,float speed,float wavelength,
                  float frequency,float exponent,float floor,float bias,Unk_Vec3f dir) {
    auto& o=config(wind);
    o.enabled=true;
    o.params={base,strength,offset,speed,wavelength,frequency,exponent,floor,bias};
    // Q14: copy the three direction floats together to retain the split 4-byte and 8-byte stores.
    __builtin_memcpy(&o.direction, &dir, sizeof(o.direction));
}

// @func 0x00a32ee0
Unk_Float3 sub_0a32ee0(void* wind,unsigned index,Unk_Float3 pos,Unk_Float3 axis,float time,float amount) {
    auto& o=config(wind);
    if (!o.enabled && index>*(unsigned*)((uint8_t*)&g_177f750+0x88)) return {};
    auto dir=normalize(o.enabled ? o.direction : view(index).direction);
    auto& p=o.enabled ? o.params : view(index).params;
    float weight=p.base+dot(axis,axis)*(1.f-p.base);
    if (weight<=0 || weight>=3) return {};
    float magnitude=__builtin_sqrtf(weight)*amount;
    auto delta=scale(normalize(axis),p.offset);
    auto drift=scale(scale(dir,p.speed),time+.1f*magnitude);
    return sample(p,dir,{pos.x+delta.x-drift.x,pos.y+delta.y-drift.y,pos.z+delta.z-drift.z},magnitude);
}

// @func 0x00a33380
Unk_Float3 sub_0a33380(void* wind,Unk_WindPoint pos,float time) {
    auto& w=*(Settings*)wind;
    auto drift=scale(scale(w.direction,w.params.speed),time);
    return sample(w.params,w.direction,{pos.x+drift.x,pos.y+drift.y,pos.z+drift.z},1.f);
}

// @func 0x00a335a0
void sub_0a335a0(const Settings* w,float time) {
    __m128 dir=pack(w->direction);
    g_172e4f0[0]=dir;
    g_172e4f0[1]=dir*_mm_set1_ps(w->params.speed)*_mm_set1_ps(time);
    g_172e4f0[2]=dir*_mm_set1_ps(w->params.bias);
}

// @func 0x00a335f0
Unk_Vec4 sub_0a335f0(const Settings* w,const Unk_Vec4& pos) {
    const Params& p=w->params;
    __m128 point=pos.m+g_172e4f0[1];
    __m128 q=point*UnkV_RecipNR(_mm_set1_ps(p.wavelength));
    __m128 k=UnkV_RecipNR(_mm_set1_ps(25.f));
    float a=sinf(UnkV_HSum3(q*(k*_mm_setr_ps(14,0,0,0)))[0]);
    float b=sinf(UnkV_HSum3(q*(k*_mm_setr_ps(0,6,10,6)))[0]);
    float c=sinf(UnkV_HSum3(q*(k*_mm_setr_ps(4,-10,-18,-10)))[0]);
    __m128 wave=_mm_setr_ps(a,b,c,b);
    __m128 noise=wave*_mm_permute_ps(wave,0x39)+_mm_permute_ps(wave,0x4e);
    return (noise*_mm_set1_ps(.5f)+g_172e4f0[2])*_mm_set1_ps(p.strength)*_mm_set1_ps(gust(p,UnkV_Dot3(point,g_172e4f0[0])[0]));
}

// @func 0x00a337d0
Unk_Vec4 sub_0a337d0(void* wind) {
    auto& o=config(wind);
    __m128 dir=pack(o.enabled ? o.direction : view().direction);
    return dir*UnkV_RsqrtNR(UnkV_Dot3(dir,dir));
}

// @func 0x00a33890
float sub_0a33890(void* wind) {
    auto& o=config(wind);
    return o.enabled ? o.params.speed : view().params.speed;
}
