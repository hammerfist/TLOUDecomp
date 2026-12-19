// t1ps4/src/game/ai/component/npc-spawn-info.cpp (TU 207, 0x1a7820..0x1a901b, 18 functions).
// Reconstruction by o55-gaic-1.  Path from the assert string in Setup.
//
// NpcSpawnInfo: what an NPC is spawned with.  Setup fills it from a spawn info
// (Unk_SpawnInfo_14ed1f0, unk/process.h): when the spawn carries user data (+0x28) that is
// a whole NpcSpawnInfo and is copied; otherwise every property is read through the spawn
// info's typed getters (slots +0x08 bool, +0x10 int, +0x18 float, +0x20 string id, +0x28
// string; key and a pointer to the default), and two flags test the spawner's property
// table directly.  Other entry points read the spawner's table (SetupFromSpawner), or
// script spawn parameters (sub_01a8d70).  The weapon skills are validated against the AI
// DC module (g_151a138) and fall back to the archetype's.
//
// Names with image evidence: NpcSpawnInfo, Setup, m_pSpawner, m_pUserData (assert text in
// 0x1a78b0).  Every other name is a placeholder; the property keys are string ids whose
// strings are not in the image.
//
// The layout below is a file-local view [V offsets from this TU only]; npc.cpp and the
// script spawners (not reconstructed) use the same object.  Move it to a header when they
// are reconstructed.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/process.h"       // Unk_SpawnInfo_14ed1f0
#include "unk/bound-frame.h"   // BoundFrame
#include "unk/simd-vec.h"
#include "unk/level.h"         // EntitySpawner, entity-db getters, sub_07a0730, g_1524a70
#include "unk/script.h"        // LookupPointerOrDefault, sub_0bc4d50, sub_0bc4820
#include "unk/ndlib-util.h"    // ResolvedLook, sub_0bee2c0, StringToStringId
#include "unk/game-object.h"   // g_1645f10 (faction table)
#include "unk/game-ai.h"       // g_151a138, sub_01b0e10, sub_01b0e70, sub_08737d0

#define NPC_SPAWN_INFO_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/component/npc-spawn-info.cpp"

#define UNK_VCALL(R, obj, off, ...) \
    ((R(*)(void*, ##__VA_ARGS__))((*(void***)(obj))[(off) / 8]))

static const StringId32 kNoWeaponSkill = 0xf114b39d;   // [V] not reported when missing

// DC archetype record (TU 216) as read here. [V]
struct Unk_AiArchetype
{
    U8         pad_00[0x10];
    StringId32 m_faction;       // +0x10 [V] faction id (sub_07ce710)
    U8         pad_14[0x3c];
    StringId32 m_weaponSkill;   // +0x50 [V] default weapon skill
};

// DC weapon skill record as read here. [V]
struct Unk_AiWeaponSkill
{
    U8          pad_00[0x30];
    const void* m_pFiringPattern;   // +0x30 [V] must be set ('Invalid firing pattern')
};

// Script spawn parameters (sub_01a8d70; caller SpawnNpc). [V offsets]
struct Unk_NpcSpawnParams
{
    U32         pad_00;
    StringId32  field_04;   // +0x04 [V] -> +0x0c
    StringId32  field_08;   // +0x08 [V] -> +0x10
    StringId32  field_0c;   // +0x0c [V] weapon skill
    U32         pad_10;
    StringId32  field_14;   // +0x14 [V] -> +0x1c
    StringId32  field_18;   // +0x18 [V] -> +0x20
    StringId32  field_1c;   // +0x1c [V] -> +0x24
    StringId32  field_20;   // +0x20 [V] -> +0x40
    U32         pad_24;
    const char* field_28;   // +0x28 [V] name -> +0x60 (string id)
    StringId32  field_30;   // +0x30 [V] -> +0x4c
    U32         field_34;   // +0x34 [V] -> flag bit 9 (stored unmasked, shl 9)
};

// One 0x40-byte record of the array at +0x8e0. [V 0x1a8618..0x1a8760]
struct Unk_NpcSpawnInfo8e0
{
    Unk_Vec4 field_00;
    U64      field_10;
    U32      field_18;
    U32      field_1c;
    Unk_Vec4 field_20;
    U8       field_30;
    U8       pad_31[0xf];
};

// Index of a faction, returned by value as one byte (never extended to 32 bits) [V 0x1a788d].
struct Unk_FactionIndex { U8 m_value; };

class NpcSpawnInfo
{
public:
    StringId32     m_spawnerId;     // +0x000 [V]
    StringId32     field_004;
    StringId32     field_008;
    StringId32     m_archetype;     // +0x00c [V] key of the archetype record
    StringId32     field_010;
    StringId32     m_weaponSkill;   // +0x014 [V]
    StringId32     m_weaponSkill2;  // +0x018 [V]
    StringId32     field_01c;
    StringId32     field_020;
    StringId32     field_024;
    StringId32     field_028;       // +0x028 [V] key of 0x1a8fa0 (0xf19e22dc when 0)
    StringId32     field_02c;
    StringId32     field_030;
    StringId32     field_034;
    StringId32     field_038;
    StringId32     field_03c;
    StringId32     field_040;
    StringId32     field_044;
    StringId32     field_048;
    StringId32     field_04c;
    StringId32     field_050;
    StringId32     field_054;
    StringId32     field_058;
    U32            field_05c;
    StringId32     field_060;
    I32            field_064;
    U32            field_068;
    StringId32     field_06c;
    void*          field_070;       // +0x070 [V] set by 0x1a8d20
    float          field_078;
    float          field_07c;
    float          field_080;
    U8             field_084;
    U8             pad_085;
    U16            field_086;
    union {
        U16        m_flags;         // +0x088 [V] cleared as a whole
        struct {
            U16    m_flag0  : 1;    //        bit 0
            U16             : 3;
            U16    m_flag4  : 1;
            U16    m_flag5  : 1;
            U16    m_flag6  : 1;
            U16    m_flag7  : 1;
            U16    m_flag8  : 1;
            U16    m_flag9  : 1;
            U16    m_flag10 : 1;
            U16             : 5;
        };
    };
    U16            pad_08a;
    float          field_08c;
    I32            field_090;
    U32            pad_094;
    ResolvedLook   m_look;          // +0x098 [V] 0x6d8 bytes (sub_01a8e10)
    U32            field_770;
    U32            field_774;
    U32            field_778;
    U8             field_77c;
    U8             pad_77d[3];
    U32            field_780;
    U8             pad_784[0xc];
    Unk_Vec4       field_790;
    Unk_Vec4       field_7a0;
    U64            field_7b0;
    U64            pad_7b8;
    U32            field_7c0;
    U32            pad_7c4;
    U64            field_7c8;
    U64            field_7d0;
    U32            field_7d8;
    U32            pad_7dc;
    BoundFrame     field_7e0;
    U64            field_840;
    U64            pad_848;
    U32            field_850;
    U32            field_854[4];    // +0x854 [V] 16 bytes copied as one
    U32            field_864;
    U64            pad_868;
    BoundFrame     field_870;
    U64            field_8d0;
    U32            field_8d8;
    U32            pad_8dc;
    Unk_NpcSpawnInfo8e0 field_8e0[4];

    NpcSpawnInfo& operator=(const NpcSpawnInfo& o);
    Unk_FactionIndex sub_01a7820(Unk_ProcessSpawnInfo* pSpawn);
    const Unk_AiArchetype* sub_01a78a0();
    void Setup(Unk_SpawnInfo_14ed1f0* pSpawn);
    void sub_01a8770(StringId32 skill, StringId32 skill2);
    void sub_01a88e0(Unk_SpawnInfo_14ed1f0* pSpawn, StringId32 spawnerId);
    void sub_01a8930(EntitySpawner* pSpawner);
    void sub_01a8d20(Unk_SpawnInfo_14ed1f0* pSpawn, StringId32 spawnerId, void* p70);
    void sub_01a8d70(const Unk_NpcSpawnParams* pParams, EntitySpawner* pSpawner);
    void sub_01a8e10(const ResolvedLook* pLook);
    StringId32 sub_01a8e50() const;
    StringId32 sub_01a8e60() const;
    const Unk_AiWeaponSkill* sub_01a8e70() const;
    const Unk_AiWeaponSkill* sub_01a8ed0() const;
    U64  sub_01a8fa0() const;
};

static inline const Unk_AiWeaponSkill* Unk_LookupWeaponSkill(StringId32 id)
{
    return (const Unk_AiWeaponSkill*)sub_0bc4d50(id, sub_01b0e70(&g_151a138)->m_skillModule, NULL);
}

static inline const Unk_AiArchetype* Unk_LookupArchetype(StringId32 id)
{
    return (const Unk_AiArchetype*)sub_01b0e10(&g_151a138, id);
}

bool sub_01a8f30(StringId32 skill);

// Entity-db property of the spawner table with the current value as default.
static inline StringId32 Unk_PropSid(const Unk_EntityDbTable* pTable, StringId32 key, const StringId32* pCur)
{
    const Unk_EntityDbValue* v = sub_079ea80(pTable, key);
    return v ? sub_079eba0(v, pCur) : *pCur;
}
static inline float Unk_PropFloat(const Unk_EntityDbTable* pTable, StringId32 key, const float* pCur)
{
    const Unk_EntityDbValue* v = sub_079ea80(pTable, key);
    return v ? sub_079ebe0(v, pCur) : *pCur;
}

// Typed getters of the spawn info (key, pointer to the default).
static inline bool Unk_SpawnBool(Unk_ProcessSpawnInfo* p, StringId32 key)
{
    bool def = false;
    return UNK_VCALL(bool, p, 0x08, StringId32, const bool*)(p, key, &def);
}
static inline I32 Unk_SpawnInt(Unk_ProcessSpawnInfo* p, StringId32 key, I32 d)
{
    I32 def = d;
    return UNK_VCALL(I32, p, 0x10, StringId32, const I32*)(p, key, &def);
}
static inline float Unk_SpawnFloat(Unk_ProcessSpawnInfo* p, StringId32 key, float d)
{
    float def = d;
    return UNK_VCALL(float, p, 0x18, StringId32, const float*)(p, key, &def);
}
static inline StringId32 Unk_SpawnSid(Unk_ProcessSpawnInfo* p, StringId32 key)
{
    // Q14: the default sits in an 8-aligned slot [V 0x1a785b]
    struct { StringId32 m_value; } def = {0};
    return UNK_VCALL(StringId32, p, 0x20, StringId32, const StringId32*)(p, key, &def.m_value);
}
static inline const char* Unk_SpawnString(Unk_ProcessSpawnInfo* p, StringId32 key)
{
    const char* def = NULL;
    return UNK_VCALL(const char*, p, 0x28, StringId32, const char* const*)(p, key, &def);
}

// ===========================================================================

// @func 0x001a7820
// Faction index of the NPC: the spawn info's property 0x38b89420 when it names a known
// faction, else the archetype's faction (0xff when none).  Callers sub_00969d0, sub_00d43f0.
Unk_FactionIndex NpcSpawnInfo::sub_01a7820(Unk_ProcessSpawnInfo* pSpawn)
{
    U8 faction = 0xff;
    const Unk_AiArchetype* pArch = Unk_LookupArchetype(m_archetype);
    if (pArch != NULL && pArch->m_faction != 0)
        faction = g_1645f10.sub_07ce710(pArch->m_faction);
    U8 own = g_1645f10.sub_07ce710(Unk_SpawnSid(pSpawn, 0x38b89420));
    const Unk_FactionIndex result = { own != 0xff ? own : faction };
    return result;
}

// @func 0x001a78a0
// The archetype record (DC) of m_archetype.  Callers sub_00969d0, sub_00edaf0.
const Unk_AiArchetype* NpcSpawnInfo::sub_01a78a0()
{
    return Unk_LookupArchetype(m_archetype);
}

// @func 0x001a78b0
// [N] Setup.  Resets the spawn fields, then copies the user data or reads the properties
// (see the file header).  7 callers (npc.cpp, RestoreFromLimbo, script spawners).
void NpcSpawnInfo::Setup(Unk_SpawnInfo_14ed1f0* pSpawn)
{
    // Reset (+0x18 is not cleared).
    m_flags = 0; pad_08a = 0; field_08c = 0.0f;
    m_spawnerId = 0; field_004 = 0; field_008 = 0; m_archetype = 0;
    field_010 = 0; m_weaponSkill = 0;
    field_01c = 0; field_020 = 0; field_024 = 0; field_028 = 0;
    field_02c = 0; field_030 = 0; field_034 = 0; field_038 = 0; field_03c = 0; field_040 = 0;
    field_044 = 0; field_048 = 0; field_04c = 0; field_050 = 0; field_054 = 0; field_058 = 0;
    field_05c = 0; field_060 = 0; field_064 = 0; field_068 = 0;
    field_070 = NULL; field_078 = 0.0f; field_07c = 0.0f;
    field_080 = 0.0f; field_084 = 0; pad_085 = 0;
    field_090 = -1;
    field_086 = 0xffff;
    field_06c = 0;

    RECON_ASSERT(pSpawn->field_58 || pSpawn->field_28,
                 "(spawn.m_pSpawner || spawn.m_pUserData) && \"Missing the data source for the NpcSpawnInfo\"",
                 NPC_SPAWN_INFO_FILE, "Setup", 0x3b);
    if (pSpawn->field_28 != NULL) {
        *this = *(const NpcSpawnInfo*)pSpawn->field_28;
        return;
    }

    field_064 = Unk_SpawnInt(pSpawn, 0x39769c80, 0);
    field_060 = pSpawn->sub_0a6ecf0();
    m_archetype = StringToStringId(Unk_SpawnString(pSpawn, 0xfd77d45d), true);
    m_spawnerId = 0;
    field_010 = Unk_SpawnSid(pSpawn, 0x55efbfa7);
    field_01c = Unk_SpawnSid(pSpawn, 0x2a34f70a);
    field_020 = Unk_SpawnSid(pSpawn, 0x1c4166b0);
    field_024 = Unk_SpawnSid(pSpawn, 0x00885568);
    field_028 = Unk_SpawnSid(pSpawn, 0x3b73323d);
    field_004 = Unk_SpawnSid(pSpawn, 0x1d91f3e7);
    field_008 = Unk_SpawnSid(pSpawn, 0x7c87ff22);
    field_034 = Unk_SpawnSid(pSpawn, 0x388f178a);
    field_058 = Unk_SpawnSid(pSpawn, 0xf5f72291);
    field_02c = Unk_SpawnSid(pSpawn, 0x6405a12b);
    field_030 = Unk_SpawnSid(pSpawn, 0x2b0c551b);
    field_054 = Unk_SpawnSid(pSpawn, 0xf9536243);
    field_038 = Unk_SpawnSid(pSpawn, 0x3ae640b8);
    field_078 = Unk_SpawnFloat(pSpawn, 0xa28a0aec, 0.0f);
    field_07c = Unk_SpawnFloat(pSpawn, 0xac43d55d, 0.0f);
    field_080 = Unk_SpawnFloat(pSpawn, 0xeadbbf8a, 0.0f);
    field_03c = Unk_SpawnSid(pSpawn, 0x2be2f3bd);

    EntitySpawner* pSpawner = (EntitySpawner*)pSpawn->field_58;
    m_flag0 = pSpawner != NULL ? sub_079ea80(pSpawner->m_pProps, 0x95fec5ab) != NULL : false;
    m_flag5 = Unk_SpawnInt(pSpawn, 0x7b94221e, 0) != 0;
    m_flag6 = Unk_SpawnInt(pSpawn, 0x42757409, 0) != 0;
    field_084 = (U8)Unk_SpawnInt(pSpawn, 0x54511cc6, 0);
    field_086 = (U16)Unk_SpawnInt(pSpawn, 0xa126bc5f, -1);
    field_08c = Unk_SpawnFloat(pSpawn, 0xc3d9fd79, 10.0f);
    field_040 = Unk_SpawnSid(pSpawn, 0xf21a25b6);
    m_flag8 = Unk_SpawnInt(pSpawn, 0x0037d138, 0) != 0;
    field_044 = Unk_SpawnSid(pSpawn, 0x46e8bf80);
    field_048 = Unk_SpawnSid(pSpawn, 0xd44adca7);
    m_flag9 = Unk_SpawnBool(pSpawn, 0x7a149b4c);
    pSpawner = (EntitySpawner*)pSpawn->field_58;
    m_flag10 = pSpawner != NULL ? sub_079ea80(pSpawner->m_pProps, 0x91938616) != NULL : false;
    field_090 = Unk_SpawnInt(pSpawn, 0x10e2f7bc, -1);
    field_04c = 0;
    field_050 = Unk_SpawnSid(pSpawn, 0xe7415c17);
    m_flag4 = Unk_SpawnBool(pSpawn, 0x58d5af77);
    m_flag7 = Unk_SpawnBool(pSpawn, 0x2f97e4dd);
    field_06c = Unk_SpawnSid(pSpawn, 0xe49ba4a4);

    // First entry under key 0xf0a643e1 (string id, type 0xd, or string, type 5) that
    // names a loaded symbol.
    pSpawner = (EntitySpawner*)pSpawn->field_58;
    if (pSpawner != NULL) {
        const Unk_EntityDbTable* pTable = pSpawner->m_pProps;
        for (const Unk_EntityDbRecord* r = sub_079eae0(pTable, 0xf0a643e1);
             r != sub_079eb30(pTable) && r->m_key == 0xf0a643e1; r++) {
            const Unk_EntityDbValue* v = r->m_pValue;
            StringId32 id;
            if ((I16)v->m_type == 0xd) {
                StringId32 def = 0;
                id = sub_079eba0(v, &def);
            } else if ((I16)v->m_type == 5) {
                const char* def = NULL;
                id = StringToStringId(sub_079ebd0(v, &def), true);
            } else {
                continue;
            }
            if (id != 0 && LookupPointerOrDefault(id, NULL) != NULL) {
                field_04c = id;
                break;
            }
        }
    }

    StringId32 skill = Unk_SpawnSid(pSpawn, 0xe3db0e62);
    StringId32 skill2 = Unk_SpawnSid(pSpawn, 0x64e5581e);
    sub_01a8770(skill, skill2);
}

// @func 0x001a8090
// Copy assignment (implicitly defined in the original [I]): member by member; the two
// BoundFrames through BoundFrame::operator=.  Tail-called by Setup for user data.
NpcSpawnInfo& NpcSpawnInfo::operator=(const NpcSpawnInfo& o)
{
    m_spawnerId = o.m_spawnerId; field_004 = o.field_004; field_008 = o.field_008;
    m_archetype = o.m_archetype; field_010 = o.field_010; m_weaponSkill = o.m_weaponSkill;
    m_weaponSkill2 = o.m_weaponSkill2; field_01c = o.field_01c; field_020 = o.field_020;
    field_024 = o.field_024; field_028 = o.field_028; field_02c = o.field_02c;
    field_030 = o.field_030; field_034 = o.field_034; field_038 = o.field_038;
    field_03c = o.field_03c; field_040 = o.field_040; field_044 = o.field_044;
    field_048 = o.field_048; field_04c = o.field_04c; field_050 = o.field_050;
    field_054 = o.field_054; field_058 = o.field_058; field_05c = o.field_05c;
    field_060 = o.field_060; field_064 = o.field_064; field_068 = o.field_068;
    field_06c = o.field_06c;
    // +0x70..+0x8f copied as one 32-byte block, then +0x90 (+0x94 is not copied).
    memcpy(&field_070, &o.field_070, 0x20);
    field_090 = o.field_090;
    // The ResolvedLook assignment skips pad_654 between propSets and field_658.
    memcpy(&m_look, &o.m_look, 0x654);
    memcpy(m_look.field_658, o.m_look.field_658, sizeof(m_look.field_658));
    memcpy(m_look.key, o.m_look.key, sizeof(m_look.key));
    field_770 = o.field_770; field_774 = o.field_774; field_77c = o.field_77c;
    field_778 = o.field_778; field_780 = o.field_780;
    field_790 = o.field_790; field_7a0 = o.field_7a0; field_7b0 = o.field_7b0;
    field_7c0 = o.field_7c0; field_7c8 = o.field_7c8; field_7d8 = o.field_7d8;
    field_7d0 = o.field_7d0;
    field_7e0 = o.field_7e0;
    field_840 = o.field_840; field_850 = o.field_850; field_864 = o.field_864;
    memcpy(field_854, o.field_854, sizeof(field_854));
    field_870 = o.field_870;
    field_8d8 = o.field_8d8; field_8d0 = o.field_8d0;
    for (int i = 0; i < 4; i++) {
        field_8e0[i].field_10 = o.field_8e0[i].field_10;
        field_8e0[i].field_00 = o.field_8e0[i].field_00;
        field_8e0[i].field_18 = o.field_8e0[i].field_18;
        field_8e0[i].field_1c = o.field_8e0[i].field_1c;
        field_8e0[i].field_20 = o.field_8e0[i].field_20;
        field_8e0[i].field_30 = o.field_8e0[i].field_30;
    }
    return *this;
}

// @func 0x001a8770
// Weapon skills: `skill` when valid, else the archetype's default when valid, else 0;
// the second skill `skill2` when valid, else the first (read back from m_weaponSkill when
// the archetype exists, which is the same value).  Invalid ids are reported (the name
// argument is the empty string: id-to-string is compiled out).
void NpcSpawnInfo::sub_01a8770(StringId32 skill, StringId32 skill2)
{
    StringId32 chosen;
    if (sub_01a8f30(skill)) {
        chosen = skill;
    } else {
        chosen = 0;
        const Unk_AiArchetype* pArch = Unk_LookupArchetype(m_archetype);
        if (pArch != NULL && pArch->m_weaponSkill != 0 && sub_01a8f30(pArch->m_weaponSkill))
            chosen = pArch->m_weaponSkill;
    }
    m_weaponSkill = chosen;

    StringId32 chosen2;
    if (sub_01a8f30(skill2))
        chosen2 = skill2;
    else
        chosen2 = Unk_LookupArchetype(m_archetype) != NULL ? m_weaponSkill : chosen;
    m_weaponSkill2 = chosen2;
}

// @func 0x001a88e0
// Setup, then the spawner id and, when the level manager knows it, its properties.
// Callers c-spawn-npc, restore-npc, sub_0427410.
void NpcSpawnInfo::sub_01a88e0(Unk_SpawnInfo_14ed1f0* pSpawn, StringId32 spawnerId)
{
    Setup(pSpawn);
    m_spawnerId = spawnerId;
    EntitySpawner* pSpawner = sub_07a0730(g_1524a70.field_48, spawnerId);
    if (pSpawner != NULL)
        sub_01a8930(pSpawner);
}

// @func 0x001a8930
// Overrides fields from the spawner's property table (each with its current value as the
// default) and re-chooses the weapon skills.
void NpcSpawnInfo::sub_01a8930(EntitySpawner* pSpawner)
{
    field_010 = Unk_PropSid(pSpawner->m_pProps, 0x55efbfa7, &field_010);
    field_01c = Unk_PropSid(pSpawner->m_pProps, 0x2a34f70a, &field_01c);
    field_020 = Unk_PropSid(pSpawner->m_pProps, 0x1c4166b0, &field_020);
    field_024 = Unk_PropSid(pSpawner->m_pProps, 0x00885568, &field_024);
    field_004 = Unk_PropSid(pSpawner->m_pProps, 0x1d91f3e7, &field_004);
    field_008 = Unk_PropSid(pSpawner->m_pProps, 0x7c87ff22, &field_008);
    field_034 = Unk_PropSid(pSpawner->m_pProps, 0x388f178a, &field_034);
    field_02c = Unk_PropSid(pSpawner->m_pProps, 0x6405a12b, &field_02c);
    field_030 = Unk_PropSid(pSpawner->m_pProps, 0x2b0c551b, &field_030);
    field_038 = Unk_PropSid(pSpawner->m_pProps, 0x3ae640b8, &field_038);
    field_078 = Unk_PropFloat(pSpawner->m_pProps, 0xa28a0aec, &field_078);
    field_07c = Unk_PropFloat(pSpawner->m_pProps, 0xac43d55d, &field_07c);

    bool has = sub_079ea80(pSpawner->m_pProps, 0x95fec5ab) != NULL;
    I32 def5 = m_flag5;
    m_flag0 = m_flag0 | has;
    const Unk_EntityDbValue* v = sub_079ea80(pSpawner->m_pProps, 0x7b94221e);
    I32 val5 = v ? sub_079eb40(v, &def5) : def5;
    m_flag5 = val5 != 0;
    // The default of the next flag is the new value of flag 5, not flag 6 (original code).
    I32 def6 = val5 != 0;
    v = sub_079ea80(pSpawner->m_pProps, 0x42757409);
    I32 val6 = v ? sub_079eb40(v, &def6) : def6;
    m_flag6 = val6 != 0;
    field_08c = Unk_PropFloat(pSpawner->m_pProps, 0xc3d9fd79, &field_08c);
    bool defFalse = false;
    v = sub_079ea80(pSpawner->m_pProps, 0x58d5af77);
    m_flag4 = v ? sub_079eb50(v, &defFalse) : false;

    StringId32 skill = Unk_PropSid(pSpawner->m_pProps, 0xe3db0e62, &m_weaponSkill);
    StringId32 skill2 = Unk_PropSid(pSpawner->m_pProps, 0x64e5581e, &m_weaponSkill2);
    sub_01a8770(skill, skill2);
}

// @func 0x001a8d20
// As sub_01a88e0, and stores p70 (+0x70) in any case.  Caller c-spawn-npc*.
void NpcSpawnInfo::sub_01a8d20(Unk_SpawnInfo_14ed1f0* pSpawn, StringId32 spawnerId, void* p70)
{
    Setup(pSpawn);
    m_spawnerId = spawnerId;
    EntitySpawner* pSpawner = sub_07a0730(g_1524a70.field_48, spawnerId);
    if (pSpawner != NULL)
        sub_01a8930(pSpawner);
    field_070 = p70;
}

// @func 0x001a8d70
// From a spawner (when given) and script spawn parameters (when given).  Caller SpawnNpc.
void NpcSpawnInfo::sub_01a8d70(const Unk_NpcSpawnParams* pParams, EntitySpawner* pSpawner)
{
    if (pSpawner != NULL)
        sub_01a8930(pSpawner);
    if (pParams == NULL)
        return;
    m_archetype = pParams->field_04;
    field_010 = pParams->field_08;
    field_01c = pParams->field_14;
    field_060 = StringToStringId(pParams->field_28, true);
    field_020 = pParams->field_18;
    field_024 = pParams->field_1c;
    field_040 = pParams->field_20;
    field_04c = pParams->field_30;
    // Flag 9 from +0x34 without masking it to one bit (as the image does: the source
    // member was presumably a bool [I]).
    m_flags = (U16)((m_flags & 0xfdff) | (pParams->field_34 << 9));
    sub_01a8770(pParams->field_0c, 0);
}

// @func 0x001a8e10
// The look: cleared (sub_0bee2c0), then copied from pLook when it names one.
// Callers SpawnNpc, sub_00c0540.
void NpcSpawnInfo::sub_01a8e10(const ResolvedLook* pLook)
{
    sub_0bee2c0(&m_look);
    if (pLook != NULL && pLook->lookId != 0)
        memcpy(&m_look, pLook, 0x6d8);
}

// @func 0x001a8e50
// m_weaponSkill.  Caller sub_00bf270.
StringId32 NpcSpawnInfo::sub_01a8e50() const
{
    return m_weaponSkill;
}

// @func 0x001a8e60
// m_weaponSkill2.  Caller sub_00bf400.
StringId32 NpcSpawnInfo::sub_01a8e60() const
{
    return m_weaponSkill2;
}

// @func 0x001a8e70
// Weapon skill record of m_weaponSkill (NULL for 0).  Caller sub_00bf0f0.
const Unk_AiWeaponSkill* NpcSpawnInfo::sub_01a8e70() const
{
    StringId32 id = m_weaponSkill;
    if (id == 0)
        return NULL;
    return Unk_LookupWeaponSkill(id);
}

// @func 0x001a8ea0
// Weapon skill record of an id (NULL for 0).  5 callers in npc.cpp.
const Unk_AiWeaponSkill* sub_01a8ea0(StringId32 id)
{
    if (id == 0)
        return NULL;
    return Unk_LookupWeaponSkill(id);
}

// @func 0x001a8ed0
// Record of m_weaponSkill2, else of m_weaponSkill.  Caller sub_00bf210.
const Unk_AiWeaponSkill* NpcSpawnInfo::sub_01a8ed0() const
{
    StringId32 id = m_weaponSkill2;
    if (id != 0) {
        const Unk_AiWeaponSkill* p = Unk_LookupWeaponSkill(id);
        if (p != NULL)
            return p;
    }
    id = m_weaponSkill;
    if (id == 0)
        return NULL;
    return Unk_LookupWeaponSkill(id);
}

// @func 0x001a8f30
// Whether a weapon skill id names a record with a firing pattern; reports the problem
// otherwise (silently false for 0 and for 0xf114b39d when missing).  Caller sub_008c4b0.
bool sub_01a8f30(StringId32 skill)
{
    if (skill == 0)
        return false;
    const Unk_AiWeaponSkill* p = Unk_LookupWeaponSkill(skill);
    if (p != NULL) {
        if (p->m_pFiringPattern != NULL)
            return true;
        sub_08737d0("Invalid firing pattern in weapon skill \"%s\"\n", "");
        return false;
    }
    if (skill == kNoWeaponSkill)
        return false;
    sub_08737d0("Invalid weapon skill \"%s\"\n", "");
    return false;
}

// @func 0x001a8fa0
// Value of key field_028 (0xf19e22dc when 0) in the AI module's map +0x28.
// Caller sub_00969d0.
U64 NpcSpawnInfo::sub_01a8fa0() const
{
    const Unk_AiDcData* pData = sub_01b0e70(&g_151a138);
    return sub_0bc4820(pData->m_sniperMap, field_028 != 0 ? field_028 : 0xf19e22dc);
}

// @func 0x001a8fe0
// Whether sniper parameters id names a loaded symbol; reports it otherwise.  No callers
// found.
bool sub_01a8fe0(StringId32 id)
{
    if (id == 0)
        return false;
    if (LookupPointerOrDefault(id, NULL) != NULL)
        return true;
    sub_08737d0("Invalid sniper params \"%s\"\n", "");
    return false;
}
