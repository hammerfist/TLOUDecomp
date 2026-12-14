// TU 121, game/ai, 0x108d30..0x108fe0, 2 functions. pending4.

#include "unk/process.h"
#include <string.h>

extern U8 g_1576118[],g_15761d0[];
extern I32 g_1576108,g_157610c,g_1576110,g_1576114;
U8 sub_0062b40();

// This settings block is also read byte-wise by AI, so keep its public
// byte-array declaration and initialize only the nonzero defaults here.

// @func 0x00108d30
void sub_0108d30(U8* cfg)
{
    memset(cfg,0,0x290);
    auto f=[&](int off)->float& {return *(float*)(cfg+off);};
    auto i=[&](int off)->I32& {return *(I32*)(cfg+off);};
    f(0x54)=.2f;
    *(U8**)(cfg+0xb0)=g_1576118;
    f(0xa4)=10;
    i(0xcc)=i(0xd4)=1;
    i(0xdc)=i(0xec)=-1;
    cfg[0xf1]=1;
    f(0xf4)=2;
    f(0xf8)=40;
    f(0x100)=8;
    f(0x104)=3;
    i(0x70)=sub_0062b40();
    f(0x1f8)=.5f;
    f(0x5c)=50;
    cfg[0x78]=1;
    f(0x7c)=f(0x80)=2;
    f(0x84)=f(0x88)=3;
    f(0x15c)=4;
    f(0x1d4)=120;
    cfg[0x118]=cfg[0x16e]=1;
    f(0x1e4)=2;
    f(0x1e8)=1.5f;
    f(0x1ec)=2;
    f(0x1f0)=5;
    f(0x138)=20;
    i(0x13c)=1;
    f(0x200)=.85f;
    cfg[0xc6]=cfg[5]=cfg[6]=cfg[0xa]=1;
    f(0x14)=.25f;
    f(0x18)=5;
    cfg[0x20c]=cfg[0x115]=1;
    f(0x214)=1;
    f(0x218)=.75f;
    f(0x254)=1;
    f(0x1dc)=4;
    cfg[0x1b0]=cfg[0x1af]=cfg[0x288]=1;
    i(0x1a4)=i(0x184)=i(0x18c)=i(0x190)=i(0x194)=i(0x19c)=-1;
    f(0x238)=.25f;
    f(0x23c)=.3f;
    i(0x240)=3;
    f(0x244)=.3f;
    i(0x248)=4;
}

// @func 0x00108fe0
void sub_0108fe0()
{
    g_1576108=0;
    g_157610c=150;
    g_1576110=g_1576114=300;
    sub_0108d30(g_15761d0);
}
