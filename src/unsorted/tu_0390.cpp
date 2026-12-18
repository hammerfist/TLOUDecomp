// TU 390, 15 functions, 0x00373ec0 .. 0x00374d02 (exclusive).
// No path. "general/menu/menu-colors" in surferCmd, after TU 389.
// [I] Palette of 48 named colours. Float channels are linear, packed
// channels are stored with red in the low byte. Class names unknown.
#include <stdint.h>
#include <math.h>
#include <strings.h>
#include <string.h>
#include "unk/game-menu.h"
#include "unk/ndlib-io.h"
#include "unk/ndlib-util.h"

struct Unk_PaletteEntry {
    uint32_t key;
    float rgba[4];
    uint32_t packed;
};
struct Unk_MenuPalette {
    int32_t count;
    Unk_PaletteEntry entries[48];
};
static_assert(sizeof(Unk_PaletteEntry)==24,"palette stride");

static inline uint32_t Channel390(float v)
{
    return (uint32_t)((v>0 ? (v<1 ? v : 1.f) : 0.f)*255.f);
}
static inline uint32_t Pack390(float r,float g,float b,float a)
{
    return Channel390(r) | (Channel390(g)<<8) | (Channel390(b)<<16) | (Channel390(a)<<24);
}

// @func 0x00374570
void sub_0374570(Unk_PaletteEntry* e,uint32_t color)
{
    const float unit=1.f/255.f;
    float a=(color>>24)*unit;
    float b=((color>>16)&255)*unit;
    float g=((color>>8)&255)*unit;
    float r=(color&255)*unit;
    e->rgba[3]=a;
    e->rgba[0]=powf(r,2.2f);
    e->rgba[1]=powf(g,2.2f);
    e->rgba[2]=powf(b,2.2f);
    e->packed=Pack390(e->rgba[0],e->rgba[1],e->rgba[2],a);
}

// @func 0x003746b0
void sub_03746b0(Unk_PaletteEntry* e,uint32_t color)
{
    // Q14: Split the packed channels before normalizing the RGBA values.
    e->packed = color;
    const uint32_t a = color >> 24;
    const uint32_t b = (color >> 16) & 255;
    const uint32_t g = (color >> 8) & 255;
    const uint32_t r = color & 255;
    e->rgba[0] = r * (1.f / 255.f);
    e->rgba[1] = g * (1.f / 255.f);
    e->rgba[2] = b * (1.f / 255.f);
    e->rgba[3] = a * (1.f / 255.f);
}

// @func 0x00374390
void sub_0374390(Unk_MenuPalette* p,uint32_t key,uint32_t color,bool gamma)
{
    if (p->count>=48) return;
    auto* entry=&p->entries[p->count++];
    entry->key=key;
    if (gamma) sub_0374570(entry,color);
    else sub_03746b0(entry,color);
}

// @func 0x00373f00
// [V] The compiler folded the gamma transforms. Channel bytes below
// inferred by reversing the exponent and rounding to the nearest byte.
void sub_0373f00(Unk_MenuPalette* p)
{
    for (auto& e:p->entries) {
        e.rgba[0]=e.rgba[1]=e.rgba[2]=0;
        e.rgba[3]=1;
    }
    p->count=0;
    sub_0374390(p,0x18848035,0x00d1b18a,true);
    sub_0374390(p,0xdd1aba30,0xfb8b6a5b,true);
    sub_0374390(p,0x6e77efc9,0x66142158,true);
    sub_0374390(p,0xfcec3a28,0x9c646058,true);
    sub_0374390(p,0xf82d279f,0xff6b5d41,true);
    sub_0374390(p,0xf56e0146,0x7e574834,true);
    sub_0374390(p,0xf1af1cf1,0x8c001421,true);
    sub_0374390(p,0xd0018013,0xff724a34,true);
    sub_0374390(p,0x9d29eeee,0xffceb9a6,true);
    sub_0374390(p,0x69d545c1,0xddad8579,true);
    sub_0374390(p,0x4fb749e6,0x05ffffff,true);
    sub_0374390(p,0xa1bec40a,0xffffffff,true);
    sub_0374390(p,0xfab820e5,0xe0837255,true);
    sub_0374390(p,0xcc5f9f30,0x19a8a8a8,true);
    sub_0374390(p,0xb303576a,0xe4553d3d,true);
    sub_0374390(p,0x17821399,0xff00a2ff,true);
    sub_0374390(p,0x3ca691f3,0xffafafaf,true);
    sub_0374390(p,0x83c5396e,0xff7cce96,true);
    sub_0374390(p,0xcfe873aa,0xffffefcb,true);
    sub_0374390(p,0x6e2297ba,0xff808080,true);
}

// @func 0x00373ec0
Unk_MenuPalette* sub_0373ec0()
{
    struct Palette : Unk_MenuPalette { Palette() { sub_0373f00(this); } };
    static Palette colors; // 0x1597bc0, guard 0x1598048
    return &colors;
}

// @func 0x00374720
Unk_PaletteEntry* sub_0374720(Unk_MenuPalette* p,uint32_t key)
{
    for (int i=0;i<p->count;++i)
        if (p->entries[i].key==key) return &p->entries[i];
    return nullptr;
}

// @func 0x00374750
uint32_t sub_0374750(const Unk_PaletteEntry* e)
{
    const float power=1.f/2.2f;
    float r=powf(e->rgba[0],power),g=powf(e->rgba[1],power),b=powf(e->rgba[2],power);
    return Pack390(r,g,b,e->rgba[3]);
}

// @func 0x00374840
Unk_MenuColor sub_0374840(const Unk_MenuColor& src) { return src; }

// @func 0x00374850
Unk_MenuColor sub_0374850(uint32_t key,float scale)
{
    const auto* entry=sub_0374720(sub_0373ec0(),key);
    if (!entry) return Unk_MenuColor(1,1,1,scale);
    const float* c=entry->rgba;
    return Unk_MenuColor(c[0],c[1],c[2],c[3]*scale);
}

// @func 0x00374930
uint32_t sub_0374930(uint32_t key,uint8_t alpha)
{
    const auto* entry=sub_0374720(sub_0373ec0(),key);
    if (!entry) return 0xffffffu | ((uint32_t)alpha<<24);
    uint32_t c=entry->packed;
    uint32_t a=((c>>24)*alpha)>>8;
    const float unit=1.f/255.f;
    return Pack390((c&255)*unit,((c>>8)&255)*unit,((c>>16)&255)*unit,a*unit);
}

// @func 0x00374ab0
bool sub_0374ab0(Unk_MenuPalette* p,uint32_t key,const Unk_MenuColor* c)
{
    auto* entry=sub_0374720(p,key);
    if (!entry) return false; // [V 0x374ad3] A miss leaves all entries untouched.
    sub_03746b0(entry,Pack390(c->m[0],c->m[1],c->m[2],c->m[3]));
    return true;
}

// @func 0x00374a80
bool sub_0374a80(Unk_MenuPalette* p,const char* name,const Unk_MenuColor* c)
{
    return sub_0374ab0(p,StringToStringId(name,true),c);
}

// @func 0x00374b50
// [V] The entire function is ret. No callers or relocations found.
// Argument list and purpose unresolved.
void sub_0374b50() {}

// @func 0x00374b60
// "surferCmd" [N registration 0x374cfd]. The dispatcher supplies argv[1].
void cmd_surferCmd(int argc,const char* const* argv)
{
    if (strcasecmp("patchparam4",argv[1]) || argc!=8) return;
    if (strcmp(argv[2],"general/menu/menu-colors") || !strstr(argv[3],"g_cColor")) return;
    const char* name=argv[3]+8;
    if (!strcmp(name,"PrintAll")) {
        sub_0373ec0();
        return;
    }
    Unk_MenuColor c;
    for (int i=0;i<4;++i) c.m[i]=(float)sub_0d0c320(argv[i+4]);
    sub_0374a80(sub_0373ec0(),name,&c);
}

// @func 0x00374ce0 sym=_GLOBAL__sub_I_tu_0390.cpp
static uint8_t g_1598050;
static struct Unk_Register390 {
    Unk_Register390(){ sub_09ada40(&g_1598050,"surferCmd",(Unk_CmdHandler)cmd_surferCmd,nullptr,true); }
} s_registration390;
