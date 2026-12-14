// NOT an original header. Shared declarations extracted from TUs 134 and 146
// by pending3 for callers in behavior-cover.cpp and TU 285.
#pragma once
#include "unk/behavior.h"

static const U32 kBehaviorCoverReloadTypeId = 0xc7e05b14;

class BehaviorCoverReload : public Behavior
{
public:
    BehaviorCoverReload() : Behavior(kBehaviorCoverReloadTypeId) {}
    virtual ~BehaviorCoverReload();
    virtual void vf_50(Unk_Npc* pNpc);
    virtual void vf_60(Unk_Npc* pNpc);

    static void* TypeFactory(void* pParams, void* pMem);
};   // 0x38 [V 0x11077e]

void sub_01107b0(BehaviorCoverReload*);

class BehaviorPickUp : public Behavior
{
public:
    struct Params   // 0x20 bytes
    {
        U32                   m_typeId;      // +0x00 [V][N]
        Unk_ProcessHandleRec* m_hObjRec;     // +0x08 [V]
        U32                   m_hObjId;      // +0x10 [V]
        U32                   pad_14;
        bool                  m_heldItem;    // +0x18 [V]

        Params();
    };

    BehaviorPickUp(const void* pRawParams);
    virtual ~BehaviorPickUp();
    virtual void vf_50(Unk_Npc* pNpc);
    virtual void vf_60(Unk_Npc* pNpc);

    static void* TypeFactory(void* pParams, void* pMem);
    bool sub_01186a0(Unk_Npc* pNpc);

    Params m_params;   // +0x38 [V]
    bool   m_done;     // +0x58 [V]
};
// 0x1188fe leaves the process returned by 0x105cb0 in rax. The callers
// test this and read its handle (0x1150f4).
Process* sub_01188d0(void*);
