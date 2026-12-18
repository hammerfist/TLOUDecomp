// script-manager-eval.cpp (TU 1373, 0xbc3960..0xbc54f1)
// Original path (assert strings):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/script/script-manager-eval.cpp
//
// Native registration, the native map, symbol lookup and the lambda interpreter
// EvalEx.  Shared layouts: unk/script.h.
//
// Registration: every native is a bss record {fn, sid, next} pushed on a LIFO list
// (g_1a7f6d8 / count g_1a7f6e0) by a static initialiser.  The manager later copies
// the list into a sorted array (Unk_ScriptNativeMap, g_scriptManagerData +0x188)
// that LookupPointer and EvalEx binary-search by string id.
//
// Locking: every access to g_scriptManagerData goes through its spin lock (+0x00).

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "unk/assert.h"
#include "unk/hash.h"
#include "unk/memory.h"
#include "unk/startup.h"
#include "unk/nd-tu-statics.h"
#include "unk/script.h"
#include "../../corelib/memory/allocator-heap.h"

static const char kFile[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/script/script-manager-eval.cpp";

#define SM_LOCK()   Unk_SpinLockAcquire(&g_scriptManagerData.m_lock.m_word)
#define SM_UNLOCK() Unk_SpinLockRelease(&g_scriptManagerData.m_lock.m_word)

// Other TUs.
ScriptModule *sub_0bbb8e0(uint32_t moduleId);     // TU 1372: module by id (locked)
void          sub_0bbbba0(const char *fmt, ...);  // TU 1372: script error print
void          sub_0bc2300(void);                  // TU 1372: empty (called when the table has no free node)
void          sub_0bedd70(const char *fmt, ...);  // TU 1388 (ndlib/util): second error output

// @func 0x00bc3960 sym=_ZL11sub_0bc3960PcmPKcz
// @func 0x00bc3a20 sym=_ZL11sub_0bc3a20PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0bc3960, sub_0bc3a20)

// $script::null-function (registered by the static initialiser below).  EvalEx
// compares callees against it (through a GOT slot, 0x1513060) and stores 0
// instead of calling.
// @func 0x00bc3b40
Unk_ScriptValue sub_0bc3b40(int, Unk_ScriptValue *, const void *)
{
    Unk_ScriptValue r;
    r.m_i64 = 0;
    return r;
}

// @func 0x00bc3b50
// Links an already filled record into the native list.  No callers in the
// image.  INFERRED: an out-of-line copy of the record's "register" step.
void sub_0bc3b50(Unk_ScriptNativeRecord *rec)
{
    rec->m_next = g_1a7f6d8;
    g_1a7f6d8 = rec;
    ++g_1a7f6e0;
}

// @func 0x00bc3b70
// Native record constructor (1,955 static call sites): fn by reference, sid by
// value.  m_next is written twice (0, then the old head) in the image: the member
// initialiser and the push.
void sub_0bc3b70(Unk_ScriptNativeRecord *rec, const Unk_ScriptNativeFn *fn, uint32_t sid)
{
    rec->m_fn = *fn;
    rec->m_sid = sid;
    rec->m_next = NULL;
    rec->m_next = g_1a7f6d8;
    g_1a7f6d8 = rec;
    ++g_1a7f6e0;
}

// qsort comparator on the native map (unsigned sid).
// @func 0x00bc3ee0
static int sub_0bc3ee0(const void *pa, const void *pb)
{
    const uint32_t a = ((const Unk_ScriptNativeMapEntry *)pa)->m_sid;
    const uint32_t b = ((const Unk_ScriptNativeMapEntry *)pb)->m_sid;
    if (a > b)
        return 1;
    return a == b ? 0 : -1;
}

// Native map element: new[] runs a constructor that clears m_fn only.
struct Unk_ScriptNativeMapElem : Unk_ScriptNativeMapEntry
{
    Unk_ScriptNativeMapElem() { m_fn = NULL; }
};

// @func 0x00bc3ba0
// Builds the global symbol table (10 nodes) and the sorted native map inside a
// caller-supplied memory block.  No callers in the image (ScriptManager
// Initialize, 0xbc00b0 in TU 1372, does the same with sized allocations).
// INFERRED: an older or alternative initialisation path.
void sub_0bc3ba0(void *mem, uint32_t size)
{
    AllocatorHeap heap;
    heap.sub_0c7ec20(mem, size);
    PushAllocator((Unk_Allocator *)&heap, "", 0, "");

    SM_LOCK();
    g_scriptManagerData.m_table40.Init(10, "", 0, "");
    const uint32_t count = (uint32_t)g_1a7f6e0;
    SM_UNLOCK();

    Unk_ScriptNativeMapElem *entries = new Unk_ScriptNativeMapElem[count];
    Unk_ScriptNativeMapEntry *e = entries;
    for (Unk_ScriptNativeRecord *rec = g_1a7f6d8; rec; rec = rec->m_next, ++e) {
        e->m_sid = rec->m_sid;
        e->m_fn = rec->m_fn;
    }
    qsort(entries, count, sizeof(Unk_ScriptNativeMapEntry), sub_0bc3ee0);

    SM_LOCK();
    Unk_ScriptNativeMap *map = new Unk_ScriptNativeMap;
    g_scriptManagerData.m_pNativeMap = map;
    map->m_entries = entries;
    map->m_count = (int32_t)count;
    SM_UNLOCK();

    PopAllocator();
}

// @func 0x00bc3f00
// Returns 0; no callers, no pointer.  UNRESOLVED: signature and role.
int sub_0bc3f00(void)
{
    return 0;
}

// Binary search of the native map (std::lower_bound shape); the element at the
// found position is read even when it is one past the end, as in the image.
static inline Unk_ScriptNativeMapEntry *FindNative(const Unk_ScriptNativeMap *map, uint32_t sid)
{
    Unk_ScriptNativeMapEntry *entries = map->m_entries;
    int32_t first = 0;
    int32_t len = map->m_count;
    while (len > 0) {
        const int32_t half = len / 2;
        if (entries[first + half].m_sid < sid) {
            first += half + 1;
            len -= half + 1;
        } else {
            len = half;
        }
    }
    Unk_ScriptNativeMapEntry *end = entries + map->m_count;
    return entries[first].m_sid == sid ? &entries[first] : end;
}

// EvalEx: register machine for compiled lambdas.  Name and line 0x81 from its own
// assert.  40 registers of 8 bytes, zeroed; arguments are copied to registers
// 24.. (min(argc, 40) qwords: more than 16 arguments run past the register
// file, as in the image).  Instruction {op, dst, a, b}; "imm" = a | b << 8; jump
// target = b << 8 | dst.  Boolean results are 0/-1, except opcode 0x1d (0/1) and
// 0x22 (0.0f/1.0f).  Float opcodes write only the low dword of dst.
// @func 0x00bc3f10
Unk_ScriptValue EvalEx(const Unk_ScriptLambda *lambda, uint32_t argc, const Unk_ScriptValue *argv)
{
    const Unk_ScriptLambda localLambda = *lambda;   // INFERRED: name from the assert text
    const uint64_t *constants = localLambda.m_constants;
    const uint32_t numArgs = argc > 0x28 ? 0x28 : argc;

    Unk_ScriptValue regs[40];
    memset(regs, 0, sizeof(regs));
    memcpy(&regs[24], argv, (int64_t)(int32_t)numArgs * 8);

    for (const Unk_ScriptInstruction *pInstr = localLambda.m_code;; ++pInstr) {
        const uint32_t op = pInstr->m_op;
        const uint32_t d = pInstr->m_dst;
        const uint32_t a = pInstr->m_a;
        const uint32_t b = pInstr->m_b;
        RECON_ASSERT((size_t)(pInstr - localLambda.m_code) / sizeof(pInstr) < (size_t)localLambda.m_size,
                     "(pInstr - localLambda.m_code)/sizeof(pInstr) < localLambda.m_size", kFile, "EvalEx",
                     0x81);
        Unk_ScriptValue *dst = &regs[d];
        const Unk_ScriptValue &ra = regs[a];
        const Unk_ScriptValue &rb = regs[b];
        switch (op) {
        case 0x00: return ra;
        case 0x01: dst->m_i64 = rb.m_i64 + ra.m_i64; break;
        case 0x02: dst->m_i64 = ra.m_i64 - rb.m_i64; break;
        case 0x03: dst->m_i64 = rb.m_i64 * ra.m_i64; break;
        case 0x04: dst->m_i64 = ra.m_i64 / rb.m_i64; break;
        case 0x05: dst->m_float = ra.m_float + rb.m_float; break;
        case 0x06: dst->m_float = ra.m_float - rb.m_float; break;
        case 0x07: dst->m_float = ra.m_float * rb.m_float; break;
        case 0x08: dst->m_float = ra.m_float / rb.m_float; break;
        case 0x09:
        case 0x0b: dst->m_u64 = constants[ra.m_i64]; break;
        case 0x0a: dst->m_u32 = (uint32_t)constants[ra.m_i64]; break;
        case 0x0c: dst->m_u64 = b << 8 | a; break;
        case 0x0d: dst->m_u64 = *(const uint32_t *)ra.m_ptr; break;
        case 0x0e: dst->m_u32 = *(const uint32_t *)ra.m_ptr; break;
        case 0x0f:
        case 0x50:
        case 0x51: dst->m_u64 = *(const uint64_t *)ra.m_ptr; break;
        case 0x10: {
            const uint64_t v = rb.m_u64;
            *(uint64_t *)ra.m_ptr = v;
            dst->m_u64 = v;
            break;
        }
        case 0x11: {
            const uint32_t v = rb.m_u32;
            *(uint32_t *)ra.m_ptr = v;
            dst->m_u32 = v;
            break;
        }
        case 0x12:
            *(uint64_t *)ra.m_ptr = rb.m_u64;
            dst->m_u64 = rb.m_u64;
            break;
        case 0x13:
        case 0x14:
        case 0x15: {
            const uint64_t *p = sub_0bc46b0((uint32_t)constants[a]);
            if (p) {
                dst->m_u64 = *p;
            } else {
                sub_0bbbba0("Script load symbol failed with hashid 0x%08x ('%s')!\n", (uint32_t)constants[a], "");
                sub_0bedd70("Script load symbol failed with hashid 0x%08x ('%s')!\n", (uint32_t)constants[a], "");
                dst->m_ptr = (void *)&sub_0bc3b40;
            }
            break;
        }
        case 0x16:
        case 0x18:
        case 0x43: dst->m_u64 = ra.m_u64; break;
        case 0x17: dst->m_u32 = ra.m_u32; break;
        case 0x19: dst->m_i64 = (int64_t)dst->m_float; break;    // reads dst, not a
        case 0x1a: dst->m_float = (float)dst->m_i64; break;      // reads dst, not a
        case 0x1b: {
            const Unk_ScriptLambda *callee = (const Unk_ScriptLambda *)ra.m_ptr;
            if ((const void *)callee == (const void *)&sub_0bc3b40)
                dst->m_i64 = 0;
            else
                *dst = EvalEx(callee, b, &regs[24]);
            break;
        }
        case 0x1c: {
            Unk_ScriptNativeFn fn = (Unk_ScriptNativeFn)ra.m_ptr;
            if (fn == &sub_0bc3b40)
                dst->m_i64 = 0;
            else if (fn)
                *dst = fn((int)b, &regs[24], (const void *)fn);
            break;
        }
        case 0x1d: dst->m_i64 = ra.m_i64 == rb.m_i64; break;
        case 0x1e: dst->m_i64 = ra.m_i64 > rb.m_i64 ? -1 : 0; break;
        case 0x1f: dst->m_i64 = ra.m_i64 >= rb.m_i64 ? -1 : 0; break;
        case 0x20: dst->m_i64 = ra.m_i64 < rb.m_i64 ? -1 : 0; break;
        case 0x21: dst->m_i64 = ra.m_i64 <= rb.m_i64 ? -1 : 0; break;
        case 0x22: dst->m_float = ra.m_float == rb.m_float ? 1.0f : 0.0f; break;
        case 0x23: dst->m_i64 = ra.m_float > rb.m_float ? -1 : 0; break;
        case 0x24: dst->m_i64 = ra.m_float >= rb.m_float ? -1 : 0; break;
        case 0x25: dst->m_i64 = ra.m_float < rb.m_float ? -1 : 0; break;
        case 0x26: dst->m_i64 = ra.m_float <= rb.m_float ? -1 : 0; break;
        case 0x27: dst->m_i64 = ra.m_i64 % rb.m_i64; break;
        case 0x28: dst->m_float = fmodf(ra.m_float, rb.m_float); break;
        case 0x29: dst->m_i64 = ra.m_i64 > 0 ? ra.m_i64 : -ra.m_i64; break;
        case 0x2a: dst->m_float = __builtin_fabsf(ra.m_float); break;
        case 0x2e:
            if (ra.m_i64 == 0)
                break;
            // fall through
        case 0x2d:
        jump:
            // Lands one before the target; the loop increment steps onto it.
            pInstr = localLambda.m_code + (uint32_t)((b << 8) + d - 1);
            break;
        case 0x2f:
            if (ra.m_i64 == 0)
                goto jump;
            break;
        case 0x30: dst->m_i64 = ra.m_i64 == 0 ? -1 : 0; break;
        case 0x31: dst->m_u64 = rb.m_u64 & ra.m_u64; break;
        case 0x32: dst->m_u64 = ~ra.m_u64; break;
        case 0x33: dst->m_u64 = rb.m_u64 | ra.m_u64; break;
        case 0x34: dst->m_u64 = rb.m_u64 ^ ra.m_u64; break;
        case 0x35: dst->m_u64 = ~(rb.m_u64 | ra.m_u64); break;
        case 0x36: dst->m_i64 = -(int64_t)(ra.m_i64 != 0 && rb.m_i64 != 0); break;
        case 0x37: dst->m_i64 = -(int64_t)(ra.m_i64 != 0 || rb.m_i64 != 0); break;
        case 0x38: dst->m_i64 = -ra.m_i64; break;
        case 0x39: dst->m_float = -ra.m_float; break;
        case 0x3a: dst->m_i64 = (int32_t)numArgs; break;
        case 0x3b: dst->m_i64 = ra.m_i64 + (int64_t)b; break;
        case 0x3c: dst->m_i64 = ra.m_i64 - (int64_t)b; break;
        case 0x3d: dst->m_i64 = ra.m_i64 * (int64_t)b; break;
        case 0x3e: dst->m_i64 = ra.m_i64 / (int64_t)b; break;
        case 0x3f: dst->m_i64 = *(const int32_t *)&constants[a]; break;
        case 0x40: dst->m_u32 = *(const uint32_t *)&constants[a]; break;
        case 0x41:
        case 0x49:
        case 0x4a: dst->m_u64 = constants[a]; break;
        case 0x42: {
            const int64_t shift = rb.m_i64;
            dst->m_i64 = shift >= 0 ? ra.m_i64 << (shift & 63) : ra.m_i64 >> (-shift & 63);
            break;
        }
        case 0x44: dst->m_u64 = *(const uint32_t *)&constants[a]; break;
        case 0x45: dst->m_i64 = *(const int8_t *)&constants[a]; break;
        case 0x46: dst->m_u64 = *(const uint8_t *)&constants[a]; break;
        case 0x47: dst->m_i64 = *(const int16_t *)&constants[a]; break;
        case 0x48: dst->m_u64 = *(const uint16_t *)&constants[a]; break;
        case 0x4b: dst->m_i64 = *(const int8_t *)ra.m_ptr; break;
        case 0x4c: dst->m_u64 = *(const uint8_t *)ra.m_ptr; break;
        case 0x4d: dst->m_i64 = *(const int16_t *)ra.m_ptr; break;
        case 0x4e: dst->m_u64 = *(const uint16_t *)ra.m_ptr; break;
        case 0x4f: dst->m_i64 = *(const int32_t *)ra.m_ptr; break;
        default:   // 0x2b, 0x2c and > 0x51
            sub_0bbbba0("RunScript: Unknown opcode '0x%x' encountered!\n", pInstr->m_op);
            Unk_ScriptValue zero;
            zero.m_i64 = 0;
            return zero;
        }
    }
}

// Symbol -> address of its value: the native map first (value = the native's
// address), then the global symbol table.  NULL for sid 0 or when missing.
// @func 0x00bc46b0
const uint64_t *sub_0bc46b0(uint32_t sid)
{
    if (!sid)
        return NULL;
    SM_LOCK();
    if (const Unk_ScriptNativeMap *map = g_scriptManagerData.m_pNativeMap) {
        Unk_ScriptNativeMapEntry *it = FindNative(map, sid);
        if (it != map->m_entries + map->m_count) {
            SM_UNLOCK();
            return (const uint64_t *)&it->m_fn;
        }
    }
    if (g_scriptManagerData.m_table40.m_initialized) {
        Unk_ScriptIdTable::Iter it = g_scriptManagerData.m_table40.Find(sid);
        if (it.node != g_scriptManagerData.m_table40.EndNode()) {
            SM_UNLOCK();
            return (const uint64_t *)&it.node->value;
        }
    }
    SM_UNLOCK();
    return NULL;
}

// Value of `key` in a sorted DC map, 0 when absent or for a NULL map.
// @func 0x00bc4820
uint64_t sub_0bc4820(const Unk_DcMap *map, uint32_t key)
{
    if (!map || map->m_count == 0)
        return 0;
    int32_t lo = 0;
    int32_t hi = map->m_count - 1;
    // Q14: Fetch both arrays before starting the binary search.
    const auto keys = map->m_keys;
    const auto values = map->m_values;
    while (lo <= hi) {
        const int32_t mid = (lo + hi) / 2;
        const uint32_t k = keys[mid];
        if (k < key)
            lo = mid + 1;
        else if (k > key)
            hi = mid - 1;
        else
            return values[mid];
    }
    return 0;
}

// First index of `key` in a sorted DC map (duplicates allowed), -1 when absent.
// @func 0x00bc48a0
int32_t sub_0bc48a0(const Unk_DcMap *map, uint32_t key)
{
    int32_t lo = 0;
    int32_t hi = map->m_count - 1;
    int32_t found = -1;
    while (lo <= hi) {
        const int32_t mid = (lo + hi) / 2;
        const uint32_t k = map->m_keys[mid];
        if (k < key)
            lo = mid + 1;
        else if (k > key)
            hi = mid - 1;
        else {
            found = mid;
            break;
        }
    }
    if (found >= 0)
        while (found > 0 && map->m_keys[found - 1] == key)
            --found;
    return found;
}

// Symbol in one module.  Module id 0xaaefa679 searches the native map instead
// (UNRESOLVED: the string behind that id).
// @func 0x00bc4900
const uint64_t *sub_0bc4900(uint32_t sid, uint32_t moduleId)
{
    if (!sid)
        return NULL;
    if (moduleId == 0xaaefa679u) {
        SM_LOCK();
        const Unk_ScriptNativeMap *map = g_scriptManagerData.m_pNativeMap;
        Unk_ScriptNativeMapEntry *it = FindNative(map, sid);
        const uint64_t *p = it == map->m_entries + map->m_count ? NULL : (const uint64_t *)&it->m_fn;
        SM_UNLOCK();
        return p;
    }
    ScriptModule *m = sub_0bbb8e0(moduleId);
    if (!m)
        return NULL;
    SM_LOCK();
    const uint64_t *p = sub_0bc6bf0(m, sid);
    SM_UNLOCK();
    return p;
}

// Symbol in the first module of a collection that defines it.
// @func 0x00bc4a70
const uint64_t *sub_0bc4a70(uint32_t sid, uint32_t collectionId)
{
    if (!sid)
        return NULL;
    SM_LOCK();
    Unk_ScriptCollectionTable::Iter it = g_scriptManagerData.m_collections.Find(collectionId);
    SM_UNLOCK();
    if (it.node == g_scriptManagerData.m_collections.EndNode())
        return NULL;
    const Unk_ScriptModuleCollection *coll = it.node->value;
    for (uint32_t i = 0; i < coll->m_numModules; ++i) {
        ScriptModule *m = sub_0bbb8e0(coll->m_pModules[i]);
        if (!m)
            continue;
        SM_LOCK();
        const uint64_t *p = sub_0bc6bf0(m, sid);
        SM_UNLOCK();
        if (p)
            return p;
    }
    return NULL;
}

// @func 0x00bc4c30
// Name from its own assert (line 0x2a7); the message names LookupSymbolValue.
const void *LookupPointer(uint32_t sid)
{
    const uint64_t *val = sub_0bc46b0(sid);
    RECON_ASSERTF(val, "val", kFile, "LookupPointer", 0x2a7,
                  "LookupSymbolValue: Symbol \"%s\" not found!\n (consider the alternate LookupSymbol)", "");
    return (const void *)*val;
}

// @func 0x00bc4cb0
void *LookupPointerOrDefault(uint32_t id, void *def)
{
    const uint64_t *val = sub_0bc46b0(id);
    return val ? (void *)*val : def;
}

// @func 0x00bc4cd0
// Name from its own assert (line 0x2c5).
const void *LookupPointerInModule(uint32_t sid, uint32_t moduleId)
{
    const uint64_t *val = sub_0bc4900(sid, moduleId);
    RECON_ASSERTF(val, "val", kFile, "LookupPointerInModule", 0x2c5,
                  "LookupSymbolValue: Symbol \"%s\" not found in module \"%s\"!\n", "", "");
    return (const void *)*val;
}

// @func 0x00bc4d50
const void *sub_0bc4d50(uint32_t sid, uint32_t moduleId, const void *def)
{
    const uint64_t *val = sub_0bc4900(sid, moduleId);
    return val ? (const void *)*val : def;
}

// @func 0x00bc4d70
// Name from its own assert (line 0x2e1).
const void *LookupPointerInCollection(uint32_t sid, uint32_t collectionId)
{
    const uint64_t *val = sub_0bc4a70(sid, collectionId);
    RECON_ASSERTF(val, "val", kFile, "LookupPointerInCollection", 0x2e1,
                  "LookupSymbolValue: Symbol \"%s\" not found in collection \"%s\"!\n", "", "");
    return (const void *)*val;
}

// @func 0x00bc4df0
const void *sub_0bc4df0(uint32_t sid, uint32_t collectionId, const void *def)
{
    const uint64_t *val = sub_0bc4a70(sid, collectionId);
    return val ? (const void *)*val : def;
}

// @func 0x00bc4e10
// Native address -> its string id (linear scan of the map), 0 if not found.
// Used by ScriptArgIterator for error messages.  Name from its own assert (0x2ff).
uint32_t LookupNativeKey(Unk_ScriptNativeFn fn)
{
    if (!fn)
        return 0;
    SM_LOCK();
    RECON_ASSERT(g_scriptManagerData.m_pNativeMap, "g_scriptManagerData.m_pNativeMap", kFile,
                 "LookupNativeKey", 0x2ff);
    uint32_t sid = 0;
    if (const Unk_ScriptNativeMap *map = g_scriptManagerData.m_pNativeMap) {
        for (int64_t i = 0; i < map->m_count; ++i) {
            if (map->m_entries[i].m_fn == fn) {
                sid = map->m_entries[i].m_sid;
                break;
            }
        }
    }
    SM_UNLOCK();
    return sid;
}

// Inlined into sub_0bc4f00 and sub_0bc4fa0.
static inline void RegisterSymbolLocked(uint32_t nameId, const uint64_t *pValue)
{
    if (!g_scriptManagerData.m_table40.m_pDeadList)
        sub_0bc2300();
    g_scriptManagerData.m_table40.Insert(nameId, *(void *const *)pValue, 0);
}

// @func 0x00bc4f00
// Sets a global symbol (insert or overwrite).
void sub_0bc4f00(uint32_t nameId, const uint64_t *pValue)
{
    SM_LOCK();
    RegisterSymbolLocked(nameId, pValue);
    SM_UNLOCK();
}

// @func 0x00bc4fa0
// Module relocation without the per-pointer assert and bookkeeping of
// ScriptModule::Relocate (0xbc6cc0): entries/header pointers, the file's fixup
// bits (ndlib/util/bit-reader.h ReadBit, inlined), then the module's symbols are
// registered again.  No callers.  UNRESOLVED: original name.
void sub_0bc4fa0(ScriptModule *m, intptr_t delta, uintptr_t lowerBound, uintptr_t upperBound)
{
    // Pointer compares keep the null test last [V].
    char *q = (char *)m->m_entries;
    if (q < (char *)upperBound && q >= (char *)lowerBound && q)
        m->m_entries = (Unk_DcModuleEntry *)(q + delta);
    q = (char *)m->m_pHeader;
    if (q < (char *)upperBound && q >= (char *)lowerBound && q)
        m->m_pHeader = (Unk_DcHeader *)(q + delta);

    Unk_DcHeader *h = m->m_pHeader;
    const uint8_t *table = (const uint8_t *)h + h->m_fixupOffset;
    const uint32_t size = *(const uint32_t *)table;
    const uint8_t *bits = table + 4;
    uint32_t byteIndex = 0;
    uint32_t bitIndex = 0;
    uint64_t *p = (uint64_t *)h;
    for (uint32_t i = 0; i < size * 8; ++i, ++p) {
        RECON_ASSERT(byteIndex < size, "m_byteIndex < m_size", ".\\ndlib/util/bit-reader.h", "ReadBit", 0x16);
        const bool bit = (bits[byteIndex] >> bitIndex) & 1;
        if (++bitIndex == 8) {
            bitIndex = 0;
            ++byteIndex;
        }
        if (bit)
            *p += delta;
    }

    if (m->m_flags.m_registerSymbols) {
        for (int64_t i = 0; i < m->m_numEntries; ++i) {
            if (m->m_entries[i].m_nameId != 0x87b03989u) {   // module init lambda
                uint64_t value = m->m_entries[i].m_value;
                SM_LOCK();
                RegisterSymbolLocked(m->m_entries[i].m_nameId, &value);
                SM_UNLOCK();
            }
        }
    }
}

// @func 0x00bc5180
// Constructor of g_scriptManagerData (INFERRED: the ScriptManagerData default
// constructor, with Thread / Mutex constructors inlined from
// corelib/system/platform/thread.h and mutex.h).
void sub_0bc5180(Unk_ScriptManagerData *d)
{
    __sync_lock_test_and_set(&d->m_lock.m_word, (int64_t)0);
    d->m_lock.field_10 = 0;

    d->m_table40.m_numBuckets = 0;
    d->m_table40.m_initialized = false;
    d->m_table40.m_buckets = NULL;
    d->m_table40.m_pDeadList = NULL;
    d->m_infoRing.m_next = &d->m_infoRing;
    d->m_infoRing.m_prev = &d->m_infoRing;
    d->m_moduleInfos.m_numBuckets = 0;
    d->m_moduleInfos.m_initialized = false;
    d->m_moduleInfos.m_buckets = NULL;
    d->m_moduleInfos.m_pDeadList = NULL;
    d->m_moduleRing[1] = &d->m_moduleRing[0];
    d->m_moduleRing[2] = &d->m_moduleRing[0];
    d->m_modules.m_numBuckets = 0;
    d->m_modules.m_initialized = false;
    d->m_modules.m_buckets = NULL;
    d->m_modules.m_pDeadList = NULL;
    d->m_collections.m_numBuckets = 0;
    d->m_collections.m_initialized = false;
    d->m_collections.m_buckets = NULL;
    d->m_collections.m_pDeadList = NULL;

    ScriptModule::Loader *loader = (ScriptModule::Loader *)d->m_loader;
    loader->m_overridePath[0] = 0;
    loader->m_allocCtx = 0;
    RECON_ASSERT(((uintptr_t)loader->m_thread & 15) == 0, "IsPointerAligned(this, kAlign16)",
                 ".\\corelib/system/platform/thread.h", "Thread", 0x88);
    loader->m_thread[0] = 0;
    loader->m_thread[1] = 0;
    RECON_ASSERT(((uintptr_t)loader->m_mutex & 15) == 0, "IsPointerAligned(this, kAlign16)",
                 ".\\corelib/system/platform/mutex.h", "Mutex", 0x47);
    memset(loader->m_mutex, 0, sizeof(loader->m_mutex));
    loader->m_newModuleReady = false;
    loader->m_busy = false;

    d->field_24 = false;
    *(uint32_t *)&d->m_echoToChannel16 = 0;   // +0x20..+0x23 as one dword
    d->field_25 = true;
    d->m_heapOverflow = true;
    *(uint32_t *)&d->m_moduleRing[0] = 0;
    d->m_pNativeMap = NULL;
    d->field_27 = false;
    d->m_pRequests = NULL;
    d->m_pConfig = NULL;
    d->m_pHeapMem = NULL;
    d->m_pMem630 = NULL;
}

// @func 0x00bc5320 sym=_ZN13Unk_HashTableIjPvE6InsertEjRKS0_i
template Unk_ScriptIdTable::Iter Unk_ScriptIdTable::Insert(uint32_t, void *const &, int);

// Registration record of the null native (bss 0x1a7f6c0).
extern Unk_ScriptNativeRecord g_1a7f6c0;

// @func 0x00bc54a0
// Static initialiser (.ctors slot 0x1555580): constructs g_scriptManagerData and
// registers "null-function".
void sub_0bc54a0(void)
{
    sub_0bc5180(&g_scriptManagerData);
    Unk_ScriptNativeFn fn = sub_0bc3b40;
    sub_0bc3b70(&g_1a7f6c0, &fn, StringToStringId("null-function", true));
}
