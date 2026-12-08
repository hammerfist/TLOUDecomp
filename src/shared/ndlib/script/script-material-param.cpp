// shared/src/ndlib/script/script-material-param.cpp (TU 1371, 0xbb9c50..0xbba4fa).
//
// Script natives that animate shader material parameters.  A parameter table
// (looked up by string id through LookupPointer) holds 0x48-byte parameters; each
// parameter owns a circular list of nodes, and each node lists the destination
// words of one object.  Setting a parameter computes its value and queues one
// patch per destination; the render frame (RenderFrameJob -> sub_0bb9e30) writes
// the queued values and calls sub_0b63ae0 on the patched object.
//
// Names with evidence: AddMaterialToQueue (assert function string, inlined in
// both natives), g_numMaterialPatches / kMaxMaterialPatches (assert text).  The
// natives' names come from their registration strings.  Layouts: unk/script.h.

#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/memory.h"
#include "unk/nd-tu-statics.h"
#include "unk/script.h"

// TU 1373 (script-manager-eval.cpp): symbol lookup by string id; asserts when the
// symbol is missing ('LookupSymbolValue: Symbol "%s" not found!').
const void *LookupPointer(uint32_t sid);   // 0x0bc4c30

void sub_0b63ae0(void *p);                 // 0x0b63ae0 called on patched object + 0x20; role UNRESOLVED

extern int32_t            g_numMaterialPatches;   // 0x1a7ee10 (name from assert text)
extern Unk_MaterialPatch  g_1a7c610[0x100];      // 0x1a7c610 patch queue
extern Unk_SpinLock       g_181e670;             // 0x181e670 lock taken around the node lists;
                                                 // owner UNRESOLVED (render material code)

static const int kMaxMaterialPatches = 0x100;    // name from assert text, value from the compare

// @func 0x00bb9c50 sym=_ZL11sub_0bb9c50PcmPKcz
// @func 0x00bb9d10 sym=_ZL11sub_0bb9d10PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0bb9c50, sub_0bb9d10)

// @func 0x00bb9e30
// Applies and empties the patch queue (called once per frame by RenderFrameJob).
// Type 3 writes three words, type 1 one word; every patch, whatever its type,
// then calls sub_0b63ae0(object + 0x20).
void sub_0bb9e30(void)
{
    for (int64_t i = 0; i < g_numMaterialPatches; ++i) {
        Unk_MaterialPatch &patch = g_1a7c610[i];
        if (patch.m_type == 3) {
            patch.m_dest[0] = patch.m_value.m_bits[0];
            patch.m_dest[1] = patch.m_value.m_bits[1];
            patch.m_dest[2] = patch.m_value.m_bits[2];
        } else if (patch.m_type == 1) {
            patch.m_dest[0] = patch.m_value.m_bits[0];
        }
        sub_0b63ae0((char *)patch.m_object + 0x20);
    }
    g_numMaterialPatches = 0;
}

// @func 0x00bb9ed0
// Name: AddMaterialToQueue (its own assert).  Out-of-line copy; no direct callers
// in the image (both natives inline it).
void AddMaterialToQueue(const Unk_MaterialParam *param, const Unk_MaterialParamNode *node,
                        int index, const Unk_MaterialValue *value)
{
    RECON_ASSERT(g_numMaterialPatches < kMaxMaterialPatches,
                 "g_numMaterialPatches < kMaxMaterialPatches",
                 "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/script/script-material-param.cpp",
                 "AddMaterialToQueue", 0x36);
    Unk_MaterialPatch &patch = g_1a7c610[g_numMaterialPatches++];
    patch.m_type   = param->m_type;
    patch.m_object = node->m_object;
    patch.m_dest   = node->m_dest[index];
    patch.m_value  = *value;
}

// Queues every destination of every node of `param` (lock held by the caller).
static inline void QueueParam(const Unk_MaterialParam *param)
{
    Unk_MaterialParamNode *head = param->m_nodes;
    if (!head)
        return;
    Unk_MaterialParamNode *node = head;
    do {
        for (uint32_t i = 0; i < node->m_count; ++i)
            AddMaterialToQueue(param, node, i, &param->m_value);
        node = node->m_next;
    } while (node != head);
}

// $script::set-table-shader-material-values-param
// @func 0x00bb9f90
// (table-id, t): for every parameter of the table: with m_interpolate the value
// is lerp(from, to, t), otherwise t itself (in every component used); type 1
// uses one component, type 3 three, other types keep their value.  Then queues
// the parameter's destinations under g_181e670.  Returns 1.
// Arguments are read straight from argv (no ScriptArgIterator).
Unk_ScriptValue sub_0bb9f90(int, Unk_ScriptValue *argv, const void *)
{
    const float t = argv[1].m_float;
    Unk_MaterialParamTable *table = (Unk_MaterialParamTable *)LookupPointer(argv[0].m_u32);
    for (uint32_t i = 0; i < table->m_count; ++i) {
        Unk_MaterialParam *param = &table->m_params[i];
        if (param->m_interpolate) {
            if (param->m_type == 3) {
                param->m_value.m_f[0] = (1.0f - t) * param->m_from[0] + t * param->m_to[0];
                param->m_value.m_f[1] = (1.0f - t) * param->m_from[1] + t * param->m_to[1];
                param->m_value.m_f[2] = (1.0f - t) * param->m_from[2] + t * param->m_to[2];
            } else if (param->m_type == 1) {
                param->m_value.m_f[0] = (1.0f - t) * param->m_from[0] + t * param->m_to[0];
            }
        } else {
            if (param->m_type == 3) {
                param->m_value.m_f[0] = t;
                param->m_value.m_f[1] = t;
                param->m_value.m_f[2] = t;
            } else if (param->m_type == 1) {
                param->m_value.m_f[0] = t;
            }
        }
        Unk_SpinLockAcquire(&g_181e670.m_word);
        QueueParam(param);
        Unk_SpinLockRelease(&g_181e670.m_word);
    }
    Unk_ScriptValue r;
    r.m_i64 = 1;
    return r;
}

// $script::set-table-shader-material-param-by-index
// @func 0x00bba260
// (table-id, index, t): like the native above for one parameter, but always
// interpolates (m_interpolate is not read).  Out-of-range index (signed compare
// against the count) does nothing.  Returns 1.
Unk_ScriptValue sub_0bba260(int, Unk_ScriptValue *argv, const void *)
{
    const float t = argv[2].m_float;
    const int64_t index = argv[1].m_i32;
    Unk_MaterialParamTable *table = (Unk_MaterialParamTable *)LookupPointer(argv[0].m_u32);
    if (index < (int32_t)table->m_count) {
        Unk_MaterialParam *param = &table->m_params[index];
        if (param->m_type == 3) {
            param->m_value.m_f[0] = (1.0f - t) * param->m_from[0] + t * param->m_to[0];
            param->m_value.m_f[1] = (1.0f - t) * param->m_from[1] + t * param->m_to[1];
            param->m_value.m_f[2] = (1.0f - t) * param->m_from[2] + t * param->m_to[2];
        } else if (param->m_type == 1) {
            param->m_value.m_f[0] = (1.0f - t) * param->m_from[0] + t * param->m_to[0];
        }
        Unk_SpinLockAcquire(&g_181e670.m_word);
        QueueParam(param);
        Unk_SpinLockRelease(&g_181e670.m_word);
    }
    Unk_ScriptValue r;
    r.m_i64 = 1;
    return r;
}

extern Unk_ScriptNativeRecord g_1a7ee18, g_1a7ee30;

// INFERRED: registration macro shape (see src/unsorted/tu_1370.cpp).
#define RECON_REGISTER_NATIVE(rec, name, func)                   \
    do {                                                          \
        Unk_ScriptNativeFn fn_ = (func);                          \
        sub_0bc3b70(&(rec), &fn_, StringToStringId((name), true)); \
    } while (0)

// @func 0x00bba490
// Static initialiser: registers the two natives.
void sub_0bba490(void)
{
    RECON_REGISTER_NATIVE(g_1a7ee18, "set-table-shader-material-values-param", sub_0bb9f90);
    RECON_REGISTER_NATIVE(g_1a7ee30, "set-table-shader-material-param-by-index", sub_0bba260);
}
