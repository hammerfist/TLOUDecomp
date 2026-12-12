#pragma once
#include "unk/game-menu.h"
#include <stddef.h>

// TU 376 fixed-capacity layout tree and drawing records [I].
struct Unk_Layout376;
struct Unk_Image376 {
    Unk_031cd10Params params;
    uint32_t tail; // 48 byte stride, last 4 not assigned
};
struct Unk_Node376 {
    int kind;
    uint32_t id;
    Unk_Layout376* owner;
    Unk_Node376* children[12];
    int count;
    Unk_MenuRect rect, inset;
    Unk_MenuSize size;
    int a,b;
    Unk_MenuColorXform style;
    const char* text;
    Unk_Image376* image;
    uint8_t flags;
    Unk_Image376* background;
    Unk_MenuColorXform tint;
};
struct Unk_Layout376 {
    Unk_MenuRect inset;
    Unk_Node376 nodes[64];
    int count;
    char strings[1088];
    int length;
    Unk_Image376 images[64];
    int used;
    Unk_MenuRect clip;
};
static_assert(sizeof(Unk_Node376)==0x118 && offsetof(Unk_Node376,style)==0xa4,"node");
static_assert(offsetof(Unk_Layout376,clip)==0x565c,"arena");

void sub_03013e0(Unk_Node376* n,Unk_Layout376* p);
void sub_0301350(Unk_Layout376* p,int kind);
Unk_Node376* sub_0301f30(Unk_Layout376* p);
Unk_Image376* sub_0302020(Unk_Layout376* p,Unk_Image376 v);
Unk_Node376* sub_0302080(Unk_Layout376* p,uint32_t id);
void sub_0302c10(Unk_Layout376* p,const Unk_MenuSize* delta);
void sub_0302d20(Unk_Node376* n,float scale);
void sub_0302c60(Unk_Layout376* p,float scale);
Unk_Node376* sub_0302d70(Unk_Layout376* p,uint32_t id);
Unk_Node376* sub_0302dc0(Unk_Node376* n,uint32_t id,int kind,float d);
Unk_Node376* sub_0302e70(Unk_Node376* n,const Unk_MenuColorXform* style,Unk_Image376 img,int a,int b);
Unk_Node376* sub_0302f30(Unk_Node376* n,const Unk_MenuColorXform* style,const char* text,int a,int b,
                         bool clip,bool wrap,bool fit);
Unk_Node376* sub_0303050(Unk_Node376* n,const Unk_MenuSize* size);
Unk_Node376* sub_0303060(Unk_Node376* n,const Unk_MenuColorXform* style,Unk_Image376 img);
void sub_0301450(Unk_Node376* n,const Unk_MenuDrawCtx* ctx,const Unk_MenuSize* pos,
                 const Unk_MenuSize* available);
Unk_Layout376* sub_0301430(Unk_Layout376* p,const Unk_MenuDrawCtx* ctx,
                           const Unk_MenuSize* pos,const Unk_MenuSize* size);
void sub_0303100(Unk_Node376* n,void* batch,const Unk_MenuDrawCtx* ctx,
                 const Unk_MenuColorXform* extra,Unk_Image376 img);
void sub_03031f0(Unk_Node376* n,void* batch,const Unk_MenuDrawCtx* ctx,const char* s,
                 const Unk_MenuRect* clip,const Unk_MenuColorXform* extra);
void sub_0302a00(Unk_Node376* n,void* batch,const Unk_MenuDrawCtx* ctx,
                 const Unk_MenuRect* clip,const Unk_MenuColorXform* extra);
void sub_0302120(Unk_Layout376* p,void* batch,const Unk_MenuDrawCtx* ctx);
void sub_0302950(Unk_Layout376* p,void* batch,const Unk_MenuDrawCtx* ctx);

const char* sub_0301fb0(Unk_Layout376* p,const char* s);
const Unk_Node376* sub_03020d0(const Unk_Layout376* p,uint32_t id);
