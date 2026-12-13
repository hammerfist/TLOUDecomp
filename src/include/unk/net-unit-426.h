#pragma once
// TU 426 inferred field layouts and declarations.
#include "unk/game-net.h"
#include "unk/process.h"
#include <string.h>
struct Unk_WindowContext;
struct Unk_156a480_target;
extern Unk_156a480_target* g_156a480;
extern U8 g_15dd210[];
extern U32 g_15dd200;
extern Unk_ProcessHandle g_164a9c8;
struct Unk_1568970;
struct Unk_177f750;
extern Unk_1568970 g_1568970;
extern Unk_177f750 g_177f750;
Unk_NetPlayerTracker* sub_03ecb60(void*,I32);
bool sub_03ed9b0(void*,I32*);
void sub_0317670(void*,U32);
void sub_03095f0(void*);
void sub_0317430(void*,Unk_WindowContext*,U32,const float*,float);
void sub_0bac140(Unk_WindowContext*);
void sub_03147b0(void*,float);
namespace Unk_Overlay426 {
struct Channel {
    U8 on,pad[3];
    float opacity,speed;
    U8 backdrop,pad2[3];
    U32 id,stamp;
};
struct Overlay {
    U8 inactive,pad[3];
    float amount;
    Channel channel[3];
    I32 state;
    U32 timer;
};
static_assert(sizeof(Overlay)==0x58,"overlay stride");
inline float clamp(float x) { return x>0 ? (x<1 ? x : 1.f) : 0.f; }
inline U32 stamp() { return *(U32*)((U8*)g_156a480+0x130); }
}
