// t1ps4/src/game/ai/demeanor-helper.cpp (TU 97, 0x8e840..0x8ee0b, 11 functions).
// Reconstruction by opus55-speech-1.  Path, GetWeaponAnimType, 'pSnapshot' and the
// demeanor error messages come from the strings.
//
// Demeanors: six NPC demeanor kinds, each named by a string id.  A character's
// demeanor matrix (a DC map in module 0x13c513ac, key 0x9b322e40) holds one entry per
// weapon animation type; an entry lists {demeanor id, definition id} pairs, and the
// definitions live in module 0xa18a9ff.  The demeanor names are not recovered; the
// ids stay numeric.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/msg.h"       // sub_0c84640 (PrintToActiveMsgOutput)
#include "unk/process.h"   // Process, ProcessSnapshot, sub_0a73a90
#include "unk/script.h"    // sub_0bc4d50, sub_0bc4820, LookupPointerOrDefault, Unk_DcMap
#include "unk/startup.h"   // sub_0c84610 (MsgSetThreadChannel), sub_0c84a70

#define DEMEANOR_HELPER_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/demeanor-helper.cpp"

static const U32 kNumDemeanors = 6;
static const U32 kErrDemeanor  = 0xcf60002;   // error code returned on failure [V]

// Demeanor matrix data (DC).
struct Unk_DemeanorPair              // 8 bytes
{
    StringId32 m_demeanor;   // +0x00 [V] one of the six demeanor ids
    StringId32 m_defId;      // +0x04 [V] definition in module 0xa18a9ff
};
struct Unk_DemeanorMatrixEntry       // 0x50 bytes, one per weapon animation type
{
    const Unk_DemeanorPair* m_pPairs;   // +0x00 [V]
    U32                     m_count;    // +0x08 [V]
    U8                      pad_0c[0x44];
};
struct Unk_DemeanorMatrix
{
    const Unk_DemeanorMatrixEntry* m_pEntries;   // +0x00 [V]
    U32                            m_count;      // +0x08 [V]
};
struct Unk_DemeanorMatrixList        // DC symbol of type 0x16094dd2
{
    U32                        m_count;       // +0x00 [V]
    U32                        pad_04;
    U64                        field_08;
    const Unk_DemeanorMatrix** m_ppMatrices;  // +0x10 [V]
};
struct Unk_DemeanorIdList            // DC symbol of type 0xae2e3050
{
    U8                pad_00[0x20];
    const StringId32* m_pIds;        // +0x20 [V]
    U32               m_count;       // +0x28 [V]
};

// Weapons (process-weapon-base.cpp): the weapon definition of a weapon id.
struct Unk_WeaponDef { U8 pad_00[0xc]; I32 m_animType; };   // +0x0c [V]
const Unk_WeaponDef* sub_06be9d0(U32 weaponId);

// Characters.
I32   sub_086a380(Process* pNavChar);        // nav-character.cpp; 1 = holds a weapon [I]
U32   sub_00bf460(Process* pNpc);            // npc.cpp: current weapon id [I]
const void* sub_00c6a30();                    // npc-snapshot.cpp: NpcSnapshot type record
struct Unk_NavCharacter;
void  sub_0868320(Unk_NavCharacter* pNavChar, const void* const* ppDefs, U32 count);   // nav-character.cpp

// script-manager.cpp: walk the symbols of a module.
typedef void (*Unk_ScriptSymbolFn)(void* ctx, U32 nameId, U32 typeId, U64 value);
void sub_0bbf910(Unk_ScriptSymbolFn fn, U32 moduleId, void* ctx);

// The character's snapshot if it is up to date and an NpcSnapshot, else NULL.
static inline const U8* Unk_GetNpcSnapshot(Process* p)
{
    if (p && p->field_80 && sub_0a73a90((ProcessSnapshot*)p->field_80)) {
        U64 index = *(const U32*)((const U8*)sub_00c6a30() + 0x14);
        ProcessSnapshot* pSnap = (ProcessSnapshot*)p->field_80;
        if (pSnap && (*(const U64*)((const U8*)pSnap->m_pTypeRecord + 0x20 + ((index >> 3) & 0x1ffffff8)) & (1ull << index)))
            return (const U8*)pSnap;
    }
    return NULL;
}

// Errors go to channel 6 and to the active output.
#define DEMEANOR_ERROR(...)            \
    do {                               \
        sub_0c84610(6);                \
        sub_0c84a70(__VA_ARGS__);      \
        sub_0c84610(3);                \
        sub_0c84640(__VA_ARGS__);      \
    } while (0)

// @func 0x0008e840
// Demeanor id -> index 0..5; false for an unknown id.
bool sub_008e840(U32* pIndex, StringId32 id)
{
    U32 index;
    switch (id) {
    case 0x3a73d108: index = 0; break;
    case 0xf458d883: index = 1; break;
    case 0x90e7b79c: index = 2; break;
    case 0x3d7886ef: index = 3; break;
    case 0x6299e3f0: index = 4; break;
    case 0x032bcef4: index = 5; break;
    default: return false;
    }
    *pIndex = index;
    return true;
}

// @func 0x0008e8a0
// Index 0..5 -> demeanor id; false out of range.
bool sub_008e8a0(StringId32* pId, U32 index)
{
    switch (index) {
    case 0: *pId = 0x3a73d108; return true;
    case 1: *pId = 0xf458d883; return true;
    case 2: *pId = 0x90e7b79c; return true;
    case 3: *pId = 0x3d7886ef; return true;
    case 4: *pId = 0x6299e3f0; return true;
    case 5: *pId = 0x032bcef4; return true;
    }
    return false;
}

// @func 0x0008e8f0
// GetWeaponAnimType (string-evidence, assert 'pSnapshot' line 0x43): the animation type
// of the weapon the character holds, from the live NPC or from its snapshot.
I32 GetWeaponAnimType(Process* pNpc, bool live)
{
    U32 weaponId = 0;
    if (sub_086a380(pNpc) == 1) {
        if (live) {
            weaponId = sub_00bf460(pNpc);
        } else {
            const U8* pSnapshot = Unk_GetNpcSnapshot(pNpc);
            RECON_ASSERT(pSnapshot, "pSnapshot", DEMEANOR_HELPER_FILE, "GetWeaponAnimType", 0x43);
            weaponId = *(const U32*)(pSnapshot + 0x72c);
        }
    }
    const Unk_WeaponDef* pDef = sub_06be9d0(weaponId);
    return pDef ? pDef->m_animType : 0;
}

// The matrix entry for a weapon animation type, or NULL.
static inline const Unk_DemeanorMatrixEntry* Unk_FindMatrixEntry(StringId32 matrixId, I32 animType)
{
    const Unk_DemeanorMatrixEntry* pResult = NULL;
    const Unk_DcMap* pMap = (const Unk_DcMap*)sub_0bc4d50(matrixId, 0x13c513ac, NULL);
    if (pMap) {
        const Unk_DemeanorMatrix* pMatrix = (const Unk_DemeanorMatrix*)sub_0bc4820(pMap, 0x9b322e40);
        if (pMatrix) {
            const Unk_DemeanorMatrixEntry* pEntry = &pMatrix->m_pEntries[animType];
            if (pEntry && pEntry->m_count)
                pResult = pEntry;
        }
    }
    return pResult;
}

// @func 0x0008e9d0
// Defines the character's demeanors for a weapon from its demeanor matrix (id at
// +0x105c, copied to +0x9e8).  0, or kErrDemeanor after printing an error.  The
// string-id-to-string conversions are compiled out ("").
U32 sub_008e9d0(Process* pNavChar, U32 weaponId)
{
    U8* self = (U8*)pNavChar;
    StringId32 matrixId = *(StringId32*)(self + 0x105c);
    *(StringId32*)(self + 0x9e8) = matrixId;
    const Unk_WeaponDef* pWeapon = sub_06be9d0(weaponId);
    I64 animType = pWeapon ? pWeapon->m_animType : 0;
    const Unk_DcMap* pMap = (const Unk_DcMap*)sub_0bc4d50(matrixId, 0x13c513ac, NULL);
    if (!pMap)
        return kErrDemeanor;
    const Unk_DemeanorMatrix* pMatrix = (const Unk_DemeanorMatrix*)sub_0bc4820(pMap, 0x9b322e40);
    if (!pMatrix)
        return kErrDemeanor;
    const Unk_DemeanorMatrixEntry* pEntry = &pMatrix->m_pEntries[animType];
    if (!pEntry || !pEntry->m_count)
        return kErrDemeanor;
    sub_06be9d0(weaponId);   // result unused (compiled-out debug text) [I]

    const void* defs[kNumDemeanors] = {};
    for (U32 i = 0; i < pEntry->m_count; i++) {
        U32 index;
        if (!sub_008e840(&index, pEntry->m_pPairs[i].m_demeanor)) {
            DEMEANOR_ERROR("Npc demeanor type not supported: '%s'\n", "");
            return kErrDemeanor;
        }
        if (defs[index]) {
            DEMEANOR_ERROR("Npc demeanor matrix '%s'-'%s'-'%d' specifies demeanor '%s' twice!\n", "", "", "", "");
            return kErrDemeanor;
        }
        const void* pDef = sub_0bc4d50(pEntry->m_pPairs[i].m_defId, 0xa18a9ff, NULL);
        if (!pDef) {
            DEMEANOR_ERROR("Demeanor definition '%s' not found!\n", "");
            return kErrDemeanor;
        }
        defs[index] = pDef;
    }
    sub_0868320(reinterpret_cast<Unk_NavCharacter*>(pNavChar), defs, kNumDemeanors);
    return 0;
}

// @func 0x0008ec20
// The matrix entry of the character's current demeanor matrix (+0x9e8) for a weapon.
const Unk_DemeanorMatrixEntry* sub_008ec20(Process* pNavChar, U32 weaponId)
{
    StringId32 matrixId = *(StringId32*)((U8*)pNavChar + 0x9e8);
    const Unk_WeaponDef* pWeapon = sub_06be9d0(weaponId);
    return Unk_FindMatrixEntry(matrixId, pWeapon ? pWeapon->m_animType : 0);
}

static void sub_008ecc0(void* ctx, U32 nameId, U32 typeId, U64 value);
static void sub_008edb0(void* ctx, U32 nameId, U32 typeId, U64 value);

// @func 0x0008eca0
// Resolves every demeanor definition named by the matrices of a module.
void sub_008eca0(U32 moduleId)
{
    sub_0bbf910(sub_008ecc0, moduleId, NULL);
}

// @func 0x0008ecc0
// Symbol callback (type 0x16094dd2): looks up each definition id of each matrix.
static void sub_008ecc0(void* ctx, U32 nameId, U32 typeId, U64 value)
{
    if (typeId != 0x16094dd2)
        return;
    const Unk_DemeanorMatrixList* pList = (const Unk_DemeanorMatrixList*)value;
    for (U32 m = 0; m < pList->m_count; m++) {
        const Unk_DemeanorMatrix* pMatrix = pList->m_ppMatrices[m];
        for (U32 e = 0; e < pMatrix->m_count; e++) {
            const Unk_DemeanorMatrixEntry* pEntry = &pMatrix->m_pEntries[e];
            for (U32 i = 0; i < pEntry->m_count; i++)
                sub_0bc4d50(pEntry->m_pPairs[i].m_defId, 0xa18a9ff, NULL);
        }
    }
}

// @func 0x0008ed90
// Resolves every id of the demeanor id lists of a module.
void sub_008ed90(U32 moduleId)
{
    sub_0bbf910(sub_008edb0, moduleId, NULL);
}

// @func 0x0008edb0
// Symbol callback (type 0xae2e3050).
static void sub_008edb0(void* ctx, U32 nameId, U32 typeId, U64 value)
{
    if (typeId != 0xae2e3050)
        return;
    const Unk_DemeanorIdList* pList = (const Unk_DemeanorIdList*)value;
    for (U32 i = 0; i < pList->m_count; i++)
        LookupPointerOrDefault(pList->m_pIds[i], NULL);
}

// @func 0x0008edf0
// Clamps a demeanor index to 0..6 (6 = none).
U32 sub_008edf0(U32 index)
{
    return index < kNumDemeanors ? index : kNumDemeanors;
}

// @func 0x0008ee00
// A demeanor index, or -1 when out of range.
I32 sub_008ee00(U32 index)
{
    return index < kNumDemeanors ? (I32)index : -1;
}
