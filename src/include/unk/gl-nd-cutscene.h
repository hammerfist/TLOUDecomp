#pragma once
// Private layouts from TU975, shared with TU749 by pending8.
// Spawn info user data (Unk_ProcessSpawnInfo::field_28) ['No NdCutsceneSpawnInfo user data
// pointer!' N].  Offsets [V 0x95683e..0x956893].
struct NdCutsceneSpawnInfo
{
    Process*  m_pController;  // +0x00 [V] parent NdCutsceneController
    U32       m_cutsceneId;   // +0x08 [V] sub_075cfb0
    bool      m_0c;           // +0x0c [V] -> NdCutscene +0xc8
    bool      m_0d;           // +0x0d [V] -> NdCutscene +0x13d
    U8        pad_0e[2];
    U32       m_10;           // +0x10 [V] -> NdCutscene +0xe0
    U32       pad_14;
    EntitySpawner* m_pSpawner;  // +0x18 [V] -> NdCutscene +0xf8 (sub_0796fb0)
    void*     m_20;           // +0x20 [V] -> NdCutscene +0xf0
};

// {handle record, id} with a zeroing constructor [V new[] loop 0x9568f0].  INFERRED type.
struct Unk_CsProcessRef
{
    Unk_ProcessHandleRec* m_pRec;   // +0x00
    U32                   m_id;     // +0x08
    Unk_CsProcessRef() : m_pRec(NULL), m_id(0) {}
};

struct Unk_CsAttachSlot { U8 m_data[0x20]; };   // +0x120 elements [V stride 0x959312]; content UNRESOLVED
struct Unk_CsCamera     { U8 m_data[0x50]; };   // +0x140 [V operator new(0x50)]; written by 0x958470

class NdCutscene : public Process
{
public:
    NdCutscene();
    virtual ~NdCutscene();
    virtual void vf_10(I64 delta, uintptr_t lo, uintptr_t hi);   // +0x010 0x956bb0
    virtual void vf_58();                                       // +0x058 0x9597b0 go to Active
    virtual I32  vf_60(Unk_ProcessSpawnInfo* pInfo);            // +0x060 0x956810
    virtual void vf_70();                                       // +0x070 0x956cf0
    virtual void vf_158();                                      // +0x158 0x956a90
    virtual void vf_180();                                      // +0x180 0x9597f0 go to Idle

    class Active;
    class Idle;

    void  sub_0956d60(float, float);
    bool  sub_0956ac0() const;
    void  sub_0956ad0();
    static void sub_0957120();
    void  SetupAttachSystem();                                  // 0x957140 [N assert function name]
    void  sub_09572f0(Process* pActor, U32 animId, const Unk_CsActorAnimInfo* pInfo, bool flag,
                      float frame);
    void  sub_09575a0();
    bool  sub_09577a0();
    void  sub_0957df0();
    void  sub_0957e20();
    void  sub_0957e50(float t);
    void  sub_0957f90(Process* pActor, float t);
    void  sub_0958040(Process* pActor, const Unk_CsActorEntry* pEntry);
    void  sub_09581d0();
    void* sub_0958d30();
    Unk_CsAttachSlot* sub_09592e0(U32 id);
    U32*  sub_0959330(U32 key);
    U32*  sub_0959380(U32 key);
    void  sub_0959630();
    void  sub_09596a0();
    void  sub_09596b0();
    void  sub_0959730(bool paused);

    bool                  m_c8;            // +0xc8 [V] spawn info +0x0c
    Unk_ProcessHandleRec* m_ctrlRec;       // +0xd0 [V] controller handle
    U32                   m_ctrlId;        // +0xd8 [V]
    U32                   pad_dc;
    U32                   m_e0;            // +0xe0 [V] spawn info +0x10; compared with controller +0x3d0 - 1
    Unk_Cutscene*         m_pCutscene;     // +0xe8 [V]
    void*                 m_f0;            // +0xf0 [V] spawn info +0x20
    EntitySpawner*        m_pSpawner;      // +0xf8 [V] spawn info +0x18
    U32                   m_100;           // +0x100 [V] sound handle passed to sub_0718fb0 [I]
    float                 m_104;           // +0x104 [V] -1 after sub_0957df0
    Unk_CsProcessRef*     m_actors;        // +0x108 [V] m_numActors handles
    bool*                 m_actorDone;     // +0x110 [V] m_numActors flags
    U32*                  m_118;           // +0x118 [V] m_numTracks values
    Unk_CsAttachSlot*     m_120;           // +0x120 [V] m_numAttach slots
    Unk_CutsceneClock*    m_pClock;        // +0x128 [V]
    bool                  m_130;           // +0x130 [V] sound paused [I]
    float                 m_134;           // +0x134 [V] 1.0; playback speed [I]
    U32                   m_138;           // +0x138 [V]
    bool                  m_13c;           // +0x13c [V]
    bool                  m_13d;           // +0x13d [V] spawn info +0x0d; 'CAPTURING' when set
    Unk_CsCamera*         m_140;           // +0x140 [V]
    Unk_Tu1126Array*      m_148;           // +0x148 [V]
    Unk_ParticleRef*      m_particles;     // +0x150 [V] 0x100 entries
    U32                   m_numParticles;  // +0x158 [V] at most 0x100
};
