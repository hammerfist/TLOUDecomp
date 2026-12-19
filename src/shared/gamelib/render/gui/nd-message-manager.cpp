// shared/src/gamelib/render/gui/nd-message-manager.cpp (TU 856, 0x840f50..0x8452cc, 61 functions).
// Reconstructed by render-43; constructor 0x840f90 by render-84.  Path from the
// unique-cpp-path-string of the TU (tlou.py func).
//
// The on-screen message manager: the object at g_1524a70 +0x78 (type Unk_NdMessageManager,
// polymorphic, vtable vt_14e43e0 with 12 slots; the game derives from it [I]) shows up to four
// messages at once (m_slots).  Every known message is an Unk_NdMessage in the hash table
// g_1677038 (corelib/containers/hashtable.h, 0x114 nodes), keyed by its id and pointing to its
// DC definition (Unk_NdMessageDef).  Script natives and the console commands "message" and
// "kill-message" spawn, despawn, enable, disable, hide and unhide messages.  A script observer
// (vtable vt_14e4390, key 0xa869c2ad) at +0x68 hides all messages when scripts reload.
//
// Names with image evidence: the $script:: natives and $cmd:: commands (registration records
// and command strings in the static initialiser).  Everything else is sub_/Unk_/INFERRED.
//
// The manager, message and definition types are in unk/nd-message-manager.h (moved there by
// render-1 for the game's derived manager in TU 607; unk/movie.h forward-declares the manager).
//
// The constructor 0x840f90 was added by render-84: the joypad member (+0xd0) is constructed
// through the Unk_PlayerJoypad constructor symbol (declared in unk/gamelib-player.h) because the
// class is still file-local to nd-player-joypad.cpp (TU 800).  All 61 functions are present.
// The text-draw parameters are the shared Unk_HudTextParams (unk/ndlib-gui.h), whose +0xa0
// holds a glyph callback here (0x843695); the shared view splits it as m_94[3] / m_a4.
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <math.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/movie.h"            // Unk_NdMessageManager, sub_0841560, sub_0842020
#include "unk/startup.h"          // g_1524a70, PushAllocator, PopAllocator, Unk_AllocContext
#include "unk/process.h"          // Clock
#include "unk/script.h"           // EvalEx, LookupPointer, StringToStringId, sub_0bc3b70, sub_0bba720
#include "unk/gamelib-script.h"   // ScriptArgIterator, Unk_SV, RECON_REGISTER_NATIVE
#include "unk/ndlib-io.h"         // g_1520720, sub_09ada40, sub_0bcb980, sub_0bca420, g_179f820
#include "unk/hashtable.h"        // Unk_HashTable
#include "unk/gamelib-player.h"   // Unk_PlayerJoypad
#include "unk/corelib-memory.h"   // sub_0c7d290
#include "unk/process-handle.h"    // Unk_ProcessHandle
#include "unk/render.h"           // Unk_WindowContext
#include "unk/ndlib-util.h"       // sub_0bedd70
#include "unk/level.h"            // Unk_GetGameIface
#include "unk/bound-frame.h"      // BoundFrame, Locator
#include "unk/ndlib-gui.h"        // Unk_HudTextParams, sub_0bae030
#include "unk/text.h"             // sub_0be50f0, g_1a89460
#include "unk/sfx-process.h"      // sub_07033f0
#include "unk/nd-message-manager.h"   // the manager and message types

#define NMM_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/render/gui/nd-message-manager.cpp"


// ---------------------------------------------------------------------------
// Types (file-local; INFERRED layouts, offsets [V] at the addresses given)
// ---------------------------------------------------------------------------

// Unk_NdMessageDef, Unk_NdMessage, Unk_NdMessageSlot, the script observer classes and
// Unk_NdMessageManager are in unk/nd-message-manager.h (moved by render-1 so that the
// game's derived manager in TU 607 can use them).

// Object at g_1524a70 +0x60 (pad output: rumble / light bar / prompts [I]); file-local copy of
// the view in nd-script-funcs.cpp.  Byte +0x18 bit 1 gates message drawing [V 0x842e82].
class Unk_PadOutput
{
public:
    virtual void vf_00(); virtual void vf_08(); virtual void vf_10(); virtual void vf_18();
    virtual void vf_20(); virtual void vf_28(); virtual void vf_30();
    virtual void vf_38(U32 id, float f);   // +0x38 [V 0x84327b]
};

// One glyph run given to the text callback (0x843c20) and to sub_0bac160 (TU 1361).  Only the
// fields read here are named; 0x96 bytes are copied [V 0x843c95].
struct Unk_NdTextRun
{
    float                m_x;           // +0x00
    float                m_y;           // +0x04
    uint8_t              pad_08[0x18];
    float                m_scale[2];    // +0x20
    uint32_t             m_color;       // +0x28 low byte alpha
    uint8_t              pad_2c[4];
    uint32_t             m_font;        // +0x30 font index (g_1a7bc10[]) [V dword 0x843c3a]
    uint32_t             m_34;          // +0x34 (alignment in the vf_20 layout)
    const struct Unk_NdMessage* m_pMsg; // +0x38 user pointer (the message, set by vf_00 at 0x84369c)
    uint8_t              pad_40[0x54];
    uint16_t             m_char;        // +0x94 character code (sub_0ba5520 key)
    uint8_t              pad_96[2];
};
static_assert(sizeof(Unk_NdTextRun) == 0x98, "Unk_NdTextRun size");

typedef Unk_HashTable<StringId32, Unk_NdMessage> Unk_NdMessageTable;

// The DC list of message definitions (LookupPointer(0xa8ffda9e)) [V 0x841390].
struct Unk_NdMessageDefList
{
    uint32_t                m_count;     // +0x00 (also read by sub_0841540)
    uint8_t                 pad_04[4];
    const Unk_NdMessageDef* m_pDefs;     // +0x08 0x50 bytes each
};

// ---------------------------------------------------------------------------
// Globals (definition order = static initialisation order of 0x8450f0)
// ---------------------------------------------------------------------------
Unk_ScriptNativeRecord g_1677080, g_1677098, g_16770b0, g_16770c8, g_16770e0, g_16770f8, g_1677110,
    g_1677128;
U8 g_1677140[1];   // console command record of "message" (1-byte object [V 0x845268])
U8 g_1677141[1];   // console command record of "kill-message"
Unk_NdMessageTable g_1677038;

// The manager (g_1524a70 +0x78, outside the declared fields of Unk_1524a70).
static inline Unk_NdMessageManager* MsgMgr()
{
    return *(Unk_NdMessageManager**)((char*)&g_1524a70 + 0x78);
}
// Clock at byte offset 'offset' of the frame-timing block (g_1524a70.field_18).
static inline Clock* MsgClockAt(uint64_t offset)
{
    return (Clock*)(offset + (uintptr_t)g_1524a70.field_18);
}
// g_1524a70.field_18 with its clocks (from +0x48) and joypads (0x310 bytes each, from +0x830) as
// arrays [V 0x8429a5, 0x8429d3].
struct MsgPad { uint8_t m_bytes[0x310]; };
struct MsgClockAndPadView
{
    uint8_t pad_000[0x48];
    Clock   m_clocks[8];                                  // +0x048
    uint8_t pad_288[0x830 - 0x48 - 8 * sizeof(Clock)];
    MsgPad  m_pads[4];                                    // +0x830
};
static inline MsgClockAndPadView* MsgView() { return (MsgClockAndPadView*)g_1524a70.field_18; }
// The message of an id, or NULL (inlined hash-table find [V 0x8415e0]).
// Clock of a definition (sub_0841c50 inlined).
static inline Clock* MsgDefClock(const Unk_NdMessageDef* def)
{
    const uint32_t idx = (def->m_flags & 3) ? 3 : (~(def->m_flags >> 4) & 1);
    return &MsgView()->m_clocks[idx];
}

static inline Unk_NdMessage* MsgFind(StringId32 id)
{
    Unk_NdMessageTable::Iter it = g_1677038.Find(id);
    return it.node != g_1677038.EndNode() ? &it.node->value : NULL;
}
// Local lookup key for this TU's message wrappers. The table stores plain StringId32 values.
struct MsgKey
{
    StringId32 id;
    MsgKey(StringId32 value) : id(value) {}
};

// Q14: Use the ID object for both hashing and the equality check.
static inline Unk_NdMessageTable::Iter MsgLookup(MsgKey key)
{
    uint32_t hash = sub_0c685e0(&key, sizeof(key), 0x811c9dc5u);
    auto& table = g_1677038;
    auto bucket = &table.m_buckets[(int32_t)(hash % table.m_numBuckets)];
    for (auto node = *bucket; node; node = node->next) {
        if (node->key == key.id)
            return {bucket, node};
    }
    return table.End();
}

static inline Unk_NdMessage* MsgFindEntry(MsgKey key)
{
    auto it = MsgLookup(key);
    return it.node != g_1677038.EndNode() ? &it.node->value : NULL;
}

// Slot copy of the 0x14 data bytes (the 4 padding bytes are not copied [V 0x8418e5]).
static inline void MsgSlotCopy(Unk_NdMessageSlot* d, const Unk_NdMessageSlot* s)
{
    d->m_pMsg = s->m_pMsg;
    d->m_frame = s->m_frame;
    d->m_done = s->m_done;
    d->m_time = s->m_time;
}

void sub_0841270(Unk_NdMessageManager* self);
bool sub_08436f0(Unk_NdMessageManager* self, Unk_NdMessage* pMsg);
float sub_0843c20(Unk_NdMessageManager* self, void* ctx, Unk_NdTextRun* pRun);
float sub_0843b30(void* ctx, Unk_NdTextRun* pRun);
bool sub_0842950(Unk_NdMessageManager* self, const Unk_NdMessage* pMsg);
void sub_0841c80(Unk_NdMessageManager* self, uint32_t slot);
bool sub_0841650(Unk_NdMessageManager* self, Unk_NdMessage* pMsg);
Unk_ScriptValue sub_0844740(int argc, Unk_ScriptValue* argv, const void* self);
Unk_ScriptValue sub_0844be0(int argc, Unk_ScriptValue* argv, const void* self);

// ---------------------------------------------------------------------------

// @func 0x00840f50 sym=_ZN21Unk_NdMessageObserverC2Ev
Unk_NdMessageObserver::Unk_NdMessageObserver() : Unk_ScriptObserver("", 0, "", 0xa869c2ad)
{
}

// @func 0x00840f90 sym=_ZN20Unk_NdMessageManagerC2Ev
// Constructor (render-84).  Called by the TU 607 derived constructors [V 0x6133a9, 0x6147a0].
// The observer constructor (0x840f50) is inlined [V 0x841036..0x841051]; the slots are built
// first by the inline Unk_NdMessageSlot constructor (unk/nd-message-manager.h).
// The joypad at +0xd0 is constructed through its symbol (unk/gamelib-player.h, render-84): the
// class is file-local to nd-player-joypad.cpp.  UNRESOLVED: once Unk_PlayerJoypad is in a shared
// header, make m_joypad a Unk_PlayerJoypad member (the call then comes from the member
// initialisation, between m_bc and m_1b0, as in the image).
Unk_NdMessageManager::Unk_NdMessageManager()
    : m_98(false), m_99(0), m_9a(0), m_9b(1), m_9c(0), m_ac(0), m_b0(0), m_b4(0), m_b8(-1.0f),
      m_bc(0.0f)
{
    sub_07bd720(m_joypad);   // Unk_PlayerJoypad::Unk_PlayerJoypad [V call 0x84109a]
    m_1b0 = 0;
    m_1b8 = 0;
    m_1c0 = 0xc0000000;      // "not frozen" marker (compared by sub_08421f0)
    m_1c4 = false;
    for (uint32_t i = 0; i < 4; i++)
        m_slots[i].m_pMsg = NULL;
    m_a8 = 0;
    m_a4 = 0;
    m_a0 = 0;
}

// @func 0x00841110
// Initialise: under allocator context 0x13, the message table (kMaxMessageInstances [N] 0x114
// nodes), the messages (sub_0841270), the script observer and the joypad view (pad 0).
void sub_0841110(Unk_NdMessageManager* self)
{
    Unk_AllocContext ctx;
    ctx.field_00 = 0x13;
    PushAllocator(&ctx, "", 0, "");
    g_1677038.Init(0x114, "", 0, "");
    sub_0841270(self);
    sub_0bba720(&self->m_observer);
    sub_07be240(0.3f, 1.0f, (Unk_PlayerJoypad*)self->m_joypad, 0, 0);
    PopAllocator();
}

// @func 0x00841270
// 'RegisterMessages' [N assert function]: empty the table, then add one message per definition
// of the DC list LookupPointer(0xa8ffda9e) ({count, definitions of 0x50 bytes}), count from the
// definition, +0x3e from definition flag 2.  Duplicate ids and a full table assert.
void sub_0841270(Unk_NdMessageManager* self)
{
    (void)self;
    // Inlined clear: a walk over all nodes with no effect, then the pool relinked and the
    // buckets emptied.
    Unk_NdMessageTable::Iter it = g_1677038.Begin();
    Unk_NdMessageTable::Node* end = g_1677038.EndNode();
    for (Unk_NdMessageTable::Node* n = it.node; n != end;) {
        if (n)
            n = n->next;
        while (!n)
            n = *++it.bucket;
    }
    g_1677038.RelinkPool();
    memset(g_1677038.m_buckets, 0, (size_t)(int64_t)(int32_t)g_1677038.m_numBuckets * 8);

    const Unk_NdMessageDefList* list = (const Unk_NdMessageDefList*)LookupPointer(0xa8ffda9e);
    if (!list)
        return;
    for (uint32_t i = 0; i < list->m_count; ++i) {
        const Unk_NdMessageDef* def = &list->m_pDefs[i];
        Unk_NdMessage msg = Unk_NdMessage();
        msg.m_pDef = def;
        msg.m_count = def->m_14;
        if (def->m_flags & 2)
            msg.m_3e = 1;
        if (MsgFind(def->m_id)) {
            RECON_ASSERTF(false, "false", NMM_FILE, "RegisterMessages", 0x82,
                          "DUPLICATE MESSAGE ID %s - messages need unique names\n", "");
        } else if (g_1677038.m_pDeadList) {
            g_1677038.Insert(def->m_id, msg, 0);
        } else {
            RECON_ASSERTF(false, "false", NMM_FILE, "RegisterMessages", 0x7d,
                          "TOO MANY MESSAGES - increase kMaxMessageInstances");
        }
    }
}

// @func 0x00841540
// Maximum number of messages: the int at LookupPointer(0xa8ffda9e), 0x114 when missing.
uint32_t sub_0841540()
{
    const uint32_t* p = (const uint32_t*)LookupPointer(0xa8ffda9e);
    return p ? *p : 0x114;
}

// @func 0x00841560
// Show the message with this id (sub_0841650); false when it was not shown.
bool sub_0841560(Unk_NdMessageManager* self, uint32_t sid)
{
    return sub_0841650(self, MsgFindEntry(sid));
}

// @func 0x008415e0
// The message with this id, or NULL.  No callers (out-of-line copy of the inlined find).
Unk_NdMessage* sub_08415e0(Unk_NdMessageManager* self, StringId32 id)
{
    (void)self;
    return MsgFindEntry(id);
}

// @func 0x00841650
// Show a message: refused (false) when it is NULL, disabled, has no definition, needs a game
// option that is off (definition flag 0x80000, byte +0x32d9 of the game interface), its
// condition fails, g_1520720 slot +0x38 is set (unless flag 0x200000), it must be alone (flag
// 0x1000000) but a slot is in use, or vf_08 refuses.  A message with no shows left
// (count 0, not -1) is not shown but reported as shown.  Otherwise its count is decremented,
// slots showing the same definition are cleared (each one gives a show back), the remaining
// slots are packed and, with four in use, one slot is hidden and dropped.  The message goes in
// front (flag 4 or id 0xc0fb07f5) or after the others.
bool sub_0841650(Unk_NdMessageManager* self, Unk_NdMessage* pMsg)
{
    if (!pMsg)
        return false;
    if (pMsg->m_flags & 1)
        return false;
    if (pMsg->m_count != -1 && pMsg->m_count <= 0)
        return true;
    const Unk_NdMessageDef* def = pMsg->m_pDef;
    if (!def)
        return false;
    if ((def->m_flags & 0x80000) && !*((const uint8_t*)g_1524a70.field_00 + 0x32d9))
        return false;
    if (def->m_20) {
        Unk_ScriptValue arg;
        arg.m_ptr = (void*)def;
        if (EvalEx(def->m_20, 1, &arg).m_i32 == 0)
            return false;
    }
    const bool busy = g_1520720->vtbl->slot_38(g_1520720);
    if (busy && !(def->m_flags & 0x200000))
        return false;
    if (def->m_flags & 0x1000000) {
        if (self->m_slots[0].m_pMsg || self->m_slots[1].m_pMsg || self->m_slots[2].m_pMsg ||
            self->m_slots[3].m_pMsg)
            return false;
    }
    if (!self->vf_08(pMsg))
        return false;

    if (pMsg->m_count > 0)
        --pMsg->m_count;
    pMsg->m_flags &= ~2u;
    pMsg->m_10 = 0;
    pMsg->m_3d = 0;
    const uint32_t clockIdx = (def->m_flags & 3) ? 3 : (~(def->m_flags >> 4) & 1);
    const int32_t frame = MsgClockAt(0x48 + clockIdx * 0x48)->m_frame;
    float time = 0.0f;

    // Clear the slots that show the same definition.
    for (uint32_t i = 0; i < 4; ++i) {
        Unk_NdMessageSlot* s = &self->m_slots[i];
        if (!s->m_pMsg || s->m_pMsg->m_pDef->m_id != def->m_id)
            continue;
        if (def->m_08 < 0.0f)
            time = s->m_time;
        s->m_pMsg = NULL;
        if (pMsg->m_count != -1)
            ++pMsg->m_count;
    }
    // Pack the slots in use.
    uint32_t n = 0;
    for (uint32_t i = 0; i < 4; ++i) {
        if (!self->m_slots[i].m_pMsg)
            continue;
        MsgSlotCopy(&self->m_slots[n], &self->m_slots[i]);
        if (n != i)
            self->m_slots[i].m_pMsg = NULL;
        ++n;
    }
    if (n > 3) {
        // Oldest slot: the smallest frame below 0x70000000.
        int32_t best = -1;
        int32_t oldest = 0x70000000;
        for (int32_t i = 0; i < 4; ++i)
            if (self->m_slots[i].m_frame < oldest) {
                oldest = self->m_slots[i].m_frame;
                best = i;
            }
        // As compiled: the found index is reduced to min(best, 0), so slot 0 is the one hidden
        // and dropped whenever any slot qualifies (INFERRED: original bug).
        const int32_t victim = best < 0 ? best : 0;
        sub_0841c80(self, (uint32_t)victim);
        if ((uint32_t)victim < 4) {
            // Original bug kept: the shift runs up to i = 3 and so reads one slot past the
            // array (the first 0x14 bytes of m_observer) into slot 3, cleared just after.
            for (int32_t i = victim; i < 4; ++i)
                MsgSlotCopy(&self->m_slots[i], &self->m_slots[i + 1]);
        }
        n = 3;
        self->m_slots[3].m_pMsg = NULL;
    }
    if ((def->m_flags & 4) || def->m_id == 0xc0fb07f5) {
        MsgSlotCopy(&self->m_slots[3], &self->m_slots[2]);
        MsgSlotCopy(&self->m_slots[2], &self->m_slots[1]);
        MsgSlotCopy(&self->m_slots[1], &self->m_slots[0]);
        self->m_slots[0].m_pMsg = pMsg;
        self->m_slots[0].m_frame = frame;
        self->m_slots[0].m_time = time;
        self->m_slots[0].m_done = false;
    } else {
        self->m_slots[n].m_pMsg = pMsg;
        self->m_slots[n].m_frame = frame;
        self->m_slots[n].m_time = time;
        self->m_slots[n].m_done = false;
    }
    return true;
}

// @func 0x00841af0
// Show the message with this id after setting its +0x18.  Original behaviour kept: a missing
// id is not checked (the store goes to NULL +0x18).
bool sub_0841af0(Unk_NdMessageManager* self, StringId32 id, uint32_t a)
{
    Unk_NdMessage* pMsg = MsgFindEntry(id);
    pMsg->m_18 = a;
    return sub_0841650(self, pMsg);
}

// @func 0x00841b80
// Show the message with this id for an owner process, with +0x18 and +0x1c; +0x34 is
// cleared unless it is the message of slot 0 with +0x18 still 0.  False when the id is unknown.
bool sub_0841b80(Unk_NdMessageManager* self, Unk_ProcessHandle owner, StringId32 id, uint32_t b, uint32_t c)
{
    Unk_NdMessage* pMsg = MsgFind(id);
    if (!pMsg)
        return false;
    if (pMsg->m_18 != 0 || pMsg != self->m_slots[0].m_pMsg) {
        pMsg->m_34 = 0.0f;
        pMsg->m_38 = 0;
    }
    pMsg->m_18 = b;
    pMsg->m_1c = c;
    pMsg->m_hOwner = owner.m_pRec;
    pMsg->m_ownerId = owner.m_id;
    pMsg->m_3c = c == 0x59e315d9;
    return sub_0841650(self, pMsg);
}

// @func 0x00841c50
// Clock of a definition: 3 when flag bits 0-1 are set, else 1 without flag 0x10, else 0.
Clock* sub_0841c50(Unk_NdMessageManager* self, const Unk_NdMessageDef* def)
{
    (void)self;
    const uint32_t idx = (def->m_flags & 3) ? 3 : (~(def->m_flags >> 4) & 1);
    return (Clock*)((char*)g_1524a70.field_18 + 0x48) + idx;   // clock array at +0x48, 0x48 bytes each
}

// @func 0x00841c80
// Hide slot 'slot' (0..3): unpause the five game clocks if the message paused them, call vf_58
// and the definition's hide lambda, then mark the slot done (also when it is empty).
void sub_0841c80(Unk_NdMessageManager* self, uint32_t slot)
{
    if (slot > 3)
        return;
    Unk_NdMessage* pMsg = self->m_slots[slot].m_pMsg;
    if (pMsg && pMsg->m_pDef) {
        const Unk_NdMessageDef* def = pMsg->m_pDef;
        if (pMsg->m_3f && self->m_98) {
            self->m_98 = false;
            pMsg->m_3f = false;
            MsgClockAt(0x90)->sub_0a74da0();
            MsgClockAt(0x48)->sub_0a74da0();
            MsgClockAt(0x1b0)->sub_0a74da0();
            MsgClockAt(0x1f8)->sub_0a74da0();
            MsgClockAt(0xd8)->sub_0a74da0();
        }
        self->vf_58(def, slot);
        if (def->m_28) {
            Unk_ScriptValue arg;
            arg.m_ptr = (void*)def;
            EvalEx(def->m_28, 1, &arg);
        }
    }
    self->m_slots[slot].m_done = true;
}

// @func 0x00841d70
// Hide the slots showing the message with this id (the definition is not checked for NULL).
void sub_0841d70(Unk_NdMessageManager* self, StringId32 id)
{
    for (uint32_t i = 0; i < 4; ++i)
        if (self->m_slots[i].m_pMsg && self->m_slots[i].m_pMsg->m_pDef->m_id == id)
            sub_0841c80(self, i);
}

// @func 0x00841e00
// Hide the slots whose message belongs to the owner's process; with an invalid handle, the
// slots whose owner process is gone.
void sub_0841e00(Unk_NdMessageManager* self, Unk_ProcessHandle owner)
{
    if (owner.m_pRec && owner.m_id) {
        for (uint32_t i = 0; i < 4; ++i) {
            const Unk_NdMessage* pMsg = self->m_slots[i].m_pMsg;
            if (!pMsg)
                continue;
            Process* a = Unk_ProcessFromHandle(pMsg->m_hOwner, pMsg->m_ownerId);
            Process* b = Unk_ProcessFromHandle(owner.m_pRec, owner.m_id);
            if (a == b)
                sub_0841c80(self, i);
        }
    } else {
        for (uint32_t i = 0; i < 4; ++i) {
            const Unk_NdMessage* pMsg = self->m_slots[i].m_pMsg;
            if (!pMsg)
                continue;
            if (!Unk_ProcessFromHandle(pMsg->m_hOwner, pMsg->m_ownerId))
                sub_0841c80(self, i);
        }
    }
}

// @func 0x00842020
// Hide all slots ('all'), or those whose definition lacks flag 0x40.
void sub_0842020(Unk_NdMessageManager* self, bool all)
{
    // Q14: select the hide-all pass once so it never needs to read definition flags.
    if (all) {
        for (uint32_t i = 0; i < 4; ++i) {
            const Unk_NdMessage* pMsg = self->m_slots[i].m_pMsg;
            if (pMsg && pMsg->m_pDef)
                sub_0841c80(self, i);
        }
    } else {
        for (uint32_t i = 0; i < 4; ++i) {
            const Unk_NdMessage* pMsg = self->m_slots[i].m_pMsg;
            if (pMsg && pMsg->m_pDef && !(pMsg->m_pDef->m_flags & 0x40))
                sub_0841c80(self, i);
        }
    }
}

// @func 0x00842140
// Hide the slots whose definition has a flag of 'mask'.  No callers.
void sub_0842140(Unk_NdMessageManager* self, uint32_t mask)
{
    for (uint32_t i = 0; i < 4; ++i) {
        const Unk_NdMessage* pMsg = self->m_slots[i].m_pMsg;
        if (pMsg && pMsg->m_pDef && (pMsg->m_pDef->m_flags & mask))
            sub_0841c80(self, i);
    }
}

// @func 0x008421f0
// Per-frame update (called with NULL by 0x3e15): reset the display values, then for each slot
// with a message: hide on a disabled message, a failed condition, vf_38's request, the busy
// state of g_1520720 (unless definition flag 0x200000), the end of the duration (+0x08, with
// the repeat period +0x10), 60 s for untimed messages without buttons, or the dismiss test
// (vf_18 / buttons +0x48, +0x4c after +0x40 s).  While vf_10 is set nothing is shown; while a
// slot was drawn this frame (m_99) the later slots hold their start.  A shown message fades
// its slot time toward 1 (0 when done, freeing the slot at 0) at 4 per second, may pause the
// five game clocks (definition flags 1, or 2 with +0x3e), and is drawn by vf_00.
void sub_08421f0(Unk_NdMessageManager* self, void* ctx)
{
    bool hideAll = false;
    self->vf_38(&hideAll);
    self->m_99 = 0;
    self->m_9a = 0;
    if (self->m_b4)
        return;
    self->m_9c = 0;
    self->m_a0 = 0;
    self->m_a4 = 0;
    self->m_a8 = 0;
    self->m_b8 = -1.0f;
    self->m_bc = 0.0f;
    self->m_c0 = 0.3f;
    self->m_1b0 = 0;
    self->m_1b8 = 0;
    const uint8_t b32 = *(*(const uint8_t* const*)((const char*)&g_1524a70 + 0x10) + 0x32);
    const bool frozen = self->vf_10();
    if (frozen && self->m_1c0 == 0xc0000000)
        self->m_1c0 = *(const uint32_t*)((const char*)g_1524a70.field_18 + 0xa0);

    for (uint32_t i = 0; i < 4; ++i) {
        Unk_NdMessageSlot* pSlot = &self->m_slots[i];
        Unk_NdMessage* pMsg = pSlot->m_pMsg;
        if (!pMsg)
            continue;
        const Unk_NdMessageDef* def = pMsg->m_pDef;
        if (!def)
            continue;
        if (pMsg->m_flags & 1)
            sub_0841c80(self, i);
        Unk_ScriptValue arg;
        arg.m_ptr = (void*)def;
        if (def->m_20 && EvalEx(def->m_20, 1, &arg).m_i32 == 0)
            sub_0841c80(self, i);
        const uint32_t defFlags = def->m_flags;
        if (hideAll)
            sub_0841c80(self, i);
        if (g_1520720->vtbl->slot_38(g_1520720) && !(def->m_flags & 0x200000))
            sub_0841c80(self, i);
        if (frozen)
            continue;

        // Time spent frozen does not count.
        if (!(defFlags & 4) && self->m_1c0 != 0xc0000000 && def->m_id != 0xc0fb07f5)
            pSlot->m_frame += MsgDefClock(def)->m_frame - (int32_t)self->m_1c0;
        if (self->m_99) {
            pSlot->m_frame = MsgDefClock(def)->m_frame;
            continue;
        }
        float t = (float)(MsgDefClock(def)->m_frame - pSlot->m_frame) / 300.0f - def->m_0c;
        if (!(t >= 0.0f))
            continue;
        float duration = def->m_08;
        if (def->m_10 != 0.0f)
            t = fmodf(t, def->m_10 + duration);
        if (duration > 0.0f && t >= duration) {
            sub_0841c80(self, i);
            duration = def->m_08;
        }
        if (duration <= 0.0f && !(def->m_flags & 0x2000003) && def->m_48 == 0 && t > 60.0f && def->m_4c == 0)
            sub_0841c80(self, i);

        BoundFrame target;
        if (self->vf_18(defFlags, &target))
            pMsg->m_3d = 1;
        if (def->m_48) {
            Unk_Joypad* pPad = (Unk_Joypad*)((char*)g_1524a70.field_18 + 0x830);
            if (sub_0a44b40(pPad, def->m_48, false) || (def->m_4c && sub_0a44b40(pPad, def->m_4c, false)))
                pMsg->m_3d = 1;
        }
        if ((t >= def->m_40 || def->m_40 == -1.0f) && pMsg->m_3d) {
            self->vf_50(def, i);
            sub_0841c80(self, i);
        }

        const char* gi = (const char*)g_1524a70.field_00;
        const uint16_t w2ecc = *(const uint16_t*)(gi + 0x2ecc);
        if ((uint8_t)w2ecc)
            continue;
        if (pMsg->m_flags & 2)
            continue;
        if ((defFlags & 4) && *(const uint32_t*)(gi + 0x2eb0) == 0)
            continue;
        if ((defFlags & 8) && !(b32 == 0 && *(const uint32_t*)(gi + 0x2ec4) != 0))
            continue;
        if ((defFlags & 0xc) && w2ecc > 0xff)
            continue;
        if (def->m_30 && EvalEx(def->m_30, 1, &arg).m_i32 == 0)
            continue;
        if (sub_0842950(self, pMsg)) {
            if (defFlags & 8) {
                sub_0841c80(self, i);
                continue;
            }
            // Restart so that the message is 10 s into its time.
            pSlot->m_frame = MsgDefClock(def)->m_frame + 3000 - (int32_t)(300.0f * def->m_0c);
            continue;
        }

        const bool done = pSlot->m_done;
        const float goal = done ? 0.0f : 1.0f;
        float step = 4.0f * MsgDefClock(pSlot->m_pMsg->m_pDef)->m_deltaTime;
        step = step > 0.0f ? step : 0.0f;
        const float cur = pSlot->m_time;
        float delta = goal - cur;
        if (0.0f > delta)
            delta = delta > -step ? delta : -step;
        else
            delta = delta < step ? delta : step;
        pSlot->m_time = cur + delta;
        if (done) {
            if (pSlot->m_time == 0.0f) {
                pSlot->m_pMsg = NULL;
                continue;
            }
        } else if (((def->m_flags & 1) || ((def->m_flags & 2) && pMsg->m_3e)) && !self->m_98) {
            pMsg->m_3e = 0;
            pMsg->m_3f = true;
            self->m_98 = true;
            MsgClockAt(0x90)->sub_0a74d90();
            MsgClockAt(0x48)->sub_0a74d90();
            MsgClockAt(0x1b0)->sub_0a74d90();
            MsgClockAt(0x1f8)->sub_0a74d90();
            MsgClockAt(0xd8)->sub_0a74d90();
        }

        const float savedAlpha = g_1526220;
        if (g_1520720->vtbl->slot_38(g_1520720))
            g_1526220 = 1.0f;
        self->vf_00(ctx, pMsg, pSlot->m_time);
        g_1526220 = savedAlpha;
        if (def->m_08 == 0.0f)
            sub_0841c80(self, i);
    }

    if (!frozen && self->m_1c0 != 0xc0000000)
        self->m_1c0 = 0xc0000000;
    self->vf_40();
}

// @func 0x00842940
// Empty.  No callers.
void sub_0842940()
{
}

// @func 0x00842950
// Time to hide a shown message (definition flag 0x10): for definitions with +0x04 0 or
// 0xf114b39d, when bit 1 of joypad byte +0xd9 is set and the clock time (frames / 300) minus
// sub_0a47040(pad, 0x100000) exceeds 1.5; otherwise when 900 frames after +0x10 were reached
// this frame.
bool sub_0842950(Unk_NdMessageManager* self, const Unk_NdMessage* pMsg)
{
    (void)self;
    if (!pMsg || !pMsg->m_pDef || !(pMsg->m_pDef->m_flags & 0x10))
        return false;
    const Unk_NdMessageDef* def = pMsg->m_pDef;
    if (def->m_04 == 0 || def->m_04 == 0xf114b39d) {
        const uint32_t pad = (def->m_flags & 3) == 0;
        if (MsgView()->m_pads[pad * 2].m_bytes[0xd9] & 2) {
            const float t = (float)MsgDefClock(def)->m_frame / 300.0f;
            if (t - sub_0a47040((const Unk_Joypad*)&MsgView()->m_pads[pad * 2], 0x100000) > 1.5f)
                return true;
        }
    }
    const int64_t limit = (int64_t)pMsg->m_10 + 900;
    if ((int64_t)MsgDefClock(def)->field_2c < limit && (int64_t)MsgDefClock(def)->m_frame >= limit)
        return true;
    return false;
}

// @func 0x00842a90
float sub_0842a90(const Unk_NdMessageManager* self)
{
    return self->m_b8;
}

// @func 0x00842aa0
// Id of the first slot whose message is not done, or 0.
uint32_t sub_0842aa0(const Unk_NdMessageManager* self)
{
    for (uint32_t i = 0; i < 4; ++i) {
        const Unk_NdMessage* pMsg = self->m_slots[i].m_pMsg;
        if (pMsg && pMsg->m_pDef && !self->m_slots[i].m_done)
            return pMsg->m_pDef->m_id;
    }
    return 0;
}

// @func 0x00842b10
// vf_18: stick tests against the player of screen 0 (all unit-free 3-component dots; the image
// works on SIMD lanes).  Each flag adds a test that must pass; the result is true only when at
// least one test was asked for and all of them passed:
//   0x800: toward the target - the stick turned a quarter, (-z, 0, x), against the horizontal
//          direction player -> pTarget ((0, 0, 1) when shorter than 1e-15) >= 0.707;
//   0x001: the stick against the player's forward axis (local +z) >= 0.707;
//   0x400: the stick against the player's local +x axis >= 0.707;
//   0x200: the same <= -0.707.
// False while the word at [g_1524a70 +0x98] +8 is set or there is no player.
bool Unk_NdMessageManager::vf_18(uint32_t flags, BoundFrame* pTarget)
{
    const char* p98 = *(const char* const*)((const char*)&g_1524a70 + 0x98);
    if (*(const int32_t*)(p98 + 8) != 0)
        return false;
    Process* pPlayer = Unk_GetGameIface()->vf_60(0);
    if (!pPlayer)
        return false;

    Unk_PlayerJoypad* pPad = (Unk_PlayerJoypad*)m_joypad;
    float stick[4];
    _mm_storeu_ps(stick, sub_07be3d0(pPad, 0).m);
    sub_07be490(pPad, 0);   // result unused [V 0x842b7e]
    BoundFrame* pFrame = (BoundFrame*)((char*)pPlayer + 0xd0);
    float rotA[4], rotB[4];   // the player's rotation, read twice
    _mm_storeu_ps(rotA, pFrame->GetLocatorWs().m_rot.m);
    _mm_storeu_ps(rotB, pFrame->GetLocatorWs().m_rot.m);

    bool tested = false;
    if (flags & 0x800) {
        const float side[3] = { -stick[2], 0.0f, stick[0] };
        float a[4], b[4];
        _mm_storeu_ps(a, pTarget->GetLocatorWs().m_pos.m);
        _mm_storeu_ps(b, pFrame->GetLocatorWs().m_pos.m);
        const float dx = a[0] - b[0];
        const float dz = a[2] - b[2];
        const float len2 = dx * dx + dz * dz;
        float dir[3] = { 0.0f, 0.0f, 1.0f };
        if (len2 > 1e-30f) {
            float r = 1.0f / sqrtf(len2);   // rsqrtps and one Newton step in the image
            dir[0] = dx * r;
            dir[1] = 0.0f;
            dir[2] = dz * r;
        }
        if (!(dir[0] * side[0] + dir[1] * side[1] + dir[2] * side[2] >= 0.707f))
            return false;
        tested = true;
    }
    if (flags & 1) {
        const float x = rotA[0], y = rotA[1], z = rotA[2], w = rotA[3];
        const float fwd[3] = { 2.0f * (x * z + w * y), 2.0f * (y * z - w * x), 1.0f - 2.0f * (x * x + y * y) };
        if (!(fwd[0] * stick[0] + fwd[1] * stick[1] + fwd[2] * stick[2] >= 0.707f))
            return false;
        tested = true;
    }
    const float x = rotB[0], y = rotB[1], z = rotB[2], w = rotB[3];
    const float right[3] = { 1.0f - 2.0f * (y * y + z * z), 2.0f * (x * y + w * z), 2.0f * (x * z - w * y) };
    const float d = right[0] * stick[0] + right[1] * stick[1] + right[2] * stick[2];
    if (flags & 0x400) {
        if (!(d >= 0.707f))
            return false;
        tested = true;
    }
    if (flags & 0x200) {
        if (!(-0.707f >= d))
            return false;
        tested = true;
    }
    return tested;
}

// These event queries only validate the owner handle. Unlike process lookup
// they do not record access or mark the owner's process at +0x46.
static inline bool MessageOwnerIsLive(const Unk_NdMessage* msg)
{
    if (!msg->m_hOwner || !msg->m_ownerId)
        return false;
    const Process* owner = msg->m_hOwner->m_pProcess;
    return owner && owner->field_8c == msg->m_ownerId;
}

// @func 0x00842e50
// vf_00: draw one message (from the update with its slot time).  Skipped while bit 1 of
// [g_1524a70 +0x60] +0x18 is clear, while sub_0bc8af0(0) holds (unless definition flag 1), while
// the word at [g_1524a70 +0x98] +8 is set (unless flag 0x40), when the slot kind (+0x3c: top,
// else bottom) was already drawn this frame, or when the definition's clock is stopped.  The
// first time (message flag 4 clear) a sound is spawned (0x0e9a1ecc when sub_08436f0 accepts,
// else 0xaa1fcee3, or the owner's answer to event 0x42c86b3f) and, for five ids, the owner gets
// event 0x55524f1a.  The text (definition +0x04, or message +0x18) of the "common" text db is laid
// out by vf_20 with the pulse callback sub_0843b30 and drawn between vf_28 and vf_30.
void Unk_NdMessageManager::vf_00(void* ctx, Unk_NdMessage* pMsg, float time)
{
    (void)time;   // not read [V]
    if (!pMsg)
        return;
    Unk_PadOutput* pOut60 = *(Unk_PadOutput**)((char*)&g_1524a70 + 0x60);
    if (!(*((const uint8_t*)pOut60 + 0x18) & 2))
        return;
    if (!(pMsg->m_pDef->m_flags & 1) && sub_0bc8af0(0))
        return;
    const char* p98 = *(const char* const*)((const char*)&g_1524a70 + 0x98);
    if (*(const int32_t*)(p98 + 8) != 0 && !(pMsg->m_pDef->m_flags & 0x40))
        return;
    if (pMsg->m_3c) {
        if (m_9a)
            return;
        m_9a = 1;
    } else if (m_99) {
        return;
    }
    const Unk_NdMessageDef* def = pMsg->m_pDef;
    if (!def)
        return;
    if (MsgDefClock(def)->m_deltaTime == 0.0f)
        return;

    m_ac = (def->m_flags >> 2) & 1;
    const bool accepted = sub_08436f0(this, pMsg);
    const bool ready = vf_48(pMsg);
    const uint32_t flags = def->m_flags;
    const uint64_t pad = (flags & 3) == 0;
    if (*((const uint8_t*)g_1524a70.field_18 + pad * 0x620 + 0x911) & 2)
        pMsg->m_10 = (uint64_t)(int64_t)MsgDefClock(def)->m_frame;

    bool started = (pMsg->m_flags >> 2) & 1;
    Unk_BoxedValue p0, p1, p2, p3, quiet;
    p0.m_value = 0; p0.m_type = 0;
    p1.m_value = 0; p1.m_type = 0;
    p2.m_value = 0; p2.m_type = 0;
    p3.m_value = 0; p3.m_type = 0;
    sub_0a71ca0(&quiet, NULL, 0, 0x3760119c, pMsg->m_hOwner, pMsg->m_ownerId, &p0, &p1, &p2, &p3);
    bool notifyOwner = false;
    const StringId32 id = def->m_id;
    if (id == 0xdcfb575f || id == 0x7746ecad || id == 0x2ff1f3c3 || id == 0xb23ce027 || id == 0xc0fb07f5) {
        Unk_BoxedValue a0, a1, a2, a3, r;
        a0.m_value = 0; a0.m_type = 0;
        a1.m_value = 0; a1.m_type = 0;
        a2.m_value = 0; a2.m_type = 0;
        a3.m_value = 0; a3.m_type = 0;
        sub_0a71ca0(&r, NULL, 0, 0x73ec8209, pMsg->m_hOwner, pMsg->m_ownerId, &a0, &a1, &a2, &a3);
        started = (uint8_t)r.m_value != 0;
        notifyOwner = true;
    }

    bool show = true;
    if (accepted) {
        StringId32 sound = (def->m_flags & 4) ? 0xd38744bd : 0x9f92a95e;
        if (MessageOwnerIsLive(pMsg) && !ready) {
            Unk_BoxedValue a0, a1, a2, a3, r;
            a0.m_value = 0; a0.m_type = 0;
            a1.m_value = 0; a1.m_type = 0;
            a2.m_value = 0; a2.m_type = 0;
            a3.m_value = 0; a3.m_type = 0;
            sub_0a71ca0(&r, NULL, 0, 0xafc2fd1c, pMsg->m_hOwner, pMsg->m_ownerId, &a0, &a1, &a2, &a3);
            show = (uint8_t)r.m_value != 0;
            sound = pMsg->m_1c;
        }
        if (show && !(ready || m_9b == 0))
            pOut60->vf_38(sound, 1.0f);
        if (show && (def->m_flags & 0x20000)) {
            m_1b8 = pMsg->m_ownerId;
            m_1b0 = (uint64_t)(uintptr_t)pMsg->m_hOwner;
        }
    }

    bool refused = false;
    if (MessageOwnerIsLive(pMsg)) {
        Unk_BoxedValue a0, a1, a2, a3, r;
        a0.m_value = 0; a0.m_type = 0;
        a1.m_value = 0; a1.m_type = 0;
        a2.m_value = 0; a2.m_type = 0;
        a3.m_value = 0; a3.m_type = 0;
        sub_0a71ca0(&r, NULL, 0, 0xe39a4540, pMsg->m_hOwner, pMsg->m_ownerId, &a0, &a1, &a2, &a3);
        refused = (uint8_t)r.m_value == 0;
    }
    const bool quietAnswer = quiet.m_type != 0 && (uint8_t)quiet.m_value == 0;
    if (!quietAnswer && !started && show && !refused && !(def->m_flags & 0x80)) {
        StringId32 sound = accepted ? 0x0e9a1ecc : 0xaa1fcee3;
        Unk_BoxedValue a0, a1, a2, a3, r;
        a0.m_value = 0; a0.m_type = 0;
        a1.m_value = 0; a1.m_type = 0;
        a2.m_value = 0; a2.m_type = 0;
        a3.m_value = 0; a3.m_type = 0;
        sub_0a71ca0(&r, NULL, 0, 0x42c86b3f, pMsg->m_hOwner, pMsg->m_ownerId, &a0, &a1, &a2, &a3);
        if (r.m_type != 0)
            sound = (StringId32)r.m_value;
        alignas(16) uint8_t info[0x220];   // sound-process spawn info (sfx-process.cpp)
        sub_07033f0(info, sound, 0);
        sub_0a80bb0((Unk_ProcessSpawnInfo*)info, NULL);
        pMsg->m_flags |= 4;
        if (notifyOwner) {
            Unk_BoxedValue b0, b1, b2, b3, r2;
            b0.m_value = 0; b0.m_type = 0;
            b1.m_value = 0; b1.m_type = 0;
            b2.m_value = 0; b2.m_type = 0;
            b3.m_value = 0; b3.m_type = 0;
            sub_0a71ca0(&r2, NULL, 0, 0x55524f1a, pMsg->m_hOwner, pMsg->m_ownerId, &b0, &b1, &b2, &b3);
        }
    }

    const uint32_t textId = def->m_04;
    if ((textId == 0 || textId == 0xf114b39d) && pMsg->m_18 == 0)
        return;
    if (!m_b4 && !(pMsg->m_34 > 0.0f))
        return;
    const char* text = sub_0be50f0(&g_1a89460, textId);
    if (pMsg->m_18)
        text = sub_0be50f0(&g_1a89460, pMsg->m_18);
    Unk_HudTextParams params;
    params.m_38 = (uint64_t)(uintptr_t)pMsg;
    // +0xa0: glyph callback (spans m_94[3] and m_a4 of the shared view) [V 0x843695].
    float (*callback)(void*, Unk_NdTextRun*) = sub_0843b30;
    memcpy((char*)&params + 0xa0, &callback, sizeof(callback));
    vf_20(&params, pMsg, text);
    m_99 = 1;
    vf_28(ctx, pMsg);
    sub_0bae030(&params, text);
    vf_30(ctx, pMsg);
}

// @func 0x008436f0
// Whether a message may be shown, and its display values.  With a live owner process: the
// owner's answer to event 0xe39a4540, then m_9c from event 0xf30177d8 and m_a0/m_a4/m_a8
// from event 0x947ae1a6 with the integer argument 0/1/2 (each kept when the answer is 0).
// Without an owner: only definitions with flag 0x10, m_9c from definition +0x38.  When no
// value is given (m_9c 0, or a definition whose +0x04 is neither 0 nor 0xf114b39d), m_9c
// is cleared and definition flag 0x20000 decides.
bool sub_08436f0(Unk_NdMessageManager* self, Unk_NdMessage* pMsg)
{
    if (!pMsg)
        return false;
    const Unk_NdMessageDef* def = pMsg->m_pDef;
    uint32_t flags;
    if (MessageOwnerIsLive(pMsg)) {
        Unk_BoxedValue p0, p1, p2, p3, ret;
        p0.m_value = 0; p0.m_type = 0;
        p1.m_value = 0; p1.m_type = 0;
        p2.m_value = 0; p2.m_type = 0;
        p3.m_value = 0; p3.m_type = 0;
        sub_0a71ca0(&ret, NULL, 0, 0xe39a4540, pMsg->m_hOwner, pMsg->m_ownerId, &p0, &p1, &p2, &p3);
        if (!(uint8_t)ret.m_value)
            return false;

        Unk_BoxedValue q0, q1, q2, q3, ret2;
        q0.m_value = 0; q0.m_type = 0;
        q1.m_value = 0; q1.m_type = 0;
        q2.m_value = 0; q2.m_type = 0;
        q3.m_value = 0; q3.m_type = 0;
        sub_0a71ca0(&ret2, NULL, 0, 0xf30177d8, pMsg->m_hOwner, pMsg->m_ownerId, &q0, &q1, &q2, &q3);
        const uint32_t value = (uint32_t)ret2.m_value;
        if (!value) {
            flags = def->m_flags;
            self->m_9c = 0;
            return (flags & 0x20000) >> 17;
        }
        self->m_9c = value;

        uint32_t* const pOut[3] = { &self->m_a0, &self->m_a4, &self->m_a8 };   // unrolled in the image
        for (uint32_t i = 0; i < 3; ++i) {
            Unk_BoxedValue a0, a1, a2, a3, r;
            *(uint32_t*)&a0.m_value = i;   // only the low dword is written [V 0x8438ee]
            a0.m_type = 2;
            a1.m_value = 0; a1.m_type = 0;
            a2.m_value = 0; a2.m_type = 0;
            a3.m_value = 0; a3.m_type = 0;
            sub_0a71ca0(&r, NULL, 0, 0x947ae1a6, pMsg->m_hOwner, pMsg->m_ownerId, &a0, &a1, &a2, &a3);
            if ((uint32_t)r.m_value)
                *pOut[i] = (uint32_t)r.m_value;
        }
        return true;
    }

    if (!def)
        return false;
    flags = def->m_flags;
    if (!(flags & 0x10))
        return false;
    self->m_9c = def->m_38;
    if (def->m_04 == 0xf114b39d || def->m_04 == 0)
        return true;
    self->m_9c = 0;
    return (flags & 0x20000) >> 17;
}

// @func 0x00843ae0
// Engine joypad for a definition (g_1524a70.field_18 +0x830, 0x620 apart): the second one when
// flag bits 0-1 are clear.
void* sub_0843ae0(Unk_NdMessageManager* self, const Unk_NdMessageDef* def)
{
    (void)self;
    // Indexed as an array of 0x620-byte records (movzx + imul, not a select).  INFERRED type.
    const bool second = (def->m_flags & 3) == 0;
    return ((U8(*)[0x620])((char*)g_1524a70.field_18 + 0x830))[second];
}

// @func 0x00843b10
bool sub_0843b10(Unk_NdMessageManager* self, const Unk_NdMessageDef* def)
{
    (void)self;
    return def->m_04 == 0 || def->m_04 == 0xf114b39d;
}

// @func 0x00843b30
// Glyph callback installed in the text layout by vf_00 (0x8435fc): forwards to the manager.
float sub_0843b30(void* ctx, Unk_NdTextRun* pRun)
{
    return sub_0843c20(MsgMgr(), ctx, pRun);
}

// @func 0x00843b50
// vf_20: text layout of a message: position (250, 150 for +0x3c messages, else 520 or 585 for
// three +0x18 ids), the display width - 500, scale 1, alpha from +0x34, alignment from the
// definition's +0x3c (4 -> 2, 2 -> 1, 1 -> 0; others leave it).
void Unk_NdMessageManager::vf_20(Unk_HudTextParams* pOut, const Unk_NdMessage* pMsg, const char* text)
{
    (void)text;
    pOut->m_00[0] = 250.0f;
    if (pMsg->m_3c) {
        pOut->m_00[1] = 150.0f;
    } else {
        pOut->m_00[1] = 520.0f;
        if (pMsg->m_18 == 0x27d8230c || pMsg->m_18 == 0x7d5411aa || pMsg->m_18 == 0x7471d0ad)
            pOut->m_00[1] = 585.0f;
    }
    pOut->m_94[0] = (float)(int64_t)g_179f820.field_08 + -500.0f;
    pOut->m_94[1] = 150.0f;
    pOut->m_20[0] = 1.0f;
    pOut->m_20[1] = 1.0f;
    pOut->m_28 = (uint32_t)(int64_t)(pMsg->m_34 * 255.0f) + 0xe0e0e000u;
    pOut->m_30 = 1;
    switch (pMsg->m_pDef->m_3c & 7) {   // Q14: cases written in reverse of the emitted compare order [V]
    case 1:
        pOut->m_34 = 0;
        break;
    case 2:
        pOut->m_34 = 1;
        break;
    case 4:
        pOut->m_34 = 2;
        break;
    }
}

// @func 0x00843c20
// Glyph draw for font 2 of a message with +0x3f that is in a slot: the glyph pulses
// (scale 1 .. 1.2 by a sine of the slot time, 5 rad/s, phase from definition +0x0c) around its
// centre, with alpha from message +0x38 when definition +0x44 > 0; returns 1.2 x glyph +0x0e.
// Any other run is drawn by sub_0bac160 unchanged.
float sub_0843c20(Unk_NdMessageManager* self, void* ctx, Unk_NdTextRun* pRun)
{
    if (pRun->m_font == 2) {
        const Unk_NdMessage* pMsg = pRun->m_pMsg;
        if (pMsg->m_3f) {
            const Unk_NdMessageDef* def = pMsg->m_pDef;
            uint32_t slot;
            for (slot = 0; slot < 4; ++slot)   // unrolled in the image
                if (self->m_slots[slot].m_pMsg == pMsg)
                    break;
            if (slot < 4) {
                Unk_NdTextRun run;
                memcpy(&run, pRun, 0x96);   // 0x96 bytes copied [V 0x843c95]
                const uint32_t flags = def->m_flags;
                const uint32_t idx = (flags & 3) ? 3 : (~(flags >> 4) & 1);
                const int32_t frames = MsgClockAt(0x48 + idx * 0x48)->m_frame - self->m_slots[slot].m_frame;
                const float t = (float)frames / 300.0f;
                const float s = (sinf((t - def->m_0c) * 5.0f + -1.5707964f) * 0.5f + 0.5f) * 0.2f + 1.0f;
                void*& font = g_1a7bc10[pRun->m_font];
                if (!font) {
                    Unk_AllocContext actx;
                    actx.field_00 = 0x13;
                    PushAllocator(&actx, "", 0, "");
                    void* p = operator new(0x30);
                    sub_0ba5500(p);
                    font = p;
                    PopAllocator();
                }
                // The glyph is not null-checked [V 0x843df7].
                const uint8_t* glyph = (const uint8_t*)sub_0ba5520(font, pRun->m_char);
                const float h = (float)*(const uint16_t*)(glyph + 0xe);
                const float w = (float)*(const uint16_t*)(glyph + 8);
                run.m_x += (1.2f - s) * h * 0.5f;
                run.m_y -= (s + -1.0f) * w * 0.5f;
                run.m_scale[0] = s;
                run.m_scale[1] = s;
                if (def->m_44 > 0.0f)
                    run.m_color = (uint32_t)(int64_t)(pMsg->m_38 * 255.0f) | (run.m_color & 0xffffff00u);   // not masked to 8 bits [V 0x843eae]
                sub_0bac160(ctx, &run);
                return h * 1.2f;
            }
        }
    }
    return sub_0bac160(ctx, pRun);
}

// @func 0x00843ef0
// vf_48: for a message without definition flag 0x20000 and with a live owner that answers
// event 0xe39a4540, take m_b8/m_bc/m_c0 from events 0x012946e7, 0x688a7ac7 and 0x0591da43 (raw
// 32-bit answers).  True when m_9c is 0 (also without an owner).
bool Unk_NdMessageManager::vf_48(const Unk_NdMessage* pMsg)
{
    if (!pMsg)
        return false;
    if (pMsg->m_pDef->m_flags & 0x20000)
        return false;
    if (MessageOwnerIsLive(pMsg)) {
        Unk_BoxedValue p0, p1, p2, p3, ret;
        p0.m_value = 0; p0.m_type = 0;
        p1.m_value = 0; p1.m_type = 0;
        p2.m_value = 0; p2.m_type = 0;
        p3.m_value = 0; p3.m_type = 0;
        sub_0a71ca0(&ret, NULL, 0, 0xe39a4540, pMsg->m_hOwner, pMsg->m_ownerId, &p0, &p1, &p2, &p3);
        if (!(uint8_t)ret.m_value)
            return false;
        static const StringId32 kEvents[3] = { 0x012946e7, 0x688a7ac7, 0x0591da43 };   // unrolled in the image
        uint32_t* const pOut[3] = { (uint32_t*)&m_b8, (uint32_t*)&m_bc, (uint32_t*)&m_c0 };
        for (uint32_t i = 0; i < 3; ++i) {
            Unk_BoxedValue a0, a1, a2, a3, r;
            a0.m_value = 0; a0.m_type = 0;
            a1.m_value = 0; a1.m_type = 0;
            a2.m_value = 0; a2.m_type = 0;
            a3.m_value = 0; a3.m_type = 0;
            sub_0a71ca0(&r, NULL, 0, kEvents[i], pMsg->m_hOwner, pMsg->m_ownerId, &a0, &a1, &a2, &a3);
            *pOut[i] = (uint32_t)r.m_value;   // stored even when 0 [V 0x844079]
        }
    }
    return m_9c == 0;
}

// @func 0x008441f0
// Reset all messages (or only those without definition flag 0x20): count from the definition,
// flags and +0x10 cleared.
void sub_08441f0(Unk_NdMessageManager* self, bool all)
{
    (void)self;
    Unk_NdMessageTable::Iter it = g_1677038.Begin();
    Unk_NdMessageTable::Node* end = g_1677038.EndNode();
    Unk_NdMessageTable::Node* n = it.node;
    if (all) {
        while (n != end) {
            n->value.m_count = n->value.m_pDef->m_14;
            n->value.m_flags = 0;
            n->value.m_10 = 0;
            n = n->next;
            while (!n)
                n = *++it.bucket;
        }
    } else {
        while (n != end) {
            if (!(n->value.m_pDef->m_flags & 0x20)) {
                n->value.m_count = n->value.m_pDef->m_14;
                n->value.m_flags = 0;
                n->value.m_10 = 0;
            }
            n = n->next;
            while (!n)
                n = *++it.bucket;
        }
    }
}

// @func 0x008442d0
// Clear message flag 4 of every message that sub_08436f0 rejects.
void sub_08442d0(Unk_NdMessageManager* self)
{
    Unk_NdMessageTable::Iter it = g_1677038.Begin();
    Unk_NdMessageTable::Node* n = it.node;
    while (n != g_1677038.EndNode()) {
        if (!sub_08436f0(self, &n->value))
            n->value.m_flags &= ~4u;
        if (n)
            n = n->next;
        while (!n)
            n = *++it.bucket;
    }
}

// @func 0x00844380
// Copy of the index-th message in table order and its id; false past the node capacity or
// when it has no definition.
bool sub_0844380(Unk_NdMessageManager* self, uint32_t index, Unk_NdMessage* pOut, uint32_t* pId)
{
    (void)self;
    if ((uint32_t)g_1677038.m_numNodes <= index)
        return false;
    Unk_NdMessageTable::Iter it = g_1677038.Begin();
    Unk_NdMessageTable::Node* n = it.node;
    for (uint32_t i = index - 1; i != 0xffffffffu; --i) {
        if (n)
            n = n->next;
        while (!n)
            n = *++it.bucket;
    }
    *pOut = n->value;
    if (!pOut->m_pDef)
        return false;
    *pId = pOut->m_pDef->m_id;
    return true;
}

// @func 0x00844430
// Copy of the message with this id; false when unknown.
bool sub_0844430(Unk_NdMessageManager* self, StringId32 id, Unk_NdMessage* pOut)
{
    (void)self;
    const Unk_NdMessage* pMsg = MsgFindEntry(id);
    if (!pMsg)
        return false;
    // Q14: The two 32-bit fields are copied separately between the two block copies.
    memcpy(pOut, pMsg, offsetof(Unk_NdMessage, m_18));
    memcpy(&pOut->m_18, &pMsg->m_18, sizeof(pOut->m_18));
    memcpy(&pOut->m_1c, &pMsg->m_1c, sizeof(pOut->m_1c));
    const size_t owner = offsetof(Unk_NdMessage, m_hOwner);
    memcpy((char*)pOut + owner, (const char*)pMsg + owner, sizeof(*pOut) - owner);
    return true;
}

// @func 0x008444c0
void sub_08444c0(Unk_NdMessageManager* self, StringId32 id, int32_t count, uint32_t flags)
{
    (void)self;
    Unk_NdMessage* pMsg = MsgFindEntry(id);
    if (pMsg) {
        pMsg->m_count = count;
        pMsg->m_flags = flags;
    }
}

// @func 0x00844540
void sub_0844540(Unk_NdMessageManager* self, StringId32 id, uint32_t bits)
{
    (void)self;
    Unk_NdMessage* pMsg = MsgFindEntry(id);
    if (pMsg)
        pMsg->m_flags |= bits;
}

// @func 0x008445a0
void sub_08445a0(Unk_NdMessageManager* self, StringId32 id, uint32_t bits)
{
    (void)self;
    Unk_NdMessage* pMsg = MsgFindEntry(id);
    if (pMsg)
        pMsg->m_flags &= ~bits;
}

// @func 0x00844610
// Number of slots in use.
int32_t sub_0844610(const Unk_NdMessageManager* self)
{
    int32_t count = 0;
    for (uint32_t i = 0; i < 4; ++i)
        if (self->m_slots[i].m_pMsg != NULL)
            ++count;
    return count;
}

// @func 0x00844640
// True when a slot that is not done shows the message with this id.
bool sub_0844640(const Unk_NdMessageManager* self, StringId32 id)
{
    for (uint32_t i = 0; i < 4; ++i) {
        const Unk_NdMessage* pMsg = self->m_slots[i].m_pMsg;
        if (pMsg && pMsg->m_pDef->m_id == id && !self->m_slots[i].m_done)
            return true;
    }
    return false;
}

// @func 0x008446b0 sym=_ZN21Unk_NdMessageObserver5vf_10EjjjPvm21Unk_ScriptObserverArg
// Scripts changed: hide every shown message and rebuild the table (sub_0841270).
void Unk_NdMessageObserver::vf_10(uint32_t a, uint32_t b, uint32_t key, void* pSymbol, uint64_t e,
                                  Unk_ScriptObserverArg arg)
{
    (void)a; (void)b; (void)key; (void)pSymbol; (void)e; (void)arg;
    Unk_NdMessageManager* mgr = MsgMgr();
    for (uint32_t i = 0; i < 4; ++i)
        if (mgr->m_slots[i].m_pMsg && mgr->m_slots[i].m_pMsg->m_pDef)
            sub_0841c80(mgr, i);
    sub_0841270(mgr);
}

// @func 0x00844740
// $script::spawn-message <id> [process] <a> <b> [flag]: show the message without an owner
// (sub_0841b80 inlined); prints an error when it was not shown, except for id 0xba23ffe8.
Unk_ScriptValue sub_0844740(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 4);
    const StringId32 id = it.NextStringId(g_1520710, g_1520714);
    it.sub_0811b90(g_1647b94, g_1520714);   // UNRESOLVED: read and not used
    const U32 b = it.sub_0811a90(0, g_1520714);
    const U32 c = it.sub_0811a90(0, g_1520714);
    it.sub_08119d0(false, g_1520714);        // UNRESOLVED: read and not used
    Unk_ProcessHandle none;
    none.m_pRec = NULL;
    none.m_id = 0;
    const bool shown = sub_0841b80(MsgMgr(), none, id, b, c);
    if (!shown && id != 0xba23ffe8)
        sub_0bedd70("spawn-message - failed to spawn %s\n", "");
    return Unk_SV(shown);
}

// @func 0x008448b0
// $script::despawn-message <id>
Unk_ScriptValue sub_08448b0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    // Q14: Read the script message ID before resolving the manager.
    const auto messageId = it.NextStringId(g_1520710, g_1520714);
    const auto manager = MsgMgr();
    sub_0841d70(manager, messageId);
    return Unk_SV(0);
}

// @func 0x00844920
// $script::enable-message <id>
Unk_ScriptValue sub_0844920(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Unk_NdMessage* pMsg = MsgFindEntry(it.NextStringId(g_1520710, g_1520714));
    if (pMsg)
        pMsg->m_flags &= ~1u;
    return Unk_SV(0);
}

// @func 0x008449d0
// $script::disable-message <id>
Unk_ScriptValue sub_08449d0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Unk_NdMessage* pMsg = MsgFindEntry(it.NextStringId(g_1520710, g_1520714));
    if (pMsg)
        pMsg->m_flags |= 1;
    return Unk_SV(0);
}

// @func 0x00844a80
// $script::hide-message <id>
Unk_ScriptValue sub_0844a80(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Unk_NdMessage* pMsg = MsgFindEntry(it.NextStringId(g_1520710, g_1520714));
    if (pMsg)
        pMsg->m_flags |= 2;
    return Unk_SV(0);
}

// @func 0x00844b30
// $script::unhide-message <id>
Unk_ScriptValue sub_0844b30(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Unk_NdMessage* pMsg = MsgFindEntry(it.NextStringId(g_1520710, g_1520714));
    if (pMsg)
        pMsg->m_flags &= ~2u;
    return Unk_SV(0);
}

// Setting 0x4d93a099 on +0x9b: cleared, default 1, then a timed value 0 (priority 100).
static inline void MsgClearHint(Unk_NdMessageManager* mgr)
{
    mgr->m_9b = 0;
    uint8_t def = 1;
    sub_0bcb980(&mgr->m_9b, &def);
    uint8_t value = 0;
    int32_t duration = 0;
    sub_0bca420(0x4d93a099, &mgr->m_9b, &value, 100, &duration, 1.0f);
}

// @func 0x00844be0
// $script::display-message <text>: the text in magenta on a dark box, centred horizontally
// at the safe-area values of g_179f820 (+0x34, +0x3c, +0x38, +0x40).  The font object
// g_1a7bc10 is created on first use (allocator context 0x13).
Unk_ScriptValue sub_0844be0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    const char* text = (const char*)it.sub_0811b70("", g_1520714);
    char buf[0x400];
    snprintf(buf, 0x400, "%s\n", text);
    const int32_t width = sub_0bacdb0(0, buf, 1.0f);
    if (!g_1a7bc10[0]) {
        Unk_AllocContext ctx;
        ctx.field_00 = 0x13;
        PushAllocator(&ctx, "", 0, "");
        void* font = operator new(0x30);
        sub_0ba5500(font);
        g_1a7bc10[0] = font;
        PopAllocator();
    }
    const uint32_t metrics = *(const uint32_t*)((const char*)g_1a7bc10[0] + 0x1c);
    const uint32_t height = (metrics & 0xffff) + (metrics >> 16);
    const char* layout = (const char*)&g_179f820;
    const int32_t v34 = *(const int32_t*)(layout + 0x34);
    const int32_t v38 = *(const int32_t*)(layout + 0x38);
    const int32_t v3c = *(const int32_t*)(layout + 0x3c);
    const int32_t v40 = *(const int32_t*)(layout + 0x40);
    const int32_t left = v3c - width / 2;
    const int32_t x = left + v34 / 2;
    const uint32_t y = v40 - (height >> 1) + (v38 * 7) / 8;
    Unk_WindowContext ctx(1, NULL);
    sub_0ac50e0(&ctx, 0xd21e1e1e, (float)x, (float)(int32_t)y, (float)(x + width), (float)(int32_t)(height + y));
    sub_0badd90(&ctx, (float)(uint32_t)(left + v34 / 2 + 12), (float)y, 0xff00ffff, "%s", buf);
    return Unk_SV(0);
}

// @func 0x00844dc0
// No callers (a slot of a derived class's vtable [I]).
void sub_0844dc0(Unk_NdMessageManager* self)
{
    MsgClearHint(self);
}

// @func 0x00844e20
// $script::hide-hint
Unk_ScriptValue sub_0844e20(int argc, Unk_ScriptValue* argv, const void* self)
{
    (void)argc; (void)argv; (void)self;
    MsgClearHint(MsgMgr());
    return Unk_SV(0);
}

// @func 0x00844e90
// $cmd::message: empty in this build.
static void cmd_message(int argc, char** argv)
{
    (void)argc; (void)argv;
}

// @func 0x00844ea0
// $cmd::kill-message <name>
static void cmd_kill_message(int argc, char** argv)
{
    (void)argc;
    Unk_NdMessageManager* mgr = MsgMgr();
    sub_0841d70(mgr, StringToStringId(argv[1], true));
}

// @func 0x00844ed0 sym=_ZN21Unk_NdMessageObserverD2Ev
// @func 0x00844ee0 sym=_ZN21Unk_NdMessageObserverD0Ev
Unk_NdMessageObserver::~Unk_NdMessageObserver()
{
}

// @func 0x00844ef0 sym=_ZN20Unk_NdMessageManager5vf_08EP13Unk_NdMessage
bool Unk_NdMessageManager::vf_08(Unk_NdMessage* pMsg)
{
    (void)pMsg;
    return true;
}

// @func 0x00844f00 sym=_ZN20Unk_NdMessageManager5vf_10Ev
bool Unk_NdMessageManager::vf_10()
{
    return false;
}

// @func 0x00844f10 sym=_ZN20Unk_NdMessageManager5vf_38EPb
void Unk_NdMessageManager::vf_38(bool* pHideAll)
{
    (void)pHideAll;
}

// @func 0x00844f20 sym=_ZN20Unk_NdMessageManager5vf_40Ev
void Unk_NdMessageManager::vf_40()
{
}

// @func 0x00844f30 sym=_ZN20Unk_NdMessageManager5vf_50EPK16Unk_NdMessageDefj
void Unk_NdMessageManager::vf_50(const Unk_NdMessageDef* pDef, uint32_t slot)
{
    (void)pDef; (void)slot;
}

// @func 0x00844f40 sym=_ZN20Unk_NdMessageManager5vf_58EPK16Unk_NdMessageDefj
void Unk_NdMessageManager::vf_58(const Unk_NdMessageDef* pDef, uint32_t slot)
{
    (void)pDef; (void)slot;
}

// @func 0x00844f50 sym=_ZN13Unk_HashTableIj13Unk_NdMessageE6InsertEjRKS0_i
template Unk_HashTable<StringId32, Unk_NdMessage>::Iter
Unk_HashTable<StringId32, Unk_NdMessage>::Insert(StringId32 key, const Unk_NdMessage& value, int mode);

// @func 0x008450f0 sym=_GLOBAL__sub_I_nd_message_manager.cpp
// Static initialiser: eight script natives, the console commands "message" and "kill-message",
// then the hash table's constructor (buckets, dead list, bucket count, initialised flag).
static void RegisterNatives()
{
    RECON_REGISTER_NATIVE(g_1677080, "spawn-message", sub_0844740);
    RECON_REGISTER_NATIVE(g_1677098, "despawn-message", sub_08448b0);
    RECON_REGISTER_NATIVE(g_16770b0, "enable-message", sub_0844920);
    RECON_REGISTER_NATIVE(g_16770c8, "disable-message", sub_08449d0);
    RECON_REGISTER_NATIVE(g_16770e0, "hide-message", sub_0844a80);
    RECON_REGISTER_NATIVE(g_16770f8, "unhide-message", sub_0844b30);
    RECON_REGISTER_NATIVE(g_1677110, "display-message", sub_0844be0);
    RECON_REGISTER_NATIVE(g_1677128, "hide-hint", sub_0844e20);
    sub_09ada40(g_1677140, "message", (Unk_CmdHandler)cmd_message, NULL, true);
    sub_09ada40(g_1677141, "kill-message", (Unk_CmdHandler)cmd_kill_message, NULL, true);
    g_1677038.m_numBuckets = 0;
    g_1677038.m_initialized = false;
    g_1677038.m_buckets = NULL;
    g_1677038.m_pDeadList = NULL;
}
// Q14: internal linkage, so the constructor is inlined into the static initialiser.
namespace {
struct Unk_Init856 { Unk_Init856() { RegisterNatives(); } } s_init856;
}  // namespace
