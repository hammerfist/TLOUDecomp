// TU 1065, ndlib/anim. Reconstruction by pending5. Names and types inferred unless noted.
#include "unk/nd-tu-statics.h"

// @func 0x009b4800 sym=_ZL11sub_09b4800PcmPKcz


// @func 0x009b48c0 sym=_ZL11sub_09b48c0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09b4800, sub_09b48c0)
#include "unk/anim-layer.h"
#include "unk/script.h"

template<class T> static inline T& at1065(void* p,int offset)
{
    return *(T*)((uint8_t*)p+offset);
}

// @func 0x009b4c20
const Unk_AnimTreeKeyRecord* sub_09b4c20(const Unk_AnimTreeKeySource* actor,uint32_t key)
{
    if (!actor) return nullptr;
    // Q14: Check the signed count before advancing the record pointer and wide index.
    if (int32_t(actor->m_numRecords) <= 0) return nullptr;
    for (int64_t i = 0; i < int32_t(actor->m_numRecords); ++i) {
        const auto* record = actor->m_pRecords + i;
        if (record->m_key == key) return record;
    }
    return nullptr;
}

// @func 0x009b4ab0
bool sub_09b4ab0(Unk_DcAnimTransitionGroup* group,Unk_AnimTreeKeySource* actor)
{
    for (int32_t i=0;i<int32_t(group->m_count);++i) {
        if (!actor) return false;
        auto* t=const_cast<Unk_DcAnimTransition*>(group->m_pTransitions+i);
        if (!t || (t->m_flags&0xc00)==0xc00) return false;
        for (uint32_t j=0;j<t->m_numConditions;++j) {
            void* c=t->m_ppConditions[j];
            if (at1065<uint8_t>(c,0xe)&1) {
                void* lambda=at1065<void*>(c,0x10);
                if (at1065<uint32_t>(lambda,0x18)!=0x07963c48) return false;
            }
        }
        uint32_t key=at1065<uint32_t>(t,0x18);
        if (t->m_flags&0x40) {
            auto* sub=(Unk_DcAnimTransitionGroup*)sub_0bc4820(at1065<Unk_DcMap*>(actor,0xa0),key);
            t->m_pSubGroup=sub;
            if (!sub || !sub_09b4ab0(sub,actor)) return false;
        } else {
            auto* record=sub_09b4c20(actor,key);
            if (!record) return false;
            t->m_pTarget=(const Unk_DcAnimState*)record;
        }
    }
    return true;
}

// @func 0x009b49e0
bool sub_09b49e0(void* p)
{
    auto* actor=(Unk_AnimTreeKeySource*)p;
    if (!actor) return false;
    for (int32_t i=0;i<int32_t(actor->m_numRecords);++i) {
        auto* rec=actor->m_pRecords+i;
        auto& flags=at1065<uint64_t>(rec,0x68);
        if (flags&1) continue;
        at1065<void*>(rec,0x10)=p;
        auto* group=at1065<Unk_DcAnimTransitionGroup*>(rec,0x38);
        if (group && !sub_09b4ab0(group,actor)) return false;
        flags|=1;
    }
    auto* map=at1065<Unk_DcMap*>(p,0xa0);
    for (uint32_t i=0;i<uint32_t(map->m_count);++i)
        sub_09b4ab0((Unk_DcAnimTransitionGroup*)map->m_values[i],actor);
    return true;
}
