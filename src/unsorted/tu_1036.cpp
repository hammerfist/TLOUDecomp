// TU 1036, 0x9a2580..0x9a291b, 6 functions. No source path string.
// Module inferred from neighbouring ndlib/net units.
#include "unk/nd-tu-statics.h"
#include "unk/net-tu1036.h"

// @func 0x009a2580 sym=_ZL11sub_09a2580PcmPKcz
// @func 0x009a2640 sym=_ZL11sub_09a2640PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09a2580,sub_09a2640)

// @func 0x009a2760
void sub_09a2760(uint64_t* out)
{
    uint64_t local;
    sceRtcGetCurrentTick(&local);
    if (!(g_16f12e0&1)) {
        uint64_t network;
        sceRtcGetCurrentNetworkTick(&network);
        g_16f12f0=local;
        g_16f12e0=1;
        g_16f12e8=network;
    }
    *out=local-g_16f12f0+g_16f12e8;
}

// @func 0x009a27e0
int64_t sub_09a27e0(int32_t seconds)
{
    uint64_t now,adjusted;
    Unk_04f45d0 date;
    int64_t result;
    sub_09a2760(&now);
    sceRtcTickAddSeconds(&adjusted,&now,seconds);
    sceRtcSetTick(&date,&adjusted);
    sceRtcGetTime_t(&date,&result);
    return result;
}

// @func 0x009a2890
int32_t* sub_09a2890(int32_t* out,int64_t timestamp)
{
    float delta=float(difftime(sub_09a27e0(0),timestamp));
    *out=Unk_NetTime::frame()-int32_t(delta*300);
    return out;
}

// @func 0x009a28e0
int64_t sub_09a28e0(const int32_t* stamp)
{
    int32_t frames=Unk_NetTime::frame()-*stamp;
    return sub_09a27e0(0)-int64_t(frames/300.f);
}
