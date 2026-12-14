#pragma once
#include "unk/gamelib-script.h"
#include "unk/game-object.h"
#include "unk/simd-vec.h"
#include <math.h>

struct Unk_WindPoint { float x, y, z, w; };
extern __m128 g_172e4f0[3];

namespace Wind1161 {
struct Params {
    float base, strength, offset, speed, wavelength, frequency, exponent, floor, bias;
};
struct Settings {
    Unk_Float3 direction;
    Params params;
};
struct Override {
    bool enabled;
    Params params;
    Unk_Float3 direction;
};
inline Override& config(void* wind) {
    return *(Override*)((uint8_t*)wind+0x10f70);
}
inline Settings& view(unsigned i=0) {
    return *(Settings*)(*(uint8_t**)((uint8_t*)&g_177f750+0x28+0x38*i)+0x550);
}
inline Unk_Float3 scale(Unk_Float3 v,float s) { return {v.x*s,v.y*s,v.z*s}; }
inline float dot(Unk_Float3 a,Unk_Float3 b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
inline Unk_Float3 normalize(Unk_Float3 dir) {
    float len=__builtin_sqrtf(dot(dir,dir));
    return scale(dir,len<=1.0842021724855044e-19f ? 1.f : 1.f/len);
}
inline float gust(const Params& p,float phase) {
    return powf(0.5f*sinf(phase*p.frequency)+0.5f,p.exponent)+p.floor;
}
inline Unk_Float3 sample(const Params& p,Unk_Float3 dir,Unk_Float3 pos,float magnitude) {
    Unk_Float3 q=scale(pos,1.f/p.wavelength);
    float a=sinf(q.x*.56f);
    float b=sinf(q.y*.24f+q.z*.399999976f);
    float c=sinf(q.x*.16f-q.y*.399999976f-q.z*.71999997f);
    Unk_Float3 v={dir.x*p.bias+.5f*(a*b+c),
                  dir.y*p.bias+.5f*(c*b+a),
                  dir.z*p.bias+.5f*(a*c+b)};
    return scale(scale(scale(v,gust(p,dot(dir,pos))),magnitude),p.strength);
}
inline __m128 pack(Unk_Float3 v) { return _mm_setr_ps(v.x,v.y,v.z,v.y); }
}
