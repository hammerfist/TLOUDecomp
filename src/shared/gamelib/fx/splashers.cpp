// splashers.cpp
//
// TU 857, 51 functions, 0x8452d0 .. 0x84994c.  Reconstruction by render-51 (module gamelib/fx).
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/fx/splashers.cpp
//
// Per-object "splasher" effects.  NdGameObject::vf_3c0 (nd-game-object.cpp 0x7eb190) creates
// two helpers for a game object:
//   +0x180  a 0x110-byte joint set (Unk_SplasherJoints below): constructor 0x845390, init
//           0x845450 (script definition id, InitJointInfo 0x845580 [N assert]), destructor
//           0x8453c0, relocation 0x845b00 / 0x8477a0;
//   +0x188  a 0x14a0-byte splasher set (Unk_Splashers below), present when the second id is
//           non-zero: constructor 0x8478e0, init 0x847970 / 0x847a80, relocation 0x847980 /
//           0x8479c0.
// Both look up a script definition through an Unk_ScriptPointer.  Spawning goes through
// 0x848520 (not reconstructed), reached from the native "spawn-splasher-effect" [N] and 0x849730.
// The debug-menu entry SplasherUpdateDebugObjectMenu [N assert] is filled by the 'Fx' menu
// (tu_1166.cpp 0xa3c200).
//
// The two classes are file-local views: their names are not in the image (placeholders) and only
// the offsets the reconstructed functions touch are given.  Joint-entry ids 0x1a3967e3 /
// 0x6aa61c99 are compared as StringId32 values; their strings are not known.
//
// Not reconstructed (left open): 0x845580 InitJointInfo (495), 0x8457e0 (787), 0x845b80 (2325;
// water detector update), 0x8464a0, 0x846660, 0x846a70, 0x846f20 (1533), 0x8475f0, 0x847630,
// 0x847730, 0x8477a0, 0x847c20, 0x847cf0 (1039), 0x848170, 0x8481f0 (called from TU 9 code at
// 0x58e20 / 0x59400), 0x848260, 0x848520 (2352; spawns the effect process), 0x848e50, 0x848f20
// (1942): they read the 0xf0-byte joint entries and the script definition records beyond the
// fields listed here, whose layouts are not established.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/process.h"         // U8..U64, Process
#include "unk/script.h"          // LookupPointer, Unk_ScriptNativeRecord
#include "unk/simd-vec.h"        // Unk_Vec4
#include "unk/startup.h"         // PushAllocator, PopAllocator, Unk_AllocContext
#include "unk/corelib-memory.h"  // sub_0c81070 (operator delete[])
#include "unk/state-script.h"    // Unk_ScriptPointer, sub_002e8f0, Unk_ScriptPointerGet
#include "unk/ndlib-io.h"        // sub_00fad40
#include "unk/game-object.h"     // Unk_CastJob, sub_0935bc0, sub_0927c10, sub_0935fc0
#include "unk/level.h"           // Unk_DMenu, Unk_DMenuItem, sub_0a2da80, sub_0a29510, sub_0a2dcc0
#include "unk/gamelib-script.h"  // ScriptArgIterator, RECON_REGISTER_NATIVE, g_1520710 / g_1520714
#include "unk/ndlib-fx.h"        // SplasherUpdateDebugObjectMenu, sub_08452d0

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/fx/splashers.cpp";

// INFERRED: Memory::IsDebugMemoryAvailable() [N assert text] is a constant false in this build;
// the assertion fires whenever a menu is given (0x845303), as in spawner-selection.cpp.
static inline bool Memory_IsDebugMemoryAvailable() { return false; }

// ---------------------------------------------------------------------------
// File-local layouts (placeholders, offsets [V] from the functions cited).
// ---------------------------------------------------------------------------

// Script definition record of a joint (0x70 bytes, array at definition +0x08) [V 0x845770, 0x846e30].
struct Unk_SplasherJointDef
{
    StringId32 m_00;          // +0x00 compared by 0x845770 / 0x848100 (joint id [I])
    U32        pad_04;
    StringId32 m_08;          // +0x08 compared by 0x846e30
    U8         pad_0c[0x70 - 0x0c];
};
// The symbol value is a pointer to the definition; definition +0x08 is the record array.
struct Unk_SplasherJointsDef
{
    U8                    pad_00[8];
    Unk_SplasherJointDef* m_joints;   // +0x08 [V]
};

// Joint entry (0xf0 bytes, array at Unk_SplasherJoints +0x20).  Copied member by member by
// 0x8477a0 (+0x00 / +0x08 / +0x10 / +0x20..+0xdf / +0xe0) [V].
struct Unk_SplasherJoint
{
    U32      m_00;            // +0x00
    U32      pad_04;
    void*    m_08;            // +0x08 owned allocation (operator delete in 0x8453c0)
    U32      m_10;            // +0x10
    U8       pad_14[0x0c];
    Unk_Vec4 m_20;            // +0x20 returned by 0x846ec0 (modes 0 / 2)
    U8       m_30[0x80];      // +0x30
    U8       m_b0;            // +0xb0
    U8       m_b1;            // +0xb1 tested by 0x847520
    U8       pad_b2[6];
    U8       m_b8;            // +0xb8 returned by 0x847520
    U8       pad_b9[7];
    Unk_Vec4 m_c0;            // +0xc0 returned by 0x846ec0 (modes 1 / 3)
    U8       m_d0[0x10];      // +0xd0
    U32      m_e0;            // +0xe0
    U32      m_e4;            // +0xe4 bits 2 and 3 tested by 0x847520
    U8       pad_e8[8];
};

// NdGameObject +0x180, 0x110 bytes [V operator new in 0x7eb190].
struct Unk_SplasherJoints
{
    NdGameObject*      m_owner;      // +0x00 [V 0x845468]
    Unk_ScriptPointer  m_def;        // +0x08 [V] -> Unk_SplasherJointsDef*
    Unk_SplasherJoint* m_entries;    // +0x20 [V] new[] in InitJointInfo
    I32                m_count;      // +0x28 [V] ('m_numJoints < 32' [N assert])
    U32                pad_2c;
    U8                 m_castJob[0xd0];   // +0x30 [V] ray-cast job (sub_0935bc0 / sub_0927c10)
    U8                 pad_100[8];
    bool               m_108;        // +0x108 [V] both special joints present (0x845450)
    U8                 pad_109[7];
};

// Splasher state (0x50 bytes, 64 at Unk_Splashers +0x30, one more at +0x1430) [V 0x8478e0, 0x8479c0].
struct Unk_SplasherTail           // +0x28..+0x47, copied as one block by 0x8479c0
{
    U64 m_00;                     // +0x28 [V] 0 in the constructor
    I32 m_08;                     // +0x30 [V] 0 in the constructor
    U8  pad_0c[0x14];
};
struct Unk_SplasherState
{
    I32              m_00;        // +0x00 [V] 1 after reset (0 for the extra entry)
    U8               m_04;        // +0x04 [V] 0 after reset (1 for the extra entry)
    U8               pad_05[0x0b];
    Unk_Vec4         m_10;        // +0x10 [V] zero after reset
    I32              m_20;        // +0x20 [V] 0 in the constructor
    U32              pad_24;
    Unk_SplasherTail m_28;        // +0x28
    U8               pad_48[8];
};

// NdGameObject +0x188, 0x14a0 bytes [V operator new in 0x7eb190].
struct Unk_Splashers
{
    NdGameObject*       m_owner;       // +0x00 [V 0x847970]
    Unk_SplasherJoints* m_joints;      // +0x08 [V] owner +0x180
    Unk_ScriptPointer   m_def;         // +0x10 [V] -> I32 count, ...
    U8                  pad_28[8];
    Unk_SplasherState   m_states[64];  // +0x30 [V] loop bound 0x1460 in 0x8478e0
    Unk_SplasherState   m_extra;       // +0x1430 [V] used for a negative index (0x848240)
    U8                  pad_1480[0x20];
};

static inline void Splasher_InitScriptPointer(Unk_ScriptPointer* p, StringId32 id)
{
    p->m_ptr = NULL;
    p->m_loadCount = -1;
    p->m_id = id;
    p->m_pInfo = NULL;
}

static inline void Splasher_Relocate(void* pSlot, intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    char* p = *(char**)pSlot;
    if (p < (char*)hi && p >= (char*)lo && p)
        *(char**)pSlot = p + delta;
}

// Index of the joint record whose +0x00 id is `id`, or -1 (0x845770; inlined into 0x845450,
// 0x849730 and the native).
static inline I32 Splasher_FindJoint(Unk_SplasherJoints* p, StringId32 id)
{
    for (I32 i = 0; i < p->m_count; ++i) {
        const Unk_SplasherJointsDef* pDef = *(Unk_SplasherJointsDef* const*)sub_00fad40(&p->m_def);
        if (pDef->m_joints[i].m_00 == id)
            return i;
    }
    return -1;
}

void sub_0845580(Unk_SplasherJoints* p);   // InitJointInfo [N], this TU, not reconstructed
void sub_0848520(Unk_Splashers* p, I32 index, I32 a, const void* pEffect);   // this TU, not reconstructed
void sub_0847b90(Unk_Splashers* p);

// ---------------------------------------------------------------------------

// @func 0x008452d0
// Submenu-item callback: on message 4 (INFERRED: open) refreshes the item's submenu.
bool sub_08452d0(Unk_DMenuItem* pItem, I32 msg)
{
    if (msg == 4)
        SplasherUpdateDebugObjectMenu(pItem->m_pSubMenu);
    return true;
}

// @func 0x008452f0
// SplasherUpdateDebugObjectMenu [N]: with debug memory (allocator context 10) clears the menu and
// adds one separator item; the list of objects is empty in this build.
void SplasherUpdateDebugObjectMenu(Unk_DMenu* pMenu)
{
    if (pMenu == NULL)
        return;
    RECON_ASSERT(Memory_IsDebugMemoryAvailable(), "Memory::IsDebugMemoryAvailable()", s_file,
                 "SplasherUpdateDebugObjectMenu", 0x16d);
    Unk_AllocContext debugCtx;
    debugCtx.field_00 = 10;
    PushAllocator(&debugCtx, "", 0, "");
    sub_0a2da80(pMenu);
    Unk_DMenuItem* pItem = (Unk_DMenuItem*)operator new(0x90);
    sub_0a29510(pItem);
    sub_0a2dcc0(pMenu, pItem);
    PopAllocator();
}

// @func 0x00845390
// Unk_SplasherJoints constructor: empty script pointer, ray-cast job.  The owner, entry array and
// count are left as they are (set by 0x845450).
void sub_0845390(void* pv)
{
    Unk_SplasherJoints* p = (Unk_SplasherJoints*)pv;
    p->m_def.m_ptr = NULL;
    p->m_def.m_loadCount = -1;
    p->m_def.m_id = 0;
    p->m_def.m_pInfo = NULL;
    sub_0935bc0((Unk_CastJob*)p->m_castJob);
}

// @func 0x008453c0
// Unk_SplasherJoints destructor: frees each entry's +0x08 block and the entry array, closes and
// destroys the ray-cast job.
void sub_08453c0(void* pv)
{
    Unk_SplasherJoints* p = (Unk_SplasherJoints*)pv;
    if (p->m_entries != NULL) {
        for (I32 i = 0; i < p->m_count; ++i) {
            if (p->m_entries[i].m_08 != NULL) {
                operator delete(p->m_entries[i].m_08);
                p->m_entries[i].m_08 = NULL;
            }
        }
        if (p->m_entries != NULL)
            sub_0c81070(p->m_entries);
    }
    sub_0935fc0((Unk_CastJob*)p->m_castJob);
    sub_0927c10((Unk_CastJob*)p->m_castJob);
}

// @func 0x00845450
// Init: owner, script definition `defId`, no entries; InitJointInfo; then +0x108 = the
// definition has both joints 0x1a3967e3 and 0x6aa61c99.
void sub_0845450(void* pv, NdGameObject* pOwner, U32 defId)
{
    Unk_SplasherJoints* p = (Unk_SplasherJoints*)pv;
    p->m_owner = pOwner;
    Unk_ScriptPointer sp;
    Splasher_InitScriptPointer(&sp, defId);
    sub_002e8f0(&sp);
    p->m_def = sp;
    p->m_entries = NULL;
    p->m_count = 0;
    sub_0845580(p);
    p->m_108 = Splasher_FindJoint(p, 0x1a3967e3) >= 0 && Splasher_FindJoint(p, 0x6aa61c99) >= 0;
}

// @func 0x00845770
// Index of the joint record whose +0x00 id is `id`, or -1.
I32 sub_0845770(Unk_SplasherJoints* p, StringId32 id)
{
    return Splasher_FindJoint(p, id);
}

// @func 0x00845b00
// Relocation: moves the entries' +0x08 pointers, the owner and the entry array that lie in
// [lo, hi) by `delta`.
void sub_0845b00(Unk_SplasherJoints* p, intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    if (p->m_entries != NULL) {
        for (I32 i = 0; i < p->m_count; ++i) {
            char* q = (char*)p->m_entries[i].m_08;
            if (q && q < (char*)hi && q >= (char*)lo)
                p->m_entries[i].m_08 = q + delta;
        }
    }
    Splasher_Relocate(&p->m_owner, delta, lo, hi);
    Splasher_Relocate(&p->m_entries, delta, lo, hi);
}

// @func 0x00846a30
// Bit remap of a 4..6-bit flag word (bits 0-1 -> 1-2, 2 -> 14, 3 -> 0x100018, 4 -> 12, 5 -> 13).
// Role UNRESOLVED (no caller found).
U32 sub_0846a30(U32 f)
{
    return ((f << 1) & 6) | ((f & 8) ? 0x100018 : 0) | ((f & 4) << 12) | ((f << 8) & 0x1000) |
           ((f << 8) & 0x2000);
}

// @func 0x00846e30
// Index of the joint record whose +0x08 id is `id`, or -1.
I32 sub_0846e30(Unk_SplasherJoints* p, StringId32 id)
{
    for (I32 i = 0; i < p->m_count; ++i) {
        const Unk_SplasherJointsDef* pDef = *(Unk_SplasherJointsDef* const*)sub_00fad40(&p->m_def);
        if (pDef->m_joints[i].m_08 == id)
            return i;
    }
    return -1;
}

// @func 0x00846ea0
Unk_SplasherJoint* sub_0846ea0(Unk_SplasherJoints* p, I32 i)
{
    return &p->m_entries[i];
}

// @func 0x00846eb0
// Same code as 0x846ea0 (INFERRED: the const overload).
const Unk_SplasherJoint* sub_0846eb0(const Unk_SplasherJoints* p, I32 i)
{
    return &p->m_entries[i];
}

// @func 0x00846ec0
// Entry vector by mode: 0 / 2 -> +0x20, 1 / 3 -> +0xc0, otherwise zero.
Unk_Vec4 sub_0846ec0(const Unk_SplasherJoints* p, I32 i, I32 mode)
{
    Unk_Vec4 r(_mm_setzero_ps());
    switch (mode) {
    case 0:
    case 2:
        r = p->m_entries[i].m_20;
        break;
    case 1:
    case 3:
        r = p->m_entries[i].m_c0;
        break;
    }
    return r;
}

// @func 0x00847520
// Entry i's +0xb8 flag when the index is valid, +0xb1 is set and +0xe4 has bits 2 and 3; else 0.
U8 sub_0847520(const Unk_SplasherJoints* p, I32 i)
{
    if (i < 0 || i >= p->m_count)
        return 0;
    const Unk_SplasherJoint* e = &p->m_entries[i];
    if (e == NULL || !e->m_b1 || (e->m_e4 & 0xc) != 0xc)
        return 0;
    return e->m_b8;
}

// @func 0x00847570
// Empty (no caller found).
void sub_0847570() {}

// @func 0x00847580
// Empty (no caller found).
void sub_0847580() {}

// @func 0x00847590
// Bit remap of an 8-bit flag word (0 -> 14, 1 -> 20, 2 -> 17, 3-5 -> 8-10, 6 -> 13, 7 -> 19).
// Role UNRESOLVED (no caller found).
U32 sub_0847590(U32 f)
{
    U32 r = ((f & 1) << 14) | ((f & 2) << 19) | ((f & 4) << 15) | ((f << 5) & 0x100) |
            ((f << 5) & 0x200) | ((f << 5) & 0x400) | ((f & 0x40) << 7);
    if ((int8_t)f < 0)
        r |= 0x80000;
    return r;
}

// @func 0x008478e0
// Unk_Splashers constructor: empty script pointer and the 65 states' constructors.
void sub_08478e0(void* pv)
{
    Unk_Splashers* p = (Unk_Splashers*)pv;
    p->m_def.m_ptr = NULL;
    p->m_def.m_loadCount = -1;
    p->m_def.m_id = 0;
    p->m_def.m_pInfo = NULL;
    for (int i = 0; i < 64; ++i) {   // the state constructor (+0x20, +0x28, +0x30 = 0), inlined
        p->m_states[i].m_20 = 0;
        p->m_states[i].m_28.m_00 = 0;
        p->m_states[i].m_28.m_08 = 0;
    }
    p->m_extra.m_20 = 0;
    p->m_extra.m_28.m_00 = 0;
    p->m_extra.m_28.m_08 = 0;
}

// @func 0x00847960
// Empty (no caller found).
void sub_0847960() {}

// @func 0x00847970
// Owner and the owner's joint set (+0x180).
void sub_0847970(void* pv, NdGameObject* pOwner)
{
    Unk_Splashers* p = (Unk_Splashers*)pv;
    p->m_owner = pOwner;
    p->m_joints = *(Unk_SplasherJoints* const*)((const U8*)pOwner + 0x180);
}

// @func 0x00847980
// Relocation of the owner and joint-set pointers.
void sub_0847980(Unk_Splashers* p, intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    Splasher_Relocate(&p->m_owner, delta, lo, hi);
    Splasher_Relocate(&p->m_joints, delta, lo, hi);
}

// @func 0x008479c0
// Copies the states of `pSrc` (as many as the definition's count) when the definition resolves.
void sub_08479c0(void* pvDst, void* pvSrc)
{
    Unk_Splashers* p = (Unk_Splashers*)pvDst;
    const Unk_Splashers* pSrc = (const Unk_Splashers*)pvSrc;
    if (Unk_ScriptPointerGet(&p->m_def) == NULL)
        return;
    for (I32 i = 0; i < *(const I32*)sub_00fad40(&p->m_def); ++i) {
        Unk_SplasherState& d = p->m_states[i];
        const Unk_SplasherState& s = pSrc->m_states[i];
        d.m_04 = s.m_04;
        d.m_00 = s.m_00;
        d.m_10 = s.m_10;
        d.m_20 = s.m_20;
        d.m_28 = s.m_28;
    }
}

// @func 0x00847a80
// Init with script definition `defId`; when it resolves (or the id is 0) resets the states
// (0x847b90, inlined).  The id-0 path reads the definition count anyway (kept as compiled).
void sub_0847a80(void* pv, U32 defId)
{
    Unk_Splashers* p = (Unk_Splashers*)pv;
    Unk_ScriptPointer sp;
    Splasher_InitScriptPointer(&sp, defId);
    sub_002e8f0(&sp);
    p->m_def = sp;
    if (defId != 0 && Unk_ScriptPointerGet(&p->m_def) == NULL)
        return;
    sub_0847b90(p);
}

// @func 0x00847b90
// Resets the states: the first `count` to {1, 0, zero}, the extra one to {0, 1, zero}.
void sub_0847b90(Unk_Splashers* p)
{
    for (I32 i = 0; i < *(const I32*)sub_00fad40(&p->m_def); ++i) {
        p->m_states[i].m_00 = 1;
        p->m_states[i].m_04 = 0;
        p->m_states[i].m_10 = Unk_Vec4(_mm_setzero_ps());
    }
    p->m_extra.m_00 = 0;
    p->m_extra.m_04 = 1;
    p->m_extra.m_10 = Unk_Vec4(_mm_setzero_ps());
}

// @func 0x00848100
// Joint index of `id` in the owner's joint set (0x845770 inlined), -1 without a joint set.
I32 sub_0848100(const Unk_Splashers* p, StringId32 id)
{
    Unk_SplasherJoints* pJoints = p->m_joints;
    if (pJoints == NULL)
        return -1;
    return Splasher_FindJoint(pJoints, id);
}

// @func 0x00848240
// State i, or the extra state for a negative index.
Unk_SplasherState* sub_0848240(Unk_Splashers* p, I32 i)
{
    return i >= 0 ? &p->m_states[i] : &p->m_extra;
}

// @func 0x008496c0
// Empty (no caller found).
void sub_08496c0() {}

// @func 0x008496d0
// Combines a flag by mode and stores the new value in *pOut (rdi is not read):
//   0: *pOut = v,  result v ? def : false     1: *pOut = v,  result v ? true : def
//   2: *pOut = !v, result v ? false : def     3: *pOut = !v, result v ? def : true
//   other: result def.  Role UNRESOLVED (no caller found).
bool sub_08496d0(void* pUnused, bool v, bool def, U32 mode, bool* pOut)
{
    (void)pUnused;
    switch (mode) {
    case 0:
        *pOut = v;
        if (!v)
            return false;
        break;
    case 1:
        *pOut = v;
        if (v)
            return true;
        break;
    case 2:
        *pOut = !v;
        if (v)
            return false;
        break;
    case 3:
        *pOut = !v;
        if (!v)
            return true;
        break;
    }
    return def;
}

// @func 0x00849720
// Empty (no caller found).
void sub_0849720() {}

// @func 0x00849730
// Spawns the effect `LookupPointer(effectId)` on joint `jointId` (0x848520 with -1) when the joint
// exists and the effect resolves.
void sub_0849730(Unk_Splashers* p, StringId32 jointId, StringId32 effectId)
{
    Unk_SplasherJoints* pJoints = p->m_joints;
    if (pJoints == NULL)
        return;
    const I32 index = Splasher_FindJoint(pJoints, jointId);
    if (index < 0)
        return;
    const void* pEffect = LookupPointer(effectId);
    if (pEffect != NULL)
        sub_0848520(p, index, -1, pEffect);
}

// @func 0x008497e0
// $script::spawn-splasher-effect [N registration]: (effect-id, object, joint-id).  Calls 0x849730
// on the object's splasher set (inlined).  Returns 0.
static Unk_ScriptValue sub_08497e0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 3);
    const U32 effectId = it.sub_0811a90(0, g_1520714);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    const U32 jointId = it.sub_0811a90(0, g_1520714);
    if (pObj != NULL) {
        Unk_Splashers* pSet = *(Unk_Splashers* const*)((const U8*)pObj + 0x188);
        if (pSet != NULL)
            sub_0849730(pSet, jointId, effectId);
    }
    return Unk_SV(0);
}

// @func 0x00849900
// Empty (no caller found).
void sub_0849900() {}

Unk_ScriptNativeRecord g_1677150;   // 0x1677150 [V lea in 0x849934]

// @func 0x00849910 sym=_GLOBAL__sub_I_splashers.cpp
// Static initialiser: registers the native "spawn-splasher-effect".
static void RegisterNatives()
{
    RECON_REGISTER_NATIVE(g_1677150, "spawn-splasher-effect", sub_08497e0);
}
static struct Unk_Init857 { Unk_Init857() { RegisterNatives(); } } s_init857;
