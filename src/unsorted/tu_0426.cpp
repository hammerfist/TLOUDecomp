// TU 426 (game/net), no source path. Reconstructed by netlead.
#include "unk/net-unit-426.h"

using namespace Unk_Overlay426;

// @func 0x004006b0
void sub_04006b0(void* obj)
{
    auto* p=(Overlay*)obj;
    p->inactive=0;
    memset((U8*)p+4,0,0x50);
    // Q14: per-channel store order of the image: 0, 2, 1 [V 0x4006c6..0x4006f1].
    p->channel[0].id=0xefb1a317;
    p->channel[0].speed=1.f;
    p->channel[2].id=0x3d437466;
    p->channel[2].backdrop=1;
    p->channel[2].speed=1.f;
    p->channel[1].id=0x5dad5a68;
    p->channel[1].backdrop=1;
    p->channel[1].speed=1.f;
}

// @func 0x00400a30
I32 sub_0400a30(void* obj) { return obj!=g_15dd210; }

// @func 0x00400a40
void sub_0400a40(void* obj)
{
    for (auto& c:((Overlay*)obj)->channel)
        c.on=0;
}

// @func 0x00400a50
void sub_0400a50(void* obj,I32 index,I32 enabled,I32)
{
    auto* p=(Overlay*)obj;
    auto& c=p->channel[(U32)index];   // zero-extended index [V mov eax,esi]; INFERRED: unsigned in the original
    if (c.on!=(U8)enabled) {
        if ((U8)enabled) {
            p->timer=0;
            c.stamp=stamp();
            sub_0317670(g_158d680,c.id);
        } else
            sub_03095f0(g_158d680);
    }
    c.on=(U8)enabled;
}

// @func 0x00400ac0
void sub_0400ac0(void* obj,I32 keep)
{
    for (int i=0;i<3;++i)
        if (i!=keep)
            ((Overlay*)obj)->channel[i].on=0;
}

// @func 0x00400700
void sub_0400700(void* obj)
{
    bool second=sub_0411e40(&g_1520050);
    if (obj!=g_15dd210 && !second)
        return;
    auto* p=(Overlay*)obj;
    auto& state=*(I32*)(g_15d5d40+0x57a8);
    I32 old=state;
    if (old==3) {
        auto* t=sub_03ecb60(g_15d5d40,sub_0400a30(p));
        p->inactive=!t || sub_0384e30(t);
    }
    sub_0400a40(p);
    if (old==4 || old==5)
        sub_0400a50(p,old==4 ? 2 : 1,1,0);
    Unk_BoxedValue ret,args[4]={};
    sub_0a71ca0(&ret,nullptr,0,0xe68ae001,g_164a9c8.m_pRec,g_164a9c8.m_id,args,args+1,args+2,args+3);
    if (ret.m_type && (U8)ret.m_value)
        sub_0400a40(p);
    float step=4.f * *(float*)((U8*)g_156a480+0x138);
    for (auto& c:p->channel)
        c.opacity=clamp(c.opacity+(c.on ? step : -step)*c.speed);
    auto* t=sub_03ecb60(g_15d5d40,0);
    I32 delay=0;
    bool show=t && !*(U32*)(g_158d680+8) && sub_0385fc0(t) && state==3 && !sub_03ed9b0(g_15d5d40,&delay);
    p->amount=clamp(p->amount+step*(show ? 1.f : -2.f));
    p->state=old;
}

// @func 0x00400af0
void sub_0400af0(void* obj,Unk_WindowContext* win)
{
    if (((U8*)&g_1568970)[0x17])
        return;
    bool second=sub_0411e40(&g_1520050);
    I32 index=sub_0400a30(obj);
    if ((index && !second) || !*(void**)((U8*)&g_177f750+index*0x38+0x20))
        return;
    for (int i=2;i>=0;--i) {
        auto& c=((Overlay*)obj)->channel[i];
        float f=c.opacity;
        if (f==0)
            continue;
        float alpha=c.on ? 1.f-(1.f-f)*(1.f-f) : f*f;
        float offset[2]={0.f,(c.on ? -1.f : 1.f)*(1.f-alpha)*20.f};
        sub_0317430(g_158d680,win,c.id,offset,f);
        sub_0bac140(win);
        if (c.backdrop)
            sub_03147b0(g_158d680,alpha);
        break;
    }
}

// @func 0x00400c40
void sub_0400c40()
{
    g_15dd200=0;
    sub_04006b0(g_15dd210);
    sub_04006b0(g_15dd210+0x58);
}
