#pragma once
#include "unk/simple-move.h"
#include "unk/nav.h"
#include "unk/spline.h"

Unk_Vec4 sub_00e5180(const float*);
void sub_00e61c0(void*,float);
float sub_00e61e0(void*,float);
bool sub_00e6210(void*,float);
void sub_00e6aa0(void*,const Unk_Vec4*,float);
void sub_00e6f00(void*);
void sub_00e71d0(void*,I32);
void sub_00e7b30(void*,const Unk_Vec4*,const Unk_Vec4*,float);
void sub_00e7e10(void*,float);
bool sub_00ed100(I32);
U32 sub_00f0360(Character*);
Character* sub_00fd210(void*,U32);
extern __m128 g_1576000;
namespace Steering118 {
using namespace SimpleMove;
using Vec=__m128;
inline Vec& vec(void* p,int offset){return at<V>(p,offset).m;}
inline Vec zero(){return _mm_setzero_ps();}
inline Vec fill(float f){return _mm_set1_ps(f);}
inline Vec xz(Vec v){return _mm_blend_ps(v,zero(),10);}
inline float dot(Vec a,Vec b){return UnkV_Dot3(a,b)[0];}
inline Vec unit(Vec v,Vec fallback){return UnkV_NormalizeOr(v,UnkV_Dot3(v,v),fallback);}
inline bool valid(Vec v){return _mm_movemask_ps(_mm_cmpeq_ps(v,g_1576000))!=15;}
inline float clamp(float x,float low,float high){return x<low?low:x>high?high:x;}
}
