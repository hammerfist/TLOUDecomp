// Reconstruction of TU 1202 (0xa6ea10..0xa6ed40, 9 functions).
// No source-path string; it sits between processlist.cpp (1201) and
// process-tree.cpp (1203).
//
// Content: members of the spawn-info subclass with vtable vt_14ed1f0
// (Unk_SpawnInfo_14ed1f0, declared in unk/process.h by the TU 1217 work).  The
// subclass keeps a pointer to a spawner object at +0x58 and answers the
// spawn-info queries from it.  Spawner members read here (view below):
// +0x20 name returned by slot 0, +0x40 type id, +0x48 name string (hashed),
// +0x58 and +0x68 returned by two accessors (slots 1..8, in TU 10, read +0x68 as
// a property table).  Class names UNRESOLVED.
#include "unk/nd-tu-statics.h"
#include "unk/process.h"

// @func 0x00a6ea10 sym=_ZL11sub_0a6ea10PcmPKcz
// @func 0x00a6ead0 sym=_ZL11sub_0a6ead0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a6ea10, sub_0a6ead0)

// Provisional view of the spawner (owner TU unknown).  [V] offsets only.
struct Unk_Spawner_1202
{
    U8          pad_00[0x20];
    const char* field_20;   // +0x20 [V] returned by vf_00
    U8          pad_28[0x18];
    StringId32  field_40;   // +0x40 [V] process type id
    U32         pad_44;
    const char* field_48;   // +0x48 [V] name, hashed by StringToStringId
    U8          pad_50[8];
    void*       field_58;   // +0x58 [V]
    U8          pad_60[8];
    void*       field_68;   // +0x68 [V] property table (used by the TU 10 slots)
};

// @func 0x00a6ebf0
// Constructor from a spawner (9 callers, e.g. RestoreFromLimbo, $script::c-spawn-npc).
// Installs vt_14ed1f0, fills the base with Set(type, NULL, spawner, NULL, NULL), then
// initialises +0x58.. like sub_0a6ec60 (inlined).
Unk_SpawnInfo_14ed1f0::Unk_SpawnInfo_14ed1f0(void* pSpawner)
{
    Unk_Spawner_1202* sp = (Unk_Spawner_1202*)pSpawner;
    Set(sp->field_40, NULL, pSpawner, NULL, NULL);
    field_58 = pSpawner;
    field_60 = 0;
    field_64 = 0;
    field_68 = -1;
    field_88 = 0;
    field_70 = 0;
    field_78 = 0;
    field_80 = 0;
}

// @func 0x00a6ec60
// Initialises the subclass members (175 callers: the inlined constructors of the
// subclass call it after the base constructor).
void sub_0a6ec60(Unk_SpawnInfo_14ed1f0* pInfo, void* p58)
{
    pInfo->field_58 = p58;
    pInfo->field_60 = 0;
    pInfo->field_64 = 0;
    pInfo->field_68 = -1;
    pInfo->field_88 = 0;
    pInfo->field_70 = 0;
    pInfo->field_78 = 0;
    pInfo->field_80 = 0;
}

// @func 0x00a6eca0
// Slot 0: name override.  Base field_30 first, then the spawner's +0x20, else def.
const char* Unk_SpawnInfo_14ed1f0::vf_00(const char* def)
{
    if (field_30)
        return (const char*)field_30;
    Unk_Spawner_1202* sp = (Unk_Spawner_1202*)field_58;
    if (sp)
        return sp->field_20;
    return def;
}

// @func 0x00a6ecc0
StringId32 Unk_SpawnInfo_14ed1f0::sub_0a6ecc0(StringId32 def) const
{
    Unk_Spawner_1202* sp = (Unk_Spawner_1202*)field_58;
    if (sp && sp->field_48)
        return StringToStringId(sp->field_48, 1);
    return field_60 ? field_60 : def;
}

// @func 0x00a6ecf0
StringId32 Unk_SpawnInfo_14ed1f0::sub_0a6ecf0() const
{
    Unk_Spawner_1202* sp = (Unk_Spawner_1202*)field_58;
    if (sp && sp->field_48)
        return StringToStringId(sp->field_48, 1);
    return field_60;
}

// @func 0x00a6ed20
void* Unk_SpawnInfo_14ed1f0::sub_0a6ed20() const
{
    Unk_Spawner_1202* sp = (Unk_Spawner_1202*)field_58;
    return sp ? sp->field_68 : NULL;
}

// @func 0x00a6ed30
void* Unk_SpawnInfo_14ed1f0::sub_0a6ed30() const
{
    Unk_Spawner_1202* sp = (Unk_Spawner_1202*)field_58;
    return sp ? sp->field_58 : NULL;
}
