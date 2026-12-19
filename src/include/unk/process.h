// Shared provisional declarations for the ndlib process system
// (shared/src/ndlib/process, TUs 1201-1221).  NOT an original header.
//
// Owner: recon-proc.  Other agents may append; re-read before editing, keep
// edits small, keep declarations identical everywhere.
// Per-field evidence tags:
//   [V] read/written exactly as described by the machine code (address given)
//   [I] role/type inferred from behaviour
//   [N] member name evidenced by assert/validation text in the image
//
// Process is the root of the engine's game-object hierarchy (277 registered
// types, docs/structures/type-system.md section 8).  Vtable vt_14edde0, 48 slots
// (0x00..0x178).  Constructors: Process::Process() 0xa7d550 (71 callers, every
// registered subclass factory) and sub_0a7d6b0(this, name, handle) for the
// tree-node processes registered as type "ProcessTreeNode" (SID 0x971d03e4).
// sizeof(Process) <= 0xc8: T1BloodCollider (factory 0x4e850) adds members at
// +0xc8; ProcessLightEdit (factory 0x3f500, size 0xe0) adds none.
#ifndef UNK_PROCESS_H
#define UNK_PROCESS_H

#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process-handle.h"

// Type factory (unk/ndlib-util.h, recon-util).  Only forward-declared here.
struct TypeFactory;
struct Unk_TypeRecord;
struct Unk_TypeAlias;
typedef void *(*Unk_TypeCreateFn)(void *a, void *b);   // same as unk/ndlib-util.h

typedef uint8_t  U8;
typedef uint16_t U16;
typedef uint32_t U32;
typedef uint64_t U64;
typedef int16_t  I16;
typedef int32_t  I32;
typedef int64_t  I64;
typedef uint32_t StringId32;   // CRC-32 string id, docs/structures/type-system.md section 3

class Process;
struct Clock;
struct Unk_ProcessSpawnInfo;   // process-spawn-info.cpp (TU 1217), defined below
class EntitySpawner;             // gamelib level (unk/level.h); Process::vf_138/vf_140 spawner accessors

// Frame count returned by Process::vf_b0 (recon-proc fork, TUs 1207-1217).  Returned
// through a hidden pointer (0xa7de40 / 0xa75670 write `*rdi` and return rdi; callers
// pass a stack slot), so the original type is not trivially copyable.  [V] [I name]
struct Unk_ProcessFrames
{
    I32 m_value;
    Unk_ProcessFrames() {}
    Unk_ProcessFrames(const Unk_ProcessFrames& o) : m_value(o.m_value) {}
};

// ---------------------------------------------------------------------------
// Process handle record.  A Process keeps a pointer to its own record at +0x78
// and the records of its tree neighbours at +0x50..+0x68.  The record's +0x08
// is the Process* (sub_0a7d6b0 stores `handle->m_pProcess = this`; the tree
// getters 0xa7dcc0..0xa7dd40 return `rec ? rec->m_pProcess : NULL`).
// Size and the other members are UNRESOLVED here (see processlist.cpp).
// ---------------------------------------------------------------------------
struct Unk_ProcessHandleRec
{
    U64      field_00;     // +0x00 UNRESOLVED
    Process* m_pProcess;   // +0x08 [V]
    U64      field_10;     // +0x10 UNRESOLVED
    U64      field_18;     // +0x18 UNRESOLVED
    U32      field_20;     // +0x20 [V] size of the process object (ValidateInternalPointer's upper bound) (recon-proc)
    U8       field_24;     // +0x24 [V] set to 1 by DestroyProcess after the destructor ran (recon-proc)
    U8       pad_25[3];    // records are 0x28 bytes: sub_0a7db70 divides by 40 [V]
};

// ---------------------------------------------------------------------------
// State-machine block pointed to by Process+0x90 (owned by process.cpp).
//   +0x00 current state object (polymorphic; slot +0x10 called by vf_c0, slot +0x30
//         is its relocate hook, called by Process::vf_10)        [V]
//   +0x08 pending state; Process::vf_50/vf_58 store the addresses of the
//         state descriptors g_17717a0 / g_17717c0 here after vf_160 agreed [V]
//   +0x20 relocatable pointer (Process::vf_10)                    [V]
//   +0x28 U32 frame stamp: clock frame (Clock+0x10) at state entry [V] (0xa7ddc0)
//   +0x2c U32 cleared with +0x28; returned by 0xa7dda0             [V]
// ---------------------------------------------------------------------------
//   +0x10 record of the previous state (ExitState stores it)      [V]
//   +0x18 U16 m_stateSize, +0x1a U16 m_stateAllocSize            [N 'fsm.m_stateSize <= fsm.m_stateAllocSize']
//   +0x20 buffer the state object is constructed in (SwitchToNewState) [V]
// Name of the block: 'fsm' in SwitchToNewState's assert [N]; type name UNRESOLVED.
struct Unk_StateRecord;      // state descriptor (process.cpp), 0x20 bytes
class  Unk_ProcessStateObj;  // state object base (process.cpp)
struct Unk_ProcessState
{
    Unk_ProcessStateObj*   m_pCurrent;    // +0x00
    const Unk_StateRecord* m_pPending;    // +0x08
    const Unk_StateRecord* field_10;      // +0x10 previous state record
    U16   m_stateSize;   // +0x18 [N]
    U16   m_stateAllocSize; // +0x1a [N]
    U32   pad_1c;
    void* field_20;      // +0x20 state memory
    U32   field_28;      // +0x28 frame stamp at state entry
    U32   field_2c;      // +0x2c updates in the current state (UpdateProcess increments it)
};

// Clock (clock.cpp, TU 1211).  Only the member Process code reads is listed.
// Clock (clock.cpp, TU 1211; layout by recon-proc from the constructors 0xa74b70..0xa74d10
// and the per-frame update 0xa74dd0).  Time is counted in ticks of 1/300 s
// (constants 300.0 at 0x1166dfc/0x1166e08...).  0x48 bytes.  Names [I] unless noted.
struct Clock
{
    float       m_timeScale;     // +0x00 [V] 1.0; multiplies the frame delta
    U32         pad_04;
    U32         field_08;        // +0x08 [V] bit 0: keep running while g_1524a70.field_20->field_17 is set
    float       field_0c;        // +0x0c [V] frame rate limit: dt <= 1/field_0c (init from g_1524a70.field_18->field_20)
    I32         m_frame;         // +0x10 [V] current time in 1/300 s ticks (compared with state stamps)
    I32         field_14;        // +0x14 [V] second counter, advanced by whole periods of field_18->field_14
    float       m_deltaTime;     // +0x18 [V] seconds this frame (GetProcessDeltaTime returns it); 1/60 at init
    I32         field_1c;        // +0x1c [V] ticks added this frame
    I16         field_20;        // +0x20 [V] pause count (inc 0xa74d90 / dec-clamped 0xa74da0); time stops while != 0
    U16         pad_22;
    float       field_24;        // +0x24 [V] fractional tick carried to the next frame
    float       field_28;        // +0x28 [V] accumulator for field_14
    I32         field_2c;        // +0x2c [V] m_frame of the previous update
    I32         field_30;        // +0x30 [V] field_14 of the previous update
    U32         pad_34;
    void*       field_38;        // +0x38 [V] constructor argument of 0xa74d10
    U32         field_40;        // +0x40 [V] constructor argument of 0xa74d10
    U32         pad_44;

    Clock(const I32& startFrame, bool noSetting);   // 0xa74b70
    Clock(bool noSetting);                          // 0xa74c00
    Clock();                                        // 0xa74c90
    Clock(void* p38, U32 a40);                      // 0xa74d10
    void sub_0a74b60();   // clear +0x08..+0x47
    void sub_0a74d90();   // pause (++field_20)
    void sub_0a74da0();   // unpause (--field_20, clamped at 0)
    void sub_0a74dc0();   // empty
    void sub_0a74dd0();   // per-frame update
};

// Frame-timing block at g_1524a70.field_18 (clock.cpp reads it).  [V] offsets.
struct Unk_1524a70_18
{
    U8    pad_00[0x0c];
    float field_0c;        // +0x0c [V] frame delta (seconds) fed to every Clock
    U8    pad_10[4];
    float field_14;        // +0x14 [V] period of Clock::field_14
    U8    pad_18[8];
    float field_20;        // +0x20 [V] default Clock::field_0c
    U8    pad_24[4];
    U32   field_28;        // +0x28 [V] frame counter [I] (anim-streaming.cpp 0x9b9007; o55-ndanim-20)
    U8    pad_2c[0x38 - 0x2c];
    I64   field_38;        // +0x38 [V] frame stamp copied to NdInteractControl +0x20 / +0x28 (interactable.cpp 0x2d1edb; o55-gint-2)
    U8    pad_40[0x58 - 0x40];
    I32   field_58;        // +0x58 [V] frame stamp stored in NdInteractControl +0x38 (interactable.cpp 0x2d2126; o55-gint-2)
    U8    pad_5c[0x64 - 0x5c];
    I32   field_64;        // +0x64 [V] ticks of the last frame (/ 300: seconds) (TU 91 0x88a57; opus-night)
    U8    pad_68[0x90 - 0x68];
    Clock field_90;        // +0x090 [V] clock given to PersistentEvent processes (m_frame read at +0xa0)
    U8    pad_d8[0x120 - 0xd8];
    Clock field_120;       // +0x120 [I] clock whose m_frame (+0x130) is read by 0xa750c0/0xa75110
    U8    pad_168[0x1b0 - 0x168];
    Clock field_1b0;       // +0x1b0 [V] clock of cameras with flag bit 1 (camera-control.cpp 0x7429b0.., o55-gcam-1)
    U8    pad_1f8[0x240 - 0x1f8];
    Clock field_240;       // +0x240 [I] clock whose m_frame (+0x250) is read by 0xa75180..0xa751c0
};
struct Unk_1524a70_20
{
    U8 pad_00[0x17];
    U8 field_17;           // +0x17 [V] when set, clocks without field_08 bit 0 stop
    U8 pad_18[2];
    U8 field_1a;           // +0x1a [V 0xc12a37] water queries also run while field_18->field_90.m_deltaTime == 0 (o55-ndanim-15)
};

// ---------------------------------------------------------------------------
// Process.  Virtual slots are named vf_<byte offset>; names only with evidence.
// Base implementations (vt_14edde0) are given per slot; slots whose base is in
// another TU (0x17fb0.. TU 3) are inline functions the linker took from there.
// ---------------------------------------------------------------------------
class Process
{
public:
    Process();                                                   // 0xa7d550 [N: curated]
    Process(const char* name, Unk_ProcessHandleRec* pHandle);    // 0xa7d6b0 tree-node constructor (stores pHandle->m_pProcess = this, flags 0); used by ProcessMgr::Init

    virtual ~Process();                                          // +0x000 D1 0xa7d770, +0x008 D0 0xa7d7d0 (assert '!m_pLevel' in '~Process')
    virtual void        vf_10(I64 delta, uintptr_t lo, uintptr_t hi);   // +0x010 0xa7dbb0 relocate pointers inside [lo,hi) by delta
    virtual void        vf_18();                                 // +0x018 0x17fb0 empty
    virtual bool        vf_20();                                 // +0x020 0x17fc0 !(m_flags & 0x80000)
    virtual void*       vf_28();                                 // +0x028 0x17fd0 returns NULL
    virtual const char* vf_30();                                 // +0x030 0xa6ef20 returns m_name (+0x08)
    virtual Unk_ProcessHandleRec* vf_38();                       // +0x038 0x17fe0 returns m_pHandle (+0x78)
    virtual void        vf_40();                                 // +0x040 0xa7dc90 clear flag 0x400, field_80->+0x53 = 0
    virtual void        vf_48();                                 // +0x048 0xa7dcb0 empty
    virtual void        vf_50();                                 // +0x050 0xa80400 request state g_17717c0
    virtual void        vf_58();                                 // +0x058 0xa80380 request state g_17717a0
    virtual I32         vf_60(Unk_ProcessSpawnInfo* pInfo);      // +0x060 0xa7d850 flag 0x40; builds "<name>-<n>" user id.  Init: overrides 0xa75520/0xa77190 take the spawn info and return 0 or an error code (> 0, e.g. 0xcf10002) [V]
    virtual I32         vf_68(Unk_ProcessSpawnInfo* pInfo);      // +0x068 0xa7da70 flag 0x80, returns 0 (32-bit). Second init step: SpawnProcess calls it with the spawn info (rsi = r12 at 0xa81243) after vf_60 succeeded; overrides (SsProcess 0x7699b0, NdGameObject 0x7debb0) read rsi and return 0 or an error code [V]
    virtual void        vf_70();                                 // +0x070 0xa7db90 tail-calls vf_58
    virtual void        vf_78(struct Unk_Event* pEvent);         // +0x078 0xa7da80 empty; event handler used by vf_c0 when no state is active (state slot +0x10 forwards here)
    virtual U32         vf_80();                                 // +0x080 0xa7dba0 returns 0x100
    virtual void        vf_88();                                 // +0x088 0xa7f140 empty
    virtual void        ProcessUpdate();                         // +0x090 0xa7f150 empty [N: assert function name 'ProcessUpdate' in the DeferredEvent override 0xa73320]
    virtual void        vf_98();                                 // +0x098 0xa7f160 empty
    virtual void        vf_a0();                                 // +0x0a0 0xa7f170 empty
    virtual void        vf_a8();                                 // +0x0a8 0x18000 empty
    virtual Unk_ProcessFrames vf_b0() const;                     // +0x0b0 0xa7de40 frames spent in the current state (sret); PersistentEvent 0xa75670: frames since spawn
    virtual void        vf_b8();                                 // +0x0b8 0xa7f4a0 ValidateInternalPointer [curated; N assert function name]; returns nothing
    virtual void        vf_c0(struct Unk_Event* pEvent, bool a2); // +0x0c0 0xa7db30 event dispatch: SendEvent (0xa72050, TU 1205) calls it
    virtual void        ChangeParentProcess(Process* pNewParent); // +0x0c8 0xa6f1f0 [N: assert function name in process-tree.cpp]
    virtual U32         vf_d0();                                 // +0x0d0 0x18010 returns field_a8 (user id)
    virtual bool        vf_d8();                                 // +0x0d8 0x18020 returns true
    virtual void        vf_e0();                                 // +0x0e0 0x18030 empty
    virtual bool        vf_e8(U32 kind);                         // +0x0e8 0xa7f570
    virtual U64         vf_f0();                                 // +0x0f0 0x18040 returns 0
    virtual U64         vf_f8();                                 // +0x0f8 0x18050 returns 0
    virtual U64         vf_100();                                // +0x100 0x18060 returns 0
    virtual U64         vf_108();                                // +0x108 0x18070 returns 0
    virtual U64         vf_110();                                // +0x110 0x18080 returns 0
    virtual void        vf_118(void* pStream);                   // +0x118 0x18090 empty; save counterpart of vf_120: overrides (SsProcess 0x769f50, NdGameObject 0x7e3ce0) pass rsi to the SsInstance serialiser 0x7640e0 (Unk_BitStream) [V]
    virtual void        vf_120(void* pStream);                   // +0x120 0x180a0 empty; sub_0a7f430 passes a bit stream over save-buffer data (Unk_BitStream, unk/ndlib-util.h)
    virtual void        vf_128();                                // +0x128 0xa6f4c0 empty (process-tree.cpp)
    virtual void        vf_130(char* buf, int size);             // +0x130 0xa7f2e0 buf[0] = 0 when buf && size > 0
    virtual U64         vf_138();                                // +0x138 0xa7dd60 returns 0
    virtual void        vf_140(class EntitySpawner* pSpawner);   // +0x140 0xa7dd70 empty; setter paired with vf_138: overrides (SsProcess 0x769dc0, 0x36610 used by NdGameObject) store rsi as the spawner [V]
    virtual void        vf_148(char* flagsOut);                  // +0x148 0xa7e430 debug flag letters
    virtual void        vf_150();                                // +0x150 0xa7da90 empty
    virtual void        vf_158();                                // +0x158 0xa7daa0 OnKillProcess [N: KillTree message "didn't call its parent class' OnKillProcess()" after this call; sets m_reachedOnKill 0x100]; releases m_pLevel
    virtual bool        vf_160(const void* pState);              // +0x160 0xa7dae0 may the pending state be replaced
    virtual void        vf_168(const char* pMessage);            // +0x168 0x180b0 empty; sub_0a7f2f0 passes its formatted message (recon-proc)
    virtual class ProcessSnapshot* vf_170();                     // +0x170 0xa7db00 returns sub_0a73910(this): creates the snapshot (process-snapshot.cpp)
    virtual void        RefreshSnapshot(class ProcessSnapshot* pSnapshot);        // +0x178 0xa73b40 [N: assert function name 'RefreshSnapshot', expr 'pSnapshot']

    // +0x000 vptr
    char                  m_name[32];   // +0x08 [V] debug name copy, truncated with "..." (sub_0a6ef30); [I] role
    const char*           field_28;     // +0x28 [V] name argument of sub_0a7d6b0
    StringId32            field_30;     // +0x30 [V] SID(field_28)
    U32                   pad_34;
    void*                 field_38;     // +0x38 [V] type record (registry g_1a89ce8 lookup)
    U32                   m_flags;      // +0x40 [V] 0x120001 after Process(); bits listed in docs/subsystems/ndlib-process.md
    U8                    field_44;     // +0x44
    U8                    field_45;     // +0x45
    volatile U8           field_46;     // +0x46 [V] set to 1 between lfence/sfence by vf_c0
    U8                    field_47;     // +0x47
    I64                   field_48;     // +0x48 [V] -1 after Process()
    Unk_ProcessHandleRec* field_50;     // +0x50 [V] tree: parent  [I]
    Unk_ProcessHandleRec* field_58;     // +0x58 [V] tree: first child [I]
    Unk_ProcessHandleRec* field_60;     // +0x60 [V] tree: next sibling [I]
    Unk_ProcessHandleRec* field_68;     // +0x68 [V] tree: UNRESOLVED neighbour
    U64                   field_70;     // +0x70 [V] 0
    Unk_ProcessHandleRec* m_pHandle;    // +0x78 [V] own handle record (record+8 == this); name [I]
    void*                 field_80;     // +0x80 [V] polymorphic, slot +0x08 = relocate; byte +0x53
    U32                   field_88;     // +0x88 [V] 0
    U32                   field_8c;     // +0x8c [V] unique id from the atomic counter g_1771540 (never 0)
    Unk_ProcessState*     field_90;     // +0x90 [V] state-machine block
    U64                   field_98;     // +0x98 [V] 0
    void*                 m_pLevel;     // +0xa0 [N '!m_pLevel' in ~Process]
    U32                   field_a8;     // +0xa8 [V] user id (SID of "<name>-<n>"), returned by vf_d0
    I32                   field_ac;     // +0xac [V] -1
    Clock*                field_b0;     // +0xb0 [V] clock; +0x10 frame counter
    U32                   field_b8;     // +0xb8 [V] 0
    U32                   pad_bc;
    U64                   field_c0;     // +0xc0 [V] KillTree stores *sub_09b1f00() (frame/time of death) [I]

    class Active;                       // state "Active" (record g_17717a0, vtable 0x14edfb8) [N: state record strings]
    class Die;                          // state "Die"    (record g_17717c0, vtable 0x14ee000) [N]
};
// Names of Process members from assert text in process.cpp (TU 1220); the fields
// keep their offset names so concurrent users do not break:
//   +0x44 field_44 = m_reachedRefresh [N 'pProcess->m_reachedRefresh']
//   +0x48 field_48 = m_snapshotRefreshJobId [N]
//   +0x70 field_70 = process heap the object lives in ('pHeap' in ValidateInternalPointer) [I]
//   +0x80 field_80 = ProcessSnapshot* ('pSnapshot' in UpdateSnapshotJob) [I]
//   +0x88 field_88 = allocation size of the object (DestroyProcess) [I]
//   +0x98 field_98 = next process in the dead list g_1771570 (KillTree) [V]
//   +0x40 m_flags is a bit-field struct in the original ('pProcess->m_flags.m_reachedOnKill');
//         bits [V]: 0x1 alive/spawned, 0x2 dead?, 0x4 killed, 0x8 destroyed, 0x10 spawning
//         ('IsProcessSpawning'), 0x20 updating ('IsProcessUpdating'), 0x40 vf_60 ran,
//         0x80 vf_68 ran, 0x100 m_reachedOnKill [N], 0x200 m_enteredOnKill [N],
//         0x400 relocated, 0x800 in state, 0x1000 state change requested,
//         0x4000/0x8000 updated this frame, 0x10000 SwitchToNewState, 0x20000 skip update when
//         time is stopped, 0x80000 killed (vf_20), 0x100000/0x200000/0x400000 update kinds
//         (letters U/T, S, R in vf_148), 0x2000000 parallel-update bucket.

// ===========================================================================
// Section: TUs 1201-1206 (processlist.cpp, process-tree.cpp, events) - recon-proc
// ===========================================================================

// --- process.cpp (TU 1220) functions used here; non-virtual, called directly.
// Tree getters: `m_pHandle != NULL && link != NULL ? link->m_pProcess : NULL`.
Process* sub_0a7dcc0(const Process* p);   // +0x50 (identical body to 0xa7dce0)
Process* sub_0a7dce0(const Process* p);   // +0x50 parent; [N medium] 'GetParentProcess()' in ChangeParentProcess's assert
Process* sub_0a7dd00(const Process* p);   // +0x58 first child   [I]
Process* sub_0a7dd20(const Process* p);   // +0x60 next sibling  [I]
Process* sub_0a7dd40(const Process* p);   // +0x68 previous sibling [I] (process-tree.cpp unlink code)
Process* GetContextProcess(void);                                                     // 0xa7d160 [curated]
void     sub_0a7e220(Process* p, const char* file, int line, const char* func);       // 0xa7e220 INFERRED: set context process
// CheckProcessAccessConflict, RecordProcessAccess, g_177157b/c/d, Unk_ProcessFromHandle
// and g_processMgr (Unk_ProcessMgr, g_1769bb0) are declared in the 1207-1217 section below.
struct Unk_ProcessMgr;
bool sub_0a78070(Unk_ProcessMgr* mgr);              // 0xa78070 UNRESOLVED predicate (true: send now)
bool sub_0a780a0(Unk_ProcessMgr* mgr, bool value);  // 0xa780a0 UNRESOLVED

// --- Event parameters are BoxedValues (unk/ndlib-util.h, boxedvalue.cpp TU 1386):
// value at +0, type id at +0xc (0 invalid, 3 U32 = string id, ...).
// ndlib-util.h cannot be included here (Unk_ProcessHandle clash), so this is a
// layout-identical view; convert with Unk_AsBoxed() when calling the TU 1386 helpers.
struct Unk_BoxedValue
{
    U64 m_value;   // +0x00 [V]
    U32 m_extra;   // +0x08
    U32 m_type;    // +0x0c [V] 0 = invalid (PushParam skips it)
};
struct BoxedValue;
void sub_0becbd0(BoxedValue* dst, const BoxedValue* src);   // boxedvalue.cpp: assignment
void sub_0becd80(BoxedValue* dst, const BoxedValue* src);   // boxedvalue.cpp: copy construct
static inline BoxedValue*       Unk_AsBoxed(Unk_BoxedValue* v)       { return (BoxedValue*)v; }
static inline const BoxedValue* Unk_AsBoxed(const Unk_BoxedValue* v) { return (const BoxedValue*)v; }
extern Unk_BoxedValue g_17697c0;   // empty response value (zeroed by sub_0a72a20)

// --- Event (ndlib/process/event.h: assert file '.\ndlib/process/event.h',
// 'm_numParams < kMaxFixedParams' in PushParam).  sizeof 0x430.
struct Unk_Event
{
    StringId32            m_message;       // +0x000 [V] [I role]
    U32                   pad_04;
    Unk_ProcessHandleRec* m_senderRec;     // +0x008 [V] sender handle
    U32                   m_senderPid;     // +0x010 [V]
    U32                   pad_14;
    Unk_BoxedValue        m_response;      // +0x018 [V]
    Unk_BoxedValue        m_params[64];    // +0x028 [V] kMaxFixedParams = 0x40 [N]
    I16                   m_numParams;     // +0x428 [N]
    U16                   m_flags;         // +0x42a [V] bit0 set on copies; bit1: hand to g_1524a70 instead of sending
    U32                   pad_42c;
};
// Event constructor (TU 89): (msg, sender rec, sender pid, up to 4 optional params).
void sub_0084f80(Unk_Event* ev, StringId32 msg, Unk_ProcessHandleRec* senderRec, U32 senderPid,
                 const Unk_BoxedValue* p0, const Unk_BoxedValue* p1,
                 const Unk_BoxedValue* p2, const Unk_BoxedValue* p3);

// Queued copy of an event (operator new(0x448) under the queue's allocator).
struct Unk_QueuedEvent
{
    Unk_Event             m_event;      // +0x000
    Unk_ProcessHandleRec* m_targetRec;  // +0x430 [V]
    U32                   m_targetPid;  // +0x438 [V]
    U32                   pad_43c;
    Unk_QueuedEvent*      m_pNext;      // +0x440 [V]
};
void sub_0779750(Unk_Event* ev);   // TU 765: Event default constructor (zero message/sender, empty params) [I]

// Event queue (TU 1205).  Global instance g_176fdb0.
struct Unk_EventQueue
{
    volatile I64      m_lock;        // +0x00 [V] spin lock word (Unk_SpinLock idiom)
    U64               pad_08;
    U64               field_10;      // +0x10 [V] cleared by the constructor
    U64               pad_18;
    bool              m_hasEvents;   // +0x20 [V]
    U8                pad_21[3];
    U32               m_allocContext;// +0x24 [V] allocator context id for queued copies
    const char*       field_28;      // +0x28 [V] constructor argument (name?) [I]
    Unk_QueuedEvent*  m_pHead;       // +0x30 [V]
    Unk_QueuedEvent*  m_pTail;       // +0x38 [V]
    U32               m_maxBatch;    // +0x40 [V] high-water of events per batch
    I32               m_maxPasses;   // +0x44 [V] high-water of batches per flush
    bool              m_flag48;      // +0x48 [V] passed to the send function
};
extern Unk_EventQueue g_176fdb0;

// Events with flag bit1 go to slot +0x88 of the polymorphic object whose pointer is
// the first qword of g_1524a70 (unk/startup.h declares g_1524a70 as a struct; the
// code loads `[g_1524a70]` and calls `[[it]+0x88](it, queuedEvent)`).

// Event constructor (TU 8, 0x134e0): (msg, sender handle = rec + pid).  Every stack
// Event in TU 1204 is built with it from GetContextProcess() and destroyed with
// sub_0a72680 (declared with PersistentEvent below).  [I]
void sub_00134e0(Unk_Event* ev, StringId32 msg, Unk_ProcessHandleRec* senderRec, U32 senderPid);
// deferred-event.cpp (TU 1207): send to the process with user id `receiverId`;
// 0 = sent now, 1 = deferred, 2 = failed.  Negative timeout = default.
class DeferredEvent;
I32 sub_0a73120(Unk_Event* ev, StringId32 receiverId, DeferredEvent** pOut, float timeout);
// TU 1204 (script event natives) helpers also called from game natives
// ($script::net-send-event 0x3f070, $script::broadcast-event-to-npcs 0x3f210).
// ScriptArgIterator: gamelib/script/nd-script-arg-iterator.cpp (TU 841).
class ScriptArgIterator;
void sub_0a70930(Unk_Event* ev, ScriptArgIterator* it, bool noPointers);   // push (type, value) pairs [I]
U64  sub_0a70e10(StringId32 msg, StringId32 receiverId, ScriptArgIterator* it);   // send now, return response as script value [I]

// ===========================================================================
// Section owned by recon-proc (fork for TUs 1207-1217).  Declarations of
// process.cpp / process-mgr.cpp functions that these TUs call are provisional
// (signatures from their call sites and `tlou.py abi`).
// ===========================================================================

// Process manager singleton g_1769bb0 (process-mgr.cpp, TU 1218).  The original
// class is `ProcessMgr` and the object `g_processMgr` [N: 'ProcessMgr::Init() failed
// to allocate process heap', 'g_processMgr.GetHeap()', 'g_processMgr.m_pDeadTree'];
// the project keeps the tag Unk_ProcessMgr.  Full layout from its constructor
// (inlined into the static initialiser 0xa7b2e0, out of line at 0xa77f70) and
// ProcessMgr::Init (0xa78980).  sizeof >= 0x6200.
//
// Process id table: corelib/containers/hashtable.h instantiation [N: assert file
// '.\corelib/containers/hashtable.h', 'm_pDeadList != NULL' in 'Insert'], key = user
// id (Process+0xa8), value = {handle record, unique id}; FNV-1a over the 4 key bytes.
// Unk_ProcessHandle {m_pRec, m_id}: unk/process-handle.h.
struct Unk_ProcessIdNode            // 0x28 bytes (node size stored at table+0x10)
{
    Unk_ProcessIdNode* m_pNext;     // +0x00 [V] chain / dead list
    Unk_ProcessIdNode* m_pPrev;     // +0x08 [V]
    U32                m_key;       // +0x10 [V]
    U32                pad_14;
    Unk_ProcessHandle  m_value;     // +0x18 [V]
};
struct Unk_ProcessIdTable           // at ProcessMgr+0x30
{
    Unk_ProcessIdNode** m_buckets;    // +0x00 [V] bucketCount+1 slots; the last holds the end node
    Unk_ProcessIdNode*  m_pDeadList;  // +0x08 [N]
    U32                 m_nodeSize;   // +0x10 [V] 0x28
    I32                 m_capacity;   // +0x14 [V]
    Unk_ProcessIdNode*  m_pNodes;     // +0x18 [V]
    Unk_ProcessIdNode*  m_pEnd;       // +0x20 [V] end node (self-linked), after the nodes
    void*               m_pMem;       // +0x28 [V] the one allocation
    Unk_ProcessIdNode** m_pEndSlot;   // +0x30 [V] &m_buckets[bucketCount]
    U32                 pad_38;
    I32                 m_bucketCount;// +0x3c [V] capacity rounded up to 16
    bool                m_initialized;// +0x40 [V]
    U8                  pad_41[7];
};

// Settings passed to ProcessMgr::Init (built by GameInitInternal 0xc880;
// sub_0a77f60 sets +0x00 = NULL and +0x10 = 0x400 only).
typedef Process*          (*Unk_ProcessLookupFn)(StringId32 userId);
typedef Unk_ProcessHandle (*Unk_ProcessHandleLookupFn)(StringId32 userId);
struct Unk_ProcessMgrInitParams
{
    Unk_ProcessLookupFn       m_lookup;        // +0x00 -> g_176fe60 (tried first by sub_0a7a3d0)
    Unk_ProcessHandleLookupFn m_lookupHandle;  // +0x08 -> g_176fe68 (tried first by sub_0a7a540)
    U32                       m_maxProcesses;  // +0x10 -> g_176fe70 (0x400 default) [I name]
    U32                       pad_14;

    Unk_ProcessMgrInitParams();   // 0xa77f60: m_lookup = NULL, m_maxProcesses = 0x400 (m_lookupHandle untouched)
};

struct Unk_ProcessMgr
{
    U8       field_00;            // +0x000 [V] 0
    U8       field_01;            // +0x001 [V] 0
    U8       field_02;            // +0x002 [V] 0
    bool     field_03;            // +0x003 [V] 1; bool: returned as the raw byte by sub_0a78090/sub_0a780a0; sub_0a78070 is false while set
    U8       field_04;            // +0x004 [V] 0
    U8       field_05;            // +0x005 [V] 0
    U8       field_06;            // +0x006 [V] 1; ProcessError::ProcessUpdate: keep error processes alive while set
    U8       field_07;            // +0x007 [V] 1; sub_0a78470 gathers the bucket lists only while set
    U8       pad_08[2];
    U8       field_0a;            // +0x00a [V] 1; sub_0a7aff0 requires it
    U8       field_0b;            // +0x00b [V] 1; sub_0a78620 splits processes with flag 0x2000000 into the second list
    U8       field_0c;            // +0x00c [V] 0
    U8       pad_0d;
    U8       field_0e;            // +0x00e [V] 0
    U8       field_0f;            // +0x00f [V] 0
    U8       field_10;            // +0x010 [V] 0
    U8       pad_11[3];
    U32      field_14;            // +0x014 [V] 1; prefetch distance in ExecuteProcessScriptUpdate [I]
    U8       m_scriptUpdateInProgress; // +0x018 [N '!m_scriptUpdateInProgress']
    U8       pad_19[7];
    void*    m_pBuf;              // +0x020 [N 'm_pBuf != 0' in Init] process heap memory (memory-map entry 0x58)
    U8       field_28;            // +0x028 [V] 1; set again before killing everything (sub_0a79bb0)
    U8       pad_29[7];
    Unk_ProcessIdTable m_idTable; // +0x030 [V] (+0x6c bucket count, +0x70 initialized)
    U8       pad_78[8];
    volatile I64 m_lockOwner;     // +0x080 [V] recursive lock: owner job id, or native thread | 1<<62; 0 free
    U64      pad_88;
    I32      m_lockCount;         // +0x090 [V] recursion count of that lock
    U8       pad_94[0xa0 - 0x94];
    // Process trees: static tree-node processes built by Init, names are their
    // debug names (strings in Init).  Hierarchy: Root{Task, MainDriver, Platform,
    // Default, Character{Player, Ai, Npc, Melee, Script}, Attach{Camera},
    // SubAttach, Effect{Sfx, Vox}}; Dead, Inactive and IdleProcess stand alone.
    Process* field_a0;            // +0x0a0 [V] "RootTree"
    Process* field_a8;            // +0x0a8 [V] "TaskTree" (default parent of event processes)
    Process* field_b0;            // +0x0b0 [V] "MainDriverTree"
    Process* field_b8;            // +0x0b8 [V] "PlatformTree"
    Process* field_c0;            // +0x0c0 [V] "DefaultTree" (parent of ProcessError processes)
    Process* field_c8;            // +0x0c8 [V] "CharacterTree"
    Process* field_d0;            // +0x0d0 [V] "PlayerTree"
    Process* field_d8;            // +0x0d8 [V] "AiTree"
    Process* field_e0;            // +0x0e0 [V] "NpcTree"
    Process* field_e8;            // +0x0e8 [V] "MeleeTree"
    Process* field_f0;            // +0x0f0 [V] "ScriptTree"
    Process* field_f8;            // +0x0f8 [V] "AttachTree"
    Process* field_100;           // +0x100 [V] "CameraTree"
    Process* field_108;           // +0x108 [V] "SubAttachTree"
    Process* field_110;           // +0x110 [V] "EffectTree"
    Process* field_118;           // +0x118 [V] "SfxTree"
    Process* field_120;           // +0x120 [V] "VoxTree"
    Process* m_buckets[8];        // +0x128 [V] update buckets 0..7 = Task, MainDriver, Platform, Default,
                                  //        Character, Attach, SubAttach, Effect (sub_0a7a0e0 returns 8 for none)
    U8       pad_168[0x1a8 - 0x168];
    Process* m_pDeadTree;         // +0x1a8 [N 'g_processMgr.m_pDeadTree' in ChangeParentProcess] "DeadTree"
    Process* field_1b0;           // +0x1b0 [V] "InactiveTree"
    Process* field_1b8;           // +0x1b8 [V] "IdleProcess" (critical sections are not taken for it)
    void*    field_1c0;           // +0x1c0 [V] process heap, 0x100-byte object (ctor sub_0a75e30); GetHeap() [N 'g_processMgr.GetHeap()']
    void*    field_1c8;           // +0x1c8 [V] optional second relocatable heap
    Process* m_scriptProcesses[0x400];       // +0x01d0 [V] kMaxScriptProcessesPerFrame = 0x400 [N]
    Process* m_scriptProcessesAsync[0x400];  // +0x21d0 [V]
    Process* m_regionControlProcesses[0x400];// +0x41d0 [V]
    U32      m_scriptProcessCount;           // +0x61d0 [N]
    U32      m_scriptProcessAsyncCount;      // +0x61d4 [N]
    U32      m_regionControlProcessCount;    // +0x61d8 [N]
    U32      pad_61dc;
    Process** field_61e0;         // +0x61e0 [V] per-bucket update list (maxProcesses+1 entries)
    U32      field_61e8;          // +0x61e8 [V] its count
    U32      pad_61ec;
    Process** field_61f0;         // +0x61f0 [V] second list: processes with flag 0x2000000 when field_0b
    U32      field_61f8;          // +0x61f8 [V] its count
    I32      field_61fc;          // +0x61fc [V] max(field_61fc, 0x59 - sub_0988840(heap2))

    // Members with names from assert text (process-mgr.cpp); the unnamed
    // functions of that TU are free sub_ functions taking the manager first.
    Unk_ProcessMgr();                                              // 0xa77f70 (also inlined into the static initialiser 0xa7b2e0)
    I32  Init(const Unk_ProcessMgrInitParams* pParams);            // 0xa78980 [N 'ProcessMgr::Init()'] returns 0
    void AddProcessForRegionControlUpdate(Process* pProcess);      // 0xa78190 [N]
    void AddProcessForScriptUpdate(Process* pProcess);             // 0xa782b0 [N]
    void ExecuteProcessScriptUpdate();                             // 0xa787f0 [N]
    void OnProcessSpawned(Process* pProcess);                      // 0xa7ac10 [N]
    void OnProcessKilled(Process* pProcess);                       // 0xa7ae40 [N medium: KillTree's message 'just after g_processMgr.OnProcessKilled()' follows the call] (recon-proc, process.cpp)
    void SetPreRelocateCallback(void* pCallback);                  // 0xa7b030 [N] callback type UNRESOLVED
};
extern Unk_ProcessMgr g_1769bb0;

// Process access checking (process.cpp).
extern U8 g_177157b;   // [V] with g_177157c: call CheckProcessAccessConflict when either is set
extern U8 g_177157c;
extern U8 g_177157d;   // [V] call RecordProcessAccess when set
void CheckProcessAccessConflict(Process* pProcess);                                    // 0xa80450 (result unused at every call seen)
void RecordProcessAccess(Process* pProcess, const char* file, int line, const char* func); // 0xa805a0

// Resolve a {handle record, id} pair to a live Process, with the access hooks the
// original inlines everywhere (e.g. 0xa740da..0xa7413b, 0xa7339a..0xa733f8):
// record->m_pProcess must exist and carry the same unique id (+0x8c); the process
// byte +0x46 is set to 1 between lfence/sfence.  INFERRED helper (inlined in the image).
static inline Process* Unk_ProcessFromHandle(Unk_ProcessHandleRec* pRec, U32 id)
{
    if (pRec == NULL || id == 0)
        return NULL;
    Process* p = pRec->m_pProcess;
    if (p == NULL || p->field_8c != id)
        return NULL;
    if (g_177157b | g_177157c)   // operand order reproduces the original load order
        CheckProcessAccessConflict(p);
    if (g_177157d)
        RecordProcessAccess(p, "", 0, "");
    __builtin_ia32_lfence();
    p->field_46 = 1;
    __builtin_ia32_sfence();
    return p;
}

// The same resolution taken through the handle itself: the id is loaded only after the record
// test, and every early exit materialises its own NULL (0x878380, 0x26d10, 0x747420). [I]
static inline Process* Unk_ProcessFromHandle(const Unk_ProcessHandle& h)
{
    if (h.m_pRec == NULL || h.m_id == 0)
        return NULL;
    Process* p = h.m_pRec->m_pProcess;
    if (p == NULL || p->field_8c != h.m_id)
        return NULL;
    if (g_177157b | g_177157c)   // operand order reproduces the original load order
        CheckProcessAccessConflict(p);
    if (g_177157d)
        RecordProcessAccess(p, "", 0, "");
    __builtin_ia32_lfence();
    p->field_46 = 1;
    __builtin_ia32_sfence();
    return p;
}

Process* GetContextProcess();                                                // 0xa7d160 [curated]
Process* sub_0a7a3d0(Unk_ProcessMgr* pMgr, StringId32 userId);               // 0xa7a3d0 lookup by user id
U32      sub_0a7a0e0(Unk_ProcessMgr* pMgr, Process* pProcess);               // 0xa7a0e0
typedef bool (*Unk_ProcessWalkFn)(Process* pProcess, void* pData);
void     sub_0a7a750(Unk_ProcessMgr* pMgr, Process* pRoot, Unk_ProcessWalkFn fn, void* pData); // 0xa7a750 walk a subtree (void: rax is garbage at the ret)
void     KillTree(Process* pProcess);                                        // 0xa7f650 [curated]
void     sub_0a7f5a0(Process* pProcess);                                     // 0xa7f5a0 tail-calls KillTree
void     sub_0a7f5b0(Process* pProcess);                                     // 0xa7f5b0 KillTree when non-NULL
void     sub_0a7f5c0(Unk_ProcessHandleRec* pRec, U32 id);                     // 0xa7f5c0 kill the process of a handle {rec, id}
U32      sub_0a7f240(const Process* pProcess);                               // 0xa7f240 id (+0x18) of the current state's record
bool     sub_0a7f180(const Process* p, StringId32 stateId);                  // 0xa7f180 current state id == stateId (process.cpp; appended by o55-gply-4)
bool     sub_0a7f1b0(const Process* p, StringId32 stateId);                  // 0xa7f1b0 (process.cpp, same prototype as the definition; appended by o55-gply-6)
U32      sub_0a7f2c0(const Process* p);                                      // 0xa7f2c0 id of the pending state's record, 0 without (process.cpp; appended by o55-gply-11)
Process* sub_0a6f4d0(Process* p);                                           // 0xa6f4d0 p when m_flags bit 0 is set, else NULL (process-tree.cpp; appended by o55-gply-4)
void     sub_0a7f3f0(Process* pProcess, void* pLevel);                       // 0xa7f3f0 attach to / detach from a level
void     sub_0a802f0(Process* pProcess, StringId32 userId);                  // 0xa802f0 set user id (+0xa8)
void*    sub_0a7dd80(const Process* pProcess);                              // 0xa7dd80 current state object (+0x90)->+0, NULL without a state block
U32      sub_0a7dda0(const Process* p);                                      // 0xa7dda0 state block +0x2c (updates in the current state [I]), 0 without (appended by o55-weap-1)
Process* sub_0a7dce0(const Process* pProcess);                               // 0xa7dce0 parent (+0x50 record)
Process* sub_0a80bb0(Unk_ProcessSpawnInfo* pInfo, void* pMem);               // 0xa80bb0 new-process.cpp: create a process from spawn info

// Process snapshot (process-snapshot.cpp, TU 1208).  0x58 bytes.  Vtable vt_14ed3d8
// has two slots and no destructor.  Type record g_1769890 ("ProcessSnapshot", size 0x58).
class ProcessSnapshot
{
public:
    ProcessSnapshot(Process* pOwner, StringId32 typeId);   // 0xa739c0 [curated] (assert 'pOwner')
    virtual U32  vf_00(Process* pOwner);                   // 0xa73ab0 refresh from the owner; 0 or 0xcf10003 without owner
    virtual void vf_08(I64 delta, uintptr_t lo, uintptr_t hi); // 0xa73b30 sets field_53 (Process::vf_10 calls this slot to relocate)

    void*       m_pTypeRecord;  // +0x08 [V] type record of the snapshot class (registry lookup)
    void*       field_10;       // +0x10 [V] owner's type record (Process+0x38)
    Clock*      field_18;       // +0x18 [V] owner's clock
    U32         field_20;       // +0x20 [V] owner's user id (+0xa8)
    U32         field_24;       // +0x24 [V] owner's state id (sub_0a7f240)
    U32         field_28;       // +0x28 [V] owner's unique id (+0x8c)
    char        field_2c[32];   // +0x2c [V] owner name (vf_30), copied once
    U32         field_4c;       // +0x4c [V] sub_0a7a0e0(&g_1769bb0, owner)
    bool        field_50;       // +0x50 [V] owner flag 0x4 (m_flags bit 2)
    bool        field_51;       // +0x51 [V] set by vf_00
    bool        field_52;       // +0x52 [V] set by Process::RefreshSnapshot
    bool        field_53;       // +0x53 [V] set by vf_08, cleared by Process::vf_40
    U32         pad_54;
};
ProcessSnapshot* sub_0a73910(Process* pOwner);                               // 0xa73910 create via the type record
void*            sub_0a73930();                                              // 0xa73930 &g_1769890 (type record)
ProcessSnapshot* sub_0a73940(ProcessSnapshot* p);                            // 0xa73940 checked downcast
const ProcessSnapshot* sub_0a73980(const ProcessSnapshot* p);                // 0xa73980 same, const overload [I]
bool             sub_0a73a90(const ProcessSnapshot* p);                      // 0xa73a90 field_51 && field_52

// Process spawn info (process-spawn-info.cpp, TU 1217).  Vtable vt_147a378 (9 slots,
// getters with a default value; bodies in TU 61).  Name from the assert text
// "ProcessSpawnInfo: m_type and TypeFactor::Record type don't match!".
struct Unk_ProcessSpawnInfo
{
    virtual const char* vf_00(const char* def);  // 0x57550 returns def; 0xa77d10 uses it as the process name
    virtual bool vf_08(StringId32 key, const bool* pDef);   // 0x57560 returns *pDef; bool: the override 0x180c0 normalises it (setne)
    virtual void vf_10();  virtual void vf_18();  virtual void vf_20();
    virtual void vf_28();  virtual void vf_30();  virtual void vf_38();
    virtual U64  vf_40();                        // 0x575d0 returns 0

    StringId32  m_type;      // +0x08 [N 'm_type'] type id
    U32         pad_0c;
    Process*    field_10;    // +0x10 [V] constructor argument (parent process) [I]
    void*       m_pHeap;     // +0x18 [N 'm_pHeap'] g_1769bb0.field_1c0
    void*       field_20;    // +0x20 [V]
    void*       field_28;    // +0x28 [V]
    void*       field_30;    // +0x30 [V]
    U32         field_38;    // +0x38 [V]
    U32         field_3c;    // +0x3c [V]
    U64         field_40;    // +0x40 [V] object size rounded up to the heap alignment (sub_0988990)
    U32         field_48;    // +0x48 [V]
    U32         pad_4c;
    void*       m_pRecord;   // +0x50 [N 'm_pRecord'] type record; +0x60 object size

    Unk_ProcessSpawnInfo() {}   // recon-proc (TU 1202): inline vptr-only form used before Set() by 0xa6ebf0 [I]
    Unk_ProcessSpawnInfo(StringId32 type);                                    // 0xa779c0
    Unk_ProcessSpawnInfo(StringId32 type, Process* pParent);                  // 0xa77a40
    Unk_ProcessSpawnInfo(StringId32 type, Process* pParent, void* a20);       // 0xa77a80
    Unk_ProcessSpawnInfo(StringId32 type, Process* pParent, void* a20, void* a28);              // 0xa77ad0
    Unk_ProcessSpawnInfo(StringId32 type, Process* pParent, void* a20, void* a28, void* a30);   // 0xa77b20
    void Set(StringId32 type, Process* pParent, void* a20, void* a28, void* a30);  // 0xa77a00 (no vptr store) [I name]
    void Init(StringId32 type);       // 0xa77b70 m_type, m_pRecord, field_40 [I name]
    bool Validate() const;            // 0xa77c30 [N: assert function name 'Validate']
    StringId32 GetNameId(StringId32 def);   // 0xa77d10 SID(vf_00(NULL)) or def [I name]
    void SetSize(U64 size);           // 0xa77d50 field_40 = size rounded up to the heap alignment [I name]
};

// Spawn info with vtable vt_14ed1f0 (196 install sites; slot bodies in TU 1202 / TU 10).
// The members +0x58..+0x8f are initialised by sub_0a6ec60 (TU 1202).  0x90 bytes.
// Name UNRESOLVED; the constructor is always inlined.
void sub_0a6ec60(struct Unk_SpawnInfo_14ed1f0* pInfo, void* p58);             // 0xa6ec60
struct Unk_SpawnInfo_14ed1f0 : public Unk_ProcessSpawnInfo
{
    Unk_SpawnInfo_14ed1f0(StringId32 type, Process* pParent)
        : Unk_ProcessSpawnInfo(type, pParent)
    {
        sub_0a6ec60(this, NULL);
    }
    explicit Unk_SpawnInfo_14ed1f0(void* pSpawner);   // 0xa6ebf0 (TU 1202): Set(spawner+0x40, NULL, spawner, NULL, NULL) [V]
    // recon-level (entity-spawner.cpp 0x795990 / 0x796530): the same inline form over the
    // 1-argument (0xa779c0) and 4-argument (0xa77ad0) base constructors.
    explicit Unk_SpawnInfo_14ed1f0(StringId32 type) : Unk_ProcessSpawnInfo(type) { sub_0a6ec60(this, NULL); }
    Unk_SpawnInfo_14ed1f0(StringId32 type, Process* pParent, void* a20, void* a28)
        : Unk_ProcessSpawnInfo(type, pParent, a20, a28) { sub_0a6ec60(this, NULL); }
    // o55-gunk-6 (tu_0733.cpp 0x736c9d): the same inline form over the 3-argument base (0xa77a80).
    Unk_SpawnInfo_14ed1f0(StringId32 type, Process* pParent, void* a20)
        : Unk_ProcessSpawnInfo(type, pParent, a20) { sub_0a6ec60(this, NULL); }
    // Non-virtual readers of the spawner at +0x58 (TU 1202, recon-proc):
    StringId32 sub_0a6ecc0(StringId32 def) const;    // SID(spawner+0x48 name), else field_60, else def
    StringId32 sub_0a6ecf0() const;                  // SID(spawner+0x48 name), else field_60
    void*      sub_0a6ed20() const;                  // spawner ? spawner+0x68 : NULL
    void*      sub_0a6ed30() const;                  // spawner ? spawner+0x58 : NULL
    virtual const char* vf_00(const char* def);  // 0xa6eca0
    virtual bool vf_08(StringId32 key, const bool* pDef);   // 0x180c0
    virtual void vf_10();  virtual void vf_18();  virtual void vf_20();
    virtual void vf_28();  virtual void vf_30();  virtual void vf_38();
    virtual U64  vf_40();                        // 0x182c0

    void*  field_58;     // +0x58 [V]
    U32    field_60;     // +0x60 [V] 0
    U32    field_64;     // +0x64 [V] 0
    I32    field_68;     // +0x68 [V] -1
    U32    pad_6c;
    U64    field_70;     // +0x70 [V] 0
    U64    field_78;     // +0x78 [V] 0
    U32    field_80;     // +0x80 [V] 0
    U32    pad_84;
    U64    field_88;     // +0x88 [V] 0
};

// PersistentEvent (TU 1212, tu_1212.cpp): a Process that carries a copy of an event
// until it is delivered (base of DeferredEvent, TU 1207).  0x500 bytes, vtable
// vt_14ed450, type record g_1769960 ("PersistentEvent", parent "Process").
// Name: type name string and DB destructor names.
// 0xa72680 (defined in tu_1205.cpp): empty, called with the event in
// rdi from the PersistentEvent destructors (event destructor [I]).
void sub_0a72680(Unk_Event* ev);
class PersistentEvent : public Process
{
public:
    PersistentEvent();                                       // inlined into the factory 0xa753e0
    // 0xa75700 / 0xa75740.  Inline: DeferredEvent's destructors (TU 1207) inline it.
    virtual ~PersistentEvent() { sub_0a72680(&m_event); }
    virtual void vf_10(I64 delta, uintptr_t lo, uintptr_t hi);   // 0xa75590 also relocates pointer params
    virtual I32  vf_60(Unk_ProcessSpawnInfo* pInfo);         // 0xa75520 Init
    virtual U32  vf_80();                                    // 0x779700 (body in another TU; header inline [I])
    virtual Unk_ProcessFrames vf_b0() const;                 // 0xa75670 frames since spawn
    virtual void vf_130(char* buf, int size);                // 0xa75630 "%s %d param%s"

    Unk_Event m_event;       // +0xc8 [V] copy of the event (sub_0a725e0)
    I32       m_spawnFrame;  // +0x4f8 [V] clock frame at Init
    U32       pad_4fc;
};
// Spawn info for PersistentEvent processes (vtable vt_14ed3f8, no slot overrides);
// built inline by 0xa75440 / 0xa754a0.
struct Unk_PersistentEventSpawnInfo : public Unk_SpawnInfo_14ed1f0
{
    Unk_PersistentEventSpawnInfo(const Unk_Event* pEvent, StringId32 type)
        : Unk_SpawnInfo_14ed1f0(type, g_1769bb0.field_a8)   // "TaskTree"
    {
        m_pEvent = pEvent;
    }
    const Unk_Event* m_pEvent;   // +0x90 [V] event to copy (Init fails with 0xcf10002 without it)
};
Process* sub_0a754a0(const Unk_Event* pEvent, StringId32 type);   // 0xa754a0 spawn (type 0 -> PersistentEvent)

// process-critical-section.cpp (TU 1215).  Global instance g_1769a10; layout in the .cpp.
// (file, line, func) arguments are passed by the callers and unused.
struct ProcessCriticalSection;
extern ProcessCriticalSection g_1769a10;
void sub_0a761d0(ProcessCriticalSection* cs);                                   // 0xa761d0 Init
void sub_0a76210(ProcessCriticalSection* cs);                                   // 0xa76210 Shutdown
void sub_0a76230(ProcessCriticalSection* cs, Process* p, const char* file, int line, const char* func); // 0xa76230
bool sub_0a76580(ProcessCriticalSection* cs, Process* p);                       // 0xa76580 may convert to write
void sub_0a765c0(ProcessCriticalSection* cs, Process* p, const char* file, int line, const char* func); // 0xa765c0
void sub_0a76640(ProcessCriticalSection* cs, Process* p, const char* file, int line, const char* func); // 0xa76640 ExitRead unless write owner
void sub_0a766f0(ProcessCriticalSection* cs, Process* p, Process* pOther, const char* file, int line,
                 const char* func);                                             // 0xa766f0 convert to write
bool sub_0a768d0(ProcessCriticalSection* cs, Process* p, const char* file, int line, const char* func); // 0xa768d0
void sub_0a76970(ProcessCriticalSection* cs);                                   // 0xa76970 leave write mode
I64  sub_0a769c0(ProcessCriticalSection* cs, const char* file, int line, const char* func); // 0xa769c0 enable writes (count)
I64  DisableCriticalSections(ProcessCriticalSection* cs, const char* file, int line, const char* func); // 0xa769d0 [N]
I64  DecrementJobLocalWriteCount();                                             // 0xa76390 [N]
I64  IncrementJobLocalWriteCount();                                             // 0xa767b0 [N]

// process-heap.cpp (TU 1214).  Class definitions in the .cpp (base TU 1015 not reconstructed).
class ProcessHeap;
void sub_0a75f90(ProcessHeap* pHeap);   // 0xa75f90 validate + relocate every process in place, then scan
// ProcessHeap::ScanForProcessDroppings() is a member (0xa75e70 [N]).

// clock.cpp (TU 1211).
float GetProcessDeltaTime();            // 0xa74fe0 [N]

// ---- callees outside ndlib/process used by TUs 1207-1217 (roles from their use) ----
uint32_t StringToStringId(const char* str, bool flag);       // 0xbe85e0 [curated] (same declaration as unk/ndlib-util.h)
// Type factory g_1a89ce8 and Unk_TypeRecord: unk/ndlib-util.h (recon-util, TU 1385).
Unk_TypeRecord* sub_0bebb70(TypeFactory* pFactory, uint32_t typeId);       // 0xbebb70 record lookup
Unk_TypeAlias*  sub_0bebfe0(TypeFactory* pFactory, uint32_t typeId);       // 0xbebfe0 alias lookup
void* sub_0bebbc0(Unk_TypeRecord* pRecord, void* a, void* b);              // 0xbebbc0 create through rec->create(a, b)
// Same signatures as src/shared/ndlib/util/type-factory.cpp: field70 is the type
// name string, field60 the object size the process code passes.
void  sub_0beb8e0(Unk_TypeRecord* pRecord, void* field70, uint32_t id, Unk_TypeCreateFn create,
                  int64_t field60, uint32_t parentId);                     // 0xbeb8e0 record constructor
void  sub_0bebaa0(Unk_TypeRecord* pRecord);                                // 0xbebaa0 record destructor (atexit)
extern TypeFactory g_1a89ce8;
extern U8 g_1520448[];     // __dso_handle
extern "C" int __cxa_atexit(void (*fn)(void*), void* arg, void* dso);

// Inlined "is-a" test of the type registry (Unk_TypeRecord is incomplete here):
// bit `pClass->m_index` (+0x14) of `pRecord->m_parents` (+0x20, 512 bits).
// Seen in 0xa73940, 0xa74550.  INFERRED helper.
static inline bool Unk_TypeRecordIsA(const void* pRecord, const void* pClass)
{
    const U64 index = *(const U32*)((const U8*)pClass + 0x14);   // 64-bit: (index >> 3) & 0x1ffffff8 [V]
    const U64 word = ((const U64*)((const U8*)pRecord + 0x20))[index >> 6];
    return (word >> (index & 63)) & 1;
}
U32   sub_0988990();                                           // 0x988990 process heap alignment
void  sub_0a7d840(U32 value);                                  // 0xa7d840 (process.cpp; called by nd-game-info.cpp)
void  sub_0a750c0(I32* pOut, float seconds);                  // 0xa750c0 clock.cpp: stamp = global clock + seconds (o55-ndnet-2)
bool  sub_0a75110(const I32* pStamp);                        // 0xa75110 clock.cpp: global clock reached the stamp (o55-ndnet-4)

// event.cpp area (TU 1205): send an event now and return the response through ret (rdi).
// Declared here by o55-ndfx-1 (god-ray-emitter.cpp); same prototype as the private copies in
// spline-tracker.cpp, ss-action.cpp and others.
Unk_BoxedValue* sub_0a71ca0(Unk_BoxedValue* ret, Unk_ProcessHandleRec* senderRec, U32 senderPid,
                            StringId32 msg, Unk_ProcessHandleRec* targetRec, U32 targetPid,
                            const Unk_BoxedValue* p0, const Unk_BoxedValue* p1,
                            const Unk_BoxedValue* p2, const Unk_BoxedValue* p3);

// tu_1210.cpp (TU 1210): relocate a two-pointer object (+0x08 first, then +0x00).  Called by
// movesequencer.cpp with its two FixedSizeHeaps (m_pData / m_usage.field_00) [V 0x7f395f].
struct Unk_PtrPair_1210;
void sub_0a74940(Unk_PtrPair_1210* p, int64_t delta, uintptr_t lo, uintptr_t hi);

// process.cpp 0xa7f2f0: formatted process error (passes the text to vf_168); same prototype as the
// private copies in tu_0809.cpp and others.  Appended by o55-gcut-1.
void sub_0a7f2f0(Process* p, const char* fmt, ...);

// debug-selection.cpp (TU 1209) 0xa73e90: the debug process selection (StringIdSelection,
// unk/text.h); same prototype as the private copies in process.cpp, ss-menu.cpp and others.
// Appended by o55-gbeh-1.
class StringIdSelection;
StringIdSelection* sub_0a73e90();
// tu_1213.cpp 0xa75a60: the selected process of a selection (same prototype as the definition and
// as the private copy in ss-menu.cpp).  Appended by o55-gkn-1.
Process* sub_0a75a60(StringIdSelection* pSel);

// Variant of Unk_ProcessFromHandle with the access hooks but without the lfence / +0x46 store /
// sfence, as inlined where only the liveness of the process is tested (cover-post-generator.cpp
// 0x22dd15, environment-analyzer.cpp 0x21962a).  INFERRED helper.  Appended by o55-gkn-1.
static inline Process* Unk_ProcessFromHandleNoMark(Unk_ProcessHandleRec* pRec, U32 id)
{
    if (pRec == NULL || id == 0)
        return NULL;
    Process* p = pRec->m_pProcess;
    if (p == NULL || p->field_8c != id)
        return NULL;
    if (g_177157b | g_177157c)
        CheckProcessAccessConflict(p);
    if (g_177157d)
        RecordProcessAccess(p, "", 0, "");
    return p;
}

// Same as above, read through the handle: the id is loaded only after the record test
// (tu_0001 0x7a40, 0x7b90).  INFERRED helper.
static inline Process* Unk_ProcessFromHandleNoMark(const Unk_ProcessHandle& h)
{
    if (h.m_pRec == NULL || h.m_id == 0)
        return NULL;
    Process* p = h.m_pRec->m_pProcess;
    if (p == NULL || p->field_8c != h.m_id)
        return NULL;
    if (g_177157b | g_177157c)
        CheckProcessAccessConflict(p);
    if (g_177157d)
        RecordProcessAccess(p, "", 0, "");
    return p;
}

// Handle lookup with neither the access hooks (no CheckProcessAccessConflict /
// RecordProcessAccess, no read of g_177157b..d) nor the +0x46 mark: only the record, id and
// process-id tests, as inlined in e.g. nav-character.cpp 0x870436..0x870462.  INFERRED helper.
static inline Process* Unk_ProcessFromHandleUnchecked(Unk_ProcessHandleRec* pRec, U32 id)
{
    // One early return per test: the image keeps a separate "return 0" block for each
    // (npc.cpp 0xc4679 / 0xc467c / 0xc467f).
    if (pRec == NULL)
        return NULL;
    if (id == 0)
        return NULL;
    Process* p = pRec->m_pProcess;
    if (p == NULL)
        return NULL;
    if (p->field_8c != id)
        return NULL;
    return p;
}
// Same lookup on a handle in memory: the id is read only after the record test (npc.cpp
// 0xc4650 loads +0x10c8 after testing +0x10c0).  INFERRED helper.
static inline Process* Unk_ProcessFromHandleUnchecked(const Unk_ProcessHandle& h)
{
    if (h.m_pRec == NULL)
        return NULL;
    if (h.m_id == 0)
        return NULL;
    Process* p = h.m_pRec->m_pProcess;
    if (p == NULL)
        return NULL;
    if (p->field_8c != h.m_id)
        return NULL;
    return p;
}

// process.cpp (TU 1220): the process is in the state with id `stateId` (same prototype as the
// definition 0xa7f180).  Declared by o55-gnet-2.
bool sub_0a7f180(const Process* p, StringId32 stateId);

// process.cpp (TU 1220) 0xa7e280: leave the context process's critical section (pairs with
// sub_0a7e220); same prototype as the definition.  Appended by o55-gply-10.
void sub_0a7e280(const char* file, int line, const char* func);
// process.cpp 0xa7de20: at least *pFrames clock frames since *pStart (same prototype as the
// definition).  Appended by o55-gply-10.
bool sub_0a7de20(const Process* p, const I32* pFrames, const I32* pStart);

// Default event parameter of the 'param i or default' reads (a pointer variable in .data.rel.ro;
// loaded with mov, not lea).  Same declaration as nd-buoyant-object.cpp.  Appended by o55-gmisc-2
// for simple-explosive.cpp (0x4cb45).
extern const Unk_BoxedValue* g_1512a38;

// process.cpp (same prototype as the definition): a state change is pending (+0x90 block's
// pending state).  Appended by o55-gmac-1 for player-move-scripted.cpp.
bool sub_0a7de90(const Process* p);   // 0xa7de90
// process.cpp (same prototype as the definition): the pending state is stateId.  Appended by
// o55-gunk-3 for tu_0591.cpp.
bool sub_0a7f1e0(const Process* p, StringId32 stateId);   // 0xa7f1e0
const char* sub_0a7f2a0(const Process* p);                // 0xa7f2a0 name of the pending state, NULL without (process.cpp)

// TU 1205 (same prototype as the definition in tu_1205.cpp): post an event (queued when the queue
// is idle, else sent now).  The "bucket" queue is defined in process-mgr.cpp.  Appended by
// o55-gply-15 for nd-player-collision.cpp (0x7fd5e0).
void sub_0a72150(Unk_ProcessHandleRec* senderRec, U32 senderPid, Unk_EventQueue* queue, StringId32 msg,
                 Unk_ProcessHandleRec* targetRec, U32 targetPid,
                 const Unk_BoxedValue* p0, const Unk_BoxedValue* p1,
                 const Unk_BoxedValue* p2, const Unk_BoxedValue* p3);   // 0xa72150
extern Unk_EventQueue g_176fe00;   // "bucket" event queue

// Appended by o55-gply-17 (player-script.cpp): process.cpp 0xa7f280, id of the current state's
// record, 0 without (defined in src/shared/ndlib/process/process.cpp).  [V 0xa7f280]
U32 sub_0a7f280(const Process* p);

// Appended by o55-glib-5 (sfx-process.cpp): process-tree.cpp 0xa6ef30 (debug name copy) and
// process.cpp 0xa7fb20, both defined in src/shared/ndlib/process/.  [V]
void sub_0a6ef30(Process* p, const char* name);
bool sub_0a7fb20(const Process* p);

// Appended by o55-glib-6 (nd-cutscene-controller.cpp): TU 1205 (src/unsorted/tu_1205.cpp) 0xa72050,
// send an event to a process (same prototype as the definition).
bool sub_0a72050(Unk_Event* ev, Process* target, bool flag);

// ---- render-84 (gamelib particle.cpp) ----
// tu_1205.cpp (event.cpp area): send an event now to a process.  Same prototype as the local
// copies in ss-manager.cpp and deferred-event.cpp.  [V call 0x8c90bf: rdi event, rsi process, edx 0]
bool sub_0a72050(Unk_Event* ev, Process* target, bool flag);   // 0xa72050
// ---- end render-84 ----

// ---- play-8 (player-inventory.cpp, TU 464) ----
// Callee of player-inventory.cpp (defined in process.cpp).
void sub_0a7db10(Process* p);             // 0xa7db10
// ---- end play-8 ----

#endif // UNK_PROCESS_H
