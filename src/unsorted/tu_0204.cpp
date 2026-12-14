// TU 204, 0x01a13c0..0x01a1f10, 6 functions. No source path string.
// game/ai/controller inferred by neighbour-interpolation+call-graph. Owner pending2. Offsets and virtual signatures inferred.
#include "unk/ai-anim-controllers.h"
using namespace Unk_Ctrl;

#include <float.h>
using Traversal=Unk_TraversalController;
void sub_01a1930(Traversal*,TraversalActionPack*);
void sub_01a1d60(Traversal*,TraversalActionPack*);

static __m128 loopDelta(U32 skel,const Unk_9f99e0_Entry* entry,BoundFrame& frame)
{
    Locator a,b;
    auto ref=frame.GetLocatorWs();
    sub_09dc800(skel,entry,&ref,0xeb87513f,&a,false,0);
    ref=frame.GetLocatorWs();
    sub_09dc800(skel,entry,&ref,0xeb87513f,&b,false,1);
    return b.m_pos.m-a.m_pos.m;
}

// @func 0x001a13c0
I32 sub_01a13c0(Traversal* c,TraversalActionPack* pack,const __m128* position)
{
    auto owner=c->GetCharacter();
    auto frame=c->sub_01600a0(pack);
    auto gap=frame.GetLocatorWs().m_pos.m-*position;
    auto entry=sub_09f99e0(anim(owner),c->m_pVarTapAnims->field_08);
    auto step=loopDelta(Unk_NavCharSkeletonId(owner),entry,pack->m_frame);
    if (dot(gap,gap)>dot(step,step)) return -1;
    auto ctx=sub_086b860(owner);
    BoundFrame out;
    auto choice=sub_08751d0(c,ctx,&frame,c->m_pVarTapAnims->m_exitList,&out,0xcb6a9241,true);
    return choice?I32(choice-c->m_pVarTapAnims->m_exitList->m_pData):-1;
}

// @func 0x001a15a0
void sub_01a15a0(Traversal* c)
{
    auto& elapsed=at<float>(c,0x260);
    elapsed+=GetProcessDeltaTime();
    if (elapsed>c->field_264) elapsed=c->field_264;
}

// @func 0x001a15e0
void sub_01a15e0(Traversal* c,TraversalActionPack* p)
{
    auto inst=c->m_actionC0.GetTransitionDestInstance(anim(c->GetCharacter()));
    switch (c->m_state) {
    case 8:
        if (inst) {
            float phase=inst->sub_09e2e50();
            if (phase>=c->m_pAnimSet->field_10) {
                c->m_flags1=0;
                if (c->field_230>0) {
                    float remain=(1-phase)*inst->sub_09b6c90();
                    c->field_230=0;
                    c->field_238=3;
                    c->field_234=remain>0?1/remain:FLT_MAX;
                }
            }
        }
        if (c->m_actionC0.m_1c!=1) {
            if (c->field_230>0) {
                c->field_230=c->field_22c=c->field_234=0;
                c->field_238=1;
                c->m_flags1=0;
            }
            sub_01a1930(c,p);
        }
        break;
    case 9:
        if (c->m_actionC0.m_1c==1) return;
        if (at<float>(c,0x260)>=c->field_264) {
            sub_01a1d60(c,p);
            return;
        }
        c->sub_01622e0(p,c->m_pVarTapAnims->field_08,nullptr,0x1dcb7e8d,2,nullptr,nullptr,false);
        {
            auto frame=c->sub_01600a0(p);
            auto goal=at<Locator>(&frame,0x40).m_pos.m;
            auto current=at<Locator>(c->GetCharacter(),0x110).m_pos.m;
            if (dot(current-goal,goal-at<Locator>(p,0x60).m_pos.m)>0) {
                c->m_flags2=1;
                c->sub_0162670(p,inst);
            }
        }
        break;
    case 10:
        if (c->m_actionC0.m_1c!=1) {
            c->m_flags1=1;
            c->sub_0162670(p,inst);
        }
        break;
    }
}

// @func 0x001a1930
void sub_01a1930(Traversal* c,TraversalActionPack* p)
{
    c->m_state=9;
    auto owner=c->GetCharacter();
    auto ac=anim(owner);
    auto skel=Unk_NavCharSkeletonId(owner);
    U32 loop=c->m_pVarTapAnims->field_08;
    auto ref=p->m_frame.GetLocatorWs();
    Locator start;
    sub_09dcbd0(ac,c->m_pAnimSet->m_animId,&ref,&start,false,1);
    auto frame=c->sub_01600a0(p);
    auto gap=frame.GetLocatorWs().m_pos.m-start.m_pos.m;
    auto entry=sub_09f99e0(ac,loop);
    if (!entry) return;
    auto step=loopDelta(skel,entry,p->m_frame);
    I32 count=I32(sqrtf(dot(gap,gap))/sqrtf(dot(step,step)));
    at<float>(c,0x260)=GetProcessDeltaTime();
    auto clip=at<Unk_9f99e0_Clip*>(entry,0x28);
    c->field_264=Unk_ClipField28(clip)*Unk_ClipField2c(clip)*count;
    auto next=start.m_pos.m+step*_mm_set1_ps(float(count));
    auto choice=sub_01a13c0(c,p,&next);
    if (choice<0) return;
    c->m_exitIndex=choice;
    U32 exitAnim=c->CurExitAnimRef().m_animId;
    ref=frame.GetLocatorWs();
    Locator end;
    sub_09dcb60(ac,exitAnim,&ref,0xcb6a9241,&end,false,0);
    c->field_270.m=end.m_pos.m-next;
    c->field_270.m=UnkQ_InvRotate(p->m_frame.GetLocatorWs().m_rot.m,c->field_270.m);
    c->sub_01622e0(p,loop,nullptr,0x1dcb7e8d,2,nullptr,nullptr,false);
}

// @func 0x001a1d60
void sub_01a1d60(Traversal* c,TraversalActionPack* p)
{
    c->field_230=1;
    c->field_234=4;
    c->field_238=1;
    c->sub_01629b0();
    c->m_state=10;
    ((Unk_AnimCtrl40*)sub_09f9630(anim(c->GetCharacter())))->field_fc=c->m_flags0?0xcb9918bf:0x812b8345;
    U32 id=c->CurExitAnimRef().m_animId;
    auto frame=c->sub_0160160(p,id);
    c->sub_01622e0(p,id,&frame,0xe5dfb0f0,2,nullptr,nullptr,false);
    c->sub_01622c0(p,false);
}

// @func 0x001a1e40
void sub_01a1e40(Traversal* c,TraversalActionPack* p)
{
    c->m_state=8;
    ((Unk_AnimCtrl40*)sub_09f9630(anim(c->GetCharacter())))->field_d0=1;
    U32 id=c->m_pAnimSet->m_animId;
    BoundFrame ref(p->m_frame);
    c->sub_01622e0(p,id,&ref,0x91eff8b1,2,nullptr,nullptr,false);
    c->field_22c=c->field_230=1;
    c->field_234=0;
    c->field_238=1;
    c->m_exitIndex=~0u;
}
