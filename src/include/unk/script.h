// Shared provisional declarations for the ndlib script system
// (shared/src/ndlib/script: TUs 1370-1374).  NOT an original header.
//
// Owner: recon-script.  Other agents may append in their own section; keep
// declarations identical everywhere and keep edits small.  Per-field tags:
//   [V] read/written exactly as described by the machine code (address given)
//   [I] interpretation (role/type) inferred from behaviour
//   [N] member/variable name evidenced by assert/validation text in the image
#ifndef UNK_SCRIPT_H
#define UNK_SCRIPT_H

#include <stddef.h>
#include <stdint.h>

// ---------------------------------------------------------------------------
// String ids (TU 1381, owned by recon-util; declared here only as used).
// StringToStringId: 0 for NULL/"" , otherwise CRC-32/0x04C11DB7 (type-system.md 3).
// The bool is passed as 1 by every native registration; meaning UNRESOLVED.
// ---------------------------------------------------------------------------
uint32_t StringToStringId(const char *str, bool b);   // 0x0be85e0
uint32_t sub_0be8610(uint32_t seed, const char *str, bool flag);   // 0x0be8610: id continued with str (o55-gphys-4)

// ---------------------------------------------------------------------------
// Script value: one 8-byte register / argument slot.
//  * EvalEx (0xbc3f10) keeps 40 of them in a register file and copies up to 40
//    arguments as raw qwords (memcpy n*8).                                 [V]
//  * Integer opcodes operate on the whole qword (add/sub/imul/idiv, signed
//    compares); float opcodes read/write only the low dword (vmovss), leaving
//    the upper half untouched; string ids are the low dword (ScriptArgIterator
//    NextStringId 0x811ab0 reads `mov eax, [argv + i*8]`).                [V]
//  * Natives return it in rax (`mov eax, 1` / `xor eax, eax` stubs).      [V]
// The union form is INFERRED; it reproduces the partial-width accesses.
// ---------------------------------------------------------------------------
union Unk_ScriptValue
{
    int64_t     m_i64;     // integer opcodes 1-4, 0x1d-0x21                  [V]
    uint64_t    m_u64;
    int32_t     m_i32;
    uint32_t    m_u32;     // string id / 32-bit loads (opcodes 0xa, 0xe)      [V]
    float       m_float;   // float opcodes 5-8, 0x22..                        [V]
    bool        m_bool;
    void       *m_ptr;     // pointers (opcodes 9/0xb/0xd/0xf/0x10)            [V]
    const char *m_str;
};

// Native function: (argc, argv, self).  `self` is the native's own address:
// EvalEx calls `call rdx` with rdx = the function pointer (0xbc4413), and
// ScriptArgIterator stores the 3rd argument at +0x18 and passes it to
// LookupNativeKey (fn -> string id) for its error messages.             [V]
// Declared `const void *` because a function type cannot name itself. [I]
typedef Unk_ScriptValue (*Unk_ScriptNativeFn)(int argc, Unk_ScriptValue *argv, const void *self);

// ---------------------------------------------------------------------------
// Native registration record (0x18 bytes), built by static initialisers:
//   rec = bss object; sid = StringToStringId(name, 1); fn kept in a stack slot;
//   sub_0bc3b70(&rec, &fn, sid)
// No __cxa_atexit follows: trivially destructible.  1,955 records.      [V]
// ---------------------------------------------------------------------------
struct Unk_ScriptNativeRecord
{
    Unk_ScriptNativeFn      m_fn;    // +0x00                                  [V]
    uint32_t                m_sid;   // +0x08 StringToStringId(name)           [V]
    Unk_ScriptNativeRecord *m_next;  // +0x10 previous list head (LIFO list)    [V]
};

extern Unk_ScriptNativeRecord *g_1a7f6d8;   // list head                    [V]
extern int32_t                 g_1a7f6e0;   // record count                 [V]

void sub_0bc3b50(Unk_ScriptNativeRecord *rec);                                   // link only
void sub_0bc3b70(Unk_ScriptNativeRecord *rec, const Unk_ScriptNativeFn *fn, uint32_t sid); // ctor

// Sorted native map built from the list (sub_0bc3ba0): 16-byte entries.
struct Unk_ScriptNativeMapEntry
{
    uint32_t           m_sid;   // +0x00 sort key (unsigned compare, sub_0bc3ee0) [V]
    uint32_t           pad_04;
    Unk_ScriptNativeFn m_fn;    // +0x08                                        [V]
};
struct Unk_ScriptNativeMap        // operator new(0x10)                         [V]
{
    Unk_ScriptNativeMapEntry *m_entries;  // +0x00 operator new[](count*16)      [V]
    int32_t                   m_count;    // +0x08                               [V]
};

// ---------------------------------------------------------------------------
// Compiled script lambda as read by EvalEx (0xbc3f10).  Field names from the
// assert "(pInstr - localLambda.m_code)/sizeof(pInstr) < localLambda.m_size". [N]
// Instructions are 4 bytes {op, dst, a, b} (a|b<<8 also read as a u16 immediate;
// jumps go to instruction b<<8|dst).  Original type DC::ScriptInstruction [N]
// (ExecuteScriptCode assert "m_instr * sizeof(DC::ScriptInstruction)").
// The assert's "/sizeof(pInstr)" divides the instruction index by 8 (pointer
// size): an original bug, reproduced in EvalEx.
// ---------------------------------------------------------------------------
struct Unk_ScriptInstruction
{
    uint8_t m_op;    // +0 opcode 0..0x51                                    [V]
    uint8_t m_dst;   // +1 destination register / low byte of a jump target  [V]
    uint8_t m_a;     // +2 source register / constant index                  [V]
    uint8_t m_b;     // +3 source register / immediate / argc                [V]
};
struct Unk_ScriptLambda
{
    const Unk_ScriptInstruction *m_code;  // +0x00                            [V][N]
    const uint64_t  *m_constants;  // +0x08 constant / symbol-id table          [V][I]
    uint32_t         field_10;     // +0x10 not read by EvalEx
    int32_t          m_size;       // +0x14 instruction count (assert scales by 8)  [V][N]
};

// ---------------------------------------------------------------------------
// Section: TU 1373 script-manager-eval.cpp (recon-script).
// g_scriptManagerData (0x1a7f080; name from the assert text
// "g_scriptManagerData.m_pNativeMap").  Only fields used so far are listed.
// Symbols: a value is looked up first in the sorted native map (value = the
// native's address), then in g_scriptManagerData.m_table40 (global symbol table,
// sid -> qword value, filled by sub_0bc4f00 from module entries / import-value).
// ---------------------------------------------------------------------------
struct ScriptModule;
// Interpreter for compiled lambdas (own assert name).  argc is clamped to 40
// (unsigned compare); the arguments land in registers 24.. of a 40-register file.
Unk_ScriptValue EvalEx(const Unk_ScriptLambda *lambda, uint32_t argc, const Unk_ScriptValue *argv); // 0xbc3f10 [N]
Unk_ScriptValue sub_0bbd9e0(const Unk_ScriptLambda *lambda, int argc, const Unk_ScriptValue *argv); // 0xbbd9e0
Unk_ScriptValue sub_0bc3b40(int argc, Unk_ScriptValue *argv, const void *self);  // $script::null-function
const uint64_t *sub_0bc46b0(uint32_t sid);                       // symbol -> &value or NULL (locked)
const void *LookupPointer(uint32_t sid);                         // 0xbc4c30 [N] asserts when missing
void       *LookupPointerOrDefault(uint32_t id, void *def);      // 0xbc4cb0
const uint64_t *sub_0bc4900(uint32_t sid, uint32_t moduleId);    // symbol in one module (0xaaefa679: native map)
const uint64_t *sub_0bc4a70(uint32_t sid, uint32_t collectionId);// symbol in a module collection
const void *LookupPointerInModule(uint32_t sid, uint32_t moduleId);        // 0xbc4cd0 [N]
const void *sub_0bc4d50(uint32_t sid, uint32_t moduleId, const void *def);
const void *LookupPointerInCollection(uint32_t sid, uint32_t collectionId); // 0xbc4d70 [N]
const void *sub_0bc4df0(uint32_t sid, uint32_t collectionId, const void *def);
uint32_t    LookupNativeKey(Unk_ScriptNativeFn fn);              // 0xbc4e10 [N] fn -> sid (0 if unknown)
void        sub_0bc4f00(uint32_t nameId, const uint64_t *pValue);// register a global symbol value

// Sorted DC map {count, keys[], values[]} (DC "map" data; layout from
// sub_0bc4820 / sub_0bc48a0, 185 + 11 callers in game code).               [V]
struct Unk_DcMap
{
    int32_t         m_count;    // +0x00                                     [V]
    uint32_t        pad_04;
    const uint32_t *m_keys;     // +0x08 ascending (unsigned)                 [V]
    const uint64_t *m_values;   // +0x10                                      [V]
};
uint64_t sub_0bc4820(const Unk_DcMap *map, uint32_t key);   // value or 0 (NULL map allowed)
int32_t  sub_0bc48a0(const Unk_DcMap *map, uint32_t key);   // first index of key or -1

// ---------------------------------------------------------------------------
// Section: TU 1372 script-manager.cpp
// ---------------------------------------------------------------------------
#include "unk/memory.h"      // Unk_SpinLock
#include "unk/hashtable.h"   // Unk_HashTable<Key, Value>

// Script stack frame (0x160 bytes; pool of sub_0c7d010(0x6c)/0x160 frames from
// memory-map id 0x6c, assert texts "!m_aFramePool" / "m_aFramePool" in Init).
// Register file of 40 qwords at +0x20; the call arguments are copied to register
// 24 (+0xe0), the same placement as EvalEx's local register file.          [V]
struct Unk_ScriptStackFrame
{
    union {
        Unk_ScriptStackFrame *m_pNextFree;   // +0x00 while on the free list     [V]
        struct {
            uint32_t m_pc;                   // +0x00 instruction index (Return reads code[(pc-1)*4+2]) [V][I]
                                             //       original name m_instr [N] (ExecuteScriptCode assert
                                             //       "(pCurrentStackFrame->m_instr * sizeof(DC::ScriptInstruction)) < script->m_size")
            int32_t  m_argc;                 // +0x04                              [V]
        };
    };
    const Unk_ScriptLambda *m_pLambda;       // +0x08                              [V][I]
    Unk_ScriptStackFrame   *m_pParent;       // +0x10 caller frame / chain         [V][I]
    uint32_t                m_retReg;        // +0x18 caller register receiving the result
                                             //       (0x28 = none); 0xf8eef8ee when free [V][I]
    uint32_t                pad_1c;
    Unk_ScriptValue         m_regs[40];      // +0x20                              [V]
};

// Frame pool object at 0x1a7ef00.                                          [V]
struct Unk_ScriptFramePool
{
    Unk_ScriptStackFrame *m_aFramePool;  // +0x00 [N]
    Unk_ScriptStackFrame *m_pFree;       // +0x08 free list
    uint32_t              m_count;       // +0x10 total frames
    uint32_t              m_used;        // +0x14
    uint32_t              m_peak;        // +0x18
    uint32_t              pad_1c;
    Unk_SpinLock          m_lock;        // +0x20
};

// Module request node (0x30 bytes, AddModuleRequest).                     [V]
struct Unk_ScriptModuleRequest
{
    Unk_ScriptModuleRequest *m_next;     // +0x00
    Unk_ScriptModuleRequest *m_prev;     // +0x08
    uint32_t                 m_moduleId; // +0x10
    uint32_t                 pad_14;
    uint64_t                 field_18;   // +0x18 = 0
    uint32_t                 m_allocCtx; // +0x20 allocator context (8 means "do not load") [I]
    int32_t                  m_refCount; // +0x24 incremented on repeated requests [I]
    uint32_t                 field_28;   // +0x28 = 0
    bool                     field_2c;   // +0x2c AddModuleRequest arg 3
    bool                     field_2d;   // +0x2d copied from module info +0x5d
    bool                     field_2e;   // +0x2e = 0
    uint8_t                  pad_2f;
};

// Request lists (object pointed to by g_scriptManagerData+0x28).          [V]
// Sentinel of an intrusive ring: {next, prev} only.
struct Unk_ScriptRingLink
{
    void *m_next;
    void *m_prev;
};
struct Unk_ScriptModuleRequestLists
{
    Unk_ScriptRingLink m_active;         // +0x00 requests in order
    uint8_t            pad_10[0x10];
    Unk_ScriptRingLink m_free;           // +0x20 free request nodes
};

// Module info: struct Unk_ScriptModuleInfo is defined once in the TU 1374 section
// below (fields from both TUs); value of g_scriptManagerData.m_moduleInfos and node
// of the ring at g_scriptManagerData+0x88.
struct Unk_ScriptModuleInfo;

// Module collection (value of g_scriptManagerData.m_collections, 0x10 bytes,
// assert names m_maxModules / m_numModules).                               [V][N]
struct Unk_ScriptModuleCollection
{
    uint32_t  m_maxModules;  // +0x00 [N]
    uint32_t  m_numModules;  // +0x04 [N]
    uint32_t *m_pModules;    // +0x08 module ids
};

typedef Unk_HashTable<uint32_t, void *> Unk_ScriptIdTable;
// Distinct instantiations: the image has separate out-of-line Init/Insert copies
// per value type (Init 0xbc0710 / 0xbc13c0, Insert 0xbc3130 / 0xbc32b0 / 0xbc3430 /
// 0xbc35b0), so the tables cannot all share Unk_ScriptIdTable.           [V][I]
struct ScriptModule;
typedef Unk_HashTable<uint32_t, Unk_ScriptModuleInfo *>       Unk_ScriptInfoTable;
typedef Unk_HashTable<uint32_t, ScriptModule *>               Unk_ScriptModuleTable;
typedef Unk_HashTable<uint32_t, Unk_ScriptModuleCollection *> Unk_ScriptCollectionTable;

// Module array (DC value of "*module-array*" in the "startup" module, and nested
// arrays): ProcessModuleArray 0xbc2350.                                    [V]
struct Unk_ScriptModuleArrayEntry      // 0x20 bytes
{
    uint32_t                       m_moduleId;  // +0x00 SID("none") = nested array    [V]
    uint32_t                       pad_04;
    struct Unk_ScriptModuleArray  *m_pNested;   // +0x08 for "none"                     [V]
    uint32_t                       m_heapId;    // +0x10 SID: "debug" -> ctx 8, 0x1aa8a79b -> 0xb, else 0x12 [V]
    bool                           m_flag;      // +0x14 AddModuleRequest arg 3         [V]
    uint8_t                        pad_15[3];
    const Unk_ScriptLambda        *m_pCondition;// +0x18 EvalEx(l,0,0)==0 skips          [V]
};
struct Unk_ScriptModuleArray
{
    int32_t                     m_count;    // +0x00 [V]
    uint32_t                    pad_04;
    Unk_ScriptModuleArrayEntry *m_entries;  // +0x08 [V]
};

// g_scriptManagerData (0x1a7f080).  Fields used by TUs 1372/1373.          [V]
// The loader at +0x190 is m_moduleLoader [N] ("g_scriptManagerData.m_moduleLoader.
// NewModuleReady()" in UpdateJob); its +0x48b..+0x48d are field_61b/m_loading/+0x61d.
struct Unk_ScriptManagerData
{
    Unk_SpinLock                     m_lock;        // +0x000
    bool                             m_echoToChannel16; // +0x020 extra output on msg channel 0x16 [I]
    uint8_t                          pad_21[2];
    bool                             m_printRequests;   // +0x023 UpdateJob lists requested modules [V][I]
    bool                             field_24;      // +0x024 cleared by UpdateJob (then a dead walk) [V]
    bool                             field_25;      // +0x025 with g_1a7efa0: list modules with flag bit 2 [V]
    bool                             m_heapOverflow;    // +0x026 "modules overflowed script heap" [V][I]
    bool                             field_27;      // +0x027 suppresses the field_25 listing [V]
    Unk_ScriptModuleRequestLists    *m_pRequests;   // +0x028
    uint8_t                         *m_pConfig;     // +0x030 Initialize arg 1: +0x1dd8 data root path, +0x2e3d bool [I]
    void                            *m_pFileSystem; // +0x038 Initialize arg 2 (passed to the file functions) [I]
    Unk_ScriptIdTable                m_table40;     // +0x040 10 nodes (TU 1373 sub_0bc3ba0)
    Unk_ScriptRingLink               m_infoRing;    // +0x088 ring of Unk_ScriptModuleInfo [V]
    Unk_ScriptInfoTable              m_moduleInfos; // +0x098 module id -> Unk_ScriptModuleInfo* [V]
    void                            *m_moduleRing[3]; // +0x0e0 sentinel of the ScriptModule ring
                                                    //        (fake object: links at +0x08/+0x10) [V]
    Unk_ScriptModuleTable            m_modules;     // +0x0f8 module id -> loaded module (TU 1374) [V][I]
    Unk_ScriptCollectionTable        m_collections; // +0x140 collection id -> Unk_ScriptModuleCollection* [V]
    Unk_ScriptNativeMap             *m_pNativeMap;  // +0x188 [N]
    uint8_t                          m_loader[0x48b]; // +0x190 TU 1374 loader object (sub_0bc57d0 init)
    bool                             field_61b;     // +0x61b
    bool                             m_loading;     // +0x61c polled (sleep 1 ms) while a load runs [I]
    uint8_t                          pad_61d[3];
    int32_t                          m_fileOp;      // +0x620 file op released by Shutdown (ReleaseOp)
    uint32_t                         pad_624;
    void                            *m_pHeapMem;    // +0x628 sub_0c812c0(mem map 0x6b size, ctx 5, 0x80)
    void                            *m_pMem630;     // +0x630 deleted by Shutdown
};
extern Unk_ScriptManagerData g_scriptManagerData;  // 0x1a7f080 [N]

// ---------------------------------------------------------------------------
// Section: TU 1374 script-module.cpp and TU 1371 script-material-param.cpp
// ---------------------------------------------------------------------------

// --- TU 1374: script modules (DC files) ---
// Compiled DC file: header, then data; pointer fixups from a bit table.     [V]
struct Unk_DcModuleEntry          // 16 bytes, sorted by m_nameId (unsigned binary search)
{
    uint32_t m_nameId;            // +0x00 symbol name id                       [V]
    uint32_t m_typeId;            // +0x04 type name id (relocation whitelist)  [V][I]
    uint64_t m_value;             // +0x08 value / pointer (lambda for 0x87b03989) [V]
};
struct Unk_DcHeader
{
    uint32_t           m_magic;       // +0x00 0x44433030                         [V]
    uint32_t           field_04;
    int32_t            m_fixupOffset; // +0x08 -> {u32 numQwords; u8 bits[]}      [V]
    uint32_t           field_0c;
    uint32_t           field_10;      // +0x10 start of the data returned by sub_0bc69f0
    int32_t            m_numEntries;  // +0x14                                   [V]
    Unk_DcModuleEntry *m_entries;     // +0x18 (fixed up)                        [V]
};

// Module information record (the module-id table entry of the manager). Only
// the fields TU 1374 touches.                                               [V]
struct ScriptModule;
struct Unk_ScriptModuleInfo
{
    Unk_ScriptModuleInfo *m_next;  // +0x00 ring at g_scriptManagerData+0x88 (TU 1372) [V]
    Unk_ScriptModuleInfo *m_prev;  // +0x08                                      [V]
    const char   *m_name;          // +0x10 file base name                      [V]
    uint32_t      m_id;            // +0x18 module id (TU 1372)                  [V]
    uint32_t      pad_1c;
    uint64_t      m_fileSize;      // +0x20 filled by Start's stat               [V]
    uint32_t     *m_pDeps;         // +0x28 module ids released with this one (TU 1372 RemoveModule) [V]
    int32_t       m_numDeps;       // +0x30                                      [V]
    uint32_t      pad_34;
    uint32_t     *m_symbolIds;     // +0x38 copy of the entry name ids (sub_0bc5f90) [V]
    int32_t       m_numSymbols;    // +0x40                                      [V]
    uint32_t      pad_44;
    ScriptModule *m_pModule;       // +0x48 current module                       [V]
    void         *m_pCondition;    // +0x50 (TU 1372) its +0x18 is a lambda evaluated before
                                   //       loading; EvalEx(l, 0, 0) == 0 skips the request [V]
    int32_t       m_loadCount;     // +0x58 incremented per load / relocation    [V][I]
    bool          field_5c;        // +0x5c (TU 1372 sub_0bbed90)                [V]
    bool          field_5d;        // +0x5d cleared when the stat fails          [V]
    bool          m_statOnLoad;    // +0x5e Start stats the file first           [V][I]
    uint8_t       pad_5f;
};

// ScriptModule: class name from "ScriptModule::Loader::Start" and the
// constructor's assert function string.  vtable 0x14f2480 (10 slots).     [N]
// 0x68 bytes; placed at Loader::m_memory, the file buffer follows at +0x80.
struct ScriptModule
{
    // Loader (0x490 bytes).  Name from the message "ScriptModule::Loader::Start". [N]
    // Method names other than Start / ThreadRun / ShowError are placeholders.
    struct Loader;

    ScriptModule(Loader *pLoader);                                    // 0xbc6550
    virtual ~ScriptModule();                                          // slot 0 0xbc7340, slot 1 0xbc7350
    virtual void Relocate(intptr_t delta, uintptr_t lowerBound, uintptr_t upperBound); // slot 2 0xbc6cc0 [N]
    virtual void vf_18();                                             // slot 3 0x017fb0 (empty, TU 10)
    virtual bool vf_20() const;                                       // slot 4 0xbc6c90 relocatable and unlocked
    virtual bool vf_28() const;                                       // slot 5 0xbc6cb0 flag bit 3
    virtual const char *vf_30() const;                                // slot 6 0xbc7360 name
    virtual void *vf_38() const;                                      // slot 7 0xbc7370 DC heap record
    virtual void vf_40();                                             // slot 8 0x9c5800 (empty, TU 1076)
    virtual void vf_48();                                             // slot 9 0x9c5810 (empty, TU 1076)

    ScriptModule          *m_prev;        // +0x08 list links (prev->m_next == this)  [V][I]
    ScriptModule          *m_next;        // +0x10                                  [V][I]
    void                  *m_pDcRecord;   // +0x18 DC heap record; its +8 = this      [V]
    const char            *m_name;        // +0x20                                  [V]
    uint32_t               m_nameId;      // +0x28 StringToStringId(m_name, true)    [V]
    uint32_t               pad_2c;
    int32_t                m_numEntries;  // +0x30                                  [V]
    Unk_DcModuleEntry     *m_entries;     // +0x38                                  [V]
    Unk_ScriptModuleInfo  *m_pInfo;       // +0x40                                  [V]
    uint32_t               m_allocCtx;    // +0x48 allocator context id              [V]
    uint32_t               m_loadFrame;   // +0x4c g_1524a70.field_18 +0xa0 at load   [V][I]
    struct {
        uint32_t m_registerSymbols   : 1; // bit 0 entries registered via sub_0bc4f00  [V][I]
        uint32_t m_allowRelocation   : 1; // bit 1                                     [V][N]
        uint32_t m_bit2              : 1; // bit 2 Loader +0x48e                       [V]
        uint32_t m_bit3              : 1; // bit 3 g_1a7f6e6 at load                   [V]
    } m_flags;                            // +0x50
    uint32_t               pad_54;
    Unk_DcHeader          *m_pHeader;     // +0x58                                  [V]
    int32_t                m_allocSize;   // +0x60 Loader m_allocSize                 [V]
    int32_t                m_relocLock;   // +0x64 count, only with m_allowRelocation  [V][I]
};

ScriptModule *sub_0bbb8e0(uint32_t moduleId); // [V 0xbbb8e0] locked lookup in the loaded-module table.

// Thread and mutex are kept opaque here (Unk_Thread / Unk_Mutex of
// corelib/system/platform/{thread,mutex}-ps4.h) to keep this header light.
struct Unk_ScriptModuleRequest;
struct ScriptModule::Loader
{
    void                 *m_pDcRecord;          // +0x000 DC heap record (path 0x12), else 0 [V]
    char                  m_overridePath[0x400];// +0x008 [N] ("m_overridePath.empty()")
    uint64_t              m_startTime;          // +0x408 rdtsc at Start            [V][I]
    uint64_t              pad_410;
    uint64_t              m_fileSize;           // +0x418 [V][I]
    int32_t               m_fileAllocSize;      // +0x420 [N]
    uint32_t              pad_424;
    Unk_ScriptModuleInfo *m_pInfo;              // +0x428 [V]
    const char           *m_name;               // +0x430 m_pInfo->m_name           [V]
    uint32_t              m_allocCtx;           // +0x438 request allocator context [V]
    int32_t               m_allocSize;          // +0x43c file alloc size (+0x80)   [V]
    uint8_t              *m_memory;             // +0x440 [N] module object here    [V]
    Unk_DcHeader         *m_pHeader;            // +0x448 align16(m_memory + 0x80)  [V]
    alignas(16) uint64_t  m_thread[2];          // +0x450 Unk_Thread "DCLoader"     [V]
    uint64_t              m_mutex[4];           // +0x460 Unk_Mutex "SLoadM"        [V]
    ScriptModule         *m_pModule;            // +0x480 [V]
    bool                  m_registerSymbols;    // +0x488 request +0x2c -> module flag bit 0 [V]
    bool                  m_useDir1dd8;         // +0x489 request +0x2d: path root g_1a7f6e8+0x1dd8, else +0x21d8 [V]
    bool                  m_quietError2;        // +0x48a request +0x2e: ShowError ignores code 2 [V]
    bool                  m_newModuleReady;     // +0x48b [N]
    bool                  m_busy;               // +0x48c [N]
    bool                  field_48d;            // +0x48d set by Start, cleared by sub_0bc6190 [V]
    bool                  field_48e;            // +0x48e cleared by Start -> module flag bit 2 [V]

    void sub_0bc57d0();                                                // create m_mutex
    void sub_0bc5810();                                                // destroy m_mutex if created
    void ShowError(int32_t code, const char *what);                    // 0xbc56e0 [N]
    void Start(Unk_ScriptModuleRequest *pRequest, Unk_ScriptModuleInfo *pInfo); // 0xbc5850 [N]
    static void *sub_0bc5ee0(void *arg);                               // thread entry
    bool sub_0bc5f00();                                                // Lock(m_mutex, -1)
    bool sub_0bc5f20();                                                // TryLock(m_mutex)
    void sub_0bc5f30();                                                // Unlock(m_mutex)
    void sub_0bc5f40();                                                // Join(m_thread)
    ScriptModule *sub_0bc5f50();                                       // construct the module
    void sub_0bc6190();                                                // clear +0x48b / +0x48d
    void ThreadRun();                                                  // 0xbc61a0 [N]
};

void  sub_0bc5f90(ScriptModule *m);                   // copy entry name ids into m_pInfo
void  sub_0bc6540(void *paths, void *fileSystem);     // sets g_1a7f6e8 / g_1a7f6f0
void *sub_0bc69f0(Unk_DcHeader *h);                   // relocate in place, return h + 0x10 or NULL
void  sub_0bc6af0(ScriptModule *m);                   // bind entries, run the init lambda
const uint64_t *sub_0bc6bf0(const ScriptModule *m, uint32_t nameId); // binary search -> &value
void  sub_0bc6c60(ScriptModule *m);                   // ++m_relocLock if relocatable
void  sub_0bc6c70(ScriptModule *m);                   // --m_relocLock (clamped at 0)
void *sub_0bc7030(Unk_DcHeader *h);                   // as sub_0bc69f0 plus a 16-byte alignment check
void  sub_0bc7150(const ScriptModule *m, void (*fn)(void *, uint32_t, uint32_t, uint64_t), void *ctx);
void  sub_0bc71c0(ScriptModule *m);                   // unbind entries
void  sub_0bc7270(ScriptModule *m);                   // detach and free the DC heap record
bool  sub_0bc7320(const ScriptModule *m);             // m_allocCtx is 8, 0x12 or 0x23

// --- TU 1371: shader material parameters (all type names are placeholders) ---
// Value of a parameter: 3 floats, copied as raw words into the destination. [V]
union Unk_MaterialValue
{
    float    m_f[3];
    uint32_t m_bits[3];
};

// Node of the circular list hanging off a parameter (do/while from the head).
struct Unk_MaterialParamNode
{
    Unk_MaterialParamNode *m_next;      // +0x00                                [V]
    uint8_t                pad_08[0x18];
    uint32_t               m_count;     // +0x20 destinations (unsigned loop)     [V]
    uint32_t               pad_24;
    void                  *m_object;    // +0x28 sub_0b63ae0(m_object + 0x20)     [V]
    uint32_t              *m_dest[1];   // +0x30 m_count destination pointers     [V]
};

// One parameter, 0x48 bytes (index * 0x48 in both natives).
struct Unk_MaterialParam
{
    uint8_t                pad_00[0x10];
    uint32_t               m_type;      // +0x10 1 = scalar, 3 = vector          [V]
    float                  m_from[3];   // +0x14 value at t = 0                  [V][I]
    float                  m_to[3];     // +0x20 value at t = 1                  [V][I]
    Unk_MaterialValue      m_value;     // +0x2c current value                   [V]
    Unk_MaterialParamNode *m_nodes;     // +0x38 list head or NULL               [V]
    bool                   m_interpolate; // +0x40 lerp(from,to,t) vs t          [V][I]
    uint8_t                pad_41[7];
};

// Table found by LookupPointer(table-id).
struct Unk_MaterialParamTable
{
    uint32_t           m_count;         // +0x00                                 [V]
    uint32_t           pad_04;
    Unk_MaterialParam *m_params;        // +0x08                                 [V]
};

// Queued write, 0x28 bytes; queue g_1a7c610[kMaxMaterialPatches = 0x100].
struct Unk_MaterialPatch
{
    uint32_t          m_type;           // +0x00 param->m_type                   [V]
    uint32_t          pad_04;
    uint32_t         *m_dest;           // +0x08 node->m_dest[i]                 [V]
    void             *m_object;         // +0x10 node->m_object                  [V]
    Unk_MaterialValue m_value;          // +0x18                                 [V]
    uint32_t          pad_24;
};


// ---------------------------------------------------------------------------
// ScriptManager::Eval ('Eval' in .\ndlib/script/script-manager.h line 0x22c), inlined into
// its callers: a lambda whose script id (+0x18) is neither 0 nor the expected id asserts
// "Script ID mismatch" and yields 0; otherwise EvalEx.  [V 0x9cf56a, 0x9cf0fe] (o55-ndanim-3)
// ---------------------------------------------------------------------------
#include "unk/assert.h"
static inline Unk_ScriptValue Unk_ScriptEvalChecked(const Unk_ScriptLambda *lambda, uint32_t scriptId,
                                                    uint32_t argc, const Unk_ScriptValue *argv)
{
    if (lambda) {
        uint32_t id = ((const uint32_t *)lambda)[6];
        if (id != 0 && id != scriptId) {
            RECON_ASSERTF(false, "false", ".\\ndlib/script/script-manager.h", "Eval", 0x22c,
                          "Script ID mismatch ( desired: '%s' / actual: '%s' )", "", "");
            Unk_ScriptValue zero;
            zero.m_u64 = 0;
            return zero;
        }
    }
    return EvalEx(lambda, argc, argv);
}

// script-manager.cpp (TU 1372): DC hash table lookup (struct defined in that file).
// Declared here by o55-caudio-1 for common/audio/vox-action.cpp and vox-remap.cpp.
struct Unk_DcHashTable;
void *sub_0bbdbf0(const Unk_DcHashTable *table, uint32_t key);   // 0xbbdbf0

// script-manager.cpp (TU 1372): observer registration.  The observer class body is still
// copied into each user .cpp (script-manager.cpp, id-group.cpp, ss-manager.cpp, ...);
// declared here by o55-caudio-1 so new users need no extern line.
class Unk_ScriptObserver;
void sub_0bba720(Unk_ScriptObserver *obs);   // 0xbba720 RegisterObserver [N assert function name]
void sub_0bba850(Unk_ScriptObserver *obs);   // 0xbba850 UnregisterObserver [I]

// script-manager.cpp (TU 1372) module requests by symbol id; declared by o55-gtask-1 for
// task-subnode.cpp (same prototypes as the definitions).
struct Unk_AllocContext;   // unk/startup.h
bool sub_0bbf0b0(uint32_t nameId, const Unk_AllocContext *pCtx);   // 0xbbf0b0 request the module
void sub_0bbf160(uint32_t nameId);                                  // 0xbbf160 release it [I]
bool sub_0bbf1b0(uint32_t nameId);                                  // 0xbbf1b0 module loaded [I]

// script-manager.cpp (TU 1372): walk the symbols of a module (same prototype as the definition
// and as the private copies in demeanor-helper.cpp and gesture-menu.cpp).  Appended by
// o55-gaip-1 for ai/ai-process.cpp.
typedef void (*Unk_ScriptSymbolFn)(void *ctx, uint32_t nameId, uint32_t typeId, uint64_t value);
void sub_0bbf910(Unk_ScriptSymbolFn fn, uint32_t moduleId, void *ctx);   // 0xbbf910

// ---- render-29 (for render/interface/material-table.cpp, TU 1294) ----
// script-manager.cpp (TU 1372): module by id (same prototype as the local one in
// ss-track-group.cpp), and the lock taken around sub_0bc7150 by material-table.cpp
// 0xafe410 (also used by 0xbbf200, 0xbc1b60, 0xbc3730, 0xbc7270).
ScriptModule* sub_0bbb8e0(uint32_t moduleId);   // 0xbbb8e0
extern Unk_SpinLock g_1a7ee60;                  // 0x1a7ee60

// ---- render-48 (for gamelib/render/particle/module-pool.cpp, TU 913) ----
// script-manager.cpp (TU 1372): same prototypes as the definitions (script-module.cpp keeps a
// private copy of the first).
Unk_ScriptModuleInfo* sub_0bbb760(uint32_t moduleId);                          // 0xbbb760 module info, NULL when unknown
bool sub_0bbdc50(uint32_t moduleId, const Unk_AllocContext *pCtx);            // 0xbbdc50 request and wait
void sub_0bc1770(void);                                                        // 0xbc1770 unload unrequested modules
// Appended by o55-gbeh-8 (behavior-melee-approach.cpp): script-manager.cpp message channel
// g_153bad8: set to 0x11 (0xbbbb70) / to `channel` (0xbbbb80); defined there.
void sub_0bbbb70(void);                     // 0xbbbb70
void sub_0bbbb80(uint32_t channel);         // 0xbbbb80

// Appended by o55-glib-1 (gamelib/render/particle/module-pool.cpp): module info for a module id,
// NULL when unknown (same prototype as the definition in script-manager.cpp).
Unk_ScriptModuleInfo *sub_0bbb760(uint32_t moduleId);   // 0xbbb760

// script-manager.cpp (TU 1372), as defined there.  Appended by o55-gply-18 (player-ride-horse.cpp).
bool sub_0bbf120(uint32_t nameId, const Unk_AllocContext *pCtx);   // 0xbbf120 request and wait

// script-manager.cpp (TU 1372), as defined there.  Appended by o55-glib-2 (nd-actor-viewer.cpp).
bool sub_0bbdec0(uint32_t moduleId, const Unk_AllocContext *pCtx);   // 0xbbdec0 request (flag 1) and wait

#endif // UNK_SCRIPT_H
