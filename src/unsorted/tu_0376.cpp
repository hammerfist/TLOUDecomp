// TU 376, 23 functions, 0x00301350..0x00303482 exclusive.
// No source path. Between menutreasurescene and TU 377, called from
// menucontrol. [I] Fixed arena of layout nodes with text and image leaves.
#include "unk/game-menu.h"
#include "unk/render.h"
#include <stddef.h>
#include <string.h>

#include "unk/menu-layout.h"

// @func 0x003013e0
void sub_03013e0(Unk_Node376* n,Unk_Layout376* p)
{
    n->owner=p;
    n->kind=2;
    n->count = 0;
    n->id = 0;
    n->background=nullptr;
    n->inset=Unk_MenuRect(0,0,0,0);
    n->size.x = 0;
    n->size.y = 0;
    n->text=nullptr;
    n->image=nullptr;
}

// @func 0x00301350
void sub_0301350(Unk_Layout376* p,int kind)
{
    p->count=1;
    sub_03013e0(p->nodes,p);
    p->nodes->kind=kind;
    p->nodes->inset=Unk_MenuRect(10,10,10,10);
    p->used = 0;
    p->length = 0;
    p->inset=Unk_MenuRect(8,8,8,8);
    p->clip=Unk_MenuRect(0,0,0,0);
}

// @func 0x00301f30
Unk_Node376* sub_0301f30(Unk_Layout376* p)
{
    if(p->count>=64) return nullptr;
    auto* n=p->nodes+p->count++;
    sub_03013e0(n,p);
    return n;
}

// @func 0x00301fb0
const char* sub_0301fb0(Unk_Layout376* p,const char* s)
{
    int len=(int)strlen(s)+1;
    if(p->length+len>=1088) return "";
    memcpy(p->strings+p->length,s,len);
    const char* result=p->strings+p->length;
    p->length+=len;
    return result;
}

// @func 0x00302020
Unk_Image376* sub_0302020(Unk_Layout376* p,Unk_Image376 v)
{
    if(p->used>=64) return nullptr;
    p->images[p->used].params=v.params;
    return p->images+p->used++;
}

// @func 0x00302080
Unk_Node376* sub_0302080(Unk_Layout376* p,uint32_t id)
{
    for(int i=0;i<p->count;i++) if(p->nodes[i].id==id)return p->nodes+i;
    return nullptr;
}

// @func 0x003020d0
const Unk_Node376* sub_03020d0(const Unk_Layout376* p,uint32_t id)
{
    for(int i=0;i<p->count;i++) if(p->nodes[i].id==id)return p->nodes+i;
    return nullptr;
}

// @func 0x00302c10
void sub_0302c10(Unk_Layout376* p,const Unk_MenuSize* delta)
{
    float x=delta->x,y=delta->y;
    for(int i=0;i<p->count;i++){
        p->nodes[i].rect.x+=x;
        p->nodes[i].rect.y+=y;
    }
}

// @func 0x00302d20
void sub_0302d20(Unk_Node376* n,float scale)
{
    n->size.x*=scale;
    n->size.y*=scale;
    n->rect.x*=scale;
    n->rect.y*=scale;
    n->rect.w*=scale;
    n->rect.h*=scale;
    n->style.m[0]*=scale;
}

// @func 0x00302c60
void sub_0302c60(Unk_Layout376* p,float scale)
{
    for(int i=0;i<p->count;i++) sub_0302d20(p->nodes+i,scale);
    if(p->count>0){
        Unk_MenuSize delta;
        delta.x=(1-scale)*p->nodes->rect.w;
        delta.y=(1-scale)*p->nodes->rect.h;
        sub_0302c10(p,&delta);
    }
}

// @func 0x00302d70
Unk_Node376* sub_0302d70(Unk_Layout376* p,uint32_t id)
{
    auto* n=sub_0302080(p,id);
    return n?n:p->nodes;
}

// @func 0x00302dc0
Unk_Node376* sub_0302dc0(Unk_Node376* n,uint32_t id,int kind,float d)
{
    if(!n->kind || n->count>=12) return nullptr;
    auto* child=sub_0301f30(n->owner);
    if(!child)return nullptr;
    child->id=id;
    child->kind=kind;
    child->inset=Unk_MenuRect(d,d,d,d);
    n->children[n->count++]=child;
    return child;
}

// @func 0x00302e70
Unk_Node376* sub_0302e70(Unk_Node376* n,const Unk_MenuColorXform* style,Unk_Image376 img,int a,int b)
{
    if(!n->count){
        n->style=*style;
        n->image=sub_0302020(n->owner,img);
        n->a=a;
        n->b=b;
        n->inset=n->owner->inset;
    }
    return n;
}

// @func 0x00302f30
Unk_Node376* sub_0302f30(Unk_Node376* n,const Unk_MenuColorXform* style,const char* text,int a,int b,
                         bool clip,bool wrap,bool fit)
{
    if(!n->count){
        n->style=*style;
        n->text=sub_0301fb0(n->owner,text);
        n->a=a;
        n->b=b;
        n->flags=(n->flags&~7)|clip|(wrap<<1)|(fit<<2);
        n->inset=n->owner->inset;
    }
    return n;
}

// @func 0x00303050
Unk_Node376* sub_0303050(Unk_Node376* n,const Unk_MenuSize* size)
{
    n->size=*size;
    return n;
}

// @func 0x00303060
Unk_Node376* sub_0303060(Unk_Node376* n,const Unk_MenuColorXform* style,Unk_Image376 img)
{
    n->background=sub_0302020(n->owner,img);
    n->tint=*style;
    return n;
}


// @func 0x00301450
// First measure children with zero space on the stacking axis. The
// second pass splits spare space after subtracting fixed extents.
void sub_0301450(Unk_Node376* n,const Unk_MenuDrawCtx* ctx,const Unk_MenuSize* pos,
                 const Unk_MenuSize* available)
{
    const auto& d=n->inset;
    Unk_MenuSize origin(pos->x+d.x,pos->y+d.y);
    float w=available->x-(d.x+d.w), h=available->y-(d.y+d.h);
    if(!n->kind){
        if(n->size.x>0)w=n->size.x;
        if(n->size.y>0)h=n->size.y;
        if(!(w>0 && h>0)){
            float limit=w>0?w:10000.f;
            Unk_MenuSize measured(0,0);
            if(n->image || n->text){
                Unk_MenuColorXform style(ctx->m_xform);
                sub_031ac90(&style,&n->style);
                if(n->image){
                    measured=sub_031cf30(ctx->m_00,&style,&n->image->params);
                    if(measured.x>limit){
                        measured.y*=limit/measured.x;
                        measured.x=limit;
                    }
                    float height=h>0?h:10000.f;
                    if(measured.y>height){
                        measured.x*=height/measured.y;
                        measured.y=height;
                    }
                } else {
                    measured=sub_031ce40(ctx->m_00,&style,n->text,limit,n->flags&1,n->flags&2);
                }
            }
            if(!(w>0 && w>measured.x))w=measured.x;
            if(!(h>0 && h>measured.y))h=measured.y;
        }
        n->rect=Unk_MenuRect(origin.x-d.x,origin.y-d.y,(d.x+d.w)+w,(d.y+d.h)+h);
        return;
    }
    bool row=n->kind==1;
    float space=row?w:h;
    int flexible=0;
    float autos=0,share=0,width=0,height=0;
    for(int pass=0;pass<2;pass++){
        Unk_MenuSize cursor(origin);
        width = 0;
        height = 0;
        for(int i=0;i<n->count;i++){
            if(!row && n->kind!=2)continue;
            auto* child=n->children[i];
            float extent=0;
            if(pass){
                float old=row?child->rect.w:child->rect.h;
                float requested=row?child->size.x:child->size.y;
                // [V 0x301884] The test is an addition followed by != 0.
                if(old+((!flexible || !(requested>0))?1.f:0.f)!=0)extent=share;
            }
            Unk_MenuSize room(row?extent:w,row?h:extent);
            sub_0301450(child,ctx,&cursor,&room);
            if(row){
                cursor.x+=child->rect.w;
                width+=child->rect.w;
                if(!(child->rect.h<=height))height=child->rect.h;
            }else{
                cursor.y+=child->rect.h;
                height+=child->rect.h;
                if(!(child->rect.w<=width))width=child->rect.w;
            }
            if(!pass && !((row?child->size.x:child->size.y)>0)){
                flexible++;
                autos+=row?child->rect.w:child->rect.h;
            }
        }
        if(pass || !(space>0) || n->count<=0)break;
        float total=row?width:height;
        if(!flexible)autos=total;
        share=(space-(total-autos))/(flexible?flexible:n->count);
    }
    n->rect=Unk_MenuRect(pos->x,pos->y,width+(d.x+d.w),height+(d.y+d.h));
}

// @func 0x00301430
Unk_Layout376* sub_0301430(Unk_Layout376* p,const Unk_MenuDrawCtx* ctx,
                           const Unk_MenuSize* pos,const Unk_MenuSize* size)
{
    sub_0301450(p->nodes,ctx,pos,size);
    return p;
}

static Unk_MenuRect Interior376(const Unk_Node376* n)
{
    const auto& d=n->inset;
    const auto& r=n->rect;
    return Unk_MenuRect(d.x+r.x,d.y+r.y,(-d.w-d.x)+r.w,(-d.h-d.y)+r.h);
}

static Unk_MenuColorXform Combine376(const Unk_MenuDrawCtx* ctx,const Unk_MenuColorXform* a,
                                      const Unk_MenuColorXform* b)
{
    Unk_MenuColorXform tmp(ctx->m_xform);
    sub_031ac90(&tmp,a);
    Unk_MenuColorXform out(tmp);
    sub_031ac90(&out,b);
    return out;
}

// @func 0x00303100
void sub_0303100(Unk_Node376* n,void* batch,const Unk_MenuDrawCtx* ctx,
                 const Unk_MenuColorXform* extra,Unk_Image376 img)
{
    auto style=Combine376(ctx,&n->style,extra);
    auto r=Interior376(n);
    sub_031cd10(ctx->m_00,batch,&style,&img,&r,n->a,n->b);
}

bool g_158d345, g_158d346; // layout overlay, long-string test

// @func 0x003031f0
void sub_03031f0(Unk_Node376* n,void* batch,const Unk_MenuDrawCtx* ctx,const char* s,
                 const Unk_MenuRect* clip,const Unk_MenuColorXform* extra)
{
    if(g_158d346)s="thissss_is_large_text._this_is_large_text._this_is_large_text._this_is_large_text.";
    float factor=1;
    if(n->flags&4){
        auto size=sub_031ce40(ctx->m_00,&ctx->m_xform,s,Interior376(n).w,n->flags&1,n->flags&2);
        factor=Interior376(n).w/size.x;
        if(1<factor)factor=1;
    }
    auto base=Combine376(ctx,&n->style,extra);
    Unk_MenuColorXform scale;
    scale.m[0]=factor;
    Unk_MenuColorXform style(base);
    sub_031ac90(&style,&scale);
    auto r=Interior376(n);
    Unk_MenuRect box((n->flags&1)?*clip:r);
    sub_031c850(ctx->m_00,batch,&style,s,&r.x,n->a,n->b,n->flags&1,&box.x,n->flags&2,false,false);
}

// @func 0x00302a00
void sub_0302a00(Unk_Node376* n,void* batch,const Unk_MenuDrawCtx* ctx,
                 const Unk_MenuRect* clip,const Unk_MenuColorXform* extra)
{
    if(n->background){
        auto style=Combine376(ctx,&n->tint,extra);
        Unk_MenuRect r(n->rect);
        sub_031cd10(ctx->m_00,batch,&style,n->background,&r,1,1);
    }
    if(n->kind)return;
    if(n->image)sub_0303100(n,batch,ctx,extra,*n->image);
    else if(n->text)sub_03031f0(n,batch,ctx,n->text,clip,extra);
}

// @func 0x00302120
void sub_0302120(Unk_Layout376* p,void* batch,const Unk_MenuDrawCtx* ctx)
{
    static const uint32_t colors[]={0xb0ff0000,0xb0ff8000,0xb0ffff00,0xb000ff00,
                                    0xb000ff80,0xb00080ff,0xb00000ff,0xb08000ff};
    for(int i=0;i<p->count;i++){
        auto* n=p->nodes+i;
        auto fill=[&](uint32_t color,Unk_MenuRect rect){
            Unk_MenuColorXform tint;
            sub_031aa60(&tint,color);
            Unk_MenuColorXform style(ctx->m_xform);
            sub_031ac90(&style,&tint);
            Unk_031cd10Params params={30,0,{0},0,-1,0,-1,1.f};
            sub_031cd10(ctx->m_00,batch,&style,&params,&rect,1,1);
        };
        fill(0x20000000,n->rect);
        fill(0x20ffffff,Interior376(n));
        auto r=n->rect;
        uint32_t c=colors[i%8];
        fill(c,{r.x,r.y,1,r.h});
        fill(c,{r.x,r.y,r.w,1});
        fill(c,{r.x+r.w-1,r.y,1,r.h});
        fill(c,{r.x,r.y+r.h-1,r.w,1});
        if(!n->kind && n->id){
            auto inner=Interior376(n);
            Unk_MenuColorXform scale;
            scale.m[0]=.5f;
            Unk_MenuColorXform style(ctx->m_xform);
            sub_031ac90(&style,&scale);
            float zero[4]={};
            sub_031c850(ctx->m_00,batch,&style,"",&inner.x,n->a,n->b,0,zero,false,false,false);
        }
    }
}

// @func 0x00302950
void sub_0302950(Unk_Layout376* p,void* batch,const Unk_MenuDrawCtx* ctx)
{
    if(g_158d345)sub_0302120(p,batch,ctx);
    for(int i=0;i<p->count;i++){
        Unk_MenuColorXform extra;
        sub_0302a00(p->nodes+i,batch,ctx,&p->clip,&extra);
    }
}
