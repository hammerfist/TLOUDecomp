// TU 1407, final routine. Playback clock and queued sound events.
#include "unk/net-tu1407.h"
using namespace Unk_SnapshotUpdate;

// @func 0x00c058c0 sym=_ZN21Unk_NetSimpleSnapshot5vf_20Ev
void sub_0c058c0(Unk_NetSimpleSnapshot* s,NdGameObject* fallback)
{
    float dt=sub_09dc4c0();
    float t=0,minimum=0;
    if (s->m_snapshotCount>=3) {
        float oldest=s->m_samples[s->m_snapshotCount-1].field_00;
        t=oldest>s->field_10?oldest:s->field_10;
        if (s->m_samples[2].field_00>t) t+=dt*0.1f;
        auto* clocks=g_1524a70.field_18;
        float gap=(s->m_samples[0].field_00-t)*clocks->field_90.m_timeScale;
        t+=gap<dt?gap*0.5f:dt;
        float delay=2*(*(float*)(clocks->pad_18+4));
        float age=clocks->field_240.m_frame/300.f-t;
        if (age<delay) t-=delay-age;
    }
    if (s->field_08)
        if (auto* ref=Unk_GetNetSession()->vf_08(s->field_08))
            if (auto* p=resolve(ref->m_hObject)) minimum=((Character*)p)->vf_8b0();
    s->field_10=t>minimum?t:minimum;

    for (U32 i=0;i<s->m_eventCount;++i) {
        auto& e=s->m_events[i];
        if (!e.field_04 || !(s->field_10>e.field_00)) continue;
        auto* parent=resolve(e.m_hObject);
        alignas(16) U8 info[sizeof(Unk_SfxSpawnInfo)];
        sub_0702e10((Unk_SfxSpawnInfo*)info,e.field_04,handle(parent?parent:fallback),0,0,3);
        auto* sound=sub_0a80bb0((Unk_ProcessSpawnInfo*)info,nullptr);
        auto target=handle(sound);
        Unk_BoxedValue args[4]={};
        args[0].m_type=10;
        __m128 local;
        if (parent) {
            local=relative(parent->m_boundFrame.GetLocatorWs(),e.field_20);
            sub_0becb40((void**)&args[0].m_value,&local);
        } else sub_0becb40((void**)&args[0].m_value,e.field_20);
        notify(target,parent?0xa75e1fee:0xf4e74c83,args);
        if (sound) {
            args[0].m_type=6;
            args[0].m_value=e.field_30;
            notify(handle(sound),0x19fe6d8,args);
        }
        e.field_04=0;
    }
}
