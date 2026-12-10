// t1ps4/src/game/faction.cpp (TU 68, 0x62a30..0x63b09, 28 functions).
// Reconstruction by o55-gagt-3.  Path from the assert file string (ResetFactionStatusMatrix
// 0x62c84, InitFactionMgr 0x62efd, UpdateFactionFacts 0x63883).  Function names with evidence:
// ResetFactionStatusMatrix, InitFactionMgr, UpdateFactionFacts (assert function names)
// [string-evidence]; s_aaFactionRelationship and g_factionMgr (= g_1645f10) from the assert texts.
//
// The game's factions on top of the gamelib faction table g_1645f10 (Unk_FactionTable,
// unk/game-object.h):
//   * 0x62a30..0x62b40 return constant faction indices.  InitFactionMgr's asserts compare the
//     table lookups with inline getters FactionIdObject() .. FactionIdNetTeam1() whose values are
//     exactly these constants (Object 0, Threat 1, Player 2, Hunter 3, Infected 4, Civilian 5,
//     Cannibal 6, Firefly 7, Marauder 8, Military 9, Ellie 10, Buddy 11, NetAlly 12, NetTeam0 13,
//     NetTeam1 14); 15 is the sixteenth name 'dying-ally'; 0xff is "no faction".  The functions
//     keep their placeholder names (declared under them by other TUs); the getter names are noted
//     in the database.
//   * InitFactionMgr builds the table from the 16 names (and per-faction second names) and checks
//     the indices; ResetFactionStatusMatrix fills the relations from s_aaFactionRelationship
//     ('.' neutral, '+' friendly, '-' enemy; must be symmetric).
//   * sub_0063360 resets faction facts in four fact dictionaries for a mode 0..3 (called by
//     dialog-manager.cpp); UpdateFactionFacts counts characters (and limbo records) per faction
//     into each faction's dictionary.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"         // Process, Unk_ProcessFromHandle, Unk_BoxedValue
#include "unk/game-object.h"     // Unk_FactionTable g_1645f10, NdGameObject, NdGameObjectSnapshot, Unk_CharacterManager
#include "unk/game-ai.h"         // sub_0062a30, sub_0062b50, sub_04aac60, Unk_NpcManagerAccessB, GetLimboRecord
#include "unk/game-faction.h"
#include "unk/facts.h"           // FactDictionary, FactEntry, GetDictionary, sub_0007480, sub_077c530
#include "unk/startup.h"         // sub_0c84610, sub_0c84a70

#define FACTION_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/faction.cpp"

#define UNK_VCALL(R, obj, off, ...) \
    ((R(*)(void*, ##__VA_ARGS__))((*(void***)(obj))[(off) / 8]))

// Relation matrix, 16 rows of 16 symbols separated by blanks (stride 0x21 [V 0x62dda]).
static const char s_aaFactionRelationship[16][33] = {
    ". - . . . . . . . . . . . . . .",
    "- . - - - - - - - - - - - - - .",
    ". - + - - + - - - - + + + + + -",
    ". - - + - - + + + + - - - - - .",
    ". - - - + - - - - - - - - - - .",
    ". - + - - + - - - - - + - - - .",
    ". - - + - - + + + + - - - - - .",
    ". - - + - - + + + + - - - - - .",
    ". - - + - - + + + + - - - - - .",
    ". - - + - - + + + + - - - - - .",
    ". - + - - - - - - - + + + - - .",
    ". - + - - + - - - - + + + - - .",
    ". - + - - - - - - - + + + + + .",
    ". - + - - - - - - - - - + + - .",
    ". - + - - - - - - - - - + - + .",
    ". . - . . . . . . . . . . . . .",
};

// One fact of a dictionary set through map-array Set (FactEntry copy-constructs the value).
static inline void Unk_SetFactBool(FactDictionary* pDict, StringId32 key, bool value)
{
    Unk_BoxedValue v;
    *(bool*)&v.m_value = value;
    v.m_type = 1;
    FactEntry entry(key, v);
    sub_0007480(pDict, &entry);
}
static inline void Unk_SetFactInt(FactDictionary* pDict, StringId32 key, I32 value)
{
    Unk_BoxedValue v;
    *(I32*)&v.m_value = value;
    v.m_type = 2;
    FactEntry entry(key, v);
    sub_0007480(pDict, &entry);
}
static inline void Unk_SetFactFloat(FactDictionary* pDict, StringId32 key, float value)
{
    Unk_BoxedValue v;
    *(float*)&v.m_value = value;
    v.m_type = 6;
    FactEntry entry(key, v);
    sub_0007480(pDict, &entry);
}

// ===========================================================================

// @func 0x00062a30
// FactionIdObject() (value 0).  Declared bool by its callers (unk/game-ai.h): `xor eax, eax`.
bool sub_0062a30()
{
    return false;
}

// @func 0x00062a40
// FactionIdThreat() (1).
U8 sub_0062a40()
{
    return 1;
}

// @func 0x00062a50
// FactionIdPlayer() (2).
U8 sub_0062a50()
{
    return 2;
}

// @func 0x00062a60
// FactionIdHunter() (3).
U8 sub_0062a60()
{
    return 3;
}

// @func 0x00062a70
// FactionIdInfected() (4).
U8 sub_0062a70()
{
    return 4;
}

// @func 0x00062a80
// FactionIdEllie() (10).
U8 sub_0062a80()
{
    return 10;
}

// @func 0x00062a90
// FactionIdBuddy() (11).
U8 sub_0062a90()
{
    return 11;
}

// @func 0x00062aa0
// FactionIdCivilian() (5).
U8 sub_0062aa0()
{
    return 5;
}

// @func 0x00062ab0
// FactionIdCannibal() (6).
U8 sub_0062ab0()
{
    return 6;
}

// @func 0x00062ac0
// FactionIdFirefly() (7).
U8 sub_0062ac0()
{
    return 7;
}

// @func 0x00062ad0
// FactionIdMarauder() (8).
U8 sub_0062ad0()
{
    return 8;
}

// @func 0x00062ae0
// FactionIdMilitary() (9).
U8 sub_0062ae0()
{
    return 9;
}

// @func 0x00062af0
// FactionIdNetAlly() (12).
U8 sub_0062af0()
{
    return 12;
}

// @func 0x00062b00
// Faction of network team i (13 + i) [I].
U8 sub_0062b00(U32 i)
{
    return i + 13;
}

// @func 0x00062b10
// FactionIdNetTeam0() (13).
U8 sub_0062b10()
{
    return 13;
}

// @func 0x00062b20
// FactionIdNetTeam1() (14).
U8 sub_0062b20()
{
    return 14;
}

// @func 0x00062b30
// 15: the sixteenth faction name ('dying-ally').
U8 sub_0062b30()
{
    return 15;
}

// @func 0x00062b40
// No faction (0xff).
U8 sub_0062b40()
{
    return 0xff;
}

// @func 0x00062b50
// Faction of player `index` (its snapshot's +0x100), FactionIdPlayer() without one.
U8 sub_0062b50(I32 index)
{
    const NdGameObjectSnapshot* pSnap = sub_04aac60(index);
    return pSnap ? pSnap->field_100 : 2;
}

// @func 0x00062b70
// i when it is below the faction count, else 0xff.
U8 sub_0062b70(U32 i)
{
    return i < g_1645f10.m_count ? (U8)i : 0xff;
}

// @func 0x00062b90
// i when it is below the faction count, else -1.
I32 sub_0062b90(U8 i)
{
    return i < g_1645f10.m_count ? (I32)i : -1;
}

// @func 0x00062bb0
// Valid faction index; otherwise prints a message on channel 6.
bool sub_0062bb0(U8 i)
{
    if (g_1645f10.sub_07ce750(i))
        return true;
    sub_0c84610(6);
    sub_0c84a70("Invalid faction! Expected: 0 - %d, Received %d.\n", g_1645f10.m_count - 1, i);
    return false;
}

// @func 0x00062c10
// Relation of faction a to faction b.
I32 sub_0062c10(U8 a, U8 b)
{
    return g_1645f10.sub_07ce4e0(a, b);
}

// @func 0x00062c30
// Sets the relation of a and b (both ways).
void sub_0062c30(U8 a, U8 b, I32 rel)
{
    g_1645f10.sub_07ce580(a, b, rel);
}

// @func 0x00062c50
// Fills the relation matrix from s_aaFactionRelationship (lower triangle, checked against the
// upper one).
void ResetFactionStatusMatrix()
{
    U32 factionCount = g_1645f10.m_count;
    RECON_ASSERT(factionCount == 16, "factionCount == DC::kDcFactionCount", FACTION_FILE, "ResetFactionStatusMatrix",
                 0x8a);
    for (U32 row = 0; row < factionCount; row++) {
        for (U32 col = 0; col <= row; col++) {
            char c = s_aaFactionRelationship[row][2 * col];
            I32 rel;
            switch (c) {
            case '.':
                rel = 0;
                break;
            case '+':
                rel = 1;
                break;
            case '-':
                rel = 2;
                break;
            default:
                RECON_ASSERT(false, "!\"Invalid character in s_aaFactionRelationship[][]\"", FACTION_FILE,
                             "ResetFactionStatusMatrix", 0x9b);
                rel = 0;
                break;
            }
            RECON_ASSERTF(c == s_aaFactionRelationship[col][2 * row], "c == s_aaFactionRelationship[col][2 * row]",
                          FACTION_FILE, "ResetFactionStatusMatrix", 0x9e,
                          "s_aaFactionRelationship[][] is asymmetrical: (%u,%u) != (%u,%u)", row, col, col, row);
            g_1645f10.sub_07ce580((U8)row, (U8)col, rel);
        }
    }
}

// @func 0x00062e30
// Builds the faction table and checks the index of every named faction.
void InitFactionMgr()
{
    const char* names[] = {
        "object", "threat", "player", "hunter", "infected", "civilian", "cannibal", "firefly",
        "marauder", "military", "ellie", "buddy", "netAlly", "net-team-0", "net-team-1", "dying-ally",
        NULL,
    };
    const char* names2[] = {
        NULL, NULL, "faction-player", "faction-enemy", "faction-infected", NULL, "faction-enemy",
        "faction-enemy", "faction-enemy", "faction-enemy", "faction-buddy", "faction-buddy",
        NULL, NULL, NULL, NULL,
    };
    g_1645f10.sub_07ce290(names, names2);

    RECON_ASSERT(g_1645f10.sub_07ce710(0x62dab966u) == sub_0062a30(),
                 "g_factionMgr.LookupFactionByNameId( StringId(0x62dab966U) ) == FactionIdObject()", FACTION_FILE,
                 "InitFactionMgr", 0xf8);
    RECON_ASSERT(g_1645f10.sub_07ce710(0x5d5ceca3u) == sub_0062a40(),
                 "g_factionMgr.LookupFactionByNameId( StringId(0x5d5ceca3U) ) == FactionIdThreat()", FACTION_FILE,
                 "InitFactionMgr", 0xf9);
    RECON_ASSERT(g_1645f10.sub_07ce710(0xcde4b742u) == sub_0062a50(),
                 "g_factionMgr.LookupFactionByNameId( StringId(0xcde4b742U) ) == FactionIdPlayer()", FACTION_FILE,
                 "InitFactionMgr", 0xfa);
    RECON_ASSERT(g_1645f10.sub_07ce710(0xc4c464f0u) == sub_0062a60(),
                 "g_factionMgr.LookupFactionByNameId( StringId(0xc4c464f0U) ) == FactionIdHunter()", FACTION_FILE,
                 "InitFactionMgr", 0xfb);
    RECON_ASSERT(g_1645f10.sub_07ce710(0x2b2dd67eu) == sub_0062ac0(),
                 "g_factionMgr.LookupFactionByNameId( StringId(0x2b2dd67eU) ) == FactionIdFirefly()", FACTION_FILE,
                 "InitFactionMgr", 0xfc);
    RECON_ASSERT(g_1645f10.sub_07ce710(0x5ab06710u) == sub_0062ad0(),
                 "g_factionMgr.LookupFactionByNameId( StringId(0x5ab06710U) ) == FactionIdMarauder()", FACTION_FILE,
                 "InitFactionMgr", 0xfd);
    RECON_ASSERT(g_1645f10.sub_07ce710(0xa9f19d4du) == sub_0062ab0(),
                 "g_factionMgr.LookupFactionByNameId( StringId(0xa9f19d4dU) ) == FactionIdCannibal()", FACTION_FILE,
                 "InitFactionMgr", 0xfe);
    RECON_ASSERT(g_1645f10.sub_07ce710(0x8b933f33u) == sub_0062ae0(),
                 "g_factionMgr.LookupFactionByNameId( StringId(0x8b933f33U) ) == FactionIdMilitary()", FACTION_FILE,
                 "InitFactionMgr", 0xff);
    RECON_ASSERT(g_1645f10.sub_07ce710(0x2d591c30u) == sub_0062a70(),
                 "g_factionMgr.LookupFactionByNameId( StringId(0x2d591c30U) ) == FactionIdInfected()", FACTION_FILE,
                 "InitFactionMgr", 0x100);
    RECON_ASSERT(g_1645f10.sub_07ce710(0x14fef648u) == sub_0062a80(),
                 "g_factionMgr.LookupFactionByNameId( StringId(0x14fef648U) ) == FactionIdEllie()", FACTION_FILE,
                 "InitFactionMgr", 0x101);
    RECON_ASSERT(g_1645f10.sub_07ce710(0x57237549u) == sub_0062a90(),
                 "g_factionMgr.LookupFactionByNameId( StringId(0x57237549U) ) == FactionIdBuddy()", FACTION_FILE,
                 "InitFactionMgr", 0x102);
    RECON_ASSERT(g_1645f10.sub_07ce710(0xeb9c1025u) == sub_0062aa0(),
                 "g_factionMgr.LookupFactionByNameId( StringId(0xeb9c1025U) ) == FactionIdCivilian()", FACTION_FILE,
                 "InitFactionMgr", 0x103);
    RECON_ASSERT(g_1645f10.sub_07ce710(0xc47288e3u) == sub_0062af0(),
                 "g_factionMgr.LookupFactionByNameId( StringId(0xc47288e3U) ) == FactionIdNetAlly()", FACTION_FILE,
                 "InitFactionMgr", 0x104);
    RECON_ASSERT(g_1645f10.sub_07ce710(0x33ea0868u) == sub_0062b10(),
                 "g_factionMgr.LookupFactionByNameId( StringId(0x33ea0868U) ) == FactionIdNetTeam0()", FACTION_FILE,
                 "InitFactionMgr", 0x105);
    RECON_ASSERT(g_1645f10.sub_07ce710(0x372b15dfu) == sub_0062b20(),
                 "g_factionMgr.LookupFactionByNameId( StringId(0x372b15dfU) ) == FactionIdNetTeam1()", FACTION_FILE,
                 "InitFactionMgr", 0x106);
    ResetFactionStatusMatrix();
}

// @func 0x00063360
// Resets faction facts for a mode (0..3; dialog-manager.cpp passes 0, 1, 2, 3) in the
// dictionaries 0x80d1477e, 0xbb8e4a53, 0x4c3245a4 and the dictionary of the process g_1579d40.
// The float facts get -3579139.5 (0xca5a740e).  Fact and dictionary ids are string ids whose
// texts are UNRESOLVED.
void sub_0063360(I32 mode)
{
    if (mode == 0)
        GetDictionary(g_1643645, 0xc70572ae);   // result unused [V 0x63382]
    FactDictionary* pDict = GetDictionary(g_1643645, 0x80d1477e);
    if (pDict) {
        if ((mode | 1) == 1) {
            Unk_SetFactBool(pDict, 0x6c713a0d, false);
            Unk_SetFactBool(pDict, 0xce16e0cb, false);
            Unk_SetFactBool(pDict, 0x6132eb63, true);
            Unk_SetFactBool(pDict, 0xfb7ca062, false);
            Unk_SetFactBool(pDict, 0x0a0abc11, false);
            Unk_SetFactInt(pDict, 0x491b8c2c, 0);
            Unk_SetFactBool(pDict, 0xecfbdd02, false);
            Unk_SetFactFloat(pDict, 0xc392bb89, -3579139.5f);
            Unk_SetFactFloat(pDict, 0xabde2e01, -3579139.5f);
        }
        if ((U32)mode <= 2) {
            Unk_SetFactBool(pDict, 0x6a86a07b, false);
            Unk_SetFactInt(pDict, 0xfc15f38b, 1);
            Unk_SetFactInt(pDict, 0x4e6a56b0, 1);
            Unk_SetFactInt(pDict, 0x00a45fe0, 0);
        }
    }

    pDict = GetDictionary(g_1643645, 0xbb8e4a53);
    if (mode != 2 && pDict)
        Unk_SetFactInt(pDict, 0xf8ac7e98, 0);

    pDict = GetDictionary(g_1643645, 0x4c3245a4);
    if (pDict && mode != 2) {
        Unk_SetFactInt(pDict, 0xb0cc7061, 0);
        if ((mode | 1) == 1) {
            Unk_SetFactFloat(pDict, 0x11afe977, -3579139.5f);
            Unk_SetFactFloat(pDict, 0x4893fb52, -3579139.5f);
        }
    }

    Process* pProc = Unk_ProcessFromHandle(g_1579d40.m_pRec, g_1579d40.m_id);
    if (pProc) {
        pDict = sub_077c210(g_1643645, pProc);
        if (pDict)
            Unk_SetFactInt(pDict, 0xc9e8d056, 0);
    }
}

// @func 0x00063850
// Per faction (its second id's dictionary): facts 0xa6d2dc67 and 0x3e235e09 are cleared, then
// raised by 1.0 for every registered character of the faction (the second only when the
// character's slot +0x6c0 answers false) and for every NPC limbo record (the second only when
// record bit 0 of +0x44 is clear).  Roles [I]: counts of members and of living members.
void UpdateFactionFacts()
{
    U32 factionCount = g_1645f10.m_count;
    RECON_ASSERT(factionCount == 16, "factionCount == DC::kDcFactionCount", FACTION_FILE, "UpdateFactionFacts", 0x16d);
    if (factionCount == 0)
        return;

    Unk_CharacterManager* pChars = (Unk_CharacterManager*)g_1645d10;
    for (U32 i = 0; i != factionCount; i++) {
        FactDictionary* pDict = GetDictionary(g_1643645, g_1645f10.sub_07ce760((U8)i));
        if (pDict) {
            Unk_SetFactInt(pDict, 0xa6d2dc67, 0);
            Unk_SetFactInt(pDict, 0x3e235e09, 0);
        }
    }

    U32 numChars = pChars->m_characterCount;
    for (U32 i = 0; i != numChars; i++) {
        Process* pChar = pChars->GetCharacter(i);
        if (pChar == NULL)
            continue;
        U8 faction = ((NdGameObject*)pChar)->field_178;
        bool b = UNK_VCALL(bool, pChar, 0x6c0)(pChar);
        FactDictionary* pDict = GetDictionary(g_1643645, g_1645f10.sub_07ce760(faction));
        if (pDict == NULL)
            continue;
        sub_077c530(g_1643645, 0xa6d2dc67, pDict, 1.0f);
        if (!b)
            sub_077c530(g_1643645, 0x3e235e09, pDict, 1.0f);
    }

    Unk_NpcManagerAccessB access;
    U32 numRecords = Unk_NpcLimboCount(access.m_pMgr);
    for (U32 i = 0; i != numRecords; i++) {
        Unk_NpcLimboRecord* pRec = GetLimboRecord(access.m_pMgr, i);
        U8 flags = pRec->field_44;
        FactDictionary* pDict = GetDictionary(g_1643645, g_1645f10.sub_07ce760(pRec->m_faction));
        if (pDict == NULL)
            continue;
        sub_077c530(g_1643645, 0xa6d2dc67, pDict, 1.0f);
        if (!(flags & 1))
            sub_077c530(g_1643645, 0x3e235e09, pDict, 1.0f);
    }
}
