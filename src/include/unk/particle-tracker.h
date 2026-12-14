#pragma once
// Shared declaration from TU 802, also used by PartTracker in TU 83.
#include "unk/state-script.h"
#include "unk/game-object.h"

class NdParticleTracker : public Process
{
public:
    NdParticleTracker() { sub_076e9c0(&m_action); }   // inlined into the factory 0x7c36d0 [V]
    virtual ~NdParticleTracker();                                 // 0x7c3940 / 0x7c3950
    virtual void vf_58();                                         // +0x058 0x7c3930 request "Active"
    virtual I32  vf_60(Unk_ProcessSpawnInfo* pInfo);              // +0x060 0x7c2b80 Init
    virtual void vf_78(Unk_Event* pEvent);                        // +0x078 0x7c3600
    virtual U32  vf_80();                                         // +0x080 0x7c3650
    virtual void vf_158();                                        // +0x158 0x7c29b0 OnKillProcess
    virtual void vf_168(const char* pMessage);                    // +0x168 0x7c3660
    virtual void vf_180(const BoundFrame* pFrame);                // +0x180 0x7c2a60 spawn the effect at a frame [I]
    class Active;

    static Locator GetAttachLocator(NdGameObject* pGameObj, StringId32 joint, StringId32 attachPoint);
    void sub_07c2a10();
    void sub_07c2ab0(const Locator& loc);
    void sub_07c2f50(Locator* pOut);
    void sub_07c32b0();
    void sub_07c36a0(Process* pTarget);

    // Fields [V] (factory 0x7c36d0, Init 0x7c2b80); names [I].  Process dsize 0xc8.
    StringId32       m_type;          // +0xc8 Unk_EffInfo field_04; only 0x68a84033 is handled
    StringId32       m_groupId;       // +0xcc particle group (Unk_EffInfo field_08)
    Unk_EffHandle    m_hTarget;       // +0xd0 object followed (Unk_EffInfo m_hTarget)
    StringId32       m_attachPoint;   // +0xe0 position from this attach point ... (EffInfo +0x6c)
    StringId32       m_posJoint;      // +0xe4 ... or this joint (EffInfo +0x68)
    StringId32       m_rotJoint;      // +0xe8 rotation from this joint (EffInfo +0x70)
    float            field_ec;        // +0xec EffInfo +0x50
    U32              m_levelStamp;    // +0xf0 particle manager +0xf0c when spawned
    U32              pad_f4;
    Unk_ParticleRef  m_particle;      // +0xf8
    Unk_EffHandle    m_hParent;       // +0x108 owner passed to the particle manager (EffInfo field_108 process)
    Locator          m_loc;           // +0x120 last computed world locator
    Unk_EffHandle    field_140;       // +0x140 cleared by the constructor only
    BoundFrame       m_frame;         // +0x150 fallback frame (EffInfo m_frame)
    U8               m_flags;         // +0x1b0 bit 0: kill flag passed to the manager (EffInfo +0x5a)
    U8               pad_1b1[3];
    float            m_time;          // +0x1b4 seconds alive
    U8               m_dieWithTarget; // +0x1b8 EffInfo +0x5b
    U8               pad_1b9[7];
    Unk_EffInfo      m_info;          // +0x1c0 copy of the description; +0x90/+0x94 rotation modes, +0xa0 offset, +0xb0 rotation, +0x54 duration
    Unk_SsAction     m_action;        // +0x350 notified 0x2f18b82d after the first spawn
};

class NdParticleTracker::Active : public Unk_ProcessStateObj
{
public:
    virtual ~Active();                                            // 0x7c3970 / 0x7c3980
    virtual void OnEvent(Unk_Event* pEvent);                      // +0x10 0x7c3790
    virtual void Update();                                        // +0x28 0x7c3840
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);
};
