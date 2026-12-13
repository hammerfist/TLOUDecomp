// TU 339 camera obstacle probes. Inferred layout from 0x29ba90 and 0x29bcb0.
#pragma once
#include "unk/camera.h"
#include "unk/ndphys.h"
#include "unk/game-player.h"
Character* GetPlayer(I32);

namespace Unk_Camera339 {
struct Result {
    Unk_Vec4 pos;
    float fraction;
};
struct Probes {
    U32 count;
    U8 pad[0x11c];
    Unk_SimpleProbe probes[4];
    Unk_CastJob* job() { return (Unk_CastJob*)((U8*)this+0x50); }
};
static_assert(__builtin_offsetof(Probes,probes)==0x120,"probe offset");
inline bool test(Character* player, U32 offset)
{
    return (*(bool(**)(Character*))(*(U8**)player+offset))(player);
}
inline float length(__m128 v)
{
    return _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(v,v)));
}
}
