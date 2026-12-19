// sfx-process.h
//
// Declarations from gamelib/audio/sfx-process.cpp (TU 724) used by other audio TUs
// (subtitle-header.cpp, lipsync.cpp).  NOT an original header.  The sound-effect
// process class name is not in the image ('pSfxProc' is assert text); placeholders.
#ifndef UNK_SFX_PROCESS_H
#define UNK_SFX_PROCESS_H

#include "unk/process.h"   // Process, ProcessSnapshot, Unk_TypeRecordIsA
#include "unk/simd-vec.h"  // Unk_Vec4 (AudioSplineManager::Entry)

// Slots +0x198..+0x1e8, the constructor and the data members were added by o55-caudio-2 for
// vox-process.cpp (TU 11; VoxProcess derives from it, parent "SfxProcess" in its type
// registration [N]).  Vtable vt_14d81b8 (slots from 0x14d81c8, last +0x1e8); data size 0x320
// (VoxProcess members start there).  Slot implementations are the SfxProcess vtable's [V];
// signatures [I] from the VoxProcess overrides.  vf_190 returned void here before; its
// implementation 0x1bc00 returns this+0x158 [V], so it now returns char*.
class Unk_SfxProcess : public Process
{
public:
    // States [N: state records "Active", "Zombie", "Done" of "SfxProcess", initialiser 0x704b90];
    // defined in sfx-process.cpp (o55-glib-5).
    class Active;
    class Zombie;
    class Done;

    // Inline in VoxProcess's factory 0x184d0 [V]: only the handle at +0x138 is written.
    Unk_SfxProcess() : field_138(NULL), field_140(0) {}
    virtual ~Unk_SfxProcess();                                     // 0x701780 [N curated] / D0 0x7017e0
    virtual void vf_10(I64 delta, uintptr_t lo, uintptr_t hi);     // 0x700940
    virtual void vf_58();                                          // 0x7002d0
    virtual I32  vf_60(Unk_ProcessSpawnInfo* pInfo);               // 0x700370 Init
    virtual I32  vf_68(Unk_ProcessSpawnInfo* pInfo);               // 0x7004a0
    virtual void vf_78(struct Unk_Event* pEvent);                  // 0x7009a0 event handler
    virtual U32  vf_80();                                          // 0x701540
    virtual void vf_130(char* buf, int size);                      // 0x701550
    virtual void vf_158();                                         // 0x7008f0
    virtual class ProcessSnapshot* vf_170();                       // 0x7000b0
    virtual void RefreshSnapshot(class ProcessSnapshot* pSnapshot);   // 0x700140 [N assert 'RefreshSnapshot']

    virtual void        vf_180();          // +0x180 0x700360
    virtual void        vf_188();          // +0x188 0x700310
    virtual char*       vf_190();          // +0x190 0x1bc00 returns field_158 (emitted in TU 11); called by
                                           //        subtitle-header.cpp after reading the stream key
    virtual const char* vf_198();          // +0x198 0x701690
    virtual void        vf_1a0(float f);   // +0x1a0 0x7016b0
    virtual bool        vf_1a8();          // +0x1a8 0x701720 (returns bool [V]: 0 or sub_0a7fb20; o55-glib-5)
    virtual float       vf_1b0();          // +0x1b0 0x701910 (VoxProcessSnapshot +0x138) [V 0x19621]
    virtual void        vf_1b8();          // +0x1b8 0x701970 UNRESOLVED signature
    virtual void        vf_1c0();          // +0x1c0 0x702520 UNRESOLVED signature
    virtual void        vf_1c8();          // +0x1c8 0x7028f0 UNRESOLVED signature
    virtual bool        vf_1d0();          // +0x1d0 0x701850
    virtual Process*    vf_1d8(Process** pOut);                     // +0x1d8 0x701870
    virtual void        vf_1e0(Process* pObj, Process* p, bool b);  // +0x1e0 0x701900
    virtual void        vf_1e8();          // +0x1e8 0x702d90

    // +0x000 .. +0x0cf Process
    // Pads split into members by o55-glib-5 (sfx-process.cpp, TU 724); offsets unchanged.
    // +0x158 .. +0x297 is an Unk_SoundParams block (cleared by vf_60 0x700370, filled by
    // sub_07060e0 from the spawn info's block at +0x90): name, +0x1d8 id, +0x1dc flags (bit 0/1:
    // +0x1e0/+0x1e8 do not point into this object), +0x1e0 -> +0x1f0, +0x1e8 -> +0x214 [V].
    Unk_Vec4              field_d0;        // +0xd0 [V 0x19ca7] position (FLT_MAX xyz: none)
    Unk_Vec4              field_e0;        // +0xe0 [V 0x700433] zeroed by vf_60
    Unk_Vec4              field_f0;        // +0xf0 [V 0x7007b4] zeroed by vf_60 / vf_68
    Unk_Vec4              field_100;       // +0x100 [V] locator position (vf_68)
    Unk_Vec4              field_110;       // +0x110 [V] locator rotation, identity by vf_60
    float                 field_120[3];    // +0x120 [V] FLT_MAX by vf_60; [2] from a DC entry (vf_68)
    U32                   field_12c;       // +0x12c [V] flags: 2 sound stopped, 4, 0x20, 0x40, 0x2000
    U32                   field_130;       // +0x130 [V 0x19bc6] spawn flags (info +0x200); bit 3 tested by the name search
    U32                   pad_134;
    Unk_ProcessHandleRec* field_138;       // +0x138 [V] handle (record, id) zeroed by the constructor
    U32                   field_140;       // +0x140 [V]
    U32                   pad_144;
    U32                   field_148;       // +0x148 [V] info +0x218
    U32                   field_14c;       // +0x14c [V] info +0x21c
    U32                   field_150;       // +0x150 [V] stream key looked up in g_1622210 (sub_0701930)
    U32                   pad_154;
    char                  field_158[0x80]; // +0x158 [V 0x19bf6] name (strcasecmp); INFERRED length
    U32                   field_1d8;       // +0x1d8 [V 0x7018e4] sound id (Unk_SoundParams::m_80)
    U32                   field_1dc;       // +0x1dc [V 0x700940] Unk_SoundParams::m_84
    U32*                  field_1e0;       // +0x1e0 [V 0x19cc4] flags dword at +0, byte +0x1b (0x19be2)
    void*                 field_1e8;       // +0x1e8 [V 0x700409] Unk_SoundParams::m_90
    U8                    pad_1f0[0xa8];
    U32                   field_298;       // +0x298 [V 0x19cd4] flags (bit 0 tested with field_1e0[0])
    U8                    pad_29c[0x20];
    float                 field_2bc;       // +0x2bc [V 0x7005b3] 1.0 (vf_68)
    float                 field_2c0;       // +0x2c0 [V] 1.0
    U32                   field_2c4[0x14]; // +0x2c4 [V] zeroed by vf_68; [1] (+0x2c8) end time set by vf_1a0
    U32                   pad_314;
    struct Unk_Region*    field_318;       // +0x318 [V 0x7005d9] region (spawn info +0x78)
};

// gamelib/audio/conversation.cpp (TU 723).  16 bytes; zeroed when constructed.  Same class as
// the file-local copies in nd-vox-controller-base.cpp and npc-speech-controller.cpp (declared
// here by o55-caudio-2 for vox-process.cpp).
// Members completed by o55-caudio-3 (conversation.cpp reconstructed): method names [N] are the
// __FUNCTION__ / message strings of their asserts ('ConversationHandle::SetValidSpeakerBits()',
// 'm_pRecord->...'); sub_ methods have no name evidence.  The record (ConversationRecord [N:
// 'ConversationRecord::kMaxSpeakers']) is file-local to conversation.cpp: 64 records of 0x60
// bytes at g_16207e0, guarded by a spin lock.
class ConversationRecord;
class NdGameObject;
struct Unk_Conversation;
// Dialog entry passed to sub_06fcd00 and kept at record +0x10 (relocated by the script
// observer).  Only the two bytes copied into the record are known [V 0x6fcdd3]; type UNRESOLVED.
struct Unk_ConversationDialog
{
    U8 pad_00[0x14];
    U8 field_14;   // +0x14 [V] -> record +0x5c
    U8 field_15;   // +0x15 [V] -> record +0x5b
};
class ConversationHandle
{
public:
    ConversationHandle() : m_pRecord(NULL), m_id(0) {}
    explicit ConversationHandle(ConversationRecord& record);         // 0x6fc880 [I] (no lock, no assert)
    ConversationHandle(const ConversationHandle& other);             // 0x6fc900 [I] (copy)
    ~ConversationHandle();                                           // 0x6fcbc0 [N]
    ConversationHandle& operator=(const ConversationHandle& other);  // 0x6fc9b0 [N]

    ConversationHandle& CopyNoLock(ConversationRecord& record);      // 0x6fc890 [N]
    void DestroyNoLock();                                            // 0x6fcb20 [N]
    void sub_06fcd00(U32 a, U32 b, Unk_ConversationDialog* pDialog, const Unk_Conversation* pParams,
                     const U8* pOverrides, NdGameObject* pObj, void* p18, bool flag);   // 0x6fcd00 set the vox params
    void SetValidSpeakerBits(U32 bits);                              // 0x6fced0 [N]
    I32  sub_06fd020(StringId32 speakerId) const;                    // 0x6fd020 speaker index or -1 (no lock)
    I32  sub_06fd070(StringId32 speakerId) const;                    // 0x6fd070 same, locked
    void AddSpeaker(NdGameObject* pObj, bool pokeThrough);           // 0x6fd140 [N]
    bool sub_06fd440(const NdGameObject* pObj);                      // 0x6fd440 remove a speaker
    U32  GetNumSpeakers() const;                                     // 0x6fd530 [N]
    U32  GetNumValidSpeakers() const;                                // 0x6fd630 [N]
    U32  GetValidSpeakerBits() const;                                // 0x6fd740 [N]
    NdGameObject* GetSpeaker(I32 i) const;                           // 0x6fd850 [N]
    StringId32    GetSpeakerId(I32 i) const;                         // 0x6fd9b0 [N]
    NdGameObject* sub_06fdad0() const;                               // 0x6fdad0 object of record +0x54
    bool sub_06fdbb0(StringId32 speakerId) const;                    // 0x6fdbb0 has speaker
    bool sub_06fdc80(const NdGameObject* pObj) const;                // 0x6fdc80 has speaker
    int8_t   GetExclusiveTo() const;                                     // 0x6fde20 [N]
    int8_t   sub_06fdf30() const;                                        // 0x6fdf30 record +0x5c, else -1
    static void Create(ConversationHandle& hConversation, U32 key);  // 0x6fe130 [N] ('hConversation' in its assert)

    ConversationRecord* m_pRecord;   // +0x00 [V] [N 'm_pRecord']
    U32                 m_id;        // +0x08 [V] must equal record +0x04 to be valid
};
// Vox parameter block of a conversation record (record +0x20, 0x20 bytes), returned by
// sub_06fdd60; g_16207b0 is the empty block (zeroed by the static initialiser except +0x14).
// The first four dwords are copied one by one and the rest as one 16-byte block [V 0x6fc849,
// 0x6fce72]: members of a type with a user copy assignment.  INFERRED wrapper (role UNRESOLVED).
struct Unk_ConversationWord
{
    U32 m_value;
    Unk_ConversationWord& operator=(const Unk_ConversationWord& o) { m_value = o.m_value; return *this; }
};
struct Unk_Conversation
{
    Unk_ConversationWord field_00;   // +0x00 [V] (copied only)
    Unk_ConversationWord field_04;   // +0x04
    Unk_ConversationWord field_08;   // +0x08
    Unk_ConversationWord field_0c;   // +0x0c
    float field_10;   // +0x10 [V 0x1bc5a] seconds before VoxProcess::Done ends the process [I]
    U32   pad_14;
    U64   field_18;   // +0x18 [V] (copied only)
};
Unk_Conversation* sub_06fdd60(const ConversationHandle* pHandle);
extern ConversationHandle g_16207d0;   // [V] empty handle used to reset handles (TU 723)
extern Unk_Conversation   g_16207b0;   // [V] empty vox parameter block (TU 723)
// Free functions of conversation.cpp (TU 723) [V]; roles [I].
void sub_06fdfe0();                                                         // init: clear records, register the observer
I32  sub_06fe3b0(U8 faction, const ConversationHandle* pSelf, U32* pOutKey);   // highest record +0x5c among friendly conversations
I32  sub_06fe590(const ConversationHandle* pSelf, U32* pOutKey);            // sub_06fe3b0(0xff, ...)
void KillAllFactionConversationsExcept(const ConversationHandle* pExcept, int8_t priority, U8 faction);   // 0x6fe5b0 [N]
bool sub_06ff670(U32 key, U8 faction);
void sub_06ff7a0(U32 key);
void sub_06ff9e0(const ConversationHandle* pExcept, int8_t priority);            // KillAll...(pExcept, priority, 0xff)
void sub_06ff9f0();                                                         // debug dump

// Snapshot class of the sound process.  [N: type registration "SfxProcessSnapshot", parent
// "ProcessSnapshot"]  Factory 0x6fffa0 (0xe8 bytes), vtable vt_14d8410 (slot +0x00 0x7000d0).
class Unk_SfxProcessSnapshot : public ProcessSnapshot
{
public:
    Unk_SfxProcessSnapshot(Process* pOwner, StringId32 typeId) : ProcessSnapshot(pOwner, typeId) {}
    virtual U32 vf_00(Process* pOwner);   // 0x7000d0
    // Stream key at +0x54 (the base's pad_54: tail-padding reuse) [V 0x7001d8].
    // pad_58 split by o55-glib-5 (RefreshSnapshot 0x700140, vf_00 0x7000d0) [V]; roles [I].
    float field_58;                       // +0x58 stream time (sub_07229d0)
    float field_5c;                       // +0x5c sub_0722aa0
    I32   field_60;                       // +0x60 sub_0722db0 (0: not ready)
    char  field_64[0x80];                 // +0x64 owner name (strncpy 0x7f, [0x7f] cleared)
    U32   pad_e4;
};

// Spawn info of the sound process (sfx-process.cpp): the constructor 0x704760 runs the
// vt_14ed1f0 base (0xa77a40 + 0xa6ec60) and installs vt_14d83b8 (no overrides); 0x220 bytes.
// Arguments [V 0x704760]: +0x208 a, +0x210 b, +0x200 c, +0x218 d, +0x21c e.  Roles [I].
struct Unk_SfxSpawnInfo : public Unk_SpawnInfo_14ed1f0
{
    Unk_SfxSpawnInfo(U64 a, U32 b, StringId32 type, Process* pParent, U32 c, U32 d, U32 e);   // 0x704760
    // o55-glib-5: inline base-only form used by the in-place builders of sfx-process.cpp
    // (0x702e10 .. 0x7049c0), which then fill the members [V].
    Unk_SfxSpawnInfo(StringId32 type, Process* pParent) : Unk_SpawnInfo_14ed1f0(type, pParent) {}
    // pad_90 split by o55-glib-5 [V 0x702e10, 0x704760]; roles [I].
    U8       m_params[0x140];   // +0x90 Unk_SoundParams (declared further down) (sub_0706c10 / sub_07062d0 / sub_07060e0)
    U32      field_1d0;         // +0x1d0 flags OR-ed into the process +0x298; 0x80000000: sound not found
    U32      pad_1d4[3];
    Unk_Vec4 field_1e0;         // +0x1e0 position (FLT_MAX xyz: none)
    Unk_Vec4 field_1f0;         // +0x1f0 rotation (identity by default)
    U32 field_200;   // +0x200 [V]
    U32 pad_204;
    U64 field_208;   // +0x208 [V]
    U32 field_210;   // +0x210 [V]
    U32 pad_214;
    U32 field_218;   // +0x218 [V]
    U32 field_21c;   // +0x21c [V]
};
void sub_0703050(Unk_SfxSpawnInfo* pInfo);   // 0x703050 derive the spawn flags (+0x48 bit 0/1)


extern uint8_t  g_1622050[];                        // type record of the sound-effect process
void*           sub_0700020();                      // 0x700020 type record of its snapshot (&g_16220f0)
Unk_SfxProcess* sub_06fff20(Process* pProcess);     // 0x6fff20 checked downcast
float           sub_0701930(Unk_SfxProcess* p);     // 0x701930 stream time (+0x150 looked up in g_1622210) [I]
U32             sub_0701950(Unk_SfxProcess* p);     // 0x701950 stream key  (+0x150 looked up in g_1622210)

// Snapshot of a sound-effect process (Process +0x80) when it is valid and of the sound
// snapshot type, else NULL.  Inlined in the image (subtitle-header.cpp, lipsync.cpp):
// +0x80 is read again after sub_0a73a90 and the type bit is tested with a shifted mask.
// The derived snapshot keeps the stream key at +0x54 and the time at +0x58.  INFERRED helper.
static inline const ProcessSnapshot* Unk_GetSfxSnapshot(const Process* pProc)
{
    if (pProc->field_80 && sub_0a73a90((const ProcessSnapshot*)pProc->field_80)) {
        const U64 index = *(const U32*)((const U8*)sub_0700020() + 0x14);
        const ProcessSnapshot* p = (const ProcessSnapshot*)pProc->field_80;
        if (p && (((const U64*)((const U8*)p->m_pTypeRecord + 0x20))[index >> 6] &
                  (1ull << (index & 63))))
            return p;
    }
    return NULL;
}
static inline U32 Unk_SfxSnapshotKey(const ProcessSnapshot* p)
{
    return *(const U32*)((const U8*)p + 0x54);
}
static inline float Unk_SfxSnapshotTime(const ProcessSnapshot* p)
{
    return *(const float*)((const U8*)p + 0x58);
}

// audiospline.cpp (TU 727, o55-caudio-2; first declared by o55-gspl-1 for catmull-rom-manager.cpp).
// Class name [N]: __FUNCTION__ 'AudioSplineManager' of the constructor's assert 'Error; attempt
// to construct multiple AudioSplineManager singletons!'.  Singleton g_162a420 (0x1818 bytes [I]:
// last member touched +0x1810; the singleton flag g_162bc40 follows at +0x1820).  It keeps up to
// 64 audio splines; while the listener is near one, a sound process (sfx-process.cpp) plays at
// the closest point.  Roles [I]; offsets [V].
struct Unk_CatmullRom;
class AudioSplineManager
{
public:
    enum { kMaxEntries = 64 };   // [V] one 64-bit word of used bits

    struct Entry                 // 0x60 bytes [V stride, 0x72bfa0 clear]
    {
        Unk_Vec4              m_sphere;      // +0x00 [V] bounding sphere (centre xyz, radius w)
        Unk_Vec4              m_radius;      // +0x10 [V] radius splatted
        Unk_Vec4              m_rangeSq;     // +0x20 [V] (clamped sound range + radius + 2)^2, splatted
        Unk_CatmullRom*       m_pSpline;     // +0x30 [V]
        StringId32            m_soundId;     // +0x38 [V] spline tag 0x89e96364
        U32                   pad_3c;
        Unk_ProcessHandleRec* m_hProcess;    // +0x40 [V] playing sound process (handle record + id)
        U32                   m_processId;   // +0x48 [V]
        U32                   pad_4c;
        StringId32            m_taskNodeId;  // +0x50 [V] spline tag 0xe1a8c886, task graph node (0 = none)
        U32                   pad_54[3];

        // The constructor (0x72b950) zeroes only the handle of each entry.  INFERRED: a
        // process-handle member type with a constructor, written out here.
        Entry() : m_hProcess(NULL), m_processId(0) {}
    };

    U64   m_usedBits[1];             // +0x0000 [V] bit i: m_entries[i] in use
    U64   pad_08;
    Entry m_entries[kMaxEntries];    // +0x0010 [V]
    bool  m_initialized;             // +0x1810 [V]

    AudioSplineManager();                                                  // 0x72b950 [N]
    ~AudioSplineManager();                                                 // 0x72bf10
    U32  sub_072bf30();                                                    // 0x72bf30 init: 0, or 0xcf10000 when already done
    U32  sub_072bf80();                                                    // 0x72bf80 shut down: 0, or 0xcf10000 when not initialised
    void sub_072bfa0(Unk_CatmullRom* pSpline, const Unk_Vec4* pSphere);    // 0x72bfa0 add (or re-add) an audio spline
    I32  sub_072c340(const Unk_CatmullRom* pSpline) const;                 // 0x72c340 entry index or -1
    void sub_072c3d0(Unk_CatmullRom* pSpline);                             // 0x72c3d0 remove, killing its process
    void sub_072c560(const Unk_Vec4* pPosA, const Unk_Vec4* pPosB);        // 0x72c560 per-frame update
    bool sub_072d050(const Entry* pEntry) const;                           // 0x72d050 task-node condition
    void sub_072d100();                                                    // 0x72d100 recompute m_rangeSq
    void sub_072d250();                                                    // 0x72d250 kill all, clear
};
extern AudioSplineManager g_162a420;
extern bool               g_162bc40;   // [V] set by the constructor, cleared by the destructor

// sfx-process.cpp (TU 724), declared by o55-greg-1 for region.cpp (0x805390): build the spawn
// info of a sound process for a region in place (caller storage, at most 0x228 bytes) [V];
// roles [I].  0x704540 never reads rsi.
struct Unk_Region;
void sub_0704380(void* pInfo, uint32_t id, Unk_Region* pRegion, uint32_t flags);
void sub_0704540(void* pInfo, uint32_t id, int32_t voxLine, Unk_Region* pRegion, uint32_t flags);

// sfx-process.cpp (TU 724), declared by o55-caudio-2 for audiospline.cpp (0x72cf9a): build the
// spawn info of a sound process at a position in place (caller storage, 0x220 bytes [I]); the
// position is passed by value (hidden reference to a caller copy) [V]; roles [I].
void sub_0703250(void* pInfo, StringId32 soundId, Unk_Vec4 pos, uint32_t flags);

// arm.cpp (TU 725), declared by o55-gmov-1 for movie-player-shared.cpp (StartSound 0x83c6a0,
// 0x83c910).  The ARM object g_1622210 (type UNRESOLVED) is passed in rdi.  Roles [I].
struct Unk_1622210;
extern Unk_1622210 g_1622210;
// Sound parameter block filled by sub_0706c10 (its assert names it 'CreateSoundParams').
// Size: at most 0x140 bytes (StartSound's frame) [I]; only the members StartSound writes.
struct Unk_SoundParams
{
    char     m_name[0x80];   // +0x00 [V 0x83c7c1] sound / stream name
    uint32_t m_80;           // +0x80 [V 0x83c764] 0
    // pad_84 / pad_b4 split by o55-glib-5 (sfx-process.cpp clears and fills this block) [V
    // 0x700370, 0x702fc0, 0x704540, 0x700940]; offsets unchanged, roles [I].
    uint32_t  m_84;          // +0x84 [V] bit 0: m_88, bit 1: m_90 point outside the block (not relocated)
    uint32_t* m_88;          // +0x88 [V] flags block, &m_98 after a clear (bits 0x400, 0x4000000, 0x2000000, 1)
    void*     m_90;          // +0x90 [V] &m_bc after a clear
    uint32_t  m_98;          // +0x98 [V] flags (0x1000400 or-ed for vox lines)
    uint8_t   pad_9c[0x17];
    uint8_t  m_b3;           // +0xb3 [V 0x83c83d] 5 for named sfx streams
    uint8_t   m_b4;          // +0xb4 [V 0x70465a] 100 for vox lines
    uint8_t   pad_b5[7];
    uint8_t   m_bc[0x84];    // +0xbc [V] second block (m_90)
};
// Play arguments passed by pointer to sub_0719040 (0x718fb0 builds the same shape) [V]; size [I].
struct Unk_SoundPlayArgs
{
    uint16_t m_00;           // +0x00
    uint8_t  m_02;           // +0x02
    uint8_t  m_03;           // +0x03
    uint32_t m_04;           // +0x04
    uint32_t m_08;           // +0x08 (0x718fb0)
    uint32_t pad_0c;
    uint32_t m_10;           // +0x10 (0x718fb0)
    uint32_t pad_14;
};
bool     sub_0706c10(Unk_SoundParams* pParams, uint32_t infoId);   // 0x706c10 fill from the sfx-info DC entry
uint32_t sub_0719040(Unk_1622210* self, Unk_SoundParams* pParams, uint32_t a2, const Unk_SoundPlayArgs* pArgs,
                     bool flag, Unk_ProcessHandle h1, Unk_ProcessHandle h2);   // 0x719040 start, returns sound handle
uint32_t sub_0718fb0(Unk_1622210* self, uint32_t hSound, uint32_t a2, int32_t a3, int32_t a4);   // 0x718fb0 command, returns handle (0x701d76)
void     sub_0723b60(Unk_1622210* self, uint32_t sid);   // 0x723b60 (movie-player.cpp mixer cues) [I]

// arm.cpp (TU 725) and TU 733 (gamelib/audio, path-less), called by task-subnode.cpp (o55-gtask-1).
// sub_070bad0: when flag bit 0 of +0x40 is set and mode is 2..5 or 8 (mask 0x13c), set bit 0x4000
// and tail-call 0x70b910 (which receives the float) [V]; roles [I].
void     sub_070bad0(Unk_1622210* self, uint32_t mode, float seconds);   // 0x70bad0
void     sub_0736d50();   // 0x736d50 kills the two process handles at 0x162cde0 / 0x162cdf0 and clears them [V]
float    sub_070d4d0(Unk_1622210* self, int32_t category);   // 0x70d4d0 arm.cpp: volume of a category (0..30) or 0 [V]; used by TU 1038 (o55-ndnet-5)
void     sub_070d4f0(Unk_1622210* self, int32_t category, float volume);   // 0x70d4f0 arm.cpp: set a category volume, clamped (tu_0730.cpp, o55-weap-1) [V abi]

// 0x7232f0 arm.cpp (TU 725): two out values from a source and a listener position; role UNRESOLVED.
// The first position is passed by value (copied by the caller), the second by reference. [V 0x1d1857]
// Declared for ai/component/noise.cpp (o55-gaic-1).
float    sub_07232f0(Unk_1622210* self, float* pA, float* pB, Unk_Vec4 posA, const Unk_Vec4& posB);

// ---------------------------------------------------------------------------
// audio-prefetch.cpp (TU 721, o55-caudio-4): the state-script audio prefetch list
// (ss-manager.cpp's g_163f640, read from "ss-audio-precache.txt").  Lines "<region>:<id>,<id>,..."
// map a region name id to a run of sound ids in one shared array; an id written "@<name>"
// sets its bit in the bit array.  NOTE: ss-manager.cpp (recon-ss) still carries a file-local
// copy of these two types (with Unk_HashTable<U32, U64>, whose node size is wrong); proposal:
// include this header there instead.
// ---------------------------------------------------------------------------
#include "unk/hashtable.h"   // Unk_HashTable

// Hash-table value (16 bytes, copied with one vmovups by Insert 0x6fc360) [V].
struct Unk_SsAudioRegion
{
    const U32* m_pIds;    // +0x00 [V 0x6fbe79] first id of this region in Unk_SsAudioPrefetch::m_pIds
    U32        m_count;   // +0x08 [V 0x6fbfd6] number of ids
    U32        pad_0c;
};

// Size 0x78 (last member touched +0x70; the global is 0x80 apart from the next one) [V].
struct Unk_SsAudioPrefetch
{
    Unk_HashTable<U32, Unk_SsAudioRegion> m_table;   // +0x00 region id -> region [V]
    U32* m_pIds;           // +0x48 [V] id array, 'capacity' entries [N message 'capacity']
    U32  m_numIds;         // +0x50 [V] ids used
    U32  pad_54;
    U64* m_pBits;          // +0x58 [V] one bit per id slot ("@" prefix) [I bit array: 'baAligned']
    U32  m_numBitWords;    // +0x60 [V]
    U32  pad_64;
    U64  m_numBits;        // +0x68 [V] = capacity
    U64  m_numBitsAligned; // +0x70 [V] = m_numBitWords * 64 (computed in 32 bits)
};

void               sub_06fb9e0(Unk_SsAudioPrefetch* p);                         // 0x6fb9e0 reset the id array
bool               sub_06fb9f0(Unk_SsAudioPrefetch* p, const char* file, int maxEntries,
                               char* errOut);                                   // 0x6fb9f0 'Load' [N assert]
Unk_SsAudioRegion* sub_06fc2a0(Unk_SsAudioPrefetch* p, U32 id);                 // 0x6fc2a0 region of an id or NULL
bool               sub_06fc320(Unk_SsAudioPrefetch* p, const U32* pId);         // 0x6fc320 bit of an id slot

// arm.cpp (TU 725), declared by o55-caudio-4 for music.cpp (TU 726).  Arguments from the call
// sites in music.cpp [V]; roles [I].
bool     sub_0718ff0(Unk_1622210* self, uint32_t hSound);   // 0x718ff0 sound still valid / playing
uint32_t sub_070d3d0(Unk_1622210* self);   // 0x70d3d0 a clock (ticks of 1/300 s) [I]
uint32_t sub_070d3f0(Unk_1622210* self);   // 0x70d3f0 the other clock (NdMusicManager +0x4a0 picks it) [I]
uint32_t sub_0721dd0(Unk_1622210* self, uint32_t hSound, uint8_t mode, float a, float b);   // 0x721dd0 fade/stop [I]; returns sub_0719d20's eax, stored as the new sound handle by nd-cutscene-controller.cpp 0x7564ad (was void; o55-glib-6)
uint32_t sub_0721e10(Unk_1622210* self, uint32_t hSound, uint32_t a2, const float* pValues);   // 0x721e10 (3 floats)
uint32_t sub_0721c00(Unk_1622210* self, uint32_t hSound, const Unk_SoundParams* pParams);   // 0x721c00 update params
int      sub_0707190(Unk_1622210* self, char* pOut, uint32_t size, const char* name, uint32_t a4,
                     void* a5, uint64_t a6) __asm__("_Z11sub_0707190P11Unk_1622210PciPKcjS3_Pi");   // 0x707190 stream file path of a sound name [I]

// ---------------------------------------------------------------------------
// music.cpp (TU 726, o55-caudio-4): NdMusicManager and its track / record types, moved here from
// music.cpp by o55-caudio-5 for the derived class of TU 12 (src/unsorted/tu_0012.cpp).  The
// script observer types stay file-local in music.cpp.  Field roles INFERRED unless noted.
// ---------------------------------------------------------------------------
struct Unk_ScriptObserverArg;   // music.cpp / conversation.cpp (file-local)
class Unk_MusicObserver;        // music.cpp (file-local)

// Mix of a playlist entry (12 bytes, copied as 8 + 4 bytes) [V].
struct Unk_MusicMix
{
    I16 m_volumeDb;   // +0x00 [V 0x727870] half: dB, -120 or less is silence
    U8  m_02;         // +0x02 [V 0x7278e5] -> sound params +0xb2
    int8_t  m_03;         // +0x03 [V 0x72a9ca] category mode 0..3 (selects the level targets)
    U8  pad_04[6];
    U8  m_0a;         // +0x0a [V 0x727379] 4 by default
    U8  pad_0b;
};

// Entry of a playlist record (0x18 bytes) [V 0x727730].
struct Unk_MusicEntry
{
    const char*  m_name;   // +0x00 stream name, compared without case
    Unk_MusicMix m_mix;    // +0x08
    U32          pad_14;
};

// {id, value} list (DC) [V 0x727b82, 0x72b63b].
struct Unk_MusicValue
{
    U32   m_id;
    float m_value;
};
struct Unk_MusicValueList
{
    I32                   m_count;      // +0x00
    U32                   pad_04;
    const Unk_MusicValue* m_pValues;    // +0x08
};

// First 0x34 bytes of a playlist record, copied into each track [V].
struct Unk_MusicHeader
{
    U8  m_00;
    U8  m_01;          // +0x01 1 by default
    U8  m_02;          // +0x02 [V 0x727862] -> sound params +0xb1; 2 by default
    U8  m_flags;       // +0x03 [V] bit 1: not over a stinger-blocking track, bit 3: vf_18 keeps
                       //       playing, bit 4: track 0 not faded out by sub_07296d0
    U8  m_04;          // +0x04 [V 0x72a7e7] fixed state when nonzero (sub_072af60)
    U8  m_05;
    U8  pad_06[2];
    U32 m_08;          // +0x08 [V 0x727965] -> sound params +0xa4
    I16 m_0c;          // +0x0c [V 0x727914] half -> sound params +0xc4
    I16 m_0e;          // +0x0e half 1.0 by default
    I16 m_10;          // +0x10 half -1.0 by default
    I16 pad_12[2];
    I16 m_16;
    I16 m_18;          // +0x18 [V 0x72a2ac] half 3.0 by default
    I16 m_1a;          // +0x1a half 1.0 by default
    I16 m_1c;          // +0x1c half 2.0 by default
    I16 pad_1e;
    I16 m_levelLo;     // +0x20 [V 0x72a7f5] half: level of state 2
    I16 m_levelHi;     // +0x22 [V] half: level of state 3
    I16 m_levelMax;    // +0x24 [V 0x72a718] half
    I16 m_rateUp;      // +0x26 [V 0x72aacb] half: seconds per unit when rising
    I16 m_rateDown;    // +0x28 [V 0x72aac2] half: seconds per unit when falling
    I16 m_holdLo;      // +0x2a [V 0x72a8b6] half: seconds state 2 is held
    I16 m_holdHi;      // +0x2c [V 0x72a937] half: seconds state 3 is held
    I16 m_2e;
    U8  pad_30[4];
};

// Playlist record (DC, 0x60 bytes: the manager keeps a default one at +0x60) [V].
struct Unk_MusicRecord
{
    Unk_MusicHeader           m_hdr;        // +0x00
    U8                        pad_34[4];
    const Unk_MusicValueList* m_pValues;    // +0x38 [V 0x72b62e] values of table B
    U32                       m_40[4];      // +0x40 [V] (0x72a270)
    I32                       m_count;      // +0x50 [V] entries
    U32                       pad_54;
    const Unk_MusicEntry*     m_pEntries;   // +0x58 [V]
};

struct Unk_MusicLevels
{
    float m_v[3];
};

// A music track (0xf0 bytes) [V].
class Unk_MusicTrack
{
public:
    Unk_MusicTrack() { Reset(); }
    void Reset();                 // 0x726a60
    bool sub_0726b50();           // 0x726b50 prefetch the stream

    U32             m_hSound;          // +0x00 ARM sound handle
    U32             m_playlistId;      // +0x04
    U32             m_time;            // +0x08 last level update
    Unk_MusicHeader m_hdr;             // +0x0c
    Unk_MusicMix    m_mix;             // +0x40
    char            m_name[0x80];      // +0x4c entry (stream) name
    Unk_MusicLevels m_levels;          // +0xcc current category levels
    U32             m_d8;              // +0xd8
    float           m_dc;              // +0xdc -1
    I32             m_prefetchIndex;   // +0xe0 -1: none
    bool            m_e4;              // +0xe4 [V 0x72adfd] stinger
    bool            m_e5;              // +0xe5
    bool            m_e6;              // +0xe6
    bool            m_e7;              // +0xe7 true by default
    bool            m_e8;              // +0xe8
    U32             m_ec;              // +0xec [V 0x72a28c] 4 / 5 tested
};

// id -> value table; zeroed by the constructor like Unk_SsScriptTable (ss-manager.cpp).
struct Unk_MusicValueTable : public Unk_HashTable<U32, float>
{
    Unk_MusicValueTable()
    {
        m_numBuckets = 0;
        m_initialized = false;
        m_buckets = NULL;
        m_pDeadList = NULL;
    }
};

// vtable vt_14d8708 (13 slots; +0x58 and +0x60 are __cxa_pure_virtual).
class NdMusicManager
{
public:
    NdMusicManager();                                           // 0x726c60 [N]
    virtual ~NdMusicManager();                                  // +0x00 0x726f20, +0x08 0x726f40
    virtual void  vf_10(U32 id);                                // +0x10 0x72af70
    virtual void  vf_18(U32 mode);                              // +0x18 0x72b090
    virtual void  vf_20();                                      // +0x20 0x72b3b0
    virtual void  vf_28(I32 delta);                             // +0x28 0x727ce0 shift the times
    virtual void  vf_30(bool useOtherClock);                    // +0x30 0x727db0
    virtual void  vf_38(Unk_ScriptObserverArg arg);             // +0x38 0x72b460
    virtual void  vf_40(Unk_ScriptObserverArg arg, I64 delta, uintptr_t lo, uintptr_t hi);   // +0x40 0x72b470
    virtual void  vf_48(Unk_ScriptObserverArg arg);             // +0x48 0x72b4b0
    virtual void  vf_50();                                      // +0x50 0x72ad00
    virtual U32   vf_58(bool* pOut4c, bool* pOut4d) = 0;        // +0x58 playlist to play, 0: none
    virtual float vf_60() = 0;                                  // +0x60 level

    U32  sub_07267b0();                                         // shut down, returns 0
    U32  Initialize(U32 numValues);                             // 0x726f70 [N]
    U32  sub_07274c0();                                         // current time
    void sub_0727620();                                         // reload the records
    U32  sub_0727c60();
    bool sub_0727c80();
    void sub_0727c90(I32 value);
    void sub_0727ed0();
    U32  sub_0729640();
    void sub_07296d0(U32 index, float fadeSeconds, bool reset);
    const Unk_MusicRecord* sub_07299a0(U32 id, bool useDefault);
    void sub_07299e0(U32 id, U32 mode, bool a, bool b);
    void sub_072a270();
    void sub_072a700();
    void sub_072aa60(U32 index);
    void sub_072ad10();
    void sub_072adc0(U32 id);
    void sub_072ae40(U32 id);
    void sub_072af60(bool b);
    float sub_072afa0(U32 id);
    bool sub_072b3f0();
    U32  sub_072b440();
    const Unk_MusicHeader* sub_072b450();
    void sub_072b4f0();

    // vptr                                    // +0x000
    bool                m_initialized;         // +0x008 [V] 0xcf10000 returned when wrong
    int8_t                  m_state;               // +0x009 [V] 1..3
    U8                  pad_0a[2];
    U32                 m_time0c;              // +0x00c
    U32                 m_time10;              // +0x010 [V 0x729982] end of a fade-out
    U32                 m_time14;              // +0x014
    U32                 m_time18;              // +0x018 [V] now (per-frame update)
    U32                 m_time1c;              // +0x01c [V] state 2 entered
    U32                 m_time20;              // +0x020 [V] state 3 entered
    bool                m_24;                  // +0x024 [V] state held
    U8                  pad_25[3];
    float               m_28;                  // +0x028 [V] base level (vf_60, capped)
    float               m_2c;                  // +0x02c
    float               m_30;                  // +0x030 [V] level
    float               m_34;                  // +0x034 [V] added level (vf_10)
    Unk_MusicLevels     m_levels;              // +0x038 [V] category level targets
    bool                m_44;                  // +0x044 [V] refresh m_28
    U8                  pad_45[3];
    U32                 m_hFading;             // +0x048 [V] sound handle fading out
    bool                m_4c;                  // +0x04c [V] vf_58 out
    bool                m_4d;                  // +0x04d [V] vf_58 out
    U8                  pad_4e[2];
    I32                 m_mixMode;             // +0x050 [V] track 0 m_mix.m_03 of the last levels
    U32                 m_54;                  // +0x054
    float               m_58;                  // +0x058
    U32                 m_5c;                  // +0x05c
    Unk_MusicRecord     m_defRecord;           // +0x060 [V] default record
    const Unk_MusicRecord* m_pDef;             // +0x0c0 [V]
    bool                m_c8;                  // +0x0c8
    U8                  pad_c9[7];
    Unk_SoundParams     m_params;              // +0x0d0 [V] 'sfx-music' (0xe3a5a434) parameters
    Unk_MusicMix        m_defMix;              // +0x210 [V]
    I32                 m_suppress;            // +0x21c [V] setting 0x92abcccc (suppress-music)
    Unk_MusicTrack      m_tracks[2];           // +0x220 [V]
    Unk_MusicObserver*  m_pObserver;           // +0x400 [V]
    U32                 m_numValues;           // +0x408 [V]
    U32                 pad_40c;
    Unk_MusicValueTable m_tableA;              // +0x410 [V] values of DC list 0x727fed0c
    Unk_MusicValueTable m_tableB;              // +0x458 [V] values of the current record
    bool                m_useOtherClock;       // +0x4a0 [V]
    bool                m_4a1;                 // +0x4a1 [V]
};

// The game's music manager (TU 12, path-less, common/audio by neighbours; o55-caudio-5).
// Vtable 0x1474648 (14 slots from 0x1474658): it overrides +0x10, +0x18, +0x50 and the two pure
// virtuals +0x58 / +0x60 of NdMusicManager and adds +0x68.  Its members start in the base's tail
// padding (+0x4a4) [V 0x1bec0]: one level per faction (index g_1645f10, at most 32) [I].
class Unk_1566198 : public NdMusicManager
{
public:
    Unk_1566198();                                     // 0x1be60
    virtual ~Unk_1566198();                            // 0x1be90, D0 0x1bea0
    virtual void  vf_10(U32 id);                       // +0x10 0x1c340
    virtual void  vf_18(U32 mode);                     // +0x18 0x1c350
    virtual void  vf_50();                             // +0x50 0x1bf20 per-frame faction counts
    virtual U32   vf_58(bool* pOut4c, bool* pOut4d);   // +0x58 0x1c380
    virtual float vf_60();                             // +0x60 0x1c480
    virtual U32   vf_68();                             // +0x68 0x1c510 vf_58 with dummy outputs

    I32  sub_001bec0(U32 numValues, I32 numFactions);  // 0x1bec0 Initialize + faction levels
    void sub_001c300(I32 faction, float value);        // 0x1c300 set one faction level

    I32   m_numFactions;          // +0x4a4 [V 0x1bee7] min(count, 32)
    float m_factionLevels[32];    // +0x4a8 [V] cleared by sub_001bec0 / vf_18
};
extern Unk_1566198 g_1566198;   // [V] defined in TU 12
extern uint8_t g_1565d90[];     // dialog manager object [I] (unk/common-audio.h)

// TU 731: execute and destroy a VoxCallbackContext chain [I; 0x735fb0].
void sub_0735fb0(void *context, uint32_t a, bool b)
    __asm__("_ZN18VoxCallbackContext19FireAndDestroyChainEjb");

// Appended by o55-gply-1 (bow-aim-control.cpp): a second out-of-line constructor of
// Unk_SfxSpawnInfo (above), 0x702e10 (53 callers): runs the vt_14ed1f0 base, installs
// vt_14d83b8 and stores +0x200 a5, +0x208/+0x210 the parent handle (passed by value in rdx,
// ecx), +0x218 a6, +0x21c a7 [V 0x702ea6..0x702ec4]; soundId (esi) goes to 0x706c10.  Declared
// as a free function because the struct is another agent's declaration; callers pass
// uninitialised storage.  Roles of a5..a7 UNRESOLVED (0x20, a sound id, 2 in bow-aim-control.cpp).
void sub_0702e10(Unk_SfxSpawnInfo* pInfo, StringId32 soundId, Unk_ProcessHandle hParent, U32 a5,
                 StringId32 a6, U32 a7);   // 0x702e10

// sfx-process.cpp (TU 724), appended by o55-gphy-1 for character-ragdoll.cpp (0x2b91a5): build the
// spawn info of a sound process in place (caller storage, 0x220 bytes [I]; 53 callers): runs the
// vt_14ed1f0 base with type 0xf18aaf1b, installs vt_14d83b8, stores soundId (esi) and flags (edx,
// +0x200) [V 0x703401..0x703475].  Roles [I].
void sub_07033f0(void* pInfo, StringId32 soundId, uint32_t flags);   // 0x7033f0

// Appended by render-47 (gamelib/render/dev/dmenu-render.cpp).  arm.cpp (TU 725): when bit 0 of
// +0x40 is set, replaces bit 8 of +0x40 with b [V 0x7219c0..0x7219d8].  Role UNRESOLVED.
void sub_07219c0(Unk_1622210* p, bool b);   // 0x7219c0
// Appended by o55-gunk-6 (tu_0733.cpp, TU 733 Listener).
// arm.cpp (TU 725) 0x7077d0: bit 0 of the ARM's +0x40 word [V]; role UNRESOLVED.
bool sub_07077d0(Unk_1622210* self);
// TU 733: for listener index 0 or 1, send event 0xf4e74c83 (position) to its Listener process, or
// spawn one (type 0x263b65f2 under the SfxTree) at the position [V].  Callers 0x4a2350, 0x70d540.
void sub_0736b40(I32 index, const float* pPos);
void sub_0736d10(I32 index);   // 0x736d10 kill listener `index` (0 or 1) and clear its handle [V]
extern bool g_162ce00;   // [V] read by the Listener event handler (0x736a41); owner UNRESOLVED
extern bool g_162ce01;   // [V] read by the Listener event handler (0x736a5d); owner UNRESOLVED

// ---------------------------------------------------------------------------
// Appended by o55-glib-5 (sfx-process.cpp, TU 724).  Roles [I] unless noted.
// ---------------------------------------------------------------------------
// DC reference passed to the name-based spawn builders (0x703590 ..): only +0x08 is read [V].
struct Unk_SfxDcRef
{
    U8          pad_00[8];
    const void* m_pData;   // +0x08 [V] passed to sub_07062d0 (also as its third argument when the
                           //       caller's type id is 0xf9e725b3)
};
const Unk_SfxProcess*         sub_06fff60(const Process* p);                 // 0x6fff60 checked downcast (const)
ProcessSnapshot*              sub_0700000(Unk_SfxProcess* p);                // 0x700000 create the snapshot (= vf_170)
Unk_SfxProcessSnapshot*       sub_0700030(ProcessSnapshot* p);               // 0x700030 checked downcast
const Unk_SfxProcessSnapshot* sub_0700070(const ProcessSnapshot* p);         // 0x700070 same, const
bool sub_0700230(U8* pOut, StringId32 id);            // 0x700230 byte +0x37 of DC entry `id` (type 0xf9e725b3) [V]
bool sub_07015d0(Unk_SfxProcess* p, U8* pOut);        // 0x7015d0 sub_0700230 for the process's sound
void sub_0702d30();                                   // 0x702d30 vf_1e8 on every sound process of the SfxTree
void sub_0702fc0(Unk_SfxSpawnInfo* pInfo);            // 0x702fc0 clear the parameters, flags 0x80000000
// In-place spawn-info builders (callers pass storage of 0x220 bytes) [V]:
void sub_07030a0(Unk_SfxSpawnInfo* pInfo, StringId32 soundId, const Unk_Vec4& pos, const Unk_Vec4& rot,
                 U32 flags);
void sub_0703590(Unk_SfxSpawnInfo* pInfo, const Unk_SfxDcRef* pRef, StringId32 typeId,
                 Unk_ProcessHandle hParent, U32 a5, U32 a6, U32 a7);
void sub_0703760(Unk_SfxSpawnInfo* pInfo, const Unk_SfxDcRef* pRef, StringId32 typeId, const Unk_Vec4& pos,
                 const Unk_Vec4& rot, U32 flags);
void sub_0703920(Unk_SfxSpawnInfo* pInfo, const Unk_SfxDcRef* pRef, StringId32 typeId, const Unk_Vec4& pos,
                 U32 flags);
void sub_0703ae0(Unk_SfxSpawnInfo* pInfo, const Unk_SfxDcRef* pRef, StringId32 typeId, U32 flags);
void sub_0703ca0(Unk_SfxSpawnInfo* pInfo, const Unk_SoundParams* pParams, Unk_ProcessHandle hParent,
                 U32 a5, U32 a6, U32 a7);
void sub_0703e60(Unk_SfxSpawnInfo* pInfo, const Unk_SoundParams* pParams, const Unk_Vec4& pos,
                 const Unk_Vec4& rot, U32 flags);
void sub_0704020(Unk_SfxSpawnInfo* pInfo, const Unk_SoundParams* pParams, const Unk_Vec4& pos, U32 flags);
void sub_07041d0(Unk_SfxSpawnInfo* pInfo, const Unk_SoundParams* pParams, U32 flags);
void sub_0704890(Unk_SfxSpawnInfo* pInfo, const Unk_Vec4& pos, const Unk_Vec4& rot, StringId32 type,
                 Process* pParent, U32 c, U32 d, U32 e);
void sub_07049c0(Unk_SfxSpawnInfo* pInfo, const Unk_Vec4& pos, StringId32 type, Process* pParent, U32 c,
                 U32 d, U32 e);
// arm.cpp (TU 725) callees of sfx-process.cpp; arguments [V abi], roles [I].
bool     sub_07060e0(Unk_SoundParams* pDst, const Unk_SoundParams* pSrc, bool a, bool b, bool c);   // copy
bool     sub_07062d0(Unk_SoundParams* pParams, const void* pData, const void* pInfo, const void* pRef,
                     bool b);   // fill from DC data (pInfo NULL: DC entry 0x2107ea53)
float    sub_0722960(Unk_1622210* self, uint32_t hSound);   // 0x722960 (vf_1b0)
uint32_t sub_0722b70(Unk_1622210* self, uint32_t hSound);   // 0x722b70 stream key of a sound
int32_t  sub_070d410(Unk_1622210* self);                    // 0x70d410 ticks per second [I] (vf_1a0)


// arm.cpp category settings used by the menu (TU 383, 0x31f300..0x31fb4b). [V] register usage.
float sub_070d4b0(Unk_1622210* self, int category);
void sub_070d480(Unk_1622210* self, int category, float value);
void sub_070b1f0(Unk_1622210* self, int value);
void sub_070b220(Unk_1622210* self, int value);
void sub_070b290(Unk_1622210* self, int value);
void sub_070b2b0(Unk_1622210* self, int value);
void sub_070b2d0(Unk_1622210* self, int value);
void sub_070b2f0(Unk_1622210* self, bool flag);

// [V] Audio menu queries and adjustments, 0x31f540..0x31feab.
bool sub_070c2b0(Unk_1622210* self, int value);
int sub_070c310(Unk_1622210* self, int a, int b);
void sub_070c3e0(Unk_1622210* self, int* lo, int* hi, int index);
void sub_070c080(Unk_1622210* self, int* a, int* b, int* c, int mode);
void sub_070be20(Unk_1622210* self, int mode, int a, int b, int c, int index) __asm__("_Z11sub_070be20P11Unk_1622210jiiij");


void sub_070b1c0(Unk_1622210* self); // TU 725
// Complete type of the ARM object g_1622210: only the audio-option words menudatasource.cpp (TU 383,
// 0x31f3d0..0x31fe20) reads [V]. Layout outside these offsets and the size are UNRESOLVED.
struct Unk_1622210
{
    uint8_t m_00[0x40];
    int     m_40 : 1;    // [I] signed one-bit flag (shl 31; sar 31 at 0x31f4f0): the option words are valid
    int     m_40b : 31;  // [I] rest of the word, not read by TU 383
    uint8_t m_44[0x4c];
    int     m_90, m_94, m_98, m_9c, m_a0;   // [V] option values read by TU 383
    int     m_a4, m_a8, m_ac, m_b0, m_b4;   // [V] option values read by TU 383 (0xa4/0xa8 also by sub_070c310's callers)
};

#endif // UNK_SFX_PROCESS_H
