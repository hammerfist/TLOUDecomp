// Dialogue (vox) audio declarations of shared/src/common/audio: speaker-selectors.cpp (TU 15),
// vox-action.cpp (TU 13), vox-remap.cpp (TU 17).
// NOT an original header.  Owner: o55-caudio-1 (first author).  Others may append; do not
// reorder existing declarations.
// Evidence tags: [V] read/written as described, [N] name from image text, [I] inferred.
#ifndef UNK_COMMON_AUDIO_H
#define UNK_COMMON_AUDIO_H

#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"   // U32, Process, Unk_BoxedValue
#include "unk/hashtable.h" // Unk_HashTable (define UNK_HASHTABLE_H_FILE before including this header)

class Character;           // unk/game-object.h

// ---------------------------------------------------------------------------
// speaker-selectors.cpp (TU 15)
// ---------------------------------------------------------------------------

// Common layout of the speaker selectors: up to four speaker ids (Process +0xa8 user ids).
// INFERRED base: both selector classes store the same fields at the same offsets, and only
// their own vtable is installed by their constructors (a base vtable store would be dead).
class Unk_SpeakerSelector
{
public:
    virtual const char* vf_00() const = 0;   // +0x00 the class name string [V both overrides]
    virtual U32         vf_08() const = 0;   // +0x08 a count (see the overrides)

    U32 m_speakers[4];   // +0x08 [V] user ids of the chosen speakers
    U32 m_numSpeakers;   // +0x18 [N assert 'm_numSpeakers > 1'] [V]
};

// [N] class name: the string returned by its vtable slot 0 and the __FUNCTION__ string of
// its constructor's assert.  Vtable vt_1474718 (2 slots).  Size 0x20.
class ClosestToTargetWithVis : public Unk_SpeakerSelector
{
public:
    ClosestToTargetWithVis(Character* pChar, U32 maxSpeakers, U32 flags);   // 0x1d450
    virtual const char* vf_00() const;       // 0x1e950 "ClosestToTargetWithVis"
    virtual U32         vf_08() const;       // 0x1e960 returns field_1c

    U32 field_1c;        // +0x1c [V] maxSpeakers constructor argument
};

// [N] class name: the string returned by its vtable slot 0.  Vtable vt_1474738 (2 slots).
// Size 0x1c (no member of its own seen).
class NpcAndNearestAlly : public Unk_SpeakerSelector
{
public:
    NpcAndNearestAlly(U32 flags, Character* pPreferred, bool usePlayerDistance,
                      float radius, float height);                          // 0x1da70
    NpcAndNearestAlly(Character* pNpc, U32 flags, float radius, float height); // 0x1e430
    virtual const char* vf_00() const;       // 0x1e970 "NpcAndNearestAlly"
    virtual U32         vf_08() const;       // 0x1e980 returns 2
};

// ---------------------------------------------------------------------------
// Shared by vox-action.cpp (TU 13) and vox-remap.cpp (TU 17)
// ---------------------------------------------------------------------------

struct Unk_DcHashTable;    // unk/script.h (script-manager.cpp)

// vox.cpp (TU 16): per-character vox table entry, 0x20 bytes (index << 5 at 0x1ecdd). [V]
struct Unk_VoxCharacter
{
    U32               field_00;   // +0x00 [V] character id compared by VoxTypesMatch.
    Unk_DcHashTable*  field_08;   // +0x08 [V 0x1eebf] lookup table used by the fallback.
    Unk_DcHashTable* field_10;   // +0x10 [V] vox actions loaded with the character (vox-action.cpp)
    Unk_DcHashTable* field_18;   // +0x18 [V] vox remaps loaded with the character (vox-remap.cpp)
};
// [function name 'FindCharacterVoxTableNoLock' in its own assert; not recorded here]
Unk_VoxCharacter* sub_001ec60(U32 characterId);   // 0x1ec60
Unk_VoxCharacter* sub_001eb50(U32 characterId);   // locked search; the assertion name belongs to the inlined no-lock scan
bool VoxTypesMatch(U32 a, U32 b); // [N] assert function string at 0x1edbc
extern U32 g_sidVoxIgc[]; // [N] assert text at 0x1ef18.
extern int32_t g_0015678b0; // [V 0x1ef4b] signed loop bound for g_sidVoxIgc.
const void* LookupVoxIgcInfo(U32 id); // [N] assert function string at 0x1ef26.
extern U32 g_sidVox; // [N] assert text in LookupVoxInfo at 0x1f048.
extern U32 g_sidVoxMp; // [N] assert text in LookupVoxInfo at 0x1f088.
const void* LookupVoxInfo(U32 id); // [N] assert function string at 0x1f056.
void sub_001f170(void *self, U32 characterType); // [V] called from TU 16 and TU 19; second arg compared by VoxTypesMatch.
extern uint8_t g_001566d40; // [V 0x1f358] bit 0 gates sub_001f350.
extern Unk_HashTable<U32, void*>::Node** g_001566778; // [V 0x1f38a] bucket pointer array.
extern int32_t g_0015667b4; // [V 0x1f37f] divisor and end-sentinel bucket index.
U32 sub_001fa50(U32 id); // [V] hash lookup used by t1ps4/game/ai/base/ai-game-util.cpp.
void sub_001faf0(void); // [V] called from PostRenderCameraFinalized in TU1.
void sub_001fb80(void); // [V] called by GameInitInternal in TU1.
void sub_001fbe0(void); // [V] called from TU629; walks the VoxTree.
U32 sub_001fda0(void); // [V] TU16 thunk 0x20280 drains queued vox SFX work, returning zero.
U32 sub_0020280(void); // [V] tail-calls sub_001fda0 from GameFramePostRenderUpdate.
void sub_00202a0(void *state); // [V] refreshes a vox lookup block used by TU11.
void sub_001ffa0(U32 entryId, U32 characterType, U32 mode); // [V] type is compared by VoxTypesMatch.
extern uint8_t g_001567a00[]; // [V 0x1fbca] block passed to SyncVoxSfxMetadata; owner unresolved.
extern U32 g_001566d44; // [V 0x1fdfc] pending-work count; owner unresolved.
extern U32 g_001566d48; // [V 0x1fef2] queue/module-entry cursor; owner unresolved.
extern uint64_t g_0015667d0[]; // [V 0x1fed7] queued module/entry pairs; owner unresolved.
extern uint8_t g_0015184fc; // [V 0x1ffcb] byte gate for sub_001ffa0; owner unresolved.
extern uint32_t g_001567860; // [V 0x203c5] vox observer string id.
extern uint32_t g_001567864; // [V 0x203b8] vox observer string id.
extern uint32_t g_001567870; // [V 0x203cb] vox observer string id.
extern uint8_t g_001566770; // [V 0x2072f] first table init flag.
extern uint8_t g_0015667b8; // [V 0x20749] second table init flag.
extern uint8_t* g_001566730; // [V 0x20655] first initialized hash-table backing block.
extern uint8_t* g_001566738; // [V 0x2065c] first table bucket-array pointer storage.
extern uint32_t g_001566740; // [V 0x20663] first table node size.
extern uint32_t g_001566744; // [V 0x2066d] first table node capacity.
extern uint8_t* g_001566748; // [V 0x20677] first table node-list pointer storage.
extern uint8_t* g_001566750; // [V 0x2068c] first table end pointer storage.
extern uint8_t* g_001566758; // [V 0x20693] first table backing pointer storage.
extern uint8_t* g_001566760; // [V 0x2069a] first table bucket storage pointer.
extern uint32_t g_00156676c; // [V 0x206a1] first table bucket count.
extern uint8_t* g_001566780; // [V 0x20775] second table bucket-array pointer storage.
extern uint32_t g_001566788; // [V 0x2077c] second table node size.
extern uint32_t g_00156678c; // [V 0x20786] second table node capacity.
extern uint8_t* g_001566790; // [V 0x20790] second table node-list pointer storage.
extern uint8_t* g_001566798; // [V 0x207a5] second table end pointer storage.
extern uint8_t* g_0015667a0; // [V 0x207ac] second table backing pointer storage.
extern uint8_t* g_0015667a8; // [V 0x207b3] second table bucket storage pointer.
extern uint8_t g_0015678f0[]; // [V 0x205e4] zeroed 0x110-byte state.
extern uint8_t* g_001566d38; // [V 0x20876] allocated vox cache memory.
extern uint32_t g_001566d30; // [V 0x2087d] initialized to zero.
extern uint8_t* g_0015678e0; // [V 0x208cf] registered vox observer.
extern uint8_t* g_0015678e8; // [V 0x20925] registered script observer.
int32_t sub_0014d30(void); // [V 0x14d30] returns the dialog manager size.
void sub_0014d40(void); // [V 0x14d40] initializes dialog manager state.
void sub_0014f80(void); // [V 0x14f80] clears dialog manager initialization state.
void sub_00209c0(void *metadata); // [V 0x209c0] updates VOX metadata.
extern uint8_t g_001566d5f; // [V 0x20c0c] task-graph scan result byte.
extern uint8_t g_001566d60; // [V 0x20c9a] task-graph scan result byte.
extern uint8_t g_001566d61; // [V 0x20c54] task-graph scan result byte.
extern uint8_t g_001566d62; // [V 0x20cd4] task-graph scan result byte.
extern uint8_t g_001566d63; // [V 0x20d15] task-graph scan result byte.
extern uint8_t g_001566d64; // [V 0x20d54] task-graph scan result byte.
extern uint8_t g_001566d65; // [V 0x20d8d] task-graph scan result byte.
extern uint8_t g_001566e00; // [V 0x20d93] byte cleared after task-graph scans.
void VoxScriptObserver(void *self); // [V 0x2d450] initializes the VOX script observer.
extern U32* g_0015678b8; // [V 0x1efa7] lazily cached module id array.
extern int32_t g_0015678c0; // [V 0x1efcc] signed array count.

// TU 19's updater is called by AdjustGameTime in vox.cpp (TU 16).
// It reads a count at +0x680 and increments nonzero dwords in 0x68-byte records.
void sub_0030110(void *records, U32 delta); // [V 0x21e24]
void sub_0021f90(float seconds); // [V 0x12e70 caller; updates the VOX time threshold.]

// Spin lock taken by every locked vox-action / vox-remap entry point (unk/memory.h idiom). [V]
extern volatile int64_t g_1567840;
// g_sidVox is also read by VoxTypesMatch; its initialization/owner remains unresolved.

// Dialogue statistics block (owner: dialog-manager.cpp / vox.cpp, UNRESOLVED).  Same type
// as nd-vox-controller-base.cpp's private declaration.  U32 counters [V]:
//   +0x1c vox-remap symbols loaded, +0x20 empty vox-remap symbols, +0x24 max of +0x1c,
//   +0x28 vox-action symbols loaded, +0x2c empty vox-action symbols, +0x30 max of +0x28.
extern uint8_t g_1622008[];
static inline U32& Unk_VoxStat(U32 offset)
{
    return *(U32*)(g_1622008 + offset);
}

// dialog-manager.cpp (TU 10).  Writes into pOut the largest +0x20 value among the remaps of
// pList whose +0x24 equals the game interface's frame (+0x2eac), else 0xc0000000, with
// type 2 (+0xc). [V]  The first argument is not read.
struct Unk_VoxRemap;
extern uint8_t g_1565d90[];   // dialog manager object [I]
void sub_0017b70(void* pDialogMgr, Unk_BoxedValue* pOut, Unk_VoxRemap* const* pList, I32 count);   // 0x17b70

// ---------------------------------------------------------------------------
// vox-action.cpp (TU 13)
// ---------------------------------------------------------------------------

struct Unk_SsTrackGroupDef;   // unk/state-script.h
struct FactDictionary;        // unk/facts.h

struct Unk_VoxActionEntry     // 0x10 bytes [V]
{
    U32                  m_eventId;   // +0x00 [V] 0 = default entry
    U32                  pad_04;
    Unk_SsTrackGroupDef* m_pDef;      // +0x08 [V] given state "initial" / "vox-action-event" on import
};
struct Unk_VoxAction          // DC symbol imported by the script manager [I]
{
    U32                 m_id;          // +0x00 [V] hash key
    U16                 field_04;
    I16                 m_numEntries;  // +0x06 [V] signed (movsx; jle)
    Unk_VoxActionEntry* m_pEntries;    // +0x08 [V]
};
struct Unk_VoxActionTable     // g_1518480 (.data; +0x48 is 0x200 in the image)
{
    Unk_HashTable<U32, Unk_VoxAction*> m_table;    // +0x00 [V] 0x48 bytes
    I32                                m_numNodes; // +0x48 [V] 0x200; 0x2000 when g_1524a70.field_00 +0x2e78 is set
    bool                               m_valid;    // +0x4c [V] set by sub_001c620
};
extern Unk_VoxActionTable g_1518480;

size_t              sub_001c5b0();                                   // 0x1c5b0 memory needed
void                sub_001c620();                                   // 0x1c620 init + observer
void                sub_001c800();                                   // 0x1c800 shutdown
Unk_VoxAction*      sub_001c840(U32 characterId, U32 actionId);      // 0x1c840 lookup
Unk_VoxActionEntry* sub_001c8f0(U32 characterId, U32 actionId, U32 eventId, Unk_VoxAction* pAction); // 0x1c8f0

// ---------------------------------------------------------------------------
// vox-remap.cpp (TU 17)
// ---------------------------------------------------------------------------

struct Unk_VoxRemapEntry      // 0x10 bytes [V]
{
    U32 m_value;              // +0x00 [V] result of sub_002f120
    U32 pad_04;
    U64 field_08;
};
struct Unk_VoxRemap           // DC symbol imported by the script manager [I]
{
    U32                m_id;          // +0x00 [V] hash key
    I32                m_numEntries;  // +0x04 [V] signed (jle); count passed to sub_077d730
    Unk_VoxRemapEntry* m_pEntries;    // +0x08 [V]
    void**             field_10;      // +0x10 [V] list passed to sub_077d730
    U8                 pad_18[8];
    U32                field_20;      // +0x20 [V] read by sub_0017b70
    I32                field_24;      // +0x24 [V] read by sub_0017b70 (frame)
};
struct Unk_VoxRemapTable      // g_1567fa8 (.bss)
{
    Unk_HashTable<U32, Unk_VoxRemap*> m_table;     // +0x00 [V] 0x48 bytes, 16 nodes
    bool                              m_valid;     // +0x48 [V] set by sub_002ec10
};
extern Unk_VoxRemapTable g_1567fa8;

size_t        sub_002ec00();                                         // 0x2ec00 memory needed (0x2e0)
void          sub_002ec10();                                         // 0x2ec10 init + observer
void          sub_002ee80();                                         // 0x2ee80 shutdown
Unk_VoxRemap* sub_002eec0(U32 characterId, U32 remapId);             // 0x2eec0 locked lookup
Unk_VoxRemap* sub_002efd0(U32 characterId, U32 remapId);             // 0x2efd0 lookup
U32           sub_002f080(U32 a, U32 characterId, U32 remapId, void* pContext, Unk_VoxRemap** ppRemap); // 0x2f080
U32           sub_002f120(U32 a, U32 characterId, U32 remapId, void* pContext, Unk_VoxRemap** ppRemap); // 0x2f120

// ---------------------------------------------------------------------------
// vox-process.cpp (TU 11), declared by o55-caudio-2.  The VoxProcess class itself is file-local
// in vox-process.cpp (no other reconstructed TU touches its members yet).
// ---------------------------------------------------------------------------
struct Unk_TypeRecord;
class  StringIdSelection;   // unk/text.h
extern Unk_TypeRecord g_1566048;   // type record "VoxProcess" [N]
extern Unk_TypeRecord g_15660f8;   // type record "VoxProcessSnapshot" [N]
Unk_TypeRecord* sub_001bbb0();     // 0x1bbb0 &g_15660f8 (11 callers in TUs 16/17)
// 0x1b080: true when pSel is empty, when the handle does not resolve, or when the process has
// a valid snapshot whose user id (+0x20) is in pSel; false otherwise.  Same prototype as the
// private copies in nd-interactable.cpp and ss-animate.cpp.  Role [I].
bool sub_001b080(StringIdSelection* pSel, Unk_ProcessHandleRec* pRec, U32 id);
extern Unk_ProcessHandle g_1567f90;  // [V 0x1b9e1] parent process of the vox spawn info; role UNRESOLVED
extern uint8_t g_1629fa8[];        // UNRESOLVED owner/role; +0x50 dword pushed by VoxProcess (0x1988c)

// dialog-manager.cpp (TU 10) and vox.cpp (TU 16), called by vox-process.cpp.  Roles [I].
void sub_0017e10(void* pDialogMgr, void* p);   // 0x17e10 reads *(U64*)p
U64  sub_001f350(U32 id);                      // 0x1f350

// TU 10 imported-symbol registry, recovered from accesses at 0x14750, 0x14820,
// 0x14880, 0x14d40 and 0x14f80. Offset-only global layout [V].
struct Unk_001565d98 {
    uint8_t pad_00[0x3c];
    uint32_t field_3c;     // [V] initialized to zero at 0x183d6.
    uint8_t field_40;      // [V] initialized to zero at 0x183dd.
    uint8_t pad_41[0x3f];
    uint64_t field_80[16]; // [V] slot range begins at 0x1565e18.
    int32_t field_100;     // [V] slot count at 0x1565e98.
    uint8_t field_104;     // [V] set by imported-symbol callbacks.
    uint8_t field_105;     // [V] reset by initialization at 0x14d40.
    bool field_106;        // [V] set at initialization, cleared at 0x14f80, and returned by 0x14f90.
    uint8_t pad_107[0x0d];
    int32_t field_114;     // [V] timed exclusive-dialog setting value at 0x14fb0.
    uint8_t field_118[0x20]; // [V] every even byte through +0x136 initialized to 0xff.
};
extern Unk_001565d98 g_001565d98; // address 0x1565d98
extern uint8_t *g_001512a40;      // [V] base pointer used for slot storage

// TU 16 vox request queue operations used by TU 10; argument roles follow call-site dataflow [V].
void sub_0024170(void *request); // 0x24170 initializes a request record.
void sub_0024380(void *request, const void *facts); // 0x24380 deep-copies request facts.
void sub_00241a0(void *request, const FactDictionary *facts); // 0x241a0 copies requested-dialog facts.
void sub_0024560(void *queue, void *request);        // 0x24560 appends the request.
extern uint8_t g_001566e08[];                        // TU 10 request queue object.
extern uint8_t g_001622008[];                        // TU 16 request configuration object.
extern uint8_t g_001567820[];                        // [V] request allocator lock owner/depth at +0/+0x10.

// TU 10 static initialization and type registration [V].
extern int32_t g_001565d40;
extern uint8_t g_001565d50[16];
extern uint8_t g_001565d60[16];
extern uint8_t g_001565d70[16];
extern uint8_t g_001565d80[16];
extern const uint8_t g_00108af60[16];
extern const uint8_t g_00108af70[16];
extern const uint8_t g_00108af80[16];
extern const uint8_t g_00108af90[16];
extern const uint8_t g_00108af00[16];
extern const uint8_t g_00108af10[16];
extern const uint8_t g_00108af20[16];
extern const uint8_t g_00108af30[16];
extern const uint8_t g_00108af40[16];
extern const uint8_t g_00108af50[16];
extern const uint8_t g_00108aee0[16];
extern const uint8_t g_00108aef0[16];
extern const float g_00108aed0;
extern const float g_00108aed4;
extern const uint32_t g_00108b5c0[];
extern const char g_00108afa0[];
extern void *vt_01474148[]; // base address 0x1474148.
extern void *vt_01474198[]; // vtable table base address 0x1474198.
extern Unk_TypeRecord g_001565ed0;

class DelayedDialogRequest : public Process {
public:
    ~DelayedDialogRequest() override; // TU 10, 0x17f30/0x17f70 (pending6)
    static void *$TypeFactory(void *a, void *existing);
    uint64_t field_c8;       // +0xc8 [V] conversation-record pointer.
    uint32_t field_d0;       // +0xd0 [V] conversation id.
    uint8_t pad_d4[4];
    uint8_t field_d8[0x20];  // +0xd8 [V] copied conversation parameter block.
    void *field_f8;           // +0xf8 [V] copied fact map.
    uint32_t field_100;      // +0x100 [V] frame limit.
    uint8_t pad_104[4];
    void *field_108;          // +0x108 [V] pointer from spawn info.
    uint8_t pad_110[0x10];
};
// Appended by o55-gply-4 (player-event-handler.cpp, TU 560): dialog-manager.cpp (TU 10)
// request wrappers.  The manager argument is not read.  [V abi, 0x173a0 / 0x172b0]
struct FactDictionary;     // unk/facts.h
class ConversationHandle;  // unk/sfx-process.h
// Speakers from a selector (+0x18 count, slot +0x08); without speakers and with a context,
// tail-calls 0x735fb0.
void sub_00173a0(void* pMgr, U32 id, Unk_SpeakerSelector* pSel, const FactDictionary* pFacts, void* pContext);
// Two speakers: the user ids (+0xa8) of a and b.
void sub_00172b0(void* pMgr, U32 id, const Process* a, const Process* b, const FactDictionary* pFacts,
                 const ConversationHandle* pHandle, void* pContext);
// Facts only (no speaker); same parameter list as the definition in dialog-manager.cpp.
// Appended by o55-gply-4 (player-pickup.cpp, TU 460).  [V 0x448fb1]
void sub_0016fc0(void* pMgr, U32 id, const FactDictionary* pFacts, const ConversationHandle* pHandle,
                 void* pContext);
// TU 16 vox.cpp: initializes request fields at offsets 0x00..0x38 [V, 0x24350].
void sub_0024350(void* request);

// TU 16 vox.cpp: opaque state returned at 0x22040; callers read byte +0x11. [V]
extern uint8_t g_001566d4c[];
uint8_t* sub_0022040(void); // returns &g_001566d4c [V 0x22040]
// TU 16 locked synchronization wrapper forwards its input low byte [V 0x220b0].
void sub_00220d0(uint8_t mode);
void sub_0022350(void); // TU 16 script entry: clears VOX state and walks processes [V 0x22350]
void sub_0022430(void); // TU 16 script entry: locks and synchronizes VOX metadata [V 0x22430]
void sub_00224f0(void); // TU 16 metadata sync thunk called from TU 725 [V 0x224f0]
// TU 16 synchronization helpers called by sub_00220d0 [V 0x222ba/0x222cc/0x222da/0x222f6].
void* sub_002e770(void* table, U32 key, const void* value, U32 flags);
void sub_00301d0(void* state, U32 value);
void SyncVoxVoice(void);
bool sub_0022310(Process* process, void* pData);

// TU 16 vox.cpp: state passed to sub_0c6f940 by sub_0020290; raw type remains opaque here.
extern uint8_t g_001566c18[];
void sub_0020290(void); // seeds g_001566c18 with zero [V 0x20290]
extern uint32_t g_001566d58; // [V 0x23130] dword returned to sub_064a4b0
uint32_t sub_0023130(void); // returns g_001566d58 [V]

// TU 16 VoxManager::Active state record, initialized by sub_001b9a0 [N/V]
struct Unk_StateRecord;
extern Unk_StateRecord g_001567f70;
bool sub_00231b0(Process* p); // requests the Active state [V 0x231b0]
void* sub_00282e0(void* self); // returns the block at receiver offset +0x88 [V]
char* sub_001eb00(uint32_t unused); // clears and returns the message buffer; caller passes +0x23c [V 0x186e0]
// Appended by night-b for tasks/tension.cpp (TU 628) [V abi].
void sub_0020db0(void);                      // 0x20db0 vox.cpp: tail call of ClearOncePerCombatMemory on a global
void sub_00150e0(void* pMgr, uint32_t mode); // 0x150e0 dialog-manager.cpp (same prototype as the definition)
// Appended by opus-night for TU 318 (tu_0318.cpp) [V abi: edi, esi in; the second argument is 0 at
// both call sites; return value not used].
void sub_0022a80(uint32_t id, uint32_t a2);   // 0x22a80 vox.cpp
void sub_0022b60(uint32_t id, uint32_t a2);   // 0x22b60 vox.cpp
// Appended by opus-fin-1: vtable of the 0x30-byte script observer VoxInitialize registers
// (lea 0x1474ad0; add 0x10 at 0x208f2), 2-slot header before the address point.
extern void* vt_01474ad0[];
#endif // UNK_COMMON_AUDIO_H
