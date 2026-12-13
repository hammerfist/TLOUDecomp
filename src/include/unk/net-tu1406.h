#pragma once
#include "unk/process.h"
#include "unk/ndlib-util.h"
#include "unk/game-object.h"
#include "unk/bound-frame.h"
#include "unk/sce-net.h"
#include "unk/state-script.h"
#include "unk/anim-layer.h"

namespace Unk_PhaseControl {
inline bool local(Unk_NetController* self,NdGameObject* object) {
    if (Unk_GetNetSession()->vf_40()) return false;
    auto* target=self->vf_10(uint64_t(object));
    return !target || target->vf_18();
}
inline void play(NdGameObject* object,const Unk_NetPhaseSample& sample) {
    Unk_SsAnimateParams params;
    params.m_animId=sample.field_00;
    params.m_speed=0;
    params.m_flags=(params.m_flags&~6u)|(sample.field_70_1?2:4);
    params.m_startPhase=sample.field_08;
    if (sample.field_70) OverrideApOrigin(&params,sample.m_frame);
    auto* handle=*(Unk_ProcessHandleRec**)((U8*)object+0x78);
    U32 id=*(U32*)((U8*)object+0x8c);
    Unk_BoxedValue args[4]={},result;
    args[0].m_type=15;
    sub_0becb40((void**)&args[0].m_value,&params);
    sub_0a71ca0(&result,handle,id,0x9a3f435,handle,id,args,args+1,args+2,args+3);
}
}
