// ss-instance.cpp
//
// TU 757, 110 functions, 0x007634b0 .. 0x0076a0c0.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/state-script/ss-instance.cpp
//
// What it is: SsInstance, one running state script.  An SsInstance is embedded in
// its owner (SsProcess, this TU, and several game processes such as AutoTurretBrain);
// it holds a cached pointer to the StateScript DC data, the current state id, the
// instance variable storage described by the script's variable table, a watch
// map-array, the owner process handle, the spawner/region it came from, and the
// state timers.  It changes states ('go', 0x764980), runs event handlers, kills its
// track groups, serialises itself through a bit stream, answers tag queries
// (spawner tags, region tags, then script-variable defaults) and keeps watches.
//
// Names with image evidence: SsProcess (type registration), Deserialize,
// GetNetTimeSeconds, AddWatchInt, AddWatchEvent, KillAllTrackGroups (assert
// __FUNCTION__ strings).  Everything else is sub_ / INFERRED.
// Shared declarations: src/include/unk/state-script.h (section TU 757).
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/level.h"          // EntitySpawner, tag tables (sub_079ea80 ...), g_1524a70
#include "unk/bound-frame.h"    // BoundFrame, Locator
#include "unk/script.h"         // LookupPointerOrDefault, Unk_ScriptLambda, Unk_ScriptValue
#include "unk/ndlib-util.h"     // Unk_BitStream, sub_0c810b0
#include "unk/msg.h"            // ScopedTempAllocator
#include "unk/state-script.h"

void* operator new(size_t size);
void* operator new[](size_t size);
void  operator delete(void* p) noexcept;
inline void* operator new(size_t, void* p) noexcept { return p; }

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/state-script/ss-instance.cpp";

// ---------------------------------------------------------------------------
// Callees outside this TU (roles from their use here; signatures provisional).
// ---------------------------------------------------------------------------
struct Unk_Region;                                                     // gamelib/region/region.cpp (TU 834)
bool  sub_0805ff0(Unk_Region* r, StringId32 key, StringId32* pOut);    // tag as string id
const void* sub_0806410(Unk_Region* r, StringId32 key);                // tag present
bool  sub_0806870(Unk_Region* r, Unk_Vec4* pOut);                      // region position
bool  sub_08081c0(Unk_Region* r, StringId32 key, const char** pOut);   // tag as string
bool  sub_0808210(Unk_Region* r, StringId32 key, float* pOut);         // tag as float
bool  sub_0808250(Unk_Region* r, StringId32 key, I32* pOut);           // tag as int

// sub_07dbfd0 (unk/level.h): checked downcast to the game-object class (BoundFrame at +0xd0) [I].
static inline Process* Unk_SsGameObject(Process* p) { return (Process*)sub_07dbfd0(p); }
bool sub_0bebb00(const void* pRecord, U32 typeId);                    // TU 1385 is-a by type id (as in unk/gamelib-script.h)
uint32_t sub_0be8610(uint32_t seed, const char* str, bool flag);       // tu_1381.cpp
Unk_ScriptValue sub_0bbd9e0(const Unk_ScriptLambda* lambda, int argc, const Unk_ScriptValue* argv); // script-manager.cpp
void  sub_0bedd70(const char* fmt, ...);                               // tu_1388.cpp: error print
Unk_BoxedValue* sub_0a71ca0(Unk_BoxedValue* ret, Unk_ProcessHandleRec* senderRec, U32 senderPid,
                            StringId32 msg, Unk_ProcessHandleRec* targetRec, U32 targetPid,
                            const Unk_BoxedValue* p0, const Unk_BoxedValue* p1,
                            const Unk_BoxedValue* p2, const Unk_BoxedValue* p3);   // tu_1205.cpp send now
bool  sub_0a780a0(Unk_ProcessMgr* mgr, bool value);
void  sub_0a72240(Unk_EventQueue* queue, const Unk_Event* ev, Unk_ProcessHandleRec* targetRec, U32 targetPid); // tu_1205.cpp queue copy
bool  sub_0761d60();                                                   // ss-context.cpp: a script context is active [I]
void  sub_0a7f2f0(Process* p, const char* fmt, ...);                   // process error (formats, calls vf_168)
void  sub_0bebcd0(Unk_TypeAlias* a, uint32_t id, uint32_t field14, uint64_t field18);   // type-factory.cpp alias
void  sub_0bebdf0(Unk_TypeAlias* a);                                   // type-factory.cpp alias dtor

// Scoped write lock on the process critical section (process-critical-section.cpp,
// defined there; same declaration).
struct Unk_ScopedProcessWriteLock
{
    bool m_locked;
    Unk_ScopedProcessWriteLock(const char* file, int line, const char* func);
    Unk_ScopedProcessWriteLock(Unk_ProcessHandleRec* pRec, U32 id, const char* file, int line, const char* func);
    ~Unk_ScopedProcessWriteLock();
};

// Type records.  g_163b198 is this TU's "SsProcess" record (built by the static
// initialiser 0x76a000, index at +0x14); g_163b228 the "SsProcessLarge" alias.
alignas(16) U8 g_163b198[0x90];
alignas(16) U8 g_163b228[0x20];
extern U8 g_1646278[];   // tested on the parent in 0x763c50 (game-object class [I])
extern float g_15205d0;  // default radius for the region-context record (0x763940)
extern U8 g_17152a0;     // 0x764790: skip the 0x0a14ad5a notification when set
extern U8 g_1769bd8;     // g_processMgr byte: kills allowed (asserted by KillTree)

// Variable type ids (StringIds of DC type names; the names themselves are not in
// the image).  INFERRED roles from the value widths the code copies.
enum
{
    kSsTypeBool    = 0x8b4e76ff,   // 1 byte, read as bool
    kSsTypeInt     = 0xc7cb275c,   // 4 bytes
    kSsTypeFloat   = 0x0f182ec3,   // 4 bytes
    kSsTypeFloat2  = 0xe25b0c72,   // 4 bytes float, read like kSsTypeFloat; counted down to 0 each
                                   // frame with an event named after the variable at 0 (timer [I], 0x768820)
    kSsTypeSymbol  = 0xc4ab6121,   // 4 bytes string id
    kSsTypeString  = 0x337ee25f,   // 8 bytes pointer
    kSsTypeVec0    = 0x012f77fe,   // 16 bytes
    kSsTypeVec1    = 0x06c1f6f6,   // 16 bytes
    kSsTypeVec2    = 0xe7070802,   // 16 bytes
};
// Symbol values that read as "false" in the boolean coercions (0x765820, 0x7658f0,
// 0x766e10).  UNRESOLVED which names they are.
static inline bool Unk_SsSymbolIsTrue(StringId32 v)
{
    return !(v == 0xac705629 || v == 0xc6690151 || v == 0xd4326d90 || v == 0xe46be2d0);
}

// Message ids sent with sub_0a71ca0.  UNRESOLVED names.
enum
{
    kMsgGetSsInstance = 0xdbb01bf4,   // response: SsInstance* of the target process [I]
    kMsgScriptEnded   = 0x0a14ad5a,   // sent to the owner when the instance shuts down [I]
};

// Frame clocks inside g_1524a70.field_18 (Unk_1524a70_18): +0x48 game clock, +0x240
// net clock (selected by SsInstance flag 0x10, 'm_bUseNetClock' [N]).        [V]
static inline Clock* Unk_SsClock(const SsInstance* self)
{
    U8* base = (U8*)g_1524a70.field_18;
    return (self->m_flags & 0x10) ? (Clock*)(base + 0x240) : (Clock*)(base + 0x48);
}

// The flag word is tested and changed one byte at a time.  [V 0x764cd7, 0x76499d, 0x769753]
struct Unk_SsFlagBits
{
    U8 m_bit0      : 1;
    U8 m_stopped   : 1;   // 0x02 [I] no state change or contextual offer
    U8 m_bit2      : 1;
    U8 m_bit3      : 1;   // 0x08
    U8 m_bNetClock : 1;   // 0x10 'm_bUseNetClock' [N]
    U8 m_bit5      : 1;   // 0x20
    U8 m_bit6      : 1;   // 0x40
    U8 m_bit7      : 1;   // 0x80
};
static inline Unk_SsFlagBits& Unk_SsFlags(SsInstance* self) { return *(Unk_SsFlagBits*)&self->m_flags; }

// The two clocks as members (0x764cd0, 0x764d20 select between their addresses).
struct Unk_SsClockPair
{
    U8    pad_00[0x48];
    Clock m_gameClock;                    // +0x48
    U8    pad_90[0x240 - 0x48 - sizeof(Clock)];
    Clock m_netClock;                     // +0x240
};

// Owner process through the handle (inlined everywhere).  INFERRED helper.
static inline Process* Unk_SsOwner(const SsInstance* self)
{
    return Unk_ProcessFromHandle(self->m_pOwnerRec, self->m_ownerPid);
}

static inline StateScript* Unk_SsScript(SsInstance* self)
{
    return (StateScript*)Unk_ScriptPointerGet(&self->m_script);
}

// Variable declaration by name (inlined in every tag/variable query).  INFERRED helper.
static inline const Unk_SsVarDecl* Unk_SsFindVar(SsInstance* self, StringId32 name)
{
    StateScript* s = Unk_SsScript(self);
    if (s == NULL || s->m_pVars == NULL)
        return NULL;
    const Unk_SsVarTable* t = s->m_pVars;
    for (U32 i = 0; i < t->m_count; ++i)
        if (t->m_entries[i].m_name == name)
            return &t->m_entries[i];
    return NULL;
}

// Inlined "ask a process for its SsInstance" (out of line as sub_0764c10).
static inline SsInstance* Unk_SsInstanceOf(Process* p)
{
    if (p == NULL || (p->m_flags & 2))
        return NULL;
    // Q14: reserve the reply before four distinct argument slots.
    // Invalid arguments initialize just the type and payload.
    auto* receiver = p->m_pHandle;
    const U32 receiverId = p->field_8c;
    Unk_BoxedValue r, param0, param1, param2, param3;
    param0.m_type = 0;
    param0.m_value = 0;
    param1.m_type = 0;
    param1.m_value = 0;
    param2.m_type = 0;
    param2.m_value = 0;
    param3.m_type = 0;
    param3.m_value = 0;
    sub_0a71ca0(&r, nullptr, 0, kMsgGetSsInstance, receiver, receiverId,
                &param0, &param1, &param2, &param3);
    return r.m_type ? (SsInstance*)((BoxedValue*)&r)->GetPointer() : NULL;
}

// @func 0x007634b0
SsInstance::SsInstance()
{
    m_script.m_ptr = NULL;
    m_script.m_loadCount = -1;
    m_script.m_id = 0;
    m_script.m_pInfo = NULL;
    field_20 = 0;
    m_stateId = 0;
    m_pOwnerRec = NULL;
    m_ownerPid = 0;
    field_38 = -1;
    field_40 = 0;
    field_44 = 0;
    m_pSpawner = NULL;
    m_pRegion = NULL;
    // The constructor skips the watch pointer at +0x58.
    m_pVarData = NULL;
    m_contextId = 0;
    m_contextKind = 0;
    field_70 = NULL;
    m_numSlots = 0;
    for (int i = 0; i < 8; ++i) {
        Unk_SsInstSlot& s = m_slots[i];
        s.m_kind = 0; s.m_key = 0; s.m_value = 0;
        s.m_name = NULL; s.m_sid = 0; s.m_index = 0;
        s.m_indexed = false;
    }
    m_flags = 0;
}

// @func 0x00763590
// INFERRED: clear the stop reason.
void sub_0763590(SsInstance* self)
{
    self->field_70 = NULL;
}

// @func 0x007635a0
SsInstance::~SsInstance()
{
}

// @func 0x007635b0
// INFERRED: owner process when it is of type 0xc013a7cd (sub_0bebb00 is-a by id).
Process* sub_07635b0(SsInstance* self)
{
    Process* p = Unk_SsOwner(self);
    if (p != NULL && !sub_0bebb00(p->field_38, 0xc013a7cd))
        p = NULL;
    return p;
}

// @func 0x00763650
// INFERRED: user id of the owner process, else the spawner's name id (or field_20).
StringId32 sub_0763650(SsInstance* self)
{
    const StringId32* pId = self->m_pRegion ? (const StringId32*)((U8*)self->m_pRegion + 8) : &self->field_20;
    StringId32 id = *pId;
    if (Process* p = Unk_SsOwner(self))
        id = p->field_a8;
    return id;
}

// @func 0x007636e0
EntitySpawner* sub_07636e0(SsInstance* self)
{
    return self->m_pSpawner;
}

// @func 0x007636f0
void sub_07636f0(SsInstance* self, EntitySpawner* p)
{
    self->m_pSpawner = p;
}

// @func 0x00763700
void* sub_0763700(SsInstance* self)
{
    if (self->m_pSpawner)
        return self->m_pSpawner->m_pLevel;
    return self->m_pRegion ? *(void**)((U8*)self->m_pRegion + 0x20) : NULL;
}

bool sub_0763940(SsInstance* self, StringId32 scriptId);

// @func 0x00763720
// INFERRED: Init.  Binds the instance to its owner process and spawn data, finds the
// script (spawn info vf_20(0x45c51f9f) when scriptId is 0), copies the optional watch
// array, and registers with the manager.  Returns 0 or 0xcf60004.
U32 sub_0763720(SsInstance* self, Unk_SpawnInfo_14ed1f0* pInfo, Process* pOwner, StringId32 scriptId,
                const Unk_SsWatchArray* pWatches)
{
    self->field_20 = 0;
    self->m_stateId = 0;  // Both ids are cleared by one qword store.
    self->m_pOwnerRec = pOwner->m_pHandle;
    self->m_ownerPid = pOwner->field_8c;
    self->m_pRegion = (Unk_Region*)pInfo->field_78;
    self->m_pVarData = NULL;
    self->m_contextId = 0; self->m_contextKind = 0;
    // The 16-byte reset at +0x60 ends before field_70.
    self->field_38 = -1;
    self->m_pWatches = NULL;
    self->m_flags = 0;
    const U8* opts = (const U8*)pInfo->field_28;
    self->m_pSpawner = (EntitySpawner*)pInfo->field_58;
    if (scriptId == 0) {
        StringId32 def = *(const StringId32*)((const U8*)pInfo + 0x3c);
        typedef StringId32 (*Fn)(Unk_ProcessSpawnInfo*, StringId32, const StringId32*);
        // UNRESOLVED: spawn-info slot +0x20 (key, &default) -> script id
        scriptId = (*(Fn*)(*(U8**)pInfo + 0x20))(pInfo, 0x45c51f9f, &def);
        if (scriptId == 0)
            return 0xcf60004;
    }
    if (!sub_0763940(self, scriptId))
        return 0xcf60004;
    self->field_40 = Unk_SsClock(self)->m_frame;
    if (pWatches && pWatches->m_count) {
        U64 n = (U32)pWatches->m_capacity;
        if (opts == NULL || opts[0xc] == 0) {
            Unk_SsWatchArray* a = self->m_pWatches;
            if (a == NULL) {
                a = (Unk_SsWatchArray*)operator new(sizeof(Unk_SsWatchArray));
                a->m_entries = NULL; a->m_capacity = 0; a->m_count = 0;
                self->m_pWatches = a;
                Unk_SsWatch* e = (Unk_SsWatch*)operator new[](n * sizeof(Unk_SsWatch));
                for (U64 i = 0; i < n; ++i) {
                    e[i].field_14 = 0;
                    e[i].m_value = 0;
                }
                a->m_entries = e;
                a->m_capacity = n;
            }
            a->m_count = 0;
            if (a != pWatches && n <= a->m_capacity) {
                // corelib/containers/map-array.h 'Copy' (inlined)
                if (a->m_capacity < pWatches->m_count)
                    RECON_ASSERT_FAIL("m_capacity >= other.m_count", ".\\corelib/containers/map-array.h", "Copy", "", 0xaa);
                U64 c = pWatches->m_count < a->m_capacity ? pWatches->m_count : a->m_capacity;
                a->m_count = c;
                memcpy(a->m_entries, pWatches->m_entries, c * sizeof(Unk_SsWatch));
            }
        } else {
            self->m_pWatches = (Unk_SsWatchArray*)pWatches;
        }
    }
    OnSpawnStateScript(&g_1642b90, self);
    return 0;
}

void sub_0766e10(SsInstance* self, StateScript* pScript);
Locator* sub_0763c50(Locator* pOut, SsInstance* self, bool* pFound);

// @func 0x00763940
// INFERRED: bind the script: look up the StateScript symbol, allocate and default the
// variable storage, apply the options and register the region-context record.
bool sub_0763940(SsInstance* self, StringId32 scriptId)
{
    if (sub_0775be0(&g_1642b90, scriptId) == NULL)
        return false;
    Unk_ScriptPointer p;
    p.m_ptr = NULL;
    p.m_loadCount = -1;
    p.m_id = scriptId;
    p.m_pInfo = NULL;
    sub_002e8f0(&p);
    self->m_script = p;
    self->field_20 = scriptId;
    StateScript* s = Unk_SsScript(self);
    self->m_flags = (self->m_flags & ~0x40u) | ((s->field_50 != 0) << 6);
    if (s->m_pVars && s->m_pVars->m_dataSize) {
        self->m_pVarData = (U8*)sub_0c810b0(s->m_pVars->m_dataSize, 0x10);
        if (self->m_pVarData)
            sub_0766e10(self, s);
    }
    const Unk_SsOptions* opts = s->m_pOptions;
    if (opts == NULL && (opts = (const Unk_SsOptions*)LookupPointerOrDefault(0x297cf18e, NULL)) == NULL)
        return false;
    if (!self->vf_08(opts))
        return false;
    void* rec = s->field_20;
    if (rec && *(const I32*)((const U8*)rec + 8) != 0) {
        bool found = false;
        float radius = g_15205d0;
        float r = opts->field_14;
        Locator loc;
        sub_0763c50(&loc, self, &found);
        if (!found) {
            if (Process* owner = Unk_SsOwner(self))
                owner->vf_30();   // result unused (debug text compiled out [I])
        } else {
            if (0.0f < r)
                radius = r;
            Unk_Vec4 v;
            memcpy(&v, &loc.m_pos, sizeof(v));
            ((float*)&v)[3] = radius;
            self->field_38 = sub_0775dc0(&g_1642b90, rec, &v);
        }
    }
    return true;
}

// @func 0x00763b90
// INFERRED: the clock the instance measures state time with.
Clock* sub_0763b90(const SsInstance* self)
{
    return Unk_SsClock(self);
}

// @func 0x00763bc0
StateScript* sub_0763bc0(SsInstance* self)
{
    return Unk_SsScript(self);
}

// @func 0x00763c00
// INFERRED: (re)allocate the variable storage and set the variables to their defaults.
void sub_0763c00(SsInstance* self, StateScript* s)
{
    if (s->m_pVars == NULL || s->m_pVars->m_dataSize == 0)
        return;
    self->m_pVarData = (U8*)sub_0c810b0(s->m_pVars->m_dataSize, 0x10);
    if (self->m_pVarData == NULL)
        return;
    sub_0766e10(self, s);
}

// @func 0x00763c50
// INFERRED: world locator of the instance: the owner game object, else the spawner,
// else the region position, else (no region) the parent game object or, recursively,
// the parent's SsInstance.  *pFound tells whether a position was found; identity
// rotation and origin otherwise.
Locator* sub_0763c50(Locator* pOut, SsInstance* self, bool* pFound)
{
    Process* go = NULL;
    if (Process* p = Unk_SsOwner(self))
        go = Unk_SsGameObject(p);
    Process* owner = Unk_SsOwner(self);
    if (go) {
        if (pFound)
            *pFound = true;
        *pOut = ((BoundFrame*)((U8*)go + 0xd0))->GetLocatorWs();
        return pOut;
    }
    if (self->m_pSpawner) {
        if (pFound)
            *pFound = true;
        *pOut = sub_0795d20(self->m_pSpawner);
        return pOut;
    }
    __m128 pos = _mm_setzero_ps();
    bool found = false;
    if (self->m_pRegion) {
        Unk_Vec4 v;
        if (sub_0806870(self->m_pRegion, &v)) {
            if (pFound)
                *pFound = true;
            memcpy(&pos, &v, sizeof(pos));
            found = true;
        }
    } else if (owner) {
        Process* parent = sub_0a7dce0(owner);
        if (parent) {
            if (Unk_TypeRecordIsA(parent->field_38, g_1646278)) {
                if (pFound)
                    *pFound = true;
                *pOut = ((BoundFrame*)((U8*)Unk_SsGameObject(parent) + 0xd0))->GetLocatorWs();
                return pOut;
            }
            SsInstance* inst = Unk_SsInstanceOf(parent);
            if (inst) {
                sub_0763c50(pOut, inst, pFound);
                return pOut;
            }
        }
    }
    if (!found && pFound)
        *pFound = false;
    pOut->m_pos = pos;
    pOut->m_rot = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    return pOut;
}

// @func 0x00763f20
// Apply the options record: net clock flag, watch array capacity, then let the
// owner game object veto (its slot +0x360 returns > 0 to refuse).
bool SsInstance::vf_08(const Unk_SsOptions* pOptions)
{
    if (pOptions->m_flags & 1)
        m_flags |= 0x10;
    U64 n = pOptions->m_numWatches;
    if (n) {
        Unk_SsWatchArray* a = (Unk_SsWatchArray*)operator new(sizeof(Unk_SsWatchArray));
        a->m_entries = NULL; a->m_capacity = 0; a->m_count = 0;
        m_pWatches = a;
        Unk_SsWatch* e = (Unk_SsWatch*)operator new[](n * sizeof(Unk_SsWatch));
        for (U64 i = 0; i < n; ++i) {
            e[i].field_14 = 0;
            e[i].m_value = 0;
        }
        a->m_entries = e;
        a->m_capacity = n;
        a->m_count = 0;
    }
    bool ok;
    {
        Unk_ScopedProcessWriteLock lock("", 0, "");
        ok = true;
        if (Process* owner = Unk_SsOwner(this)) {
            Process* go = Unk_SsGameObject(owner);
            if (go) {
                typedef I32 (*Fn)(Process*, const Unk_SsOptions*);
                if ((*(Fn*)(*(U8**)go + 0x360))(go, pOptions) > 0)
                    ok = false;
            }
        }
    }
    return ok;
}

static inline void Unk_Relocate(void* pField, I64 delta, uintptr_t lo, uintptr_t hi)
{
    uintptr_t v = *(uintptr_t*)pField;
    if (v < hi && v >= lo && v != 0)
        *(uintptr_t*)pField = v + delta;
}

// @func 0x00764080
// INFERRED: relocate the instance's heap pointers by `delta` when they lie in
// [lo, hi): the watch entries, the watch array, the variable storage.
void sub_0764080(SsInstance* self, I64 delta, uintptr_t lo, uintptr_t hi)
{
    if (self->m_pWatches)
        Unk_Relocate(&self->m_pWatches->m_entries, delta, lo, hi);
    Unk_Relocate(&self->m_pWatches, delta, lo, hi);
    Unk_Relocate(&self->m_pVarData, delta, lo, hi);
}

// Record written by sub_07640e0 / read by Deserialize (0x100 bits).        [V]
struct Unk_SsInstanceSave
{
    StringId32 m_stateId;     // +0x00 m_stateId
    U32        m_startFrame;  // +0x04 field_40
    U32        m_stateFrame;  // +0x08 field_44
    I32        m_varBytes;    // +0x0c size of the variable block that follows
    U32        field_68;      // +0x10
    U8         field_6c;      // +0x14
    U8         pad_15[3];
    U32        m_numSlots;    // +0x18
    U32        m_flags;       // +0x1c
};
// One slot (0x80 bits).
struct Unk_SsInstanceSlotSave
{
    U32        field_00;
    U32        field_04;
    U32        field_08;
    StringId32 m_sid;
};

// @func 0x007640e0
// INFERRED: serialise the instance into a bit stream (version byte 1, header, the
// variable block, the slots).
void sub_07640e0(SsInstance* self, Unk_BitStream* pStream)
{
    pStream->sub_0bfe770(1);
    Unk_SsInstanceSave h;
    h.m_stateId = self->m_stateId;
    h.m_startFrame = self->field_40;
    h.m_stateFrame = self->field_44;
    StateScript* s = Unk_SsScript(self);
    I32 varBytes = 0;
    if (s->m_pVars) {
        s = Unk_SsScript(self);
        varBytes = (I32)s->m_pVars->m_dataSize;
    }
    h.field_68 = self->m_contextId;
    h.field_6c = (U8)self->m_contextKind;
    h.m_numSlots = self->m_numSlots;
    h.m_flags = self->m_flags;
    h.m_varBytes = varBytes;
    pStream->sub_0bff2f0((const uint8_t*)&h, 0x100);
    if (varBytes > 0 && self->m_pVarData)
        pStream->sub_0bff2f0(self->m_pVarData, varBytes);
    for (U32 i = 0; i < self->m_numSlots; ++i) {
        const Unk_SsInstSlot& slot = self->m_slots[i];
        Unk_SsInstanceSlotSave r;
        r.field_00 = slot.m_kind;
        r.field_04 = slot.m_key;
        r.field_08 = (U32)slot.m_value;
        if (slot.m_indexed) {
            char buf[9];
            snprintf(buf, 9, "%08x", slot.m_index);
            buf[8] = 0;
            r.m_sid = sub_0be8610(slot.m_sid, buf, false);
        } else {
            r.m_sid = slot.m_sid;
        }
        pStream->sub_0bff2f0((const uint8_t*)&r, 0x80);
    }
}

// @func 0x00764270
// Read back what sub_07640e0 wrote.  Name from the assert function string [N].
// UNRESOLVED: the variable block is read with the bit count left over from the
// previous call (rdx not reloaded), as in the original.
void Deserialize(SsInstance* self, Unk_BitStream* pStream)
{
    uint8_t version;
    pStream->sub_0bff940(&version);
    if (version != 1) {
        RECON_ASSERT_FAIL("U32(version) == kSerializeVersion", s_file, "Deserialize", "", 0x1b3);
        if (version != 1)
            return;
    }
    Unk_SsInstanceSave h;
    pStream->sub_0bffad0((uint8_t*)&h, 0x100);
    if (h.m_varBytes > 0)
        pStream->sub_0bffad0(self->m_pVarData, h.m_varBytes);
    // Q14: Walk the slots with a wide index, reading the ID before setting the fallback name.
    if (h.m_numSlots) {
        uint64_t i = 0;
        do {
            Unk_SsInstanceSlotSave r;
            pStream->sub_0bffad0((uint8_t*)&r, 0x80);
            Unk_SsInstSlot& slot = self->m_slots[i];
            slot.m_kind = r.field_00;
            slot.m_key = r.field_04;
            __builtin_memcpy(&slot.m_value, &r.field_08, sizeof(r.field_08));   // low half only
            const auto id = r.m_sid;
            slot.m_name = "<unknown>";
            slot.m_sid = id;
            slot.m_index = 0;
            slot.m_indexed = false;
        } while (++i < h.m_numSlots);
    }
    self->m_stateId = h.m_stateId;
    self->field_40 = h.m_startFrame;
    self->field_44 = h.m_stateFrame;
    self->m_contextId = h.field_68;
    self->m_contextKind = h.field_6c;
    self->m_flags = h.m_flags;
}

// @func 0x007643b0
// INFERRED: set the stop reason unless one is pending.
void sub_07643b0(SsInstance* self, const char* reason)
{
    if (self->field_70 == NULL)
        self->field_70 = reason;
}

// @func 0x007643c0
const char* sub_07643c0(SsInstance* self)
{
    return self->field_70;
}

void sub_0764670(SsInstance* self);
bool sub_0764980(SsInstance* self, StringId32 stateId, bool force);

// @func 0x007643d0
// INFERRED: detach from the script (empty script pointer), hand the owner's child
// processes to the owner's parent (track-group children are told the script is
// being reloaded; child SsProcesses are reparented too), then stop (0x764670).
void sub_07643d0(SsInstance* self)
{
    Unk_ScriptPointer p;
    p.m_ptr = NULL;
    p.m_loadCount = -1;
    p.m_id = 0;
    p.m_pInfo = NULL;
    sub_002e8f0(&p);
    self->m_script = p;
    if (Process* owner = Unk_SsOwner(self)) {
        Process* parent = sub_0a7dce0(owner);
        if (parent == NULL)
            parent = g_1769bb0.field_f0;   // "ScriptTree"
        Process* c = sub_0a7dd00(owner);
        while (c) {
            SsTrackGroupProcess* grp = sub_0774ca0(c);
            Process* tg = Unk_TypeRecordIsA(c->field_38, g_163b198) ? c : NULL;   // child SsProcess
            Process* next = sub_0a7dd20(c);
            if (grp) {
                sub_0773db0(&grp->m_group);
            } else if (parent == NULL) {
                if (tg && !(tg->m_flags & 4))
                    tg->ChangeParentProcess(NULL);
            } else if (tg && !(tg->m_flags & 4)) {
                tg->ChangeParentProcess(parent);
            } else if (!(c->m_flags & 4)) {
                c->ChangeParentProcess(parent);
            }
            c = next;
        }
    }
    sub_0764670(self);
}

// @func 0x00764630
// INFERRED: checked cast to SsProcess (type record g_163b198).
Process* sub_0764630(Process* p)
{
    Process* r = NULL;
    if (p && Unk_TypeRecordIsA(p->field_38, g_163b198))
        r = p;
    return r;
}

// @func 0x00764670
// INFERRED: end the script (go to state 0); a game-object owner only has two flag
// bits cleared (+0x42 &= 0x5f), any other owner is killed.  '$script::end-script'.
void sub_0764670(SsInstance* self)
{
    sub_0764980(self, 0, false);
    // Q14: Check the owner record on each lookup before reading its process ID.
    auto ownerOf = [self]() { return self->m_pOwnerRec ? Unk_SsOwner(self) : nullptr; };
    if (Process* owner = ownerOf()) {
        if (Process* go = Unk_SsGameObject(owner)) {
            ((U8*)go)[0x42] &= 0x5f;
            return;
        }
    }
    sub_0a7f5b0(ownerOf());
}

StringId32 sub_076f610(const StateScript* s);         // state-script.cpp: m_nameId
StringId32 sub_076ef60(const Unk_SsStateDef* st);     // state-script.cpp: m_stateId

// @func 0x00764790
// INFERRED: shutdown: tell the owner (message 0x0a14ad5a) unless g_17152a0, drop the
// region-context record, unregister from the manager, go to state 0.
void sub_0764790(SsInstance* self)
{
    if (!g_17152a0) {
        bool prev = sub_0a780a0(&g_1769bb0, true);
        Unk_ProcessHandleRec* rec = NULL;
        U32 pid = 0;
        if (Process* owner = Unk_SsOwner(self)) {
            rec = owner->m_pHandle;
            pid = owner->field_8c;
        }
        Unk_BoxedValue e0 = {0, 0, 0}, e1 = {0, 0, 0}, e2 = {0, 0, 0}, e3 = {0, 0, 0};
        Unk_BoxedValue r;
        sub_0a71ca0(&r, NULL, 0, kMsgScriptEnded, rec, pid, &e0, &e1, &e2, &e3);
        sub_0a780a0(&g_1769bb0, prev);
    }
    if (((U8*)&g_1642b90)[0x3e]) {   // UNRESOLVED manager debug flag (+0x3e)
        if (StateScript* s = Unk_SsScript(self))
            sub_076f610(s);           // name for a message compiled out
    }
    if (self->field_38 != -1) {
        sub_0775ee0(&g_1642b90, self->field_38);
        self->field_38 = -1;
    }
    sub_0778670(&g_1642b90, self);
    sub_0764980(self, 0, false);
}

void sub_0777140(Unk_SsManager* pMgr);                              // ss-manager.cpp [I]
void KillAllTrackGroups(SsInstance* self);
void sub_076efe0(const Unk_SsStateDef* st, SsInstance* pInst);      // state-script.cpp: enter handlers (kind 0)
void sub_076f050(const Unk_SsStateDef* st, SsInstance* pInst);      // state-script.cpp: exit handlers (kind 1)

// @func 0x00764980
// INFERRED: 'go': change state.  Kills the running track groups, runs the exit
// handlers of the old state and of the any-state (0x29ba234b), records the new state
// and its start frame, runs the enter handlers.  Prints an error for an unknown state.
bool sub_0764980(SsInstance* self, StringId32 stateId, bool force)
{
    if (stateId == 0x29ba234b || Unk_SsFlags(self).m_stopped || (self->m_stateId == stateId && !force))
        return false;
    sub_0777140(&g_1642b90);
    StateScript* s = Unk_SsScript(self);
    if (self->field_70 == NULL)
        self->field_70 = "Changed State";
    KillAllTrackGroups(self);
    self->field_70 = NULL;
    self->m_flags |= 0x80;
    const Unk_SsStateDef* any = NULL;
    if (StateScript* s2 = Unk_SsScript(self))
        any = sub_076f650(s2, 0x29ba234b);
    StringId32 oldId = self->m_stateId;
    const Unk_SsStateDef* oldState = NULL;
    bool hadOld = false;
    StateScript* s3 = s ? s : Unk_SsScript(self);
    if (s3) {
        oldState = sub_076f650(s3, oldId);
        if (oldState) {
            sub_076f050(oldState, self);
            hadOld = true;
        }
    }
    if (any)
        sub_076f050(any, self);
    self->m_stateId = stateId;
    self->field_44 = Unk_SsClock(self)->m_frame;
    StateScript* s4 = s ? s : Unk_SsScript(self);
    if (s4) {
        if (const Unk_SsStateDef* st = sub_076f650(s4, stateId)) {
            sub_076efe0(st, self);
            if (any)
                sub_076efe0(any, self);
            return true;
        }
    }
    if (stateId != 0) {
        const char* scriptName = "<none>";
        const char* oldName = "<none>";
        if (s) {
            sub_076f610(s);      // DevKitOnly name lookup, "" in this build
            scriptName = "";
        }
        if (hadOld) {
            sub_076ef60(oldState);
            oldName = "";
        }
        sub_0bedd70("go: Attempt to go to non-existent state '%s'\n    from '%s' state '%s'\n", "",
                    scriptName, oldName);
    }
    return true;
}

// @func 0x00764c10
// INFERRED: SsInstance of a process (asks it with message 0xdbb01bf4).
SsInstance* sub_0764c10(Process* p)
{
    return Unk_SsInstanceOf(p);
}

// @func 0x00764cd0
// INFERRED: seconds in the instance's time base (net clock since its start, else
// game clock since the instance started).  '$script::frame-range'.
float sub_0764cd0(SsInstance* self)
{
    const U8 net = *(const U8*)&self->m_flags & 0x10;
    const I32& start = net == 0 ? *(const I32*)&self->field_40 : *(const I32*)(*(U8**)((U8*)&g_1524a70 + 0x10) + 0x34);
    const Unk_SsClockPair* pClocks = (const Unk_SsClockPair*)g_1524a70.field_18;
    const Clock& c = net != 0 ? pClocks->m_netClock : pClocks->m_gameClock;
    return (float)(c.m_frame - start) / 300.0f;
}

// @func 0x00764d20
// Same, asserting the net clock ('m_bUseNetClock' [N]).
float GetNetTimeSeconds(SsInstance* self)
{
    if (!Unk_SsFlags(self).m_bNetClock)
        RECON_ASSERT_FAIL("m_bUseNetClock", s_file, "GetNetTimeSeconds", "", 0x267);
    const U8 net = *(const U8*)&self->m_flags & 0x10;
    const I32& start = net == 0 ? *(const I32*)&self->field_40 : *(const I32*)(*(U8**)((U8*)&g_1524a70 + 0x10) + 0x34);
    const Unk_SsClockPair* pClocks = (const Unk_SsClockPair*)g_1524a70.field_18;
    const Clock& c = net != 0 ? pClocks->m_netClock : pClocks->m_gameClock;
    return (float)(c.m_frame - start) / 300.0f;
}

// @func 0x00764dc0
// INFERRED: variable declaration by name; mode 2 any, 1 instance variables only,
// 0 script constants only.
const Unk_SsVarDecl* sub_0764dc0(SsInstance* self, StringId32 name, I32 mode)
{
    StateScript* s = Unk_SsScript(self);
    if (s == NULL)
        return NULL;
    const Unk_SsVarTable* t = s->m_pVars;
    if (t == NULL)
        return NULL;
    U32 n = t->m_count;
    for (U32 i = 0; i < n; ++i) {
        if (t->m_entries[i].m_name == name) {
            const Unk_SsVarDecl* e = &t->m_entries[i];
            if (mode != 2) {
                const U32 flags = e->m_flags;
                if (mode == 1) {
                    if (!(flags & 1))
                        e = NULL;
                } else if (mode != 0 || (flags & 1)) {
                    e = NULL;
                }
            }
            return e;
        }
    }
    return NULL;
}

// @func 0x00764e80
// INFERRED: the instance has a tag: spawner tag, region tag, or a script constant
// with a default value.
bool sub_0764e80(SsInstance* self, StringId32 key)
{
    if (self->m_pSpawner && sub_079ea80(self->m_pSpawner->m_pProps, key))
        return true;
    if (self->m_pRegion && sub_0806410(self->m_pRegion, key))
        return true;
    const Unk_SsVarDecl* e = Unk_SsFindVar(self, key);
    if (e != NULL && !(U16)(e->m_flags & 1) && e->m_pDefault != NULL)
        return true;
    return false;
}

SsInstance* sub_0764fe0(StringId32 userId);

// @func 0x00764f70
// INFERRED: '$script::tag-specified?' for an object id: its instance, else the spawner.
bool sub_0764f70(StringId32 objectId, StringId32 key)
{
    SsInstance* inst = sub_0764fe0(objectId);
    if (inst)
        return sub_0764e80(inst, key);
    if (objectId != 0xffb75566 && objectId != 0) {
        if (EntitySpawner* sp = sub_07a0730(g_1524a70.field_48, objectId)) {
            const bool found = sub_079ea80(sp->m_pProps, key) != NULL;
            if (found)
                return true;
        }
    }
    return false;
}

// @func 0x00764fe0
// INFERRED: script instance for an object id: the process with that user id asked
// for its instance; 0 / 0xffb75566 (self [I]) mean the current context's instance
// (ss-context.cpp GetScriptInstance, inlined).
SsInstance* sub_0764fe0(StringId32 userId)
{
    // Q14: resolve zero and self through the current context before the process lookup.
    if (userId == 0 || userId == 0xffb75566)
        return sub_07624b0(sub_0761c10(), -1);
    Process* p = sub_0a7a3d0(&g_1769bb0, userId);
    return Unk_SsInstanceOf(p);
}

// Spawner tag value (0x79ea80) or NULL.
static inline const Unk_EntityDbValue* Unk_SsSpawnerTag(SsInstance* self, StringId32 key)
{
    return self->m_pSpawner ? sub_079ea80(self->m_pSpawner->m_pProps, key) : NULL;
}

// @func 0x007650d0
// INFERRED: tag as string id: spawner (type 5 / 0xd), region, script symbol constant.
bool sub_07650d0(SsInstance* self, StringId32 key, StringId32* pOut)
{
    if (self->m_pSpawner) {
        const Unk_EntityDbValue* t = sub_079ea80(self->m_pSpawner->m_pProps, key);
        if (t && (t->m_type == 5 || t->m_type == 0xd)) {
            union { StringId32 m_id; U64 m_raw; } def;   // Q14: both ids live in 8-byte slots [V 0x76510d]
            def.m_id = 0;
            *pOut = sub_079eba0(t, &def.m_id);
            return true;
        }
    }
    if (self->m_pRegion) {
        union { StringId32 m_id; U64 m_raw; } v;
        if (sub_0805ff0(self->m_pRegion, key, &v.m_id)) {
            *pOut = v.m_id;
            return true;
        }
    }
    const Unk_SsVarDecl* e = Unk_SsFindVar(self, key);
    if (e && !(e->m_flags & 1) && e->m_type == kSsTypeSymbol && e->m_pDefault) {
        *pOut = *(const StringId32*)e->m_pDefault;
        return true;
    }
    return false;
}

// @func 0x00765210
// INFERRED: '$script::tag-symbol' for an object id.
bool sub_0765210(StringId32 objectId, StringId32 key, StringId32* pOut)
{
    SsInstance* inst = sub_0764fe0(objectId);
    if (inst)
        return sub_07650d0(inst, key, pOut);
    if (objectId == 0xffb75566 || objectId == 0)
        return false;
    EntitySpawner* sp = sub_07a0730(g_1524a70.field_48, objectId);
    if (sp == NULL)
        return false;
    const Unk_EntityDbValue* t = sub_079ea80(sp->m_pProps, key);
    // Q14: zero-extended read; (type | 8) == 0xd is false for any negative type either way.
    if (t == NULL || ((U16)t->m_type | 8) != 0xd)
        return false;
    union { StringId32 m_id; U64 m_raw; } def;   // Q14: the default lives in an 8-byte slot [V 0x76527d]
    def.m_id = 0;
    *pOut = sub_079eba0(t, &def.m_id);
    return true;
}

// @func 0x007652b0
// INFERRED: tag as string: spawner (type 5), region.
bool sub_07652b0(SsInstance* self, StringId32 key, const char** pOut)
{
    const char* def;   // Q14: both strings keep their own slot [V 0x7652e9, 0x76530c]
    const char* v;
    if (self->m_pSpawner) {
        const Unk_EntityDbValue* t = sub_079ea80(self->m_pSpawner->m_pProps, key);
        if (t && t->m_type == 5) {
            def = NULL;
            *pOut = sub_079ebd0(t, &def);
            return true;
        }
    }
    if (self->m_pRegion && sub_08081c0(self->m_pRegion, key, &v)) {
        *pOut = v;
        return true;
    }
    return false;
}

// @func 0x00765340
// INFERRED: '$script::tag-string' for an object id (0x7652b0 inlined).
bool sub_0765340(StringId32 objectId, StringId32 key, const char** pOut)
{
    SsInstance* inst = sub_0764fe0(objectId);
    if (inst)
        return sub_07652b0(inst, key, pOut);
    if (objectId != 0xffb75566 && objectId != 0) {
        if (EntitySpawner* sp = sub_07a0730(g_1524a70.field_48, objectId)) {
            const Unk_EntityDbValue* t = sub_079ea80(sp->m_pProps, key);
            if (t && t->m_type == 5) {
                const char* def = NULL;
                *pOut = sub_079ebd0(t, &def);
                return true;
            }
        }
    }
    return false;
}

// @func 0x00765430
// INFERRED: tag as float: spawner (type 4 or 1), region, script constant (float, or
// bool as 0/1).
bool sub_0765430(SsInstance* self, StringId32 key, float* pOut)
{
    float v;
    const Unk_EntityDbValue* t = Unk_SsSpawnerTag(self, key);
    if (t && (t->m_type == 4 || t->m_type == 1)) {
        float def = 0.0f;
        v = sub_079ebe0(t, &def);
    } else {
        if (self->m_pRegion && sub_0808210(self->m_pRegion, key, &v)) {
            *pOut = v;
            return true;
        }
        const Unk_SsVarDecl* e = Unk_SsFindVar(self, key);
        if (e == NULL || (e->m_flags & 1) || e->m_pDefault == NULL)
            return false;
        if (e->m_type == kSsTypeBool)
            v = *(const bool*)e->m_pDefault ? 1.0f : 0.0f;
        else if (e->m_type == kSsTypeFloat)
            v = *(const float*)e->m_pDefault;
        else
            return false;
    }
    *pOut = v;
    return true;
}

// @func 0x00765590
// INFERRED: '$script::tag-float' for an object id.
bool sub_0765590(StringId32 objectId, StringId32 key, float* pOut)
{
    SsInstance* inst = sub_0764fe0(objectId);
    if (inst)
        return sub_0765430(inst, key, pOut);
    if (objectId == 0xffb75566 || objectId == 0)
        return false;
    EntitySpawner* sp = sub_07a0730(g_1524a70.field_48, objectId);
    if (sp == NULL)
        return false;
    const Unk_EntityDbValue* t = sub_079ea80(sp->m_pProps, key);
    if (t == NULL || !(t->m_type == 4 || t->m_type == 1))
        return false;
    float def = 0.0f;
    *pOut = sub_079ebe0(t, &def);
    return true;
}

// @func 0x00765640
// INFERRED: tag as int: spawner (type 1), region, script constant (int, or bool).
bool sub_0765640(SsInstance* self, StringId32 key, I32* pOut)
{
    I32 v;
    const Unk_EntityDbValue* t = Unk_SsSpawnerTag(self, key);
    if (t && t->m_type == 1) {
        I32 def = 0;
        v = sub_079eb40(t, &def);
    } else if (self->m_pRegion == NULL || !sub_0808250(self->m_pRegion, key, &v)) {
        const Unk_SsVarDecl* e = Unk_SsFindVar(self, key);
        if (e == NULL || (e->m_flags & 1) || e->m_pDefault == NULL)
            return false;
        if (e->m_type == kSsTypeBool)
            v = *(const bool*)e->m_pDefault;
        else if (e->m_type == kSsTypeInt)
            v = *(const I32*)e->m_pDefault;
        else
            return false;
    }
    *pOut = v;
    return true;
}

// @func 0x00765780
// INFERRED: '$script::tag-int32' for an object id.
bool sub_0765780(StringId32 objectId, StringId32 key, I32* pOut)
{
    SsInstance* inst = sub_0764fe0(objectId);
    if (inst)
        return sub_0765640(inst, key, pOut);
    if (objectId == 0xffb75566 || objectId == 0)
        return false;
    EntitySpawner* sp = sub_07a0730(g_1524a70.field_48, objectId);
    if (sp == NULL)
        return false;
    const Unk_EntityDbValue* t = sub_079ea80(sp->m_pProps, key);
    if (t == NULL || t->m_type != 1)
        return false;
    I32 def = 0;
    *pOut = sub_079eb40(t, &def);
    return true;
}

// @func 0x00765820
// INFERRED: tag as boolean: int != 0, float != 0, or a symbol that is not one of the
// four "false" symbols.
bool sub_0765820(SsInstance* self, StringId32 key, bool* pOut)
{
    I32 i = 0;
    float f = 0.0f;
    union { StringId32 m_id; U64 m_raw; } sym;   // Q14: the symbol lives in an 8-byte slot [V 0x76588b]
    sym.m_id = 0;
    if (sub_0765640(self, key, &i)) {
        *pOut = i != 0;
        return true;
    }
    if (sub_0765430(self, key, &f)) {
        *pOut = f != 0.0f;
        return true;
    }
    if (!sub_07650d0(self, key, &sym.m_id))
        return false;
    *pOut = Unk_SsSymbolIsTrue(sym.m_id);
    return true;
}

// @func 0x007658f0
// INFERRED: '$script::tag-boolean' for an object id (int, float, then symbol).
bool sub_07658f0(StringId32 objectId, StringId32 key, bool* pOut)
{
    I32 i = 0;
    float f = 0.0f;
    StringId32 sym = 0;
    SsInstance* inst = sub_0764fe0(objectId);
    if (inst == NULL) {
        if (objectId != 0xffb75566 && objectId != 0) {
            EntitySpawner* sp = sub_07a0730(g_1524a70.field_48, objectId);
            if (sp) {
                const Unk_EntityDbValue* t = sub_079ea80(sp->m_pProps, key);
                if (t && t->m_type == 1) {
                    I32 def = 0;
                    i = sub_079eb40(t, &def);
                    *pOut = i != 0;
                    return true;
                }
            }
        }
    } else if (sub_0765640(inst, key, &i)) {
        *pOut = i != 0;
        return true;
    }
    inst = sub_0764fe0(objectId);
    if (inst == NULL) {
        if (objectId != 0xffb75566 && objectId != 0) {
            EntitySpawner* sp = sub_07a0730(g_1524a70.field_48, objectId);
            if (sp) {
                const Unk_EntityDbValue* t = sub_079ea80(sp->m_pProps, key);
                if (t && (t->m_type == 4 || t->m_type == 1)) {
                    float def = 0.0f;
                    f = sub_079ebe0(t, &def);
                    *pOut = f != 0.0f;
                    return true;
                }
            }
        }
    } else if (sub_0765430(inst, key, &f)) {
        *pOut = f != 0.0f;
        return true;
    }
    inst = sub_0764fe0(objectId);
    if (inst == NULL) {
        if (objectId == 0xffb75566 || objectId == 0)
            return false;
        EntitySpawner* sp = sub_07a0730(g_1524a70.field_48, objectId);
        if (sp == NULL)
            return false;
        const Unk_EntityDbValue* t = sub_079ea80(sp->m_pProps, key);
        if (t == NULL || (t->m_type | 8) != 0xd)
            return false;
        StringId32 def = 0;
        sym = sub_079eba0(t, &def);
    } else if (!sub_07650d0(inst, key, &sym)) {
        return false;
    }
    *pOut = Unk_SsSymbolIsTrue(sym);
    return true;
}

// @func 0x00765af0
// INFERRED: tag as vector: spawner (types 7..9, w cleared), script constant of a
// vector type.
bool sub_0765af0(SsInstance* self, StringId32 key, Unk_Vec4* pOut)
{
    const Unk_EntityDbValue* t = Unk_SsSpawnerTag(self, key);
    if (t && (U16)(t->m_type - 7) < 3) {
        Unk_Vec4 def;
        memset(&def, 0, sizeof(def));
        Unk_Vec4 v = sub_079ec10(t, &def);
        ((float*)&v)[3] = 0.0f;
        *pOut = v;
        return true;
    }
    const Unk_SsVarDecl* e = Unk_SsFindVar(self, key);
    if (e == NULL || (e->m_flags & 1) || e->m_pDefault == NULL)
        return false;
    if (e->m_type != kSsTypeVec0 && e->m_type != kSsTypeVec2)
        return false;
    *pOut = *(const Unk_Vec4*)e->m_pDefault;
    return true;
}

// @func 0x00765c20
// INFERRED: vector tag for an object id.
bool sub_0765c20(StringId32 objectId, StringId32 key, Unk_Vec4* pOut)
{
    SsInstance* inst = sub_0764fe0(objectId);
    if (inst)
        return sub_0765af0(inst, key, pOut);
    if (objectId == 0xffb75566 || objectId == 0)
        return false;
    EntitySpawner* sp = sub_07a0730(g_1524a70.field_48, objectId);
    if (sp == NULL)
        return false;
    const Unk_EntityDbValue* t = sub_079ea80(sp->m_pProps, key);
    if (t == NULL || (U16)(t->m_type - 7) >= 3)
        return false;
    Unk_Vec4 def;
    memset(&def, 0, sizeof(def));
    Unk_Vec4 v = sub_079ec10(t, &def);
    ((float*)&v)[3] = 0.0f;
    *pOut = v;
    return true;
}

// Instance variable (flag bit 0) by name while the instance is alive (inlined in
// the get/set family below).  INFERRED helper.
static inline const Unk_SsVarDecl* Unk_SsFindInstVar(SsInstance* self, StringId32 name)
{
    StateScript* s = Unk_SsScript(self);
    if (s == NULL || (self->m_flags & 2) || s->m_pVars == NULL)
        return NULL;
    const Unk_SsVarTable* t = s->m_pVars;
    for (U32 i = 0; i < t->m_count; ++i)
        if (t->m_entries[i].m_name == name && (t->m_entries[i].m_flags & 1))
            return &t->m_entries[i];
    return NULL;
}

// @func 0x00765ce0
// INFERRED: instance variable declaration by name.
const Unk_SsVarDecl* sub_0765ce0(SsInstance* self, StringId32 name)
{
    // Q14: Use this loop form to match the index and address calculation.
    StateScript* s = Unk_SsScript(self);
    if (s == NULL || (self->m_flags & 2) || s->m_pVars == NULL)
        return NULL;
    const Unk_SsVarTable* t = s->m_pVars;
    auto entry = t->m_entries;
    for (U32 i = 0; i < t->m_count; ++i, ++entry)
        if (entry->m_name == name && (entry->m_flags & 1))
            return entry;
    return NULL;
}

// @func 0x00765d80
// INFERRED: get a symbol variable ('$script::get-symbol').
bool sub_0765d80(SsInstance* self, StringId32 name, StringId32* pOut)
{
    const Unk_SsVarDecl* e = Unk_SsFindInstVar(self, name);
    if (e == NULL || self->m_pVarData == NULL || e->m_type != kSsTypeSymbol)
        return false;
    *pOut = *(const StringId32*)(self->m_pVarData + e->m_offset);
    return true;
}

// @func 0x00765e70
// INFERRED: set a symbol variable ('$script::set-symbol').
bool sub_0765e70(SsInstance* self, StringId32 name, StringId32 value)
{
    const Unk_SsVarDecl* e = Unk_SsFindInstVar(self, name);
    if (e == NULL || self->m_pVarData == NULL || e->m_type != kSsTypeSymbol)
        return false;
    *(StringId32*)(self->m_pVarData + e->m_offset) = value;
    return true;
}

// @func 0x00765f50
// INFERRED: get a float variable ('$script::get-float').
bool sub_0765f50(SsInstance* self, StringId32 name, float* pOut)
{
    const Unk_SsVarDecl* e = Unk_SsFindInstVar(self, name);
    if (e == NULL || self->m_pVarData == NULL)
        return false;
    if (e->m_type != kSsTypeFloat && e->m_type != kSsTypeFloat2)
        return false;
    *pOut = *(const float*)(self->m_pVarData + e->m_offset);
    return true;
}

// @func 0x00766040
// INFERRED: set a float variable ('$script::set-float').  The value comes first
// (xmm0).
bool sub_0766040(float value, SsInstance* self, StringId32 name)
{
    const Unk_SsVarDecl* e = Unk_SsFindInstVar(self, name);
    if (e == NULL || self->m_pVarData == NULL)
        return false;
    if (e->m_type != kSsTypeFloat && e->m_type != kSsTypeFloat2)
        return false;
    *(float*)(self->m_pVarData + e->m_offset) = value;
    return true;
}

// @func 0x00766130
// INFERRED: get an int variable ('$script::get-int32').
bool sub_0766130(SsInstance* self, StringId32 name, I32* pOut)
{
    const Unk_SsVarDecl* e = Unk_SsFindInstVar(self, name);
    if (e == NULL || self->m_pVarData == NULL || e->m_type != kSsTypeInt)
        return false;
    *pOut = *(const I32*)(self->m_pVarData + e->m_offset);
    return true;
}

void sub_0766400(SsInstance* self, I32 kind, float delay, Unk_SsSignalId signal);

// Watch slot kinds (Unk_SsInstSlot::field_00).  [I]
enum
{
    kSsSlotVarEquals = 1,   // m_key variable name, m_value value (AddWatchInt)
    kSsSlotEvent     = 2,   // m_key event id, m_value argument (AddWatchEvent)
};
// The slot's signal (bytes +0x10..+0x27 have the Unk_SsSignalId layout).  [V]
static inline const Unk_SsSignalId& Unk_SsSlotSignal(const Unk_SsInstSlot& s)
{
    return *(const Unk_SsSignalId*)&s.m_name;
}
static inline void Unk_SsEraseSlot(SsInstance* self, U32 i)
{
    U32 n = self->m_numSlots;
    if (i < n) {
        U32 tail = n - i - 1;
        if (tail != 0)
            memmove(&self->m_slots[i], &self->m_slots[i + 1], (U64)tail * sizeof(Unk_SsInstSlot));
        self->m_numSlots = n - 1;
    }
}

// @func 0x00766220
// INFERRED: set an int variable ('$script::set-int32').  When the value changes
// (and variables are not being initialised, flag 1) every slot waiting for this
// variable to reach the new value is signalled and removed.
bool sub_0766220(SsInstance* self, StringId32 name, I32 value)
{
    const Unk_SsVarDecl* e = Unk_SsFindInstVar(self, name);
    if (e == NULL || self->m_pVarData == NULL || e->m_type != kSsTypeInt)
        return false;
    I32* p = (I32*)(self->m_pVarData + e->m_offset);
    I32 old = *p;
    *p = value;
    if (old != value && !(self->m_flags & 1)) {
        for (I32 i = (I32)self->m_numSlots - 1; i >= 0; --i) {
            const Unk_SsInstSlot& s = self->m_slots[i];
            if (s.m_kind == kSsSlotVarEquals && s.m_key == name && (I32)s.m_value == value) {
                sub_0766400(self, 1, 0.0f, Unk_SsSlotSignal(s));
                Unk_SsEraseSlot(self, (U32)i);
            }
        }
    }
    return true;
}

// @func 0x00766400
// INFERRED: raise a signal in every live SsTrackGroupProcess child of the owner
// (type id 0xb80f53f8), at the group's current time plus `delay`.
void sub_0766400(SsInstance* self, I32 kind, float delay, Unk_SsSignalId signal)
{
    Process* owner = Unk_SsOwner(self);
    if (owner == NULL)
        return;
    for (Process* c = sub_0a7dd00(owner); c; c = sub_0a7dd20(c)) {
        if (c->field_30 == 0xb80f53f8 && !(c->m_flags & 4)) {
            SsTrackGroupProcess* g = (SsTrackGroupProcess*)c;
            float now = sub_07745f0(&g->m_group);
            sub_076d9e0(&g->m_group.m_signals, kind, now + delay, signal);
        }
    }
}

// @func 0x00766530
// INFERRED: remove slot i.
void sub_0766530(SsInstance* self, U32 i)
{
    Unk_SsEraseSlot(self, i);
}

// @func 0x00766580
// INFERRED: get a string variable ('$script::get-int64' caller; 8-byte type 0x337ee25f).
bool sub_0766580(SsInstance* self, StringId32 name, U64* pOut)
{
    const Unk_SsVarDecl* e = Unk_SsFindInstVar(self, name);
    if (e == NULL || self->m_pVarData == NULL || e->m_type != kSsTypeString)
        return false;
    *pOut = *(const U64*)(self->m_pVarData + e->m_offset);
    return true;
}

// @func 0x00766670
// INFERRED: set the 8-byte variable ('$script::set-int64').
bool sub_0766670(SsInstance* self, StringId32 name, U64 value)
{
    const Unk_SsVarDecl* e = Unk_SsFindInstVar(self, name);
    if (e == NULL || self->m_pVarData == NULL || e->m_type != kSsTypeString)
        return false;
    *(U64*)(self->m_pVarData + e->m_offset) = value;
    return true;
}

// @func 0x00766750
// INFERRED: get a boolean variable ('$script::get-boolean').
bool sub_0766750(SsInstance* self, StringId32 name, bool* pOut)
{
    const Unk_SsVarDecl* e = Unk_SsFindInstVar(self, name);
    if (e == NULL || self->m_pVarData == NULL || e->m_type != kSsTypeBool)
        return false;
    *pOut = *(const U8*)(self->m_pVarData + e->m_offset) != 0;
    return true;
}

// @func 0x00766840
// INFERRED: set a boolean variable ('$script::set-boolean'); signals the slots
// waiting for the new truth value as sub_0766220 does.
bool sub_0766840(SsInstance* self, StringId32 name, bool value)
{
    const Unk_SsVarDecl* e = Unk_SsFindInstVar(self, name);
    if (e == NULL || self->m_pVarData == NULL || e->m_type != kSsTypeBool)
        return false;
    bool* p = (bool*)(self->m_pVarData + e->m_offset);
    bool old = *p;
    *p = value;
    if (old != value && !(self->m_flags & 1)) {
        for (I32 i = (I32)self->m_numSlots - 1; i >= 0; --i) {
            const Unk_SsInstSlot& s = self->m_slots[i];
            if (s.m_kind == kSsSlotVarEquals && s.m_key == name && ((U32)s.m_value != 0) == value) {
                sub_0766400(self, 1, 0.0f, Unk_SsSlotSignal(s));
                Unk_SsEraseSlot(self, (U32)i);
            }
        }
    }
    return true;
}

static inline bool Unk_SsIsVecType(StringId32 t)
{
    return t == kSsTypeVec2 || t == kSsTypeVec1 || t == kSsTypeVec0;
}

// @func 0x00766a30
// INFERRED: get a vector variable (any of the three 16-byte types).
bool sub_0766a30(SsInstance* self, StringId32 name, Unk_Vec4* pOut)
{
    const Unk_SsVarDecl* e = Unk_SsFindInstVar(self, name);
    if (e == NULL || self->m_pVarData == NULL || !Unk_SsIsVecType(e->m_type))
        return false;
    memcpy(pOut, self->m_pVarData + e->m_offset, 16);
    return true;
}

// @func 0x00766b30
// INFERRED: set a vector variable.
bool sub_0766b30(SsInstance* self, StringId32 name, const Unk_Vec4* pValue)
{
    const Unk_SsVarDecl* e = Unk_SsFindInstVar(self, name);
    if (e == NULL || self->m_pVarData == NULL || !Unk_SsIsVecType(e->m_type))
        return false;
    memcpy(self->m_pVarData + e->m_offset, pValue, 16);
    return true;
}

enum { kSsTypeBoundFrame = 0x376ed7b2 };   // BoundFrame variable [I: BoundFrame::operator=]

// @func 0x00766c30
// INFERRED: get a bound-frame variable ('$script::get-bound-frame').
bool sub_0766c30(SsInstance* self, StringId32 name, BoundFrame* pOut)
{
    const Unk_SsVarDecl* e = Unk_SsFindInstVar(self, name);
    if (e == NULL || self->m_pVarData == NULL || e->m_type != kSsTypeBoundFrame)
        return false;
    *pOut = *(const BoundFrame*)(self->m_pVarData + e->m_offset);
    return true;
}

// @func 0x00766d20
// INFERRED: set a bound-frame variable ('$script::set-bound-frame').
bool sub_0766d20(SsInstance* self, StringId32 name, const BoundFrame* pValue)
{
    const Unk_SsVarDecl* e = Unk_SsFindInstVar(self, name);
    if (e == NULL || self->m_pVarData == NULL || e->m_type != kSsTypeBoundFrame)
        return false;
    *(BoundFrame*)(self->m_pVarData + e->m_offset) = *pValue;
    return true;
}

enum { kSsTypeString2 = 0x4a708a9b };   // second 8-byte type; handled with kSsTypeString [V]

// @func 0x00766e10
// INFERRED: set every instance variable to its initial value: the instance's tag of
// that name (spawner tags, region tags, script constants; see 0x765430..), else the
// declaration's default, else zero.  Flag 1 is held while doing it so the setters do
// not fire watches.  The per-type setters (0x765e70, 0x766040, 0x766670, 0x766b30)
// are inlined in the original.
// Original quirk kept: a kSsTypeString2 variable goes through the kSsTypeString
// setter, whose type check fails, so it is never initialised.
void sub_0766e10(SsInstance* self, StateScript* pScript)
{
    if (self->m_flags & 2)
        return;
    if (pScript->m_pVars == NULL)
        return;
    self->m_flags |= 1;
    for (U32 i = 0; i < pScript->m_pVars->m_count; ++i) {
        const Unk_SsVarDecl* e = &pScript->m_pVars->m_entries[i];
        if (!(e->m_flags & 1))
            continue;
        StringId32 name = e->m_name;
        switch (e->m_type) {
        case kSsTypeBool: {
            I32 iv = 0;
            float fv = 0.0f;
            StringId32 sym = 0;
            bool b;
            if (sub_0765640(self, name, &iv))
                b = iv != 0;
            else if (sub_0765430(self, name, &fv))
                b = fv != 0.0f;
            else if (sub_07650d0(self, name, &sym))
                b = Unk_SsSymbolIsTrue(sym);
            else
                b = e->m_pDefault ? *(const I32*)e->m_pDefault != 0 : false;
            sub_0766840(self, name, b);
            break;
        }
        case kSsTypeInt: {
            I32 iv;
            if (!sub_0765640(self, name, &iv))
                iv = e->m_pDefault ? *(const I32*)e->m_pDefault : 0;
            sub_0766220(self, name, iv);
            break;
        }
        case kSsTypeSymbol: {
            // A string tag is hashed; a symbol tag is not consulted here.
            const char* str = NULL;
            const Unk_EntityDbValue* t = Unk_SsSpawnerTag(self, name);
            StringId32 v;
            if (t && t->m_type == 5) {
                const char* def = NULL;
                str = sub_079ebd0(t, &def);
                v = StringToStringId(str, true);
            } else if (self->m_pRegion && sub_08081c0(self->m_pRegion, name, &str)) {
                v = StringToStringId(str, true);
            } else {
                v = e->m_pDefault ? *(const StringId32*)e->m_pDefault : 0;
            }
            sub_0765e70(self, name, v);
            break;
        }
        case kSsTypeFloat:
        case kSsTypeFloat2: {
            float fv;
            if (!sub_0765430(self, name, &fv))
                fv = e->m_pDefault ? *(const float*)e->m_pDefault : 0.0f;
            sub_0766040(fv, self, name);
            break;
        }
        case kSsTypeVec0:
        case kSsTypeVec1:
        case kSsTypeVec2: {
            Unk_Vec4 v;
            if (!sub_0765af0(self, name, &v)) {
                if (e->m_pDefault)
                    memcpy(&v, e->m_pDefault, sizeof(v));
                else
                    memset(&v, 0, sizeof(v));
            }
            sub_0766b30(self, name, &v);
            break;
        }
        case kSsTypeString:
        case kSsTypeString2:
            sub_0766670(self, name, e->m_pDefault ? *(const U64*)e->m_pDefault : 0);
            break;
        case kSsTypeBoundFrame: {
            const BoundFrame* p = (const BoundFrame*)e->m_pDefault;
            BoundFrame tmp;
            if (p == NULL) {
                sub_0a7b8e0(&tmp);   // called with a second argument 0 in the original
                p = &tmp;
            }
            sub_0766d20(self, name, p);
            break;
        }
        default:
            break;
        }
    }
    self->m_flags &= ~1u;
}

// @func 0x00767c20
// INFERRED: reset the variables to their initial values (when the storage exists).
void sub_0767c20(SsInstance* self)
{
    StateScript* s = Unk_SsScript(self);
    if (s == NULL || self->m_pVarData == NULL)
        return;
    sub_0766e10(self, s);
}

// @func 0x00767c80
// INFERRED: watch slot waiting for variable `name` to equal `value`.
Unk_SsInstSlot* sub_0767c80(SsInstance* self, StringId32 name, I32 value)
{
    for (U32 i = 0; i < self->m_numSlots; ++i) {
        Unk_SsInstSlot* s = &self->m_slots[i];
        if (s->m_kind == kSsSlotVarEquals && s->m_key == name && (I32)s->m_value == value)
            return s;
    }
    return NULL;
}

// Signal id as a single string id (the index hashed in as "%08x").  Inlined.
static inline StringId32 Unk_SsSignalKey(StringId32 sid, U32 index, bool hasIndex)
{
    if (!hasIndex)
        return sid;
    char buf[9];
    snprintf(buf, 9, "%08x", index);
    buf[8] = 0;
    return sub_0be8610(sid, buf, false);
}

static inline void Unk_SsFillSlot(Unk_SsInstSlot* d, U32 kind, StringId32 key, U64 value, const Unk_SsSignalId* pSignal)
{
    d->m_kind = kind;
    d->m_key = key;
    d->m_value = value;
    d->m_name = pSignal->m_name;
    d->m_sid = pSignal->m_sid;
    d->m_indexed = pSignal->m_hasIndex;
    d->m_index = pSignal->m_index;
}

// @func 0x00767cd0
// Add a "variable == value" watch raising `pSignal` (name from the assert function
// string [N]).  An existing identical watch must carry the same signal.  At most 8.
bool AddWatchInt(SsInstance* pInst, StringId32 name, I32 value, const Unk_SsSignalId* pSignal)
{
    U32 n = pInst->m_numSlots;
    for (U32 i = 0; i < n; ++i) {
        const Unk_SsInstSlot& s = pInst->m_slots[i];
        if (s.m_kind == kSsSlotVarEquals && s.m_key == name && (U32)s.m_value == (U32)value) {
            StringId32 a = Unk_SsSignalKey(s.m_sid, s.m_index, s.m_indexed);
            StringId32 b = Unk_SsSignalKey(pSignal->m_sid, pSignal->m_index, pSignal->m_hasIndex);
            if (a != b)
                RECON_ASSERT_FAIL("pWatch->m_signalId == signalId", s_file, "AddWatchInt", "", 0x5ba);
            return true;
        }
    }
    if (n >= 8)
        return false;
    Unk_SsFillSlot(&pInst->m_slots[n], kSsSlotVarEquals, name, (U32)value, pSignal);
    pInst->m_numSlots = n + 1;
    return true;
}

// @func 0x00767e70
// INFERRED: event watch slot for (eventId, arg).
Unk_SsInstSlot* sub_0767e70(SsInstance* self, StringId32 eventId, U64 arg)
{
    for (U32 i = 0; i < self->m_numSlots; ++i) {
        Unk_SsInstSlot* s = &self->m_slots[i];
        if (s->m_kind == kSsSlotEvent && s->m_key == eventId && s->m_value == arg)
            return s;
    }
    return NULL;
}

// @func 0x00767ec0
// Add an event watch (name from the assert function string [N]).  The 64-bit
// value is a condition lambda for 0x768160 when non-zero [I].
bool AddWatchEvent(SsInstance* pInst, StringId32 eventId, U64 arg, const Unk_SsSignalId* pSignal)
{
    U32 n = pInst->m_numSlots;
    for (U32 i = 0; i < n; ++i) {
        const Unk_SsInstSlot& s = pInst->m_slots[i];
        if (s.m_kind == kSsSlotEvent && s.m_key == eventId && s.m_value == arg) {
            StringId32 a = Unk_SsSignalKey(s.m_sid, s.m_index, s.m_indexed);
            StringId32 b = Unk_SsSignalKey(pSignal->m_sid, pSignal->m_index, pSignal->m_hasIndex);
            if (a != b)
                RECON_ASSERT_FAIL("pWatch->m_signalId == signalId", s_file, "AddWatchEvent", "", 0x5da);
            return true;
        }
    }
    if (n > 7)
        return false;
    Unk_SsFillSlot(&pInst->m_slots[n], kSsSlotEvent, eventId, arg, pSignal);
    pInst->m_numSlots = n + 1;
    return true;
}

// @func 0x00768060
// INFERRED: state definition by id in `pScript` (the instance's script when NULL).
const Unk_SsStateDef* sub_0768060(SsInstance* self, StringId32 stateId, const StateScript* pScript)
{
    if (pScript == NULL) {
        pScript = Unk_SsScript(self);
        if (pScript == NULL)
            return NULL;
    }
    return sub_076f650((StateScript*)pScript, stateId);
}

bool sub_076f750(const StateScript* s, StringId32 eventId);   // state-script.cpp: some state handles the event (kind 2) [I]
bool sub_076f7c0(const StateScript* s, StringId32 eventId);   // state-script.cpp: event in the options' immediate list [I]

// @func 0x007680c0
// INFERRED: the script has a handler for the event.
bool sub_07680c0(SsInstance* self, StringId32 eventId)
{
    StateScript* s = Unk_SsScript(self);
    return s ? sub_076f750(s, eventId) : false;
}

// @func 0x00768110
// INFERRED: the event is handled immediately (event-return natives call this).
bool sub_0768110(SsInstance* self, StringId32 eventId)
{
    StateScript* s = Unk_SsScript(self);
    return s ? sub_076f7c0(s, eventId) : false;
}

void sub_076f100(const Unk_SsStateDef* st, SsInstance* pInst, Unk_Event* pEvent);   // state-script.cpp: run event handlers

// @func 0x00768160
// INFERRED: handle an event now: clear flag 0x40 on the script's special event,
// fire the event watches (condition lambda, if any, evaluated in a script context
// with the event as argument), then run the event handlers of the current state and
// of the any-state.
void sub_0768160(SsInstance* self, Unk_Event* pEvent)
{
    if (self->m_flags & 2)
        return;
    if (StateScript* s = Unk_SsScript(self))
        if (s->field_50 != 0 && pEvent->m_message == s->field_50)
            self->m_flags &= ~0x40u;
    for (I32 i = (I32)self->m_numSlots - 1; i >= 0; --i) {
        const Unk_SsInstSlot& slot = self->m_slots[i];
        if (slot.m_kind != kSsSlotEvent || slot.m_key != pEvent->m_message)
            continue;
        const Unk_ScriptLambda* cond = (const Unk_ScriptLambda*)slot.m_value;
        if (cond) {
            sub_07618f0();
            BeginExec(sub_0761d40(), self, NULL, NULL, NULL, pEvent);
            Unk_ScriptValue arg;
            arg.m_ptr = pEvent;
            Unk_ScriptValue r = EvalEx(cond, 1, &arg);
            EndExec(sub_0761d40());
            sub_0761a70();
            if (r.m_i32 == 0)
                continue;
        }
        sub_0766400(self, 1, 0.0f, Unk_SsSlotSignal(slot));
        Unk_SsEraseSlot(self, (U32)i);
    }
    if (StateScript* s = Unk_SsScript(self))
        if (const Unk_SsStateDef* st = sub_076f650(s, self->m_stateId))
            sub_076f100(st, self, pEvent);
    if (StateScript* s = Unk_SsScript(self))
        if (const Unk_SsStateDef* st = sub_076f650(s, 0x29ba234b))
            sub_076f100(st, self, pEvent);
}

// @func 0x00768400
// INFERRED: queue a copy of the event for the owner process (sub_0a72240 on the
// global event queue g_176fdb0, inlined).
void sub_0768400(SsInstance* self, const Unk_Event* pEvent)
{
    Process* owner = Unk_SsOwner(self);
    if (owner == NULL)
        return;
    sub_0a72240(&g_176fdb0, pEvent, owner->m_pHandle, owner->field_8c);
}

// @func 0x007684a0
// INFERRED: event delivered to the instance.  Unless `immediate`, and while events
// may be queued (sub_0a78070), only "immediate" events (0x768110) are handled now;
// others that some handler wants are re-queued to the owner, the rest dropped.
void sub_07684a0(SsInstance* self, Unk_Event* pEvent, bool immediate)
{
    if (!immediate) {
        StringId32 msg = pEvent->m_message;
        if (sub_0a78070(&g_1769bb0)) {
            StateScript* s = Unk_SsScript(self);
            if (s == NULL || !sub_076f7c0(s, msg)) {
                s = Unk_SsScript(self);
                if (s && sub_076f750(s, msg)) {
                    // Q14: The deferred path inlines the owner check and queue submission.
                    Process* owner = Unk_SsOwner(self);
                    if (owner)
                        sub_0a72240(&g_176fdb0, pEvent, owner->m_pHandle, owner->field_8c);
                }
                return;
            }
        }
    }
    sub_0768160(self, pEvent);
}

void sub_0777220(Unk_SsManager* pMgr, I32 index);   // ss-manager.cpp: ++field_4c[index] [V]

// @func 0x00768600
// INFERRED: set flag 0x4 and count it in the manager ('$script::joypad-command-active?').
void sub_0768600(SsInstance* self, bool value, I32 index)
{
    *(U8*)&self->m_flags = (U8)((value << 2) | (*(U8*)&self->m_flags & 0xfb));
    sub_0777220(&g_1642b90, index);
}

void sub_0768820(SsInstance* self);
void sub_0768760(SsInstance* self);
void sub_07692f0(SsInstance* self, const Unk_SsTrackGroupDef* pDef, bool spawnProcess, Unk_Event* pEvent);
void sub_076f270(const Unk_SsStateDef* st, SsInstance* pInst);   // state-script.cpp: per-frame handlers [I]
void sub_0777130(Unk_SsManager* pMgr);                           // ss-manager.cpp: ++field_48 [I]

// @func 0x00768630
// INFERRED: per-frame update: flag 2 when the script is missing or has an error;
// otherwise enter the initial state if none, run the timers, the current state's
// per-frame handlers, then the any-state's.  The original inlines the any-state part
// for SsProcess (0x769f40 is a tail call here).
void sub_0768630(SsInstance* self)
{
    StateScript* s = Unk_SsScript(self);
    bool bad = s ? !sub_076f580(s) : true;
    Unk_SsFlagBits& flags = Unk_SsFlags(self);
    flags.m_stopped = bad;
    flags.m_bit2 = false;
    if (bad)
        return;
    if (self->m_stateId == 0) {
        sub_0768760(self);
        if (self->m_stateId == 0)
            return;
    }
    sub_0768820(self);
    if (const Unk_SsStateDef* st = sub_0768060(self, self->m_stateId, NULL))
        sub_076f270(st, self);
    if (StateScript* s3 = Unk_SsScript(self))
        if (const Unk_SsStateDef* any = sub_076f650(s3, 0x29ba234b))
            sub_076f270(any, self);
}

bool sub_0768ef0(SsInstance* self);
StringId32 sub_0768e60(SsInstance* self);

// @func 0x00768760
// INFERRED: go to the initial state once the required objects exist (0x768ef0) and
// flag 0x40 is clear.  'GoToInitialScriptState' calls it.
void sub_0768760(SsInstance* self)
{
    StateScript* s = Unk_SsScript(self);
    if (s == NULL)
        return;
    StringId32 initial = s->m_initialStateId;
    if (initial == 0) {
        U32 n = (U32)(I32)s->m_stateCount;
        if (n == 0)
            return;
        U32 i = 0;
        while (s->m_states[i].m_stateId == 0x29ba234b)
            if (++i >= n)
                break;
        if (i == n)
            return;
        initial = s->m_states[i].m_stateId;
        if (initial == 0)
            return;
    }
    if (sub_0768ef0(self) && !Unk_SsFlags(self).m_bit6)
        sub_0764980(self, initial, false);
}

// @func 0x00768820
// INFERRED: count the timer variables (kSsTypeFloat2) down by the frame time; when
// one reaches 0 the owner is sent the event named like the variable, and the
// variable is clamped to 0 unless the handler set it again.
void sub_0768820(SsInstance* self)
{
    Process* owner = Unk_SsOwner(self);
    StateScript* s = Unk_SsScript(self);
    if (owner == NULL || s == NULL || s->m_pVars == NULL || s->m_pVars->m_count == 0)
        return;
    for (U32 i = 0; i < s->m_pVars->m_count; ++i) {
        const Unk_SsVarDecl* e = &s->m_pVars->m_entries[i];
        if (e->m_type != kSsTypeFloat2 || !(e->m_flags & 1))
            continue;
        float t = 0.0f;
        if (!sub_0765f50(self, e->m_name, &t) || !(0.0f < t))
            continue;
        t -= GetProcessDeltaTime();
        sub_0766040(t, self, e->m_name);
        if (t <= 0.0f) {
            Unk_BoxedValue e0 = {0, 0, 0}, e1 = {0, 0, 0}, e2 = {0, 0, 0}, e3 = {0, 0, 0};
            Unk_BoxedValue r;
            sub_0a71ca0(&r, NULL, 0, e->m_name, owner->m_pHandle, owner->field_8c, &e0, &e1, &e2, &e3);
            sub_0765f50(self, e->m_name, &t);
            if (t <= 0.0f)
                sub_0766040(0.0f, self, e->m_name);
        }
    }
}

// @func 0x00768e60
// INFERRED: initial state id (m_initialStateId, else the first state that is not the
// any-state), 0 without a script.
StringId32 sub_0768e60(SsInstance* self)
{
    StateScript* s = Unk_SsScript(self);
    if (s == NULL)
        return 0;
    if (s->m_initialStateId != 0)
        return s->m_initialStateId;
    U32 n = (U32)(I32)s->m_stateCount;
    if (n == 0)
        return 0;
    U32 i = 0;
    while (s->m_states[i].m_stateId == 0x29ba234b)
        if (++i >= n)
            break;
    return i == n ? 0 : s->m_states[i].m_stateId;
}

const U8* sub_079f760(const Unk_LevelMgr* pMgr, StringId32 id);   // level object by id (I16 type at +0) [I]
bool sub_079a090(const U8* pObj);                                  // level object spawned/ready [I]

// @func 0x00768ef0
// INFERRED: every object listed in the options' m_pRequired exists: a process with a
// state (id 0xcde4b742: the game interface's slot +0x60 process), or a level object
// that is ready or of type 2.
bool sub_0768ef0(SsInstance* self)
{
    StateScript* s = Unk_SsScript(self);
    const Unk_SsOptions* opts = s->m_pOptions;
    if (opts == NULL || opts->m_pRequired == NULL)
        return true;
    const Unk_SsIdList* list = opts->m_pRequired;
    U32 n = list->m_count;
    for (U32 i = 0; i < n; ++i) {
        StringId32 id = list->m_ids[i];
        if (id == 0xcde4b742) {
            typedef Process* (*Fn)(Unk_GameIface*, I32);
            Unk_GameIface* gi = g_1524a70.field_00;
            Process* p = (*(Fn*)(*(U8**)gi + 0x60))(gi, 0);
            if (p == NULL || sub_0a7dd80(p) == NULL)
                return false;
        } else if (Process* p = sub_0a7a3d0(&g_1769bb0, id)) {
            if (sub_0a7dd80(p) == NULL)
                return false;
        } else {
            const U8* obj = sub_079f760(g_1524a70.field_48, id);
            if (obj == NULL)
                return false;
            if (!sub_079a090(obj) && *(const I16*)obj != 2)
                return false;
        }
    }
    return true;
}

// @func 0x00769030
// Kill every SsTrackGroupProcess child of the owner, then shut down the immediate
// group running in the current script context if it belongs to this instance.
// Name from the assert function string [N].
void KillAllTrackGroups(SsInstance* self)
{
    Unk_SsGroupInstance* cur = NULL;
    if (sub_0761d60())
        cur = sub_0762560(sub_0761c10(), -1);
    {
        Unk_ScopedProcessWriteLock lock("", 0, "");
        if (Process* owner = Unk_SsOwner(self)) {
            Process* c = sub_0a7dd00(owner);
            while (c) {
                Process* next = sub_0a7dd20(c);
                if (!(c->m_flags & 4) && c->field_30 == 0xb80f53f8) {
                    SsTrackGroupProcess* g = (SsTrackGroupProcess*)c;
                    SsInstance* inst = sub_0774510(&g->m_group);
                    if (inst != self && inst != NULL)
                        RECON_ASSERT_FAIL("pScriptInst == this || pScriptInst == NULL", s_file,
                                          "KillAllTrackGroups", "", 0x81e);
                    if (cur == &g->m_group)
                        cur = NULL;
                    sub_0a7f5b0(c);
                }
                c = next;
            }
        }
    }
    if (cur && sub_0774510(cur) == self)
        sub_07739e0(cur);
}

// @func 0x007691d0
// INFERRED: the script was reloaded: refresh the script pointer, then re-enter the
// current state when the new script still has it, else the initial state (forced go).
void sub_07691d0(SsInstance* self, const StateScript* pNewScript)
{
    Unk_ScriptPointer p;
    p.m_ptr = NULL;
    p.m_loadCount = -1;
    p.m_id = self->field_20;
    p.m_pInfo = NULL;
    sub_002e8f0(&p);
    self->m_script.m_ptr = p.m_ptr;
    self->m_script.m_id = p.m_id;
    self->m_script.m_pInfo = p.m_pInfo;
    self->m_script.m_loadCount = p.m_loadCount;
    StringId32 cur = self->m_stateId;
    StringId32 st = sub_0768e60(self);
    for (U32 i = 0; i < (U32)(I32)pNewScript->m_stateCount; ++i) {
        if (pNewScript->m_states[i].m_stateId == cur) {
            st = cur;
            break;
        }
    }
    sub_0764980(self, st, true);
}

// sub_0774e30 returns the spawned process in rax in the original (ss-track-group.cpp
// declares it void); the result is read here.  UNRESOLVED return type.
typedef SsTrackGroupProcess* (*Unk_SsSpawnGroupFn)(const Unk_SsTrackGroupDef*, const Unk_Event*, Process*,
                                                   Unk_ScriptPointer);
bool sub_0774b80(const Unk_SsGroupInstance* p, Unk_BoxedValue* pOut);

// @func 0x007692f0
// INFERRED: run a handler's track group: in place (a temporary Unk_SsGroupInstance,
// error "Invalid waits" when it would wait) or as an SsTrackGroupProcess child of the
// owner.  A return value set by the group becomes the event's response.
void sub_07692f0(SsInstance* self, const Unk_SsTrackGroupDef* pDef, bool spawnProcess, Unk_Event* pEvent)
{
    if (*(const I16*)pDef == 0)
        return;
    if (!spawnProcess) {
        ScopedTempAllocator alloc("", 0, "");
        Unk_SsGroupInstance g;
        sub_07733c0(&g, pDef, self, pEvent, self->m_script);
        if (!sub_07746e0(&g)) {
            sub_0bedd70("Invalid waits in \"%s\" (on (%s))\n", sub_0772de0(pDef), sub_0772df0(pDef));
            if (StateScript* s = Unk_SsScript(self))
                sub_076f550(s, "Invalid waits in \"%s\" (on (%s))", sub_0772de0(pDef), sub_0772df0(pDef));
        } else {
            Unk_BoxedValue r = {0, 0, 0};
            if (pEvent && sub_0774b80(&g, &r))
                pEvent->m_response = r;
        }
        sub_07739e0(&g);
    } else {
        Process* owner = Unk_SsOwner(self);
        SsTrackGroupProcess* gp = ((Unk_SsSpawnGroupFn)&sub_0774e30)(pDef, pEvent, owner, self->m_script);
        if (gp && gp->m_bDone) {
            Unk_BoxedValue r = {0, 0, 0};
            if (pEvent && sub_0774b80(&gp->m_group, &r))
                pEvent->m_response = r;
        }
    }
}

// @func 0x00769570
// INFERRED: running track group (child SsTrackGroupProcess) for the handler kind
// (kind < 0: a group without handler; kind 2 also matches the event id), when the
// instance is in `stateId` (0 = any).
Unk_SsGroupInstance* sub_0769570(SsInstance* self, StringId32 stateId, I32 kind, StringId32 eventId)
{
    if (stateId != 0 && self->m_stateId != stateId)
        return NULL;
    Process* owner = Unk_SsOwner(self);
    if (owner == NULL)
        return NULL;
    for (Process* c = sub_0a7dd00(owner); c; ) {
        StringId32 type = c->field_30;
        Process* next = sub_0a7dd20(c);
        if (type == 0xb80f53f8) {
            Unk_SsGroupInstance* g = &((SsTrackGroupProcess*)c)->m_group;
            const Unk_SsHandlerDef* h = sub_07749a0(g);
            if (kind < 0) {
                if (h == NULL)
                    return g;
            } else if (h && h->m_kind == kind && (kind != 2 || h->m_eventId == eventId)) {
                return g;
            }
        }
        c = next;
    }
    return NULL;
}

void sub_0777230(Unk_SsManager* pMgr, SsInstance* pInst);   // ss-manager.cpp: contextual instance [I]
void sub_08445a0(void* pTable, StringId32 key, U32 bits);   // clear `bits` in the entry's +0x20 flags [V]

// Object at g_1524a70+0x78 (in the struct's padding; the hash table g_1677038 code
// is keyed by 0x3441f739 there).  UNRESOLVED.
static inline void* Unk_SsContextTable()
{
    return *(void**)((U8*)&g_1524a70 + 0x78);
}

// @func 0x00769700
// INFERRED: '$script::offer-contextual-entity': context kind 1 with the entity id.
void sub_0769700(SsInstance* self, StringId32 id)
{
    if (*(U8*)&self->m_flags & 2)
        return;
    self->m_contextKind = 1;
    self->m_contextId = id;
    *(U8*)&self->m_flags &= 0xd7;
    sub_0777230(&g_1642b90, self);
    sub_08445a0(Unk_SsContextTable(), 0x3441f739, 4);
}

// @func 0x00769750
// INFERRED: '$script::offer-contextual-process' / 'force-contextual-entity': kind 2.
void sub_0769750(SsInstance* self, StringId32 id, bool flag8, bool flag20)
{
    Unk_SsFlagBits& flags = Unk_SsFlags(self);
    if (flags.m_stopped)
        return;
    self->m_contextKind = 2;
    self->m_contextId = id;
    flags.m_bit5 = flag20;
    flags.m_bit3 = flag8;
    sub_0777230(&g_1642b90, self);
    sub_08445a0(Unk_SsContextTable(), 0x3441f739, 4);
}

// @func 0x007697b0
// INFERRED: '$script::remove-contextual-entity'.
void sub_07697b0(SsInstance* self)
{
    if (self->m_flags & 2)
        return;
    sub_0777230(&g_1642b90, NULL);
    self->m_contextKind = 0;
    *(U8*)&self->m_flags &= 0xf7;
}

// @func 0x007697f0
StringId32 sub_07697f0(const SsInstance* self)
{
    return self->m_contextKind == 1 ? self->m_contextId : 0;
}

// @func 0x00769800
StringId32 sub_0769800(const SsInstance* self)
{
    return self->m_contextKind == 2 ? self->m_contextId : 0;
}

// @func 0x00769810
bool sub_0769810(const SsInstance* self)
{
    return (self->m_flags & 8) != 0;
}

bool sub_076f5e0(const StateScript* s);   // state-script.cpp: field_50 getter as bool [I]

// @func 0x00769820
// A track group ran to completion: when it was an enter handler (kind 0) and the
// script asks for it (sub_076f5e0, or options flag 0x40), the script ends
// (0x764670, inlined in the original with KillTree).
void sub_0769820(SsInstance* pInst, Unk_SsGroupInstance* pGroup)
{
    StateScript* s = Unk_SsScript(pInst);
    const Unk_SsHandlerDef* h = sub_07749a0(pGroup);
    if (h == NULL || s == NULL)
        return;
    switch (h->m_kind) {
    case 0:
        if (sub_076f5e0(s) || (s->m_pOptions && (s->m_pOptions->m_flags & 0x40)))
            sub_0764670(pInst);
        break;
    }
}

// ---------------------------------------------------------------------------
// SsProcess
// ---------------------------------------------------------------------------
uint32_t sub_0be8750(uint32_t seed, int value, bool flag);   // tu_1381.cpp
I32  sub_0a77d10(Unk_ProcessSpawnInfo* pInfo, I32 a);         // UNRESOLVED (0 = no explicit name)
void sub_0a6ef30(Process* p, const char* name);               // copy the debug name
extern U32 g_163b190;                                         // instance counter for generated ids

// @func 0x007698c0
// Base init, then the user id: spawn info +0x78 record's id, else the script-id
// key (vf_20(0x45c51f9f)), optionally made unique with a running counter; then
// the debug name from the spawn info's slot +0 and two process flags cleared.
I32 SsProcess::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    I32 rc = Process::vf_60(pInfo);
    if (rc >= 1)
        return rc;
    U8* info = (U8*)pInfo;
    StringId32 id;
    if (*(void**)(info + 0x78) == NULL) {
        const U8* opts = *(const U8**)(info + 0x28);
        bool unique = false;
        id = (StringId32)sub_0a77d10(pInfo, 0);
        if (opts)
            unique = opts[8] != 0;
        if (id == 0) {
            StringId32 def = *(const StringId32*)(info + 0x3c);
            typedef StringId32 (*Fn)(Unk_ProcessSpawnInfo*, StringId32, const StringId32*);
            id = (*(Fn*)(*(U8**)pInfo + 0x20))(pInfo, 0x45c51f9f, &def);
            if (unique) {
                StringId32 base = sub_0be8610(id, "-", true);   // "<id>-<n>"
                id = sub_0be8750(base, (int)++g_163b190, true);
            }
        }
    } else {
        id = *(const StringId32*)(*(U8**)(info + 0x78) + 8);
    }
    sub_0a802f0(this, id);
    typedef const char* (*NameFn)(Unk_ProcessSpawnInfo*, const char*);
    const char* name = (*(NameFn*)*(U8**)pInfo)(pInfo, "");
    sub_0a6ef30(this, *name ? name : "");
    *((U8*)this + 0x42) &= 0x4f;
    return rc;
}

// File-local: the default name that vf_68 passes by address sits in an 8-byte stack slot
// (rbp-0x30, with rbp-0x2c unused), so it is an 8-byte object; only its first dword is set.
// UNRESOLVED: the type of that object and its second dword (never touched here).
struct SsProcess_NameArg
{
    StringId32 m_default;
    U32        m_unk04;
};

// @func 0x007699b0
// Init: SsInstance Init (0x763720) with the watch array from spawn info +0x28; on
// success the process update kind (0x200000) and options bit 7 -> 0x800000, then
// the initial 'go'.  Missing script: error "state script ... missing/error".
I32 SsProcess::vf_68(Unk_ProcessSpawnInfo* pInfo)
{
    I32 rc = Process::vf_68(pInfo);
    if (rc >= 1)
        return rc;
    U8* info = (U8*)pInfo;
    const Unk_SsWatchArray* watches = *(void**)(info + 0x28) ? *(const Unk_SsWatchArray**)*(void**)(info + 0x28) : NULL;
    rc = (I32)sub_0763720(&m_inst, (Unk_SpawnInfo_14ed1f0*)pInfo, this, 0, watches);
    if (rc < 1) {
        bool b = false;
        if (StateScript* s = Unk_SsScript(&m_inst)) {
            s = Unk_SsScript(&m_inst);
            if (s->m_pOptions)
                b = (Unk_SsScript(&m_inst)->m_pOptions->m_flags >> 7) & 1;
        }
        // Q14: operand order gives the original lea [flags + bit + 0x200000].
        m_flags = ((U32)b << 23) + (m_flags & 0xff5fffff) + 0x200000;
    }
    if (rc == 0xcf60004) {
        SsProcess_NameArg def;
        def.m_default = *(const StringId32*)(info + 0x3c);
        typedef StringId32 (*Fn)(Unk_ProcessSpawnInfo*, StringId32, const StringId32*);
        (*(Fn*)(*(U8**)pInfo + 0x20))(pInfo, 0x45c51f9f, &def.m_default);   // name for the message (DevKitOnly)
        sub_0a7f2f0(this, "state script \"%s\" missing/error", "");
        return 0xcf60007;
    }
    sub_0768760(&m_inst);
    return rc;
}

// @func 0x00769b40
// Relocate the instance (0x764080, inlined), then the base relocation.
void SsProcess::vf_10(I64 delta, uintptr_t lo, uintptr_t hi)
{
    sub_0764080(&m_inst, delta, lo, hi);
    Process::vf_10(delta, lo, hi);
}

// @func 0x00769bb0
// Event dispatch: the instance first (0x7684a0), then the base dispatch.
void SsProcess::vf_c0(Unk_Event* pEvent, bool a2)
{
    if (!(m_flags & 2))
        sub_07684a0(&m_inst, pEvent, a2);
    Process::vf_c0(pEvent, a2);
}

void sub_0becb40(void** p, void* v);   // boxedvalue.cpp: store pointer

// @func 0x00769c00
// Event handler: answer 0xdbb01bf4 with the SsInstance (boxed pointer, type 9).
void SsProcess::vf_78(Unk_Event* pEvent)
{
    if (pEvent->m_message == kMsgGetSsInstance) {
        Unk_BoxedValue v;
        v.m_type = 9;
        sub_0becb40((void**)&v, &m_inst);
        pEvent->m_response = v;
        return;
    }
    Process::vf_78(pEvent);
}

// @func 0x00769c60
// INFERRED: position of the process' region, else of its spawner.
bool sub_0769c60(SsProcess* self, Unk_Vec4* pOut)
{
    if (self->m_inst.m_pRegion)
        return sub_0806870(self->m_inst.m_pRegion, pOut);
    if (self->m_inst.m_pSpawner == NULL)
        return false;
    Locator loc = sub_0795d20(self->m_inst.m_pSpawner);
    memcpy(pOut, &loc.m_pos, sizeof(*pOut));
    return true;
}

int sub_01316e0(char* buf, const char* fmt, ...);   // fixed-size (0x80) snprintf [I]
Process* sub_0a77060(Process* pOwner, const Unk_Vec4* pPos, const char* pMessage, float timeout);

// @func 0x00769cc0
// Error message: print "<field_28> <name>: <msg>", show it at the region / spawner
// position, and kill the process.
void SsProcess::vf_168(const char* pMessage)
{
    char buf[128];
    const char* kind = field_28;
    sub_01316e0(buf, "%s %s: %s\n", kind, vf_30(), pMessage);
    Unk_Vec4 pos;
    bool have = false;
    if (m_inst.m_pRegion) {
        have = sub_0806870(m_inst.m_pRegion, &pos);
    } else if (m_inst.m_pSpawner) {
        Locator loc = sub_0795d20(m_inst.m_pSpawner);
        memcpy(&pos, &loc.m_pos, sizeof(pos));
        have = true;
    }
    if (have)
        sub_0a77060(this, &pos, buf, 0.0f);   // UNRESOLVED argument order (rdi = 0 in the original)
    sub_0bedd70(buf);
    KillTree(this);
}

// @func 0x00769d80
// OnKillProcess: shut the instance down, then the base.
void SsProcess::vf_158()
{
    sub_0764790(&m_inst);
    Process::vf_158();
}

// @func 0x00769db0
U64 SsProcess::vf_138()
{
    return (U64)m_inst.m_pSpawner;
}

// @func 0x00769dc0
void SsProcess::vf_140(EntitySpawner* pSpawner)
{
    m_inst.m_pSpawner = pSpawner;
}

// @func 0x00769dd0 sym=_ZL21SsProcess_TypeFactoryPvS_
// Name: DB 'SsProcess::$TypeFactory' [string-evidence].
static void* SsProcess_TypeFactory(void* a, void* b)
{
    (void)a;
    if (b == NULL)
        b = operator new(sizeof(SsProcess));
    return new (b) SsProcess();
}

// @func 0x00769f00
// INFERRED: checked cast to SsProcess (identical to 0x764630).
Process* sub_0769f00(Process* p)
{
    Process* r = NULL;
    if (p && Unk_TypeRecordIsA(p->field_38, g_163b198))
        r = p;
    return r;
}

// @func 0x00769f40
void SsProcess::vf_98()
{
    sub_0768630(&m_inst);
}

// @func 0x00769f50
void SsProcess::vf_118(void* pStream)
{
    sub_07640e0(&m_inst, (Unk_BitStream*)pStream);
}

// @func 0x00769f60
void SsProcess::vf_120(void* pStream)
{
    Deserialize(&m_inst, (Unk_BitStream*)pStream);
}

// @func 0x00769f70
Unk_SsWatchArray* SsInstance::vf_00()
{
    return m_pWatches;
}

// SsProcess::~SsProcess: complete-object 0x769f80 (emitted as D2, D1 aliases it) and
// deleting 0x769fb0.  Empty body; the base ~Process (assert '!m_pLevel') is inlined
// in the original.  Name: DB [string-evidence] (type record 'SsProcess').
// @func 0x00769f80 sym=_ZN9SsProcessD2Ev
// (complete-object destructor; the deleting one below is emitted from the same definition)
// @func 0x00769fb0 sym=_ZN9SsProcessD0Ev
SsProcess::~SsProcess()
{
}

// @func 0x00769ff0
U32 SsProcess::vf_80()
{
    return 0;
}

// @func 0x0076a000
// Static initialiser of the TU: registers type "SsProcess" (parent "Process",
// field60 0x800) and the alias "SsProcessLarge" (-> SsProcess, 0x1000); each
// gets its destructor registered with __cxa_atexit (the second as a tail call).
void sub_076a000(void)
{
    static const char kName[] = "SsProcess";
    const StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0((Unk_TypeRecord*)g_163b198, (void*)kName, id, SsProcess_TypeFactory, 0x800,
                StringToStringId("Process", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, g_163b198, g_1520448);
    sub_0bebcd0((Unk_TypeAlias*)g_163b228, StringToStringId("SsProcessLarge", true),
                StringToStringId("SsProcess", true), 0x1000);
    __cxa_atexit((void (*)(void*))sub_0bebdf0, g_163b228, g_1520448);
}
