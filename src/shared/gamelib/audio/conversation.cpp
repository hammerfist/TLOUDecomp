// conversation.cpp
//
// TU 723 (0x6fc800..0x6ffecf, 38 functions).  Reconstruction by o55-caudio-3.
// Original path (assert file string, e.g. 0x6fc8c2):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/audio/conversation.cpp
//
// Conversations of the dialog system.  A ConversationHandle [N] {record, id} refers to one of 64
// ConversationRecords [N: 'ConversationRecord::kMaxSpeakers'] (0x60 bytes each, g_16207e0); the
// record is valid while its +0x04 id equals the handle's id, and is reference counted (+0x58).
// When the count drops to 0 the record is cleared (DestroyNoLock [N]).  A record holds up to
// kMaxSpeakers [N] = 4 speaker ids (+0x44), the vox parameter block (+0x20, Unk_Conversation),
// a faction (+0x5a), two bytes read back as GetExclusiveTo [N] (+0x5b) and a priority-like value
// (+0x5c, sub_06fdf30), and a bit-field word at +0x5d whose members are named by the assert
// texts: number of valid speakers (3 bits), valid speaker bits (4), AreParamsSet,
// AreValidSpeakerBitsSet, one unnamed bit, IsStarted, IsPokeThrough.
//
// Every entry point takes the spin lock g_1621fe0 (unk/memory.h idiom), unless byte +0x13 of
// the dialog globals g_1622008 is set; it is released only when held (ScopedLock below).
// A script observer (key 0, vtable vt_14d8168) relocates the two record pointers +0x10/+0x18.
// Speaker objects are looked up by user id (sub_07eaa10) and count only while alive and while
// their vox controller (NdGameObject slot +0x370) answers slot +0x100 with true.
//
// Names: method / function names with [N] come from their assert strings (string-evidence);
// sub_ names have no evidence and their roles are INFERRED.  Speaker / conversation names are
// printed as "" in this build (assert messages and the debug dump pass the TU's empty literal).
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/assert.h"        // RECON_ASSERT, RECON_ASSERTF
#include "unk/process.h"       // Process, Unk_ProcessFromHandle, Unk_ProcessHandleRec
#include "unk/memory.h"        // Unk_SpinLockAcquire / Release
#include "unk/game-object.h"   // NdGameObject, g_1645f10 (faction table)
#include "unk/gamelib-script.h"// sub_07eaa10
#include "unk/script.h"        // sub_0bba720 (RegisterObserver)
#include "unk/startup.h"       // sub_0c7d010, sub_0c84610
#include "unk/msg.h"           // sub_0c84640 (PrintToActiveMsgOutput)
#include "unk/sfx-process.h"   // ConversationHandle, Unk_Conversation, g_16207d0

#define CONVERSATION_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/audio/conversation.cpp"

// ---------------------------------------------------------------------------
// File-local types
// ---------------------------------------------------------------------------

// Conversation record, 0x60 bytes [V: stride 0x60, cleared with three 32-byte stores].
// Only conversation.cpp touches its members (other TUs go through ConversationHandle).
class ConversationRecord
{
public:
    enum { kMaxSpeakers = 4 };   // [N 'ConversationRecord::kMaxSpeakers'] [V cmp 3 / ja at 0x6fd1d6]

    // The static initialiser stores only +0x5a = 0xff for each of the 64 records [V 0x6ffcd5].
    ConversationRecord() : m_faction(0xff) {}

    void sub_06fc830();   // clear (0x6fc830; inlined everywhere else)

    U32  GetRefCount() const { return m_refCount; }
    U32  GetNumSpeakers() const { return (U32)m_numSpeakers; }
    U32  GetNumValidSpeakers() const { return m_numValidSpeakers; }
    bool IsStarted() const { return m_started; }
    bool IsPokeThrough() const { return m_pokeThrough; }
    bool AreParamsSet() const { return m_paramsSet; }
    bool AreValidSpeakerBitsSet() const { return m_validSpeakerBitsSet; }

    // Inlined speaker search (out of line through sub_06fd020).  The count is read signed [V
    // movsxd at 0x6fd039].
    I32 FindSpeaker(StringId32 speakerId) const
    {
        const I32 n = m_numSpeakers;
        for (I32 i = 0; i < n; ++i)
            if (m_speakers[i] == speakerId)
                return i;
        return -1;
    }

    U32                     m_key;          // +0x00 [V] Create's second argument; matched by sub_06fe3b0/sub_06ff7a0
    U32                     m_id;           // +0x04 [V] 0 = free; handle id
    U32                     field_08;       // +0x08 [V] sub_06fcd00 a; matched by sub_06ff670
    U32                     field_0c;       // +0x0c [V] sub_06fcd00 b
    Unk_ConversationDialog* field_10;       // +0x10 [V] relocated by the observer
    void*                   field_18;       // +0x18 [V] relocated by the observer
    Unk_Conversation        m_params;       // +0x20 [V] vox parameter block (sub_06fdd60)
    I32                     m_numSpeakers;  // +0x40 [V] [N 'GetNumSpeakers']
    StringId32              m_speakers[kMaxSpeakers];   // +0x44 [V] user ids
    StringId32              field_54;       // +0x54 [V] user id of the object passed to sub_06fcd00
    U16                     m_refCount;     // +0x58 [V] [N 'GetRefCount']
    U8                      m_faction;      // +0x5a [V] faction index (g_1645f10), 0xff none
    U8                      field_5b;       // +0x5b [V] GetExclusiveTo [N function]
    U8                      field_5c;       // +0x5c [V] read signed by sub_06fdf30 / sub_06fe3b0
    // +0x5d bit-field word [V masks]
    U16                     m_numValidSpeakers    : 3;   // [N 'GetNumValidSpeakers'] popcount of the bits
    U16                     m_validSpeakerBits    : 4;   // [N 'GetValidSpeakerBits']
    U16                     m_paramsSet           : 1;   // [N 'AreParamsSet'] set by sub_06fcd00
    U16                     m_validSpeakerBitsSet : 1;   // [N 'AreValidSpeakerBitsSet']
    U16                     field_bit9            : 1;   // sub_06fcd00 flag
    U16                     m_started             : 1;   // [N 'IsStarted'] set by AddSpeaker
    U16                     m_pokeThrough         : 1;   // [N 'IsPokeThrough']
};

// The dialog globals at g_1622008 (0x40 bytes [V 0x6fc800]).  Constructed here; other TUs use
// it as bytes (unk/common-audio.h: statistics counters +0x1c..+0x30, a stamp at +0x38).
// INFERRED type; only the members this TU touches are named.
struct Unk_ConversationGlobals
{
    Unk_ConversationGlobals();   // 0x6fc800

    U8    pad_00[3];
    U8    field_03;     // +0x03 [V] 1
    U8    field_04;     // +0x04 [V] 1
    U8    pad_05;
    U8    field_06;     // +0x06 [V] 1
    U8    pad_07[0xc];
    U8    field_13;     // +0x13 [V] non-zero: entry points skip the spin lock
    U8    field_14;     // +0x14 [V] 0
    U8    pad_15[3];
    float field_18;     // +0x18 [V] 3.0
    U8    pad_1c[0x24];
};

// Spin lock object g_1621fe0: same 0x20-byte shape as Unk_SpinLock (unk/memory.h); the static
// initialiser does `xchg [lock], 0` and clears +0x10 [V 0x6ffe92].  File-local wrapper INFERRED.
struct Unk_ConversationLockObj
{
    Unk_ConversationLockObj()
    {
        __sync_lock_test_and_set(&m_word, (int64_t)0);
        field_10 = 0;
    }
    volatile int64_t m_word;
    uint64_t         pad_08;
    uint64_t         field_10;
    uint64_t         pad_18;
};

// Process handle kept with each speaker found by KillAllFactionConversationsExcept and
// sub_06ff7a0; zeroed per element [V 0x6feaee].  INFERRED wrapper of {record, id}.
struct Unk_ConversationProcHandle
{
    Unk_ConversationProcHandle() : m_pRec(NULL), m_id(0) {}
    Unk_ProcessHandleRec* m_pRec;
    U32                   m_id;
};

// View of the vox controller (NdGameObject slot +0x370; nd-vox-controller-base.cpp keeps its
// class file-local).  Only the two slots called here are typed [V].
class Unk_ConversationVoxCtrl
{
public:
    virtual void vf_00(); virtual void vf_08(); virtual void vf_10(); virtual void vf_18();
    virtual void vf_20(); virtual void vf_28(); virtual void vf_30(); virtual void vf_38();
    virtual void vf_40(); virtual void vf_48(); virtual void vf_50(); virtual void vf_58();
    virtual void vf_60(); virtual void vf_68(); virtual void vf_70(); virtual void vf_78();
    virtual void vf_80(); virtual void vf_88(); virtual void vf_90(); virtual void vf_98();
    virtual void vf_a0(); virtual void vf_a8(); virtual void vf_b0(); virtual void vf_b8();
    virtual void vf_c0(); virtual void vf_c8();
    virtual void vf_d0(const ConversationHandle* pConv);   // +0xd0 [V 0x6ff93d] (stop the conversation [I])
    virtual void vf_d8(); virtual void vf_e0(); virtual void vf_e8(); virtual void vf_f0();
    virtual void vf_f8();
    virtual bool vf_100();                                 // +0x100 [V 0x6fd97c] test al
};

// Script observer base (script-manager.cpp, TU 1372); same copy as vox-remap.cpp.
struct Unk_ScriptObserverArg
{
    uint32_t m_value;
    Unk_ScriptObserverArg() {}
    Unk_ScriptObserverArg(const Unk_ScriptObserverArg& o) : m_value(o.m_value) {}
};
class Unk_ScriptObserver
{
public:
    Unk_ScriptObserver(const char* file, uint32_t line, const char*, uint32_t key)
        : m_next(NULL), m_prev(NULL), m_key(key), m_file(file), m_line(line) {}
    virtual ~Unk_ScriptObserver() {}
    virtual void vf_10(uint32_t a, uint32_t b, uint32_t key, void* pSymbol, uint64_t e,
                       Unk_ScriptObserverArg arg);
    virtual void vf_18(uint32_t a, uint32_t b, uint32_t key, uint64_t d, uint64_t e, uint64_t f,
                       uint64_t g, Unk_ScriptObserverArg arg);
    virtual void vf_20(uint32_t a, uint32_t b, uint32_t key, void* pSymbol, Unk_ScriptObserverArg arg);
    virtual void vf_28(uint32_t a, Unk_ScriptObserverArg arg);
    virtual void vf_30(uint32_t a, Unk_ScriptObserverArg arg, I64 delta, uintptr_t lo, uintptr_t hi);
    virtual void vf_38(uint32_t a, Unk_ScriptObserverArg arg);

    Unk_ScriptObserver* m_next;    // +0x08
    Unk_ScriptObserver* m_prev;    // +0x10
    uint32_t            m_key;     // +0x18
    const char*         m_file;    // +0x20
    uint32_t            m_line;    // +0x28
};

// The conversation observer: vtable vt_14d8168 (8 slots: 0x6ffb60, 0x6ffb70, 0x2de60, 0x17f00,
// 0x2de70, 0x17f10, 0x6ffb80, 0x17f20; the others are the base defaults).  0x30 bytes, key 0.
// Class name UNRESOLVED.
class Unk_ConversationObserver : public Unk_ScriptObserver
{
public:
    Unk_ConversationObserver() : Unk_ScriptObserver("", 0, "", 0) {}
    virtual ~Unk_ConversationObserver();
    virtual void vf_30(uint32_t a, Unk_ScriptObserverArg arg, I64 delta, uintptr_t lo, uintptr_t hi);
};

enum { kMaxConversations = 64 };   // [N 'iRec < kMaxConversations'] [V 0x40 in the message]

// ---------------------------------------------------------------------------
// Globals (definition order = static initialisation order of 0x6ffc80)
// ---------------------------------------------------------------------------

// @func 0x006ffc80 sym=_GLOBAL__sub_I_conversation.cpp
// (static initialiser: zeroes g_16207b0 and g_16207d0 (destructor registered with __cxa_atexit),
// stores 0xff at +0x5a of every record, constructs the lock g_1621fe0 and runs the
// Unk_ConversationGlobals constructor on g_1622008.)
// UNRESOLVED: the original zeroes g_16207b0 dynamically (+0x00..+0x13 and +0x18); its
// constructor is unknown, so it is zero-initialised statically here.
extern Unk_Conversation         g_16207b0;
extern ConversationHandle       g_16207d0;
extern ConversationRecord       g_16207e0[kMaxConversations];
extern Unk_ConversationGlobals  g_1622008;
extern Unk_ConversationObserver* g_1622048;

Unk_Conversation         g_16207b0;
ConversationHandle       g_16207d0;
ConversationRecord       g_16207e0[kMaxConversations];
static Unk_ConversationLockObj g_1621fe0;   // accessed rip-relative [V]: internal
static U32               g_1622000;         // [V] last conversation id (never 0)
Unk_ConversationGlobals  g_1622008;
Unk_ConversationObserver* g_1622048;        // [V] the registered observer

// Scoped lock of every entry point [V: acquire unless g_1622008+0x13, release when held].
// INFERRED wrapper.
class Unk_ConversationScopedLock
{
public:
    Unk_ConversationScopedLock()
    {
        if (!g_1622008.field_13)
            Unk_SpinLockAcquire(&g_1621fe0.m_word);
    }
    ~Unk_ConversationScopedLock()
    {
        if (g_1621fe0.m_word != 0)
            Unk_SpinLockRelease(&g_1621fe0.m_word);
    }
};

static inline bool Unk_IsValidNoLock(const ConversationHandle& h)
{
    return h.m_pRecord != NULL && h.m_id != 0 && h.m_pRecord->m_id == h.m_id;
}

static inline Unk_ConversationVoxCtrl* Unk_GetVoxCtrl(NdGameObject* pObj)
{
    return (Unk_ConversationVoxCtrl*)pObj->vf_370();
}

// Speaker object by user id while alive (Process flag 0x4 clear) and while its vox controller
// answers slot +0x100 with true; inlined in every user [V].
static inline NdGameObject* Unk_GetActiveSpeaker(StringId32 userId)
{
    NdGameObject* pObj = (NdGameObject*)sub_07eaa10(userId);
    if (pObj == NULL)
        return NULL;
    if (pObj->m_flags & 4)
        return NULL;
    if (!Unk_GetVoxCtrl(pObj)->vf_100())
        return NULL;
    return pObj;
}

// ---------------------------------------------------------------------------
// Functions
// ---------------------------------------------------------------------------

// @func 0x006fc800
Unk_ConversationGlobals::Unk_ConversationGlobals()
{
    __builtin_memset(this, 0, sizeof(*this));
    field_06 = 1;
    field_03 = 1;
    field_04 = 1;
    field_18 = 3.0f;
    field_14 = 0;
}

// @func 0x006fc830
// Clear the record: zero it, copy the empty parameter block, +0x5b/+0x5c = 0xff.
void ConversationRecord::sub_06fc830()
{
    __builtin_memset(this, 0, sizeof(*this));
    m_params = g_16207b0;
    field_5b = 0xff;
    field_5c = 0xff;
}

// @func 0x006fc880 sym=_ZN18ConversationHandleC2ER18ConversationRecord
ConversationHandle::ConversationHandle(ConversationRecord& record)
{
    m_pRecord = &record;
    m_id = record.m_id;
    ++record.m_refCount;
}

// @func 0x006fc890
ConversationHandle& ConversationHandle::CopyNoLock(ConversationRecord& record)
{
    RECON_ASSERT(!Unk_IsValidNoLock(*this), "!IsValid()", CONVERSATION_FILE, "CopyNoLock", 0x7b);
    m_pRecord = &record;
    m_id = record.m_id;
    ++record.m_refCount;
    return *this;
}

// @func 0x006fc900 sym=_ZN18ConversationHandleC2ERKS_
ConversationHandle::ConversationHandle(const ConversationHandle& other)
{
    Unk_ConversationScopedLock lock;
    m_pRecord = other.m_pRecord;
    m_id = other.m_id;
    if (Unk_IsValidNoLock(*this))
        ++m_pRecord->m_refCount;
}

// @func 0x006fc9b0
ConversationHandle& ConversationHandle::operator=(const ConversationHandle& other)
{
    if (this != &other) {
        Unk_ConversationScopedLock lock;
        if (Unk_IsValidNoLock(*this)) {
            RECON_ASSERT(m_pRecord->GetRefCount() > 0, "m_pRecord->GetRefCount() > 0",
                         CONVERSATION_FILE, "operator=", 0x9c);
            if (--m_pRecord->m_refCount == 0)
                DestroyNoLock();
        }
        m_pRecord = other.m_pRecord;
        m_id = other.m_id;
        if (Unk_IsValidNoLock(*this))
            ++m_pRecord->m_refCount;
    }
    return *this;
}

// @func 0x006fcb20
void ConversationHandle::DestroyNoLock()
{
    if (m_pRecord) {
        ConversationRecord& record = *m_pRecord;
        RECON_ASSERT(record.GetRefCount() == 0, "record.GetRefCount() == 0", CONVERSATION_FILE,
                     "DestroyNoLock", 0x27e);
        record.sub_06fc830();
    }
}

// @func 0x006fcbc0
ConversationHandle::~ConversationHandle()
{
    Unk_ConversationScopedLock lock;
    if (Unk_IsValidNoLock(*this)) {
        RECON_ASSERT(m_pRecord->GetRefCount() > 0, "m_pRecord->GetRefCount() > 0",
                     CONVERSATION_FILE, "~ConversationHandle", 0xb9);
        if (--m_pRecord->m_refCount == 0)
            DestroyNoLock();
    }
}

// @func 0x006fcd00
// Store the vox parameters (role INFERRED from GetExclusiveTo's message 'called before
// SetVoxParams()'; the function name itself is not in the image).  The first call also takes
// +0x5b/+0x5c from the dialog entry and the overrides, the flag and the object's faction; later
// calls only evaluate the faction relation and discard it.
void ConversationHandle::sub_06fcd00(U32 a, U32 b, Unk_ConversationDialog* pDialog,
                                     const Unk_Conversation* pParams, const U8* pOverrides,
                                     NdGameObject* pObj, void* p18, bool flag)
{
    Unk_ConversationScopedLock lock;
    if (Unk_IsValidNoLock(*this)) {
        if (!m_pRecord->AreParamsSet()) {
            m_pRecord->m_paramsSet = 1;
            if (pDialog) {
                m_pRecord->field_5c = pDialog->field_14;
                m_pRecord->field_5b = pDialog->field_15;
            }
            if (pOverrides[1] != 0xff)
                m_pRecord->field_5c = pOverrides[1];
            if (pOverrides[0] != 0xff)
                m_pRecord->field_5b = pOverrides[0];
            else if (m_pRecord->field_5b == 0xff)
                m_pRecord->field_5b = (U8)(flag * 2);
            m_pRecord->field_bit9 = flag;
            m_pRecord->m_faction = pObj->field_178;
        } else {
            // UNRESOLVED: the relation of the stored faction and the object's is computed and
            // its result is not used [V 0x6fce1c].
            g_1645f10.sub_07ce520(m_pRecord->m_faction, pObj->field_178);
        }
        m_pRecord->field_08 = a;
        m_pRecord->field_0c = b;
        m_pRecord->field_10 = pDialog;
        m_pRecord->field_18 = p18;
        m_pRecord->m_params = *pParams;
        m_pRecord->field_54 = pObj->field_a8;
    }
}

// @func 0x006fced0
void ConversationHandle::SetValidSpeakerBits(U32 bits)
{
    Unk_ConversationScopedLock lock;
    if (Unk_IsValidNoLock(*this)) {
        RECON_ASSERTF(!m_pRecord->AreValidSpeakerBitsSet(), "!m_pRecord->AreValidSpeakerBitsSet()",
                      CONVERSATION_FILE, "SetValidSpeakerBits", 0x11c,
                      "ConversationHandle::SetValidSpeakerBits() called more than once");
        m_pRecord->m_validSpeakerBits = bits;
        m_pRecord->m_numValidSpeakers = __builtin_popcount(bits);
        m_pRecord->m_validSpeakerBitsSet = 1;
    }
}

// @func 0x006fd020
I32 ConversationHandle::sub_06fd020(StringId32 speakerId) const
{
    if (!Unk_IsValidNoLock(*this))
        return -1;
    return m_pRecord->FindSpeaker(speakerId);
}

// @func 0x006fd070
I32 ConversationHandle::sub_06fd070(StringId32 speakerId) const
{
    Unk_ConversationScopedLock lock;
    return sub_06fd020(speakerId);
}

// @func 0x006fd140
// Note: when the record pointer is NULL after the first assert, the inlined search returns -1
// and the speaker is still stored through the NULL record (kept as compiled [V 0x6fd293]).
void ConversationHandle::AddSpeaker(NdGameObject* pObj, bool pokeThrough)
{
    Unk_ConversationScopedLock lock;
    if (Unk_IsValidNoLock(*this)) {
        RECON_ASSERTF(m_pRecord->GetNumSpeakers() < ConversationRecord::kMaxSpeakers,
                      "m_pRecord->GetNumSpeakers() < ConversationRecord::kMaxSpeakers",
                      CONVERSATION_FILE, "AddSpeaker", 0x145,
                      "Too many speakers in a single conversation!");
        const I32 iSpeaker = sub_06fd020(pObj->field_a8);
        RECON_ASSERTF(iSpeaker < 0, "iSpeaker < 0", CONVERSATION_FILE, "AddSpeaker", 0x148,
                      "Attempt to add the same speaker (%s) more than once to a single conversation\n"
                      "Conversation: %s, dialog: %s%s",
                      "", "", "", pokeThrough ? " (poke-thru)" : "");
        const U32 n = m_pRecord->GetNumSpeakers();
        m_pRecord->m_speakers[n] = pObj->field_a8;
        m_pRecord->m_numSpeakers = n + 1;
        RECON_ASSERTF(m_pRecord->GetNumSpeakers() <= m_pRecord->GetNumValidSpeakers(),
                      "m_pRecord->GetNumSpeakers() <= m_pRecord->GetNumValidSpeakers()",
                      CONVERSATION_FILE, "AddSpeaker", 0x14d,
                      "Added more speakers to conversation than expected!");
        m_pRecord->m_started = 1;
        if (pokeThrough)
            m_pRecord->m_pokeThrough = 1;
        RECON_ASSERTF(!m_pRecord->IsPokeThrough() || m_pRecord->GetNumSpeakers() == 1,
                      "!m_pRecord->IsPokeThrough() || m_pRecord->GetNumSpeakers() == 1",
                      CONVERSATION_FILE, "AddSpeaker", 0x155,
                      "Attempt to add more than one speaker to a poke-through dialog!");
    }
}

// @func 0x006fd440
// Remove a speaker: the last one moves into its slot.  Returns whether it was present.
bool ConversationHandle::sub_06fd440(const NdGameObject* pObj)
{
    Unk_ConversationScopedLock lock;
    const I32 i = sub_06fd020(pObj->field_a8);
    if (i < 0)
        return false;
    --m_pRecord->m_numSpeakers;
    m_pRecord->m_speakers[i] = m_pRecord->m_speakers[m_pRecord->m_numSpeakers];
    return true;
}

// @func 0x006fd530
U32 ConversationHandle::GetNumSpeakers() const
{
    Unk_ConversationScopedLock lock;
    U32 n = 0;
    if (Unk_IsValidNoLock(*this)) {
        RECON_ASSERTF(m_pRecord->IsStarted(), "m_pRecord->IsStarted()", CONVERSATION_FILE,
                      "GetNumSpeakers", 0x179,
                      "Attempt to call ConversationHandle::GetNumSpeakers() before at least one "
                      "speaker has been added");
        n = m_pRecord->GetNumSpeakers();
    }
    return n;
}

// @func 0x006fd630
U32 ConversationHandle::GetNumValidSpeakers() const
{
    Unk_ConversationScopedLock lock;
    U32 n = 0;
    if (Unk_IsValidNoLock(*this)) {
        RECON_ASSERTF(m_pRecord->AreValidSpeakerBitsSet(), "m_pRecord->AreValidSpeakerBitsSet()",
                      CONVERSATION_FILE, "GetNumValidSpeakers", 0x186,
                      "Attempt to call ConversationHandle::GetNumValidSpeakers() before "
                      "SetValidSpeakerBits() called");
        n = m_pRecord->GetNumValidSpeakers();
    }
    return n;
}

// @func 0x006fd740
U32 ConversationHandle::GetValidSpeakerBits() const
{
    Unk_ConversationScopedLock lock;
    U32 bits = 0;
    if (Unk_IsValidNoLock(*this)) {
        RECON_ASSERTF(m_pRecord->AreValidSpeakerBitsSet(), "m_pRecord->AreValidSpeakerBitsSet()",
                      CONVERSATION_FILE, "GetValidSpeakerBits", 0x193,
                      "Attempt to call ConversationHandle::GetValidSpeakerBits() before "
                      "SetValidSpeakerBits() called");
        bits = m_pRecord->m_validSpeakerBits;
    }
    return bits;
}

// @func 0x006fd850
NdGameObject* ConversationHandle::GetSpeaker(I32 i) const
{
    Unk_ConversationScopedLock lock;
    NdGameObject* pSpeaker = NULL;
    if (Unk_IsValidNoLock(*this)) {
        RECON_ASSERTF(i >= 0 && (U32)i < m_pRecord->GetNumSpeakers(),
                      "i >= 0 && i < m_pRecord->GetNumSpeakers()", CONVERSATION_FILE, "GetSpeaker",
                      0x1a8, "ConversationHandle::GetSpeaker(): index out of range (%d/%u)", i,
                      m_pRecord->GetNumSpeakers());
        pSpeaker = Unk_GetActiveSpeaker(m_pRecord->m_speakers[i]);
    }
    return pSpeaker;
}

// @func 0x006fd9b0
StringId32 ConversationHandle::GetSpeakerId(I32 i) const
{
    Unk_ConversationScopedLock lock;
    StringId32 id = 0;
    if (Unk_IsValidNoLock(*this)) {
        RECON_ASSERTF(i >= 0 && (U32)i < m_pRecord->GetNumSpeakers(),
                      "i >= 0 && i < m_pRecord->GetNumSpeakers()", CONVERSATION_FILE, "GetSpeakerId",
                      0x1b5, "ConversationHandle::GetSpeaker(): index out of range (%d/%u)", i,
                      m_pRecord->GetNumSpeakers());
        id = m_pRecord->m_speakers[i];
    }
    return id;
}

// @func 0x006fdad0
// The object passed to sub_06fcd00 (record +0x54), while active.
NdGameObject* ConversationHandle::sub_06fdad0() const
{
    Unk_ConversationScopedLock lock;
    NdGameObject* pObj = NULL;
    if (Unk_IsValidNoLock(*this))
        pObj = Unk_GetActiveSpeaker(m_pRecord->field_54);
    return pObj;
}

// @func 0x006fdbb0
bool ConversationHandle::sub_06fdbb0(StringId32 speakerId) const
{
    Unk_ConversationScopedLock lock;
    return Unk_IsValidNoLock(*this) && speakerId != 0 && m_pRecord->FindSpeaker(speakerId) >= 0;
}

// @func 0x006fdc80
bool ConversationHandle::sub_06fdc80(const NdGameObject* pObj) const
{
    Unk_ConversationScopedLock lock;
    return Unk_IsValidNoLock(*this) && pObj != NULL && m_pRecord->FindSpeaker(pObj->field_a8) >= 0;
}

// @func 0x006fdd60
// The record's vox parameter block, or the empty one.
Unk_Conversation* sub_06fdd60(const ConversationHandle* pHandle)
{
    Unk_ConversationScopedLock lock;
    Unk_Conversation* pParams = &g_16207b0;
    if (Unk_IsValidNoLock(*pHandle))
        pParams = &pHandle->m_pRecord->m_params;
    return pParams;
}

// @func 0x006fde20
int8_t ConversationHandle::GetExclusiveTo() const
{
    Unk_ConversationScopedLock lock;
    U8 value = 0xff;
    if (Unk_IsValidNoLock(*this)) {
        RECON_ASSERTF(m_pRecord->AreParamsSet(), "m_pRecord->AreParamsSet()", CONVERSATION_FILE,
                      "GetExclusiveTo", 0x1f2,
                      "ConversationHandle::GetExclusiveTo() called before SetVoxParams()");
        value = m_pRecord->field_5b;
    }
    return (int8_t)value;
}

// @func 0x006fdf30
int8_t ConversationHandle::sub_06fdf30() const
{
    Unk_ConversationScopedLock lock;
    U8 value = 0xff;
    if (Unk_IsValidNoLock(*this))
        value = m_pRecord->field_5c;
    return (int8_t)value;
}

// @func 0x006fdfe0
// Clear every record; when allocation context 0x2c exists, create and register the observer.
void sub_06fdfe0()
{
    {
        Unk_ConversationScopedLock lock;
        for (U32 i = 0; i < kMaxConversations; ++i)
            g_16207e0[i].sub_06fc830();
    }
    if (sub_0c7d010(0x2c) != 0) {
        g_1622048 = new Unk_ConversationObserver;
        sub_0bba720(g_1622048);
    }
}

// @func 0x006fe130
// Take a free record for hConversation (releasing what it held) with a new id; the handle is
// left empty when all records are in use.
void ConversationHandle::Create(ConversationHandle& hConversation, U32 key)
{
    Unk_ConversationScopedLock lock;
    U32 iRec;
    for (iRec = 0; iRec < kMaxConversations; ++iRec)
        if (g_16207e0[iRec].m_id == 0)
            break;
    const bool found = iRec < kMaxConversations;
    RECON_ASSERTF(found, "iRec < kMaxConversations", CONVERSATION_FILE, "Create", 0x251,
                  "ConversationHandle::Create(): Too many conversations -- ask a programmer to "
                  "increase the max (currently %d)", (int)kMaxConversations);
    if (Unk_IsValidNoLock(hConversation)) {
        RECON_ASSERT(hConversation.m_pRecord->GetRefCount() > 0,
                     "hConversation.m_pRecord->GetRefCount() > 0", CONVERSATION_FILE, "Create", 0x255);
        if (--hConversation.m_pRecord->m_refCount == 0)
            hConversation.DestroyNoLock();
    }
    if (found) {
        if (++g_1622000 == 0)
            ++g_1622000;
        const U32 id = g_1622000;
        ConversationRecord& record = g_16207e0[iRec];
        record.sub_06fc830();
        record.m_key = key;
        record.m_id = id;
        hConversation.m_pRecord = &record;
        ++record.m_refCount;
        hConversation.m_id = id;
    } else {
        hConversation.m_pRecord = NULL;
        hConversation.m_id = 0;
    }
}

// @func 0x006fe3b0
// Among the other started conversations (any faction for 0xff, else the friends of faction),
// the highest signed +0x5c value, skipping the values 9, 10, 11, 15 and 16 [V mask 0x18e00];
// its key goes to *pOutKey.  pSelf is excluded only when its parameters and valid speaker bits
// are set.  Returns -1 when none.
I32 sub_06fe3b0(U8 faction, const ConversationHandle* pSelf, U32* pOutKey)
{
    Unk_ConversationScopedLock lock;
    const ConversationRecord* pSelfRec = NULL;
    if (Unk_IsValidNoLock(*pSelf) && pSelf->m_pRecord->AreParamsSet() &&
        pSelf->m_pRecord->AreValidSpeakerBitsSet())
        pSelfRec = pSelf->m_pRecord;

    int8_t best = -1;
    for (U32 i = 0; i < kMaxConversations; ++i) {
        const ConversationRecord& record = g_16207e0[i];
        if (record.m_id == 0 || &record == pSelfRec || record.m_numSpeakers == 0)
            continue;
        if (faction != 0xff && !g_1645f10.sub_07ce520(record.m_faction, faction))
            continue;
        const int8_t value = (int8_t)record.field_5c;
        switch (value) {
        case 9:
        case 10:
        case 11:
        case 15:
        case 16:
            break;
        default:
            if (best < value) {
                best = value;
                *pOutKey = record.m_key;
            }
            break;
        }
    }
    return best;
}

// @func 0x006fe590
I32 sub_06fe590(const ConversationHandle* pSelf, U32* pOutKey)
{
    return sub_06fe3b0(0xff, pSelf, pOutKey);
}

// @func 0x006fe5b0
// For every other started conversation (any faction for 0xff, else the friends of faction)
// whose object (+0x54) is active and whose +0x5c is at most priority, call the object's vox
// controller slot +0xd0 with a handle to it, after the lock is released.
void KillAllFactionConversationsExcept(const ConversationHandle* pExcept, int8_t priority, U8 faction)
{
    ConversationHandle         handles[kMaxConversations];
    Unk_ConversationProcHandle processes[kMaxConversations];
    U32 count = 0;
    {
        Unk_ConversationScopedLock lock;
        for (U32 i = 0; i < kMaxConversations; ++i) {
            ConversationRecord& record = g_16207e0[i];
            if (record.m_id == 0 || record.m_numSpeakers == 0 || &record == pExcept->m_pRecord)
                continue;
            RECON_ASSERT(record.GetRefCount() > 0, "record.GetRefCount() > 0", CONVERSATION_FILE,
                         "KillAllFactionConversationsExcept", 0x2cd);
            if (faction != 0xff && !g_1645f10.sub_07ce520(record.m_faction, faction))
                continue;
            NdGameObject* pObj = Unk_GetActiveSpeaker(record.field_54);
            if (pObj == NULL)
                continue;
            if ((int8_t)record.field_5c > priority)
                continue;
            handles[count].CopyNoLock(record);
            processes[count].m_pRec = pObj->m_pHandle;
            processes[count].m_id = pObj->field_8c;
            ++count;
        }
    }
    for (U32 i = 0; i < count; ++i) {
        Process* p = Unk_ProcessFromHandle(processes[i].m_pRec, processes[i].m_id);
        if (p)
            Unk_GetVoxCtrl((NdGameObject*)p)->vf_d0(&handles[i]);
    }
}

// @func 0x006ff670
// Whether a started conversation with +0x08 == key exists whose faction is friendly with
// faction and whose object (+0x54) is active.
bool sub_06ff670(U32 key, U8 faction)
{
    Unk_ConversationScopedLock lock;
    for (U64 i = 0; i < kMaxConversations; ++i) {
        const ConversationRecord& record = g_16207e0[i];
        if (record.m_id != 0 && record.field_08 == key && record.m_numSpeakers != 0 &&
            g_1645f10.sub_07ce520(record.m_faction, faction) &&
            Unk_GetActiveSpeaker(record.field_54) != NULL)
            return true;
    }
    return false;
}

// @func 0x006ff7a0
// The first started conversation with key whose object (+0x54) is active: call that object's
// vox controller slot +0xd0 with a handle to it, after the lock is released.
void sub_06ff7a0(U32 key)
{
    ConversationHandle         hConv;
    Unk_ConversationProcHandle hProc;
    {
        Unk_ConversationScopedLock lock;
        for (U64 i = 0; i < kMaxConversations; ++i) {
            ConversationRecord& record = g_16207e0[i];
            if (record.m_id == 0 || record.m_numSpeakers == 0 || record.m_key != key)
                continue;
            NdGameObject* pObj = Unk_GetActiveSpeaker(record.field_54);
            if (pObj) {
                hConv.CopyNoLock(record);
                hProc.m_pRec = pObj->m_pHandle;
                hProc.m_id = pObj->field_8c;
                break;
            }
        }
    }
    if (Unk_IsValidNoLock(hConv)) {
        Process* p = Unk_ProcessFromHandle(hProc.m_pRec, hProc.m_id);
        if (p)
            Unk_GetVoxCtrl((NdGameObject*)p)->vf_d0(&hConv);
    }
}

// @func 0x006ff9e0
void sub_06ff9e0(const ConversationHandle* pExcept, int8_t priority)
{
    KillAllFactionConversationsExcept(pExcept, priority, 0xff);
}

// @func 0x006ff9f0
// Debug dump on channel 2 of the records before the first free one (at least one line).
void sub_06ff9f0()
{
    Unk_ConversationScopedLock lock;
    I32 n = kMaxConversations;
    // Q14: index from kMaxConversations - 1 and a 32-bit print loop give the original's loop
    // counters (ecx from 0x40, lea r14d,[rcx-1]; movsxd of the count) [V 0x6ffa95, 0x6ffab9].
    for (I64 i = kMaxConversations - 1; i >= 0; --i)
        if (g_16207e0[i].m_id == 0)
            n = (I32)i;
    n = n != 0 ? n : 1;
    for (I32 i = 0; i < n; ++i) {
        const ConversationRecord& record = g_16207e0[i];
        sub_0c84610(2);
        sub_0c84640("[%3u] '%s (%u) ref=%u  dlg='%s vox='%s\n", (U32)i, "", record.m_id,
                    (U32)record.m_refCount, "", "");
        if (record.m_numSpeakers != 0) {
            sub_0c84610(2);
            sub_0c84640("      speakers: %s %s %s %s\n", "", "", "", "");
        }
    }
}

// @func 0x006ffb60 sym=_ZN24Unk_ConversationObserverD2Ev
// @func 0x006ffb70 sym=_ZN24Unk_ConversationObserverD0Ev
Unk_ConversationObserver::~Unk_ConversationObserver()
{
}

// @func 0x006ffb80 sym=_ZN24Unk_ConversationObserver5vf_30Ej21Unk_ScriptObserverArglmm
// Relocate the record pointers +0x10 and +0x18 that lie in [lo, hi).
void Unk_ConversationObserver::vf_30(uint32_t, Unk_ScriptObserverArg, I64 delta, uintptr_t lo,
                                     uintptr_t hi)
{
    Unk_ConversationScopedLock lock;
    for (U32 i = 0; i < kMaxConversations; ++i) {
        ConversationRecord& record = g_16207e0[i];
        if (record.m_id == 0)
            continue;
        char* q = (char*)record.field_10;
        if (q < (char*)hi && q >= (char*)lo && q)
            record.field_10 = (Unk_ConversationDialog*)(q + delta);
        q = (char*)record.field_18;
        if (q < (char*)hi && q >= (char*)lo && q)
            record.field_18 = q + delta;
    }
}
