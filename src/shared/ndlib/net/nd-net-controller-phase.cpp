// TU 1406, remaining controller update. Additional vtable arguments are
// visible at the indirect calls in this routine but absent from sce-net.h.
#include "unk/net-tu1406.h"

// @func 0x00c04bb0
void sub_0c04bb0(Unk_NetController* self,NdGameObject* object)
{
    using namespace Unk_PhaseControl;
    if (auto* snapshot=self->m_pSimple) {
        using Update=void(*)(Unk_NetSimpleSnapshot*,NdGameObject*);
        (*(Update**)snapshot)[4](snapshot,object);
    }
    void* control=sub_07dcc00(object);
    auto* layer=control?sub_09f9d20(control,0x7339d08c):nullptr;
    float& previous=*(float*)self->pad_4c;
    U32& lastId=*(U32*)(self->pad_4c+4);
    if (!layer || !self->m_pPhase || Unk_GetNetSession()->vf_38()) {
        if (local(self,object)) previous=-1;
        return;
    }
    I32 frame=g_1524a70.field_18->field_240.m_frame;
    auto* anim=sub_09b5ef0(layer);
    Unk_NetPhaseSample sample;
    if (anim && local(self,object) && anim->m_name!=0x41c84248) {
        U32 id=anim->m_name;
        float phase=sub_09e0140(anim);
        bool changed=phase!=previous;
        if ((frame>=I32(self->field_48) && changed) || self->field_60_1 || id!=lastId) {
            previous=phase;
            lastId=id;
            ++self->field_54;
            using Publish=void(*)(Unk_NetController*,NdGameObject*,U32,float,const BoundFrame*,bool);
            auto publish=(*(Publish**)self)[6];
            const BoundFrame* ref=sub_09d0780(anim)?&sub_09d07a0(anim):nullptr;
            publish(self,object,id,phase,ref,sub_09e03a0(anim));
            self->field_48=frame+90;
            self->field_60_1=changed;
        }
        if (changed) self->field_60_1=true;
    } else if (self->m_pPhase->GetSnapshotPhase(&sample)) {
        float rate;
        float phase=self->m_pPhase->sub_0c1d770(self->field_60_2,frame/300.f,object,sample,&rate);
        if (anim && anim->m_name==sample.field_00) {
            sub_09e01f0(anim,phase,false);
            anim->m_88=0;
            if (sample.field_70) sub_09d0790(anim,sample.m_frame);
        } else play(object,sample);
    }
    self->m_pPhase->sub_0c1d850();
}
