// TU420. Menu event layout inferred from the customization and emblem callbacks.
#pragma once
#include "unk/custom-player-manager.h"
#include "unk/game-menu.h"
#include "unk/text.h"
#include "unk/render.h"

extern U8 g_15d1a18;
extern I32 g_15d1a28;
extern void* g_1590218;
I32 sub_04068e0(void*,I32,void*);
bool sub_0406d00(void*,I32,U32,I32);
bool sub_0407150(void*,I32,const void*);
void sub_031c0a0(void*,I32);
const Unk_Custom::Entry* sub_03e8800(void*,I32,I32);
U32 sub_03e9f30(void*);
U32 sub_03e87f0(void*);
void sub_03eab30(void*,U32);
void sub_03e8410(void*);
void sub_03e9ec0(void*);
void sub_03ea8d0(void*);
I32 sub_03ea630(void*,I32,U32);
void sub_03ea4c0(void*,I32,U32);
U32 sub_03ea4d0(void*,I32);
void sub_03ea9a0(void*);
void sub_03eace0(void*,U32);
void sub_03eac00(void*);

namespace Unk_CustomMenu {
using namespace Unk_Custom;
struct Tint { U32 color; float alpha; };   // Row tint/alpha, stored as one value [V 0x3e6564]
struct Row {
    I32 op,pad04;
    I64 index;
    I32 kind,pad14;
    void* texture;
    U32 param,tableLo,tableHi,texIndex,extra;
    Tint tint;                              // +0x34
    I32 pad3c,flag,pad44;
    const char* text;
    I32 category;
    U32 option;
    I32 icon,label,pad60,selected;
    U8 pad68[0x1c];
    float width,height;
    U8 pad8c[12];
    I32 context;
};
static_assert(__builtin_offsetof(Row,context)==0x98,"callback event");
inline I32 screen() { return at<I32>(g_158d680,0x2890); }
inline const char* label(U32 key) { return sub_0be50f0(&g_1a89460,key); }
inline void* unlock(U32 id) { return sub_0405e90(g_15dd3b0,id,0); }
inline I32 state(I32 slot,U32 id) { return sub_04068e0(g_15dd3b0,slot,unlock(id)); }
inline void icon(Row* r,I32 kind,void* texture=nullptr,Tint tint=Tint{~0u,1})
{
    r->kind=kind;
    r->texture=texture;
    r->param=0;
    r->tableLo=0;
    r->tableHi=0;
    r->texIndex=~0u;
    r->extra=0;
    r->tint=tint;
}
inline void material(Row* r,U32 id)
{
    if (void* data=(void*)LookupPointer(id)) {
        auto ref=sub_0af6800(data);
        icon(r,5);
        r->tableLo=ref.m_words[0];
        r->tableHi=ref.m_words[1];
        r->texIndex=ref.m_index;
    }
}
inline I32 selectedType(I32 slot,I32 team,const Types* list)
{
    I32 type=sub_03ea630(g_15d38c0,team,at<U32>(save(slot),team?0x664:0x660));
    return type>list->m_count ? 0 : type;
}
inline void confirm()
{
    sub_030f3a0(0);
    sub_03ea9a0(g_15d38c0);
    sub_030fcc0(g_158d680,false);
}
inline bool toggle(Row* r,I32 category)
{
    if (r->flag) sub_031c0a0(g_158d680+0x10,category);
    return r->flag!=0;
}
}

#include "unk/sce-net.h"
bool sub_0309890(void*,U32,U32,U32,U32,U32,U32);
I32 sub_0314900(void*,bool,U32,bool*);
U32 sub_03170c0(const void*);
void sub_040ee00(const I32*);
bool sub_0407300(void*,I32,U32);
void sub_0406a30(void*,I32,U32,I32);
I32 sub_03e8170(void*,I32,I32);
void sub_03eada0(void*,I32);
void* sub_03e8200(void*,void*,U32,U32);
void sub_03ea4a0(void*,const void*);
Process* sub_0373cb0(void*);
extern U32 g_15d1a30;
namespace Unk_CustomMenu {
inline void store(U32 key,bool animation=false)
{
    auto data=unlock(key);
    if (!data) return;
    auto list=at<void*>(data,0x18);
    auto requirements=at<U8*>(list,8);
    if (!animation && at<I32>(requirements,0)!=4) return;
    if (!animation && (I32(g_151c030.sub_09a0c60())>1 || sub_03c1860())) {
        sub_0309890(g_158d680,0xd6858b2b,0xc6467f2d,0,0,0,0);
        return;
    }
    I32 product=-1;
    for (I32 i=0;i<at<I32>(list,0);++i)
        if (at<I32>(requirements,i*12)==4) {
            product=at<I32>(requirements,i*12+8);
            break;
        }
    if (auto item=sub_03bbe80(g_15c3398,product)) {
        if (sub_03b42a0())
            sub_0309890(g_158d680,0x10ed00db,0xc6467f2d,0,0,0,0);
        else if (!sub_09958b0(&g_1520b80,item,0))
            sub_030f5f0(g_158d680,0x310c1d9f,sub_040ee00,nullptr);
    }
}
inline void showLock(Row* r,U32 id,I32 slot)
{
    if (sub_0406d00(g_15dd3b0,slot,id,0)) icon(r,50);
    else if (state(slot,id)==1) material(r,0xb2861d7e);
}
inline void setFocus(Row* r,I32 category)
{
    sub_03eace0(g_15d38c0,toggle(r,category));
    if (!r->flag) sub_03eac00(g_15d38c0);
}
struct Color {
    float x,y,z,w;
    U32 rgb() const { return 0xff000000u|(U32(I64(x*255))<<16)|(U8(I64(y*255))<<8)|U8(I64(z*255)); }
};
using Colors=Unk_DcList<Color>;
inline const Colors* colors(U32 id)
{
    return (const Colors*)LookupPointerOrDefault(id,nullptr);
}
}

#include "unk/emblem-manager.h"
#include "unk/ndlib-io.h"
extern Unk_156a480_target* g_156a480;
const void* sub_0bc4d50(U32,U32,const void*);
void sub_0372f40(void*,U32);
bool sub_0406fa0(void*,I32,I32,I32,I32);
Unk_TextureMap* sub_037f450(void*,I32);
U32 sub_037f4f0(void*,I32);
Unk_TextureMap* sub_037f5d0(void*,I32,I32);
void sub_037fcb0(void*);
I32 sub_037fef0(void*,I32);
I32 sub_037ff10(void*);
U32 sub_037ff30(void*,I32,I32);
U32 sub_037ff70(void*);
U32 sub_037fff0(void*,U8);
void sub_0380080(void*,float,float);
void sub_03800e0(void*,float);
void sub_0380130(void*,float);
float sub_0380180(void*);
float sub_03801a0(void*);
I32 sub_039e860(I32,I32);
struct Unk_NetPlayerData;
U32 sub_03a7100(Unk_NetPlayerData*,I32,I32);
extern U32 g_15d1a40,g_15d1a1c,g_15d1a44,g_151dc2c,g_15d1a48;
extern U8 g_15d1a4c;
namespace Unk_CustomMenu {
struct Animation { U32 id,label,pad; };
inline U32& layerIndex() { return at<U32>(g_1598730,0x198); }
inline void image(Row* r,Unk_TextureMap* tex)
{
    icon(r,tex?3:0,tex);
}
inline Unk_Joypad* pad()
{
    return (Unk_Joypad*)((U8*)g_156a480+0x830+screen()*0x310LL);
}
inline Unk_NetPlayerData* profile()
{
    return (Unk_NetPlayerData*)((U8*)g_15c1f80+0xf170LL*g_1590210);
}
}
extern const Unk_DcList<Unk_CustomMenu::Animation>* g_15d1a38;

extern U8 g_15d1a01,g_15c3823;
extern I32 g_15d1a04,g_15d1a08,g_15d1a0c,g_15d1a10,g_15d1a14;
extern U8* const g_1512a10;
bool sub_0612d50(struct Unk_GameHud*,I32,void*,void*,I32,const I32*);
void sub_040a320(U32);
bool IsMeLateJoining();
namespace Unk_CustomMenu {
inline void applyLoadout(bool active,U32 preset,I32 slot)
{
    I32 player=g_1590210;
    if (!active) {
        g_15c1f88[player]=slot;
        g_15c1f8c[player]=preset;
    }
    g_15c1f98[player]=preset;
    g_15c1f94[player]=slot;
    at<U32>(save(player),0x2d0)=preset?preset:slot;
    sub_03a5e30(profile());
    if (active) {
        sub_030fcc0(g_158d680,false);
        sub_030fcc0(g_158d680,false);
        auto msg=label(0x7c60adbd);
        I32 duration=1200;
        sub_0612d50((Unk_GameHud*)(g_1512a10+g_1590210*0x5f0),0,(void*)msg,nullptr,-1,&duration);
    } else if (Unk_NetInfo4a8()==1) g_15c3823=1;
    else sub_040a320(0x69e10dad);
}
}
