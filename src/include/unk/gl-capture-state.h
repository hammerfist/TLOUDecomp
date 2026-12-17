#pragma once
// Capture overlays from TU752, shared with TU975 by pending8.
// One render pass of the capture: DC map key and enable flag.  8 bytes [V 0x75a2b0].
struct Unk_CapturePass
{
    U32  m_id;        // +0x00 [V]
    bool m_enabled;   // +0x04 [V]
};

// Pointer-sized value cleared with an atomic exchange [V xchg 0x75a1b2].  INFERRED wrapper.
struct Unk_CaptureAtomic
{
    Unk_CaptureAtomic() { __atomic_store_n(&m_value, (U64)0, __ATOMIC_SEQ_CST); }
    U64 m_value;
};

// File-local overlay.  Size at least 0x79 [V].
struct Unk_CutsceneCapture
{
    Unk_CutsceneCapture();
    U64  sub_075a1d0(U32 key) const;
    void InitializePasses(const Unk_DcMap* pPassMap);
    bool sub_075a2d0(U32 id) const;
    void sub_075a300(U32 id, bool enabled);
    U64  sub_075a330() const;
    void* sub_075a370() const;
    void sub_075a3a0(float width, float height);
    U32 BeginPass();             // 0x75a430
    void sub_075a5c0();           // 0x75a5c0
    void sub_075a900();
    bool sub_075a920();
    bool sub_075a950() const;
    bool sub_075ac40();
    void sub_075acd0(const void* pPass);

    const Unk_DcMap*  m_pPassMap;    // +0x00 [N 'pPassMap']
    U64               m_numPasses;   // +0x08 [V] m_pPassMap->m_count (sign-extended)
    Unk_CapturePass*  m_passes;      // +0x10 [V]
    U64               field_18;      // +0x18 [V] frames to capture [I]
    U64               field_20;      // +0x20 [V] frames captured [I]
    U64               field_28;      // +0x28 cleared
    U8                field_30;      // +0x30 cleared
    U8                pad_31[7];
    U64               field_38;      // +0x38 cleared
    U32               field_40;      // +0x40 cleared
    U32               pad_44;
    const U8*         field_48;      // +0x48 [V] current pass record; dword +0x1c == 4 [I]
    void*             field_50;      // +0x50 [V] returned by 0x75a370
    bool              field_58;      // +0x58 [V] capturing [I]
    U8                pad_59[3];
    I32               field_5c;      // +0x5c [V] -1; frames to skip [I]
    Unk_CaptureAtomic field_60;      // +0x60 [V] pending work while non-zero [I]
    U64               field_68;
    float             field_70;      // +0x70 [V] -1; capture width
    float             field_74;      // +0x74 [V] -1; capture height
    U8                field_78;      // +0x78 [V] copied to g_181a770 +0x6ea
};

// Screenshot save job.  Only the bytes the code touches.  [V 0x75b410]
struct Unk_CaptureSaveJob
{
    Unk_CaptureSaveJob();
    bool sub_075b430() const;
    void sub_075b9f0();

    U64           field_00;      // +0x000 [V]
    U8            pad_08[0x400];
    U64           field_408;     // +0x408 [V]
    U8            pad_410[8];
    Unk_JobHandle* m_pJob;       // +0x418 [V] waited for with sub_0c6b090
    U8            field_420;     // +0x420 [V]
    bool          field_421;     // +0x421 [V] returned by 0x75b430 as a bool (mov al)
};

// "SAVING PNG" debug-text state.  [V 0x75bfd0]
struct Unk_CaptureSavePng
{
    Unk_CaptureSavePng();
    bool sub_075c000() const;
    bool sub_075c010() const;

    bool        field_00;   // +0x00 [V]
    bool        field_01;   // +0x01 [V]
    bool        field_02;   // +0x02 [V] returned by 0x75c000
    U8          pad_03[5];
    U64         field_08;   // +0x08 [V]
    const char* m_text;     // +0x10 [V] 'SAVING PNG'
    float       field_18;   // +0x18 [V] 0.30 [I: x]
    float       field_1c;   // +0x1c [V] 0.45 [I: y]
    float       field_20;   // +0x20 [V] 1.0
    float       field_24;   // +0x24 [V] 0
    float       field_28;   // +0x28 [V] 0
    float       field_2c;   // +0x2c [V] 0.33
    float       field_30;   // +0x30 [V] 0
    float       field_34;   // +0x34 [V] 0
};
