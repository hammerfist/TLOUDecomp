// TU430. Inferred manager layout from the two 20-byte state copies at 0x4049e0.
#pragma once
#include "unk/game-net.h"
#include "unk/script.h"
#include "unk/state-script.h"
#include "unk/render.h"
#include "unk/assert.h"
#include "unk/text.h"
#include <math.h>
#include <string.h>

extern U32 g_15dd360;
void sub_07033f0(void*,U32,U32);
U32 sub_06c3fc0(U32);
I32 sub_045a070(U32);
struct Unk_NetPlayerData;
struct Unk_NetLoadoutItem;
U32 sub_03a7100(Unk_NetPlayerData*,I32,I32);
void sub_03a7210(Unk_NetPlayerData*,I32,U32,I32);
I32 sub_03a7200();
Unk_NetLoadoutItem* sub_038acf0(void*,I32);
Unk_NetPlayerTracker* sub_03ecb60(void*,I32);
bool sub_0381160(I32);
bool sub_03fb6c0(void* mgr);
void sub_04379a0(U32,int16_t,int8_t,U32);

namespace Unk_Booster {
struct Upgrade {
    int8_t level[3];
    U8 pad03;
    U16 repeat;
    U16 pad06;
    I32 currency;
    U8 purchases[3];
    U8 ammo[3];
    U16 pad12;
};
static_assert(sizeof(Upgrade)==20,"upgrade size");

struct Manager {
    const Unk_DcMap* map;
    U32 field08[2];
    int8_t field10[2];
    U16 pad12;
    Upgrade upgrades[2];
    U32 activeId;
    U8 pad40[0xa4];
    U32 fieldE4;
};
template<class T> inline T& at(const void* p,I64 offset)
{
    return *(T*)((U8*)p+offset);
}
inline Manager& manager(void* p) { return *(Manager*)p; }
inline Upgrade& state(void* p,U32 screen) { return manager(p).upgrades[(I32)screen]; }
inline Unk_NetPlayerData* profile(U32 screen)
{
    return (Unk_NetPlayerData*)((U8*)g_15c1f80+(I32)screen*0xf170LL);
}
inline I32 clampLevel(I32 value,I32 low,I32 high)
{
    if (value<low) value=low;
    return value>high ? high : value;
}
const U32 special1=0x864df627, special2=0x8fd78417;
}
