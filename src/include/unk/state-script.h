// Shared provisional declarations for gamelib/state-script (TUs 755-765, 977).
// NOT an original header.  Owner: recon-ss.
//
// Per-field evidence tags:
//   [V] read/written exactly as described by the machine code (address given)
//   [I] role/type inferred from behaviour
//   [N] member/type name evidenced by assert/validation/__FUNCTION__ text in the image
//
// Layout of this header: one section per translation unit.  A type is DEFINED in
// exactly one section (the TU that owns it, list below); every other file uses it.
// Rules for editing (several people work on these TUs at the same time):
//   * re-read this file immediately before every edit; edit only small regions;
//   * never rename or remove a member someone else added; a member's type may be
//     changed only to one of the same size; fill padding by splitting pad arrays;
//   * function prototypes go into the section of the TU that defines the function.
//
// Type ownership:
//   StateScript (DC data), Unk_SsStateDef, Unk_SsHandlerDef ..... TU 761 state-script.cpp
//   SsInstance, SsProcess ......................................... TU 757 ss-instance.cpp
//   SsContext ..................................................... TU 756 ss-context.cpp
//   Unk_SsAction .................................................. TU 760 ss-action.cpp
//   Unk_SsTrackGroupDef, Unk_SsGroupInstance, SsTrackGroupProcess .. TU 764 ss-track-group.cpp
//   Unk_SsTrackInstance ........................................... TU 762 ss-track.cpp
//   types of TU 759 (embedded at SsTrackGroupProcess+0x140) ......... TU 759 (no path)
//   Unk_SsManager (g_1642b90), SsBroadcastFutureEvent, ScriptFailDelay TU 765 ss-manager.cpp
//   SsSourceFile .................................................. TU 977 ss-file.cpp
//   animate types ................................................. TU 755 / 763
//   menu types .................................................... TU 758 ss-menu.cpp
//
// Names: SsInstance / SsContext / SsProcess / SsTrackGroupProcess / StateScript /
// ScriptFailDelay / SsBroadcastFutureEvent / SsSourceFile have image evidence
// (type-registration strings, assert text, __FUNCTION__ strings, see each section).
// Unk_ names are placeholders.
#ifndef UNK_STATE_SCRIPT_H
#define UNK_STATE_SCRIPT_H

#include <stdarg.h>    // va_list (TU 765 prototypes)
#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"   // Process, U8..U64, StringId32, Unk_ProcessHandleRec, Unk_Event
#include "unk/text.h"      // StringIdSelection, Unk_SpinLock (Unk_SsManager, TU 765)

struct StateScript;
struct Unk_SsStateDef;
struct Unk_SsHandlerDef;
struct Unk_SsTrackGroupDef;
class  SsInstance;
class  SsProcess;
struct SsContext;
struct Unk_SsAction;
struct Unk_SsGroupInstance;
struct Unk_SsTrackInstance;
class  SsTrackGroupProcess;
struct Unk_SsManager;

// ===========================================================================
// TU 765 ss-manager.cpp
// The manager object g_1642b90 (role from its users: logging, region-context
// sender, OnSpawnStateScript / OnDestroyStateScript).  Other subsystems already
// declare it as `struct Unk_1642b90` (tu_1388.cpp, tu_1204.cpp,
// deferred-event.cpp) and as `char g_1642b90[]` (script-module.cpp); this header
// uses Unk_SsManager.  UNRESOLVED: original class name.
// ===========================================================================
extern Unk_SsManager g_1642b90;
// Log (printf-style); `flags` bit 0/1 select channels [I].  Called by TU 759 with
// (kind == 1) | 2.  (prototype added by the TU 758/759 work; definition in TU 765)
void sub_0776450(Unk_SsManager* pMgr, int flags, const char* fmt, ...);

// Log about a track group / track (printf-style); prototype added by the TU 762/764
// work.  `flags` as for sub_0776450.
void sub_0776650(Unk_SsManager* pMgr, int flags, Unk_SsGroupInstance* pGroup,
                 Unk_SsTrackInstance* pTrack, const char* fmt, ...);

// Prototypes added by the TU 758 (ss-menu.cpp) work; signatures from the menu's
// call sites only (owner TU 765 may refine).  Roles [I].
struct Unk_SsIgcList;                                     // TU 758 section
void        sub_0776a80(Unk_SsIgcList* pOut);             // list the running IGCs
SsProcess*  sub_07762f0(Unk_SsManager* pMgr, StringId32 scriptId, void* a2, void* a3,
                        bool a4, StringId32 typeId, void* a6); // spawn a script process (typeId 0 = 0xc013a7cd)
bool        sub_0776800(Unk_SsManager* pMgr, SsInstance* pInst);           // instance selected?
void        sub_0776930(Unk_SsManager* pMgr);             // "Dump All Running Scripts to TTY"
void        sub_0777060(Unk_SsManager* pMgr);             // "Clear State Script Messages"
void        sub_0777840(Unk_SsManager* pMgr, StringId32 scriptId);         // kill all instances of a script
void        sub_0777980(Unk_SsManager* pMgr, void (*fn)(SsInstance*, void*), void* pData); // for each instance
bool        sub_0777ab0(Unk_SsManager* pMgr, U32 userId); // process selected?
void        sub_0777ac0(Unk_SsManager* pMgr, U32 userId, bool select);
void        sub_0777b20(Unk_SsManager* pMgr, U32 userId); // toggle selection
void        sub_0777b90(Unk_SsManager* pMgr, SsInstance* pInst, bool select);
void        sub_0777d50(Unk_SsManager* pMgr);             // deselect all
StateScript* sub_0775be0(Unk_SsManager* pMgr, StringId32 scriptId);        // LookupPointerOrDefault(id, NULL)
U32         sub_0775da0(Unk_SsManager* pMgr);             // returns g_163f638 (change counter [I])
bool        sub_07783f0(Unk_SsManager* pMgr);             // !byte +0x47
void        sub_0778400(Unk_SsManager* pMgr, bool b);     // byte +0x47 = !b

// ---- TU 765 definitions (recon-ss, TU 765 fork; ss-manager.cpp) ----
// Layout from the constructor 0x775480 (also inlined into the static initialiser
// 0x77a200) and from the users in ss-manager.cpp.  0x118 bytes.  Field names are
// placeholders except where an [N] tag gives the evidence.
struct Unk_SsManager
{
    Unk_SsManager();                    // 0x775480 (also resets the TU's file statics)

    U64   field_00;                     // +0x00 [V] 0
    U32   field_08;                     // +0x08 [V] 0
    U32   pad_0c;
    I32   field_10;                     // +0x10 [V] 0; log threshold while field_48 == 0 [I]
    I32   field_14;                     // +0x14 [V] -1
    I32   field_18;                     // +0x18 [V] 0; log threshold while field_48 != 0 [I]
    float field_1c;                     // +0x1c [V] 20.0f
    U32   field_20;                     // +0x20 [V] cleared when a new id enters the selection
    U32   field_24;                     // +0x24 [V] 0
    U8    field_28;                     // +0x28 [V] 1; on script reload walk instances (else track groups)
    U8    field_29;                     // +0x29 [V] mutes sub_0776dd0 and the text overlay
    U8    field_2a;                     // +0x2a [V] log without the selection test (sub_07764e0)
    U8    pad_2b[7];                    // +0x2b [V] 0
    U8    field_32;                     // +0x32 [V] copied to the text printer byte +0x4d
    U8    pad_33;
    U8    field_34;                     // +0x34 [V] append to "<dir>/igc-log.txt" (sub_0775820)
    U8    field_35;                     // +0x35 [V] with !field_36: call-stack dump looks up source files (TU 756)
    U8    field_36;                     // +0x36 [V] (TU 756 sub_0762be0)
    U8    pad_37;
    U8    field_38;                    // +0x38 [V] sub_0777170 calls sub_0a72f50 while set
    U8    field_39;                     // +0x39 [V] sub_0777170: one-shot sub_0a72f30
    U8    field_3a;                     // +0x3a [V] 0
    U8    field_3b;                     // +0x3b [V] 1
    U8    field_3c;                     // +0x3c [V] 1
    U8    field_3d;                     // +0x3d [V] 0; sub_0775cb0 calls sub_0bbdbc0 when set
    U8    field_3e;                     // +0x3e [V] 0
    U8    field_3f;                     // +0x3f [V] 0
    U8    field_40;                     // +0x40 [V] field_4c[0] != 0 last frame (sub_0777150)
    U8    field_41;                     // +0x41 [V] field_4c[1] != 0 last frame
    U8    field_42;                     // +0x42 [V] disables the audio region test (sub_07760c0)
    U8    pad_43[3];
    U8    field_46;                     // +0x46 [V] pending debug-menu request (sub_07771e0)
    U8    field_47;                     // +0x47 [V] cleared on instance spawn/destroy; sub_07783f0 = !field_47
    I32   field_48;                     // +0x48 [V] nesting counter (sub_0777130 / sub_0777140)
    U32   field_4c[2];                  // +0x4c [V] per-frame counters (sub_0777220)
    U32   pad_54;
    U64   field_58;                     // +0x58 [V] 0
    Unk_ProcessHandleRec* m_senderRec;  // +0x60 [V] process of the region-context sender (sub_0777230) [I]
    U32   m_senderPid;                  // +0x68 [V]
    U32   pad_6c;
    U32*  field_70;                     // +0x70 [V] freed (delete[]) by sub_07758f0; selection storage [I]
    U64   pad_78;
    StringIdSelection m_selection;      // +0x80 [V] selected process user ids
    Unk_SpinLock m_regionContextLock;   // +0xb0 [N 'm_regionContextLock.IsLocked()' in SetRegionContextSender]
    StringId32 m_regionContextSender;   // +0xd0 [V] returned by sub_07784e0 ($script::event-sender) [I name]
    U32   pad_d4;
    U64   m_observer[6];                // +0xd8 [V] script observer (vtable 0x14db550, key 0x6e1f9470);
                                        //        class Unk_SsManagerObserver in ss-manager.cpp
    U64   pad_108;
    U32   field_110;                    // +0x110 [V] 0
    U8    field_114;                    // +0x114 [V] 1
    U8    pad_115[3];
};
static_assert(__builtin_offsetof(Unk_SsManager, m_senderRec) == 0x60, "context handle");
static_assert(__builtin_offsetof(Unk_SsManager, m_selection) == 0x80, "selection");
static_assert(__builtin_offsetof(Unk_SsManager, m_regionContextSender) == 0xd0, "event sender");
static_assert(sizeof(Unk_SsManager) == 0x118, "manager stride");

// SsBroadcastFutureEvent: PersistentEvent that broadcasts its event to every
// state-script instance once the frame counter reaches the stored frame, then
// kills itself.  Type record g_1642ca8 ("SsBroadcastFutureEvent", parent
// "PersistentEvent", field60 0x10000), factory 0x7776d0, 0x500 bytes, vtable
// 0x14db5e0.  Spawned with type SID 0x99b6a347 by sub_0777740 / sub_0777800.
// [N: type-registration strings]  The fire frame lives in PersistentEvent::pad_4fc.
class SsBroadcastFutureEvent : public PersistentEvent
{
public:
    SsBroadcastFutureEvent();                                  // inlined into the factory
    virtual ~SsBroadcastFutureEvent();                         // D1 0x779650, D0 0x779690
    virtual I32  vf_60(Unk_ProcessSpawnInfo* pInfo);           // 0x7796d0 Init
    virtual void ProcessUpdate();                              // 0x779710 (slot +0x90)
};

// ScriptFailDelay: Process that waits 10 frames and then stops its action
// (notifies the waiting process) and kills itself.  Type record g_1642d38
// ("ScriptFailDelay", parent "Process", field60 0x158), factory 0x778f20, 0x100
// bytes, vtable 0x14db770.  Spawned by sub_0778f80.  [N: type-registration strings]
class ScriptFailDelay : public Process
{
public:
    ScriptFailDelay();                                         // inlined into the factory
    virtual ~ScriptFailDelay();                                // D1 0x779cb0, D0 0x779cc0
    virtual I32  vf_60(Unk_ProcessSpawnInfo* pInfo);           // 0x779ce0 Init
    virtual U32  vf_80();                                      // 0x779d50 returns 0
    virtual void ProcessUpdate();                              // 0x779d60 (slot +0x90)

    I32          m_startFrame;   // +0xc8 [V] frame counter at Init
    U32          pad_cc;
    Unk_SsAction* ActionPtr() { return (Unk_SsAction*)m_action; }
    U64          m_action[5];    // +0xd0 [V] Unk_SsAction (TU 760; sub_076e9c0 / sub_076ea40 / sub_076ec60)
    U64          pad_f8;
};

// Other TU 765 functions used outside the TU (signatures of ss-manager.cpp).
struct Unk_Vec4;
I64   sub_0775dc0(Unk_SsManager* pMgr, void* pRecord, const Unk_Vec4* pPosRadius); // add audio region (slot or -1)
void  sub_0775ee0(Unk_SsManager* pMgr, I64 slot);                                   // remove audio region
void  sub_0775cd0(Unk_SsManager* pMgr, I64 delta, uintptr_t lo, uintptr_t hi);      // relocate track-group processes
void  sub_07764e0(Unk_SsManager* pMgr, int level, const char* fmt, va_list args);
void  sub_0776dd0(Unk_SsManager* pMgr, const char* fmt, va_list args);
void  sub_0776d40(Unk_SsManager* pMgr, const char* fmt, ...);
void  sub_0777390(Unk_SsManager* pMgr, StringId32 msg, const Unk_BoxedValue* p0, const Unk_BoxedValue* p1,
                  const Unk_BoxedValue* p2, const Unk_BoxedValue* p3);              // broadcast now
void  sub_0777420(Unk_SsManager* pMgr, Unk_Event* pEvent);                         // broadcast (pMgr unused)
void  SetRegionContextSender(Unk_SsManager* pMgr, StringId32 sender);               // 0x778410 [N]
StringId32 sub_07784e0(Unk_SsManager* pMgr);                                        // m_regionContextSender
void  OnSpawnStateScript(Unk_SsManager* pMgr, SsInstance* pInst);                   // 0x7784f0 [N]
void  sub_0778670(Unk_SsManager* pMgr, SsInstance* pInst);                          // 'OnDestroyStateScript' (assert text)
void  sub_0778f80(const Unk_ProcessHandle* pWaiter, U32 arg);                       // spawn ScriptFailDelay
struct SsSourceFile;
SsSourceFile* sub_07787f0(Unk_SsManager* pMgr, const char* path);                   // source file lookup (stub: NULL)

// ---- TU 765 (end) ----

// ===========================================================================
// TU 761 state-script.cpp
// StateScript is compiled DC data (a script module value).  Its DC type id
// 0x45c51f9f is stored in the dword before the object ('ScriptManager::TypeOf(this)
// == StringId(0x45c51f9fU)' in the function 'StateScript', 0x76f3c0).  [N]
// ===========================================================================

// One event handler of a state, 0x38 bytes (stride 0x38 everywhere).
// m_kind indexes the 4-entry name table g_14db370 ('???' otherwise).        [V]
// Kinds used by the code: 0 (sub_076efe0), 1 (waits, sub_076f050),
// 2 = event handler matched on m_eventId (sub_076f0c0/sub_076f100),
// 3 (sub_076f270).                                                          [V]
struct Unk_SsTrackGroupDef;          // TU 764: 0x28-byte object at handler+0x10
struct Unk_SsHandlerDef
{
    I32  m_kind;                     // +0x00 [V]
    StringId32 m_eventId;            // +0x04 [V] compared with the event message id
    const void* m_pCondition;        // +0x08 [V] lambda evaluated by sub_0bbd9e0 before running (kind 2)
    // +0x10 0x28-byte track-group definition (type owned by TU 764; kept as raw
    // storage here so this header does not depend on its layout).
    U64  m_trackGroup[5];            // +0x10 [V] passed to sub_0772db0 / sub_07692f0
};

// One state, 0x10 bytes.                                                    [V]
struct Unk_SsStateDef
{
    StringId32        m_stateId;     // +0x00 [V] compared by sub_076f650
    I32               m_numHandlers; // +0x04 [V]
    Unk_SsHandlerDef* m_handlers;    // +0x08 [V]
};

struct StateScript
{
    StringId32       m_nameId;       // +0x00 [V] passed to sub_0775db0(&g_1642b90, id)
    U32              pad_04;
    struct Unk_SsVarTable* m_pVars;  // +0x08 [V] variable declarations (TU 757 sub_0763940 / sub_0766e10) (recon-ss TU 757)
    StringId32       m_initialStateId; // +0x10 [V] initial state (0: first state that is not the any-state 0x29ba234b) (TU 757 sub_0768760 / sub_0768e60)
    U32              pad_14;
    struct Unk_SsOptions*  m_pOptions; // +0x18 [V] options record; default = LookupPointerOrDefault(0x297cf18e) (TU 757)
    void*            field_20;       // +0x20 [V] = sub_0775db0(&g_1642b90, m_nameId) (StateScript fn)
    U16              m_flags;        // +0x28 [V] bit0 error (sub_076f550), bit1, bit2, bit3, bit4
    U8               pad_2a[6];
    Unk_SsStateDef*  m_states;       // +0x30 [V]
    I16              m_stateCount;   // +0x38 [V][N 'm_stateCount > 0 && m_stateCount < 1024']
    I16              field_3a;       // +0x3a [V] printed as "%-4d" (source line [I]) by the call-stack dump (TU 756)
    U8               pad_3c[4];
    const char*      field_40;       // +0x40 [V] source path: sub_095b760 / sub_07787f0 argument (TU 756) [I]
    const char*      m_pError;       // +0x48 [V] error text ('Unknown error.' when NULL)
    U32              field_50;       // +0x50 [V] get/set pair 0x76f5f0/0x76f600
};

// Handler kinds (index of the name tables g_14db350 {"start","end","event","update"}
// and g_14db370, which has "" for "event").                                [V]
enum
{
    kSsHandlerStart  = 0,   // run when the state is entered (sub_076efe0: own SsTrackGroupProcess)
    kSsHandlerEnd    = 1,   // run immediately when the state is left (sub_076f050)
    kSsHandlerEvent  = 2,   // run when m_eventId arrives (sub_076f100)
    kSsHandlerUpdate = 3,   // run immediately every update (sub_076f270)
};
// The track-group definition inside a handler (raw storage above).  INFERRED helper.
static inline Unk_SsTrackGroupDef* Unk_SsHandlerGroup(Unk_SsHandlerDef* h)
{
    return (Unk_SsTrackGroupDef*)h->m_trackGroup;
}
static inline const Unk_SsTrackGroupDef* Unk_SsHandlerGroup(const Unk_SsHandlerDef* h)
{
    return (const Unk_SsTrackGroupDef*)h->m_trackGroup;
}

// ---- TU 761 prototypes (definitions in state-script.cpp)
void        sub_076edd0(Unk_SsHandlerDef* h, const char* stateName);             // name the handler's group
const char* sub_076ee00(const Unk_SsHandlerDef* h);                              // kind name (g_14db370)
Unk_SsTrackGroupDef* sub_076ee20(Unk_SsHandlerDef* h);                           // handler's group
void        sub_076ee40(const Unk_SsHandlerDef* h, int indent);                  // debug dump
const char* sub_076eeb0(const Unk_SsHandlerDef* h);                              // kind name (g_14db350)
void        sub_076eee0(Unk_SsStateDef* st);                                     // name the groups of a state
StringId32  sub_076ef60(const Unk_SsStateDef* st);                               // m_stateId
Unk_SsHandlerDef* sub_076ef70(const Unk_SsStateDef* st, int i);                  // &m_handlers[i]
Unk_SsHandlerDef* sub_076ef80(const Unk_SsStateDef* st, I32 kind, StringId32 eventId); // find handler
void        sub_076efe0(const Unk_SsStateDef* st, SsInstance* pInst);            // run the "start" handler
void        sub_076f050(const Unk_SsStateDef* st, SsInstance* pInst);            // run the "end" handler
bool        sub_076f0c0(const Unk_SsStateDef* st, StringId32 eventId);           // has an "event" handler
void        sub_076f100(const Unk_SsStateDef* st, SsInstance* pInst, Unk_Event* pEvent); // run "event" handlers
void        sub_076f270(const Unk_SsStateDef* st, SsInstance* pInst);            // run the "update" handler
void        sub_076f2f0(const Unk_SsStateDef* st, int indent);                   // debug dump
void        sub_076f3c0(StateScript* pScript, const char* unused);               // 'StateScript' [N]; callers pass ""
void        sub_076f550(StateScript* pScript, const char* fmt, ...);             // set error flag bit 0 (fmt unused)
const char* sub_076f560(const StateScript* pScript);                             // error text or NULL
bool        sub_076f580(const StateScript* pScript);                             // no error
void        sub_076f590(StateScript* pScript, bool b);                           // flag bit 3
bool        sub_076f5b0(const StateScript* pScript);
void        sub_076f5c0(StateScript* pScript, bool b);                           // flag bit 4
bool        sub_076f5e0(const StateScript* pScript);
void        sub_076f5f0(StateScript* pScript, StringId32 id);                    // field_50
StringId32  sub_076f600(const StateScript* pScript);
StringId32  sub_076f610(const StateScript* pScript);                             // m_nameId
void        sub_076f620(StateScript* pScript);                                   // flag bit 1
void        sub_076f630(StateScript* pScript);                                   // flag bit 2
Unk_SsStateDef* sub_076f640(const StateScript* pScript, int i);                  // &m_states[i]
const Unk_SsStateDef* sub_076f650(const StateScript* pScript, StringId32 stateId);// find state
const Unk_SsHandlerDef* sub_076f690(const StateScript* pScript, const Unk_SsTrackGroupDef* pGroup); // handler owning a group
bool        sub_076f750(const StateScript* pScript, StringId32 eventId);         // some state has an "event" handler
bool        sub_076f7c0(const StateScript* pScript, StringId32 eventId);         // id in m_pOptions->m_pEventList
void        sub_076f800(const StateScript* pScript, int indent);                 // debug dump

// ---- TU 761 (end) ----

// ===========================================================================
// TU 757 ss-instance.cpp
// SsInstance: one running state script (name: ss-instance.cpp, 'CollectSsInstances',
// 's_priv.m_numSsInstances', 'pScriptInst == this' [N medium]).  Embedded as a member
// in SsProcess (+0xc8) and in other game processes (AutoTurretBrain, 0x7debb0 ...).
// Vtable group 0x14db198 (slots 0x14db1a8: vf_00 0x769f70, vf_08 0x763f20); no
// virtual destructor.  Constructor 0x7634b0, destructor 0x7635a0 (vptr store only).
// ===========================================================================

// Cached pointer to a script-module symbol (ndlib/script/script-manager.h: the
// refresh 0x2e8f0 is the function 'reset' of that header [N]; class name UNRESOLVED).
// 0x18 bytes.  The pointer is re-looked-up when the module was reloaded.     [V]
struct Unk_ScriptModuleInfo;
struct Unk_ScriptPointer
{
    void*                 m_ptr;        // +0x00 [V] cached value ('pVal' in reset [N])
    I32                   m_loadCount;  // +0x08 [V] module info m_loadCount (+0x58) at lookup; -1 = none
    StringId32            m_id;         // +0x0c [V] symbol id (0 = none)
    Unk_ScriptModuleInfo* m_pInfo;      // +0x10 [V] module info (sub_0bbed80(id, 1) when NULL)
};
void sub_002e8f0(Unk_ScriptPointer* p);   // 0x2e8f0 (TU 16 copy) reset: look the symbol up again [N 'reset']
// Inlined accessor (identical code everywhere: 0x763bc0, inlined in 0x766e10 ...).  INFERRED helper.
static inline void* Unk_ScriptPointerGet(Unk_ScriptPointer* p)
{
    if (p->m_id == 0)
        p->m_ptr = NULL;
    else if (p->m_pInfo == NULL || p->m_loadCount != *(const I32*)((const U8*)p->m_pInfo + 0x58))
        sub_002e8f0(p);
    return p->m_ptr;
}

// Script variable declaration (StateScript::m_pVars entries, 0x18 bytes).   [V]
struct Unk_SsVarDecl
{
    StringId32  m_name;       // +0x00 [V]
    StringId32  m_type;       // +0x04 [V] type id (0x8b4e76ff bool, 0xc7cb275c int, ...)
    I16         m_offset;     // +0x08 [V] byte offset in SsInstance::m_pVarData
    U8          m_flags;      // +0x0a [V] bit 0: instance variable (stored in m_pVarData)
    U8          pad_0b[5];
    const void* m_pDefault;   // +0x10 [V] default value (type-dependent), may be NULL
};
struct Unk_SsVarTable
{
    U32            m_dataSize;   // +0x00 [V] bytes of variable storage (sub_0c810b0(size, 16))
    U32            m_count;      // +0x04 [V]
    Unk_SsVarDecl* m_entries;    // +0x08 [V]
};
// Id list at Unk_SsOptions+0x18 (0x768ef0).                                [V]
struct Unk_SsIdList
{
    U32               m_count;   // +0x00 [V]
    U32               pad_04;
    const StringId32* m_ids;     // +0x08 [V] 0xcde4b742 = the game interface's slot +0x60 process [I]
};
// StateScript::m_pOptions (0x297cf18e default symbol).  Only members read here.
struct Unk_SsOptions
{
    const char* m_menuGroup;  // +0x00 [V] ss-menu.cpp: submenu (group) name; NULL = ungrouped (added by TU 758 work)
    bool  m_spawnable;    // +0x08 [V] ss-menu.cpp: listed in "Manually Spawn State Script" [I] (TU 758 work)
    U8    pad_09[3];
    U8    m_flags;        // +0x0c [V] bit 0 -> SsInstance flag 0x10 (use the second clock); bit 6: stop when an
                          //       enter-handler group ends (0x769820); bit 7 -> SsProcess Process flag 0x800000 (0x7699b0)
    U8    pad_0d[7];
    float field_14;       // +0x14 [V] radius/distance passed to sub_0775dc0 (when > 0)
    const struct Unk_SsIdList* m_pRequired; // +0x18 [V] object ids that must exist before the initial 'go' (0x768ef0)
    const struct Unk_SsIdList* m_pEventList; // +0x20 [V] event ids searched by sub_076f7c0 (TU 761) [I role]
    U8    pad_28[4];
    U32   m_numWatches;   // +0x2c [V] capacity of SsInstance::m_pWatches
};

// Entry of the map-array at SsInstance+0x58 (corelib/containers/map-array.h,
// assert 'm_capacity >= other.m_count' in 'Copy' [N]).  0x18 bytes.        [V]
struct Unk_SsWatch
{
    StringId32 m_key;        // +0x00 [V]
    U32        pad_04;
    U64        m_value;      // +0x08 [V]
    U32        field_10;     // +0x10
    U32        field_14;     // +0x14 [V] zeroed with m_value
};
struct Unk_SsWatchArray
{
    Unk_SsWatch* m_entries;   // +0x00 [V]
    U64          m_capacity;  // +0x08 [V]
    U64          m_count;     // +0x10 [V]
};

// One of the eight 0x28-byte watch slots at SsInstance+0x80 (AddWatchInt /
// AddWatchEvent add them; the variable setters 0x766220 / 0x766840 fire and remove
// kind-1 slots).  +0x10..+0x27 has the Unk_SsSignalId layout (the signal raised). [V]
struct Unk_SsInstSlot
{
    U32         m_kind;     // +0x00 [V] 1 variable == value (AddWatchInt), 2 event (AddWatchEvent); serialised
    StringId32  m_key;      // +0x04 [V] variable name / event id; serialised
    U64         m_value;    // +0x08 [V] value (kind 1: 32-bit) / event argument (kind 2); low 32 bits serialised
    const char* m_name;     // +0x10 [V] "<unknown>" after Deserialize
    StringId32  m_sid;      // +0x18 [V] serialised (sub_0be8610(sid, "%08x" of m_index) when m_indexed)
    U32         m_index;    // +0x1c [V]
    bool        m_indexed;  // +0x20 [V]
    U8          pad_21[7];
};

class SsInstance
{
public:
    SsInstance();                                        // 0x7634b0
    ~SsInstance();                                       // 0x7635a0 (non-virtual; vptr store only)
    virtual Unk_SsWatchArray* vf_00();                   // 0x769f70 returns m_pWatches
    virtual bool vf_08(const Unk_SsOptions* pOptions);   // 0x763f20 apply options, ask the owner (slot +0x360) [V]

    Unk_ScriptPointer     m_script;       // +0x08 [V] StateScript (value of symbol m_script.m_id)
    StringId32            field_20;       // +0x20 [V] script id (Init arg)
    StringId32            m_stateId;      // +0x24 [V] current state ('go' 0x764980 compares/sets it)
    Unk_ProcessHandleRec* m_pOwnerRec;    // +0x28 [V] owner process handle record
    U32                   m_ownerPid;     // +0x30 [V] owner unique id (Process+0x8c)
    U32                   pad_34;
    I64                   field_38;       // +0x38 [V] -1; = sub_0775dc0(&g_1642b90, rec, {pos, radius}) (radius default g_15205d0,
                                          //        the audio-prefetch radius per ss-menu.cpp [I]); dropped by sub_0775ee0
    U32                   field_40;       // +0x40 [V] clock frame at init (sub_0763b90 clock +0x10)
    U32                   field_44;       // +0x44 [V] clock frame at the last state change
    class EntitySpawner*  m_pSpawner;     // +0x48 [V] spawn info +0x58 (unk/level.h EntitySpawner; tags at +0x68)
    struct Unk_Region*    m_pRegion;      // +0x50 [V] spawn info +0x78: region (gamelib/region/region.cpp
                                          //        tag getters 0x805ff0.. ; +0x20 level) [I]
    Unk_SsWatchArray*     m_pWatches;     // +0x58 [V] map-array (vf_00)
    U8*                   m_pVarData;     // +0x60 [V] instance variable storage (16-aligned)
    U32                   m_contextId;    // +0x68 [V] contextual entity/process id (0x769700 / 0x769750); serialised
    U32                   m_contextKind;  // +0x6c [V] 0 none, 1 entity (0x769700), 2 process (0x769750); serialised (low byte)
    const char*           field_70;       // +0x70 [V] reason text for the next stop ("Changed State"); sub_07643b0 sets once
    U32                   m_numSlots;     // +0x78 [V] used entries of m_slots
    U32                   pad_7c;
    Unk_SsInstSlot        m_slots[8];     // +0x80 [V]
    U32                   m_flags;        // +0x1c0 [V] 0x1 vars initialised, 0x2, 0x10 second clock,
                                          //        0x40 StateScript+0x50 != 0 (cleared when that event arrives, 0x768160)
                                          //        0x1 also: variables being initialised (watches suppressed); 0x2 script
                                          //        missing/error or stopped; 0x4 (0x768600); 0x8 / 0x20 contextual flags;
                                          //        0x80 state changed
    U32                   pad_1c4;
};

// SsProcess: Process with an embedded SsInstance.  Type record "SsProcess" (parent
// "Process"), factory 0x769dd0, 0x2a0 bytes, vtable 0x14db1b8 (slots from 0x14db1c8).
// [N: type-registration strings]
class SsProcess : public Process
{
public:
    SsProcess() {}
    virtual ~SsProcess();                                          // 0x769f80 (D2/D1) / 0x769fb0 (D0)
    virtual void vf_10(I64 delta, uintptr_t lo, uintptr_t hi);     // 0x769b40
    virtual I32  vf_60(Unk_ProcessSpawnInfo* pInfo);               // 0x7698c0 Init
    // vf_68 / vf_118 / vf_140 take an argument [V: rsi used]; the Process base declarations
    // were fixed in Phase 3d (recon-obj), so these now override.
    virtual I32  vf_68(Unk_ProcessSpawnInfo* pInfo);               // 0x7699b0 Init (SsInstance Init + initial go)
    virtual void vf_78(Unk_Event* pEvent);                         // 0x769c00
    virtual U32  vf_80();                                          // 0x769ff0
    virtual void vf_98();                                          // 0x769f40
    virtual void vf_c0(Unk_Event* pEvent, bool a2);                // 0x769bb0
    virtual void vf_118(void* pStream);                            // 0x769f50 serialise m_inst (Unk_BitStream)
    virtual void vf_120(void* pStream);                            // 0x769f60
    virtual U64  vf_138();                                         // 0x769db0 returns m_inst.m_pSpawner
    virtual void vf_140(class EntitySpawner* pSpawner);            // 0x769dc0 set m_inst.m_pSpawner
    virtual void vf_158();                                         // 0x769d80
    virtual void vf_168(const char* pMessage);                     // 0x769cc0

    SsInstance m_inst;      // +0xc8 [V]
    U8         pad_290[0x10];
};

// ---- TU 757 prototypes used by other TUs (signatures provisional, see ss-instance.cpp)
StateScript* sub_0763bc0(SsInstance* pInst);         // current StateScript (refresh m_script) [V]
void*        sub_0763700(SsInstance* pInst);         // level of the spawner (or field_50+0x20)

// Prototypes added by the TU 762/764 work (types from the call sites):
struct Unk_SsSignalId;
float GetNetTimeSeconds(SsInstance* pInst);                      // 0x764d20 [N] (used when m_flags & 0x10)
void  sub_0769820(SsInstance* pInst, Unk_SsGroupInstance* pGroup); // group ran to completion
const char* sub_07643c0(SsInstance* pInst);                      // field_70 (pending stop reason) [V: mov rax,[rdi+0x70]] (type fixed by TU 757)
bool  sub_0766130(SsInstance* pInst, StringId32 name, I32* pOut);  // read int variable
bool  sub_0766750(SsInstance* pInst, StringId32 name, bool* pOut); // read boolean variable
bool  AddWatchInt(SsInstance* pInst, StringId32 name, I32 value, const Unk_SsSignalId* pSignal);       // 0x767cd0 [N]
bool  AddWatchEvent(SsInstance* pInst, StringId32 eventId, U64 arg, const Unk_SsSignalId* pSignal);    // 0x767ec0 [N] (arg 64-bit: stored/compared as a qword; TU 757)

// ---- TU 757 (end) ----

// ===========================================================================
// TU 756 ss-context.cpp
// SsContext: the state-script execution context of one job (thread of work): a
// stack of up to kMaxStackDepth (16) frames {script instance, group, track,
// event}.  Names from assert text in ss-context.cpp: 'CreateSsContextForJobId',
// 'm_contextStack[curStackIndex].m_pGroupInst', 'm_curStackIndex < kMaxStackDepth',
// '!m_contextHash.IsFull()' [N].  The contexts live in a corelib hash table keyed
// by job id (g_163b120); a job without one gets the default context g_163ae10.
// ===========================================================================

struct Unk_SsContextFrame              // 0x30 bytes
{
    SsInstance*           m_pScriptInst;   // +0x00 [V][N 'm_pScriptInst' via ScriptInstance/m_apScriptInst usage] [I]
    Unk_SsGroupInstance*  m_pGroupInst;    // +0x08 [V][N 'm_contextStack[curStackIndex].m_pGroupInst']
    Unk_SsTrackInstance*  m_pTrackInst;    // +0x10 [V][N 'm_contextStack[curStackIndex].m_pTrackInst']
    const Unk_Event*      m_pEvent;        // +0x18 [V] triggering event (BeginExec arg 6)
    Unk_ProcessHandleRec* m_pEventProcRec; // +0x20 [V] handle of the process holding the event (BeginExec arg 5)
    U32                   m_eventProcPid;  // +0x28 [V]
    U32                   pad_2c;
};

struct SsContext                       // 0x308 bytes
{
    enum { kMaxStackDepth = 16 };      // [N] (0x10 in the bounds checks)
    Unk_SsContextFrame m_contextStack[kMaxStackDepth]; // +0x000 [V][N]
    I32                m_curStackIndex;// +0x300 [V][N] -1 = empty
    I32                m_refCount;     // +0x304 [V] Create/Delete nesting per job [I]

    SsContext();                       // 0x761e80 (inlined into the static initialiser 0x763450)
};

// Prototypes (definitions in src/shared/gamelib/state-script/ss-context.cpp).
// Getters take a stack index; a negative index means the current frame.
SsInstance*          ScriptInstance(SsContext* pCtx, int depth);   // 0x762210 [N] asserts a frame exists
Unk_SsGroupInstance* GroupInstance(SsContext* pCtx, int depth);    // 0x7622f0 [N]
// The next two are declared exactly as in unk/gamelib-script.h (which includes this
// header): sub_0762610 really returns the Unk_SsTrackInstance* of the frame.
void*                sub_0762610(SsContext* pCtx, int depth);      // 'GetTrackInstance' [N]; NULL when none
Unk_Event*           GetEvent(SsContext* pCtx, int depth);         // 0x7626c0 [N]
Process*             sub_07627f0(SsContext* pCtx, int depth);      // owner object of the current script
StringId32           sub_07628b0(SsContext* pCtx, int depth);      // user id of sub_0774bd0()
const char*          GetScriptName(SsContext* pCtx, int depth);    // 0x762990 [N] ("" in this build)
const char*          GetGroupName(SsContext* pCtx, int depth);     // 0x762a60 [N]
const char*          GetTrackName(SsContext* pCtx, int depth);     // 0x762b20 [N]
int                  sub_0762be0(SsContext* pCtx, char* buf, U32 size); // call-stack text, returns length
void                 sub_0762080(SsContext* pCtx);                 // print the call stack (output compiled out)
bool                 sub_0761d60();                                // HasSsContextForJobId(active job)

// Prototypes added by the TU 762/764 work (signatures from the call sites; the
// owner may refine parameter names, keep the types):
void       sub_07618f0();                     // CreateSsContextForJobId(&g_163b120, GetActiveJobId())
void       sub_0761a70();                     // DeleteSsContextForJobId(&g_163b120, GetActiveJobId())
SsContext* sub_0761c10();                     // context of the active job (sub_0761c30)
SsContext* sub_0761d40();                     // same body as sub_0761c10
SsInstance*          sub_07624b0(SsContext* pCtx, int depth);   // script instance (-1 = top)
Unk_SsGroupInstance* sub_0762560(SsContext* pCtx, int depth);   // group instance (-1 = top)
Unk_SsTrackInstance* TrackInstance(SsContext* pCtx, int depth); // 0x7623d0 [N __FUNCTION__]
// Push an execution frame: (ctx, script instance, group, track, process of the
// triggering event, triggering event).                                    [V][I]
void BeginExec(SsContext* pCtx, SsInstance* pInst, Unk_SsGroupInstance* pGroup,
               Unk_SsTrackInstance* pTrack, Process* pEventProcess, const Unk_Event* pEvent); // 0x761ea0 [N]
void EndExec(SsContext* pCtx);                                   // 0x762110 [N]

// ---- TU 756 (end) ----

// ===========================================================================
// TU 760 ss-action.cpp
// ===========================================================================

// A script action: something a process does on behalf of a waiting script, which
// sends the waiter an event when it ends.  Assert texts 'm_bInited' / '!m_bStarted'
// (function 'Start') and 'eventId != INVALID_STRING_ID' ('Notify') in ss-action.cpp
// [N members]; type name UNRESOLVED.  0x28 bytes, copied by value by 0x76ec60.
// First definition added by the TU 764 work; completed by TU 760.          [V]
struct Unk_SsAction
{
    Unk_ProcessHandleRec* m_pProcessRec;  // +0x00 [V] process doing the action (event sender)
    U32                   m_processId;    // +0x08 [V]
    U32                   pad_0c;
    Unk_ProcessHandleRec* m_pWaiterRec;   // +0x10 [V] process to notify (event target) [I]
    U32                   m_waiterPid;    // +0x18 [V]
    U32                   pad_1c;
    U32                   m_arg;          // +0x20 [V] 0xffffffff; sent as event parameter 0 (BoxedValue type 3)
    struct {
        U32 m_bInited   : 1;              // +0x24 bit 0 [N 'm_bInited']
        U32 m_bStarted  : 1;              //       bit 1 [N '!m_bStarted']
        U32 m_bNotified : 1;              //       bit 2 set by Notify [I]
        U32 m_bQuiet    : 1;              //       bit 3 = !arg of sub_076ea00; no notify on stop/cancel [I]
    } m_flags;                            // +0x24 cleared as a whole dword (0x76e9f0)
};
void sub_076e9c0(Unk_SsAction* pAction);   // constructor
void sub_076ec60(Unk_SsAction* pAction);   // cancel: clear flags, notify 0x5ff6cfa9 if started and not quiet
void sub_076ea20(Unk_SsAction* pAction, Unk_ProcessHandleRec* pWaitRec, U32 waitPid, U32 arg); // init only
void sub_076ea60(Unk_SsAction* pAction);   // 'Start' [N assert function name]
void sub_076ec50(Unk_SsAction* pAction);   // Notify(0x5ff6cfa9)
// Prototypes added by the TU 755/763 work (signatures from those call sites; the
// owner of TU 760 may refine).  Flags byte at +0x24 (inside field_20): bit0/bit1
// set by sub_076ea40, bit3 = !arg of sub_076ea00 [V].
void sub_076e9f0(Unk_SsAction* pAction);                                   // [I] finish (TU 763 calls it at animation end)
void sub_076ea00(Unk_SsAction* pAction, bool b);                           // flags bit3 = !b
void sub_076ea40(Unk_SsAction* pAction, Unk_ProcessHandleRec* pWaitRec, U32 waitPid, U32 a3); // start
void sub_076ed10(Unk_SsAction* pAction, StringId32 msg);                   // stop: notify the waiter if started, clear flags
void Notify(Unk_SsAction* pAction, StringId32 msg);                        // 0x76eaf0 (DB name)

// ---- TU 760 (end) ----

// ===========================================================================
// TU 759 (no path)
// Script signals of a track group (object embedded at SsTrackGroupProcess+0x140,
// constructor sub_076d5a0).  Role from the log text "Signal '%s' will be raised
// at %g sec" and the callers $script::signal / signal-remote / signal-raised? /
// forget-signal / wait-frames.  All type names are placeholders.        [V][I]
// ===========================================================================

// Signal id, 0x18 bytes.  Passed by value (memory class) and returned via sret.
// The effective string id is m_sid, or with m_hasIndex the id extended by the
// 8-digit hex text of m_index (sub_0be8610(m_sid, "%08x", false)).         [V]
struct Unk_SsSignalId
{
    const char* m_name;     // +0x00 [V] debug name ("<unknown>" for lookup keys)
    StringId32  m_sid;      // +0x08 [V]
    U32         m_index;    // +0x0c [V]
    bool        m_hasIndex; // +0x10 [V]
    U8          pad_11[7];

    // Zeroes name/sid/index/hasIndex: the only fields the owner's constructor
    // and the guarded static at g_163b260 initialise.                     [V][I]
    Unk_SsSignalId() : m_name(NULL), m_sid(0), m_index(0), m_hasIndex(false) {}
    // Named id without an index: four scalar stores in field order (state script
    // natives signal / forget-signal / wait-for, TU 2438).                  [V]
    Unk_SsSignalId(const char* name, StringId32 sid) : m_name(name), m_sid(sid), m_index(0), m_hasIndex(false) {}
};

// Scheduled signal (heap entry), 0x28 bytes.  Min-heap on (m_time, m_seq). [V]
struct Unk_SsPendingSignal
{
    Unk_SsSignalId m_id;    // +0x00
    float       m_time;     // +0x18 [V] seconds (compared with the caller's "now")
    U32         m_seq;      // +0x1c [V] insertion order, tie-breaker
    I32         m_kind;     // +0x20 [V] 0: also added to m_raised when it fires; 1: log channel bit 0
    U32         pad_24;
};

// Set of signal ids, at most 16 (linear search sub_076e080).           [V]
struct Unk_SsSignalSet
{
    U32            m_count;      // +0x00
    U32            pad_04;
    Unk_SsSignalId m_ids[16];    // +0x08
};

struct Unk_SsSignals                 // 0x5c0 bytes
{
    Unk_SsPendingSignal m_pending[16];   // +0x000 heap                          [V]
    U32             m_numPending;        // +0x280 [V]
    U32             pad_284;
    Unk_SsSignalSet m_raised;            // +0x288 [V] queried by sub_076de00, cleared by sub_076e180, removed by sub_076df80 [I name]
    Unk_SsSignalSet m_raisedOnce;        // +0x410 [V] queried by sub_076dec0, every fired signal; cleared by sub_076e200 [I name]
    U32             m_nextSeq;           // +0x598 [V]
    U32             m_nextIndex;         // +0x59c [V] unique index for generated signal ids
    volatile I64    m_lock;              // +0x5a0 [V] spin lock (Unk_SpinLock layout, unk/memory.h)
    U64             pad_5a8;
    U64             m_lockField10;       // +0x5b0 [V] zeroed by the constructor (Unk_SpinLock::field_10)
    U64             pad_5b8;

    Unk_SsSignals();                                       // 0x76d5a0
    void operator=(const Unk_SsSignals& other);            // 0x76d8b0 [V] no return value, lock not copied
};

// TU 759 functions (definitions in src/unsorted/tu_0759.cpp).  `now` is seconds.
void sub_076d9e0(Unk_SsSignals* p, I32 kind, float time, Unk_SsSignalId id);        // schedule (log + heap push)
Unk_SsSignalId sub_076dc60(Unk_SsSignals* p, const char* name, StringId32 sid);    // id with a fresh unique index
Unk_SsSignalId sub_076dd10(Unk_SsSignals* p);                                      // "@~timer" (SID 0xfbe5e117) id, fresh index
Unk_SsSignalId sub_076ddd0(const void* pTrack);   // "@~done" (SID 0x111b579e) id, index = (I16)*(pTrack+0x18)+4
bool sub_076de00(Unk_SsSignals* p, StringId32 sid);                                // sid in m_raised (no index)
bool sub_076dec0(Unk_SsSignals* p, StringId32 sid);                                // sid in m_raisedOnce
void sub_076df80(Unk_SsSignals* p, Unk_SsSignalId id);                             // remove from m_raised
Unk_SsSignalId* sub_076e080(Unk_SsSignalSet* set, const Unk_SsSignalId* key);       // find, or &m_ids[m_count]
void sub_076e180(Unk_SsSignals* p);                                                // clear m_raised
void sub_076e200(Unk_SsSignals* p);                                                // clear m_raisedOnce, m_nextSeq
bool sub_076e290(Unk_SsSignals* p, float now, Unk_SsPendingSignal* pOut);          // peek (locked): due?
bool sub_076e3a0(Unk_SsSignals* p, float now, Unk_SsPendingSignal* pOut);          // peek (unlocked)
bool sub_076e450(Unk_SsSignals* p, float now, Unk_SsSignalId* pOut);               // pop the next due signal
void sub_076e6d0(Unk_SsSignals* p, U32 index);                                     // heap sift-down
void sub_076d8a0(Unk_SsSignals* p);   // 1-byte body (ret); called last by the group shutdown 0x7739e0 (prototype added by TU 764 work)

// ---- TU 759 (end) ----

// ===========================================================================
// TU 762 ss-track.cpp
// ===========================================================================

// Track instance: one (on ...) track of a running track group.  0x50 bytes; the
// group allocates them with new[] (cookie = count, constructor 0x76f990).  A track
// steps through the lambdas of its Unk_SsTrackDef; each lambda runs as a resumable
// script continuation and may yield by waiting on a signal.             [V][I]
struct Unk_ScriptLambda;          // unk/script.h
struct Unk_ScriptStackFrame;      // unk/script.h

// Lambda reference of a track definition (DC data), 0x10 bytes.           [V]
struct Unk_SsLambdaRef
{
    const Unk_ScriptLambda* m_pLambda;  // +0x00 [V] run by sub_0bbd5d0 / matched on reload
    U32                     field_08;   // +0x08 [V] (sub_0772e00 returns it for the first lambda) [I line?]
    U32                     pad_0c;
};
// Track definition (DC data), 0x10 bytes.                                  [V]
struct Unk_SsTrackDef
{
    StringId32       m_id;          // +0x00 [V] track id (sub_0772e40, sub_0770000)
    I16              field_04;      // +0x04
    I16              m_numLambdas;  // +0x06 [V]
    Unk_SsLambdaRef* m_lambdas;     // +0x08 [V]
};

// {frame, status} pair of ndlib/script (layout-identical to Unk_ScriptContinuation in
// src/shared/ndlib/script/script-manager.cpp, which does not include this header). [V]
struct Unk_ScriptContinuation
{
    Unk_ScriptStackFrame* m_pFrame;   // +0x00
    uint32_t              m_status;   // +0x08
};

// Intrusive ring link (sentinels in Unk_SsGroupInstance +0x678 / +0x688).  [V]
struct Unk_SsTrackLink
{
    Unk_SsTrackLink* m_next;   // +0x00
    Unk_SsTrackLink* m_prev;   // +0x08
};

struct Unk_SsTrackInstance : public Unk_SsTrackLink
{
    const Unk_SsTrackGroupDef* m_pGroupDef;   // +0x10 [V]
    const Unk_SsTrackDef*      m_pTrackDef;   // +0x18 [V]
    I32                        m_pc;          // +0x20 [V] current lambda; -2 idle, < 0 not running
    I32                        m_foreachInGroupNesting; // +0x24 [N 'm_foreachInGroupNesting > 0']
    Unk_SsSignalId             m_waitSignal;  // +0x28 [V] signal waited on ("Waiting on signal '%s'")
    Unk_ScriptContinuation     m_cont;        // +0x40 [V] running lambda (m_status = -1 by sub_07700b0)

    Unk_SsTrackInstance();                    // 0x76f990
};

// TU 762 functions (definitions in src/shared/gamelib/state-script/ss-track.cpp).
void sub_076f8e0(const Unk_SsTrackDef* p, int indent);                       // debug dump of a track definition
void sub_076f9e0(Unk_SsTrackInstance* p, const Unk_SsTrackGroupDef* pGroupDef, const Unk_SsTrackDef* pTrackDef);
void sub_076fa00(Unk_SsTrackInstance* p, const StateScript* pOldScript, const StateScript* pNewScript,
                 const Unk_SsTrackGroupDef* pNewDef, const void* pNewModule);   // rebind after reload
void sub_076fe70(Unk_SsTrackInstance* p, I64 delta, uintptr_t lo, uintptr_t hi); // relocate
bool sub_076fee0(const Unk_SsTrackInstance* p, Unk_SsSignalId id);             // waiting on `id`
bool sub_076ff80(const Unk_SsTrackInstance* p);                                // running (m_pc >= 0)
bool sub_076ff90(const Unk_SsTrackInstance* p);                                // running and not waiting
const char* sub_076fff0(const Unk_SsTrackInstance* p);                         // "<unknown>"
StringId32 sub_0770000(const Unk_SsTrackInstance* p);                          // track id
I32  sub_0770010(const Unk_SsTrackInstance* p, bool raw);                      // current lambda index
void sub_0770050(Unk_SsTrackInstance* p, Unk_SsGroupInstance* pGroup);         // start ("Running")
void sub_07700b0(Unk_SsTrackInstance* p);                                      // m_cont.m_status = -1
void sub_07700c0(Unk_SsTrackInstance* p, Unk_SsGroupInstance* pGroup);         // stop
void sub_0770160(Unk_SsTrackInstance* p, Unk_SsGroupInstance* pGroup);         // stop (identical copy)
void sub_0770200(Unk_SsTrackInstance* p, Unk_SsGroupInstance* pGroup, Unk_SsSignalId id); // wait on a signal
void sub_07703b0(Unk_SsTrackInstance* p, Unk_SsGroupInstance* pGroup);         // wait one frame
bool sub_0770440(Unk_SsTrackInstance* p, StringId32 eventId, U32 arg, SsInstance* pInst, Unk_SsGroupInstance* pGroup);
bool sub_07704a0(Unk_SsTrackInstance* p, StringId32 name, I32 value, SsInstance* pInst, Unk_SsGroupInstance* pGroup);
bool sub_0770540(Unk_SsTrackInstance* p, StringId32 name, bool value, SsInstance* pInst, Unk_SsGroupInstance* pGroup);
void sub_0770600(Unk_SsTrackInstance* p, Unk_SsGroupInstance* pGroup);         // wake up
void sub_0770700(Unk_SsTrackInstance* p, Unk_SsGroupInstance* pGroup, float time); // run lambdas
void sub_0770980(Unk_SsTrackInstance* p);                                      // ++m_foreachInGroupNesting
void EndForeachInGroup(Unk_SsTrackInstance* p);                                // 0x770990 [N]

// ---- TU 762 (end) ----

// ===========================================================================
// TU 764 ss-track-group.cpp
// ===========================================================================

// Track group definition (DC data): the (on ...) block of a state handler, stored at
// Unk_SsHandlerDef+0x10.  0x28 bytes.                                       [V]
struct Unk_SsTrackGroupDef
{
    U16             field_00;      // +0x00
    I16             m_numTracks;   // +0x02 [V] at most 0x40 ('SsTrackGroup::kMaxTrackCount' [N])
    U32             pad_04;
    Unk_SsTrackDef* m_tracks;      // +0x08 [V]
    const char*     m_name;        // +0x10 [V] printed in messages / profiling
    const char*     m_stateName;   // +0x18 [V] set by sub_0772dc0; SID matched against StateScript states
    const char*     m_onName;      // +0x20 [V] set by sub_0772dc0; handler kind name / event name
};

// Arguments of SsTrackGroupProcess::Init (spawn info +0x28), built by sub_0774e30. [V]
struct Unk_SsTrackGroupInit
{
    Unk_ScriptPointer          m_script;  // +0x00 [V] StateScript the group belongs to
    const Unk_SsTrackGroupDef* m_pDef;    // +0x18 [V]
    const Unk_Event*           m_pEvent;  // +0x20 [V] triggering event (copied into a PersistentEvent)
};

// Running track group (name of the class UNRESOLVED; 'SsTrackGroup::kMaxTrackCount'
// suggests SsTrackGroup).  Embedded in SsTrackGroupProcess (+0xd0) or on the stack
// for immediate-mode groups (sub_076f050).  0x6a0 bytes.                   [V]
struct Unk_SsGroupInstance
{
    Unk_ProcessHandleRec*  m_pOwnerRec;     // +0x000 [V] owning process (handle record)
    U32                    m_ownerPid;      // +0x008 [V]
    U32                    pad_00c;
    Unk_ScriptPointer      m_script;        // +0x010 [V] StateScript (module locked while running)
    I32                    m_startTime;     // +0x028 [V] clock ticks (1/300 s) at start
    U32                    pad_02c;
    SsInstance*            m_pInst;         // +0x030 [V] immediate-mode script instance, else NULL
    Unk_SsAction           m_action;        // +0x038 [V]
    const Unk_SsTrackGroupDef* m_pDef;      // +0x060 [V]
    U64                    pad_068;
    Unk_SsSignals          m_signals;       // +0x070 [V]
    const Unk_Event*       m_pEvent;        // +0x630 [V] triggering event (BeginExec arg 6)
    Unk_ProcessHandleRec*  m_pEventProcRec; // +0x638 [V] PersistentEvent holding the event; killed at shutdown
    U32                    m_eventProcId;   // +0x640 [V]
    U32                    pad_644;
    Unk_BoxedValue         m_returnValue;   // +0x648 [V] set by the event-return natives (flag bit 1)
    const char*            m_pEndReason;    // +0x658 [V] "Ran to Completion", "No Script Instance", ...
    U32                    m_flags;         // +0x660 [V] 1 shut down, 2 return value set, 4 module unlocked
    U32                    m_numTracks;     // +0x664 [V]
    U32                    m_numRunning;    // +0x668 [V] tracks with m_pc >= 0 in the running ring
    U32                    pad_66c;
    Unk_SsTrackInstance*   m_tracks;        // +0x670 [V] new[] array
    Unk_SsTrackLink        m_running;       // +0x678 [V] ring of runnable tracks
    Unk_SsTrackLink        m_waiting;       // +0x688 [V] ring of tracks waiting on a signal
    const StateScript*     m_pOldScript;    // +0x698 [V] script before a reload (sub_0773db0 / sub_0773f30)

    Unk_SsGroupInstance();                  // 0x772f50
};

// SsTrackGroupProcess: process that runs one track group.  Type record g_163b2d8
// "SsTrackGroupProcess" (parent "Process", field60 0x1f80), factory 0x7752d0,
// 0x780 bytes, vtable 0x14db3c0.  Type id 0xb80f53f8 = SID("SsTrackGroupProcess")
// ('ownerProcess.IsType(StringId(0xb80f53f8U))').  [N: type-registration strings]
class SsTrackGroupProcess : public Process
{
public:
    SsTrackGroupProcess();                                          // 0x774d20 (inlined in the factory)
    virtual ~SsTrackGroupProcess();                                 // D1 0x775160, D0 0x7751a0
    virtual void vf_10(I64 delta, uintptr_t lo, uintptr_t hi);      // 0x774fb0 relocate
    virtual I32  vf_60(Unk_ProcessSpawnInfo* pInfo);                // 0x774ed0 Init
    virtual void vf_78(Unk_Event* pEvent);                          // 0x7751e0 event handler
    virtual U32  vf_80();                                           // 0x7753f0 returns 0
    virtual void vf_98();                                           // 0x774eb0 script update
    virtual Unk_ProcessFrames vf_b0() const;                        // 0x774f50 ticks since start
    virtual void vf_158();                                          // 0x775080 OnKillProcess

    U64                 pad_0c8;
    Unk_SsGroupInstance m_group;   // +0x0d0 [V]
    bool                m_bDone;   // +0x770 [V] set when the group finished; next update kills the process
    U8                  pad_771[0xf];
};

// TU 764 functions (definitions in src/shared/gamelib/state-script/ss-track-group.cpp).
void sub_0772db0(const Unk_SsTrackGroupDef* p);                                  // empty (inline accessor residue)
void sub_0772dc0(Unk_SsTrackGroupDef* p, const char* stateName, const char* onName);
const char* sub_0772dd0(const Unk_SsTrackGroupDef* p);                           // m_name
const char* sub_0772de0(const Unk_SsTrackGroupDef* p);                           // m_stateName
const char* sub_0772df0(const Unk_SsTrackGroupDef* p);                           // m_onName
U32  sub_0772e00(const Unk_SsTrackGroupDef* p);
const Unk_SsTrackDef* sub_0772e30(const Unk_SsTrackGroupDef* p, U32 i);
const Unk_SsTrackDef* sub_0772e40(const Unk_SsTrackGroupDef* p, StringId32 id);
void sub_0772e80(const Unk_SsTrackGroupDef* p, int indent);                      // debug dump
void sub_0773030(Unk_SsGroupInstance* p);
I32  sub_0773040(Unk_SsGroupInstance* p, const Unk_SsTrackGroupInit* pInit, Process* pOwner); // 'Init' [N]
Unk_ProcessFrames sub_0773180(const Unk_SsGroupInstance* p);
I32  sub_07731e0(Unk_SsGroupInstance* p, const Unk_SsTrackGroupDef* pDef, Unk_ScriptPointer script);
I32  sub_07733c0(Unk_SsGroupInstance* p, const Unk_SsTrackGroupDef* pDef, SsInstance* pInst,
                 const Unk_Event* pEvent, Unk_ScriptPointer script);              // immediate mode
void sub_0773420(Unk_SsGroupInstance* p);                                        // run
void sub_07739a0(Unk_SsGroupInstance* p);
void sub_07739e0(Unk_SsGroupInstance* p);                                        // shut down
void sub_0773bd0(Unk_SsGroupInstance* p, I64 delta, uintptr_t lo, uintptr_t hi);
void sub_0773d20(Unk_SsGroupInstance* p, I64 delta, uintptr_t lo, uintptr_t hi);
void sub_0773db0(Unk_SsGroupInstance* p);                                        // before reload
StateScript* sub_0773e70(Unk_SsGroupInstance* p);
Process* sub_0773eb0(const Unk_SsGroupInstance* p);                              // owner process
void sub_0773f30(Unk_SsGroupInstance* p, const StateScript* pNewScript, U32 moduleId); // after reload
StringId32 sub_07740d0(Unk_SsGroupInstance* p);                                  // script name id
bool sub_0774120(Unk_SsGroupInstance* p, const Unk_Event* pEvent);
void sub_0774380(Unk_SsGroupInstance* p, const char* reason);
void sub_07743a0(const Unk_SsGroupInstance* p);                                  // mark owner done
Unk_SsTrackInstance* sub_0774430(const Unk_SsGroupInstance* p, const Unk_Event* pEvent);
void sub_0774460(Unk_SsGroupInstance* p, const Unk_SsTrackInstance* pTrack);     // signal "track done"
SsInstance* sub_0774510(const Unk_SsGroupInstance* p);                           // script instance
bool sub_07745b0(const Unk_SsGroupInstance* p);                                  // dead
const Unk_SsTrackGroupDef* sub_07745e0(const Unk_SsGroupInstance* p);
float sub_07745f0(const Unk_SsGroupInstance* p);                                 // seconds since start
void sub_0774650(Unk_SsGroupInstance* p, Unk_SsSignalId id);                     // wake the tracks waiting on id
bool sub_07746e0(const Unk_SsGroupInstance* p);                                  // no track running
const char* sub_07746f0(const Unk_SsGroupInstance* p);                           // end reason
void sub_0774720(Unk_SsGroupInstance* p);
// {record, id} pair returned by value (rax:rdx) by sub_07747a0.            [V]
struct Unk_SsProcessHandle
{
    Unk_ProcessHandleRec* m_pRec;
    U32                   m_id;
};
Unk_SsProcessHandle sub_07747a0(const Unk_SsGroupInstance* p);                   // owner handle
Process* sub_07747b0(const Unk_SsGroupInstance* p);                              // owner's parent
Process* sub_0774840(const Unk_SsGroupInstance* p);                              // event process
const Unk_Event* sub_07748d0(const Unk_SsGroupInstance* p);
void sub_07748e0();                                                              // current track waits for its "done" signal
const Unk_SsHandlerDef* sub_07749a0(Unk_SsGroupInstance* p);                     // handler of m_pDef
Unk_SsTrackInstance* sub_0774a00(const Unk_SsGroupInstance* p, StringId32 id);
Unk_SsTrackInstance* sub_0774a80(const Unk_SsGroupInstance* p, U32 i);
void sub_0774aa0(Unk_SsGroupInstance* p, Unk_SsTrackInstance* t);
void sub_0774ad0(Unk_SsGroupInstance* p, Unk_SsTrackInstance* t);
void sub_0774b10(Unk_SsGroupInstance* p, Unk_SsTrackInstance* t);
void sub_0774b50(Unk_SsGroupInstance* p, const Unk_SsTrackInstance* t);
bool sub_0774b80(const Unk_SsGroupInstance* p, Unk_BoxedValue* pOut);
void sub_0774bb0(Unk_SsGroupInstance* p, const Unk_BoxedValue* v);               // set return value
Process* sub_0774bd0(void* pGroupInstance);                                      // owner of the current script
// Every caller passes the group instance in rdi, which the function ignores [V 0x76285d, 0xfd23e].
// The no-argument view is kept only for simple-npc-manager.cpp (TU 117) until it passes it too.
Process* sub_0774bd0();
SsTrackGroupProcess* sub_0774ca0(Process* p);                                    // checked cast (type record g_163b2d8)
SsTrackGroupProcess* sub_0774ce0(Process* p);                                    // identical copy
void sub_0774e30(const Unk_SsTrackGroupDef* pDef, const Unk_Event* pEvent, Process* pParent,
                 Unk_ScriptPointer script);                                      // spawn SsTrackGroupProcess
void sub_0774ff0(SsTrackGroupProcess* p, I64 delta, uintptr_t lo, uintptr_t hi);

// ---- TU 764 (end) ----

// ===========================================================================
// TU 755 ss-animate.cpp / TU 763 ss-animate-simple.cpp
// Script-driven animation of a game object, one object per animation layer.
// Layer ids (string ids, names from sub_075d7e0): 0x7339d08c "base",
// 0x90b11af / 0xdca0c18 / 0x892ac1 / 0x4483776 "s_script-gesture-0..3".
// ===========================================================================
#include <stdarg.h>
#include "unk/bound-frame.h"   // BoundFrame members below

// Parameters of an (animate ...) request, passed by pointer in the "animate"
// event (0x9a3f435).  0xf0 bytes; defaults from the constructor 0x75d010 [V].
struct Unk_SsAnimateParams
{
    Unk_SsAnimateParams();      // 0x75d010

    StringId32 m_animId;       // +0x00 [V] animation / state id (or lambda name, flag 0x400000)
    I32        m_layer;         // +0x04 [N 'params.m_layer'] DC animate layer: 0 full body, 1, 2
    float      m_speed;         // +0x08 [V] 1.0; clip duration is divided by it
    float      m_fadeIn;        // +0x0c [I] 0
    float      m_fadeInOverride;// +0x10 [V] FLT_MAX = use +0x0c (sub_075d3e0)
    float      m_fadeOutOverride;// +0x14 [V] FLT_MAX = use +0x18 (sub_075d400)
    float      m_fadeOut;       // +0x18 [I] 0
    float      field_1c;        // +0x1c -1
    U8         field_20;        // +0x20 2 (passed on to sub_09f5120 by TU 763)
    U8         pad_21[3];
    I32        m_startMode;     // +0x24 [V] StartAnimation switch: 1 phase, 2 1-phase, 3 align, 4 sync
    float      m_startPhase;    // +0x28 [V]
    float      m_endPhase;      // +0x2c [V] -1 = 1.0
    U32        field_30;        // +0x30 0xdeadbeef; passed to sub_076ea40 / sub_0778f80
    U32        field_34;
    U32        field_38;
    U32        field_3c;
    I32        field_40;        // +0x40 -1
    float      field_44;        // +0x44 0.2
    U64        field_48;
    U32        field_50;
    U32        field_54;        // +0x54 copied to Unk_SsAnimateRequest::field_104
    U32        field_58;
    float      field_5c;        // +0x5c 11.0
    float      field_60;        // +0x60 1.0 (first argument of sub_09f5120 in HookFadeToState)
    float      field_64;        // +0x64 -1
    U32        m_cutsceneId;    // +0x68 [I] != 0: bind to a cutscene controller (BindActor)
    StringId32 m_apRefChannel;  // +0x6c [V] 0 = 0xeb87513f (sub_075d1d0)
    U32        m_flags : 24;    // +0x70 [V] bit0 loop, 1 force loop, 2 no loop, 3/4 action bit, 7 notify,
                                //       10 camera bit, 14, 20 user apReference (OverrideApOrigin),
                                //       22 id is a script lambda name
    U32        m_flagsHi : 8;   // +0x73 not copied
    U32        field_74;
    U64        pad_78;
    BoundFrame m_apReference;   // +0x80 [N 'apReference' in messages]
    U64        field_e0;        // +0xe0 (TU 763 copies +0xe0/+0xe8 into the layer at +0x98)
    U64        field_e8;
};

// A request = parameters + resolution results.  0x110 bytes (ctor 0x75d420).
struct Unk_SsAnimateRequest : Unk_SsAnimateParams
{
    Unk_SsAnimateRequest();               // 0x75d420

    Unk_ProcessHandleRec* m_pWaitRec;   // +0xf0 [V] RequestStartAnimation arg 3 (passed to sub_076ea40)
    U32        m_waitPid;               // +0xf8 [V]
    U32        pad_fc;
    StringId32 m_stateId;               // +0x100 [N 'newRequest.m_stateId']
    U32        field_104;               // +0x104 params +0x54
    float      m_duration;              // +0x108 [V] clip duration / speed, -1
    bool       m_pending;               // +0x10c [N 'm_request.m_pending']
    bool       m_additive;              // +0x10d [V] clip flag bit1 ("additive" message)
    bool       m_looping;               // +0x10e [V] clip flag bit0 / params bits 1/2
    U8         pad_10f;
};

// Playback state returned by the pure slot +0x38 (subclasses own it). [V offsets]
struct Unk_SsAnimatePlayback
{
    StringId32 m_animId;    // +0x00
    float      m_speed;     // +0x04 (sub_075dd50)
    float      m_phase;     // +0x08 start phase
    float      m_endPhase;  // +0x0c
    float      field_10;    // +0x10 (sub_075dde0)
    float      m_step;      // +0x14 1/60 / duration
    U32        m_loop;      // +0x18 params flag bit0
};

// Layer index ranges of a script controller (filled by its slot +0x18). [V]
struct Unk_SsAnimateIndices
{
    I32 m_fullBody;                    // layer 0: [m_fullBody, m_fullBody + 1)
    I32 m_layer2First, m_layer2Last;   // layer 2
    I32 m_layer1First, m_layer1Last;   // layer 1
    I32 pad_14;
};

class SsAnimate;
class Unk_SsAnimateSimple;
// Object an animate event is handled for (vtable seen only through calls). [V slots]
class Unk_SsAnimateController
{
public:
    virtual void      vf_00() = 0;
    virtual void      vf_08() = 0;
    virtual Process*  GetOwner() = 0;                              // +0x10
    virtual void      GetIndices(Unk_SsAnimateIndices* pOut) = 0;  // +0x18
    virtual SsAnimate* GetAnimate(I32 index) = 0;                  // +0x20 (TU 755)
    virtual Unk_SsAnimateSimple* GetSimple(I32 index) = 0;         // +0x28 (TU 763)
};

// SsAnimate (name from the "SsAnimate: " log prefix).  Abstract base, vtable
// 0x14db110 (17 slots, +0x38/+0x40/+0x80 pure).  Subclasses: vtables 0x1494508,
// 0x14b2998, 0x14b2a48, 0x14b8970, 0x14caef0, 0x1480fb8, 0x1494670.  >= 0x168 bytes.
// Slots +0x20/+0x50/+0x78 are inline functions emitted in TU 115 (0xfa6a0,
// 0xfa8d0, 0xfaa30); their bodies are not reconstructed here.
class SsAnimate
{
public:
    SsAnimate(Process* pOwner, StringId32 layer);                         // 0x75d510
    virtual ~SsAnimate();                                                 // +0x00 0x75d670 / +0x08 0x75d680
    virtual bool vf_10();                                                 // +0x10 0x75da40 layer exists or request pending
    virtual I32  RequestStartAnimation(const Unk_SsAnimateParams& params,
                                       Unk_ProcessHandleRec* pWaitRec, U32 waitPid); // +0x18
    virtual void vf_20();                                                 // +0x20 0xfa6a0 (TU 115)
    virtual void vf_28();                                                 // +0x28 0x75de10 stop action
    virtual void vf_30();                                                 // +0x30 0x75de20 stop action
    virtual Unk_SsAnimatePlayback* vf_38() = 0;                           // +0x38
    virtual const void* vf_40(bool b) = 0;                                // +0x40 (net-character-animate.cpp: GetLookatScriptInfo(bool))
    virtual StringId32 HookGetPluggableStateId(const Unk_SsAnimateRequest& req, bool looping); // +0x48
    virtual void vf_50(bool b);                                           // +0x50 0xfa8d0 (TU 115)
    virtual void vf_58();                                                 // +0x58 0x75fcc0 enter script state
    virtual void vf_60();                                                 // +0x60 0x75fe90 exit script state
    virtual bool HookFadeToState(const Unk_SsAnimateRequest& req, StringId32 stateId, bool additive,
                                 const BoundFrame* pApRef, U32* pFadeHandle); // +0x68
    virtual bool vf_70();                                                 // +0x70 0x75f650
    virtual U32  vf_78();                                                 // +0x78 0xfaa30 (TU 115)
    virtual bool vf_80() = 0;                                             // +0x80

    Process*    GetOwner();                                               // 0x75d690 [N]
    const char* sub_075d740();                                            // owner name or "<null owner>"
    StringId32  sub_075d7d0();                                            // layer id
    const char* sub_075d7e0();                                            // layer name
    void*       sub_075d840();                                            // layer entry of type 2
    float       sub_075d880();                                            // playback speed
    float       sub_075d8a0();
    U32         sub_075d900();
    float       sub_075d990();
    I32         sub_075d9f0();
    bool        sub_075da90();
    bool        sub_075daa0();
    bool        sub_075db80();
    bool        sub_075db90();
    void        sub_075dd30(bool b);
    void        sub_075dd50(float speed);
    void        sub_075dd80(float f);
    void        sub_075dde0(float f);
    U8          sub_075e4c0(Unk_SsAnimateRequest* pReq);                  // resolve the state id
    bool        StartAnimation(Unk_SsAnimateRequest req);                 // 0x75e7f0 [N] (by value: caller copies)
    U64         sub_075f160(float f);
    void        NotifyAnimationDone();                                    // 0x75f1a0 [N]
    void        sub_075f690(I32 a);                                       // post-anim update
    void        SendCameraUpdate();                                       // 0x75fb20 [N]
    void        sub_075fcd0();
    void        sub_075fea0();

    Unk_ProcessHandleRec* m_pOwnerRec;   // +0x08 [V]
    U32                   m_ownerPid;    // +0x10 [V]
    U32                   pad_14;
    StringId32            m_layer;       // +0x18 [V]
    U32                   pad_1c;
    Unk_SsAction          m_action;      // +0x20 [V]
    U32                   field_48;      // +0x48 [V] 0x14 (layer priority for sub_09f9540 [I])
    U32                   pad_4c;
    Unk_SsAnimateRequest  m_request;     // +0x50 [N 'm_request']
    U32                   m_fadeHandle;  // +0x160 [V] 0xffffff = none
    U8                    m_flags;       // +0x164 [V] bit0 stop, bit1 in script state, bit2 no camera update, bit3
    U8                    pad_165[3];
};

void        OverrideApOrigin(Unk_SsAnimateParams* p, const BoundFrame& apOrigin); // [N]
bool        sub_075d1d0(const Unk_SsAnimateParams* p, BoundFrame* pOut, Process* pOwner, const char** ppReason);
float       sub_075d3e0(const Unk_SsAnimateParams* p);
float       sub_075d400(const Unk_SsAnimateParams* p);
void        sub_075e760(int level, const char* fmt, ...);                         // log
const char* sub_0760410(Unk_SsAnimateController* p);
void        sub_0760440(I32 layer, const Unk_SsAnimateIndices* pIdx, I32* pFirst, I32* pLast); // [N DcLayerToScriptControllerIndices]
bool        IsEventAnimateValid(const Unk_Event* pEvent, Unk_SsAnimateController* p); // [N]
void        sub_0761480(int level, const char* fmt, va_list args);

// TU 763: simple (layer-only) animate, vtable 0x14db3a0 {D1 0x770a40, D0 0x770a50}.
// 0xb0 bytes (ctor 0x7709f0).  Name UNRESOLVED.
class Unk_SsAnimateSimple
{
public:
    Unk_SsAnimateSimple();                                                // 0x7709f0
    virtual ~Unk_SsAnimateSimple();

    U64  sub_0770a60(Process* pOwner, StringId32 layer, bool additive);   // init, returns 0
    void sub_0770ae0();                                                   // empty
    void sub_0770af0(Process* pOwner, const Unk_SsAnimateParams* pParams); // wraps HandleEventAnimate
    bool HandleEventAnimate(Process* pOwner, const Unk_Event* pEvent);    // 0x770be0 [N assert function name]
    void sub_07725a0(bool b);
    void sub_07725b0(void* pAnimControl);
    bool sub_07725f0(Process* pOwner);
    void sub_0772640(Process* pOwner);                                    // per-frame update
    void sub_0772cc0(float speed, void* pAnimControl);
    float sub_0772d10(void* pAnimControl);                                // phase; 0.0f [V 0x772d48 vxorps]
    void sub_0772d50();
    bool sub_0772d60(Process* pOwner);

    StringId32   m_layer;        // +0x08 [V]
    bool         m_additive;     // +0x0c [V] compared with the layer's blend bit
    U8           pad_0d[3];
    Unk_SsAction m_action;       // +0x10 [V]
    float        m_phase;        // +0x38 [V]
    float        m_fadeOut;      // +0x3c [V] params +0x18
    float        m_endFraction;  // +0x40 [V]
    U8           field_44;       // +0x44 [V] params +0x20 (2)
    U8           pad_45[3];
    U32          field_48;       // +0x48 [V] params +0x54
    U8           m_flags;        // +0x4c [V] bit0/1 notify at end/start, bit2 stop, bit3, bit4, bit5, bit6, bit7
    U8           pad_4d[3];
    BoundFrame   m_apReference;  // +0x50 [V]
};

// ---- TU 755/763 (end) ----

// ===========================================================================
// TU 758 ss-menu.cpp
// ===========================================================================

void sub_076a560();   // 0x76a560 empty; tail-called by sub_0775cb0 [V 0x775cc0]

// ---- TU 758 (end) ----

// ===========================================================================
// TU 977 ss-file.cpp
// ===========================================================================

// Source text of a state script, loaded for debug display.  0x28 bytes.  Name
// from the assert 'm_pPath == NULL && "Attempt to Load() an SsSourceFile more
// than once"' in Load (0x95b410).  [N]  The block at m_pPath holds the file name
// (NUL-terminated), immediately followed by the file text.
struct SsSourceFile
{
    U32    field_00;     // +0x00 [V] 0 (sub_095b370)
    U32    pad_04;
    char*  m_pPath;      // +0x08 [N] name copy; start of the allocation
    char*  m_pText;      // +0x10 [V] file text (after the name)
    char** m_pLines;     // +0x18 [V] line start pointers (lines are NUL-terminated in place)
    U32    m_numLines;   // +0x20 [V]
    U32    pad_24;

    bool Load(const char* name);   // 0x95b410 [N]
};
void        sub_095b370(SsSourceFile* p);                 // constructor [I]
void        sub_095b390(SsSourceFile* p);                 // free both blocks (destructor [I])
void        sub_095b3d0(SsSourceFile* p);                 // identical copy (Unload [I])
const char* sub_095b700(const SsSourceFile* p, int line); // 1-based line, NULL when out of range
const char* sub_095b760(const char* path);                // text after "/script/" (or path)
const char* sub_095b790(const SsSourceFile* p);           // same for m_pPath

// ---- TU 977 (end) ----

// ss-manager.cpp (TU 765), declared by o55-caudio-1 for common/audio/vox-action.cpp.  Same
// prototype as the definition; vox-action.cpp 0x1cc9c also loads a symbol id into esi, which
// the callee never reads.
void sub_0775d40(Unk_SsManager* pMgr);   // 0x775d40

// ss-instance.cpp (TU 757), declared here by o55-caudio-2 for vox-process.cpp (0x1970c): relocate
// an SsInstance (same prototype as its definition).
void sub_0764080(SsInstance* self, I64 delta, uintptr_t lo, uintptr_t hi);

// ss-instance.cpp (TU 757): checked cast to SsProcess (same prototype as its definition); declared
// by o55-gcut-1 for fact-manager.cpp.
Process* sub_0764630(Process* p);

// ss-animate.cpp (TU 755) event handlers (same prototypes as the definitions).  Declared by
// o55-gnet-2 for net-character-event-handler.cpp.
void HandleEventAnimate(Unk_Event* pEvent, Unk_SsAnimateController* pCtrl);   // 0x760820
void sub_0760a30(Unk_Event* pEvent, Unk_SsAnimateController* pCtrl);
void sub_0760cc0(Unk_Event* pEvent, Unk_SsAnimateController* pCtrl);
void sub_0760e40(Unk_Event* pEvent, Unk_SsAnimateController* pCtrl);
void sub_0761030(Unk_Event* pEvent, Unk_SsAnimateController* pCtrl);
void sub_0761320(Unk_Event* pEvent, Unk_SsAnimateController* pCtrl);
void sub_07613d0(Unk_Event* pEvent, Unk_SsAnimateController* pCtrl);

// ---- render-61: callees of TU 607 (src/unsorted/tu_0607.cpp) ----
// Same prototypes as the definitions in ss-manager.cpp / ss-instance.cpp.  Called by the game's
// message manager (0x614052, 0x61406f, 0x614214).
SsInstance* sub_0777300(Unk_SsManager* pMgr);   // 0x777300 instance of the remembered sender [I]
StringId32  sub_0769800(const SsInstance* self); // 0x769800 context id when the context kind is 2
// ---- end render-61 ----

// Appended by o55-gai-13 (npc-stand-in.cpp): ss-animate-simple.cpp 0x771350 [N], same prototype
// as the definition (and as the local declaration in nd-drawable-object.cpp).
bool TryHandleEvent(Unk_Event* pEvent, Unk_SsAnimateController* pCtrl);

// ---- play-4 ----
// ss-manager.cpp 0x777740, same prototype as the definition: broadcast after *pDelay frames.
void sub_0777740(Unk_SsManager* pMgr, const I32* pDelay, StringId32 msg, const Unk_BoxedValue* p0,
                 const Unk_BoxedValue* p1, const Unk_BoxedValue* p2, const Unk_BoxedValue* p3);
// ---- end play-4 ----

#endif // UNK_STATE_SCRIPT_H
