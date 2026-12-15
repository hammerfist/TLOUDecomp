// TU717. Actor viewer animation time bar, derived from TU1365. Inferred private
// layout, including the point argument omitted by the generic vf_38 declaration.
#include "unk/actor-viewer.h"
#include "unk/anim-layer.h"
#include "unk/ndlib-io.h"
#include "unk/msg.h"
#include "unk/startup.h"
using Inst717=Unk_AnimSimpleInstance;
using Rect717=Unk_Rect_14d7f10;
struct Point717 {float x,y;};
struct Bar717 {void** slots;U32 top,bottom,left,right;I32 mode;float begin,end,hover;};
template<class T>static T& get717(const void* p,U32 off){return *(T*)((U8*)p+off);}
void ctor717(void*) __asm__("_ZN16Unk_T1365TimeBarC2Ev");
void draw717(void*,Unk_WindowContext*) __asm__("_ZN16Unk_T1365TimeBar4DrawEP17Unk_WindowContext");
extern void* g_14d7e88[];
const AnimLayer* sub_09fab70(const void*,U32);
bool sub_09e0310(const Inst717*);
float sub_09e0330(const Inst717*);
float sub_09e0340(const Inst717*);
void sub_09e0260(Inst717*,float,bool);
struct Unk_EffTagTable;
float sub_0a0c2b0(const void*);
float sub_0a0c2c0(const Unk_EffTagTable*);
bool sub_0a0c3a0(const Unk_EffTagTable*);
U32 sub_0a0c2a0(const void*);
U32 sub_0a0c410(void*);
void* sub_0a0c420(void*,U32);
U32 sub_09d4600(void*);
I32 sub_09d4610(const void*);
float sub_09d4630(const void*);
U32 sub_09d4640(const void*);

// @func 0x006f5860
void sub_06f5860(void* obj)
{
    ctor717(obj);
    auto* bar=(Bar717*)obj;
    bar->slots=g_14d7e88+2;
    bar->hover=-1;
}
static NdActorViewer* viewer717()
{
    return (NdActorViewer*)Unk_ProcessFromHandle(g_16206a8.m_pRec,g_16206a8.m_id);
}

// @func 0x006f63b0
Process* sub_06f63b0()
{
    auto* v=viewer717();
    return v?v->sub_06f85a0():nullptr;
}

// @func 0x006f6440
Process* sub_06f6440(){return viewer717()->sub_06f85a0();}

// @func 0x006f6060
const Inst717* sub_06f6060()
{
    auto* p=(NdGameObject*)sub_06f63b0();
    auto* control=p?sub_07dcc00(p):nullptr;
    auto layer=control?sub_09fab70(control,0xe2ddd867):nullptr;
    return layer?sub_09b5ee0((const Unk_AnimSimpleLayer*)layer):nullptr;
}

// @func 0x006f62f0
Inst717* sub_06f62f0()
{
    auto* p=(NdGameObject*)sub_06f6440();
    auto* control=p?sub_07dcc00(p):nullptr;
    auto layer=control?sub_09f9d20(control,0xe2ddd867):nullptr;
    return layer?sub_09b5ef0(layer):nullptr;
}

// @func 0x006f64d0
float sub_06f64d0()
{
    auto p=sub_06f6060();
    return p&&sub_09e0310(p)?sub_09e0340(p):1.f;
}

// @func 0x006f6510
void sub_06f6510(Bar717*,float time)
{
    auto actor=sub_06f6440();
    auto inst=sub_06f62f0();
    if(inst&&sub_09e0310(inst)){
        float frame=sub_09e0330(inst)*time;
        get717<float>(actor,0x504)=frame;
        get717<float>(g_1524d10,0x100)=frame;
        sub_09e0260(inst,frame,false);
    }
}

// @func 0x006f6610
float sub_06f6610()
{
    auto inst=sub_06f6060();
    if (!inst || !sub_09e0310(inst)) return 1.f;
    float scale=sub_09e0140(inst);
    return scale*sub_09e0340(inst);
}

// @func 0x006f6660
bool sub_06f6660()
{
    auto inst=sub_06f6060();
    return inst&&sub_09e0310(inst);
}

// @func 0x006f6680
Rect717 Unk_Widget_717::vf_00() const
{
    Rect717 r;
    r.field_08=field_08;r.field_0c=field_0c;
    r.field_10=field_10;r.field_14=field_14;
    return r;
}

// @func 0x006f66a0
void Unk_Widget_717::vf_08(const Rect717& r)
{
    field_08=r.field_08;field_0c=r.field_0c;
    field_10=r.field_10;field_14=r.field_14;
}
// Original single ret slots.

// @func 0x006f66c0
void Unk_Widget_717::vf_20(){}

// @func 0x006f66d0
void Unk_Widget_717::vf_40(){}
struct Track717 {U32 key,count;U8* data;};
static Track717* track717(const Inst717* inst)
{
    if(!inst||!sub_09e0310(inst))return nullptr;
    auto clip=get717<void*>(inst,0x60);
    return clip&&get717<void*>(clip,40)?get717<Track717*>(clip,72):nullptr;
}
struct Range717 {
    Rect717 rect;
    float start,end,scale;
    Range717(Bar717* bar):rect(((Unk_Widget_717*)bar)->vf_00()){
        auto duration=(float(*)(Bar717*))bar->slots[12];
        start=duration(bar)*bar->begin;
        end=duration(bar)*bar->end;
        scale=end==start?0:(bar->right-bar->left)/(end-start);
    }
};

// @func 0x006f6130
void sub_06f6130(Bar717* bar,Point717 point)
{
    bar->hover=-1;
    if(point.y<0||point.y>24||point.x<0||point.x>bar->right-bar->left)return;
    auto track=track717(sub_06f62f0());
    if(!track)return;
    Range717 range(bar);
    float closest=5;
    for(U32 i=0;i<track->count;i++){
        float frame=sub_0a0c2b0(track->data+i*24),time=frame/30;
        if(time<range.start||time>range.end)continue;
        float d=__builtin_fabsf((time-range.start)*range.scale-point.x);
        if(d<=closest){bar->hover=frame;closest=d;}
    }
}
static void tags717(Unk_EffTagTable* table,float frame)
{
    char text[512]={};
    sub_0a0c2a0(table);
    size_t n=__builtin_snprintf(text,sizeof text,"    %s: frame: %3.1f","",frame);
    for(U32 i=0;i<sub_0a0c410(table)&&n<510;i++){
        auto tag=sub_0a0c420(table,i);
        if(!tag)continue;
        switch(sub_09d4600(tag)){
        case 0x11aca8f3:case 0x2f9e5beb:case 0x56753d3e:case 0xaf738bf4:
            n+=__builtin_snprintf(text+n,512-n," %s: %3.1f","",sub_09d4630(tag));break;
        case 0x25666a68:case 0xb726ce12:case 0xed4ee266:case 0x60389c5e:case 0x89e96364:
            sub_09d4640(tag);
            n+=__builtin_snprintf(text+n,512-n," %s: %s","","");break;
        case 0xe7b4948:case 0x5548e660:
            n+=__builtin_snprintf(text+n,512-n," %s: %u","",U32(sub_09d4610(tag)));break;
        default:n+=__builtin_snprintf(text+n,512-n," %s: ???? ","");
        }
    }
    if(n<511)text[n]='\n';
    sub_0c84c70(2,"%s",text);
}

// @func 0x006f5890
void sub_06f5890(Bar717* bar,Unk_WindowContext* ctx)
{
    draw717(bar,ctx);
    auto inst=sub_06f6060();
    auto track=track717(inst);
    if(!track)return;
    Range717 range(bar);
    float now=sub_09d0690(inst);
    for(U32 i=0;i<track->count;i++){
        auto* table=(Unk_EffTagTable*)(track->data+i*24);
        float start=sub_0a0c2b0(table);
        float end=sub_0a0c3a0(table)?sub_0a0c2c0(table):start;
        if(start/30>range.end||end/30<range.start)continue;
        bool hover=bar->hover>start-.25f&&bar->hover<end+.25f;
        U32 color=hover?0xfff040ff:0xff0000bf;
        I32 x=(start/30-range.start)*range.scale;
        sub_0aefb60(&range.rect,ctx,x,6,x,22,color);
        if(end>start){
            I32 y=(end/30-range.start)*range.scale;
            sub_0aefb60(&range.rect,ctx,y,6,y,22,color);
            sub_0aefa80(&range.rect,ctx,(color&0xf040ff)|0x7f000000,x,12,y,16);
        }
        if(hover||(now>start-.25f&&now<end+.25f)){
            sub_0c85090(2,hover?0xfff040ff:0xffffffff);
            tags717(table,start);
        }
    }
    sub_0c85090(2,0xffffffff);
}
