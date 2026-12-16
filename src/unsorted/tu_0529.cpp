// TU 529, 0x51e390..0x51ea9e, 7 functions. No source path.
// Between bow-aim-control.cpp and player-move-scripted.cpp.
// Player settings defaults. Byte ranges exclude padding and fields left
// untouched by the original stores. Field names remain unknown.
#include "unk/game-object.h"
#include "unk/game-player.h"
#include <string.h>

U8 g_15f5110[0x340];
U16 g_15f5450;

namespace {
void clear(U8* p,int from,int end) {memset(p+from,0,end-from);}
template<int N> void values(U8* p,int offset,const float (&v)[N])
{
    memcpy(p+offset,v,sizeof(v));
}
}

// @func 0x0051e9b0
void sub_051e9b0(U8* p) {p[0]=0;}

// @func 0x0051e9c0
void sub_051e9c0(U8* p)
{
    clear(p,0,6);
    memset(p+8,0xff,4);    // two 32-bit -1 fields (two dword stores) [V]
    memset(p+12,0xff,4);
    p[16]=0;
    p[17]=1;
    values(p,20,{2.f});
    p[24]=0;
}

// @func 0x0051e9f0
void sub_051e9f0(U8* p)
{
    // Q14: one store per field, in address order as in the image.
    p[0]=1;
    p[1]=1;
    p[2]=1;
    values(p,4,{1.f});
    values(p,8,{1.f});
    p[12]=1;
    p[13]=0;
    p[14]=1;
    p[15]=1;
    p[16]=1;
    p[17]=0;
    p[18]=0;
    p[19]=1;
    p[20]=1;
    clear(p,21,25);
}

// @func 0x0051ea40
void sub_051ea40(U8* p)
{
    // Q14: statement order of the image's stores (+5, +8, +0, +12, +13, +16).
    p[5]=0;
    clear(p,8,12);
    clear(p,0,4);
    p[12]=1;
    p[13]=1;
    values(p,16,{1.6f});
}

// @func 0x0051ea70
void sub_051ea70(U8* p) {p[0]=0;}

// @func 0x0051e390
void sub_051e390(U8* p)
{
    clear(p,0,4);
    p[4]=1;
    for(int i=8;i<0x38;i+=16) clear(p,i,i+12);
    p[0x38]=p[0x3b]=p[0x3e]=1;
    p[0x39]=p[0x3a]=p[0x3c]=p[0x3d]=0;
    values(p,0x40,{.15f});
    p[0x44]=p[0x45]=1;
    clear(p,0x48,0x5a);
    p[0x4e]=p[0x50]=p[0x52]=1;
    values(p,0x5c,{.2f});
    p[0x60]=p[0x61]=0;
    values(p,0x64,{.85f});
    clear(p,0x68,0x77);
    p[0x6d]=p[0x73]=p[0x74]=p[0x75]=1;
    values(p,0x78,{1.f,.9f,0.f,.9f});
    clear(p,0x88,0x8e);
    values(p,0x90,{.85f});
    memset(p+0x94,0xff,4);
    p[0x98]=1;
    clear(p,0x99,0xa2);
    values(p,0xa4,{5.f});
    clear(p,0xa8,0xab);
    values(p,0xac,{10.f,3.f});
    clear(p,0xb4,0xbc);
    p[0xb5]=p[0xba]=1;
    values(p,0xbc,{-1.f});
    p[0xc0]=0;
    clear(p,0xc4,0xc9);
    clear(p,0xcc,0xd1);
    clear(p,0xd4,0xe1);
    p[0xd4]=2;
    p[0xd9]=p[0xdb]=1;
    values(p,0xe4,{.75f,2.25f,1.13f,1.f,3.f,.6f,9.f,6.f,30.f});
    p[0x108]=0;
    values(p,0x10c,{18.f});
    clear(p,0x110,0x121);
    p[0x110]=2;
    p[0x114]=1;
    values(p,0x124,{.1f});
    p[0x128]=0;
    values(p,0x12c,{1.f,1.f});
    clear(p,0x134,0x13a);
    clear(p,0x13b,0x13e);
    values(p,0x140,{45.f,5.6f});
    clear(p,0x148,0x155);
    p[0x152]=1;
    values(p,0x158,{.2f,1.f,2.f,.25f,40.107044f});
    clear(p,0x16c,0x18e);
    p[0x170]=p[0x18c]=1;
    values(p,0x180,{1.f});
    clear(p,0x18f,0x194);
    clear(p,0x198,0x1a4);
    p[0x1a8]=p[0x1aa]=1;
    clear(p,0x1ab,0x1b2);
    sub_051e9c0(p+0x1ac);
    sub_051e9f0(p+0x1c8);
    sub_051ea40(p+0x1e4);
    p[0x1f8]=0;
    clear(p,0x1fa,0x205);
    values(p,0x208,{1.f});
    p[0x20c]=p[0x211]=0;
    p[0x20d]=p[0x20e]=p[0x20f]=p[0x210]=1;
    clear(p,0x218,0x224);
    clear(p,0x228,0x22c);
    clear(p,0x22d,0x22f);
    clear(p,0x230,0x256);
    p[0x253]=1;
    p[0x257]=p[0x258]=1;
    clear(p,0x259,0x25d);
    p[0x262]=p[0x265]=1;
    p[0x263]=p[0x264]=0;
    values(p,0x268,{3000.f,.5f,1.f,5.9f});
    clear(p,0x278,0x27d);
    clear(p,0x284,0x288);
    values(p,0x288,{.5f,.31f,1.75f,.35f,4.f,2.f,-.3f,.7f,
                    1.5f,2.5f,1.5f,1.4f,-.3f,2.5f,5.7f,-1.f,-1.f});
    clear(p,0x2cc,0x2d4);
    p[0x2cc]=p[0x2ce]=p[0x2cf]=1;
    clear(p,0x2d8,0x2e1);
    clear(p,0x2e2,0x2ed);
    p[0x2ee]=0;
    p[0x2ef]=1;
    clear(p,0x2f1,0x2f5);
    values(p,0x2f8,{-1.f});
    clear(p,0x2fc,0x2ff);
    clear(p,0x328,0x32c);
    p[0x331]=p[0x332]=0;
    p[0x333]=1;
    values(p,0x334,{0.f,.3f});
}

// @func 0x0051ea80
void sub_051ea80()
{
    sub_051e390(g_15f5110);
    g_15f5450=0;
}
