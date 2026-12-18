// TU 184, 0x016b260..0x016bbb1, 5 functions. No source path string.
// game/ai/controller inferred by neighbour-interpolation. Owner pending2. Offsets and virtual signatures inferred.
#include "unk/ai-anim-controllers.h"
using namespace Unk_Ctrl;

using Traversal=Unk_TraversalController;
void sub_016b9f0(Traversal*,TraversalActionPack*,U32);
void sub_016bac0(Traversal*,TraversalActionPack*);


// @func 0x0016b260
U32 sub_016b260(Traversal* c,TraversalActionPack* p)
{
    auto ac=anim(c->GetCharacter());
    auto frame=c->sub_01600a0(p);
    auto owner=c->GetCharacter();
    auto& exits=c->m_pVarTapAnims->m_exitList;
    U32 chosen=0;
    if (!exits->m_count) return chosen;
    auto& ref=at<Locator>(&frame,0x40);
    float h=at<float>(&ref,4);
    float distance=fabsf(h-at<float>(owner,0x114))/.3f;
    float best=1;
    for (U32 i=0;i<U32(exits->m_count);i++) {
        U32 id=exits->m_pData[i].m_animId;
        Locator start;
        if (!sub_09dcb60(ac,id,&ref,0xcb6a9241,&start,false,0)) continue;
        float difference=fabsf(distance+fabsf(at<float>(&ref,4)-at<float>(&start,4))/-.3f);
        if (difference<best) {
            best=difference;
            chosen=id;
        }
    }
    return chosen;
}

// @func 0x0016b3d0
void sub_016b3d0(Traversal* c,TraversalActionPack* p)
{
    auto owner=c->GetCharacter();
    auto ac=owner?anim(owner):nullptr;
    auto inst=c->m_actionC0.GetTransitionDestInstance(ac);
    switch (c->m_state) {
    case 5: {
        if (ac && inst && inst->sub_09e2e50()>=c->m_pAnimSet->field_10) c->m_flags1=0;
        if (c->m_actionC0.m_1c==1) return;
        auto id=sub_016b260(c,p);
        c->m_flags1=0;
        if (id) sub_016b9f0(c,p,id);
        else sub_016bac0(c,p);
        break;
    }
    case 6: {
        if (c->m_actionC0.m_1c==1) return;
        auto id=sub_016b260(c,p);
        if (id) {
            sub_016b9f0(c,p,id);
            return;
        }
        c->sub_01622e0(p,c->m_pVarTapAnims->field_08,nullptr,0x1dcb7e8d,2,nullptr,nullptr,false);
        auto frame=c->sub_01600a0(p);
        auto current=at<float>(c->GetCharacter(),0x114);
        auto goal=at<float>(&frame,0x44);
        if (goal>at<float>(p,0x64)?current>goal:current<goal) {
            c->m_flags2=1;
            c->sub_0162670(p,inst);
        }
        break;
    }
    case 7:
        if (ac && at<Unk_AnimOverlays*>(ac,0x48)) {
            auto overlays=at<Unk_AnimOverlays*>(ac,0x48);
            auto id=sub_0108c90(slot<const char*>(owner,0xa80),"look","default");
            overlays->sub_09ee180(id,false);
        }
        if (c->m_actionC0.m_1c!=1) {
            c->m_flags1=1;
            c->sub_0162670(p,inst);
        }
    }
}

// @func 0x0016b9f0
void sub_016b9f0(Traversal* c,TraversalActionPack* p,U32 id)
{
    c->sub_01629b0();
    c->m_state=7;
    auto* info=(Unk_AnimCtrl40*)sub_09f9630(anim(c->GetCharacter()));
    info->field_fc=!c->m_flags0?0x812b8345:0xcb9918bf;
    auto ref=c->sub_0160160(p,id);
    c->sub_01622e0(p,id,&ref,0x91eff8b1,2,nullptr,nullptr,false);
    c->sub_01622c0(p,false);
}

// @func 0x0016bac0
void sub_016bac0(Traversal* c,TraversalActionPack* p)
{
    c->m_state=6;
    c->sub_01622e0(p,c->m_pVarTapAnims->field_08,nullptr,0x1dcb7e8d,2,nullptr,nullptr,false);
}

// @func 0x0016bb10
void sub_016bb10(Traversal* c,TraversalActionPack* p)
{
    c->m_state=5;
    ((Unk_AnimCtrl40*)sub_09f9630(anim(c->GetCharacter())))->field_d0=1;
    U32 id=c->m_pAnimSet->m_animId;
    BoundFrame ref(p->m_frame);
    c->sub_01622e0(p,id,&ref,0x91eff8b1,2,nullptr,nullptr,false);
}
