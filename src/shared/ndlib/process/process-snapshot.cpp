// process-snapshot.cpp
//
// TU 1208, 11 functions, 0x00a73820 .. 0x00a73c18.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/process/process-snapshot.cpp
//
// What it is: ProcessSnapshot, a 0x58-byte record of a process's identity (type
// record, clock, user id, state id, unique id, name, flags) that stays valid after
// the process dies.  Process::vf_170 creates one through the type registry
// (sub_0a73910) and Process::RefreshSnapshot updates it.  The class is registered
// as type "ProcessSnapshot" (record g_1769890, size 0x58, no parent).
// Names from strings: ProcessSnapshot (type name, ctor assert), RefreshSnapshot,
// pOwner, pSnapshot.  Everything else is INFERRED.  Layout: unk/process.h.
#include <stddef.h>
#include <string.h>

#include "unk/process.h"
#include "unk/nd-tu-statics.h"

void* operator new(size_t size);
inline void* operator new(size_t, void* p) noexcept { return p; }   // placement new (no <new> here)

// @func 0x00a73640 sym=_ZL11sub_0a73640PcmPKcz
// @func 0x00a73700 sym=_ZL11sub_0a73700PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a73640, sub_0a73700)

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/process/process-snapshot.cpp";

// Type record of the class (0x90 bytes, .bss; constructed by sub_0a73bc0).
alignas(16) U8 g_1769890[0x90];

// @func 0x00a739c0
// Name: DB (curated); assert 'pOwner' line 0x13.
ProcessSnapshot::ProcessSnapshot(Process* pOwner, StringId32 typeId)
{
    m_pTypeRecord = sub_0bebb70(&g_1a89ce8, typeId);
    RECON_ASSERT(pOwner, "pOwner", s_file, "ProcessSnapshot", 0x13);
    field_10 = pOwner->field_38;
    field_20 = pOwner->field_a8;
    field_28 = pOwner->field_8c;
    field_18 = pOwner->field_b0;
    field_50 = (pOwner->m_flags >> 2) & 1;
    field_24 = 0;
    field_4c = sub_0a7a0e0(&g_1769bb0, pOwner);
    field_2c[0] = 0;
    field_51 = false;
    field_52 = false;
}

// @func 0x00a73820 sym=_ZL27ProcessSnapshot_TypeFactoryPvS_
// Name: DB 'ProcessSnapshot::$TypeFactory' (create function of the type record).
// a = owner process, b = memory (allocated with operator new when NULL).
static void* ProcessSnapshot_TypeFactory(void* a, void* b)
{
    if (b == NULL)
        b = operator new(sizeof(ProcessSnapshot));
    return new (b) ProcessSnapshot((Process*)a, StringToStringId("ProcessSnapshot", true));
}

// @func 0x00a73910
// INFERRED: create a snapshot of pOwner through the type record.
ProcessSnapshot* sub_0a73910(Process* pOwner)
{
    return (ProcessSnapshot*)sub_0bebbc0((Unk_TypeRecord*)g_1769890, pOwner, NULL);
}

// @func 0x00a73930
// INFERRED: the class's type record.
void* sub_0a73930()
{
    return g_1769890;
}

// @func 0x00a73940 sym=_Z11sub_0a73940P15ProcessSnapshot
// INFERRED: checked downcast (NULL unless the object's type derives from ProcessSnapshot).
ProcessSnapshot* sub_0a73940(ProcessSnapshot* p)
{
    // Q14: Spell out the type check to match the return sequence.
    if (!p || !Unk_TypeRecordIsA(p->m_pTypeRecord, g_1769890)) return NULL;
    return p;
}

// @func 0x00a73980 sym=_Z11sub_0a73980PK15ProcessSnapshot
// INFERRED: const overload of sub_0a73940 (identical code).
const ProcessSnapshot* sub_0a73980(const ProcessSnapshot* p)
{
    // Q14: Spell out the type check to match the return sequence.
    if (!p || !Unk_TypeRecordIsA(p->m_pTypeRecord, g_1769890)) return NULL;
    return p;
}

// @func 0x00a73a90
// INFERRED: the snapshot has been filled by vf_00 and refreshed by the owner.
bool sub_0a73a90(const ProcessSnapshot* p)
{
    return p->field_51 && p->field_52;
}

// @func 0x00a73ab0
// INFERRED: refresh from the owner; 0xcf10003 (error code) without owner.  The
// owner name (Process::vf_30) is copied only once.
U32 ProcessSnapshot::vf_00(Process* pOwner)
{
    if (pOwner == NULL)
        return 0xcf10003;
    field_24 = sub_0a7f240(pOwner);
    field_20 = pOwner->field_a8;
    field_4c = sub_0a7a0e0(&g_1769bb0, pOwner);
    const char* name = pOwner->vf_30();
    if (field_2c[0] == 0 && name[0] != 0) {
        strncpy(field_2c, name, 0x1f);
        field_2c[0x1f] = 0;
    }
    field_51 = true;
    return 0;
}

// @func 0x00a73b30
// INFERRED: relocate slot; only marks the snapshot.
void ProcessSnapshot::vf_08(I64 delta, uintptr_t lo, uintptr_t hi)
{
    field_53 = true;
}

// @func 0x00a73b40
// Name: assert function name 'RefreshSnapshot' (expr 'pSnapshot', line 0x52).
void Process::RefreshSnapshot(ProcessSnapshot* pSnapshot)
{
    RECON_ASSERT(pSnapshot, "pSnapshot", s_file, "RefreshSnapshot", 0x52);
    pSnapshot->field_24 = sub_0a7f240(this);
    pSnapshot->field_50 = (m_flags >> 2) & 1;
    pSnapshot->field_20 = field_a8;
    pSnapshot->field_52 = true;
    __builtin_ia32_lfence();
    *(volatile U8*)&field_44 = 1;
    field_46 = 0;
    __builtin_ia32_sfence();
}

// @func 0x00a73bc0
// Static initialiser of the TU: registers type "ProcessSnapshot" (size 0x58, no
// parent).  Written as a function, see processlist.cpp sub_0a6e9f0.
void sub_0a73bc0(void)
{
    static const char kName[] = "ProcessSnapshot";
    sub_0beb8e0((Unk_TypeRecord*)g_1769890, (void*)kName, StringToStringId(kName, true),
                ProcessSnapshot_TypeFactory, 0x58, 0);
    __cxa_atexit((void (*)(void*))sub_0bebaa0, g_1769890, g_1520448);
}
