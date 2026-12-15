// TU 732, 0x7362f0..0x73686a, three functions. No source path, audio from callers and neighbours.
// pending6. Tick units from 0x70d410. Fade parameters and process role inferred.
#include "unk/audio-732.h"
#include <math.h>

static Unk_ProcessHandle g_162cdb0;
static I64 g_162cdc0, g_162cdc8, g_162cdd0;
static bool g_162cdd8;
static float clamp732(float f) {return f>0 ? (f<1 ? f : 1) : 0;}
static bool active732() {
    return Unk_ProcessFromHandle(g_162cdb0.m_pRec,g_162cdb0.m_id)!=nullptr;
}
static void stop732() {
    sub_0a7f5c0(g_162cdb0.m_pRec,g_162cdb0.m_id);
    g_162cdb0={};
}

// @func 0x007362f0
void sub_07362f0(float hold,float fade)
{
    hold=hold<.5f?.5f:hold;
    fade=fade<.5f?.5f:fade;
    float rate=sub_070d410(&g_1622210);
    I64 now=I32(sub_070d3d0(&g_1622210));
    if (now>=g_162cdc0) g_162cdc8=now+I64(.25f*rate);
    else if (now>=g_162cdc8) {
        float t=clamp732(now>=g_162cdd0 ? float(now-g_162cdd0)/float(g_162cdc0-g_162cdd0)
                                         : 1-2*(float(now-g_162cdc8)/rate));
        g_162cdc8=now-I64(rate*((1-t)*.5f));
    }
    g_162cdd0=now+I64((hold+.25f)*rate);
    g_162cdc0=g_162cdd0+I64(rate*fade);
    g_162cdd8=false;
}

// @func 0x00736440
void sub_0736440()
{
    if (active732()) stop732();
    sub_0735e00(0,1);
    g_162cdd8=true;
}

// @func 0x00736500
void sub_0736500()
{
    I64 now=I32(sub_070d3d0(&g_1622210));
    I32 rate=sub_070d410(&g_1622210);
    bool active=active732();
    if (now>=g_162cdc0 || now<g_162cdc8 || g_162cdd8) {
        if (active) {stop732();sub_0735e00(0,1);}
        return;
    }
    if (!active) {
        alignas(16) U8 info[sizeof(Unk_SfxSpawnInfo)];
        sub_07033f0(info,0x34286d00,0);
        auto* p=sub_0a80bb0((Unk_SfxSpawnInfo*)info,nullptr);
        if (!p) {g_162cdb0={};return;}
        g_162cdb0.m_pRec=p->m_pHandle;   // +0x0c is not written
        g_162cdb0.m_id=p->field_8c;
        if (!active732()) return;
    }
    float t,volume;
    if (now>=g_162cdd0) {
        t=clamp732(float(now-g_162cdd0)/float(g_162cdc0-g_162cdd0));
        volume=powf(1-t,2.5f);
    } else {
        t=clamp732(1-2*(float(now-g_162cdc8)/float(rate)));
        volume=1;
    }
    sub_0735e00(0,t+(1-t)*.25f);
    Unk_BoxedValue out,args[4]={};
    args[0].m_type=6;
    __builtin_memcpy(&args[0].m_value,&volume,4);
    sub_0a71ca0(&out,nullptr,0,0x019fe6d8,g_162cdb0.m_pRec,g_162cdb0.m_id,args,args+1,args+2,args+3);
}
