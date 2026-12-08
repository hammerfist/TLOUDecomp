// process-spawn-info.cpp
//
// TU 1217, 12 functions, 0x00a777e0 .. 0x00a77d77.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/process/process-spawn-info.cpp
//
// What it is: ProcessSpawnInfo, the description of a process to create (type id,
// parent, process heap g_1769bb0.field_1c0, three optional pointers, object size).
// Init resolves the type id through the type registry g_1a89ce8 (directly or
// through an alias, which may also give the size) and rounds the object size up
// to the process heap alignment.  Validate checks the record and the heap.
// Names from strings: ProcessSpawnInfo, m_type, m_pRecord, m_pHeap, Validate,
// SpawnProcess (message).  Member function names other than Validate are INFERRED.
// Layout: unk/process.h (struct Unk_ProcessSpawnInfo).
#include <stddef.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/process.h"
#include "unk/startup.h"   // sub_0c84610, sub_0c84a70

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/process/process-spawn-info.cpp";

// Views of the registry records (unk/ndlib-util.h cannot be included with process.h).
struct Unk_TypeRecordView
{
    U8  pad_00[0x10];
    U32 id;          // +0x10
    U8  pad_14[0x4c];
    U64 size;        // +0x60 (field_60: object size for process types)
};
struct Unk_TypeAliasView
{
    U8  pad_00[0x14];
    U32 type;        // +0x14 real type id
    U64 size;        // +0x18 size override, 0 = use the record's
};

static inline U64 Unk_AlignUp(U64 size, U64 align)
{
    return (size + align - 1) & (0 - align);
}

// @func 0x00a777e0 sym=_ZL11sub_0a777e0PcmPKcz
// @func 0x00a778a0 sym=_ZL11sub_0a778a0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a777e0, sub_0a778a0)

// @func 0x00a779c0 sym=_ZN20Unk_ProcessSpawnInfoC2Ej
Unk_ProcessSpawnInfo::Unk_ProcessSpawnInfo(StringId32 type)
{
    field_10 = NULL;
    m_pHeap = g_1769bb0.field_1c0;
    field_48 = 0;
    field_20 = NULL;
    field_28 = NULL;
    field_30 = NULL;
    field_38 = 0;
    field_3c = 0;
    Init(type);
}

// @func 0x00a77a00
// INFERRED: re-initialise without touching the vtable pointer.
void Unk_ProcessSpawnInfo::Set(StringId32 type, Process* pParent, void* a20, void* a28, void* a30)
{
    field_10 = pParent;
    m_pHeap = g_1769bb0.field_1c0;
    field_20 = a20;
    field_28 = a28;
    field_30 = a30;
    field_38 = 0;
    field_3c = 0;
    field_48 = 0;
    Init(type);
}

// @func 0x00a77a40 sym=_ZN20Unk_ProcessSpawnInfoC2EjP7Process
Unk_ProcessSpawnInfo::Unk_ProcessSpawnInfo(StringId32 type, Process* pParent)
{
    field_10 = pParent;
    m_pHeap = g_1769bb0.field_1c0;
    field_48 = 0;
    field_20 = NULL;
    field_28 = NULL;
    field_30 = NULL;
    field_38 = 0;
    field_3c = 0;
    Init(type);
}

// @func 0x00a77a80 sym=_ZN20Unk_ProcessSpawnInfoC2EjP7ProcessPv
Unk_ProcessSpawnInfo::Unk_ProcessSpawnInfo(StringId32 type, Process* pParent, void* a20)
{
    field_10 = pParent;
    m_pHeap = g_1769bb0.field_1c0;
    field_20 = a20;
    field_48 = 0;
    field_28 = NULL;
    field_30 = NULL;
    field_38 = 0;
    field_3c = 0;
    Init(type);
}

// @func 0x00a77ad0 sym=_ZN20Unk_ProcessSpawnInfoC2EjP7ProcessPvS2_
Unk_ProcessSpawnInfo::Unk_ProcessSpawnInfo(StringId32 type, Process* pParent, void* a20, void* a28)
{
    field_10 = pParent;
    m_pHeap = g_1769bb0.field_1c0;
    field_20 = a20;
    field_28 = a28;
    field_48 = 0;
    field_30 = NULL;
    field_38 = 0;
    field_3c = 0;
    Init(type);
}

// @func 0x00a77b20 sym=_ZN20Unk_ProcessSpawnInfoC2EjP7ProcessPvS2_S2_
Unk_ProcessSpawnInfo::Unk_ProcessSpawnInfo(StringId32 type, Process* pParent, void* a20, void* a28, void* a30)
{
    field_10 = pParent;
    m_pHeap = g_1769bb0.field_1c0;
    field_20 = a20;
    field_28 = a28;
    field_30 = a30;
    field_38 = 0;
    field_3c = 0;
    field_48 = 0;
    Init(type);
}

// @func 0x00a77b70
// INFERRED: resolve the type record (directly or through an alias) and the size.
void Unk_ProcessSpawnInfo::Init(StringId32 type)
{
    m_type = type;
    m_pRecord = sub_0bebb70(&g_1a89ce8, type);
    U64 size = m_pRecord ? ((Unk_TypeRecordView*)m_pRecord)->size : 0;
    field_40 = Unk_AlignUp(size, sub_0988990());
    if (m_pRecord == NULL) {
        const Unk_TypeAliasView* pAlias = (const Unk_TypeAliasView*)sub_0bebfe0(&g_1a89ce8, m_type);
        if (pAlias) {
            m_type = pAlias->type;
            m_pRecord = sub_0bebb70(&g_1a89ce8, m_type);
            size = pAlias->size;
            if (m_pRecord && size == 0)
                size = ((Unk_TypeRecordView*)m_pRecord)->size;
            field_40 = Unk_AlignUp(size, sub_0988990());
        }
    }
}

// @func 0x00a77c30
// Name: assert function name 'Validate' (lines 0x62, 0x63).
bool Unk_ProcessSpawnInfo::Validate() const
{
    if (m_pRecord == NULL) {
        sub_0c84610(6);
        sub_0c84a70("SpawnProcess: unknown process type '%s'\n", "");
        return false;
    }
    RECON_ASSERTF(((const Unk_TypeRecordView*)m_pRecord)->id == m_type, "m_pRecord->GetType() == m_type",
                  s_file, "Validate", 0x62,
                  "ProcessSpawnInfo: m_type and TypeFactor::Record type don't match!");
    RECON_ASSERT(m_pHeap, "m_pHeap", s_file, "Validate", 0x63);
    return true;
}

// @func 0x00a77d10
// INFERRED: id of the name given by slot 0 (called twice, as in the image), else def.
StringId32 Unk_ProcessSpawnInfo::GetNameId(StringId32 def)
{
    if (vf_00(NULL))
        return StringToStringId(vf_00(NULL), true);
    return def;
}

// @func 0x00a77d50
// INFERRED: set the object size (rounded up to the heap alignment).
void Unk_ProcessSpawnInfo::SetSize(U64 size)
{
    field_40 = Unk_AlignUp(size, sub_0988990());
}
