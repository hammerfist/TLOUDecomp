// TU 14, 0x1cff0..0x1d44b, one function, no source path. Audio via neighbours and ARM calls.
// pending6. Blackout/tension mix. Overlay, process ownership and interpolation inferred.
#include "unk/audio-14.h"
#include <math.h>

static Unk_ProcessHandle g_15666c8;
static bool g_15666d8,g_15666d9,g_15666da;
static bool valid14() {
    auto h=g_15666c8;
    return h.m_pRec&&h.m_id&&h.m_pRec->m_pProcess&&h.m_pRec->m_pProcess->field_8c==h.m_id;
}

// @func 0x0001cff0
void sub_001cff0()
{
    auto* arm=&g_1622210;
    if (!sub_07077d0(arm)) return;
    sub_064a660();
    // Upstream wrapper typed void. Its callee ends by storing xmm0 at +0xac.
    g_15666dc=*(float*)(g_16006c0+0xac);
    if (g_15666db) {
        sub_0c84610(2);
        sub_0c84640("Sfx tension blend: %7.2f  (0.0 = normal, 1.0 = tense)%s\n",g_15666dc,
                     ((U8*)arm)[0x1c1d]?" (FORCED: TASK FLAG disable-dialog-sweetening)":"");
    }
    struct Filter {U32 type;float a,b,c;} filter={1,1,520,.5f};
    float val=sub_0722820(arm,"blackout");
    float blend=.5f*powf(val>0?(val<1?val:1):0,.4f);
    if (((U8*)arm)[0x1c2b]) {
        for (int i=1;i<=2;++i) sub_0723a60(arm,i,0,1,1,520,.5f);
        sub_0723a30(arm,true,&filter);
        g_15666d8=true;
        if (g_15666d9&&valid14()) return;
        sub_0a7f5c0(g_15666c8.m_pRec,g_15666c8.m_id);
        alignas(16) U8 info[sizeof(Unk_SfxSpawnInfo)];
        sub_07033f0(info,0xb87b31a2,0);
        auto* p=sub_0a80bb0((Unk_SfxSpawnInfo*)info,nullptr);
        g_15666c8={p?p->m_pHandle:nullptr,p?p->field_8c:0,0};
        g_15666d9=true;
    } else if (blend>0) {
        g_15666da=true;
        auto mix=[&](int i) {
            auto* values=g_15184d0.coeff+3*i;
            return values[0]+values[1]*blend+values[2]*(1-blend);
        };
        float a=mix(0),b=mix(1),c=mix(2),gain=1-g_15184d0.gain*blend;
        for (int i=1;i<=2;i++) sub_0723a60(arm,i,0,g_15184d0.type,a,b,c);
        for (int i=1;i<=2;i++) sub_0723b10(arm,i,gain);
    } else {
        if (g_15666d8||g_15666da)
            for (int i=1;i<=2;i++) sub_0723a60(arm,i,0,0,0,0,0);
        if (g_15666d8) {
            sub_0723a30(arm,false,&filter);
            g_15666d8=false;
        }
        if (g_15666da) {
            for (int i=1;i<=2;i++) sub_0723b10(arm,i,1);
            g_15666da=false;
        }
        if (g_15666d9||valid14()) {
            sub_0a7f5c0(g_15666c8.m_pRec,g_15666c8.m_id);
            g_15666c8={};
            g_15666d9=false;
        }
    }
}
